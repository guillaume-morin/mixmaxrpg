# =============================================================================
#  MinMaxRPG - convenience Makefile (macOS, Linux, Windows)
#
#  This is a thin wrapper around CMake, which does the real work and knows
#  every compiler. Recipes are single commands with no shell syntax, so they
#  run the same under sh (macOS, Linux, MSYS2) and cmd.exe (Windows
#  mingw32-make). Programs are launched through `cmake -E env`, which avoids
#  path-separator differences between shells.
#
#  Usage:   make help
# =============================================================================

# --- Settings (override on the command line: make BUILD_TYPE=Debug) ----------
BUILD_TYPE ?= Release
BUILD_DIR  ?= build
GENERATOR  ?=
CMAKE      ?= cmake
CTEST      ?= ctest
JOBS       ?=
CMAKE_FLAGS ?=
ARGS       ?=
RUNS       ?= 30
SEED       ?= 1

# --- Platform ------------------------------------------------------------------
ifeq ($(OS),Windows_NT)
    EXE := .exe
    # MSVC has no UndefinedBehaviorSanitizer; ASan only.
    SANITIZERS := -DMMR_ENABLE_ASAN=ON
else
    EXE :=
    SANITIZERS := -DMMR_ENABLE_ASAN=ON -DMMR_ENABLE_UBSAN=ON
endif

ifneq ($(strip $(GENERATOR)),)
    GEN_FLAG := -G "$(GENERATOR)"
endif
ifneq ($(strip $(JOBS)),)
    PARALLEL := --parallel $(JOBS)
else
    PARALLEL := --parallel
endif

# Single-config generators (Makefiles, Ninja) put binaries in bin/;
# multi-config ones (Visual Studio, Xcode) in bin/<config>/. Resolved in the
# sub-make that runs after the build, so the files exist when looked up.
find_bin = $(firstword $(wildcard $(BUILD_DIR)/bin/$(BUILD_TYPE)/$(1)$(EXE) $(BUILD_DIR)/bin/$(1)$(EXE)))

.DEFAULT_GOAL := build
.PHONY: help configure build run test balance music debug run-debug sim clean distclean _run _balance _music

# --- Targets -------------------------------------------------------------------
help:
	@$(CMAKE) -E echo "MinMaxRPG - make targets"
	@$(CMAKE) -E echo
	@$(CMAKE) -E echo "  make             build the game, tests and tools (Release)"
	@$(CMAKE) -E echo "  make run         build, then run the game"
	@$(CMAKE) -E echo "  make test        build, then run the unit tests"
	@$(CMAKE) -E echo "  make balance     build, then run the pacing simulator (RUNS=30 SEED=1)"
	@$(CMAKE) -E echo "  make music       build, then export the songs as WAV files to build/music/"
	@$(CMAKE) -E echo "  make debug       build with sanitizers in build-debug/"
	@$(CMAKE) -E echo "  make run-debug   debug build, then run it"
	@$(CMAKE) -E echo "  make sim         build only the rules, tests and tools (no SDL, fast)"
	@$(CMAKE) -E echo "  make clean       remove compiled files, keep the CMake setup"
	@$(CMAKE) -E echo "  make distclean   delete the build folders (full rebuild next time)"
	@$(CMAKE) -E echo
	@$(CMAKE) -E echo "  Options: BUILD_TYPE=Debug BUILD_DIR=dir GENERATOR='Ninja' JOBS=8"
	@$(CMAKE) -E echo "           CMAKE_FLAGS='-D...' ARGS='...' (passed to the game)"

configure:
	$(CMAKE) -S . -B $(BUILD_DIR) $(GEN_FLAG) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) $(CMAKE_FLAGS)

build: configure
	$(CMAKE) --build $(BUILD_DIR) --config $(BUILD_TYPE) $(PARALLEL)

run: build
	@$(MAKE) --no-print-directory _run

_run:
	$(if $(call find_bin,MinMaxRPG),,$(error Game executable not found in $(BUILD_DIR)/bin))
	$(CMAKE) -E env $(call find_bin,MinMaxRPG) $(ARGS)

test: build
	$(CTEST) --test-dir $(BUILD_DIR) -C $(BUILD_TYPE) --output-on-failure

balance: build
	@$(MAKE) --no-print-directory _balance

_balance:
	$(if $(call find_bin,minmaxrpg_balance),,$(error minmaxrpg_balance not found in $(BUILD_DIR)/bin))
	$(CMAKE) -E env $(call find_bin,minmaxrpg_balance) $(RUNS) $(SEED)

music: build
	$(CMAKE) -E make_directory $(BUILD_DIR)/music
	@$(MAKE) --no-print-directory _music

_music:
	$(if $(call find_bin,minmaxrpg_music),,$(error minmaxrpg_music not found in $(BUILD_DIR)/bin))
	$(CMAKE) -E env $(call find_bin,minmaxrpg_music) $(BUILD_DIR)/music

debug:
	@$(MAKE) --no-print-directory build BUILD_TYPE=Debug BUILD_DIR=build-debug \
		CMAKE_FLAGS="-DMMR_WERROR=ON $(SANITIZERS) $(CMAKE_FLAGS)"

run-debug:
	@$(MAKE) --no-print-directory run BUILD_TYPE=Debug BUILD_DIR=build-debug \
		CMAKE_FLAGS="-DMMR_WERROR=ON $(SANITIZERS) $(CMAKE_FLAGS)"

sim:
	@$(MAKE) --no-print-directory test BUILD_DIR=build-sim \
		CMAKE_FLAGS="-DMMR_BUILD_GAME=OFF $(CMAKE_FLAGS)"

clean:
	$(CMAKE) --build $(BUILD_DIR) --config $(BUILD_TYPE) --target clean

distclean:
	$(CMAKE) -E rm -rf build build-debug build-sim
