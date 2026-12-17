# SDK reference

The whole interface is [sdk/slate_plugin.h](../../sdk/slate_plugin.h). It uses only C's built-in types and includes nothing, so a plugin needs no runtime library. `SLATE_PLUGIN_VERSION` is 2, and Slate still loads plugins built against version 1 (`SLATE_PLUGIN_OLDEST`); a plugin built for version 2 needs a Slate that speaks version 2.

## Entry points

```c
SLATE_EXPORT const slate_plugin* slate_plugin_main ( const slate_host* host );

SLATE_EXPORT const slate_descriptor slate_plugin_descriptor = { ... };
```

A plugin exports either or both. Slate calls `slate_plugin_main` once, right after loading the file. Return a pointer to a `slate_plugin` that stays valid while the plugin is loaded (a global is the usual choice), or 0 to refuse to load, for example when `host->version` is older than the plugin needs. `slate_plugin_descriptor` is a global that describes one command in the style of an IDA plugin; see [Plugin commands](commands.md) and `slate_descriptor` below.

Slate keeps a plugin that adds effects, actions or any other part loaded until Slate closes or `plugin_reload` loads a new build of it, so pointers into it stay good while it is loaded. A plugin that only adds a command may be unloaded between runs, as its descriptor asks. Before reloading or closing, Slate calls the descriptor's `term`.

## slate_plugin

| Field | Meaning |
| --- | --- |
| `version` | `SLATE_PLUGIN_VERSION` at the time the plugin was built; Slate refuses versions before 1 and after 2 |
| `name` | Unique name shown in `plugin_list`; a second plugin with the same name is refused |
| `about` | One sentence on what it does |
| `effects`, `effect_count` | The effects it adds, at most 64 |
| `actions`, `action_count` | The actions it adds, at most 64 |
| `importers`, `importer_count` | The picture formats it reads, at most 16 |
| `panels`, `panel_count` | The panels it adds, at most 16 |
| `menu_items`, `menu_item_count` | The menu items it adds, at most 32 |
| `tools`, `tool_count` | The viewer tools it adds, at most 16 |
| `layer_types`, `layer_type_count` | The layer types it adds, at most 16 |
| `exporters`, `exporter_count` | The file formats it renders to, at most 16 |
| `movie_importers`, `movie_importer_count` | The movie formats it reads, at most 16 |
| `descriptor` | Version 2: the plugin's command, a `slate_descriptor`, or 0; read only when `version` is 2 |

## slate_descriptor

A command in Edit > Plugins with an optional hotkey, run with a text argument; the IDA-style part of the interface. [Plugin commands](commands.md) has the whole story: when Slate calls `init`, `run` and `term`, what `init` answers mean, the flags, options, unloading and reloading.

| Field | Meaning |
| --- | --- |
| `version` | `SLATE_PLUGIN_VERSION`; descriptors start at 2 |
| `flags` | `SLATE_PLUGIN_UNLOAD` (unload after each run), `SLATE_PLUGIN_HIDE` (not in the menu), `SLATE_PLUGIN_STARTUP` (load at startup and stay loaded), `SLATE_PLUGIN_FIX` (never unloaded while Slate runs), `SLATE_PLUGIN_NEEDS_COMP` (needs an open composition), or 0 |
| `init ( host )` | Returns `SLATE_PLUGIN_SKIP` to decline loading, `SLATE_PLUGIN_OK` to be loaded only when run, or `SLATE_PLUGIN_KEEP` to stay loaded; 0 counts as keep |
| `run ( host, argument )` | Does the command's work; returns 1, or 0 when it failed |
| `term ( host )` | Called before the plugin is unloaded; may be 0 |
| `comment`, `help` | One line, and longer help |
| `name` | The command's name in the menu, the finder and `plugin_run` |
| `hotkey` | Keys such as `Ctrl+Shift+H`, or 0 |

## slate_effect

