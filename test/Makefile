# Host-side tests for the pure logic. Needs only a C++ compiler and make.
# Usage: make -C test        (builds into test/build/ and runs)
CXX ?= c++
SKETCH := ../Teensy_RGB_LED
CXXFLAGS := -std=c++11 -Wall -Wextra -Werror -O1 -g -I$(SKETCH) -I.
SRC := $(SKETCH)/Button.cpp $(SKETCH)/Pot.cpp $(SKETCH)/Color.cpp \
       $(SKETCH)/Leds.cpp $(SKETCH)/Programs.cpp $(SKETCH)/NightLight.cpp $(SKETCH)/ColourStudio.cpp $(SKETCH)/Dice.cpp $(SKETCH)/SafeCracker.cpp $(SKETCH)/Synth.cpp $(SKETCH)/SynthSounds.cpp $(SKETCH)/Rhythm.cpp $(SKETCH)/RhythmPatterns.cpp $(SKETCH)/Random.cpp $(SKETCH)/App.cpp \
       $(SKETCH)/AudioCore.cpp $(SKETCH)/AudioPower.cpp $(SKETCH)/Audio.cpp $(SKETCH)/AudioDriver.cpp $(SKETCH)/Sounds.cpp $(SKETCH)/PotTest.cpp \
       hal_mock.cpp audio_hw_mock.cpp test_main.cpp test_button.cpp test_pot.cpp test_color.cpp test_app.cpp test_audio.cpp test_night.cpp test_studio.cpp test_dice.cpp test_safe.cpp test_synth.cpp test_rhythm.cpp test_pottest.cpp

build/tests: $(SRC) $(wildcard $(SKETCH)/*.h) $(wildcard *.h)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRC) -o $@

# The real AVR glue (Audio_avr.cpp), compiled against stub registers, once with
# the audio enabled (LED 1 blue on pin 15) and once disabled (pin 9).
GLUE_FLAGS := -std=c++11 -Wall -Wextra -Werror -O1 -g -D__AVR__ -Iavr_stub -I$(SKETCH) -I.
GLUE_SRC := test_glue.cpp $(SKETCH)/Audio_avr.cpp $(SKETCH)/AudioCore.cpp $(SKETCH)/AudioPower.cpp \
            $(SKETCH)/Audio.cpp $(SKETCH)/AudioDriver.cpp

build/glue_enabled: $(GLUE_SRC) $(wildcard $(SKETCH)/*.h) $(wildcard avr_stub/avr/*.h)
	mkdir -p build
	$(CXX) $(GLUE_FLAGS) -DLED1_BLUE_PIN=15 $(GLUE_SRC) -o $@

build/glue_disabled: $(GLUE_SRC) $(wildcard $(SKETCH)/*.h) $(wildcard avr_stub/avr/*.h)
	mkdir -p build
	$(CXX) $(GLUE_FLAGS) -DLED1_BLUE_PIN=9 $(GLUE_SRC) -o $@

.PHONY: test clean
test: build/tests build/glue_enabled build/glue_disabled
	./build/tests
	./build/glue_enabled
	./build/glue_disabled

clean:
	rm -rf build

.DEFAULT_GOAL := test
