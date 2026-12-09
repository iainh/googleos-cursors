# Builds the Googlebook OS cursor theme for Linux (Xcursor).
#
#   make            build the theme into build/GoogleOS
#   make install    copy it to ~/.icons/GoogleOS
#                   (or $(DESTDIR)$(PREFIX)/share/icons/GoogleOS with PREFIX set)

# Android display densities to render (dpi / 160). The cursors are 24dp, so
# these give 24, 30, 36, 48, 60, 72 and 96 px images.
DENSITIES ?= 1 1.25 1.5 2 2.5 3 4

CXX ?= g++
# -ffp-contract=off stops the compiler from fusing multiply-adds, which some
# targets (such as arm64) do by default, so the floating point results do not
# depend on the target.
CXXFLAGS ?= -O2
REQUIRED_FLAGS := -std=c++20 -ffp-contract=off -w

PYTHON ?= python3
BUILD := build
THEME := $(BUILD)/GoogleOS

AOSP := vendor/aosp/frameworks/base
HWUI := $(AOSP)/libs/hwui
SKIA := vendor/skia
# Skia's own headers include each other as "include/...", "src/..."; hwui
# includes them as <SkPath.h>. shim/ comes first for SkUserConfig.h.
INCLUDES := -Ishim -I$(SKIA) -I$(SKIA)/include/core -I$(SKIA)/modules/skcms -I$(HWUI)

# vendor/skia holds only the Skia sources this renderer links. The x86
# raster pipeline for AVX2 machines is built with its own target flags, as
# Skia's BUILD.gn does; the AVX-512 and LoongArch ones are not used.
SKIA_SOURCES := $(sort $(filter-out $(SKIA)/src/opts/%, \
	$(shell find $(SKIA) -name '*.cpp' -o -name '*.cc')))
ifneq ($(filter x86_64%,$(shell $(CXX) -dumpmachine)),)
SKIA_SOURCES += $(SKIA)/src/opts/SkOpts_ml3.cpp
$(BUILD)/obj/$(SKIA)/src/opts/SkOpts_ml3.cpp.o: REQUIRED_FLAGS += -march=x86-64-v3
endif
SOURCES := src/render.cpp $(HWUI)/PathParser.cpp $(HWUI)/utils/VectorDrawableUtils.cpp \
	$(SKIA_SOURCES)
OBJECTS := $(patsubst %,$(BUILD)/obj/%.o,$(SOURCES))

RENDER := $(BUILD)/googleos-cursor-render

PREFIX ?=
ifeq ($(PREFIX),)
INSTALL_DIR := $(HOME)/.icons/GoogleOS
else
INSTALL_DIR := $(DESTDIR)$(PREFIX)/share/icons/GoogleOS
endif

.PHONY: all install uninstall clean

all: $(THEME)/index.theme

$(BUILD)/obj/%.o: %
	@mkdir -p $(dir $@)
	$(CXX) $(REQUIRED_FLAGS) $(CXXFLAGS) $(INCLUDES) -MMD -MP -c $< -o $@

-include $(OBJECTS:.o=.d)

$(RENDER): $(OBJECTS)
	$(CXX) $(REQUIRED_FLAGS) $(CXXFLAGS) $^ -o $@

$(BUILD)/cursors.txt: scripts/cursor-spec.py $(wildcard $(AOSP)/core/res/res/*/*.xml)
	@mkdir -p $(BUILD)
	$(PYTHON) -I scripts/cursor-spec.py $(AOSP) > $@.tmp
	mv $@.tmp $@

$(THEME)/index.theme: $(RENDER) $(BUILD)/cursors.txt scripts/make-theme.py Makefile
	rm -rf $(THEME)
	mkdir -p $(THEME)/cursors
	$(RENDER) $(THEME)/cursors $(DENSITIES) < $(BUILD)/cursors.txt
	$(PYTHON) -I scripts/make-theme.py $(THEME)

install: all
	rm -rf $(INSTALL_DIR)
	mkdir -p $(dir $(INSTALL_DIR))
	cp -a $(THEME) $(INSTALL_DIR)

uninstall:
	rm -rf $(INSTALL_DIR)

clean:
	rm -rf $(BUILD)
