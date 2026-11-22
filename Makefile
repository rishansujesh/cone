CXX := clang++
FLAGS := -std=c++20 -Wall -Wextra -Wpedantic -g
APP := build/JARVIS.app
BIN := $(APP)/Contents/MacOS/jarvis
FRAMEWORKS := -framework AppKit -framework AVFoundation -framework CoreGraphics -framework Vision -framework ScreenCaptureKit -framework CoreMedia
.PHONY: all test sanitize asan
all: $(BIN)
$(BIN): src/main.mm src/policy.hpp src/Info.plist
	mkdir -p $(APP)/Contents/MacOS
	cp src/Info.plist $(APP)/Contents/Info.plist
	$(CXX) $(FLAGS) -fobjc-arc src/main.mm $(FRAMEWORKS) -lcurl -lsqlite3 -o $@
	codesign --force --sign - $(APP)
test:
	mkdir -p build
	$(CXX) $(FLAGS) tests/policy.cpp -o build/policy-test
	./build/policy-test
sanitize:
	mkdir -p build
	$(CXX) $(FLAGS) -fsanitize=undefined -fno-sanitize-recover=all tests/policy.cpp -o build/policy-sanitized
	./build/policy-sanitized
asan:
	mkdir -p build
	$(CXX) $(FLAGS) -fsanitize=address tests/policy.cpp -o build/policy-asan
	./build/policy-asan
