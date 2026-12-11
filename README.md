# Slate

Slate is a video editor and motion graphics studio: cut, composite, animate, grade, mix and deliver in one window, with every action also available as an MCP tool.

It is written from scratch. There is no C runtime and no third-party code: codecs, containers, fonts, the interface rasterizer and the MCP server all live in this repository. The program links only the operating system's own entry points.

## State

Early. The base library, the system layer, the font reader and text rasterizer, PNG, the theme, interface motion and the self-test runner are in place on Windows and Linux. [docs/coverage.md](docs/coverage.md) tracks every feature against After Effects, and [docs/roadmap.md](docs/roadmap.md) lists the order of work.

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
| `slate --version` | Prints the version. |
| `slate --self-test` | Runs every self-test and exits with 1 if any fails. `--only <part>` runs the tests whose name contains the part. |
| `slate --capture <file.png>` | Draws a frame without opening a window and writes it as a PNG. `--light` uses the light theme. |

The self-tests and captures never read or write user settings.
