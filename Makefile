CXX := clang++
FLAGS := -std=c++20 -Wall -Wextra -Wpedantic -g
APP := build/Cone.app
BIN := $(APP)/Contents/MacOS/cone
FRAMEWORKS := -framework AppKit -framework AVFoundation -framework CoreGraphics -framework Vision -framework ScreenCaptureKit -framework CoreMedia -framework Speech -framework QuartzCore
.PHONY: all test test-browser sanitize asan
all: $(BIN)
$(BIN): src/main.mm src/draft.h src/workflow.hpp src/policy.hpp src/wake.hpp src/overlay.h src/Info.plist assets/cone.png
	mkdir -p $(APP)/Contents/MacOS $(APP)/Contents/Resources
	cp assets/cone.png $(APP)/Contents/Resources/cone.png
	cp src/Info.plist $(APP)/Contents/Info.plist
	$(CXX) $(FLAGS) -fobjc-arc src/main.mm $(FRAMEWORKS) -lcurl -lsqlite3 -o $@
	codesign --force --sign - $(APP)
test:
	mkdir -p build
	$(CXX) $(FLAGS) tests/policy.cpp -o build/policy-test
	./build/policy-test
	$(CXX) $(FLAGS) -fobjc-arc tests/draft.mm -framework Foundation -o build/draft-test
	./build/draft-test
	$(CXX) $(FLAGS) tests/workflow.cpp -o build/workflow-test
	./build/workflow-test
sanitize:
	mkdir -p build
	$(CXX) $(FLAGS) -fsanitize=undefined -fno-sanitize-recover=all tests/policy.cpp -o build/policy-sanitized
	./build/policy-sanitized
asan:
	mkdir -p build
	$(CXX) $(FLAGS) -fsanitize=address tests/policy.cpp -o build/policy-asan
	./build/policy-asan

test-browser:
	python3 -B tests/chrome_host.py
	node --test tests/browser-actions.cjs
