ifeq ($(origin CXX),default)
CXX = clang++
endif

ifeq ($(origin LD),default)
LD = ld.lld
endif

CONFIG ?= debug
OUT ?= build/$(CONFIG)/linux
ARCH ?= x86_64

CXXFLAGS = -std=c++20 -O2 -ffreestanding -fno-exceptions -fno-rtti -fno-stack-protector -fno-math-errno -fno-threadsafe-statics -nostdinc++ -fno-pic -fno-pie -Isrc -Wno-unused-parameter -Wno-missing-braces -MMD -MP

ifeq ($(CONFIG),debug)
CXXFLAGS += -DSLATE_HARNESS
else
CXXFLAGS += -DSLATE_RELEASE
endif

ifeq ($(ARCH),arm64)
CXXFLAGS += --target=aarch64-linux-gnu -mno-outline-atomics
EMULATION ?= aarch64linux
endif

EMULATION ?= elf_x86_64

SOURCES = \
	src/base/math/math.cpp \
	src/base/memory/memory.cpp \
	src/base/strings/strings.cpp \
	src/base/text/text.cpp \
	src/base/writer/writer.cpp \
	src/media/fonts/glyphs/glyphs.cpp \
	src/media/fonts/truetype/truetype.cpp \
	src/media/images/png/png.cpp \
	src/media/pack/deflate/deflate.cpp \
	src/platform/clock/clock.cpp \
	src/platform/entry/entry.cpp \
	src/platform/files/files.cpp \
	src/platform/heap/heap.cpp \
	src/render/surface/surface.cpp \
	src/render/type/type.cpp \
	src/shell/app/app.cpp \
	src/shell/capture/capture.cpp \
	src/shell/theme/theme.cpp

HEADERS = \
	src/base/list/list.h \
	src/base/math/math.h \
	src/base/memory/memory.h \
	src/base/strings/strings.h \
	src/base/text/text.h \
	src/base/types/types.h \
	src/base/writer/writer.h \
	src/media/fonts/glyphs/glyphs.h \
	src/media/fonts/truetype/truetype.h \
	src/media/images/png/png.h \
	src/media/pack/deflate/deflate.h \
	src/platform/clock/clock.h \
	src/platform/entry/entry.h \
	src/platform/files/files.h \
	src/platform/heap/heap.h \
	src/platform/syscalls/syscalls.h \
	src/platform/win32/win32.h \
	src/render/surface/surface.h \
	src/render/type/type.h \
	src/shell/app/app.h \
	src/shell/capture/capture.h \
	src/shell/theme/theme.h

OBJECTS = $(SOURCES:%.cpp=$(OUT)/obj/%.o)

.PHONY: all clean

all: $(OUT)/slate

$(OUT)/slate: $(OBJECTS)
	$(LD) -m $(EMULATION) -static -nostdlib -e _start --gc-sections $(OBJECTS) -o $@

$(OUT)/obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(OUT)

-include $(OBJECTS:.o=.d)