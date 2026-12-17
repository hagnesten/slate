# Sample plugins

The samples live in [sdk/samples](../../sdk/samples), one C file each, built with the commands in the [SDK reference](sdk.md#building). The self-test `plugins_build_load_and_render` builds them all with the clang it finds (Visual Studio's on Windows, the system one on Linux, or the one named by `SLATE_CLANG`), loads them and checks what they draw and do.

| Sample | Adds | What it shows |
| --- | --- | --- |
| [glow](../../sdk/samples/glow/glow.c) | Effect `fx_sample_glow` with threshold, radius, intensity and color | Taking memory from Slate, four passes on the thread pool (bright parts, blur across, blur down, add back), scaling a pixel size by the draft scale, a color setting |
| [block_wipe](../../sdk/samples/block_wipe/block_wipe.c) | Transition `fx_sample_block_wipe` with completion, block size, softness and seed | A transition: the layer disappears block by block in a scattered order as completion goes from 0 to 100 |
| [beat_pulse](../../sdk/samples/beat_pulse/beat_pulse.c) | Effect `fx_sample_beat_pulse` with strength, window and base | A beat-reactive effect: `host->loudness` measures the sound just before each frame and brightens the picture with it |
| [ppm_import](../../sdk/samples/ppm_import/ppm_import.c) | Importer for `.ppm`, `.pgm` and `.pnm` | An importer: text and binary portable pixmaps, color and grey, 8 and 16 bits, read without any help from Slate |
| [star_field](../../sdk/samples/star_field/star_field.c) | Action `sample_star_field` (`slate_sample_star_field` over MCP) with count and seed | An MCP action that builds layers by calling Slate's own actions through `host->call`, as one undo step, and two menu items under Layer > Star field that run it with different counts |
| [y4m](../../sdk/samples/y4m/y4m.c) | Exporter and movie importer `y4m` for `.y4m` files | A movie format both ways: renders uncompressed YUV4MPEG2 video, 8-bit 4:4:4 full range with BT.709 colors, which ffmpeg and most players read, and imports YUV4MPEG2 in 4:4:4 or 4:2:0, full or limited range, such as ffmpeg writes |
| [sky_layer](../../sdk/samples/sky_layer/sky_layer.c) | Generator `fx_sample_sky` and layer types Sky and Night sky (`layer_add_sky`, `layer_add_night_sky`) | Layer types: one with the effect's defaults and one with its own settings, both under Layer > New plugin layer; the sky effect also has a GPU path in Slate's shading language |
| [spot_tool](../../sdk/samples/spot_tool/spot_tool.c) | Viewer tool `sample_spot` (Spot) | A tool: drag out from a center to draw a round spot as wide as the drag, orange with Shift |
| [quick_panel](../../sdk/samples/quick_panel/quick_panel.c) | Panel `quick_layers` | A panel: two buttons side by side that add a title or a box, a checkbox and a slider whose values the plugin keeps, and a line of text it updates |
| [hello](../../sdk/samples/hello/hello.c) | Command Hello Slate (`plugin_run_hello_slate`) in Edit > Plugins with Ctrl+Shift+H | An IDA-style plugin: a plain `.dll` or `.so` with only a descriptor, which adds a text layer greeting its argument; it stays unloaded until its first run, needs an open composition and reads the `hello` option |
| [decline](../../sdk/samples/decline/decline.c) | Command Sample Decline, only when asked for | An `init` that declines to load unless the `decline` option is `load` |
| [run_once](../../sdk/samples/run_once/run_once.c) | Command Run Once | `SLATE_PLUGIN_UNLOAD`: unloaded after every run and loaded again for the next, so its run count starts over |

The test also builds [sdk/tests/crash](../../sdk/tests/crash/crash.c), which crashes on purpose in a worker thread, on the calling thread, in an action, in a panel, in a tool and in its hidden command, to check that Slate catches each crash, turns the plugin off and keeps rendering. The command samples are built by `plugin_commands_run_unload_and_reload` as `.dll` or `.so` files, with [sdk/tests/plain](../../sdk/tests/plain/plain.c), a library that is not a plugin, and [sdk/tests/rebuild](../../sdk/tests/rebuild/rebuild.c), which the test builds twice; [Plugin commands](commands.md#samples) lists what it checks.

## What the test checks

| Sample | Check |
| --- | --- |
| glow | A white dot keeps its white center, gets a soft halo 30 pixels out and none 80 pixels out |
| block_wipe | A white layer is fully there at 0, about half there at 50 and gone at 100 |
| beat_pulse | In silence the picture is the base brightness: half the grey at base 0.5 |
| ppm_import | A binary color pixmap and a text grey one decode to the right sizes and linear values, and a pixmap with no pixels is refused |
| star_field | The action adds three layers to the composition; the A few stars menu item sits in Layer > Star field, adds twelve and goes away with one undo |
| quick_panel | Pressing Title and Box with `plugin_panel_press` adds the two layers, and pressing a label the panel does not have is refused |
| y4m | Five frames of a 320 by 180 composition at 10 fps make a file with the exact header and size, the white dot bright and the corner black in the first frame's luma, and a `.mov` path with `format=y4m` is refused; importing that file back gives footage of 320 by 180 at 10 fps and five frames whose pictures match the render |
| sky_layer | Night sky adds one layer with the sky effect as one undo step, dark at the top and lighter toward the horizon; the GPU path matches the processor path within 0.003 on Direct3D's software device, and a shader with an unknown name is refused |
| spot_tool | A drag from 100,50 adds Spot 1 centered there, and one undo removes it |
| crash | Each of the five crashes (worker thread, calling thread, action, panel, tool) is caught, the plugin is off afterwards, and the glow on the same composition still renders; the sixth, in its command, is checked by `plugin_commands_run_unload_and_reload` |
| hello | Loaded from `hello.dll` or `hello.so` and asleep until run; Edit > Plugins > Hello Slate with Ctrl+Shift+H; refused without a composition; `plugin_run arg=world` adds Hello, world as one undo step; with the `hello` option set to Howdy it adds Howdy, again; pressing Ctrl+Shift+H in the window runs it |
| decline | Skipped as declined at first; loads once the `decline` option is `load` |
| run_once | Unloaded after a run with its `term` logged; the next run loads it again and counts run 1 again |