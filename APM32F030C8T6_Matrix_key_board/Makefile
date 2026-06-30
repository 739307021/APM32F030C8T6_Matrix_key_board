# ==============================================================================
# Makefile for APM32F030C8T6 Matrix Key Board
# ARM GCC Toolchain
# ==============================================================================

# --- Toolchain Configuration ---
TARGET = APM32F030C8T6_Matrix_key_board
TOOLCHAIN ?= arm-none-eabi-

CC      = $(TOOLCHAIN)gcc
AS      = $(TOOLCHAIN)gcc -x assembler-with-cpp
CP      = $(TOOLCHAIN)objcopy
SZ      = $(TOOLCHAIN)size
HEX     = $(CP) -O ihex
BIN     = $(CP) -O binary -S

# --- Directories ---
BUILD_DIR   = build
SRC_DIR     = Src
INC_DIR     = Inc
DRV_DIR     = Drivers
HAL_DIR     = $(DRV_DIR)/STM32F0xx_HAL_Driver/Src
CMSIS_DIR   = $(DRV_DIR)/CMSIS

# --- CPU Configuration ---
CPU         = -mcpu=cortex-m0
FPU         = 
FLOAT-ABI   = 

# --- Compiler Flags ---
# Define: STM32F030x8, USE_HAL_DRIVER
AS_DEFS     = 
C_DEFS       = \
-DSTM32F030x8 \
-DUSE_HAL_DRIVER

# Include paths
AS_INCLUDES = \
-I$(INC_DIR)

C_INCLUDES  = \
-I$(INC_DIR) \
-I$(HAL_DIR)/../Inc \
-I$(HAL_DIR)/../Inc/Legacy \
-I$(CMSIS_DIR)/Device/ST/STM32F0xx/Include \
-I$(CMSIS_DIR)/Include

# Compile flags
CFLAGS      = $(CPU) -mthumb $(FPU) $(FLOAT-ABI) -specs=nano.specs -specs=nosys.specs
CFLAGS     += -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers
CFLAGS     += -Os -g -ffunction-sections -fdata-sections -fno-common
CFLAGS     += $(C_DEFS) $(C_INCLUDES)

ASFLAGS     = $(CPU) -mthumb $(FPU) $(FLOAT-ABI) $(AS_DEFS) $(AS_INCLUDES)

# Linker flags
LDSCRIPT    = STM32F030C8Tx_FLASH.ld
LDFLAGS     = $(CPU) -mthumb $(FPU) $(FLOAT-ABI) -specs=nano.specs -specs=nosys.specs
LDFLAGS    += -T$(LDSCRIPT) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref
LDFLAGS    += -Wl,--gc-sections -Wl,--print-memory-usage

# --- Source Files ---

# Startup file (GCC version)
ASM_SOURCES = \
$(CMSIS_DIR)/Device/ST/STM32F0xx/Source/Templates/gcc/startup_stm32f030x8.s

# User application sources
C_SOURCES  = \
$(SRC_DIR)/main.c \
$(SRC_DIR)/stm32f0xx_it.c \
$(SRC_DIR)/stm32f0xx_hal_msp.c \
$(SRC_DIR)/system_stm32f0xx.c \
$(SRC_DIR)/delay.c \
$(SRC_DIR)/uartcomm.c \
$(SRC_DIR)/ir_receiver.c \
$(SRC_DIR)/keyInterface.c \
$(SRC_DIR)/matrix_board.c \
$(SRC_DIR)/matrix_gui.c \
$(SRC_DIR)/Lcd_Driver.c \
$(SRC_DIR)/GUI.c \
$(SRC_DIR)/ugui.c \
$(SRC_DIR)/menu_window.c \
$(SRC_DIR)/setip_window.c \
$(SRC_DIR)/lang_window.c \
$(SRC_DIR)/QDTFT_demo.c \
$(SRC_DIR)/strings.c \
$(SRC_DIR)/keypad.c \
$(SRC_DIR)/encoder.c \
$(SRC_DIR)/tca9535.c \
$(SRC_DIR)/auto_lock_window.c \
$(SRC_DIR)/layer_window.c \
$(SRC_DIR)/scene_window.c

