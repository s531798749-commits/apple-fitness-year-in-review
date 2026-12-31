CXX := clang++
FLAGS := -std=c++17 -mmacosx-version-min=13.0 -O3 -fobjc-arc -Wno-deprecated-declarations -include src/config.h
UI := -framework AppKit -framework CoreText -framework QuartzCore -framework UniformTypeIdentifiers
AV := -framework AVFoundation -framework CoreVideo -framework CoreMedia -framework CoreGraphics
HEADERS := $(wildcard src/*.h)
APP := build/AppleFitnessYear.app/Contents
.PHONY: all app test sample demo share
all: app

build:
	mkdir -p build

build/Render: src/worker.mm src/report.mm src/core.mm src/mux.mm src/encode.mm src/scene.mm $(HEADERS) Makefile | build
	$(CXX) $(FLAGS) $(filter %.mm,$^) $(UI) $(AV) -lexpat -o $@

build/Fitness: src/launcher.mm src/scene.mm $(HEADERS) Makefile | build
	$(CXX) $(FLAGS) $(filter %.mm,$^) $(UI) -o $@

build/Assets: src/assets.mm src/encode.mm src/scene.mm $(HEADERS) Makefile | build
	$(CXX) $(FLAGS) $(filter %.mm,$^) $(UI) $(AV) -o $@

app: build/Render build/Fitness
	mkdir -p $(APP)/MacOS $(APP)/Resources build/Fitness.iconset
	cp build/Render build/Fitness $(APP)/MacOS/
	cp src/Info.plist $(APP)/Info.plist
	build/Fitness --icon-set build/Fitness.iconset
	iconutil -c icns build/Fitness.iconset -o $(APP)/Resources/Fitness.icns
	codesign --force --sign - --timestamp=none $(APP)/MacOS/Render
	codesign --force --sign - --timestamp=none build/AppleFitnessYear.app
	codesign --verify --deep --strict build/AppleFitnessYear.app

test: build/Render
	python3 tests/test_report.py

sample: build/Render
	python3 tools/sample.py
	build/Render build/synthetic.zip build check

demo: sample
	build/Render build/synthetic.zip build render

share: build/Assets build/Render
	python3 tools/share.py
