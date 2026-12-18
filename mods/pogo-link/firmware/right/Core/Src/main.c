// split65 (ferret auto 65 inf): firmware for the SECOND Black Pill on the right half.
// It scans the right board's 3 muxes itself (S0-S3 = PB12-PB15, mux outputs on PA0/PA1/PA2)
// and answers the left Black Pill over SPI1 as a slave (PA5 SCK in, PA6 MISO out, PA7 MOSI in).
// Plug it into USB on its own (cable unplugged) to get a live debug report on a serial terminal.
// LED (PC13): slow blink = waiting for the left half, fast blink = link active, solid = crystal failed.
#include "main.h"
#include "split_link.h"
#include "tusb.h"
#include <stdio.h>
#include <string.h>

ADC_HandleTypeDef hadc1;
PCD_HandleTypeDef hpcd_USB_OTG_FS;

static uint8_t hse_ok = 0;
static const uint32_t adc_channels[LINK_LINES] = {ADC_CHANNEL_0, ADC_CHANNEL_1, ADC_CHANNEL_2};
static const char *line_names[LINK_LINES] = {"AOUT2 PA0", "AOUT3 PA1", "AOUT4 PA2"};
static const uint8_t fitted[LINK_LINES] = {16, 16, 8}; // sensors on each right-board mux

static volatile uint16_t values[LINK_LINES][LINK_MUX];
static uint16_t noise[LINK_LINES][LINK_MUX];

// SPI slave transmit: two frame buffers, the DMA sends one while the other is refilled
static uint8_t frames[2][LINK_FRAME_LEN];
static volatile uint8_t frame_idx = 0;
static volatile uint8_t seq = 0;
static volatile uint32_t frames_sent = 0;
static volatile uint32_t last_frame_ms = 0;
static uint32_t link_resets = 0;

void SystemClock_Config(void) {
  RCC_OscInitTypeDef osc = {0};
  RCC_ClkInitTypeDef clk = {0};
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
  osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  osc.HSEState = RCC_HSE_ON;
  osc.PLL.PLLState = RCC_PLL_ON;
  osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  osc.PLL.PLLM = 25;
  osc.PLL.PLLN = 192;
  osc.PLL.PLLP = RCC_PLLP_DIV2;
  osc.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&osc) == HAL_OK) {
    hse_ok = 1;
  } else {
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    osc.HSEState = RCC_HSE_OFF;
    osc.HSIState = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    osc.PLL.PLLM = 16;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();
  }
  clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
  clk.APB1CLKDivider = RCC_HCLK_DIV2;
  clk.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_3) != HAL_OK) Error_Handler();
}

static void gpio_init(void) {
  GPIO_InitTypeDef g = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  g.Pin = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15; // mux S0-S3
  g.Mode = GPIO_MODE_OUTPUT_PP;
  g.Pull = GPIO_NOPULL;
  g.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &g);
  g.Pin = GPIO_PIN_13; // LED
  HAL_GPIO_Init(GPIOC, &g);
  // SPI1 pins: PA5 SCK, PA6 MISO, PA7 MOSI
  g.Pin = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
  g.Mode = GPIO_MODE_AF_PP;
  g.Pull = GPIO_NOPULL;
  g.Speed = GPIO_SPEED_FREQ_MEDIUM;
  g.Alternate = GPIO_AF5_SPI1;
  HAL_GPIO_Init(GPIOA, &g);
}

static void adc_init(void) {
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK) Error_Handler();
}

static void usb_init(void) {
  hpcd_USB_OTG_FS.Instance = USB_OTG_FS;
  hpcd_USB_OTG_FS.Init.dev_endpoints = 4;
  hpcd_USB_OTG_FS.Init.speed = PCD_SPEED_FULL;
  hpcd_USB_OTG_FS.Init.dma_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.phy_itface = PCD_PHY_EMBEDDED;
  hpcd_USB_OTG_FS.Init.Sof_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.low_power_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.lpm_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.vbus_sensing_enable = DISABLE;
  hpcd_USB_OTG_FS.Init.use_dedicated_ep1 = DISABLE;
  if (HAL_PCD_Init(&hpcd_USB_OTG_FS) != HAL_OK) Error_Handler();
}

static void delay_us(uint32_t us) {
  uint32_t start = DWT->CYCCNT, cycles = (SystemCoreClock / 1000000U) * us;
  while ((DWT->CYCCNT - start) < cycles) {
  }
}

