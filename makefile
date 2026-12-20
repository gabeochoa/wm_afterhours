# Detect OS
UNAME_S := $(shell uname -s)

# Drop a target if its recipe dies or is interrupted. Without this a killed
# compile leaves a 0-byte .o behind that every later build happily links,
# failing with "file is empty" until you find and delete it by hand.
.DELETE_ON_ERROR:

# Build in parallel by default. The app, tests and screen translation units
# compiled serially were several minutes of every `make test`.
NPROC := $(shell sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4)
MAKEFLAGS += -j$(NPROC)

# ccache when it is available -- switching branches or touching one vendored
# header otherwise rebuilds everything from scratch.
CCACHE := $(shell command -v ccache 2>/dev/null)

# Compiler settings
ifeq ($(UNAME_S),Darwin)
    CXX := $(CCACHE) clang++
    EXT := .exe
    RAYLIB_FLAGS := $(shell pkg-config --cflags raylib 2>/dev/null || echo -I/opt/homebrew/include)
    RAYLIB_LIB := $(shell pkg-config --libs raylib 2>/dev/null || echo -L/opt/homebrew/lib -lraylib)
    # -fblocks + AppKit: afterhours reads trackpad pinch through a local
    # NSEvent monitor, whose handler is an Objective-C block.
    MACOS_FLAGS := -DBACKWARD -DAFTER_HOURS_ENABLE_MACOS_GESTURES -fblocks
    FRAMEWORKS := -framework CoreFoundation -framework OpenGL -framework AppKit -framework IOKit
else ifeq ($(OS),Windows_NT)
    CXX := $(CCACHE) g++
    EXT := .exe
    RAYLIB_FLAGS := -IF:/RayLib/include
    RAYLIB_LIB := F:/RayLib/lib/raylib.dll
    MACOS_FLAGS :=
    FRAMEWORKS :=
else
    CXX := $(CCACHE) clang++
    EXT :=
    RAYLIB_FLAGS := $(shell pkg-config --cflags raylib)
    RAYLIB_LIB := $(shell pkg-config --libs raylib)
    MACOS_FLAGS :=
    FRAMEWORKS :=
endif

# C++ standard
CXXSTD := -std=c++23

# fmt 8.0.1 uses consteval format-string checks that Apple clang 21 rejects as
# non-constant; downgrade them to constexpr so the vendored fmt compiles.
FMT_FLAGS := -DFMT_CONSTEVAL=constexpr

# Base compiler flags
CXXFLAGS_BASE := -g \
    -Wall -Wextra -Wpedantic \
    -Wuninitialized -Wshadow -Wconversion \
    -Wcast-qual -Wchar-subscripts \
    -Wcomment -Wdisabled-optimization -Wformat=2 \
    -Wformat-nonliteral -Wformat-security -Wformat-y2k \
    -Wimport -Winit-self -Winline -Winvalid-pch \
    -Wlong-long -Wmissing-format-attribute \
    -Wmissing-include-dirs \
    -Wpacked -Wpointer-arith \
    -Wreturn-type -Wsequence-point \
    -Wstrict-overflow=5 -Wswitch -Wswitch-default \
    -Wswitch-enum -Wtrigraphs \
    -Wunused-label -Wunused-parameter -Wunused-value \
    -Wunused-variable -Wvariadic-macros -Wvolatile-register-var \
    -Wwrite-strings -Warray-bounds \
    -pipe \
    -fno-stack-protector \
    -fno-common

# Warning suppressions
CXXFLAGS_SUPPRESS := -Wno-deprecated-volatile -Wno-missing-field-initializers \
    -Wno-c99-extensions -Wno-unused-function -Wno-sign-conversion \
    -Wno-implicit-int-float-conversion -Wno-implicit-float-conversion \
    -Wno-format-nonliteral -Wno-format-security -Wno-format-y2k \
    -Wno-import -Wno-inline -Wno-invalid-pch \
    -Wno-long-long -Wno-missing-format-attribute \
    -Wno-missing-noreturn -Wno-packed -Wno-redundant-decls \
    -Wno-sequence-point -Wno-trigraphs -Wno-variadic-macros \
    -Wno-volatile-register-var

# Time tracing for ClangBuildAnalyzer
CXXFLAGS_TIME_TRACE := -ftime-trace

