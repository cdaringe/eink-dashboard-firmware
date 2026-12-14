.DEFAULT_GOAL := compile

CLI_VERSION := 1.6.0
CORE := Inkplate_Boards:esp32@8.1.0
LIBRARIES := InkplateLibrary@11.2.3 ArduinoJson@6.21.5
FQBN := Inkplate_Boards:esp32:Inkplate10V2
SKETCH := eink-dashboard-firmware
CONFIG := $(SKETCH)/inkconfig.h
TOOLS := $(CURDIR)/.toolchain
CLI := $(TOOLS)/arduino-cli
BUILD := $(TOOLS)/build/Inkplate10V2
OS := $(shell uname -s)
ARCH := $(shell uname -m | sed 's/^x86_64$$/64bit/;s/^aarch64$$/ARM64/;s/^arm64$$/ARM64/')
CLI_URL := https://downloads.arduino.cc/arduino-cli/arduino-cli_$(CLI_VERSION)_$(OS)_$(ARCH).tar.gz

export ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS := https://raw.githubusercontent.com/SolderedElectronics/Dasduino-Board-Definitions-for-Arduino-IDE/master/package_Dasduino_Boards_index.json
export ARDUINO_DIRECTORIES_DATA := $(TOOLS)/data
export ARDUINO_DIRECTORIES_DOWNLOADS := $(TOOLS)/downloads
export ARDUINO_DIRECTORIES_USER := $(TOOLS)/user
export ARDUINO_BUILD_CACHE_PATH := $(TOOLS)/cache

.PHONY: toolchain refresh compile upload ports test

toolchain: $(TOOLS)/.installed

refresh:
	$(MAKE) -B toolchain

$(CLI): Makefile
	mkdir -p "$(TOOLS)"
	curl -fsSL --retry 3 "$(CLI_URL)" -o "$(TOOLS)/cli.tar.gz"
	tar -xzf "$(TOOLS)/cli.tar.gz" -C "$(TOOLS)" arduino-cli
	touch "$@"

$(TOOLS)/.installed: $(CLI)
	$(CLI) core update-index
	$(CLI) lib update-index
	$(CLI) core install $(CORE)
	$(CLI) lib install $(LIBRARIES)
	touch "$@"

$(CONFIG):
	cp "$@.example" "$@"
	@echo "Created $@. Set your WiFi and dashboard settings before uploading."

compile: $(CONFIG) toolchain
	$(CLI) compile --fqbn "$(FQBN)" --build-path "$(BUILD)" $(SKETCH)

ports: toolchain
	$(CLI) board list

upload: compile
	@test -n "$(PORT)" || { echo "Specify PORT, e.g. make upload PORT=/dev/ttyUSB0. Run make ports to list devices."; exit 1; }
	@if cmp -s "$(CONFIG)" "$(CONFIG).example"; then echo "Configure $(CONFIG) before uploading."; exit 1; fi
	$(CLI) upload --fqbn "$(FQBN)" --port "$(PORT)" --build-path "$(BUILD)" $(SKETCH)

test:
	mkdir -p "$(TOOLS)/tests"
	cp $(SKETCH)/battery.h "$(TOOLS)/tests/"
	cp $(CONFIG).example "$(TOOLS)/tests/inkconfig.h"
	$(CXX) -std=c++11 -I"$(TOOLS)/tests" tests/battery.cpp -o "$(TOOLS)/tests/battery"
	"$(TOOLS)/tests/battery"
	$(CXX) -std=c++11 -I$(SKETCH) tests/menu_navigation.cpp -o "$(TOOLS)/tests/menu_navigation"
	"$(TOOLS)/tests/menu_navigation"

.PHONY: test-loop
test-loop: compile
	mkdir -p "$(TOOLS)/tests/loop"
	cp $(addprefix $(SKETCH)/,battery.h dashboard.h menu_navigation.h menu_view.h inkconfig.cpp) "$(BUILD)/sketch/$(SKETCH).ino.cpp" "$(TOOLS)/tests/loop/"
	cp $(CONFIG).example "$(TOOLS)/tests/loop/inkconfig.h"
	$(CXX) -std=c++11 -DARDUINO_INKPLATE10V2 -Itests/device -I"$(TOOLS)/tests/loop" \
		-I"$(ARDUINO_DIRECTORIES_USER)/libraries/ArduinoJson/src" tests/dashboard_loop.cpp -o "$(TOOLS)/tests/dashboard_loop"
	"$(TOOLS)/tests/dashboard_loop"