// ---------- SPI1 slave + DMA2 Stream3 Channel3 (SPI1_TX) ----------

static void fill_frame(uint8_t *f) {
  uint16_t snap[LINK_LINES][LINK_MUX];
  for (int a = 0; a < LINK_LINES; a++)
    for (int m = 0; m < LINK_MUX; m++) snap[a][m] = values[a][m];
  link_pack(f, seq++, hse_ok ? LINK_FLAG_HSE_OK : 0, snap);
}

static void dma_arm(const uint8_t *buf) {
  DMA2_Stream3->CR &= ~DMA_SxCR_EN;
  while (DMA2_Stream3->CR & DMA_SxCR_EN) {
  }
  DMA2->LIFCR = DMA_LIFCR_CTCIF3 | DMA_LIFCR_CHTIF3 | DMA_LIFCR_CTEIF3 | DMA_LIFCR_CDMEIF3 | DMA_LIFCR_CFEIF3;
  DMA2_Stream3->PAR = (uint32_t)&SPI1->DR;
  DMA2_Stream3->M0AR = (uint32_t)buf;
  DMA2_Stream3->NDTR = LINK_FRAME_LEN;
  DMA2_Stream3->FCR = 0; // direct mode
  DMA2_Stream3->CR = (3U << DMA_SxCR_CHSEL_Pos) | DMA_SxCR_MINC | DMA_SxCR_DIR_0 | DMA_SxCR_TCIE | DMA_SxCR_PL_1;
  DMA2_Stream3->CR |= DMA_SxCR_EN;
}

static void spi_slave_start(void) {
  __HAL_RCC_SPI1_CLK_ENABLE();
  __HAL_RCC_DMA2_CLK_ENABLE();
  // reset SPI1 so its bit counter starts clean
  RCC->APB2RSTR |= RCC_APB2RSTR_SPI1RST;
  RCC->APB2RSTR &= ~RCC_APB2RSTR_SPI1RST;
  // slave, mode 0, 8-bit, MSB first, software slave select (always selected)
  SPI1->CR1 = SPI_CR1_SSM;
  SPI1->CR2 = SPI_CR2_TXDMAEN;
  frame_idx ^= 1;
  fill_frame(frames[frame_idx]);
  dma_arm(frames[frame_idx]);
  SPI1->CR1 |= SPI_CR1_SPE;
}

// One frame went out: queue the next one with the newest readings
void DMA2_Stream3_IRQHandler(void) {
  if (DMA2->LISR & DMA_LISR_TCIF3) {
    frames_sent++;
    last_frame_ms = HAL_GetTick();
    frame_idx ^= 1;
    fill_frame(frames[frame_idx]);
    dma_arm(frames[frame_idx]);
  } else {
    DMA2->LIFCR = DMA_LIFCR_CTCIF3 | DMA_LIFCR_CHTIF3 | DMA_LIFCR_CTEIF3 | DMA_LIFCR_CDMEIF3 | DMA_LIFCR_CFEIF3;
  }
}

// If a transfer stops halfway (cable bumped, left half reset), start over cleanly
static void link_watchdog(void) {
  static uint16_t last_ndtr = 0;
  static uint32_t stuck_since = 0;
  uint16_t ndtr = DMA2_Stream3->NDTR;
  uint8_t mid_frame = ndtr > 0 && ndtr < LINK_FRAME_LEN - 2;
  if (!mid_frame || ndtr != last_ndtr) {
    last_ndtr = ndtr;
    stuck_since = HAL_GetTick();
    return;
  }
  if (HAL_GetTick() - stuck_since >= 2) {
    NVIC_DisableIRQ(DMA2_Stream3_IRQn);
    spi_slave_start();
    NVIC_EnableIRQ(DMA2_Stream3_IRQn);
    link_resets++;
    stuck_since = HAL_GetTick();
  }
}

// ---------- sensor scan ----------

static void select_mux(uint8_t ch) {
  uint32_t set = ((uint32_t)(ch & 0x0F)) << 12;
  GPIOB->BSRR = set | (((~set) & (0x0FUL << 12)) << 16);
}

static uint16_t read_adc(uint8_t a) {
  ADC_ChannelConfTypeDef c = {0};
  c.Channel = adc_channels[a];
  c.Rank = 1;
  c.SamplingTime = ADC_SAMPLETIME_28CYCLES;
  HAL_ADC_ConfigChannel(&hadc1, &c);
  HAL_ADC_Start(&hadc1);
  HAL_ADC_PollForConversion(&hadc1, 1);
  uint16_t v = HAL_ADC_GetValue(&hadc1);
  HAL_ADC_Stop(&hadc1);
  return v;
}

