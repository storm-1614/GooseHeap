MAKEFLAGS += -r
MCU = atmega328p
F_CPU = 16000000UL
PORT = /dev/ttyUSB0
BAUD = 115200
DEFAULT_SKETCH = application/EchoNest/EchoNest.cpp
SKETCH = $(DEFAULT_SKETCH)
MODE = uno
ifneq ($(MODE),uno)
ifneq ($(MODE),shell)
$(error MODE must be uno or shell)
endif
endif
ifneq ($(SKETCH),$(DEFAULT_SKETCH))
APP_DIR = /$(basename $(notdir $(SKETCH)))
endif
BUILD = build/$(MODE)$(APP_DIR)

CC = avr-gcc
CXX = avr-g++
FLAGS = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -Wall -Wextra -g -I. \
        -ffunction-sections -fdata-sections -MMD -MP
CXXFLAGS = $(FLAGS) -std=gnu++11 -fno-exceptions -fno-rtti
C_SRC = main.c timer/timer.c task/task.c kernel/port.c kernel/mutex.c kernel/panic.c kernel/reboot.c  $(wildcard drivers/*/*.c)

ifeq ($(MODE),shell)
C_SRC += shell/shell.c application/demo.c
else
#APP_NAME = $(basename $(notdir $(SKETCH)))
APP_NAME = ent
FLAGS += -Iarduino -Iarduino/core -Ilibraries -DGOOSE_ARDUINO -DAPP_NAME='"$(APP_NAME)"' \
         -DARDUINO=10819 -DARDUINO_ARCH_AVR -DARDUINO_AVR_UNO
C_SRC += $(wildcard arduino/*.c arduino/core/*.c)
ASM_OBJ = $(BUILD)/arduino/core/wiring_pulse_asm.o
CPP_SRC = $(wildcard drivers/*/*.cpp arduino/*.cpp arduino/core/*.cpp libraries/*.cpp) application/led_strip/led_strip.cpp application/esp_bridge/esp_bridge.cpp
ifeq ($(suffix $(SKETCH)),.ino)
INO_OBJ = $(BUILD)/application.o
else
CPP_SRC += $(SKETCH)
endif
ifeq ($(SKETCH),$(DEFAULT_SKETCH))
FLAGS += -DGOOSE_SHELL
C_SRC += shell/shell.c console/console.c
endif
FLAGS += -DGOOSE_TIMER1_PWM
endif

OBJ = $(addprefix $(BUILD)/,$(C_SRC:.c=.o) $(CPP_SRC:.cpp=.o)) $(INO_OBJ) $(ASM_OBJ)
ELF = $(BUILD)/main.elf

.PHONY: all firmware shell flash size clean
all: main.hex
.PHONY: FORCE main.elf
FORCE:
firmware: $(ELF)

$(BUILD)/arduino/core/wiring_pulse_asm.o: arduino/core/wiring_pulse.S Makefile
	@mkdir -p $(@D)
	$(CC) $(FLAGS) -c $< -o $@

$(BUILD)/%.o: %.c Makefile
	@mkdir -p $(@D)
	$(CC) $(FLAGS) -c $< -o $@

$(BUILD)/%.o: %.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/application.o: $(SKETCH) Makefile FORCE
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -include Arduino.h -x c++ -c "$<" -o $@

$(ELF): $(OBJ)
	$(CXX) -mmcu=$(MCU) -Wl,--gc-sections $^ -o $@
	avr-size $@

-include $(OBJ:.o=.d)

main.elf: $(ELF)
	cp $< $@

main.hex: main.elf
	avr-objcopy -O ihex -R .eeprom $< $@

flash: main.hex
	avrdude -p $(MCU) -c arduino -P $(PORT) -b $(BAUD) -D -U flash:w:$<:i

size: main.elf
	avr-size $<

shell:
	$(MAKE) MODE=shell SKETCH=$(DEFAULT_SKETCH) firmware

clean:
	rm -rf build/uno build/shell main.elf main.hex
