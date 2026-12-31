CXX ?= g++
ARM_CXX ?= aarch64-linux-gnu-g++
FLAGS := -std=c++17 -O2 -Wall -Wextra -Werror -Iinclude -Isrc
INPUTS := src/plugin.cpp src/grain_engine.h src/grain_screen.h include/mpc_vst2_abi.h include/sample_screen.h

.PHONY: all test package
all: build/am-grain-arm64.so

build:
	mkdir -p build

build/am-grain-arm64.so: $(INPUTS) | build
	$(ARM_CXX) $(FLAGS) -fPIC -shared -fvisibility=hidden src/plugin.cpp -o $@

build/check-%: tests/check_%.cpp $(INPUTS) | build
	$(CXX) $(FLAGS) $< -o $@

test: build/check-engine build/check-modes build/check-quality build/check-motion
	./build/check-engine
	./build/check-modes
	./build/check-quality
	./build/check-motion

package: all test
	python3 package.py
