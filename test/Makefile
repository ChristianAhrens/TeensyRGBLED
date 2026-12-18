# Host-side tests for the pure logic. Needs only a C++ compiler and make.
# Usage: make -C test        (builds into test/build/ and runs)
CXX ?= c++
SKETCH := ../Teensy_RGB_LED
CXXFLAGS := -std=c++11 -Wall -Wextra -Werror -O1 -g -I$(SKETCH) -I.
SRC := $(SKETCH)/Button.cpp $(SKETCH)/Pot.cpp $(SKETCH)/Color.cpp \
       $(SKETCH)/Leds.cpp $(SKETCH)/Programs.cpp $(SKETCH)/App.cpp \
       $(SKETCH)/AudioCore.cpp $(SKETCH)/AudioPower.cpp $(SKETCH)/Audio.cpp $(SKETCH)/Sounds.cpp \
       hal_mock.cpp test_main.cpp test_button.cpp test_pot.cpp test_color.cpp test_app.cpp test_audio.cpp

build/tests: $(SRC) $(wildcard $(SKETCH)/*.h) $(wildcard *.h)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRC) -o $@

.PHONY: test clean
test: build/tests
	./build/tests

clean:
	rm -rf build

.DEFAULT_GOAL := test