static void scan(void) {
  for (uint8_t m = 0; m < LINK_MUX; m++) {
    select_mux(m);
    delay_us(3);
    for (uint8_t a = 0; a < LINK_LINES; a++) {
      uint16_t lo = 4095, hi = 0;
      uint32_t sum = 0;
      for (int i = 0; i < 4; i++) { // average 4 reads
        uint16_t v = read_adc(a);
        if (v < lo) lo = v;
        if (v > hi) hi = v;
        sum += v;
      }
      values[a][m] = sum / 4;
      noise[a][m] = hi - lo;
    }
  }
}

// ---------- USB debug report ----------

static char out[2200];
static void report(void) {
  int n = 0;
  uint32_t now = HAL_GetTick();
  uint8_t active = frames_sent && (now - last_frame_ms) < 100;
  n += snprintf(out + n, sizeof out - n, "\033[2J\033[H== split65 RIGHT Black Pill ==  uptime %lu s\r\n", now / 1000);
  n += snprintf(out + n, sizeof out - n, "Clock : %s, core %lu MHz\r\n", hse_ok ? "25 MHz crystal OK" : "CRYSTAL FAILED", SystemCoreClock / 1000000);
  n += snprintf(out + n, sizeof out - n, "Link  : %s | frames sent %lu | resyncs %lu\r\n",
                active ? "ACTIVE (left half is reading)" : "waiting for the left half", frames_sent, link_resets);
  n += snprintf(out + n, sizeof out - n, "\r\nRaw readings (sensor at rest ~1500-2200, no switch ~2000). -- = no sensor\r\nmux:        ");
  for (int m = 0; m < LINK_MUX; m++) n += snprintf(out + n, sizeof out - n, "%5d", m);
  n += snprintf(out + n, sizeof out - n, "\r\n");
  for (int a = 0; a < LINK_LINES; a++) {
    n += snprintf(out + n, sizeof out - n, "%-11s ", line_names[a]);
    for (int m = 0; m < LINK_MUX; m++) {
      if (m >= fitted[a]) n += snprintf(out + n, sizeof out - n, "   --");
      else n += snprintf(out + n, sizeof out - n, "%5u", values[a][m]);
    }
    n += snprintf(out + n, sizeof out - n, "\r\n");
  }
  n += snprintf(out + n, sizeof out - n, "\r\nNoise (max-min of 4 reads, under ~15 is good):\r\n");
  for (int a = 0; a < LINK_LINES; a++) {
    n += snprintf(out + n, sizeof out - n, "%-11s ", line_names[a]);
    for (int m = 0; m < LINK_MUX; m++) {
      if (m >= fitted[a]) n += snprintf(out + n, sizeof out - n, "   --");
      else n += snprintf(out + n, sizeof out - n, "%5u", noise[a][m]);
    }
    n += snprintf(out + n, sizeof out - n, "\r\n");
  }
  for (int i = 0; i < n;) {
    i += tud_cdc_write(out + i, n - i);
    tud_cdc_write_flush();
    tud_task();
    if (!tud_cdc_connected()) break;
  }
}

int main(void) {
  HAL_Init();
  SystemClock_Config();
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  gpio_init();
  adc_init();
  for (int a = 0; a < LINK_LINES; a++)
    for (int m = 0; m < LINK_MUX; m++) values[a][m] = 2048;
  scan();
  spi_slave_start();
  HAL_NVIC_SetPriority(DMA2_Stream3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream3_IRQn);
  usb_init();
  tud_init(BOARD_TUD_RHPORT);

  uint32_t last_report = 0, last_led = 0;
  while (1) {
    tud_task();
    scan();
    link_watchdog();
    uint32_t now = HAL_GetTick();
    uint8_t active = frames_sent && (now - last_frame_ms) < 100;
    if (!hse_ok) {
      HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET); // LED on solid
    } else if (now - last_led >= (active ? 100 : 500)) {
      last_led = now;
      HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    }
    if (now - last_report >= 300) {
      last_report = now;
      if (tud_cdc_connected()) report();
    }
  }
}

void Error_Handler(void) {
  __disable_irq();
  while (1) {
  }
}
