# Makefile used from the project root: make -f Lab4/Makefile all
# The separate build dir allows keeping Lab3's baseline ELF intact.
TARGET = stm32-hello-wokwi
BUILD_DIR = build/lab4
FREERTOS_ROOT = firmware/Middlewares/FreeRTOS-Kernel
PREFIX = arm-none-eabi-
CC = $(PREFIX)gcc
AS = $(PREFIX)gcc -x assembler-with-cpp
CP = $(PREFIX)objcopy
SZ = $(PREFIX)size

PROJECT_SOURCES = \
Core/Src/stm32c0xx_hal_msp.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_cortex.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_rcc.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_rcc_ex.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_flash.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_flash_ex.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_gpio.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_dma.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_dma_ex.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_pwr.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_pwr_ex.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_exti.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_i2c.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_i2c_ex.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_uart.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_uart_ex.c \
Core/Src/system_stm32c0xx.c \
Core/Src/gpio.c \
Core/Src/adc.c \
Core/Src/i2c.c \
Core/Src/tim.c \
Core/Src/usart.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_adc.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_adc_ex.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_tim.c \
Drivers/STM32C0xx_HAL_Driver/Src/stm32c0xx_hal_tim_ex.c \
Core/Src/sysmem.c \
Core/Src/syscalls.c \
App/Src/heliostat_logic.c \
Platform/Src/platform_io.c \
Devices/Src/heliostat_devices.c \
Lab4/Src/lab4_main.c \
Lab4/Src/lab4_irq.c \
Lab4/Src/rtos_perf.c

KERNEL_SOURCES = \
$(FREERTOS_ROOT)/tasks.c \
$(FREERTOS_ROOT)/queue.c \
$(FREERTOS_ROOT)/list.c \
$(FREERTOS_ROOT)/portable/GCC/ARM_CM0/port.c \
$(FREERTOS_ROOT)/portable/GCC/ARM_CM0/portasm.c \
$(FREERTOS_ROOT)/portable/MemMang/heap_4.c

INCLUDES = -ICore/Inc -IDrivers/STM32C0xx_HAL_Driver/Inc \
 -IDrivers/STM32C0xx_HAL_Driver/Inc/Legacy \
 -IDrivers/CMSIS/Device/ST/STM32C0xx/Include -IDrivers/CMSIS/Include \
 -IApp/Inc -IPlatform/Inc -IDevices/Inc -ILab4/Inc \
 -I$(FREERTOS_ROOT)/include -I$(FREERTOS_ROOT)/portable/GCC/ARM_CM0

CFLAGS = -mcpu=cortex-m0plus -mthumb -DUSE_HAL_DRIVER -DSTM32C031xx \
 -Os -g -gdwarf-2 -Wall -Wextra -Wno-unused-parameter \
 -fdata-sections -ffunction-sections -fstack-usage $(EXTRA_CFLAGS) $(INCLUDES)
ASFLAGS = -mcpu=cortex-m0plus -mthumb -g
LDFLAGS = -mcpu=cortex-m0plus -mthumb -specs=nano.specs \
 -T Lab4/STM32C031xx_FLASH.ld -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref \
 -Wl,--gc-sections -Wl,--print-memory-usage -lc -lm -lnosys

# Object paths mirror source paths to avoid duplicate names.
OBJECTS = $(addprefix $(BUILD_DIR)/,$(PROJECT_SOURCES:.c=.o)) \
          $(addprefix $(BUILD_DIR)/,$(KERNEL_SOURCES:.c=.o)) \
          $(BUILD_DIR)/startup_stm32c031xx.o

.PHONY: all clean size
all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

$(BUILD_DIR)/%.o: %.c Lab4/Makefile
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -MF $(@:.o=.d) -c $< -o $@

$(BUILD_DIR)/startup_stm32c031xx.o: startup_stm32c031xx.s Lab4/Makefile
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Lab4/STM32C031xx_FLASH.ld
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SZ) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf
	$(CP) -O ihex $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf
	$(CP) -O binary -S $< $@

size:
	$(SZ) $(BUILD_DIR)/$(TARGET).elf

clean:
	rm -rf $(BUILD_DIR)

-include $(OBJECTS:.o=.d)