| Field | Meaning |
| --- | --- |
| `name` | Lowercase name with underscores, unique among all effects; the action is `fx_` followed by it |
| `title` | Name shown in the Effects panel and inspector |
| `group` | Group in the Effects panel, such as Blur, Stylize, Transition or Generate; Plugins when left empty |
| `about` | One sentence shown in the panel and the API |
| `params`, `param_count` | Its settings, at most eight |
| `render` | `int render ( const slate_host* host, const slate_frame* frame )`; returns 1 when it drew the frame, 0 to leave the picture as it was |
| `shade` | Optional GPU path: the same effect written in Slate's shading language (see below), or 0 |

### GPU path

When the render device is the GPU (`render_device device=gpu`, on Windows through Direct3D), an effect with `shade` runs as a GPU program instead of calling `render`, in previews, the render queue and background renders alike; with the processor, or when the GPU is not available, Slate calls `render`. Both paths must draw the same picture. Slate checks that the shader compiles when it loads the plugin, and refuses the plugin with the compiler's message when it does not.

The shader is a short program run once per pixel. It reads `under` (the pixel before the effect, premultiplied linear RGBA), `pos` (the pixel's column and row) and `size` (the picture's width and height), and the settings as `p0`, `p1` and so on in the order of `params`, each four numbers: a number in `.x`, a point in `.x` and `.y`, a color in all four. It writes the result to `out`. Names are made by assigning to them; `vec`, `mix`, `step`, `clamp`, `min`, `max`, `abs`, `pow`, `exp2`, `encode` and `decode` (to and from the display curve) are among its functions, and passes separated by `---` run one after another. The sky sample's shader:

```c
const char sky_shade [ ] =
	"down = pos.y / max(size.y - 1, 1);"
	"h = p3.x / 100;"
	"blend = mix(down / max(h, 0.001), 1, step(h, down));"
	"shine = max(1 - abs(down - h) * 6, 0);"
	"shine = shine * shine;"
	"rgb = p0 + (p1 - p0) * blend + p2 * shine;"
	"out = vec(rgb.x, rgb.y, rgb.z, 1);";
```

## slate_param

| Field | Meaning |
| --- | --- |
| `name` | Setting name used in scripts and MCP, such as `radius` |
| `about` | One sentence shown with it |
| `kind` | `SLATE_NUMBER`, `SLATE_ANGLE`, `SLATE_CHECKBOX` (0 or 1), `SLATE_COLOR` (red, green, blue, alpha from 0 to 1) or `SLATE_POINT` (x and y in pixels) |
| `start` | The default; a color uses all four, a point the first two |
| `least`, `most` | The range a number is kept in; leave both 0 for no limit |

Colors arrive in the frame in Slate's working color space, ready to multiply with the pixels. Points arrive scaled to the frame, so they stay on the same spot in draft previews.

## slate_frame

| Field | Meaning |
| --- | --- |
| `source` | The picture before the effect; read it, never write it |
| `target` | Where the result goes; the same size as `source`, and it starts as a copy of it |
| `values` | `values [ i ] [ 0..3 ]` is setting `i` at this frame: numbers in `[ 0 ]`, points in `[ 0 ]` and `[ 1 ]`, colors in all four |
| `value_count` | How many settings there are |
| `time` | Seconds from the start of the composition |
| `rate`, `frame` | Frames per second and the frame number |
| `length` | The composition's length in seconds |
| `scale` | 1 at full size, 0.5 at half-resolution drafts and so on; multiply sizes in pixels by it |
| `seed` | A number that differs per layer and effect, for repeatable noise |
| `host_data` | Slate's own; pass the frame back to `host->loudness` |

Pictures (`slate_image`) are `width` by `height` pixels, four floats each (red, green, blue, alpha), rows from the top, linear light with premultiplied alpha. Values above 1 are allowed and kept.

## slate_host

