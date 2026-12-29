FQBN      := esp8266:esp8266:d1_mini
SKETCH    := HomeStatusReader.ino
BUILD_DIR := build
ARDUINO_CLI := /home/n/bin/arduino-cli
JSON_INC  ?= /home/n/Arduino/libraries/ArduinoJson/src
PORT      ?= /dev/ttyUSB0
BAUD      ?= 460800

.PHONY: all build clean test flash

all: build

build:
	$(ARDUINO_CLI) compile --fqbn $(FQBN) --output-dir $(BUILD_DIR) --build-property "compiler.cpp.extra_flags=-I include" $(SKETCH)

clean:
	rm -f $(BUILD_DIR)/*.bin $(BUILD_DIR)/*.elf $(BUILD_DIR)/*.map

test:
	$(MAKE) -C test test JSON_INC="$(JSON_INC)"

flash:
	python3 -m esptool --port $(PORT) --baud $(BAUD) write-flash 0x0 $(BUILD_DIR)/HomeStatusReader.ino.bin