# Coverage flags
COVERAGE_CXXFLAGS :=
COVERAGE_LDFLAGS :=
ifeq ($(COVERAGE),1)
    ifeq ($(UNAME_S),Darwin)
        COVERAGE_CXXFLAGS := -fprofile-instr-generate -fcoverage-mapping
        COVERAGE_LDFLAGS := -fprofile-instr-generate
    else
        COVERAGE_CXXFLAGS := --coverage
        COVERAGE_LDFLAGS := --coverage
    endif
endif

# MCP support (enabled by default, disable with ENABLE_MCP=0)
ENABLE_MCP ?= 1
MCP_CXXFLAGS :=
ifeq ($(ENABLE_MCP),1)
    MCP_CXXFLAGS := -DAFTER_HOURS_ENABLE_MCP
endif

# E2E Testing support (enabled by default, disable with ENABLE_E2E=0)
ENABLE_E2E ?= 1
E2E_CXXFLAGS :=
ifeq ($(ENABLE_E2E),1)
    E2E_CXXFLAGS := -DAFTER_HOURS_ENABLE_E2E_TESTING
endif

# Raylib graphics backend (enabled by default when using raylib)
RAYLIB_BACKEND_CXXFLAGS := -DAFTER_HOURS_USE_RAYLIB


# Debug text overflow (show red indicators when text can't fit in containers)
# Enabled by default, disable with DEBUG_TEXT_OVERFLOW=0
DEBUG_TEXT_OVERFLOW ?= 1
ifeq ($(DEBUG_TEXT_OVERFLOW),1)
    DEBUG_TEXT_OVERFLOW_CXXFLAGS := -DAFTERHOURS_DEBUG_TEXT_OVERFLOW
else
    DEBUG_TEXT_OVERFLOW_CXXFLAGS :=
endif

# Combine all CXXFLAGS
ENABLE_PROFILING ?= 1

CXXFLAGS := -DAFTERHOURS_ENABLE_PROFILING=$(ENABLE_PROFILING) $(CXXSTD) $(CXXFLAGS_BASE) $(CXXFLAGS_SUPPRESS) $(CXXFLAGS_TIME_TRACE) \
    $(MACOS_FLAGS) $(COVERAGE_CXXFLAGS) $(MCP_CXXFLAGS) $(E2E_CXXFLAGS) \
    $(RAYLIB_BACKEND_CXXFLAGS) $(DEBUG_TEXT_OVERFLOW_CXXFLAGS) $(RAYLIB_FLAGS) \
    $(FMT_FLAGS) \
    -fno-temp-file

# Include directories (use -isystem for vendor to suppress their warnings)
INCLUDES := -isystem vendor/ -isystem vendor/afterhours/vendor

# Library flags
LDFLAGS := -L. -Lvendor/ $(RAYLIB_LIB) $(FRAMEWORKS) $(COVERAGE_LDFLAGS)

# Directories
OUTPUT_DIR ?= output
SCREEN_VARIANT := $(if $(SCREEN),$(SCREEN),all)
OBJ_DIR := $(OUTPUT_DIR)/objs/$(SCREEN_VARIANT)
TRACE_DIR := $(OUTPUT_DIR)/traces
TRACE_FILE := $(TRACE_DIR)/ui_tester.trace

# Screens (auto-discovered from the wildcard, or the SCREEN= filter)
# Usage: make SCREEN=StepperShowcase  (builds only that screen)
#        make                          (builds all screens)
#        make SCREENS_PER_TU=1          (one translation unit per screen)
#
# They used to be included by main.cpp, so touching any screen recompiled
# every screen, the tests and main together. Now the sorted headers are cut
# into consecutive groups and each group gets a generated .cpp under the
# object dir, so adding a screen is still just adding the header.
#
# A group, not a screen, because there is no PCH yet: a screen translation
# unit spends most of its time on the shared preamble before it reaches the
# screen, so one per screen multiplies that fixed cost by the screen count
# and makes a clean build far more CPU for a slightly cheaper edit. Eight
# is where the measurements landed; lower it when a PCH makes the preamble
# cheap. A header a screen includes itself (the dialog helpers, or
# DragDropShowcase including HorizontalDragShowcase) is compiled in that
# screen's group as well as its own, exactly as it was under SCREEN=.
ifdef SCREEN
    SCREEN_HEADERS := src/systems/screens/$(SCREEN).h
    ifeq ($(wildcard $(SCREEN_HEADERS)),)
        $(error Screen "$(SCREEN)" not found. Expected: $(SCREEN_HEADERS))
    endif
    CXXFLAGS += -DSINGLE_SCREEN_NAME=\"$(SCREEN)\"
