CXX32 ?= i686-w64-mingw32-g++
FLAGS = -std=c++17 -Wall -Wextra -O2
all: build/Shrek2Tweaks.asi

build/Shrek2Tweaks.asi build/check-layout.exe build/check-scale.exe: src/saves.hpp src/art.hpp src/dialogue.hpp src/english_only.inc src/gamepad.hpp src/camera.hpp
build/Shrek2Tweaks.asi build/check-layout.exe build/check-scale.exe: src/world.hpp src/factory.hpp src/cheats.hpp src/air_attack.hpp src/difficulty.hpp src/console.hpp src/console_format.hpp src/console_output.hpp src/console_history.hpp src/console_view.hpp src/completion.hpp src/options.hpp src/shell.hpp src/commands.hpp src/ini.hpp src/engine.hpp src/puss.hpp

build:
	mkdir -p build

build/ink.ttf: src/ink.py | build
	python3 $< $@

build/Shrek2Tweaks.asi build/check-layout.exe build/check-scale.exe: build/ink.ttf src/sharpen.hpp
LDLIBS = -lbcrypt -lshell32 -lgdi32

build/Shrek2Tweaks.asi: src/plugin.cpp src/branding.hpp src/scale.hpp src/depth.hpp src/advanced.hpp src/bindings.hpp src/tutorial.hpp src/language.hpp src/display.hpp src/focus.hpp src/close.hpp src/hooks.S src/bars.inc src/menu.hpp src/poster.h src/hud.hpp src/movie.hpp | build
	$(CXX32) $(FLAGS) -shared -static -s -Wl,--no-insert-timestamp -o $@ src/plugin.cpp src/hooks.S $(LDLIBS)

build/check: src/console_format.hpp src/ini.hpp src/shell.hpp src/commands.hpp src/check.cpp src/menu.hpp src/poster.h src/hud.hpp src/movie.hpp | build
	$(CXX) $(FLAGS) -o $@ src/check.cpp

test: build/check all
	@test -n "$(SYSTEM)"
	@build/check "$(SYSTEM)/SHGame.u" | sha256sum | grep '^40780f7dbd6010aac50e324ba0ef2fbaaa770855630eabd2ea8915d3a7a26d33 '
	@llvm-readobj --coff-exports build/Shrek2Tweaks.asi | grep 'Name: InitializeASI'
.PHONY: all test

# Supply the official v10.1.4 Win32 ZIP for packaging, or use the verified
# winmm.dll already distributed with the release.
LOADER_ZIP ?= Ultimate-ASI-Loader.zip
build/winmm.dll: | build
	echo '6e3ae4d15e73f0a54f40252815e8d3353cbcdbdab942a3348a58f756b8aebf82  $(LOADER_ZIP)' | sha256sum -c -
	bsdtar -xOf "$(LOADER_ZIP)" dinput8.dll > $@

release: all build/winmm.dll
	echo '7212baab459e5bd9b648f03afa11d29869a71d8a1578e679f7479ca0bcbd83fa  build/winmm.dll' | sha256sum -c -
	bsdtar --format zip -cf Shrek2Tweaks.zip install.sh import-language.py import-russian.py README.md LICENSE docs/README.md docs/difficulty.md docs/depth.md -C third_party Ultimate-ASI-Loader-LICENSE.txt -C ../build Shrek2Tweaks.asi winmm.dll
	bsdtar --format zip -cf Shrek2Tweaks-Source.zip install.sh import-language.py import-russian.py Makefile README.md LICENSE docs/README.md docs/difficulty.md docs/depth.md docs/air-attack.md docs/SCRIPT-EDITING.md src third_party
.PHONY: release

build/check-layout.exe: src/check_layout.cpp src/plugin.cpp src/branding.hpp src/scale.hpp src/depth.hpp src/advanced.hpp src/bindings.hpp src/tutorial.hpp src/language.hpp src/display.hpp src/focus.hpp src/close.hpp src/hooks.S src/bars.inc src/menu.hpp src/poster.h src/hud.hpp src/movie.hpp | build
	$(CXX32) $(FLAGS) -static -o $@ src/check_layout.cpp src/plugin.cpp src/hooks.S $(LDLIBS)

test-layout: build/check-layout.exe
	wine $<
.PHONY: test-layout

build/check-close.exe: src/check_close.cpp src/close.hpp src/focus.hpp | build
	$(CXX32) $(FLAGS) -static -o $@ $<

test-close: build/check-close.exe
	wine $<
	@# Wine returns the low byte of ERROR_TIMEOUT (1460).
	@wine $< stall; test $$? -eq 180
.PHONY: test-close

build/check-scale.exe: src/check_scale.cpp src/plugin.cpp src/branding.hpp src/scale.hpp src/depth.hpp src/advanced.hpp src/bindings.hpp src/tutorial.hpp src/language.hpp src/display.hpp src/focus.hpp src/close.hpp src/hooks.S src/bars.inc src/menu.hpp src/poster.h src/hud.hpp src/movie.hpp | build
	$(CXX32) $(FLAGS) -static -o $@ src/check_scale.cpp src/hooks.S $(LDLIBS) -ld3d9

test-scale: build/check-scale.exe
	wine $< $(if $(SYSTEM),"$(SYSTEM)/Engine.dll")
.PHONY: test-scale

build/check-brand.exe: src/check_brand.cpp src/branding.hpp | build
	$(CXX32) $(FLAGS) -static -o $@ $<

test-brand: build/check-brand.exe
	wine $<
.PHONY: test-brand
