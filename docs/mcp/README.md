# Slate MCP server

Slate is its own MCP server. Every action in the program is one definition that becomes a menu entry, a finder entry, a script command and an MCP tool, so the tool list always matches what the interface can do.

## Connecting

Start Slate with `--mcp`. It speaks JSON-RPC 2.0 over standard input and output, one message per line. Standard output carries only those messages: anything else Slate prints while serving, such as the progress lines of `slate_render_start progress=true`, goes to standard error.

```json
{
  "mcpServers": {
    "slate": { "command": "C:/path/to/Slate.exe", "args": [ "--mcp" ] }
  }
}
```

Tools are named `slate_<area>_<verb>`. A call returns one text block holding a JSON object. When a call fails, `isError` is true and the text says what was wrong in plain words, for example `no layer 'Title' in Intro`. A failed call changes nothing.

## Script form

The same actions run from the command line without the `slate_` prefix. Arguments are `key=value`; use quotes for values with spaces, and separate commands with `;` or new lines.

```
slate --run "comp_create name=Intro width=1280 height=720; layer_add_solid name=Card color=#e6c34a; key_add layer=Card property=opacity time=1 value=0"
```

## Addressing things

| Argument | Accepts |
| --- | --- |
| `comp` | A composition name or `id:<number>`. Left out, it means the open composition. |
| `layer` | A layer name, its number from the top (1 is the top), or `id:<number>`. Left out, it means the selected layer. |
| `property` | Every layer has `anchor`, `position`, `scale`, `rotation`, `opacity`. Shape layers add `size`, `roundness`, `points`, `inner`, `fill`, `stroke`, `stroke_width`. Text layers add `font_size`, `tracking`, `leading`, `fill`, `stroke`, `stroke_width`. `slate_property_list` shows what a layer has. |
| `value` | Numbers separated by commas, such as `960,540`. One number for `scale` sets every axis. |
| colors | `#rrggbb` or `#rrggbbaa`. |
| times | Seconds. |

## Tools

### Project and editing

| Tool | Does |
| --- | --- |
| `slate_project_new` | Starts an empty project. |
| `slate_project_open` | Opens a `.slate` file. |
| `slate_project_save` | Saves the project. |
| `slate_project_info` | Lists compositions, unsaved changes and undo steps. |
| `slate_edit_undo` | Takes back the last change. |
| `slate_edit_redo` | Reapplies the last undone change. |
| `slate_edit_history` | Lists the changes that can be undone. |
| `slate_action_list` | Lists every action with its menu and description. |
| `slate_template_list` | Lists the built-in templates and your own (marked `own`), optionally one `group`. |
| `slate_template_apply` | Builds a new composition from a template: `name`, and optionally `title`, `subtitle`, `color`, `background` and `comp`. For a template of your own, `title` and `subtitle` replace the text of layers named Title and Subtitle. |
| `slate_template_save` | Keeps a composition as a template of your own: optional `comp`, `title`, `group` (for example Transitions) and `about`. It appears in the Templates panel of every project. Compositions that use footage or other compositions cannot be saved as templates yet. |
| `slate_comp_expose` | Adds a control to a composition: `property` (a property name such as `opacity` or `fx1.color`, `text` for a text layer's words, `color` for a solid's color, or `background`), optional `layer`, `label` and `comp`. Templates expose their title, second line, accent and background this way. |
| `slate_comp_unexpose` | Takes the control named `label` off the list; the property stays. |
| `slate_comp_controls` | Lists a composition's controls with their kinds (`text`, `color`, `number`, `point`) and current values. |
| `slate_comp_control_set` | Changes the control named `label` to `value`: new words, a color such as `#e6c34a`, a number, or numbers separated by commas. An animated property gets a keyframe at the current time. |
| `slate_template_remove` | Removes one of your own templates by `name`. Built-in templates stay. |

### Compositions

| Tool | Does |
| --- | --- |
| `slate_comp_create` | Creates and opens a composition. |
| `slate_comp_list` | Lists compositions. |
| `slate_comp_set` | Changes name, size, rate, duration or background. |
| `slate_comp_open` | Shows a composition in the viewer and timeline. |
| `slate_comp_time` | Moves the playhead by seconds or frame. |
| `slate_comp_remove` | Deletes a composition. |

### Layers

