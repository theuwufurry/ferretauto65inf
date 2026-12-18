// split65 (ferret auto 65 inf) hardware test firmware.
// Shows up as a USB serial port and prints a live report. It never acts as a keyboard.
// Onboard LED (PC13): slow blink = crystal OK, fast blink = crystal failed (running on internal clock).
#include "main.h"
#include "tusb.h"
#include <stdio.h>
#include <string.h>

ADC_HandleTypeDef hadc1;
PCD_HandleTypeDef hpcd_USB_OTG_FS;

static uint8_t hse_ok = 0;
static const uint32_t adc_channels[5] = {ADC_CHANNEL_3, ADC_CHANNEL_4, ADC_CHANNEL_5, ADC_CHANNEL_6, ADC_CHANNEL_7};
static const char *adc_names[5] = {"PA3 L", "PA4 L", "PA5 R", "PA6 R", "PA7 R"};
// sensors actually fitted per ADC line (mux channels 0..n-1)
static const uint8_t fitted[5] = {16, 13, 16, 16, 8};

static uint16_t baseline[5][16];
static uint16_t value[5][16];
static uint16_t noise[5][16];
static uint8_t have_baseline = 0;

// Spare analog pins on the joystick header J5 (pin 3 = PA0, 4 = PA1, 5 = PA2, 6 = PB1), used as a voltmeter
static const uint32_t probe_channels[4] = {ADC_CHANNEL_0, ADC_CHANNEL_1, ADC_CHANNEL_2, ADC_CHANNEL_9};
static const char *probe_names[4] = {"J5 pin3 PA0", "J5 pin4 PA1", "J5 pin5 PA2", "J5 pin6 PB1"};
static float probe_volts[4];
static float vdda = 3.3f;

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
  g.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2; // J5 probes PA0-PA2 as analog
  g.Mode = GPIO_MODE_ANALOG;
  g.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &g);
  g.Pin = GPIO_PIN_1; // PB1 probe
  HAL_GPIO_Init(GPIOB, &g);
  g.Pin = GPIO_PIN_0; // DETECT
  g.Mode = GPIO_MODE_INPUT;
  g.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &g);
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

static uint16_t read_channel_avg(uint32_t channel, uint32_t sampling) {
  ADC_ChannelConfTypeDef c = {0};
  c.Channel = channel;
  c.Rank = 1;
  c.SamplingTime = sampling;
  HAL_ADC_ConfigChannel(&hadc1, &c);
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) {
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 1);
    sum += HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
  }
  return sum / 16;
}

static void measure_probes(void) {
  // Internal 1.21 V reference tells us the Black Pill's real 3.3 V, so the volts are accurate
  uint16_t vref = read_channel_avg(ADC_CHANNEL_VREFINT, ADC_SAMPLETIME_480CYCLES);
  uint16_t cal = *(volatile uint16_t *)0x1FFF7A2A; // factory VREFINT reading at 3.3 V
  if (vref > 0) vdda = 3.3f * cal / vref;
  for (int i = 0; i < 4; i++) {
    uint16_t raw = read_channel_avg(probe_channels[i], ADC_SAMPLETIME_144CYCLES);
    probe_volts[i] = vdda * raw / 4095.0f;
  }
}

static void scan(void) {
  for (uint8_t m = 0; m < 16; m++) {
    select_mux(m);
    delay_us(3);
    for (uint8_t a = 0; a < 5; a++) {
      uint16_t lo = 4095, hi = 0;
      uint32_t sum = 0;
      for (int i = 0; i < 8; i++) {
        uint16_t v = read_adc(a);
        if (v < lo) lo = v;
        if (v > hi) hi = v;
        sum += v;
      }
      value[a][m] = sum / 8;
      noise[a][m] = hi - lo;
    }
  }
}

// Check the 4 mux select pins (PB12-PB15) can each be driven high and low (finds shorts / damage)
static uint8_t check_select_pins(void) {
  uint8_t bad = 0;
  for (uint8_t p = 0; p < 16; p++) {
    select_mux(p);
    delay_us(5);
    uint8_t got = (GPIOB->IDR >> 12) & 0x0F;
    bad |= (got ^ p);
  }
  return bad;
}

