################################################################################
# Makefile for SimonK ESC Firmware (C Port)
# Target: ATmega328P @ 10MHz
# Board: Schulze 40.160 ESC
################################################################################

# Project name
PROJECT = simonk_esc

# Target MCU
MCU = atmega328p

# CPU frequency (10MHz external crystal on Schulze 40.160)
F_CPU = 10000000UL

# Programmer type (USBasp is common for AVR ISP programming)
PROGRAMMER = usbasp

# Programmer port (for serial programmers, leave empty for USB)
PROG_PORT = 

# Source files
SRC_DIR = src
INC_DIR = include
BUILD_DIR = build

# C source files (add more as you implement each module)
SOURCES = \
	$(SRC_DIR)/main.c \
	$(SRC_DIR)/motor.c \
	$(SRC_DIR)/pwm.c \
	$(SRC_DIR)/rcp.c \
	$(SRC_DIR)/eeprom.c

# Object files
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

# Compiler and tools
CC = avr-gcc
OBJCOPY = avr-objcopy
OBJDUMP = avr-objdump
SIZE = avr-size
AVRDUDE = avrdude

# Compiler flags
CFLAGS = -std=gnu99
CFLAGS += -mmcu=$(MCU)
CFLAGS += -DF_CPU=$(F_CPU)
CFLAGS += -I$(INC_DIR)
CFLAGS += -Os                      # Optimize for size
CFLAGS += -Wall                    # Enable all warnings
CFLAGS += -Wextra                  # Extra warnings
CFLAGS += -Wstrict-prototypes      # Warn about missing prototypes
CFLAGS += -ffunction-sections      # Place functions in separate sections
CFLAGS += -fdata-sections          # Place data in separate sections
CFLAGS += -fshort-enums            # Use smallest possible enum type
CFLAGS += -fno-split-wide-types    # Don't split wide types across registers
CFLAGS += -g                       # Generate debug info

# Linker flags
LDFLAGS = -mmcu=$(MCU)
LDFLAGS += -Wl,--gc-sections       # Garbage collect unused sections
LDFLAGS += -Wl,-Map=$(BUILD_DIR)/$(PROJECT).map  # Generate map file

# Fuse settings for ATmega328P
# External 10MHz crystal, no clock division, BOD at 4.0V
# LFUSE: 0x3F = External crystal/resonator, slow startup
# HFUSE: 0xCA = EESAVE enabled, boot size = 512 words
# EFUSE: 0xFD = BOD level 4.0V
LFUSE = 0x3F
HFUSE = 0xCA
EFUSE = 0xFD

################################################################################
# Targets
################################################################################

.PHONY: all clean flash fuses size info help

# Default target - build hex file
all: $(BUILD_DIR) $(BUILD_DIR)/$(PROJECT).hex $(BUILD_DIR)/$(PROJECT).eep

# Create build directory
$(BUILD_DIR):
	@echo "Creating build directory..."
	@mkdir -p $(BUILD_DIR)

# Compile C files to object files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@echo "Compiling $<..."
	@$(CC) $(CFLAGS) -c $< -o $@

# Link object files to ELF
$(BUILD_DIR)/$(PROJECT).elf: $(OBJECTS)
	@echo "Linking $@..."
	@$(CC) $(LDFLAGS) $(OBJECTS) -o $@

# Create hex file from ELF
$(BUILD_DIR)/$(PROJECT).hex: $(BUILD_DIR)/$(PROJECT).elf
	@echo "Creating hex file..."
	@$(OBJCOPY) -O ihex -R .eeprom $< $@
	@echo ""
	@echo "===== Build Summary ====="
	@$(SIZE) --mcu=$(MCU) --format=avr $<
	@echo "========================="
	@echo ""

# Create EEPROM hex file
$(BUILD_DIR)/$(PROJECT).eep: $(BUILD_DIR)/$(PROJECT).elf
	@echo "Creating EEPROM file..."
	@$(OBJCOPY) -j .eeprom --set-section-flags=.eeprom="alloc,load" \
		--change-section-lma .eeprom=0 -O ihex $< $@