else
    SCREEN_HEADERS := $(sort $(wildcard src/systems/screens/*.h))
endif

SCREENS_PER_TU ?= 8
ifeq ($(shell echo '$(SCREENS_PER_TU)' | grep -Eq '^[1-9][0-9]*$$' && echo ok),)
    $(error SCREENS_PER_TU must be a positive integer, got "$(SCREENS_PER_TU)")
endif
SCREEN_TU_COUNT := $(shell echo $$(( ($(words $(SCREEN_HEADERS)) + $(SCREENS_PER_TU) - 1) / $(SCREENS_PER_TU) )))
SCREEN_TU_INDEXES := $(shell seq 0 $$(( $(SCREEN_TU_COUNT) - 1 )))
SCREEN_GEN_DIR := $(OBJ_DIR)/generated/screens
SCREEN_OBJS := $(foreach i,$(SCREEN_TU_INDEXES),$(OBJ_DIR)/main/screens/screen_tu_$(i).o)
INCLUDES += -Isrc
SCREEN_SELECTION := $(OUTPUT_DIR)/.screen-selection

.PHONY: force-screen-config
$(SCREEN_SELECTION): force-screen-config | $(OUTPUT_DIR)/.stamp
	@printf '%s\n' '$(SCREEN_VARIANT)' > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp

# Source files (screens are the generated objects below, not sources here)
MAIN_SRC := $(wildcard src/*.cpp)
MAIN_SRC += $(wildcard src/components/*.cpp)
MAIN_SRC += $(wildcard src/systems/*.cpp)
MAIN_SRC += $(wildcard src/ui/*.cpp)
MAIN_SRC += $(wildcard src/testing/*.cpp)
MAIN_SRC += $(wildcard src/engine/*.cpp)

# Object files
MAIN_OBJS := $(MAIN_SRC:src/%.cpp=$(OBJ_DIR)/main/%.o)
# Ordinary objects in the link, never an archive: the only thing a screen
# object exports that the app needs is a registrar static, and an archive
# member nothing references is a member the linker leaves out.
MAIN_OBJS += $(SCREEN_OBJS)
MAIN_OBJS += $(OBJ_DIR)/main/vendor_afterhours_files.o
MAIN_OBJS += $(OBJ_DIR)/main/vendor_afterhours_yyjson.o

# Dependency files
MAIN_DEPS := $(MAIN_OBJS:.o=.d)

PROFILING_CONFIG := $(OBJ_DIR)/.profiling-config

.PHONY: force-profiling-config
$(PROFILING_CONFIG): force-profiling-config | $(OBJ_DIR)/main
	@printf '%s\n' '$(ENABLE_PROFILING)' > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp

$(MAIN_OBJS): $(PROFILING_CONFIG)

# Output executable
MAIN_EXE := $(OUTPUT_DIR)/ui_tester$(EXT)

# Create directories
$(OUTPUT_DIR)/.stamp:
	@mkdir -p $(OUTPUT_DIR)
	@touch $@

$(OBJ_DIR)/main:
	@mkdir -p $(OBJ_DIR)/main

# Default target
.DEFAULT_GOAL := all
all: $(MAIN_EXE)

# Main executable
$(MAIN_EXE): $(MAIN_OBJS) $(SCREEN_SELECTION) | $(OUTPUT_DIR)/.stamp
	@echo "Linking $(MAIN_EXE)..."
	$(CXX) $(CXXFLAGS) $(MAIN_OBJS) $(LDFLAGS) -o $@
	@echo "Built $(MAIN_EXE)"

# Include dependency files early to ensure header changes trigger rebuilds
-include $(MAIN_DEPS)

# Compile main object files
# Note: Using -MD (not -MMD) to track vendor/afterhours headers since they're included via -isystem
$(OBJ_DIR)/main/%.o: src/%.cpp | $(OBJ_DIR)/main
	@echo "Compiling $<..."
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@ -MD -MP -MF $(@:.o=.d) -MT $@

# Compile afterhours files.cpp
$(OBJ_DIR)/main/vendor_afterhours_files.o: vendor/afterhours/src/plugins/files.cpp | $(OBJ_DIR)/main
	@echo "Compiling vendor/afterhours/src/plugins/files.cpp..."
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@ -MD -MP -MF $(@:.o=.d) -MT $@

# Compile vendored yyjson.c (C99)
$(OBJ_DIR)/main/vendor_afterhours_yyjson.o: vendor/afterhours/vendor/yyjson/yyjson.c | $(OBJ_DIR)/main
	@echo "Compiling vendor/afterhours/vendor/yyjson/yyjson.c..."
	@mkdir -p $(dir $@)
	$(CCACHE) cc -std=c99 -g -O2 -c $< -o $@ -MD -MP -MF $(@:.o=.d) -MT $@

# Generate one screen translation unit: the shared preamble, then this
# group's headers in sorted order. Rewritten only when the group actually
# changed, so an unrelated build does not recompile every group. Adding or
# removing a screen shifts the groups after it, and those rebuild; the
# header itself is tracked by the .d file, so editing a screen rebuilds
# only its own group.
$(SCREEN_GEN_DIR)/screen_tu_%.cpp: force-screen-config
	@mkdir -p $(dir $@)
	@first=$$(( $* * $(SCREENS_PER_TU) )); \
	printf '// Generated by the makefile. Screens per translation unit: %s.\n#include "systems/screen_preamble.h"\n' '$(SCREENS_PER_TU)' > $@.tmp; \
	i=0; for f in $(SCREEN_HEADERS); do \
	    if [ $$i -ge $$first ] && [ $$i -lt $$(( first + $(SCREENS_PER_TU) )) ]; then \
	        echo "#include \"$${f#src/}\"" >> $@.tmp; \
	    fi; \
	    i=$$(( i + 1 )); \
	done; \
	cmp -s $@.tmp $@ || mv $@.tmp $@; \
	rm -f $@.tmp

# A static pattern, so this cannot be confused with the src/%.cpp rule above.
$(SCREEN_OBJS): $(OBJ_DIR)/main/screens/%.o: $(SCREEN_GEN_DIR)/%.cpp | $(OBJ_DIR)/main
	@echo "Compiling $<..."
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@ -MD -MP -MF $(@:.o=.d) -MT $@

# Note: Graphics module is now header-only - no .cpp files to compile

# Force dependency regeneration by removing dependency files
deps:
	@echo "Regenerating dependency files..."
	rm -f $(MAIN_DEPS)
	@echo "Dependency files removed - next build will regenerate them"

# Clean build artifacts
clean:
	@echo "Cleaning build artifacts..."
	rm -rf $(OBJ_DIR)
	@echo "Clean complete"

clean-all: clean
	rm -f $(MAIN_EXE)
	@echo "Cleaned all"

# Resource copying (use symlink for speed)
ifeq ($(UNAME_S),Darwin)
    cp_resources_cmd := rm -rf $(OUTPUT_DIR)/resources && ln -s $(CURDIR)/resources $(OUTPUT_DIR)/resources
    sign_cmd := codesign -s - -f --verbose --entitlements ent.plist
else ifeq ($(OS),Windows_NT)
    mkdir_cmd := powershell -command "& {&'New-Item' -Path .\ -Name $(OUTPUT_DIR)\resources -ItemType directory -ErrorAction SilentlyContinue}"
    cp_resources_cmd := powershell -command "& {&'Copy-Item' .\resources\* $(OUTPUT_DIR)\resources -ErrorAction SilentlyContinue}"
    sign_cmd :=
else
    cp_resources_cmd := rm -rf $(OUTPUT_DIR)/resources && ln -s $(CURDIR)/resources $(OUTPUT_DIR)/resources
    sign_cmd :=
endif

output: $(MAIN_EXE)
	$(cp_resources_cmd)

sign: $(MAIN_EXE)
	$(sign_cmd) $(MAIN_EXE)

RUN_ARGS ?= $(if $(filter 1,$(ENABLE_PROFILING)),--profile,)

run: output
	nice -n 10 ./$(MAIN_EXE) $(RUN_ARGS)

# Utility targets
.PHONY: all clean clean-all deps output sign run count countall cppcheck profile screenshots
.PHONY: update-baselines validate-screenshots ci run-all-tests test test-visible test-layout lint-raw-colors

# No new raw Color{...} literals in screens beyond today's per-file counts
lint-raw-colors:
	python3 scripts/check_raw_colors.py

# Run E2E test scripts headlessly with minimal output (agent/CI default)
# --time-scale 4: the suite spends ~289s of its runtime in scripted `wait`s.
# Headless has no vsync, so scaling the frame delta burns them in a quarter of
# the frames. 8x saves little more and leaves the UI fewer frames to settle.
test: $(MAIN_EXE)
	./$(MAIN_EXE) --test-script-dir tests/e2e_scripts --headless --quiet --time-scale 4

# Run E2E tests in a visible window (debug only)
test-visible: $(MAIN_EXE)
	./$(MAIN_EXE) --test-script-dir tests/e2e_scripts

# Screenshot generation (cleans old screenshots then generates new ones at 720p)
screenshots: $(MAIN_EXE)
	@echo "Cleaning old screenshots..."
	rm -f $(OUTPUT_DIR)/*.png
	@echo "Generating screenshots..."
	./$(MAIN_EXE) --headless-screenshots
	@echo "Screenshots saved to $(OUTPUT_DIR)/"

# Baseline management for visual regression testing
BASELINE_DIR := screenshot-baselines/screens
VALIDATE_DIR := /tmp/screenshot-validate

# Generate/update committed baselines (run after intentional visual changes)
update-baselines: $(MAIN_EXE)
	@echo "Generating screen baselines..."
	@mkdir -p $(BASELINE_DIR)
	./$(MAIN_EXE) --headless-screenshots --image-output $(BASELINE_DIR)/
	@echo ""
	@echo "Baselines updated in $(BASELINE_DIR)/."
	@echo "Review changes with: git diff --stat screenshot-baselines/"
	@echo "Then commit: git add screenshot-baselines/ && git commit -m 'Update screenshot baselines'"

# Validate current build against committed baselines
validate-screenshots: $(MAIN_EXE)
	@echo "Rendering current screenshots..."
	@mkdir -p $(VALIDATE_DIR)
	@rm -f $(VALIDATE_DIR)/*.png
	./$(MAIN_EXE) --headless-screenshots --image-output $(VALIDATE_DIR)/
	@echo ""
	@echo "Comparing against baselines..."
	python3 scripts/compare_baselines.py $(BASELINE_DIR) $(VALIDATE_DIR)

# Run all coroutine-based tests headlessly (FontConfig unit tests only; UI tests migrated to E2E)
run-all-tests: $(MAIN_EXE)
	./$(MAIN_EXE) --run-all-tests

# Catch2 autolayout tests (zero GPU, vendor/afterhours)
UI_LAYOUT_DIR := vendor/afterhours/examples/catalog/ui/ui_layout
# catalog/common.mk puts every example binary in afterhours' own output/.
UI_LAYOUT_EXE := vendor/afterhours/output/ui_layout.exe

test-layout: $(UI_LAYOUT_EXE)
	./$(UI_LAYOUT_EXE) "row flex gap between children"
	./$(UI_LAYOUT_EXE) "top padding"
	./$(UI_LAYOUT_EXE) "default test"
	./$(UI_LAYOUT_EXE) "root test"

$(UI_LAYOUT_EXE): $(UI_LAYOUT_DIR)/main.cpp
	$(MAKE) -C $(UI_LAYOUT_DIR)

# CI target: build + validate + run tests + E2E + layout math
ci: $(MAIN_EXE) validate-screenshots run-all-tests test-layout test lint-raw-colors
	@echo "CI passed."

# Code counting
count:
	git ls-files | grep "src" | grep -v "resources" | grep -v "vendor" | xargs wc -l | sort -rn | pr -2 -t -w 100

countall:
	git ls-files | xargs wc -l | sort -rn

# Static analysis
cppcheck:
	cppcheck src/ -Ivendor/afterhours --enable=all --std=c++23 --language=c++ \
		--suppress=noConstructor --suppress=noExplicitConstructor \
		--suppress=useStlAlgorithm --suppress=unusedStructMember \
		--suppress=useInitializationList --suppress=duplicateCondition \
		--suppress=nullPointerRedundantCheck --suppress=cstyleCast


profile: $(MAIN_EXE)
	@mkdir -p $(TRACE_DIR)
	@rm -rf $(TRACE_FILE)
	-xcrun xctrace record --template 'Time Profiler' --output $(TRACE_FILE) --launch -- ./$(MAIN_EXE)
	@echo "Trace saved to $(TRACE_FILE)"
	@echo "Open with: open $(TRACE_FILE)"


