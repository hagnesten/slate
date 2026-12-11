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
	src/draw/icons/icons.cpp \
	src/draw/strokes/strokes.cpp \
	src/draw/surface/surface.cpp \
	src/draw/type/type.cpp \
	src/host/clock/clock.cpp \
	src/host/entry/entry.cpp \
	src/host/environment/environment.cpp \
	src/host/files/files.cpp \
	src/host/heap/heap.cpp \
	src/host/window/window.cpp \
	src/host/x11/x11.cpp \
	src/media/fonts/glyphs/glyphs.cpp \
	src/media/fonts/truetype/truetype.cpp \
	src/media/images/png/png.cpp \
	src/media/pack/deflate/deflate.cpp \
	src/proof/base_proof/base_proof.cpp \
	src/proof/media_proof/media_proof.cpp \
	src/proof/runner/runner.cpp \
	src/proof/studio_proof/studio_proof.cpp \
	src/proof/workbench_proof/workbench_proof.cpp \
	src/studio/app/app.cpp \
	src/studio/audit/audit.cpp \
	src/studio/capture/capture.cpp \
	src/studio/frame/frame.cpp \
	src/studio/layout/layout.cpp \
	src/studio/motion/motion.cpp \
	src/studio/scale/scale.cpp \
	src/studio/session/session.cpp \
	src/studio/stage/stage.cpp \
	src/studio/theme/theme.cpp \
	src/studio/widgets/button/button.cpp \
	src/studio/widgets/label/label.cpp \
	src/studio/widgets/pane/pane.cpp \
	src/studio/widgets/rail/rail.cpp \
	src/studio/widgets/tabs/tabs.cpp \
	src/studio/workspaces/workspaces.cpp \
	src/workbench/dock/dock.cpp \
	src/workbench/timecode/timecode.cpp \
	src/workbench/views/bin/bin.cpp \
	src/workbench/views/inspector/inspector.cpp \
	src/workbench/views/timeline/timeline.cpp \
	src/workbench/views/viewer/viewer.cpp

HEADERS = \
	src/base/list/list.h \
	src/base/math/math.h \
	src/base/memory/memory.h \
	src/base/strings/strings.h \
	src/base/text/text.h \
	src/base/types/types.h \
	src/base/writer/writer.h \
	src/draw/icons/icons.h \
	src/draw/strokes/strokes.h \
	src/draw/surface/surface.h \
	src/draw/type/type.h \
	src/host/clock/clock.h \
	src/host/entry/entry.h \
	src/host/environment/environment.h \
	src/host/files/files.h \
	src/host/heap/heap.h \
	src/host/syscalls/syscalls.h \
	src/host/win32/win32.h \
	src/host/win32_desktop/win32_desktop.h \
	src/host/window/window.h \
	src/host/x11/x11.h \
	src/media/fonts/glyphs/glyphs.h \
	src/media/fonts/truetype/truetype.h \
	src/media/images/png/png.h \
	src/media/pack/deflate/deflate.h \
	src/proof/base_proof/base_proof.h \
	src/proof/media_proof/media_proof.h \
	src/proof/runner/runner.h \
	src/proof/studio_proof/studio_proof.h \
	src/proof/workbench_proof/workbench_proof.h \
	src/studio/app/app.h \
	src/studio/audit/audit.h \
	src/studio/capture/capture.h \
	src/studio/frame/frame.h \
	src/studio/layout/layout.h \
	src/studio/motion/motion.h \
	src/studio/scale/scale.h \
	src/studio/session/session.h \
	src/studio/stage/stage.h \
	src/studio/theme/theme.h \
	src/studio/widgets/button/button.h \
	src/studio/widgets/label/label.h \
	src/studio/widgets/pane/pane.h \
	src/studio/widgets/rail/rail.h \
	src/studio/widgets/tabs/tabs.h \
	src/studio/workspaces/workspaces.h \
	src/workbench/dock/dock.h \
	src/workbench/timecode/timecode.h \
	src/workbench/views/bin/bin.h \
	src/workbench/views/inspector/inspector.h \
	src/workbench/views/timeline/timeline.h \
	src/workbench/views/viewer/viewer.h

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