| Field | Meaning |
| --- | --- |
| `version` | The interface version Slate speaks |
| `parallel ( work, user, total )` | Calls `work ( user, first, last )` on Slate's thread pool for slices of `0..total`, and returns when all are done; use it for rows or columns |
| `log ( text )` | Adds a line to Slate's plugin log, read with `plugin_log` |
| `loudness ( frame, from, to )` | How loud the composition's sound is between two times in seconds, as the root mean square of the samples (0 is silence, about 0.7 a full-scale sine) |
| `call ( action, arguments, result, room )` | Runs any Slate action by name with JSON arguments, writes its JSON result (or the error) into `result`, and returns 1 on success |
| `memory ( bytes )`, `release ( block )` | Memory from Slate's heap |
| `option ( name )` | Version 2: the text of the plugin option `name`, given as `--plugin-option name:value` when Slate starts or set with `plugin_option`, or 0 when there is none |

## slate_action

| Field | Meaning |
| --- | --- |
| `name` | The action's name; over MCP it is `slate_` followed by it |
| `title`, `about` | Shown in the finder, menus and the API |
| `arguments`, `argument_count` | Each `slate_argument` has a `name`, `about` and whether it is `required`; at most 12 |
| `changes` | 1 when the action changes the project, which makes it one undo step |
| `run` | `int run ( const slate_host* host, const char* arguments, char* result, int room )`: `arguments` is a JSON object; write a JSON object into `result` (at most `room` bytes with the ending zero) and return 1, or write a message and return 0 |

## slate_importer

An importer reads still pictures in a format Slate does not know. Slate tries its own decoders first and asks importers only for files none of them read; numbered sequences use the importer for each frame.

| Field | Meaning |
| --- | --- |
| `name`, `about` | Shown in `plugin_list` |
| `endings` | The file endings it reads, separated by semicolons, such as `.ppm;.pgm` |
| `probe ( host, data, size )` | Returns 1 when the bytes are in its format; it must not crash on anything, since every unknown file passes through it |
| `measure ( host, data, size, width, height )` | Sets the picture's size in pixels and returns 1 |
| `decode ( host, data, size, target )` | Fills `target` (already sized and cleared) with red, green, blue and alpha from 0 to 1 as stored in the file, without premultiplying, and returns 1 |

Slate premultiplies the result and converts it from sRGB, or from the color space the user set for the footage, into the working space. Once `probe` has said yes, a failure in `measure` or `decode` stops the import with no other importer tried.

## slate_movie_importer

A movie importer reads moving pictures in a format Slate does not know. Slate tries its own formats first; the footage then behaves like any other movie, scrubbing, playing, proxying and rendering. Slate keeps the file's bytes and asks for frames as it needs them.

| Field | Meaning |
| --- | --- |
| `name`, `about`, `endings` | As for `slate_importer` |
| `probe ( host, data, size )` | Returns 1 when the bytes are in its format; it must not crash on anything |
| `measure ( host, data, size, width, height, rate, frames )` | Sets the picture size, frames per second and frame count, and returns 1 |
| `decode ( host, data, size, index, target )` | Fills `target` (already sized and cleared) with frame `index` as red, green, blue and alpha from 0 to 1 as stored, without premultiplying, and returns 1 |

`decode` may run on any thread and for several frames at once, so keep no state between calls. Frames are converted from the footage's color space like still pictures.

## slate_panel

A panel shows up as a tab in the Plugin panels view (`panel_place slot=right panel=plugin_panels`). It is drawn immediate-mode: Slate calls `draw` every time the view repaints, and the plugin lays out its items from top to bottom by calling the functions in `slate_ui_calls`. There is nothing to create or free, and a panel keeps its own state (a checkbox's value, a slider's position) in its own variables.

| Field | Meaning |
| --- | --- |
| `name` | Unique name, used by `plugin_panel_press` and `plugin_list` |
| `title` | The tab's label; the name when left empty |
| `about` | One line shown under the tabs |
| `draw` | `void draw ( const slate_host* host, const slate_ui_calls* calls, slate_ui* ui )` |

