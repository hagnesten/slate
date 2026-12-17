# Slate

Slate is a video editor and motion graphics studio. It cuts, composites, animates, grades, mixes and delivers in one window, and every action is also an MCP tool.

It is written from scratch, with no C runtime and no third-party code. Codecs, containers, fonts, the shader compiler, the speech recognizer and the MCP server all live in this repository, and the program links only to the operating system.

![The studio with the Node view open](docs/media/nodes.png)

## Features

**Compositing**
- Solid, shape, pen path, text, picture, movie, sound, nested, null, adjustment, camera and light layers
- Masks with feather and expansion, track mattes, parenting and all 38 blend modes
- Compositing in linear light, with a working color space such as ACEScg and camera log footage read back to real colors
- 418 effects, 26 of them for sound, all keyframable and usable on adjustment layers
- GPU rendering through Direct3D 11 on Windows, Vulkan on Linux and Metal on macOS, checked against the processor by golden-frame tests

**Animation**
- Eased keyframes, a graph editor with value and speed graphs, motion blur and time remapping
- Expressions in the After Effects vocabulary (`wiggle`, `loopOut`, `thisComp.layer(...)`), with slider, angle, checkbox, color, point, menu and layer controls to drive them
- Auto-orient along the motion path
- Keys from the loudness of the sound or from a CSV file
- Text animated by letters, words or lines, in any installed TrueType or OpenType family

**3D and tracking**
- 3D layers with cameras, lights, shadows, extrusion and depth of field
- glTF models, including scenes exported from Kiln, as 3D layers that sort and light with the rest
- Point, planar and camera tracking, stabilizing, roto brush, object removal and puppet pins

**Editing**
- Insert, overwrite, ripple, roll, slip and slide, with drag tools in the timeline
- Transitions between clips, a multicam angle viewer, and optical-flow slow motion
- A node view of any composition, unlimited undo saved with the project, and a screen recorder

**Sound**
- A mixer with buses, meters, keyframed volume and pan
- Playback through waveOut on Windows, PulseAudio or ALSA on Linux, and CoreAudio on macOS

**Captions**
- Import and export of .srt and .vtt with their styling
- Word-timed captions from speech, through Slate's own engine running open Whisper weights; its output matches OpenAI's reference implementation

**Templates and automation**
- 230 templates in ten groups, each with controls for its words and colors
- 707 MCP tools, the same actions as the menus, the finder (Ctrl+F) and script commands
- Watch mode, which shows an agent's work in the window as it happens
- Native plugins as plain `.dll` or `.so` files with a C header and no runtime library: effects, importers, exporters, panels, tools and layer types, and IDA-style commands in Edit > Plugins with hotkeys, options, unloading and reloading after a rebuild; script plugins in Slate Script, Python or JavaScript ([docs/plugins](docs/plugins/README.md))

![Extruded text, shadows and depth of field](docs/media/scene_render.png)

## Formats

| Kind | Read | Write |
| --- | --- | --- |
| Video | H.264, HEVC, VP8, VP9, AV1, ProRes, DNxHR, Motion-JPEG | H.264, ProRes, DNxHR, Motion-JPEG |
| Containers | MP4, MOV, MKV, WebM, AVI, MXF, IVF | MP4, MOV, MKV, AVI, MXF |
| Sound | WAV, FLAC, MP3, AAC (with HE-AAC), Vorbis, Opus | WAV, FLAC, AAC |
| Pictures | PNG, JPEG, TIFF, OpenEXR, Photoshop (layers), WebP, SVG, GIF | PNG, JPEG, TIFF, OpenEXR, Photoshop, WebP, animated GIF |
| 3D | glTF 2.0 (.gltf, .glb) | |

The decoders are checked against ffmpeg, libvpx, libwebp, libopus and dav1d; AV1 decodes all 757 of dav1d's test streams bit-exact.

![Effects](docs/media/effects.png)

[docs/coverage.md](docs/coverage.md) lists every feature against After Effects, with where it lives and how it is tested. [docs/mcp](docs/mcp/README.md) describes every tool. [docs/api](docs/api/README.md) explains the action API that the interface, scripts and MCP share, with [every action](docs/api/actions.md) and [every keyboard shortcut](docs/shortcuts.md) listed straight from the program. [docs/scripting](docs/scripting/README.md) covers running scripts in [Slate Script](docs/scripting/slate-script.md), Slate's own language, and [Python](docs/scripting/python.md).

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

The program is written to `build/release/linux/slate`. It makes its own system calls and only asks the system's dynamic linker for `dlopen`, to load the Vulkan driver when one is installed. `ARCH=arm64` builds for 64-bit ARM.

macOS, with clang and ld64.lld, on a Mac or cross-built from Linux without an SDK:

```
make CONFIG=release PLATFORM=macos
```

The program is written to `build/release/macos/slate`. It links only to libSystem, libobjc, CoreFoundation, CoreGraphics, AppKit, Metal and AudioToolbox, through the link stubs in `stubs/macos`. `ARCH=arm64` builds for Apple silicon.

## Running

| Command | Does |
| --- | --- |
| `slate` | Opens the studio. `--light` starts in the light theme. |
| `slate --version` | Prints the version. |
| `slate --self-test` | Runs every self-test and exits with 1 if any fails. `--only <part>` runs the tests whose name contains the part. |
| `slate --mcp` | Runs as an MCP server on standard input and output. Add `--window` to serve from the open studio, and `--watch` to start with watch mode on. |
| `slate --run "<commands>"` | Runs script commands, the same actions the MCP tools call. `--script <file>` reads them from a file. |
| `slate --capture <file.png>` | Draws the interface without a window and writes it as a PNG. Options: `--width`, `--height`, `--scale`, `--light`, `--workspace`, `--menu`, `--submenu`, `--finder`. `--pointer x,y` rests the pointer there, `--click x,y` clicks there first, `--drag x,y --to x,y` drags across the frames (`--hold` keeps the button down at the end), `--wheel n` turns the wheel n notches there (`--wheel-ctrl` with Ctrl held), and `--frames n` with `--step seconds` also writes the next n frames as `file_00.png` onward. |
| `slate --record <clip> --out <file.gif>` | Drives the interface with a scripted pointer and writes an animated GIF. |
| `slate --templates <folder>` | Keeps your own templates in that folder instead of the settings folder. |
| `slate --audit` | Lays out every workspace at three widths, three scales and both themes and reports clipped or off-grid text. |
| `slate --draw-time` | Draws each workspace 100 times without a window and prints the average and worst time of a frame. Takes `--script`, `--width`, `--height` and `--scale`. |
| `slate --smoke-window` | Opens the window, draws 30 frames and exits. |

The self-tests, audit and captures never read or write user settings.

## Speed

Measured with the release build on a Ryzen 7 5800X and an RTX 4070, and held as self-tests (`speed_budget_*`):

| Test | Result | Budget |
| --- | --- | --- |
| 20-layer 1080p composition, processor | 10 ms a frame | 16.7 ms |
| 20-layer 1080p composition, graphics card | 8 ms a frame | 33.3 ms |
| 1080 x 1920 H.264 export at 30 fps with a glow and drop shadows | 25 ms a frame, 1.3 times real time | 33.3 ms |
| The same scene at 2160 x 3840 and 60 fps | 10 frames a second | 6 frames a second |

Exports are the same byte for byte on one thread and on all of them.