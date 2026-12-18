# Shared HAL/CMSIS/TinyUSB live in ../../../../firmware/lib
LIB ?= ../../../../firmware/lib

TARGET = split65_right
BUILD = build
CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE = arm-none-eabi-size

HAL = $(LIB)/Drivers/STM32F4xx_HAL_Driver/Src
HAL_SRCS = $(HAL)/stm32f4xx_hal.c $(HAL)/stm32f4xx_hal_cortex.c $(HAL)/stm32f4xx_hal_rcc.c \
  $(HAL)/stm32f4xx_hal_rcc_ex.c $(HAL)/stm32f4xx_hal_gpio.c $(HAL)/stm32f4xx_hal_adc.c \
  $(HAL)/stm32f4xx_hal_adc_ex.c $(HAL)/stm32f4xx_hal_flash.c $(HAL)/stm32f4xx_hal_flash_ex.c \
  $(HAL)/stm32f4xx_hal_pwr.c $(HAL)/stm32f4xx_hal_pwr_ex.c $(HAL)/stm32f4xx_hal_dma.c \
  $(HAL)/stm32f4xx_hal_pcd.c $(HAL)/stm32f4xx_hal_pcd_ex.c $(HAL)/stm32f4xx_ll_usb.c \
  $(HAL)/stm32f4xx_hal_i2c.c $(HAL)/stm32f4xx_hal_exti.c

TUSB = $(LIB)/tinyusb/src
TUSB_SRCS = $(TUSB)/tusb.c $(TUSB)/common/tusb_fifo.c $(TUSB)/device/usbd.c $(TUSB)/device/usbd_control.c \
  $(TUSB)/class/hid/hid_device.c $(TUSB)/class/vendor/vendor_device.c $(TUSB)/class/cdc/cdc_device.c \
  $(TUSB)/portable/synopsys/dwc2/dcd_dwc2.c $(TUSB)/portable/synopsys/dwc2/dwc2_common.c

APP_SRCS = $(wildcard Core/Src/*.c)
SRCS = $(APP_SRCS) $(HAL_SRCS) $(TUSB_SRCS)
ASRCS = Core/Startup/startup_stm32f411ceux.s

INCS = -ICore/Inc -I$(LIB)/Drivers/STM32F4xx_HAL_Driver/Inc -I$(LIB)/Drivers/CMSIS/Device/ST/STM32F4xx/Include \
  -I$(LIB)/Drivers/CMSIS/Include -I$(TUSB)

MCU = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
CFLAGS = $(MCU) -DUSE_HAL_DRIVER -DSTM32F411xE $(INCS) -O2 -g -Wall -Wno-unused -ffunction-sections -fdata-sections -std=gnu11
LDFLAGS = $(MCU) -TSTM32F411CEUX_FLASH.ld -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map --specs=nano.specs --specs=nosys.specs -lc -lm -u _printf_float

OBJS = $(addprefix $(BUILD)/,$(patsubst $(LIB)/%,lib/%,$(SRCS:.c=.o))) $(addprefix $(BUILD)/,$(ASRCS:.s=.o))

all: $(BUILD)/$(TARGET).bin

$(BUILD)/lib/%.o: $(LIB)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(MCU) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary -R .user_data $< $@
	$(OBJCOPY) -O ihex -R .user_data $< $(BUILD)/$(TARGET).hex

clean:
	rm -rf $(BUILD)
