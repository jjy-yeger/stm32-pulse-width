# =====================================================================
# CourseDesign : pulse width meter  (STM32F429ZI, Nucleo-144)
# Variant 7 -- TIM2 PWM source, TIM4 input capture, ADC1 potentiometer
# Bare metal (registers + CMSIS), no STM32CubeMX
# Compiler: arm-none-eabi-gcc  |  Build: make  |  Flash: openocd (ST-Link)
# =====================================================================

# ---- Project name ----
TARGET = CourseDesign

# ---- Library roots (CMSIS is self-contained inside cmsis/) ----
CMSIS_DIR = cmsis/core
DEVICE_DIR = cmsis/device

# ---- Source files ----
C_SOURCES = \
  Core/Src/main.c \
  Core/Src/init.c \
  Core/Src/system_stm32f4xx.c

ASM_SOURCES = \
  cmsis/startup_stm32f429xx.s

# ---- Header search paths ----
C_INCLUDES = \
  -ICore/Inc \
  -I$(CMSIS_DIR) \
  -I$(DEVICE_DIR)

# ---- Compiler / linker ----
PREFIX = arm-none-eabi-
CC = $(PREFIX)gcc
AS = $(PREFIX)gcc
LD = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
OBJDUMP = $(PREFIX)objdump
SIZE = $(PREFIX)size
# openocd uses an absolute path so it does not depend on PATH
OPENOCD = $(OPENOCD_DIR)/openocd
OPENOCD_DIR = D:/STM32环境/xpack-openocd-0.12.0-7/bin

# ---- Compiler options ----
CPU = -mcpu=cortex-m4 -mthumb
FPU = -mfpu=fpv4-sp-d16 -mfloat-abi=hard
MCU = $(CPU) -mthumb $(FPU) -mthumb-interwork

CFLAGS = $(MCU) -std=gnu11 -Wall -O2 -g3 -ffunction-sections -fdata-sections
CFLAGS += -DSTM32F429xx
CFLAGS += $(C_INCLUDES)

ASFLAGS = $(MCU) -x assembler-with-cpp

LDFLAGS = $(MCU) -T STM32F429ZITx_FLASH.ld
LDFLAGS += -Wl,--gc-sections -Wl,-Map=$(TARGET).map -Wl,--print-memory-usage

# ---- Object files ----
BUILD_DIR = build

OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

# =====================================================================
.PHONY: all flash clean size

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin size

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(ASFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR):
	mkdir -p $@

size: $(BUILD_DIR)/$(TARGET).elf
	$(SIZE) $<

# ---- Flash through the on-board ST-Link of Nucleo-144 ----
OPENOCD_SCRIPTS = D:/STM32环境/xpack-openocd-0.12.0-7/openocd/scripts
flash: $(BUILD_DIR)/$(TARGET).elf
	$(OPENOCD) -s $(OPENOCD_SCRIPTS) -f interface/stlink.cfg -f target/stm32f4x.cfg \
	  -c "transport select swd" \
	  -c "program $(BUILD_DIR)/$(TARGET).elf verify reset exit"

clean:
	rm -rf $(BUILD_DIR)
