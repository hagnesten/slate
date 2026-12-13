# Slate

Slate is a video editor and motion graphics studio: cut, composite, animate, grade, mix and deliver in one window, with every action also available as an MCP tool.

It is written from scratch. There is no C runtime and no third-party code: codecs, containers, fonts, the interface rasterizer and the MCP server all live in this repository. The program links only the operating system's own entry points.

## State

Early. The base library, the system layer, the font reader and text rasterizer, Slate opens in its own window on Windows, Linux (X11, spoken directly) and macOS (Cocoa, through Objective-C runtime calls). Compositions with solid, shape, pen path, text, picture, nested, null and adjustment layers, transforms, parenting, eased keyframes, masks, track mattes and all 38 blend modes work, are composited in linear light, and can be driven from the interface, from script commands or from the built-in MCP server, with every change undoable. There are 275 effects so far, 22 of them for sound, each animatable and usable on adjustment layers. Compositions play back and export through the render queue as PNG, JPEG, TIFF or OpenEXR sequences or animated GIFs. PNG, JPEG, TIFF, OpenEXR, Photoshop, WebP (lossless, lossy through Slate's own VP8 decoder, and animated) and SVG pictures (with gradients, clip paths, dashes and text) import as footage, and single frames render to the same formats, EXR keeping linear values above white. Numbered picture sequences import as movies. WAV, FLAC, MP3, AAC, Ogg Vorbis and Opus sound imports as audio layers with keyframable volume and pan, movies bring their AAC, MP3, Vorbis or Opus sound along, and a composition's mix exports as WAV or FLAC. Playback has sound on Windows, on Linux through Slate's own PulseAudio protocol client, which PipeWire also serves, or straight through ALSA's kernel interface when no sound server runs, and on macOS through CoreAudio. Movies export as H.264 in MP4, MOV or MKV from an encoder written here and import again through its own decoder, export and import as Motion-JPEG AVI or MOV with sound, and as DNxHR in MXF OP1a files for broadcast and Avid workflows. H.264 from other encoders decodes too, interlaced and 4:4:4 included, and WebM movies play through Slate's own VP8 decoder. VP9 WebM files, HEVC in MP4, MOV and MKV, and AV1 in MP4, MKV, WebM and IVF play through Slate's own decoders.

![An exported animation](docs/media/export_bounce.gif)

Properties can be driven by expressions written in Slate's own expression language, which uses the After Effects vocabulary (`wiggle`, `loopOut`, `linear`, `thisComp.layer(...)`, `Math`). This one is entirely expression-driven:

![Expressions](docs/media/export_orbit.gif)

![Effects](docs/media/effects.png)

![Pattern and distortion effects](docs/media/effects_patterns.png)

![Generators: sunburst, plasma, starfield and spiral](docs/media/effects_generators.png)

The timeline switches to a graph editor that shows value curves, expressions included, with keyframes you can drag:

![Graph editor](docs/media/graph.png)

Text animates letter by letter:

![Text typed, popped and spun in](docs/media/export_type.gif)

Layers can be 3D, seen in perspective through a camera that moves and zooms:

![3D layers and a camera](docs/media/export_depth.gif)

3D layers sort by depth per pixel, lights cast soft shadows, text and shapes extrude with lit sides, and the camera has depth of field:

![Extruded text, shadows and depth of field](docs/media/scene_render.png)

Motion blur is a per-layer switch. The gray disc below has it off, the yellow disc and the bar have it on:

![Motion blur](docs/media/export_blur.gif)

Built-in templates make a finished, editable composition from one command, for example `template_apply name=logo_reveal title=Slate`:

![Logo reveal template](docs/media/template_logo.png)

Each template comes with controls for its words, accent and background, listed in the inspector when no layer is selected. `comp_expose` adds any property of your own:

![Template controls](docs/media/controls.png)

Captions import from .srt and .vtt as timed text layers and export back, and compositions carry markers on the time ruler:

![Captions and markers](docs/media/captions.png)

![Shapes, text and blend modes](docs/media/title.png)

Shape layers group shapes with boolean merges and reshape them with offset, zig zag, twist and wiggle operators; pen paths morph between keyframes:

![Shape merges, operators and a morph](docs/media/shape_ops.png)

Text uses any installed TrueType or OpenType family, read and kerned by Slate's own font reader:

![Text in three installed families](docs/media/fonts.png)

Range selectors count by letters, words or lines and change opacity, color, position, size and turn, and paragraph boxes wrap text:

![Word color, a letter fade and a paragraph box](docs/media/text_selectors.png)

Captions keep the bold, italic, underline, color and placement written in their .srt or .vtt tags:

![Styled captions](docs/media/styled_captions.png)

Speech becomes word-timed captions through Slate's own speech recognizer. It runs open Whisper model weights (any size, English-only or multilingual, in safetensors form) on its own mel front end, encoder, decoder and timestamp rules, and times each word by aligning the decoder's attention to the sound. Its output matches OpenAI's reference implementation token for token and word time for word time. Point `model` at the model folder once, or set `SLATE_SPEECH_MODEL`:

![Captions transcribed from speech](docs/media/transcribe.png)

The Node view shows how a composition is put together: sources, layers with their effects, mattes and parents, and the output they feed:

![Node view of a title card](docs/media/nodes.png)

The project blends in a working color space such as ACEScg, and footage shot in a camera log curve is interpreted back to its real colors:

![S-Log3 footage in an ACEScg project](docs/media/color_spaces.png)

The Color workspace has a Curves panel for free points on all channels or one:

![Curves panel](docs/media/curves.png)

Two clips join across a cut with a dissolve, dip, push, slide, wipe, iris, zoom or luma dissolve, and their sound crossfades:

![A push between two clips](docs/media/join.png)

A multicam composition shows every camera beside the program picture; click one or press its number to cut to it, even while playing:

![Multicam angle viewer](docs/media/multicam.png)

Slowed footage can build its in-between frames from optical flow, so motion slides instead of ghosting:

![Frame blend beside pixel motion](docs/media/pixel_motion.png)

Expressions define functions and objects, drive text and effect settings, and are written in an editor that opens under the property:

![Expression editor](docs/media/expressions_code.png)

![Masks, a track matte, a nested composition and drawn paths](docs/media/masks.png)

![Edit workspace](docs/media/edit.png)

Panels move between the left, right and bottom of each workspace by dragging their titles, and the lines between them drag to resize:

![Rearranged panels](docs/media/panels.png)

Photoshop files import as compositions with one layer per Photoshop layer, keeping places, opacity, blend modes and visibility:

![Photoshop layers as a composition](docs/media/psd_layers.png)

OpenEXR pictures import with every compression the format defines, the lossy DWAA and DWAB included. The two small copies come from a file six times brighter than the left one; the lower one has Exposure at -2.6 stops, which brings the detail above white back:

![DWA-compressed EXR pictures](docs/media/exr_dwa.png)

The Mixer panel has faders for the master, each bus and each sound layer; layers are routed to buses that sum them before the master:

![Mixer with buses](docs/media/mixer.png)

MP3 files import through Slate's own Layer III decoder, trimmed to their exact length from the encoder's gapless header:

![An MP3 on the timeline](docs/media/mp3.png)

AAC sound decodes the same way, on its own as .aac or .m4a or inside MP4, MOV and Matroska movies, trimmed so it lines up with the picture:

![An MP4 with AAC sound and an M4A](docs/media/aac.png)

MP4 exports carry their sound as AAC from Slate's own encoder, with block switching on attacks, a masking model and noise substitution, so every player plays it:

![An exported MP4 brought back with its AAC sound](docs/media/mp4aac.png)

WebM movies decode through Slate's own VP8 decoder, inter frames and hidden reference frames included:

![A VP8 WebM on the timeline](docs/media/webm.png)

VP9 WebM movies decode through Slate's own VP9 decoder, all four profiles from 8-bit 4:2:0 to 12-bit 4:4:4, with tiles, superframes and resized reference frames:

![A VP9 WebM on the timeline](docs/media/vp9.png)

HEVC movies in MP4, MOV and Matroska decode through Slate's own HEVC decoder: Main, Main 10 and the range extensions up to 12-bit 4:4:4, with tiles, wavefronts, dependent slices, weighted prediction and long-term references:

![A 10-bit HEVC Matroska file on the timeline](docs/media/hevc.png)

AV1 movies in MP4, Matroska, WebM and IVF decode through Slate's own AV1 decoder at 8, 10 and 12 bits in 4:2:0 and 4:4:4, with warped and global motion, OBMC, compound masks, palette, superres, loop restoration and film grain; all 757 streams of dav1d's test data decode bit-exact:

![A 10-bit AV1 MP4 on the timeline](docs/media/av1.png)

Ogg Vorbis sound, and the Vorbis tracks inside WebM and Matroska files, decode through Slate's own Vorbis decoder:

![An Ogg Vorbis file beside a WebM](docs/media/vorbis.png)

Opus sound decodes through Slate's own CELT and SILK decoders, in Ogg files and inside WebM and Matroska movies, speech, music and the hybrid mode between them, mono to surround:

![An Ogg Opus voice beside a WebM with Opus sound](docs/media/opus.png)

HE-AAC and HE-AACv2 decode too, spectral band replication and parametric stereo included, from ADTS, M4A and MP4 files:

![HE-AACv2 speech and HE-AAC music](docs/media/heaac.png)

Viewed frames stay in a memory cache so they play back in real time, marked by a green line on the time ruler. A region of interest renders only part of the frame, and movies can be previewed from smaller proxy files:

![Region of interest and cached frames](docs/media/preview.png)

Every action is reachable from the menus, from the finder (Ctrl+F), from its shortcut, from a script command and from an MCP tool.

![Finder](docs/media/finder.png)

Watch mode shows an agent's tool calls in the window as they happen, with a labeled cursor, an outline on what changed and a strip that says each step in plain words. It is off by default, and only the person at the window can turn it on, pause it or stop the agent.

![Watch mode](docs/media/motion_watch.gif)

![Workspace switching](docs/media/motion_workspaces.gif)

[docs/coverage.md](docs/coverage.md) tracks every feature against After Effects, and [docs/roadmap.md](docs/roadmap.md) lists the order of work.

## Building

Windows, with Visual Studio 2022 and the ClangCL toolset:

```
msbuild slate.vcxproj /p:Configuration=Release /p:Platform=x64
```

The program is written to `build\release\windows\Slate.exe`.

Linux, with clang and lld:

```
make CONFIG=release
```

The program is written to `build/release/linux/slate`. It makes its own system calls and links to nothing at build time; the system's dynamic linker is only asked for `dlopen`, so Slate can load the Vulkan driver for the GPU path when one is installed. `make ARCH=arm64` builds for 64-bit ARM.

macOS, with clang and ld64.lld (from macOS or cross-built from Linux, no SDK needed):

```
make CONFIG=release PLATFORM=macos
```

The program is written to `build/release/macos/slate` and links only against libSystem, libobjc, CoreFoundation, CoreGraphics, AppKit and Metal, through the small link stubs in `stubs/macos`. `ARCH=arm64` builds for Apple silicon. The window is Cocoa and the GPU path is Metal, both driven through Objective-C runtime calls.

## Running

| Command | Does |
| --- | --- |
| `slate` | Opens the studio. `--light` starts in the light theme. |
| `slate --version` | Prints the version. |
| `slate --smoke-window` | Opens the window, draws 30 frames and exits. |
| `slate --self-test` | Runs every self-test and exits with 1 if any fails. `--only <part>` runs the tests whose name contains the part. |
| `slate --capture <file.png>` | Draws the interface without opening a window and writes it as a PNG. Options: `--width`, `--height`, `--scale 1.25`, `--light`, `--workspace motion`, `--menu layer`, `--finder "text"`. |
| `slate --mcp` | Runs as an MCP server on standard input and output. See [docs/mcp](docs/mcp/README.md). Add `--window` to serve from the open studio, and `--watch` to start with watch mode on. |
| `slate --run "<commands>"` | Runs script commands, the same actions the MCP tools call. Add `--capture` to picture the result. `--script <file>` reads them from a file. |
| `slate --templates <folder>` | Keeps your own templates in that folder instead of the settings folder (`%APPDATA%\Slate` on Windows, `~/.config/slate` on Linux). |
| `slate --record <clip> --out <file.gif>` | Drives the interface with a scripted pointer and keyboard and writes the result as an animated GIF. Clips: `workspaces`, `menus`, `timeline`, `watch`. |
| `slate --audit` | Lays out every workspace at 1920, 1440 and 1100 pixels wide, at 100, 125 and 150% scale, dark and light, and reports clipped, colliding or off-grid text and controls. |

The self-tests, audit and captures never read or write user settings.