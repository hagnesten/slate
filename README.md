# Slate

Slate is a video editor and motion graphics studio: cut, composite, animate, grade, mix and deliver in one window, with every action also available as an MCP tool.

It is written from scratch. There is no C runtime and no third-party code: codecs, containers, fonts, the interface rasterizer and the MCP server all live in this repository. The program links only the operating system's own entry points.

## State

Early. The base library, the system layer, the font reader and text rasterizer, PNG, the theme, interface motion, the seven workspace layouts and the self-test runner are in place on Windows and Linux. On Windows it opens in a window with its own title bar; on Linux the interface is drawn to pictures until the X11 window lands.

![Edit workspace](docs/media/edit.png) [docs/coverage.md](docs/coverage.md) tracks every feature against After Effects, and [docs/roadmap.md](docs/roadmap.md) lists the order of work.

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

The program is written to `build/release/linux/slate`. It is one static file that uses system calls directly. `make ARCH=arm64` builds for 64-bit ARM.

## Running

| Command | Does |
| --- | --- |
| `slate` | Opens the studio. `--light` starts in the light theme. |
| `slate --version` | Prints the version. |
| `slate --smoke-window` | Opens the window, draws 30 frames and exits. |
| `slate --self-test` | Runs every self-test and exits with 1 if any fails. `--only <part>` runs the tests whose name contains the part. |
| `slate --capture <file.png>` | Draws the interface without opening a window and writes it as a PNG. Options: `--width`, `--height`, `--scale 1.25`, `--light`, `--workspace motion`. |
| `slate --audit` | Lays out every workspace at 1920, 1440 and 1100 pixels wide, at 100, 125 and 150% scale, dark and light, and reports clipped, colliding or off-grid text and controls. |

The self-tests, audit and captures never read or write user settings.
