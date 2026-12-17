# GNU Make. Run in the directory containing this file.
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:
.PHONY: all run test web serve
LUA := build/lua-5.4.9/src
LUA_ARCHIVE := deps/lua-5.4.9.tar.gz
# The two Lua command-line front ends each have a main(). Omit both.
LUA_NAMES := lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo \
 ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes \
 loslib lparser lstate lstring lstrlib ltable ltablib ltm lundump lutf8lib lvm lzio
LUA_SRC := $(addprefix $(LUA)/,$(addsuffix .c,$(LUA_NAMES)))
COMMON := src/main.c $(LUA_SRC)
GAME := platform/sdl_platform.c $(COMMON)
INPUTS := src/main.c include/core.h build/game_script.h build/lua.ok Makefile
GAME_INPUTS := $(INPUTS) platform/sdl_platform.c include/platform.h
FLAGS := -Iinclude -Ibuild -I$(LUA) -O1
SDL_VER := SDL3-3.2.22
HOSTCC ?= gcc
CC := gcc

ifeq ($(OS),Windows_NT)
SHELL := cmd.exe
EXE := .exe
MKDIR = if not exist "$(subst /,\,$1)" mkdir "$(subst /,\,$1)"
COPY_HTML = copy /Y "docs\index.html" "build\web\index.html" >nul
EXEC = $(subst /,\,$1)
PYTHON ?= python
else
MKDIR = mkdir -p "$1"
COPY_HTML = cp docs/index.html build/web/index.html
EXEC = ./$1
PYTHON ?= python3
endif

build/lua.ok: $(LUA_ARCHIVE)
	@$(call MKDIR,build)
	tar -xzf $< -C build
	@echo ok > $@

build/embed$(EXE): tools/embed.c
	@$(call MKDIR,build)
	$(HOSTCC) -std=c11 $< -o $@

build/game_script.h: scripts/game.lua build/embed$(EXE)
	$(call EXEC,build/embed$(EXE)) $< $@

# The Windows archive has separate import libraries and DLLs for x64 and x86.
ifeq ($(OS),Windows_NT)
WIN ?= 64
ifeq ($(WIN),64)
TRIPLE := x86_64-w64-mingw32
else ifeq ($(WIN),32)
TRIPLE := i686-w64-mingw32
else
$(error WIN must be 64 or 32)
endif
OUT := build/win$(WIN)
SDL := build/mingw/$(SDL_VER)/$(TRIPLE)
SDL_FLAGS := -I$(SDL)/include -L$(SDL)/lib -lSDL3
SDL_DEPS := build/mingw.ok
RUNTIME := $(OUT)/SDL3.dll
build/mingw.ok: deps/SDL3-devel-3.2.22-mingw.tar.gz
	@$(call MKDIR,build/mingw)
	tar -xzf $< -C build/mingw
	@echo ok > $@
$(RUNTIME): build/mingw.ok
	@$(call MKDIR,$(OUT))
	copy /Y "$(subst /,\,$(SDL))\bin\SDL3.dll" "$(subst /,\,$@)" >nul
else
NATIVE_FLAGS := -DLUA_USE_POSIX -D_POSIX_C_SOURCE=200809L
OUT := build/linux
# A distribution with SDL3 headers can skip the bundled library.
ifeq ($(SYSTEM_SDL),1)
SDL_FLAGS := $(shell pkg-config --cflags --libs sdl3)
else
SDL := build/$(SDL_VER)
SDL_DEPS := build/sdl/libSDL3.so
SDL_FLAGS := -I$(SDL)/include -Lbuild/sdl -Wl,-rpath,'$$ORIGIN/../sdl' -lSDL3
$(SDL_DEPS): deps/$(SDL_VER).tar.gz
	@$(call MKDIR,build)
	tar -xzf $< -C build
	cmake -S $(SDL) -B build/sdl -DCMAKE_BUILD_TYPE=Release -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF
	cmake --build build/sdl --parallel 4
	touch -c $@
endif
endif

APP := $(OUT)/sweet_dream_land$(EXE)
TESTS := $(OUT)/game_tests$(EXE)
all: $(APP) $(RUNTIME)
$(APP): $(GAME_INPUTS) $(SDL_DEPS)
	@$(call MKDIR,$(OUT))
	$(CC) -std=c11 $(NATIVE_FLAGS) $(FLAGS) $(GAME) $(SDL_FLAGS) -lm -o $@
run: all
	$(call EXEC,$(APP))

$(TESTS): tests/game_tests.c $(INPUTS)
	@$(call MKDIR,$(OUT))
	$(CC) -std=c11 $(NATIVE_FLAGS) $(FLAGS) tests/game_tests.c $(COMMON) -lm -o $@
test: $(TESTS)
	$(call EXEC,$(TESTS)) unit scripts/game.lua
	$(call EXEC,$(TESTS)) integration
	$(call EXEC,$(TESTS)) property

# Compile fresh JS and Wasm. Only the HTML wrapper is reused from Pages.
web: $(GAME_INPUTS) docs/index.html
	@$(call MKDIR,build/web)
	emcc -std=gnu11 $(FLAGS) $(GAME) --use-port=sdl3 -sALLOW_MEMORY_GROWTH=1 -o build/web/sweet_dream_land.js
	$(COPY_HTML)
serve: web
	@echo http://127.0.0.1:8000/
	$(PYTHON) -m http.server 8000 --bind 127.0.0.1 --directory build/web
