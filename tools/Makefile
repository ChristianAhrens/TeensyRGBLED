# Host tools. Needs only a C++ compiler and make.
#   make -C tools sounds           render every sound to tools/build/sounds/*.wav
#   make -C tools sounds-speaker   the same, with a rough tiny-speaker imitation (high-pass 500 Hz)
# Then listen, for example:  afplay tools/build/sounds/all.wav
CXX ?= c++
SKETCH := ../Teensy_RGB_LED
CXXFLAGS := -std=c++11 -Wall -Wextra -Werror -O1 -I$(SKETCH)

SOURCES := render_sounds.cpp $(SKETCH)/AudioCore.cpp $(SKETCH)/Sounds.cpp $(SKETCH)/SynthSounds.cpp $(SKETCH)/GroovePatterns.cpp

build/render_sounds: $(SOURCES) $(wildcard $(SKETCH)/*.h)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@

.PHONY: sounds sounds-speaker clean
sounds: build/render_sounds
	mkdir -p build/sounds
	./build/render_sounds --out build/sounds

sounds-speaker: build/render_sounds
	mkdir -p build/sounds-speaker
	./build/render_sounds --out build/sounds-speaker --hp 500

clean:
	rm -rf build

.DEFAULT_GOAL := sounds