| Call | Draws |
| --- | --- |
| `heading ( ui, text )` | A small caption that starts a new section across the whole width |
| `text ( ui, text )` | A line of text |
| `button ( ui, label )` | A button; returns 1 in the call where it was clicked |
| `toggle ( ui, label, on )` | A checkbox; returns the new value, so write `on = calls->toggle ( ui, "Label", on );` |
| `slider ( ui, label, value, least, most )` | A slider with its value printed beside the label; returns the new value |
| `columns ( ui, count )` | Puts the following items side by side in up to six equal columns, until the next `columns` or `heading` |

Labels identify items, so keep them unique within a panel. `draw` runs on the main thread, so it may call `host->call` to change the project, usually in answer to a button. `plugin_panel_press panel= item=` runs `draw` once without painting and reports the item with that label as clicked, which is how scripts, tests and MCP agents press panel buttons. A crash in `draw` is caught like any other, and the plugin is turned off.

```c
int centered = 1;

void quick_draw ( const slate_host* host, const slate_ui_calls* calls, slate_ui* ui ) {
	char answer [ 512 ];

	calls->heading ( ui, "Add" );

	if ( calls->button ( ui, "Box" ) )
		host->call ( "layer_add_shape", "{\"shape\": \"rectangle\", \"width\": 480, \"height\": 270}", answer, 512 );

	centered = calls->toggle ( ui, "Center new layers", centered );
}

const slate_panel quick_panels [ 1 ] = {
	{ "quick_layers", "Quick layers", "Adds a box with one click.", quick_draw }
};
```

## slate_menu_item

A menu item puts an action, with arguments filled in, into one of Slate's menus. The action can be the plugin's own, another plugin's or one of Slate's.

| Field | Meaning |
| --- | --- |
| `name` | Unique action name for the item, so it can also be run from scripts and MCP |
| `menu` | `File`, `Edit`, `Composition`, `Layer`, `Effect`, `Animation`, `View`, `Window` or `Help` |
| `group` | A submenu to put it in, such as the plugin's name; 0 puts it in the menu itself |
| `title` | The item's label |
| `action` | The action it runs |
| `arguments` | A JSON object of arguments for that action, or 0 for none; arguments given when the item is run from a script are added on top |

```c
const slate_menu_item star_menu [ 1 ] = {
	{ "sample_star_field_many", "Layer", "Star field", "Many stars", "sample_star_field", "{\"count\": 80}" }
};
```

The item is one undo step when the action it runs changes the project.

## slate_tool

A tool appears as a button in the viewer's bar next to Pen. While it is chosen, pressing, dragging and letting go in the viewer call its `use` function instead of moving layers.

| Field | Meaning |
| --- | --- |
| `name` | Unique name, used by `viewer_tool tool=` and `plugin_tool_use` |
| `title` | The button's label |
| `about` | One sentence on what it does |
| `use` | `int use ( const slate_host* host, const slate_tool_event* event )`; returns 1, or 0 when it failed |

| `slate_tool_event` | Meaning |
| --- | --- |
| `step` | `SLATE_TOOL_PRESS` when the button goes down, `SLATE_TOOL_DRAG` each time the pointer moves while held, `SLATE_TOOL_RELEASE` when it is let go |
| `x`, `y` | Where the pointer is, in composition pixels from the top left |
| `start_x`, `start_y` | Where the press started |
| `time` | The composition's current time in seconds |
| `shift` | 1 while Shift is held |
| `width`, `height` | The composition's size in pixels |

`use` runs on the main thread and may call `host->call`. Everything a tool does between the press and the release is one undo step named after the tool. `plugin_tool_use tool= x= y= to_x= to_y=` presses at one point, drags to the other and lets go, the way scripts, tests and MCP agents use a tool.

## slate_layer_type

A layer type is a kind of layer drawn by a generator effect, from the plugin itself or from Slate. Slate adds `layer_add_<name>` with the effect's settings as arguments and puts New *title* under Layer > New plugin layer. The new layer fills the composition and carries the effect, so its look keyframes, takes expressions and renders everywhere like any other layer.