# HAL Driver sources (only those used by the project)
C_SOURCES += \
$(HAL_DIR)/stm32f0xx_hal.c \
$(HAL_DIR)/stm32f0xx_hal_spi.c \
$(HAL_DIR)/stm32f0xx_hal_spi_ex.c \
$(HAL_DIR)/stm32f0xx_hal_tim.c \
$(HAL_DIR)/stm32f0xx_hal_tim_ex.c \
$(HAL_DIR)/stm32f0xx_hal_uart.c \
$(HAL_DIR)/stm32f0xx_hal_uart_ex.c \
$(HAL_DIR)/stm32f0xx_hal_rcc.c \
$(HAL_DIR)/stm32f0xx_hal_rcc_ex.c \
$(HAL_DIR)/stm32f0xx_hal_i2c.c \
$(HAL_DIR)/stm32f0xx_hal_i2c_ex.c \
$(HAL_DIR)/stm32f0xx_hal_gpio.c \
$(HAL_DIR)/stm32f0xx_hal_dma.c \
$(HAL_DIR)/stm32f0xx_hal_cortex.c \
$(HAL_DIR)/stm32f0xx_hal_pwr.c \
$(HAL_DIR)/stm32f0xx_hal_pwr_ex.c \
$(HAL_DIR)/stm32f0xx_hal_flash.c \
$(HAL_DIR)/stm32f0xx_hal_flash_ex.c

# --- Generate object file lists ---
OBJECTS  = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

# --- Build Targets ---

.PHONY: all clean flash info

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

# Create build directory
$(BUILD_DIR):
	@if not exist $(BUILD_DIR) mkdir $(BUILD_DIR)

# Compile C sources
$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	@echo "  CC    $<"
	@$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

# Assemble ASM sources
$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	@echo "  AS    $<"
	@$(AS) -c $(ASFLAGS) $< -o $@

# Link
$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	@echo "  LD    $@"
	@$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	@$(SZ) $@

# Create hex file
$(BUILD_DIR)/$(TARGET).hex: $(BUILD_DIR)/$(TARGET).elf
	@echo "  HEX   $@"
	@$(HEX) $< $@

# Create binary file
$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	@echo "  BIN   $@"
	@$(BIN) $< $@

clean:
	@if exist $(BUILD_DIR) rmdir /s /q $(BUILD_DIR)
	@echo "Clean complete."

info:
	@echo "============================================"
	@echo "  APM32F030C8T6 Matrix Key Board"
	@echo "  ARM GCC Build System"
	@echo "============================================"
	@echo "  Target  : $(TARGET)"
	@echo "  MCU     : Cortex-M0+ (STM32F030x8)"
	@echo "  Flash   : 64 KB"
	@echo "  RAM     : 8 KB"
	@echo "  Toolchain: $(TOOLCHAIN)"
	@echo "============================================"

# Flash using serial bootloader (Python script)
# Requires: pip install pyserial
# Usage:   make flash PORT=COM3
PORT ?= COM3
flash: $(BUILD_DIR)/$(TARGET).hex
	@echo "Flashing via serial bootloader on $(PORT)..."
	@echo "Make sure BOOT0=HIGH, then reset the MCU."
	@python flash_stm32.py $(BUILD_DIR)/$(TARGET).hex $(PORT)

# Flash using ST-Link via OpenOCD (default ST-Link method)
flash-stlink: $(BUILD_DIR)/$(TARGET).elf
	@echo "Flashing via ST-Link (OpenOCD)..."
	openocd -f interface/stlink.cfg -f target/stm32f0x.cfg -c "program $(BUILD_DIR)/$(TARGET).elf verify reset exit"

# Flash using OpenOCD (same as flash-stlink)
flash-openocd: flash-stlink
