# Bare-metal UART shell for ATmega328P (Arduino Uno)

MCU      := atmega328p
F_CPU    := 16000000UL
TARGET   := shell
BUILD    := build
SRC      := $(wildcard src/*.c)
OBJ      := $(patsubst src/%.c,$(BUILD)/%.o,$(SRC))

CC       := avr-gcc
OBJCOPY  := avr-objcopy
SIZE     := avr-size

CFLAGS   := -mmcu=$(MCU) -DF_CPU=$(F_CPU) -std=c99 -Os \
            -Wall -Wextra -Werror=implicit-function-declaration \
            -ffunction-sections -fdata-sections
LDFLAGS  := -mmcu=$(MCU) -Wl,--gc-sections

# Serial port of a real Uno, e.g. make flash PORT=/dev/cu.usbmodem1101
PORT     ?= /dev/cu.usbmodem*

.PHONY: all size flash test test-unit test-sim clean

all: $(BUILD)/$(TARGET).hex size

$(BUILD)/%.o: src/%.c src/*.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJ)
	$(CC) $(LDFLAGS) $^ -o $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

$(BUILD):
	mkdir -p $(BUILD)

# text = flash; data + bss = static RAM (out of 2048 bytes)
size: $(BUILD)/$(TARGET).elf
	$(SIZE) $<

flash: $(BUILD)/$(TARGET).hex
	avrdude -c arduino -p m328p -P $(PORT) -b 115200 -U flash:w:$<:i

# End-to-end test against Wokwi (simulator running) or a real board.
test:
	python3 tests/test_shell.py

# ---- host tests ---------------------------------------------------------
# Unit tests compile src/*.c with the host compiler and fake registers
# (tests/unit/stubs), so no AVR or simulator is needed.
HOSTCC     ?= cc
UNIT_SRC   := $(wildcard tests/unit/test_*.c)
UNIT_BIN   := $(patsubst tests/unit/%.c,$(BUILD)/unit/%,$(UNIT_SRC))

$(BUILD)/unit/%: tests/unit/%.c tests/unit/test.h $(wildcard src/*.c src/*.h tests/unit/stubs/*/*.h) | $(BUILD)
	@mkdir -p $(BUILD)/unit
	$(HOSTCC) -std=c99 -Wall -Wextra -DHOST_TEST -DF_CPU=16000000UL -Itests/unit/stubs -Isrc $< -o $@

test-unit: $(UNIT_BIN)
	@for t in $(UNIT_BIN); do echo "== $$t"; $$t || exit 1; done

# Simulator tests run the real firmware ELF in simavr (instruction accurate,
# simulated time, deterministic). Needs simavr + libelf.
SIMAVR_PREFIX ?= $(shell brew --prefix 2>/dev/null || echo /usr)

$(BUILD)/simrun: tests/sim/simrun.c | $(BUILD)
	$(HOSTCC) -std=gnu99 -Wall -Wextra -I$(SIMAVR_PREFIX)/include -L$(SIMAVR_PREFIX)/lib $< -o $@ -lsimavr -lelf -lm

test-sim: $(BUILD)/shell.elf $(BUILD)/simrun
	@for t in tests/sim/test_*.py; do python3 $$t || exit 1; done

clean:
	rm -rf $(BUILD)
