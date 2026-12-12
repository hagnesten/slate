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
	src/actions/args/args.cpp \
	src/actions/arrange_actions/arrange_actions.cpp \
	src/actions/audio_actions/audio_actions.cpp \
	src/actions/caption_actions/caption_actions.cpp \
	src/actions/comp_actions/comp_actions.cpp \
	src/actions/depth_actions/depth_actions.cpp \
	src/actions/edit_actions/edit_actions.cpp \
	src/actions/effect_actions/effect_actions.cpp \
	src/actions/footage_actions/footage_actions.cpp \
	src/actions/layer_actions/layer_actions.cpp \
	src/actions/listen_actions/listen_actions.cpp \
	src/actions/look_actions/look_actions.cpp \
	src/actions/mask_actions/mask_actions.cpp \
	src/actions/multicam_actions/multicam_actions.cpp \
	src/actions/project_actions/project_actions.cpp \
	src/actions/property_actions/property_actions.cpp \
	src/actions/registry/registry.cpp \
	src/actions/render_actions/render_actions.cpp \
	src/actions/script/script.cpp \
	src/actions/template_actions/template_actions.cpp \
	src/actions/text_actions/text_actions.cpp \
	src/actions/tidy_actions/tidy_actions.cpp \
	src/actions/time_actions/time_actions.cpp \
	src/actions/track_actions/track_actions.cpp \
	src/anim/expressions/lexer/lexer.cpp \
	src/anim/expressions/parser/parser.cpp \
	src/anim/expressions/run/run.cpp \
	src/base/base64/base64.cpp \
	src/base/digest/digest.cpp \
	src/base/json/json.cpp \
	src/base/math/math.cpp \
	src/base/memory/memory.cpp \
	src/base/strings/strings.cpp \
	src/base/text/text.cpp \
	src/base/writer/writer.cpp \
	src/comp/bezier/bezier.cpp \
	src/comp/compose/compose.cpp \
	src/comp/composition/composition.cpp \
	src/comp/effect/effect.cpp \
	src/comp/footage/footage.cpp \
	src/comp/layer/layer.cpp \
	src/comp/letters/letters.cpp \
	src/comp/mask/mask.cpp \
	src/comp/mix/mix.cpp \
	src/comp/project/project.cpp \
	src/comp/property/property.cpp \
	src/draw/affine/affine.cpp \
	src/draw/blend/blend.cpp \
	src/draw/canvas/canvas.cpp \
	src/draw/gpu_blend/gpu_blend.cpp \
	src/draw/gpu_compose/gpu_compose.cpp \
	src/draw/gpu_depth/gpu_depth.cpp \
	src/draw/gpu_kernels/gpu_kernels.cpp \
	src/draw/gpu_place/gpu_place.cpp \
	src/draw/icons/icons.cpp \
	src/draw/path/path.cpp \
	src/draw/shader_tree/shader_tree.cpp \
	src/draw/shader_words/shader_words.cpp \
	src/draw/strokes/strokes.cpp \
	src/draw/surface/surface.cpp \
	src/draw/svg/svg.cpp \
	src/draw/type/type.cpp \
	src/fx/blur_shaders/blur_shaders.cpp \
	src/fx/blurs/blurs.cpp \
	src/fx/catalog/catalog.cpp \
	src/fx/channel_shaders/channel_shaders.cpp \
	src/fx/channels/channels.cpp \
	src/fx/color_shaders/color_shaders.cpp \
	src/fx/colors/colors.cpp \
	src/fx/craft_shaders/craft_shaders.cpp \
	src/fx/crafts/crafts.cpp \
	src/fx/distort/distort.cpp \
	src/fx/distort_shaders/distort_shaders.cpp \
	src/fx/extra_shaders/extra_shaders.cpp \
	src/fx/extras/extras.cpp \
	src/fx/final_shaders/final_shaders.cpp \
	src/fx/finals/finals.cpp \
	src/fx/finish_shaders/finish_shaders.cpp \
	src/fx/finishes/finishes.cpp \
	src/fx/generate/generate.cpp \
	src/fx/grade_shaders/grade_shaders.cpp \
	src/fx/grades/grades.cpp \
	src/fx/hue_shaders/hue_shaders.cpp \
	src/fx/key_shaders/key_shaders.cpp \
	src/fx/keying/keying.cpp \
	src/fx/looks/looks.cpp \
	src/fx/pattern_shaders/pattern_shaders.cpp \
	src/fx/patterns/patterns.cpp \
	src/fx/perspective/perspective.cpp \
	src/fx/scene_shaders/scene_shaders.cpp \
	src/fx/scenes/scenes.cpp \
	src/fx/shading/shading.cpp \
	src/fx/sounds/sounds.cpp \
	src/fx/stylize/stylize.cpp \
	src/fx/stylize_shaders/stylize_shaders.cpp \
	src/fx/table_shaders/table_shaders.cpp \
	src/fx/tone_shaders/tone_shaders.cpp \
	src/fx/tones/tones.cpp \
	src/fx/tools/tools.cpp \
	src/fx/transitions/transitions.cpp \
	src/fx/voices/voices.cpp \
	src/fx/warp_shaders/warp_shaders.cpp \
	src/fx/warps/warps.cpp \
	src/fx/wipe_shaders/wipe_shaders.cpp \
	src/fx/wipes/wipes.cpp \
	src/host/clock/clock.cpp \
	src/host/entry/entry.cpp \
	src/host/environment/environment.cpp \
	src/host/files/files.cpp \
	src/host/gpu/gpu.cpp \
	src/host/heap/heap.cpp \
	src/host/speaker/speaker.cpp \
	src/host/window/window.cpp \
	src/host/x11/x11.cpp \
	src/mcp/server/server.cpp \
	src/media/color/cube/cube.cpp \
	src/media/fonts/glyphs/glyphs.cpp \
	src/media/fonts/truetype/truetype.cpp \
	src/media/images/exr/exr.cpp \
	src/media/images/gif/gif.cpp \
	src/media/images/gif_read/gif_read.cpp \
	src/media/images/jpeg/jpeg.cpp \
	src/media/images/png/png.cpp \
	src/media/images/psd/psd.cpp \
	src/media/images/tiff/tiff.cpp \
	src/media/images/webp/webp.cpp \
	src/media/pack/deflate/deflate.cpp \
	src/media/sound/clip/clip.cpp \
	src/media/sound/flac/flac.cpp \
	src/media/sound/listen/listen.cpp \
	src/media/sound/wav/wav.cpp \
	src/media/text/captions/captions.cpp \
	src/media/video/avi/avi.cpp \
	src/media/video/h264/h264.cpp \
	src/media/video/h264_read/h264_read.cpp \
	src/media/video/h264_tables/h264_tables.cpp \
	src/media/video/mkv/mkv.cpp \
	src/media/video/mov/mov.cpp \
	src/media/video/prores/prores.cpp \
	src/output/preset/preset.cpp \
	src/output/queue/queue.cpp \
	src/proof/anim_proof/anim_proof.cpp \
	src/proof/base_proof/base_proof.cpp \
	src/proof/comp_proof/comp_proof.cpp \
	src/proof/draw_proof/draw_proof.cpp \
	src/proof/fx_proof/fx_proof.cpp \
	src/proof/matte_proof/matte_proof.cpp \
	src/proof/media_proof/media_proof.cpp \
	src/proof/output_proof/output_proof.cpp \
	src/proof/runner/runner.cpp \
	src/proof/sound_proof/sound_proof.cpp \
	src/proof/studio_proof/studio_proof.cpp \
	src/proof/watch_proof/watch_proof.cpp \
	src/proof/workbench_proof/workbench_proof.cpp \
	src/studio/app/app.cpp \
	src/studio/audit/audit.cpp \
	src/studio/capture/capture.cpp \
	src/studio/command/command.cpp \
	src/studio/finder/finder.cpp \
	src/studio/frame/frame.cpp \
	src/studio/layout/layout.cpp \
	src/studio/menus/menus.cpp \
	src/studio/motion/motion.cpp \
	src/studio/record/record.cpp \
	src/studio/scale/scale.cpp \
	src/studio/session/session.cpp \
	src/studio/stage/stage.cpp \
	src/studio/theme/theme.cpp \
	src/studio/view_actions/view_actions.cpp \
	src/studio/watch/watch.cpp \
	src/studio/widgets/button/button.cpp \
	src/studio/widgets/field/field.cpp \
	src/studio/widgets/label/label.cpp \
	src/studio/widgets/pane/pane.cpp \
	src/studio/widgets/rail/rail.cpp \
	src/studio/widgets/tabs/tabs.cpp \
	src/studio/widgets/tool/tool.cpp \
	src/studio/workspaces/workspaces.cpp \
	src/templates/custom/custom.cpp \
	src/templates/library/library.cpp \
	src/workbench/dock/dock.cpp \
	src/workbench/playback/playback.cpp \
	src/workbench/timecode/timecode.cpp \
	src/workbench/views/bin/bin.cpp \
	src/workbench/views/character/character.cpp \
	src/workbench/views/graph/graph.cpp \
	src/workbench/views/inspector/inspector.cpp \
	src/workbench/views/mixer/mixer.cpp \
	src/workbench/views/queue_view/queue_view.cpp \
	src/workbench/views/scopes/scopes.cpp \
	src/workbench/views/shelf/shelf.cpp \
	src/workbench/views/thumbs/thumbs.cpp \
	src/workbench/views/timeline/timeline.cpp \
	src/workbench/views/tracker/tracker.cpp \
	src/workbench/views/viewer/viewer.cpp