| Tool | Does |
| --- | --- |
| `slate_layer_add_solid` | Adds a solid color layer. |
| `slate_layer_add_shape` | Adds a rectangle, ellipse, star or polygon with a fill and an optional stroke. |
| `slate_layer_add_text` | Adds a text layer; `\n` starts a new line. |
| `slate_blend_list` | Lists the 38 blend mode names. |
| `slate_layer_add_null` | Adds an invisible layer to parent to. |
| `slate_layer_add_adjustment` | Adds an adjustment layer. |
| `slate_layer_list` | Lists layers from top to bottom. |
| `slate_layer_set` | Changes name, start, in and out points, switches, parent, color, blend mode, and the words, alignment, weight, underline or shape of text and shape layers. |
| `slate_layer_move` | Reorders a layer. |
| `slate_layer_duplicate` | Copies a layer with its keyframes. |
| `slate_shape_trim` | Shows part of a shape's outline with `start`, `end` and `offset` in percent; `draw_seconds=1` keyframes it to draw itself on. Adds `trim_start`, `trim_end` and `trim_offset`. |
| `slate_shape_repeat` | Draws `copies` of a shape, each stepped by `offset`, `rotation` and `scale`. Adds `repeat_copies`, `repeat_offset`, `repeat_rotation` and `repeat_scale`. |
| `slate_shape_part_add` | Adds another `shape` (rectangle, ellipse, star, polygon or path with `points_list`) to a shape layer at `x`, `y` with `width` and `height`, merged by `merge` add, subtract, intersect or exclude. |
| `slate_shape_part_remove` | Takes one added shape off, or all with `part=0`. |
| `slate_shape_operator` | Sets path operators on a shape layer: `offset`, `zig_size` with `zig_ridges`, `twist`, `wiggle_size` with `wiggle_detail`. Each becomes a keyframable property. |
| `slate_shape_path_key` | Keyframes a pen path layer's `points` at `time`; keys with the same number of points blend. |
| `slate_text_animate` | Brings a text layer in or out letter by letter: `preset` type, pop, rise, spin or fade, `at` in or out, `seconds`. It adds `range_start`, `range_end`, `range_soft`, `char_offset`, `char_scale`, `char_rotation` and for fade `char_opacity`, which keyframe like any property. |
| `slate_text_range` | Sets a text layer's range selector: `unit` letters, words or lines, `start`, `end` and `soft` in percent, and what the selected part gets: `opacity`, `color`, `offset` as x,y, `scale` and `rotation`. |
| `slate_text_box` | Turns a text layer into paragraph text that wraps inside a `width` by `height` box, or back to point text with width 0. |
| `slate_font_list` | Lists the installed font families with their styles; optional `family` (part of a name) and `most`. |
| `slate_font_add` | Adds a .ttf, .otf or .ttc file at `path` to this session's fonts without installing it. |
| `slate_text_font` | Sets a text layer's `family` and optional `style` (such as Bold Italic); optional `layer` and `comp`. Without a family the layer goes back to the system face. |
| `slate_layer_3d` | Gives a layer depth: `position` takes a third value and the layer gains `rotation_x` and `rotation_y`. |
| `slate_layer_add_camera` | Adds a camera with `position` and `zoom` that 3D layers are seen through. |
| `slate_layer_add_light` | Adds a point light with `color`, `intensity` and `ambient` that shades 3D layers. |
| `slate_light_set` | Makes a light a `point`, `spot`, `parallel` or `ambient` light, sets where it `aim`s, the spot's `cone_angle` and `cone_feather`, and whether it casts `shadows` with `shadow_darkness` and `shadow_diffusion`. |
| `slate_layer_material` | Sets whether a 3D layer `casts_shadows`, `accepts_shadows` and `accepts_lights`, extrudes it `extrusion` pixels deep and colors its sides with `side_color`. |
| `slate_camera_focus` | Turns a camera's depth of field `on` with the focus `distance` and `aperture`. |
| `slate_track_point` | Follows a spot in the picture from `x`,`y` over `from` to `to` and records its path on a new null layer; with `x2`,`y2` it follows a second spot too and keys rotation and scale. Returns a confidence from 0 to 1. |
| `slate_track_stabilize` | Moves a layer against a `track` so the tracked spot stays still, cancelling rotation and scale too when the track has them. |
| `slate_stabilize_warp` | Smooths a shaky `layer`: measures whole-frame motion, smooths the path over `smoothness` seconds and keys the layer onto it, zooming in when `crop` is on. |
| `slate_track_plane` | Follows a flat surface from four `corners` through a `layer` and pins a `target` layer onto it with a keyed corner pin. |
| `slate_track_attach` | Makes a layer follow a `track`, keeping where it sits on the first tracked frame. |
| `slate_caption_import` | Reads an .srt or .vtt file into timed caption layers, keeping bold, italic, underline, color, voices and placement from the file's tags and cue settings; `slate_caption_export` writes them back. |
| `slate_caption_add` | Adds one caption: `text`, `time`, `seconds`. |
| `slate_caption_export` | Writes the composition's captions as .srt or .vtt. |
| `slate_speech_find` | Listens to the composition and returns the stretches of speech with their times, and how much is spoken and silent. Optional `gap` and `shortest`. |
| `slate_caption_detect` | Adds a caption for each stretch of speech. With `words` (everything said, in order) the words are spread over the speech, at most `per` to a caption; without, each caption is a placeholder. |
| `slate_speech_transcribe` | Recognizes what is said in the composition with Slate's own speech recognizer and returns the full `text` and `segments`, each with `from`, `to`, `text` and `words` (every word with `from`, `to` and `probability`). Optional `model`: a folder holding a Whisper model as `model.safetensors`, `config.json`, `generation_config.json`, `vocab.json` and `added_tokens.json`; the folder used last, then `SLATE_SPEECH_MODEL`, when left out. |
| `slate_caption_transcribe` | Transcribes the composition and adds word-timed captions: each spoken sentence is split into even captions of at most `per` words (7 when left out) and `longest` seconds (6), starting and ending on the words themselves. Optional `model`, `size` and `color`. Returns the `cues`. |
| `slate_silence_remove` | Cuts the quiet stretches out of a layer and closes the gaps, leaving one piece per stretch of speech: optional `layer`, `padding`, `gap` and `shortest`. Keyframes on the layer stay where they were. |
| `slate_beat_markers` | Puts a marker on each beat or sharp hit in the sound: optional `sensitivity` 0 to 100, `clear` and `text`. Returns the beats per minute. |
| `slate_run_script` | Runs a script as one undo step, from `script` text or a `path`. `language` picks commands (Slate's command lines, the default), `ssc` (Slate Script), `python` or `javascript`; a `path` ending in .ssc, .py, .js or .jsx picks it too. For commands it stops at the first failing line unless `keep_going=true`, and always stops when a line that picks the composition or project fails (comp_create, comp_open, comp_duplicate, project_open, project_new, multicam_create), so later lines never edit the wrong one, and returns `failed`, `stopped_at` and the `output` of every line. For the three languages it returns what the script printed (`output`), the value of its last line (`last`), and the `steps` it ran; a run that stops fails with what it printed and the error's file, line and column. Use this rather than many separate calls when the steps depend on each other. See [docs/scripting](../scripting/README.md). |
| `slate_plugin_list` | Lists the loaded plugins (`name`, `path`, `about`, `enabled`, `crashed`, `loaded`, `sleeping`, `version`, `effects`, `actions`, `calls`, `reloads`, `problem`, `adds`, the effects and actions each one adds, and `command` with its `name`, `action`, `comment`, `help`, `hotkey`, `keys`, `menu`, `flags`, `init` answer and `runs`), the plugin files that `failed` to load and why, the libraries `skipped` as not Slate plugins or declined, and the plugin `options`. |
| `slate_plugin_load` | Loads a `.slx`, `.dll` or `.so` plugin, or a script plugin's folder, from `path` and returns what it adds. Its effects then work with `slate_effect_add` and their own `slate_fx_` tools, its actions appear as `slate_` tools and its command as `slate_plugin_run_<name>`. A library that is not a Slate plugin is refused. See [docs/plugins](../plugins/README.md). |
| `slate_plugin_run` | Runs the command of the plugin `name` (its name or its command's name) with the text `arg`, as one undo step, loading it first when it is asleep; returns the `output` it logged, `woke`, `unloaded` and `runs`. Each command is also its own tool, `slate_plugin_run_` and the command's name in lowercase with underscores, taking `arg`. See [Plugin commands](../plugins/commands.md). |
| `slate_plugin_reload` | Loads again every native plugin whose file changed, calling `term` and `init`, and reads changed script plugins; `plugin` reloads one plugin by name whether or not it changed, `all=true` every one. Returns `reloaded`, `problems` and the plugin list. |
| `slate_plugin_option` | Sets the plugin option `name` to `value`, as `--plugin-option name:value` does at start, or returns it when `value` is left out. |
| `slate_plugin_enable` | Turns the `plugin` named on or off with `on`; a plugin that crashed is off until turned on again. |
| `slate_plugin_log` | Returns the plugin `log` (what plugins wrote, crashes, and the libraries skipped and why) and how many plugin `crashes` were caught; `clear=true` empties the log. |
| `slate_shortcut_set`, `slate_shortcut_reset`, `slate_shortcut_list` | Give an `action` new `keys` (Ctrl+ and Shift+ with a letter, digit, F1 to F12 or a named key; empty clears; `replace=true` takes keys from another action), put one or all back to the default, and list shortcuts with their defaults (`changed=true` for changed ones only). |
| `slate_paint_settings` | Sets the Paint panel's `tool` (brush, clone, eraser), `color`, `size`, `hardness`, `opacity`, `duration` (constant, single_frame, write_on), `write_on` seconds and clone offset (`clone_x`, `clone_y`) for strokes painted with `slate_viewer_tool tool=paint`. |
| `slate_text_paragraph` | Sets a text layer's paragraph `align` (left, center, right, justify_left, justify_center, justify_right, justify_all), `indent_left`, `indent_right`, `indent_first`, `space_before` and `space_after` in pixels. |
| `slate_preset_save`, `slate_preset_apply` | Save a layer's effects (settings, keyframes relative to the playhead, expressions) as a named preset in the project, and add a preset's effects to a layer with its animation starting at the playhead. |
| `slate_preset_list`, `slate_preset_remove` | List the project's presets with their effects and key counts, or delete one. |
| `slate_preset_export`, `slate_preset_import` | Write a preset to a `.slp` file, or read one in (optionally renaming it). |
| `slate_tracker_set` | Sets the Tracker panel's point (`x`, `y`), patch `size`, `search` reach, `track` and `target`; `clear=true` forgets the point. `slate_track_point` also takes `direction=backward` to track toward earlier frames. |
| `slate_effect_reset` | Puts every setting of an effect back to its default; keyed settings get a key with the default at the playhead and expressions stay. |
| `slate_info_read` | Reads what the Info panel shows at composition point `x`,`y` (or under the pointer): `color` as hex, `rgba` in 8-bit display values, `linear` light values, the top `layer`, `time` and `frame`; pins the panel to the point unless `pin=false`. |
| `slate_plugin_tool_use` | Uses the plugin viewer tool `tool`: presses at `x`,`y`, drags to `to_x`,`to_y` and lets go, as one undo step; returns what a script tool printed. |
| `slate_plugin_panel_press` | Presses the button or flips the checkbox labeled `item` in the plugin panel `panel`; for a script panel it returns the result of the action the button runs. |
| `slate_scripts_set` | Shows a script in the Scripts panel's editor: `text` in a `language` (ssc, python or javascript), or a file at `path` whose ending picks the language. Leaves the project alone. |
| `slate_scripts_run` | Runs the Scripts panel's script, the same as its Run button, as one undo step; optional `language` switches tabs first. Returns `output`, `failed`, `steps` and the `error_line` it marked. |
| `slate_scripts_open` | Opens a script file in the Scripts panel from `path`, or from a file dialog when left out. |
| `slate_scripts_save` | Saves the Scripts panel's script to the file it came from, or to a new `path` with the same ending as its language. |
| `slate_scripts_debug` | Runs the Scripts panel's script under the debugger, in any of the three languages: it stops at the `breakpoints` (such as `3,7`, or the panel's red dots), or on the first line when there are none or `mode` is `into`. Returns the paused `line`, the `variables` in scope with their values, the `calls` that led there and the output so far. |
| `slate_scripts_step` | Moves the paused script on: `mode` `over` (the default), `into` a function it calls, `out` of the current function, or `continue` to the next breakpoint or the end. Returns the same report. |
| `slate_scripts_break` | Puts a breakpoint on `line` of the panel's script or takes it away (`on`); works before and while debugging. |
| `slate_scripts_console` | Evaluates `text` in the paused script's scope: it reads the variables in scope and can change them, and the result is printed in the panel's output and returned as `console`. |
| `slate_scripts_debug_stop` | Stops the script being debugged and keeps what it printed. |
| `slate_scripts_run_file` | Runs a script file from `path`, or from a file dialog, as one undo step, and shows its output in the Scripts panel. |
| `slate_scripts_startup` | Runs every script in the Startup folder of the Scripts folder, in name order, as Slate does when it starts; `folder` picks another Scripts folder. Returns what ran, failed and printed. |
| `slate_scripts_folder` | Lists the scripts in the Scripts folder, shown under File > Scripts, those in its Startup folder and the dockable ones in its ScriptUI Panels folder, shown under Window > Script panels. |
| `slate_scripts_menu_run` | Runs a script of the Scripts folder by its file `name`, as File > Scripts does. |
| `slate_scriptui_list` | Lists the ScriptUI windows, dialogs and panels that JavaScript scripts have open, each with its `title`, `type`, whether a dialog is `waiting` for its answer, its `size`, the script `file`, and every control's `id`, `type`, `name`, `text`, `enabled`, `box` (x, y, width, height inside the window) and `value`, `items` and `selection` where it has them. |
| `slate_scriptui_press` | Clicks the `control` (its name, text or `#id`) in a script `window` (its title or number from 1): buttons run onClick, checkboxes flip, radio buttons turn on and their siblings off. A dialog's OK or Cancel closes it with 1 or 2 and the script goes on from `show()`. Returns what the script printed and the windows after it. |
| `slate_scriptui_set` | Sets a control's `value` and runs its onChanging and onChange: text for text fields, true or false for checkboxes, a number for sliders and progress bars, an item's index from 0 or its text for lists. |
| `slate_scriptui_close` | Closes a script `window` and runs its onClose; a dialog's `show()` returns `result`, 2 when left out. |
| `slate_scriptui_panel` | Runs a script from the ScriptUI Panels folder by file `name` as a dockable panel: its `this` is a `Panel` shown as a tab in the Script panels view. |
| `slate_scriptui_view` | Shows the Script panels view in the `slot` named (right when left out). |
| `slate_beat_grid` | Finds the composition's tempo, the time of every beat and bar and how strong each beat is, and keeps the grid on the composition. `markers` none, beats or bars; `clear`. Returns `tempo`, `beat`, `first`, `bar`, `downbeat` (which of the first beats starts a bar), `bars` and `confidence`. |
| `slate_beat_snap` | Moves a `layer`'s `edge` (in, out or both) to the nearest beat, or eighth or sixteenth with `division` 2 or 4. Needs a beat grid. |
| `slate_beat_cut` | Splits a `layer` on the beat grid every `every` beats (2 by default), counted from the first bar line, so every piece starts on a beat. Returns the cut times. |
| `slate_beat_accents` | Lists the `count` strongest hits on the sixteenth-note grid (drops, heavy kicks) with their beat, sixteenth and strength; `markers=true` marks them. |
| `slate_marker_add` | Puts a marker on the time ruler at `time`, with optional `text`. |
| `slate_marker_remove` | Removes the marker at `time`, or all with `all=true`. |
| `slate_marker_list` | Lists markers. |
| `slate_marker_go` | Moves the playhead to the `next` or `previous` marker. |
| `slate_layer_split` | Cuts a layer in two at `time`. |
| `slate_layer_trim` | Moves the `in` or `out` point (`side`) to `time`. |
| `slate_layer_slide` | Moves a layer and its keyframes in time, `by` seconds or `to` a time. |
| `slate_edit_insert` | Puts `footage` in at `time`, optionally only `seconds` of it, and pushes everything after later; clips it lands inside are split and the composition grows. |
| `slate_edit_overwrite` | Puts `footage` in at `time` and cuts away the footage and audio layers in its way, moving nothing else. |
| `slate_edit_ripple` | Trims the `in` or `out` edge (`side`) of a layer to `time` or `by` seconds and moves everything after it to keep the timeline closed. |
| `slate_edit_roll` | Moves the cut between a layer and the one that starts where it ends, to `time` or `by` seconds. |
| `slate_edit_slip` | Shows a different part of the source, `by` seconds, without moving the layer. |
| `slate_edit_slide` | Moves a layer `by` seconds between its neighbors, which lengthen and shorten to match. |
| `slate_edit_ripple_delete` | Removes a layer and closes the gap it leaves. |
| `slate_edit_gap` | Opens a gap of `seconds` at `time` by moving later layers, or closes one with a negative number. |
| `slate_audio_detach` | Moves a movie layer's sound onto its own audio layer, with its volume and pan, and mutes the movie. |
| `slate_edit_j_cut` | Starts a clip's sound `seconds` before its picture, detaching the sound first when needed. |
| `slate_edit_l_cut` | Lets a clip's sound run `seconds` past the end of its picture, detaching the sound first when needed. |
| `slate_multicam_offset` | Lines two recordings (`main`, `other`) up by their sound and returns `offset`, the seconds the second started after the first, with a `trust` from 0 to 1. |
| `slate_multicam_create` | Makes a composition the size and length of the `main` camera's footage, showing it throughout, with one sound track (`audio`) under it. |
| `slate_multicam_switch` | Cuts to another camera's `footage` at `time`, kept in step by `offset` (the camera's stored offset when left out); at an existing cut it swaps the camera instead. |
| `slate_multicam_angle` | Adds a camera `footage` to a multicam composition's angles, with an `offset` or one found from the sound. |
| `slate_view_angles` | Shows or hides the multicam angle viewer (`on`); clicking a camera or pressing its number cuts to it at the playhead. |
| `slate_layer_sequence` | Lines the layers up one after another, with an optional `overlap`. |
| `slate_layer_center` | Centers a layer in the frame, on both axes or one. |
| `slate_layer_fit` | Scales a layer to the frame: `contain`, `cover`, `width`, `height` or `stretch`. |
| `slate_layer_precompose` | Moves a layer into a new composition and nests it in place. |
| `slate_comp_duplicate` | Copies a composition and opens the copy. |
| `slate_key_shift` | Moves all keyframes of a property `by` seconds. |
| `slate_layer_rename` | Gives a layer a new `name`. |
| `slate_layer_handle` | Drags one of a layer's handles on the picture from `from_x`, `from_y` (the layer's position when left out) to `to_x`, `to_y`, all in composition pixels, exactly as a drag in the viewer: `handle` is `move`, `anchor` (moves the anchor point while the layer stays put), `rotate` (around the anchor) or one of `top_left`, `top`, `top_right`, `right`, `bottom_right`, `bottom`, `bottom_left`, `left` to scale around the anchor. `even` is the Shift key: one axis for moves, even corners, 45 degree steps. Works through parents, keys keyed properties at the current time and is one undo step. Refuses 3D layers, cameras, lights, sound and locked layers. Reports position, anchor, scale and rotation. |
| `slate_layer_handle_at` | Reports the top layer under composition point `x`, `y` and which handle of the selected layer a press there would grab (`move`, `rotate`, a box handle or `none`); `reach` sets how close counts. |
| `slate_layer_align` | Moves a layer against an `edge` of the frame: `left`, `right`, `top`, `bottom`, `center` or `middle`. Layers without a size of their own, such as text, align by their position point. |
| `slate_layer_distribute` | Spaces the visible, unlocked layers evenly `across` or `down` between the two outermost ones. |
| `slate_layer_solo_only` | Shows one layer alone; called again it brings the others back. |
| `slate_layer_guide` | Marks a layer as a guide or clears the mark (`on`). A guide shows in the viewer but is left out of the render queue, of `render_frame` unless `guides=true`, and of compositions that nest this one. |
| `slate_layer_unlock_all` | Unlocks every layer. |
| `slate_layer_show_all` | Turns every layer on and clears every solo. |
| `slate_layer_flip` | Mirrors a layer `across` or `down`. |
| `slate_layer_reset` | Centers a layer at full size, upright and solid, and removes the keyframes on those properties. |
| `slate_layer_fill_time` | Makes a layer last the whole composition. |
| `slate_layer_select_step` | Selects the `next` layer down or the `previous` one up. |
| `slate_layer_reverse_order` | Turns the stack of layers upside down. |
| `slate_comp_fit` | Sets the composition's length to where its last layer ends. |
| `slate_comp_trim` | Keeps only the time `from` … `to`: everything shifts to start at zero and layers outside are removed. |
| `slate_comp_resize` | Changes `width` and `height` and keeps layers where they were relative to the center. |
| `slate_key_copy` | Copies every keyframe of a `property`. |
| `slate_key_paste` | Pastes the copied keyframes onto a `property` starting at `time`. |
| `slate_key_snap` | Moves every keyframe of a layer onto a whole frame. |
| `slate_key_wiggle` | Adds keyframes that jitter a `property` by up to `amount`, `per_second` times a second, between `from` and `to`, with a `seed`. |
| `slate_key_repeat` | Repeats a property's keyframes end to end `times` more times. |
| `slate_expression_bake` | Replaces a property's expression with one keyframe per frame holding its result. |
| `slate_reframe_auto` | Makes a new composition in another `aspect` (such as 9:16) that pans the source each frame to keep the action in view, `smooth`ed over that many seconds. |
| `slate_timeline_tool` | Picks what dragging a clip in the timeline does: `select`, `ripple`, `roll`, `slip` or `slide`. |
| `slate_comp_work_area` | Sets the work area `from` … `to`, which playback loops inside and new renders default to; `clear=true` removes it. |
| `slate_marker_move` | Moves the marker at `from` to `to`. |
| `slate_key_scale` | Stretches a property's keyframes by `factor`, keeping the first in place. |
| `slate_key_reverse` | Plays a property's keyframes backward. |
| `slate_key_ease` | Sets all keyframes of a property to `ease`, `linear` or `hold`. |
| `slate_key_shape` | Sets the Bezier handles of the keyframe at `time` on `side` (in, out or both): `influence` in percent and `speed` in units a second. |
| `slate_inspector_open` | Opens the `blend`, `matte` or `matte_mode` list under its row in the inspector for the selected layer, or `none` to close it. |
| `slate_graph_mode` | Shows the graph editor in `value` or `speed` mode. |
| `slate_key_rove` | Makes a property's keyframes between the first and last rove in time for an even speed; `on=false` pins them again. |
| `slate_key_smooth` | Smoother: moves a property's inner keyframes toward their neighbors by `strength` for `passes` rounds, then drops those within `tolerance` of the line between their neighbors. |
| `slate_key_exponential` | Exponential scale: rebuilds the move between a property's first and last keyframes as an exponential curve, one keyframe a frame. |
| `slate_paint_stroke` | Paints a `brush`, `clone` or `eraser` stroke along `points` (x,y pairs in the layer's pixels) with `size`, `hardness`, `opacity` and `color`; `clone_offset` says where the clone copies from, `from`/`to` limit it in time and `write_on` draws it on over that many seconds. |
| `slate_paint_list` | Lists a layer's paint strokes. |
| `slate_paint_remove` | Removes stroke number `stroke`, the last when left out. |
| `slate_paint_clear` | Removes every stroke from a layer. |
| `slate_camera_track` | Solves the camera that filmed a layer between `from` and `to`: follows up to `points` corners, solves position, pan, tilt and roll with lens `zoom` and scene scale `depth`, adds a keyed camera layer (`name`) and `markers` 3D track points, and reports the solve's `error` in pixels. |
| `slate_fill_remove` | Removes an object by filling a `region` (x,y corners) or `box` (x,y,width,height) in the layer's pixels; `method` is `time` (median of `samples` frames between `from` and `to`) or `edge` (grown in from around it), with a `soften`ed edge. |
| `slate_fill_list` | Lists a layer's filled regions. |
| `slate_fill_clear` | Removes every filled region from a layer. |
| `slate_roto_brush` | Cuts a subject out of a layer: `keep` is a stroke along it (x,y pairs in the layer's pixels), `drop` an optional stroke over background; it learns the colors at `at`, follows the subject from `from` to `to` and keeps a matte with `feather`, `choke` and `contrast`. |
| `slate_roto_refine` | Changes a cutout's `feather`, `choke`, `contrast` and `reach`, or turns it `on` and off. |
| `slate_roto_clear` | Removes a layer's cutout. |
| `slate_puppet_pin` | Adds a puppet pin `at` x,y in the layer's pixels; it becomes a keyframable property named `pin_1`, `pin_2` and so on. |
| `slate_puppet_move` | Moves a `pin` (number or name) `to` x,y at `time`, keyframing it, so the layer bends around its other pins. |
| `slate_puppet_list` | Lists pins with where they rest and where they are now. |
| `slate_puppet_remove` | Removes a pin and its keyframes. |
| `slate_puppet_clear` | Removes every pin from a layer. |
| `slate_motion_sketch` | Motion sketch: records `points` (x,y,seconds triples separated by semicolons) as position keyframes from `start`, played at `speed`, replacing keyframes in that time. |
| `slate_layer_stretch` | Slows down or speeds up a movie, sound or nested composition: `stretch=200` is half speed. |
| `slate_layer_reverse` | Plays a movie, sound or nested composition backward. |
| `slate_layer_remap` | Turns time remapping on or off. On, the layer has a `time_remap` property in seconds of its source, to keyframe like any other. |
| `slate_layer_freeze` | Holds the layer on the frame it shows at `time`. |

Motion blur is a layer switch, `slate_layer_set motion_blur=true`, and uses the composition's `shutter` angle and `blur_samples` from `slate_comp_set`. `frame_blend=true` blends neighboring frames of a slowed-down movie, and `pixel_motion=true` builds the in-between frames from optical flow instead, so moving things slide rather than ghost. `auto_orient=true` turns a layer to face along its motion path, on top of its own rotation, like a car on a road.

The other layer switches are also `slate_layer_set` flags: `shy=true` hides the layer from the timeline while `slate_comp_set hide_shy=true`, `collapse=true` renders a nested composition at the size it is shown so scaling it up stays sharp, `quality=draft` places the layer with nearest-pixel sampling and no edge smoothing, `effects=false` turns its effects off without removing them, `preserve_transparency=true` draws it only where the layers below already have pixels, `adjustment=true` turns a solid into an adjustment layer, and `label` picks one of 16 label colors (0 is none). `slate_comp_set motion_blur=false` and `frame_blend=false` are the composition's master switches. `slate_property_set`, `slate_property_get`, `slate_key_add`, `slate_key_remove`, `slate_key_list` and `slate_key_clear` reach an effect setting with `effect` (name or number) or a mask property with `mask`.
| `slate_layer_select` | Selects a layer. |
| `slate_layer_remove` | Deletes a layer. |

### Masks, mattes, paths and footage

| Tool | Does |
| --- | --- |
| `slate_mask_add` | Adds a rectangle, ellipse or path mask to a layer. |
| `slate_mask_set` | Changes a mask's mode, feather, opacity, expansion, position, size or points. |
| `slate_mask_path_key` | Keys a path mask's `points` at `time` so the path morphs between keyframes. |
| `slate_mask_feather_points` | Gives each path point its own feather width (`feathers`, one per point). |
| `slate_mask_list` | Lists a layer's masks. |
| `slate_mask_point_move` | Moves point `index` (from 1) of a mask, or its `part` = `in` or `out` curve handle, to `x`, `y` in the layer's own pixels; `linked` (true by default) keeps the opposite handle in line. A rectangle or ellipse mask becomes a path the first time a point moves; a path with keyed shapes gets a shape key at the playhead. Reports every point with its handles and whether the path is closed. |
| `slate_mask_point_add` | Adds a point without changing the outline's shape: on `segment` (from 1) at `t` between 0 and 1, or where the outline passes nearest `x`, `y` within `reach` (8 layer pixels by default). |
| `slate_mask_point_remove` | Removes point `index`; a closed mask keeps at least three points, an open one two. |
| `slate_mask_pen` | The pen tool: the first call starts an open path mask at `x`, `y`, each call adds a point, `out_x`, `out_y` drag a curve handle out of the new point, and a call within `reach` of the first point closes the path. |
| `slate_key_path` | Shapes the motion path between keyframes: for `key` (from 1, or the key at `time`) of `property` (position when left out), sets `in_x`, `in_y`, `in_z` and `out_x`, `out_y`, `out_z` handles relative to the key's value (`linked` mirrors the other side), or `smooth=true` works them out from the neighboring keys, or `straight=true` removes them. The layer travels along the curve at an even speed set by its keyframes' timing. |
| `slate_viewer_tool` | Sets what a press in the viewer does: `select` (V) or `pen` (G); also `slate_viewer_tool_select` and `slate_viewer_tool_pen`. |
| `slate_mask_remove` | Removes a mask. |
| `slate_layer_add_path` | Adds a shape drawn through points, straight or curved, closed or open. |
| `slate_draw_shape` | Draws a `shape` (rectangle, ellipse, line or arrow) at `x`, `y` with `width` and `height` as its own layer, outlined in `color` with `stroke_width` (6), or `filled=true`. |
| `slate_draw_erase` | Erases along `points` ("x,y;x,y") on a layer's painting, with an eraser of `size` pixels. |
| `slate_draw_clear` | Removes every painted, cloned and erased stroke from a layer. |
| `slate_audio_duck` | Lowers a `layer`'s volume (usually music) by `amount` decibels (-12) wherever the `voice` layer makes sound, fading over `fade` seconds (0.25) and bridging pauses shorter than `gap` (0.5). |
| `slate_footage_reload` | Reads every model whose file changed on disk again, such as a scene re-exported from Kiln; returns how many were reloaded. The open window does this every half second. |
| `slate_draw_stroke` | Draws a freehand stroke through points as its own layer. |
| `slate_footage_scenes` | Scene edit detection: finds the cuts between shots in a movie and returns each cut time and each shot's `start` and `end`. `sensitivity` 0 to 100 (50), and `markers=true` puts a marker at each cut on the open composition. |
| `slate_footage_span` | Says how long a movie runs from `time` before the next cut inside it (`clean_after`) and since the last one (`clean_before`), with the shot's start and end, so a clip can be used without a hidden cut. `sensitivity` as for scenes. |
| `slate_layer_cuts` | Lists where a movie `layer` shows a cut from inside its source, in composition time, through stretch, reverse and time remapping; `clean` is false and `warning` explains when there are any. The timeline marks them on the layer bar. |
| `slate_footage_browse` | Opens the system file dialog over the Slate window and imports every file chosen, several at once if you like (the bin's Import button and Ctrl+I). Without a window it refuses; use `slate_footage_import` with a path instead. |
| `slate_footage_import` | A path with `#` marks, as in `shot_####.png`, brings a numbered picture sequence in as one movie at `rate` frames per second (24 when left out). Otherwise brings a PNG or JPEG picture, a TIFF, an OpenEXR picture (scanline or tiled, half or float, uncompressed, RLE, ZIP, PIZ, PXR24, B44 or DWA; values above white are kept), a Photoshop PSD (its flattened picture), a lossless, lossy or animated WebP (animated ones as movies), an SVG drawing (shapes, paths, gradients, clip paths, dashes and text, drawn at its own size), a still or animated GIF, a WAV, FLAC, MP3, AAC or M4A (LC, HE-AAC or HE-AACv2), Ogg Vorbis or Opus sound, an AVI movie (Motion-JPEG or uncompressed), a QuickTime MOV, MP4, Matroska MKV, WebM or MXF movie (Motion-JPEG, H.264, HEVC, VP8, VP9, AV1, ProRes or DNxHR, with 16-bit, AAC, MP3, Vorbis or Opus sound), an IVF movie (AV1, VP9 or VP8), a glTF 2.0 model (.gltf or .glb, as exported by Kiln; it goes on a 3D layer sized to half the composition's height) or a .cube lookup table into the project. JPEG may be baseline or progressive, and its EXIF orientation is applied. |
| `slate_psd_import` | Imports a Photoshop file's layers as a composition (`name`, `rate`, `duration`), one layer per Photoshop layer with its place, opacity, blend mode and visibility. |
| `slate_footage_list` | Lists imported files. |
| `slate_layer_add_footage` | Adds an imported picture or sound as a layer. For sound, `start` says where it begins. |
| `slate_audio_level` | Measures the mixed sound of a composition over `from` to `to`: peak, per-side peaks, average and whether it is silent or clipping. |
| `slate_audio_bus_add` | Adds a bus with a `name`, `volume` in dB and `pan`. Layers routed to it are summed, then the bus's volume, pan and mute apply before the master. |
| `slate_audio_bus_set` | Renames a `bus` or changes its `volume`, `pan` or `muted`. |
| `slate_audio_bus_remove` | Removes a `bus`; its layers go back to the master. |
| `slate_audio_bus_route` | Sends a layer to a `bus`, or back to `master`. |
| `slate_audio_master` | Sets the composition's master `volume` in dB, applied after every bus. |
| `slate_audio_buses` | Lists the buses with their volume, pan, mute and layer count, and the master volume. |
| `slate_view_graph` | Switches the timeline between layer bars and the graph editor. |
| `slate_view_timeline` | Zooms the timeline in on time (`zoom` 1 to 64, where 1 fits the whole composition), scrolls it sideways so `start` seconds sit at the left edge, or down so layer `row` sits at the top. `fit=true` zooms back out. |
| `slate_timeline_reveal` | Opens the selected layer, or every layer when none is selected, in the timeline: `show` is position, scale, rotation, opacity or anchor for that one property, `keyed` for every property with keyframes (effect and mask settings too), `effects`, `masks`, `all` or `none`. Reports the number of rows. |
| `slate_reveal_position`, `slate_reveal_scale`, `slate_reveal_rotation`, `slate_reveal_opacity`, `slate_reveal_anchor`, `slate_reveal_keyed`, `slate_reveal_effects`, `slate_reveal_masks` | The same as `slate_timeline_reveal` for one choice each, bound to P, S, R, T, A, U, E and M. |
| `slate_view_columns` | Shows the layer switches or the modes columns (blend mode, preserve transparency, track matte) in the timeline; `show` is switches or modes and F4 swaps them. |
| `slate_scope_read` | Measures a frame the way the scopes do: average, darkest and brightest level, the share that is pure black or clipped, the red, green and blue averages, and the average and peak saturation with its hue. |
| `slate_scope_view` | Shows the waveform, the red, green and blue parade or the vectorscope in the Scopes panel (`scope`). |
| `slate_play_sound` | Turns sound during playback on or off (`on`), and reports whether the composition has sound and whether the speaker is in use. |
| `slate_audio_export` | Writes the mixed sound as a WAV or FLAC file (by the ending of `path`), with `bits` 16, 24 or, for WAV, 32, and an optional `rate`. |

Sound layers have `volume` in decibels (0 is unchanged, -6 is about half) and `pan` from -100 (left) to 100 (right). Both take keyframes and expressions like any property. `slate_layer_set` with `start` slides a sound or a nested composition in time, and `shown=false` mutes it.
| `slate_layer_add_comp` | Nests one composition in another. |

A track matte is set with `slate_layer_set`: `matte=<layer>` and `matte_mode=alpha`, `alpha_inverted`, `luma` or `luma_inverted`. Mask properties are animated like any other, named `mask1.feather`, `mask2.size` and so on.

Points are written `"x,y x,y x,y"`. A curved point is `x,y,in_x,in_y,out_x,out_y`, where the last four are the handle offsets from the point.

### Expressions

| Tool | Does |
| --- | --- |
| `slate_expression_set` | Drives a property with an expression. It is parsed and run once first; if it fails, nothing changes and the reply says why. `property` may be a mask or effect setting such as `mask1.feather` or `fx1.radius`, or `text` for a text layer's words. Expressions can define functions with `function name(a) { return ... }`, build objects such as `{x: 1, y: 2}`, and turn points between a layer and the composition with `toComp` and `fromComp`. |
| `slate_expression_eval` | Runs an expression against a property without changing anything and returns the value. |
| `slate_expression_list` | Lists every expression in a composition with its value or error. |
| `slate_expression_clear` | Removes an expression. |
| `slate_expression_errors` | Lists the expressions that failed when Slate last drew them, with the layer, the property path (such as `fx1.radius`) and the message. |
| `slate_expression_error_show` | Goes to an expression error from the viewer's error bar by its number: picks it in the bar, selects its layer and opens its expression in the inspector with the message under it. |
| `slate_expression_language` | Lists the expression language menu: 25 groups such as Property, Layer Space Transforms and Text Style, each item's text and a working example. |
| `slate_expression_insert` | Inserts text, or an item of the language menu, at the cursor of the inspector's expression editor, opening it on a property first when one is given. |
| `slate_expression_language_menu` | Opens the language menu beside the inspector's expression editor, optionally on one group. |

Expressions are JavaScript, run by Slate's own engine with the After Effects names on top: `time`, `value`, `wiggle(2, 30)`, `loopOut("pingpong")`, `linear(time, 0, 2, 0, 100)`, `thisComp.layer("Rig").transform.position`, `effect("Gaussian blur")("radius")`, `text.sourceText.style.setFontSize(80)` and so on, plus all of JavaScript: classes, `Map` and `Set`, regular expressions, `Date`, generators and destructuring. Arrays add, subtract, multiply and divide as vectors. The last statement's value is the result. Use `\n` for a new line in a script command. See [the expression reference](../scripting/javascript.md#expressions).

### Effects

Every effect has its own tool named `slate_fx_<effect>`, which adds it to a layer with any of its settings, for example `slate_fx_gaussian_blur radius=24` or `slate_fx_drop_shadow distance=18 softness=24 color=#000000`. `slate_effect_kinds` lists all of them with their settings.

A .cube lookup table is imported with `slate_footage_import` and put on a layer with `slate_lut_apply lut=<name>`. `slate_lut_export path=look.cube` bakes a layer's color effects into a table other programs can load.

| Group | Effects |
| --- | --- |
| Channel | `shift_channels`, `minimax`, `alpha_from_luma`, `channel_blur`, `solid_composite`, `gamma_channels`, `gain_channels`, `arithmetic`, `channel_combiner`, `remove_color_matting`; `set_channels` (`source_layer`), `set_matte` (`matte_layer`), `layer_blend` (`blend_layer`), `calculations` and `compound_arithmetic` (`second_layer`) read another layer by its id, and 0 uses the layer itself. Channel choices are 0 red, 1 green, 2 blue, 3 alpha, 4 luminance, 5 hue, 6 lightness, 7 saturation, 8 full, 9 off |
| More color | `hue_cycle`, `thermal`, `photo_filter`, `white_balance`, `split_tone`, `luma_contrast`, `clamp_levels`, `threshold_color` |
| More keying | `hue_key`, `extract` |
| More stylize | `vhs`, `crt`, `light_leak`, `spotlight`, `edge_fade`, `scatter`, `engrave`, `color_vignette` |
| More distort | `shear`, `mirror_four`, `block_displace`, `crop` |
| Transition | `linear_wipe`, `radial_wipe`, `iris_wipe`, `blinds`, `checker_wipe`, `dissolve`, `gradient_wipe`, `slide`, `barn_doors`; `slate_transition_add kind=<one> at=in seconds=0.5` keyframes it at a layer's start or end. `join` blends two clips: `slate_transition_join from=<outgoing> to=<incoming> kind=dissolve seconds=1` (also `dip_black`, `dip_white`, `push_left`, `push_right`, `push_up`, `push_down`, `slide`, `wipe`, `iris`, `zoom`, `luma`) lengthens both clips around the cut and crossfades their sound |
| Audio | `high_cut`, `low_cut`, `echo`, `reverb`, `compressor`, `distortion`, `tremolo`, `stereo_width`, `noise_reduction`; these change a layer's sound, not its picture |
| Reflection | `environment` reflects the layer with id `environment_layer` on the picture |
| Grain | `match_grain` adds grain matching the layer with id `reference_layer` |
| Noise | `noise_alpha`, `noise_hls` (hue, lightness and saturation noise in grains of `grain_size` pixels), `noise_hls_auto` (changes `speed` times a second), `dust_and_scratches`, `curl_noise` (swirling, non-bunching displacement) |
| Brushes | `compound_blur` (by the layer with id `blur_layer`), `smart_blur`, `color_emboss`, `brush_strokes`, `motion_tile` |
| More generate | `color_bars`, `plasma`, `sunburst`, `rings`, `starfield`, `spiral`, `gradient_three` |
| Blur | `gaussian_blur`, `box_blur`, `directional_blur`, `sharpen`, `zoom_blur`, `spin_blur`, `unsharp_mask`, `tilt_shift`, `median`, `high_pass` |
| Color | `brightness_contrast`, `hue_saturation`, `levels`, `exposure`, `invert`, `tint`, `tritone`, `fill`, `posterize`, `threshold`, `black_white`, `color_balance`, `vibrance`, `temperature`, `sepia`, `solarize`, `gamma`, `channel_mixer`, `shadows_highlights`, `lift_gamma_gain`, `color_replace`, `leave_color`, `bleach_bypass`, `s_curve`, `fade`, `auto_levels`, `equalize`, `curves`, `lut`, `change_color`, `change_to_color`, `color_balance_hls`, `colorama`, `selective_color`, `broadcast_colors`, `video_limiter`, `color_offset`, `kernel`, `color_neutralizer`, `arbitrary_map`, `basic_correction`, `auto_color`, `auto_contrast` |
| Expression Controls | `slider_control`, `angle_control`, `checkbox_control`, `color_control`, `point_control`, `3d_point_control`, `dropdown_control`, `layer_control`; they leave the picture alone and hold a value for expressions, read as `effect("Slider control")("Slider")` (names match without regard to case, and `_` matches a space) |
| Keying | `luma_key`, `color_key`, `alpha_levels`, `invert_alpha`, `unmultiply`, `spill_suppress`, `matte_choke`, `refine_matte` |
| Stylize | `mosaic`, `noise`, `vignette`, `glow`, `drop_shadow`, `outline`, `emboss`, `find_edges`, `scanlines`, `halftone`, `dither`, `long_shadow`, `inner_shadow`, `bevel`, `cartoon`, `strobe`, `roughen_edges` |
| Distort | `offset`, `flip`, `mirror`, `wave`, `bulge`, `twirl`, `ripple`, `polar`, `kaleidoscope`, `tile`, `lens_distortion`, `chromatic_aberration`, `rgb_split`, `glitch`, `turbulent_displace`, `transform`, `layer_displace` (`map_layer` is the other layer's id), `mesh_warp` |
| Time | `time_echo`, `posterize_time`, `time_difference`, `time_displacement`; these read the layer at other moments, so they work on ordinary layers rather than adjustment layers |
| Simulation | `particles`, `star_burst`, `shatter`, `drizzle`, `caustics`, `ball_action` |
| Lines and sound | `stroke` follows mask number `mask` from `start` to `end` percent; `audio_spectrum` draws `bands` bars between `start` and `end` points from the composition's sound |
| Generate | `gradient`, `radial_gradient`, `checkerboard`, `grid`, `fractal_noise`, `stripes`, `dots`, `cells`, `circle`, `four_color` |
| Color matching | `levels_channels` (input black, input white, gamma, output black and output white each as red,green,blue,alpha, plus `rgb_levels` and `rgb_gamma`), `color_link` (one color from the layer with id `source_layer`, by `sample` and `clip`, laid on with `mode` and `opacity`), `color_stabilizer` (holds the `black_point`, `mid_point` and `white_point` at `reference_time`), `composite_original` (the layer before its effects in front, behind or blended into the result) |
| Conversions | `color_profile` (`input` and `output` are color space numbers 0 to 15, as listed by `slate_effect_kinds`), `highlight_compression`, `grow_bounds` (kept for After Effects projects; it leaves the picture alone) |
| Text and drawing | `numbers`, `timecode`; `path_text` sets the words of the text layer with id `text_layer` (0 for this layer) along mask `mask`; `scribble` and `vegas` follow a mask (`vegas source=1` traces the layer's alpha instead); `audio_waveform` draws the composition's sound; `write_on` and `glue_gun` follow their keyed `brush_position` |
| Lightning and generators | `beam` (keys `time` to fire), `lightning` (changes shape `speed` times a second), `advanced_lightning` (`type` 0 to 7; key `conductivity` for a smooth morph), `fractal`, `light_burst`, `radio_waves` (sends a wave `frequency` times a second from the start of the layer), `threads`, `paint_bucket` (`fill_point` in percent, `fill_selector` 0 to 4) |
| Keying tools | `linear_color_key`, `spill_suppressor` (`method` 0 standard, 1 ultra), `wire_removal` (`point_a` and `point_b` in percent), `difference_matte` (the clean plate is the layer with id `difference_layer`), `inner_outer_key` (masks `foreground` and `background`, counting from 1), `key_cleaner`, `keylight` (`view` 0 result, 1 screen matte, 2 status) |
| Stylize and transitions | `hex_tile`, `mr_smoothie`, `plastic`, `turbulent_noise`, `grid_wipe`, `twister` (the back is the layer with id `backside`, 0 for this layer), `warpomatic` (reveals the layer with id `layer_to_reveal`) |
| Time blurs | `force_motion_blur`, `wide_time`, `pixel_motion_blur`, `timewarp` (`adjust_time_by` 1 follows a keyed `source_frame`; `source_crops` is a left,top,right,bottom list) |
| Simulations | `card_dance` (driven by the layer with id `gradient_layer`, 0 for this layer), `pixel_polly`, `wave_world`, `hair`, `mr_mercury`, `foam`, `particle_playground`, `particle_world_3d` |
| 3D channel | `channel_extract`, `depth_matte`, `depth_of_field`, `fog_3d`, `id_matte`, `identifier`; each reads its render pass from the layer with id `depth_layer`, 0 for this layer |
| Sound tools | `backwards` (effects above it are heard forward, below it reversed), `bass_treble`, `stereo_mixer`, `tone` (sounds on any layer, such as a solid, while the layer is on) |
| Immersive video | `rotate_sphere`, `sphere_to_plane`, `plane_to_sphere`, `vr_projection` (`projection` 0 rectilinear, 1 fisheye, 2 little planet, 3 mirror ball), `vr_converter` (`input` and `output` 0 equirectangular, 1 cube map 3 by 2, 2 cube map 4 by 3), `vr_blur`, `vr_sharpen`, `vr_glow`, `vr_denoise`, `vr_chromatic`, `vr_color_gradients`, `vr_digital_glitch`, `vr_fractal_noise` |
| Lumetri | `lumetri_color` takes `basic`, `tone`, `creative`, `shadow_wheel`, `midtone_wheel`, `highlight_wheel`, `hue_curves` and `vignette` as lists of four numbers |
| Bends | `warp` (`style` 0 to 14), `bezier_warp` (four corners and their tangent handles as x,y,x,y lists), `optics_compensation`, `power_pin`, `bend_it`, `bender`, `griddler`, `detail_upscale`; `ripple_pulse` sends a ring each time its keyed `pulse_level` changes |
| Mask and motion warps | `liquify` and `reshape` follow the layer's masks (`mask`, `source_mask`, `destination_mask`, `boundary_mask`, counting from 1); `blobbylize` is shaped by the layer with id `blob_layer`; `rolling_shutter` measures the motion against the neighboring frames |
| Directed blurs | `cross_blur` (across and down blurred apart and joined by `transfer_mode`), `vector_blur` (smears along the slopes of the layer with id `map_layer`), `shake_deblur` (finds the camera's motion against the neighboring frames and sharpens it out) |

| Tool | Does |
| --- | --- |
| `slate_effect_add` | Adds an effect by name, with its settings as extra arguments. |
| `slate_effect_set` | Changes an effect's settings or turns it on or off. |
| `slate_effect_move` | Reorders an effect; effects apply first to last. |
| `slate_effect_remove` | Removes an effect. |
| `slate_effect_list` | Lists a layer's effects with their settings. |
| `slate_effect_kinds` | Lists every available effect with its group, settings and whether it has a GPU version (`gpu`). |

Effect settings are animated like any property, named `fx1.radius`, `fx2.amount` and so on. Effects on an adjustment layer apply to everything below it, inside the adjustment layer's masks.

### Properties and keyframes

| Tool | Does |
| --- | --- |
| `slate_property_list` | Lists a layer's properties at the playhead. |
| `slate_property_get` | Reads a property at a time. |
| `slate_property_set` | Sets a property, keying it if it is animated. |
| `slate_key_add` | Adds or changes a keyframe, with `ease` of `linear`, `ease` or `hold`. |
| `slate_key_remove` | Removes the keyframe at a time. |
| `slate_key_list` | Lists keyframes. |
| `slate_key_clear` | Removes every keyframe from a property. |

### Interface

| Tool | Does |
| --- | --- |
| `slate_view_theme` | Switches between dark and light, or sets the one named. |
| `slate_view_bin_search` | Shows only the bin items whose names contain `text`, ignoring case, and lists them; no text shows everything. The same filter as typing in the bin's Search field. |
| `slate_view_motion` | Sets interface motion to full, reduced or off. |
| `slate_view_workspace` | Shows a workspace. |
| `slate_panel_place` | Puts a panel (`bin`, `inspector`, `timeline`, `effects`, `scopes`, `mixer`, `templates`, `character`, `tracker`, `queue`, `curves`, `nodes`, `scripts` or `none`) in the `left`, `right` or `bottom` slot of a workspace; a panel already shown elsewhere in it trades places. |
| `slate_screen_record` | Records the whole screen for `seconds` (3) at `rate` frames a second (15) and `scale` percent (50) into a Motion-JPEG movie at `path` (.avi) and imports it as footage unless `import=false`. Returns the frames, size and the imported footage name. |
| `slate_key_from_audio` | Keys a `property` of a layer on every frame from the composition's loudness: `low` at silence (0), `high` at the loudest moment (100); optional `part`, `from` and `to`. Returns the keys and the loudest level. |
| `slate_key_from_data` | Keys a `property` from a CSV or tab-separated file at `path`: values from `column` (heading or number, 2 when left out), times from a `time` column or one row per frame from `start`; optional `part`. |
| `slate_node_view` | Shows the Node view panel in the current workspace's `left`, `right` or `bottom` slot (bottom when left out): the open composition's sources, layers and output as connected nodes. |
| `slate_node_graph` | Returns a composition (`comp`, the open one when left out) as a graph: `nodes` with `name`, `kind` (output, layer, footage, composition), `detail`, `column` and `row`, and `links` with `from`, `to` and `kind` (feeds, source, matte, parent). |
| `slate_panel_size` | Sets the `left` and `right` panel widths in pixels and the `bottom` panel's share of the height. |
| `slate_panel_reset` | Puts a workspace's panels back where they started, or every workspace's with `workspace=all`. |
| `slate_panel_layout` | Reports a workspace's panels and their sizes. |
| `slate_view_finder` | Opens the finder. |
| `slate_preview_render` | Renders the work area, or `from` to `to`, into the preview cache in memory at the viewer's size (or `width` and `height`) so it plays in real time; cached frames show as a green line on the time ruler. `quick=true` renders the way the viewer does while the playhead is dragged: a long-GOP H.264 frame more than six decodes away shows its group's key frame, and those rough frames are counted in `rough` and never cached. |
| `slate_preview_clear` | Empties the preview cache. |
| `slate_preview_cache` | Sets the cache's memory `budget_mb` (0 turns it off) and reports frames, megabytes and the viewer size. |
| `slate_viewer_region` | Renders only the rectangle `x`, `y`, `width`, `height` of the composition in the viewer, or the whole frame with `on=false`. Final renders are never cut. |
| `slate_viewer_set` | Sets how the viewer shows the composition, changing nothing in the project: `zoom` (`fit`, `in`, `out` or a percentage from 1 to 3200), `center_x` and `center_y` (the composition pixel at the middle of the viewer), `resolution` (`auto`, `full`, `half`, `third` or `quarter`), `channel` (`rgb`, `red`, `green`, `blue`, `alpha` or `straight`), `exposure` in stops from -10 to 10, and the flags `boundary` (outline where the picture turns transparent), `rulers`, `guides`, `grid` (with `grid_step` in pixels), `thirds` and `safe`. Reports every option. |
| `slate_viewer_guide` | Adds a guide (`axis` x for a vertical one, y for a horizontal one, `at` in composition pixels), removes one by `index` counting from 1 with `change=remove`, or removes all with `change=clear`. Guides are also dragged out of the rulers and dropped back on them to remove. |
| `slate_viewer_snapshot` | Keeps a full-size picture of the current frame to compare against later (Shift+F5). |
| `slate_viewer_snapshot_show` | Shows the kept snapshot in the viewer instead of the composition, or goes back (F5); `on` sets it. |
| `slate_viewer_view3d` | Picks which view of the 3D scene a viewer pane shows: `view` is `active` (the active camera), `front`, `left`, `top`, `back`, `right`, `bottom` (straight on, at half scale so depth fits) or `custom1` to `custom3`, which orbit the composition's center; `orbit_across`, `orbit_down` (-89 to 89) and `distance` (0.2 to 20 times the standard camera distance) move a custom view; `pane` picks a pane of a 2 or 4 view layout and makes it active. Only the viewer changes; renders always use the active camera. |
| `slate_viewer_layout` | Splits the viewer into `views` = 1, 2 or 4 panes, each with its own 3D view; clicking a pane makes it active. |
| `slate_viewer_front`, `slate_viewer_custom`, `slate_viewer_camera` | Show the front, custom view 1 or the active camera in the active pane (F10, F11, F12). |
| `slate_viewer_rulers` | Shows or hides the viewer's pixel rulers (Ctrl+R); `on` sets it. |
| `slate_preview_proxies` | Shows movie footage from its proxy files in the viewer when `on`. |
| `slate_video_hardware` | Decodes H.264 footage on the graphics card through Direct3D 11 video decoding when the card offers it (Windows), keeping Slate's own parser for headers and reference bookkeeping, and falls back to the processor for anything it cannot take (interlaced, 4:2:2 or 4:4:4, more than 8 bits, slice groups). `on` switches it; the result gives `on`, whether it is `available`, how many frames it has `decoded` and whether recent frames are `kept_on_card` for fast jumps back. Frames match the processor's byte for byte. |
| `slate_preview_drafts` | Lets the viewer compose at a half or a quarter of the composition size when the viewer is that much smaller and nothing in the frame is measured in pixels (no effects, masks, paint, pins, roto, fills, 3D or adjustment layers); `on` switches it, and the result gives `on`, the `scale` in use and whether the open composition is `eligible`. Final renders are always full size. |
| `slate_footage_proxy` | Writes a `half`, `quarter` or `eighth` size Motion-JPEG proxy of a movie to `path` and links it to the footage; `size=none` unlinks it. |
| `slate_view_state` | Reports workspace, theme, motion level and whether the finder is open. |

### Rendering

| Tool | Does |
| --- | --- |
| `slate_render_device` | Chooses `device` `gpu` or `processor` for effects that have a GPU version (`software=true` uses Direct3D's software device) and reports the choice and how many effects run on the GPU. `threads` caps how many processor threads draw and blend (0 uses every core, 1 one thread); the result gives `threads` and `cores`. |
| `slate_render_frame` | Renders one frame. With `path` it writes a PNG, a JPEG when the path ends in `.jpg` (`quality`, `progressive`) a TIFF for `.tif`, or a linear OpenEXR for `.exr` (16-bit half, or 32-bit float with `full`), a flat Photoshop file for `.psd`, or a lossless WebP for `.webp`; without it the picture comes back to the caller as an image block. `space` picks the output color space (`srgb` by default). |
| `slate_render_pixel` | Reads the color of one pixel of a rendered frame. |
| `slate_render_add` | Queues a composition for export: `movie.mp4` (H.264), `movie.mkv` (H.264, or Motion-JPEG with `codec=jpeg`), `movie.mov` (Motion-JPEG, H.264 with `codec=h264`, or 10-bit ProRes with `codec=prores_proxy`, `prores_lt`, `prores_422`, `prores_hq`, `prores_4444` or `prores_4444xq`, the 4444 profiles keeping alpha, or DNxHR with `codec=dnxhr_lb`, `dnxhr_sq`, `dnxhr_hq`, `dnxhr_hqx` or `dnxhr_444`, the last with lossless alpha), `movie.mxf` (OP1a with DNxHR, `dnxhr_hq` unless another `codec` is given) or `movie.avi` (Motion-JPEG), each with the composition's sound, `movie.webm` (VP8, picture only), `movie.gif`, or `shot_####.png`, `.jpg`, `.tif` or `.exr` (linear half float) for a numbered sequence, with optional `from`, `to`, `scale`, `quality`, `resolution` (`comp`, `4k`, `1440p`, `1080p`, `720p`, `vertical`, `square`) or `width` and `height`, `fit` (`fit`, `fill`, `stretch`), `rate` (frames a second), and for JPEG `progressive`. Without `path` the file is named after the composition and written with the output settings. |
| `slate_render_preset` | Sets or reads the output settings used when a job is added without a path: `format` (`mp4`, `mov_h264`, `mov_prores`, `mov_prores4444`, `mov_dnxhr`, `mkv`, `webm`, `mxf_dnxhr`, `mov_jpeg`, `avi`, `gif`, `png`, `jpg`, `exr`, `tif`), `quality`, `scale`, `resolution` or `width` and `height`, `fit`, `rate`, `folder` and the output color `space`. The Deliver workspace shows the same settings under the queue. |
| `slate_color_spaces` | Lists the color spaces with which ones can be the working space, and the project's working space. |
| `slate_color_working` | Sets the project's linear working `space`: `srgb_linear`, `rec2020_linear`, `p3_linear`, `acescg` or `aces`. Typed colors stay sRGB; footage and renders are converted. |
| `slate_curves_set` | Sets a layer's point curves for a `channel` (`master`, `red`, `green` or `blue`) as up to four `points` given as input,output pairs in percent, such as `"25,15 75,90"`, adding the Point curves effect when needed. |
| `slate_curves_reset` | Straightens a layer's point curves for one `channel` or `all`. |
| `slate_footage_interpret` | Says which color `space` a `footage` item was recorded in, such as `slog3`, `logc3`, `vlog`, `acescct` or `rec709`, or `auto`. |
| `slate_render_start` | Renders every waiting job. With the Slate window open the jobs run in a separate background Slate process, so the window never stalls; the call returns at once with `background: true` and the queue shows progress. Without a window it renders in place and returns when done unless `wait=false`; `progress=true` prints a line after every frame, `timing=true` adds the seconds spent per stage (decode, draw, effects, blend, convert, encode, write, sound) to the result, and `here=true` forces an in-place render. In the background, H.264 movies are split into slices encoded side by side, one process per core, each on one thread. `only` renders one job; with `part` and `parts` it encodes just that slice of an H.264 job into a part file. Without a window, `processes=true` renders on every core in background processes too and returns when done. Closing the window during a render hands the unfinished jobs to a detached Slate process that finishes them on every core and then deletes its own hand-off files. |
| `slate_render_join` | Joins the part files `slate_render_start part=` wrote for job `only` (split into `parts`) into the finished movie, mixes its sound once and removes the parts. |
| `slate_render_list` | Lists jobs with state and progress. |
| `slate_render_remove` | Removes one job, or all of them. A job that is rendering is refused; cancel it first. |
| `slate_render_cancel` | Stops a waiting, rendering or paused `job` (every job when left out), ends its background processes and deletes its part files and the unfinished movie or frames. |
| `slate_render_pause` | Pauses a waiting or rendering `job` (every job when left out). Finished slices of a split movie are kept, so resuming only encodes the rest, as long as the project has not changed in between. |
| `slate_render_resume` | Carries on with paused jobs, reusing their finished slices. `wait` as for render_start. |

### Playback

| Tool | Does |
| --- | --- |
| `slate_play_toggle` | Plays or pauses the open composition. |
| `slate_play_stop` | Stops playback. |
| `slate_comp_step` | Moves the playhead by frames, or to the start or end. |
| `slate_play_back`, `slate_play_start`, `slate_play_end` | One frame back, first frame, last frame. |
| `slate_view_help` | Shows or hides "What can I do here?". |
| `slate_view_watch` | Watch mode: `on`, `paused`, `stopped`, `pace` (`slow`, `normal`, `fast`). Works from the menu, finder, shortcut (Ctrl+Shift+W) and script only. Called as a tool it is refused. |

## Watch mode

Watch mode shows an agent's work in the window as it happens. It is off by default, and only the person using Slate can turn it on, pause it or stop it.

Start Slate with a window and the server together:

```json
{
  "mcpServers": {
    "slate": { "command": "C:/path/to/Slate.exe", "args": [ "--mcp", "--window", "--watch" ] }
  }
}
```

Leave out `--watch` to start with it off and turn it on from View > Watch Agent.

With watch mode on, each tool call waits its turn. A cursor labeled with the client's name moves to the part of the interface the call is about, the workspace follows when the call belongs elsewhere, the change is applied, and the spot it changed is outlined briefly. A strip above the status bar says what each call did in plain words and how many are waiting, and holds the pace, Pause and Stop controls.

| Control | Does |
| --- | --- |
| Pace | Slow, normal or fast. Calls are never dropped or reordered. |
| Pause | Holds waiting calls until resumed. The agent's calls stay unanswered meanwhile. |
| Stop | Answers every waiting call, and each later one, with an error saying the person has stopped the agent. Press again to allow calls. |

With watch mode off, calls run at once and nothing is drawn.

![Watch mode](../media/motion_watch.gif)

Every change made through a tool is one undo step, the same as when it is made by hand.