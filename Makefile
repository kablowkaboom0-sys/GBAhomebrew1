DEVKITARM ?= $(DEVKITPRO)/devkitARM
PREFIX := $(DEVKITARM)/bin/arm-none-eabi-
CC := $(PREFIX)gcc
OBJCOPY := $(PREFIX)objcopy
TARGET := midnight_touge
BUILD := build
CFLAGS := -g -Wall -O2 -mthumb -mthumb-interwork -mcpu=arm7tdmi -ffast-math -fno-strict-aliasing -std=gnu11
LDFLAGS := -specs=gba.specs -Wl,--gc-sections
LIBS := -lgba
SOURCES := src/main.c
OBJECTS := $(patsubst src/%.c,$(BUILD)/%.o,$(SOURCES))

.PHONY: all clean
all: $(TARGET).gba

$(TARGET).elf: $(OBJECTS)
	$(CC) $(LDFLAGS) $(OBJECTS) $(LIBS) -o $@

$(TARGET).gba: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/%.o: src/%.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -I$(DEVKITPRO)/libgba/include -c $< -o $@

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).gba