static char out[3200];
static void report(void) {
  int n = 0;
  uint8_t right = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET;
  uint8_t bad_pins = check_select_pins();
  n += snprintf(out + n, sizeof out - n, "\033[2J\033[H== split65 hardware test ==  uptime %lu s\r\n", HAL_GetTick() / 1000);
  n += snprintf(out + n, sizeof out - n, "Clock : %s, core %lu MHz\r\n",
                hse_ok ? "25 MHz crystal OK" : "CRYSTAL FAILED - on internal clock (USB may be flaky)", SystemCoreClock / 1000000);
  n += snprintf(out + n, sizeof out - n, "USB   : OK (you are reading this)\r\n");
  if (bad_pins) {
    n += snprintf(out + n, sizeof out - n, "Mux select pins: PROBLEM on%s%s%s%s (shorted or damaged)\r\n",
                  bad_pins & 1 ? " PB12/S0" : "", bad_pins & 2 ? " PB13/S1" : "", bad_pins & 4 ? " PB14/S2" : "", bad_pins & 8 ? " PB15/S3" : "");
  } else {
    n += snprintf(out + n, sizeof out - n, "Mux select pins PB12-PB15: OK\r\n");
  }
  n += snprintf(out + n, sizeof out - n, "Right half (DETECT PB0): %s\r\n", right ? "CONNECTED" : "not connected");
  n += snprintf(out + n, sizeof out - n, "Black Pill 3.3V: %.2f V\r\n", vdda);
  n += snprintf(out + n, sizeof out - n, "Voltmeter (wire from a test point to a J5 pin, max 3.3 V!):\r\n ");
  for (int i = 0; i < 4; i++) n += snprintf(out + n, sizeof out - n, " %s %.2f V |", probe_names[i], probe_volts[i]);
  n += snprintf(out + n, sizeof out - n, "\r\n  (unconnected pins show random values)\r\n\r\n");
  n += snprintf(out + n, sizeof out - n, "Raw readings 0-4095 (sensor at rest ~1500-2200). * = pressed, ? = noisy, -- = no sensor fitted\r\n");
  n += snprintf(out + n, sizeof out - n, "mux:    ");
  for (int m = 0; m < 16; m++) n += snprintf(out + n, sizeof out - n, "%5d ", m);
  n += snprintf(out + n, sizeof out - n, "\r\n");
  for (int a = 0; a < 5; a++) {
    n += snprintf(out + n, sizeof out - n, "%s ", adc_names[a]);
    for (int m = 0; m < 16; m++) {
      if (m >= fitted[a]) {
        n += snprintf(out + n, sizeof out - n, "   -- ");
        continue;
      }
      char mark = ' ';
      if (noise[a][m] > 40) mark = '?';
      else if (have_baseline && baseline[a][m] > value[a][m] + 150) mark = '*';
      n += snprintf(out + n, sizeof out - n, "%5u%c", value[a][m], mark);
    }
    n += snprintf(out + n, sizeof out - n, "\r\n");
  }
  n += snprintf(out + n, sizeof out - n, "\r\nNoise (max-min of 8 reads, under ~15 is good):\r\n");
  for (int a = 0; a < 5; a++) {
    n += snprintf(out + n, sizeof out - n, "%s ", adc_names[a]);
    for (int m = 0; m < 16; m++) {
      if (m >= fitted[a]) n += snprintf(out + n, sizeof out - n, "   -- ");
      else n += snprintf(out + n, sizeof out - n, "%5u ", noise[a][m]);
    }
    n += snprintf(out + n, sizeof out - n, "\r\n");
  }
  n += snprintf(out + n, sizeof out - n, "\r\nBare Black Pill: random numbers here are normal (pins not connected).\r\nPress 'b' to re-take the 'at rest' baseline.\r\n");

  for (int i = 0; i < n;) {
    uint32_t w = tud_cdc_write(out + i, n - i);
    i += w;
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
  usb_init();
  tud_init(BOARD_TUD_RHPORT);

  uint32_t last_report = 0, last_led = 0;
  uint8_t right_last = 2;
  while (1) {
    tud_task();
    uint32_t now = HAL_GetTick();
    if (now - last_led >= (hse_ok ? 500 : 100)) {
      last_led = now;
      HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    }
    if (now - last_report >= 300) {
      last_report = now;
      scan();
      measure_probes();
      uint8_t right = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0) == GPIO_PIN_RESET;
      if (!have_baseline || right != right_last) {
        memcpy(baseline, value, sizeof baseline);
        have_baseline = 1;
        right_last = right;
      }
      if (tud_cdc_connected()) report();
    }
    if (tud_cdc_available()) {
      char c = tud_cdc_read_char();
      if (c == 'b' || c == 'B') memcpy(baseline, value, sizeof baseline);
    }
  }
}

void Error_Handler(void) {
  __disable_irq();
  while (1) {
  }
}
