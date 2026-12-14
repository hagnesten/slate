# Sample plugins

The samples live in [sdk/samples](../../sdk/samples), one C file each, built with the commands in the [SDK reference](sdk.md#building). The self-test `plugins_build_load_and_render` builds them all with the clang it finds (Visual Studio's on Windows, the system one on Linux, or the one named by `SLATE_CLANG`), loads them and checks what they draw and do.

| Sample | Adds | What it shows |
| --- | --- | --- |
| [glow](../../sdk/samples/glow/glow.c) | Effect `fx_sample_glow` with threshold, radius, intensity and color | Taking memory from Slate, four passes on the thread pool (bright parts, blur across, blur down, add back), scaling a pixel size by the draft scale, a color setting |
| [block_wipe](../../sdk/samples/block_wipe/block_wipe.c) | Transition `fx_sample_block_wipe` with completion, block size, softness and seed | A transition: the layer disappears block by block in a scattered order as completion goes from 0 to 100 |
| [beat_pulse](../../sdk/samples/beat_pulse/beat_pulse.c) | Effect `fx_sample_beat_pulse` with strength, window and base | A beat-reactive effect: `host->loudness` measures the sound just before each frame and brightens the picture with it |
| [star_field](../../sdk/samples/star_field/star_field.c) | Action `sample_star_field` (`slate_sample_star_field` over MCP) with count and seed | An MCP action that builds layers by calling Slate's own actions through `host->call`, as one undo step |

The test also builds [sdk/tests/crash](../../sdk/tests/crash/crash.c), which crashes on purpose in a worker thread, on the calling thread and in an action, to check that Slate catches each crash, turns the plugin off and keeps rendering.

## What the test checks

| Sample | Check |
| --- | --- |
| glow | A white dot keeps its white center, gets a soft halo 30 pixels out and none 80 pixels out |
| block_wipe | A white layer is fully there at 0, about half there at 50 and gone at 100 |
| beat_pulse | In silence the picture is the base brightness: half the grey at base 0.5 |
| star_field | The action adds three layers to the composition |
| crash | Each of the three crashes is caught, the plugin is off afterwards, and the glow on the same composition still renders |

An importer and a panel sample follow with the next version of the interface, which adds importers and panels.