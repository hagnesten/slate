# Plugins

Slate loads native plugins written in C or C++ against one header, [sdk/slate_plugin.h](../../sdk/slate_plugin.h). The interface is Slate's own: plain C, versioned, with no runtime library on either side, so a plugin is a few kilobytes and builds with any C compiler.

| Page | What is in it |
| --- | --- |
| [SDK reference](sdk.md) | Every type and function in the header, what Slate guarantees and what a plugin must do |
| [Tutorial](tutorial.md) | A plugin from an empty file to an effect in the Effects panel, step by step |
| [Samples](samples.md) | The sample plugins in [sdk/samples](../../sdk/samples) and how to build them |
| [Script plugins](scripts.md) | Plugins written as a `plugin.json` and Slate Script, Python or JavaScript files, which reload while Slate runs |

## What a plugin is

A plugin is a shared library with the ending `.slx`: a DLL on Windows, a `.so` on Linux and a `.dylib` on macOS. It exports one function, `slate_plugin_main`, which returns a table of what it adds. Version 1 of the interface adds:

- **Effects** with up to eight settings (numbers, angles, checkboxes, colors and points). Settings are ordinary Slate properties, so they keyframe, take expressions and appear in the inspector, and each effect gets an `fx_` action like the built-in ones, so scripts and MCP add it the same way.
- **Transitions and generators**, which are effects too: a transition hides the layer as a `completion` setting goes from 0 to 100, and a generator ignores the picture it is given.
- **Actions**, which Slate lists with its own and offers over MCP as `slate_<name>`. An action gets its arguments as JSON and can run any of Slate's actions through the host.
- **Importers** for still-picture formats Slate does not read itself, used for single pictures and numbered sequences.
- **Exporters** that add file formats to the render queue, picked by the file ending or by name.
- **Movie importers** for video formats Slate does not read itself, decoding frames on demand.
- **Panels** with headings, text, buttons, checkboxes and sliders, shown as tabs in the Plugin panels view and pressed from scripts with `plugin_panel_press`.
- **Menu items** in Slate's File, Edit, Composition, Layer, Effect, Animation, View, Window and Help menus, alone or in a submenu, each running an action with arguments filled in.
- **Viewer tools**, shown next to Pen in the viewer's bar, which get the press, every drag step and the release in composition pixels, each gesture one undo step.
- **Layer types**, layers drawn by a generator effect with preset settings, added from Layer > New plugin layer or with `layer_add_<name>`.

Effects get the frame as linear-light, premultiplied 32-bit float RGBA, the time, frame rate and frame number, the draft scale and the settings. They can split their work across Slate's thread pool with `host->parallel`, ask how loud the composition's sound is around the frame with `host->loudness`, and take memory from Slate with `host->memory`.

## Where Slate looks

| Place | When |
| --- | --- |
| `plugins` next to the Slate program | Every start; `--no-plugins` skips it |
| `plugins` next to a project file | When the project opens |
| Any `.slx` file | `plugin_load path=...`, from a script or over MCP |

Background and split renders run in other Slate processes; each one loads the same plugins first, so plugin effects render there too.

## The Plugins panel

![The Plugins panel with the sample plugins loaded and the crash test turned off](../media/plugins_panel.png)

The Plugins panel lists every loaded plugin with what it adds and an On button, and the files that could not be loaded with the reason. A plugin turned off after a crash shows the crash in red; pressing its button turns it back on. Choosing a plugin shows its file, how many times Slate called it and the effects, actions and importers it adds with their action names. Load plugin opens a file dialog. Put the panel in a workspace by dragging a panel's title onto a slot, or with `panel_place slot=right panel=plugins`. A [light version](../media/plugins_panel_light.png) of the picture is also in the docs.

## The Plugin panels view

![The Plugin panels view showing the Quick layers sample panel](../media/plugin_panels.png)

Panels that plugins add appear as tabs in the Plugin panels view, one tab each, with the panel's own line of help under the tabs. Place it with `panel_place slot=right panel=plugin_panels`. A [light version](../media/plugin_panels_light.png) of the picture is also in the docs.

## Menu items

![The Layer menu with the star field sample's submenu open](../media/plugin_menus.png)

Menu items from plugins sit in Slate's menus next to its own, here the star field sample's Layer > Star field submenu. A [light version](../media/plugin_menus_light.png) is also in the docs.

## Viewer tools

![The viewer with the Spot tool chosen, three spots and a note drawn with the sample tools](../media/plugin_tools.png)

Tools from plugins sit in the viewer's bar after Pen; here Spot (a native sample) is chosen, and Note (a script sample) dropped the note pointing at the orange spot. A [light version](../media/plugin_tools_light.png) is also in the docs.

## Layer types

![The Layer menu's New plugin layer submenu over a Sky layer from the sky_layer sample](../media/plugin_layers.png)

Layer types from plugins are listed under Layer > New plugin layer; the picture shows a Sky layer from the sky_layer sample with its settings in the inspector, and the two backdrops from the backdrops script sample in the menu. A [light version](../media/plugin_layers_light.png) is also in the docs.

## Crashes

Every call into a plugin, on the calling thread and on every worker thread of `host->parallel`, runs inside a guard. If the plugin crashes, Slate catches it, turns the plugin off, keeps the picture as it was before the effect, records the problem and carries on; the project is never lost. `plugin_list` shows the problem and `plugin_enable plugin=Name on=true` turns the plugin back on. The self-test `plugins_build_load_and_render` crashes a plugin on purpose on a worker thread, on the calling thread and in an action, and checks that Slate catches all three.

## Actions

| Action | Does |
| --- | --- |
| `plugin_list` | Lists the loaded plugins with what each adds, whether it is on, how often it ran and its last problem, and the files that failed to load and why |
| `plugin_load path=` | Loads one `.slx` file |
| `plugin_enable plugin= on=` | Turns a plugin on or off |
| `plugin_log` | What plugins wrote with `host->log`, and how many crashes were caught |
| `plugin_panel_press panel= item=` | Presses a button or flips a checkbox in a plugin's panel |
| `plugin_tool_use tool= x= y= to_x= to_y=` | Presses, drags and lets go with a plugin's viewer tool |

## GPU paths

Effects can also carry a GPU path, the same effect in Slate's shading language, which runs when the render device is the GPU (see the [SDK reference](sdk.md#gpu-path)).