HEADERS = \
	src/actions/args/args.h \
	src/actions/arrange_actions/arrange_actions.h \
	src/actions/audio_actions/audio_actions.h \
	src/actions/caption_actions/caption_actions.h \
	src/actions/comp_actions/comp_actions.h \
	src/actions/depth_actions/depth_actions.h \
	src/actions/edit_actions/edit_actions.h \
	src/actions/effect_actions/effect_actions.h \
	src/actions/footage_actions/footage_actions.h \
	src/actions/layer_actions/layer_actions.h \
	src/actions/listen_actions/listen_actions.h \
	src/actions/look_actions/look_actions.h \
	src/actions/mask_actions/mask_actions.h \
	src/actions/multicam_actions/multicam_actions.h \
	src/actions/project_actions/project_actions.h \
	src/actions/property_actions/property_actions.h \
	src/actions/registry/registry.h \
	src/actions/render_actions/render_actions.h \
	src/actions/script/script.h \
	src/actions/template_actions/template_actions.h \
	src/actions/text_actions/text_actions.h \
	src/actions/tidy_actions/tidy_actions.h \
	src/actions/time_actions/time_actions.h \
	src/actions/track_actions/track_actions.h \
	src/anim/expressions/lexer/lexer.h \
	src/anim/expressions/parser/parser.h \
	src/anim/expressions/run/run.h \
	src/base/base64/base64.h \
	src/base/digest/digest.h \
	src/base/json/json.h \
	src/base/list/list.h \
	src/base/math/math.h \
	src/base/memory/memory.h \
	src/base/strings/strings.h \
	src/base/text/text.h \
	src/base/types/types.h \
	src/base/writer/writer.h \
	src/comp/bezier/bezier.h \
	src/comp/compose/compose.h \
	src/comp/composition/composition.h \
	src/comp/effect/effect.h \
	src/comp/footage/footage.h \
	src/comp/layer/layer.h \
	src/comp/letters/letters.h \
	src/comp/mask/mask.h \
	src/comp/mix/mix.h \
	src/comp/project/project.h \
	src/comp/property/property.h \
	src/draw/affine/affine.h \
	src/draw/blend/blend.h \
	src/draw/canvas/canvas.h \
	src/draw/gpu_blend/gpu_blend.h \
	src/draw/gpu_compose/gpu_compose.h \
	src/draw/gpu_depth/gpu_depth.h \
	src/draw/gpu_kernels/gpu_kernels.h \
	src/draw/gpu_place/gpu_place.h \
	src/draw/icons/icons.h \
	src/draw/path/path.h \
	src/draw/shader_tree/shader_tree.h \
	src/draw/shader_words/shader_words.h \
	src/draw/strokes/strokes.h \
	src/draw/surface/surface.h \
	src/draw/svg/svg.h \
	src/draw/type/type.h \
	src/fx/blur_shaders/blur_shaders.h \
	src/fx/blurs/blurs.h \
	src/fx/catalog/catalog.h \
	src/fx/channel_shaders/channel_shaders.h \
	src/fx/channels/channels.h \
	src/fx/color_shaders/color_shaders.h \
	src/fx/colors/colors.h \
	src/fx/craft_shaders/craft_shaders.h \
	src/fx/crafts/crafts.h \
	src/fx/distort/distort.h \
	src/fx/distort_shaders/distort_shaders.h \
	src/fx/extra_shaders/extra_shaders.h \
	src/fx/extras/extras.h \
	src/fx/final_shaders/final_shaders.h \
	src/fx/finals/finals.h \
	src/fx/finish_shaders/finish_shaders.h \
	src/fx/finishes/finishes.h \
	src/fx/generate/generate.h \
	src/fx/grade_shaders/grade_shaders.h \
	src/fx/grades/grades.h \
	src/fx/hue_shaders/hue_shaders.h \
	src/fx/key_shaders/key_shaders.h \
	src/fx/keying/keying.h \
	src/fx/looks/looks.h \
	src/fx/pattern_shaders/pattern_shaders.h \
	src/fx/patterns/patterns.h \
	src/fx/perspective/perspective.h \
	src/fx/scene_shaders/scene_shaders.h \
	src/fx/scenes/scenes.h \
	src/fx/shading/shading.h \
	src/fx/sounds/sounds.h \
	src/fx/stylize/stylize.h \
	src/fx/stylize_shaders/stylize_shaders.h \
	src/fx/table_shaders/table_shaders.h \
	src/fx/tone_shaders/tone_shaders.h \
	src/fx/tones/tones.h \
	src/fx/tools/tools.h \
	src/fx/transitions/transitions.h \
	src/fx/voices/voices.h \
	src/fx/warp_shaders/warp_shaders.h \
	src/fx/warps/warps.h \
	src/fx/wipe_shaders/wipe_shaders.h \
	src/fx/wipes/wipes.h \
	src/host/clock/clock.h \
	src/host/d3d11/d3d11.h \
	src/host/entry/entry.h \
	src/host/environment/environment.h \
	src/host/files/files.h \
	src/host/gpu/gpu.h \
	src/host/heap/heap.h \
	src/host/speaker/speaker.h \
	src/host/syscalls/syscalls.h \
	src/host/win32/win32.h \
	src/host/win32_desktop/win32_desktop.h \
	src/host/win32_sound/win32_sound.h \
	src/host/window/window.h \
	src/host/x11/x11.h \
	src/mcp/server/server.h \
	src/media/color/cube/cube.h \
	src/media/fonts/glyphs/glyphs.h \
	src/media/fonts/truetype/truetype.h \
	src/media/images/exr/exr.h \
	src/media/images/gif/gif.h \
	src/media/images/gif_read/gif_read.h \
	src/media/images/jpeg/jpeg.h \
	src/media/images/png/png.h \
	src/media/images/psd/psd.h \
	src/media/images/tiff/tiff.h \
	src/media/images/webp/webp.h \
	src/media/pack/deflate/deflate.h \
	src/media/sound/clip/clip.h \
	src/media/sound/flac/flac.h \
	src/media/sound/listen/listen.h \
	src/media/sound/wav/wav.h \
	src/media/text/captions/captions.h \
	src/media/video/avi/avi.h \
	src/media/video/h264/h264.h \
	src/media/video/h264_read/h264_read.h \
	src/media/video/h264_tables/h264_tables.h \
	src/media/video/mkv/mkv.h \
	src/media/video/mov/mov.h \
	src/media/video/prores/prores.h \
	src/output/preset/preset.h \
	src/output/queue/queue.h \
	src/proof/anim_proof/anim_proof.h \
	src/proof/base_proof/base_proof.h \
	src/proof/comp_proof/comp_proof.h \
	src/proof/draw_proof/draw_proof.h \
	src/proof/fx_proof/fx_proof.h \
	src/proof/matte_proof/matte_proof.h \
	src/proof/media_proof/media_proof.h \
	src/proof/output_proof/output_proof.h \
	src/proof/runner/runner.h \
	src/proof/sound_proof/sound_proof.h \
	src/proof/studio_proof/studio_proof.h \
	src/proof/watch_proof/watch_proof.h \
	src/proof/workbench_proof/workbench_proof.h \
	src/studio/app/app.h \
	src/studio/audit/audit.h \
	src/studio/capture/capture.h \
	src/studio/command/command.h \
	src/studio/finder/finder.h \
	src/studio/frame/frame.h \
	src/studio/layout/layout.h \
	src/studio/menus/menus.h \
	src/studio/motion/motion.h \
	src/studio/record/record.h \
	src/studio/scale/scale.h \
	src/studio/session/session.h \
	src/studio/stage/stage.h \
	src/studio/theme/theme.h \
	src/studio/view_actions/view_actions.h \
	src/studio/watch/watch.h \
	src/studio/widgets/button/button.h \
	src/studio/widgets/field/field.h \
	src/studio/widgets/label/label.h \
	src/studio/widgets/pane/pane.h \
	src/studio/widgets/rail/rail.h \
	src/studio/widgets/tabs/tabs.h \
	src/studio/widgets/tool/tool.h \
	src/studio/workspaces/workspaces.h \
	src/templates/custom/custom.h \
	src/templates/library/library.h \
	src/workbench/dock/dock.h \
	src/workbench/playback/playback.h \
	src/workbench/timecode/timecode.h \
	src/workbench/views/bin/bin.h \
	src/workbench/views/character/character.h \
	src/workbench/views/graph/graph.h \
	src/workbench/views/inspector/inspector.h \
	src/workbench/views/mixer/mixer.h \
	src/workbench/views/queue_view/queue_view.h \
	src/workbench/views/scopes/scopes.h \
	src/workbench/views/shelf/shelf.h \
	src/workbench/views/thumbs/thumbs.h \
	src/workbench/views/timeline/timeline.h \
	src/workbench/views/tracker/tracker.h \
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