| Field | Meaning |
| --- | --- |
| `name` | Unique name; the action is `layer_add_` followed by it |
| `title` | Shown in the menu as New *title*, and the new layer's name when none is given |
| `about` | One sentence on what it adds |
| `effect` | The generator that draws it, such as `sample_sky` or Slate's `gradient` |
| `settings` | A JSON object of the effect's settings for this type, or 0 for its defaults; arguments given to the action go on top |

```c
const slate_layer_type sky_types [ 1 ] = {
	{ "night_sky", "Night sky", "Adds a dark sky.", "sample_sky", "{\"top\": \"#000005\", \"horizon\": 80}" }
};
```

Adding the layer is one undo step.

## slate_exporter

An exporter adds a file format to the render queue. `render_add path=clip.y4m` picks the exporter whose ending matches the path, or `format=<name>` names it; the job then renders like any other, in the window's queue, from scripts and over MCP. Slate opens the file and hands the plugin a `write` function, so the plugin needs no file access of its own.

| Field | Meaning |
| --- | --- |
| `name` | Unique format name, as `render_add format=` takes it |
| `about` | One sentence on the format |
| `ending` | The file ending, such as `.y4m` |
| `begin ( host, out )` | Called once before the first frame; may be 0 |
| `frame ( host, out, picture, index )` | Called for every frame in order, `index` from 0 |
| `finish ( host, out )` | Called once after the last frame; may be 0 |

| `slate_export` | Meaning |
| --- | --- |
| `write ( sink, bytes, size )` | Appends bytes to the file; returns 0 when the disk refuses |
| `sink` | Pass it back to `write` |
| `width`, `height`, `rate`, `frames` | The size of each frame, frames per second and how many frames come |
| `user` | The plugin's own pointer, kept between calls |

Frames arrive as four floats per pixel from 0 to 1, red, green, blue and alpha, rows from the top, without premultiplied alpha and encoded for the job's color space (sRGB unless `render_add space=` says otherwise), the same values Slate writes into its PNG files. Each function returns 1, or 0 to stop the render; a failed render removes the file. A crash is caught, the plugin is turned off and the job fails with the crash as its note.

## Rules

- Never write to `source`, and never keep pointers to the frame after `render` returns.
- `render` may run on any thread and at the same time for different layers, so keep no state between calls outside the frame.
- Do not call `host->call` from inside `render`.
- Plugins are trusted code: a crash is caught and the plugin is turned off, but a plugin that writes over Slate's memory can still corrupt it. Only load plugins you trust.

## Building

Build a shared library that exports `slate_plugin_main` or `slate_plugin_descriptor`, and leave out the runtime library. Name it with the system's own ending, `.dll` on Windows or `.so` on Linux, or with `.slx`:

| System | Command |
| --- | --- |
| Windows | `clang --target=x86_64-pc-windows-msvc -O2 -shared -nostdlib -ffreestanding -fno-builtin -mno-stack-arg-probe -fvisibility=hidden -fuse-ld=lld -Wl,/NOENTRY -Wl,/NOIMPLIB -o glow.dll glow.c` |
| Linux | `clang -O2 -shared -fPIC -nostdlib -ffreestanding -fno-builtin -fvisibility=hidden -fuse-ld=lld -Wl,-z,defs -o glow.so glow.c` |
| macOS | `clang -O2 -dynamiclib -nostdlib -ffreestanding -fno-builtin -fvisibility=hidden -undefined dynamic_lookup -o glow.slx glow.c` |

On Windows the header defines `_fltused` for plugins built without the runtime library. With a runtime library, the usual compiler settings work too, Visual Studio's DLL projects included, as long as the library exports `slate_plugin_main` or `slate_plugin_descriptor`. Libraries a plugin needs can sit next to it in the plugins folder: Slate skips them because they export neither, and Windows finds them there when it loads the plugin.