# Flash program to MCU
flash: $(BUILD_DIR)/$(PROJECT).hex
	@echo "Flashing program to MCU..."
	$(AVRDUDE) -c $(PROGRAMMER) -p $(MCU) $(if $(PROG_PORT),-P $(PROG_PORT)) \
		-U flash:w:$(BUILD_DIR)/$(PROJECT).hex:i

# Flash with EEPROM preservation
flash-preserve-eeprom: $(BUILD_DIR)/$(PROJECT).hex
	@echo "Flashing program (preserving EEPROM)..."
	$(AVRDUDE) -c $(PROGRAMMER) -p $(MCU) $(if $(PROG_PORT),-P $(PROG_PORT)) \
		-U flash:w:$(BUILD_DIR)/$(PROJECT).hex:i \
		-U eeprom:w:$(BUILD_DIR)/$(PROJECT).eep:i

# Program fuses
fuses:
	@echo "Programming fuses..."
	@echo "LFUSE: $(LFUSE)"
	@echo "HFUSE: $(HFUSE)"
	@echo "EFUSE: $(EFUSE)"
	$(AVRDUDE) -c $(PROGRAMMER) -p $(MCU) $(if $(PROG_PORT),-P $(PROG_PORT)) \
		-U lfuse:w:$(LFUSE):m \
		-U hfuse:w:$(HFUSE):m \
		-U efuse:w:$(EFUSE):m

# Read fuses
read-fuses:
	@echo "Reading fuses..."
	$(AVRDUDE) -c $(PROGRAMMER) -p $(MCU) $(if $(PROG_PORT),-P $(PROG_PORT)) \
		-U lfuse:r:-:h \
		-U hfuse:r:-:h \
		-U efuse:r:-:h

# Show size information
size: $(BUILD_DIR)/$(PROJECT).elf
	@echo ""
	@echo "===== Memory Usage ====="
	@$(SIZE) --mcu=$(MCU) --format=avr $<
	@echo "========================"

# Show detailed info
info: $(BUILD_DIR)/$(PROJECT).elf
	@echo ""
	@echo "===== Section Sizes ====="
	@$(SIZE) -A $<
	@echo ""
	@echo "===== Symbol Table ====="
	@$(OBJDUMP) -t $< | grep " [gw] " | sort
	@echo ""

# Generate disassembly
disasm: $(BUILD_DIR)/$(PROJECT).elf
	@echo "Generating disassembly..."
	@$(OBJDUMP) -d -S $< > $(BUILD_DIR)/$(PROJECT).lss

# Clean build files
clean:
	@echo "Cleaning build files..."
	@rm -rf $(BUILD_DIR)

# Help
help:
	@echo "SimonK ESC Firmware (C Port) - Build System"
	@echo ""
	@echo "Targets:"
	@echo "  all                     - Build hex file (default)"
	@echo "  flash                   - Flash program to MCU"
	@echo "  flash-preserve-eeprom   - Flash program, preserve EEPROM"
	@echo "  fuses                   - Program fuse bits"
	@echo "  read-fuses              - Read current fuse values"
	@echo "  size                    - Show memory usage"
	@echo "  info                    - Show detailed build info"
	@echo "  disasm                  - Generate disassembly listing"
	@echo "  clean                   - Remove build files"
	@echo "  help                    - Show this help"
	@echo ""
	@echo "Configuration:"
	@echo "  MCU:        $(MCU)"
	@echo "  F_CPU:      $(F_CPU) Hz"
	@echo "  Programmer: $(PROGRAMMER)"
	@echo ""
	@echo "Fuse Settings:"
	@echo "  LFUSE: $(LFUSE) - External crystal, slow startup"
	@echo "  HFUSE: $(HFUSE) - EESAVE enabled, boot size 512 words"
	@echo "  EFUSE: $(EFUSE) - BOD level 4.0V"
	@echo ""

# Dependencies
-include $(OBJECTS:.o=.d)

# Generate dependency files
$(BUILD_DIR)/%.d: $(SRC_DIR)/%.c
	@$(CC) $(CFLAGS) -MM -MT $(BUILD_DIR)/$*.o $< -MF $@
