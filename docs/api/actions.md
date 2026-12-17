# Slate actions

Every operation in Slate is an action. The interface, Slate's command scripts, the MCP server and the scripting languages all call the same actions with the same arguments, so this list is the whole API. Generated from the program by `Slate --docs docs`; do not edit by hand.

There are 763 actions.

## Contents

- [File](#file) (30)
- [Edit](#edit) (24)
- [Help](#help) (2)
- [Composition](#composition) (59)
- [Layer](#layer) (84)
- [Animation](#animation) (50)
- [Effect](#effect) (436)
- [Text](#text) (5)
- [Plugin](#plugin) (7)
- [View](#view) (49)
- [Window](#window) (12)
- [Script](#script) (4)
- [](#) (1)

## File

### `project_new`

**New project**. Closes the current project without saving and starts an empty one.

- MCP tool: `slate_project_new`
- Undo: not recorded

Takes no arguments.

### `project_save`

**Save project**. Writes the project to a .slate file. Without a path it saves to the file it was opened from.

- MCP tool: `slate_project_save`
- Undo: not recorded
- Shortcut: Ctrl+S

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | no | File to write, for example C:/work/intro.slate |

### `project_open`

**Open project**. Opens a .slate project file, replacing the current project.

- MCP tool: `slate_project_open`
- Undo: not recorded
- Shortcut: Ctrl+O

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | yes | File to open |

### `project_info`

**Project summary**. Lists every composition with its size, rate, duration and layer count.

- MCP tool: `slate_project_info`
- Undo: not recorded

Takes no arguments.

### `footage_reload`

**Reload changed models**. Reads again every model whose file changed on disk, such as a scene re-exported from Kiln. The open window does this on its own every half second.

- MCP tool: `slate_footage_reload`
- Undo: one step, named after the action

Takes no arguments.

### `footage_import`

**Import**. Brings a picture, a numbered picture sequence, sound, movie, model or lookup table into the project: MP4, MOV, MKV, WebM, AVI and MXF movies in H.264, HEVC, VP9, AV1, VP8, ProRes, DNxHR or Motion-JPEG; WAV, FLAC, MP3, AAC and Opus sound; PNG, JPEG, TIFF, OpenEXR, PSD, WebP, SVG and GIF pictures; .cube tables.

- MCP tool: `slate_footage_import`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | yes | File to import; shot_####.png brings the numbered pictures in as one movie |
| `rate` | number | no | Frames per second for a picture sequence; 24 when left out |

### `footage_browse`

**Import files**. Opens the system file dialog and imports every file chosen in it, several at once if you like. Needs the Slate window; scripts and tools use footage_import with a path.

- MCP tool: `slate_footage_browse`
- Undo: one step, named after the action
- Shortcut: Ctrl+I

Takes no arguments.

### `footage_list`

**List footage**. Lists the imported files with their sizes.

- MCP tool: `slate_footage_list`
- Undo: not recorded

Takes no arguments.

### `template_list`

**List templates**. Lists the built-in templates with their groups and what each one makes.

- MCP tool: `slate_template_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `group` | text | no | Only this group, such as Titles or Backgrounds |

### `template_apply`

**New from template**. Builds a new composition from a built-in template, ready to edit like any other.

- MCP tool: `slate_template_apply`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `name` | text | yes | Template name from template_list |
| `comp` | text | no | Name for the new composition |
| `title` | text | no | Main words |
| `subtitle` | text | no | Second line of words |
| `color` | text | no | Accent color, for example #e6c34a |
| `background` | text | no | Background color, for example #14181d |

### `template_save`

**Save as template**. Keeps the open composition as a template of your own, listed beside the built-in ones in every project.

- MCP tool: `slate_template_save`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `title` | text | no | Name for the template; the composition's name when left out |
| `group` | text | no | Group to list it under, such as Transitions or Titles; Mine when left out |
| `about` | text | no | One line on what it makes |

### `template_remove`

**Remove template**. Removes a template of your own. Built-in templates stay.

- MCP tool: `slate_template_remove`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `name` | text | yes | Name or title of your template |

### `caption_import`

**Import captions**. Reads an .srt or .vtt file and adds each caption as a text layer at its time.

- MCP tool: `slate_caption_import`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `path` | text | yes | Caption file, .srt or .vtt |
| `size` | number | no | Font size in pixels; a sensible size for the frame when left out |
| `color` | text | no | Text color, for example #ffffff |

### `caption_export`

**Export captions**. Writes the composition's captions as an .srt or .vtt file.

- MCP tool: `slate_caption_export`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `path` | text | yes | File to write, ending in .srt or .vtt |

### `file_read_text`

**Read a text file**. Returns the text of a file of up to 16 MB, with line endings made \n, so scripts can read data such as CSV or JSON.

- MCP tool: `slate_file_read_text`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | yes | The file to read |

### `run_script`

**Run script**. Runs a script as one undo step: Slate's command lines, or a program in Slate Script. Command lines stop at the first line that fails unless keep_going is set, and always stop when a line that picks the composition or project fails. A program is checked completely before it starts, stops at the step limit, and reports errors with file, line and column; it returns what it printed and the value of its last statement.

- MCP tool: `slate_run_script`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `script` | text | no | The script text |
| `path` | text | no | A script file to run instead of script text; its ending picks the language when language is left out |
| `language` | text | no | commands (Slate's command lines, the default), ssc (Slate Script), python or js |
| `keep_going` | true or false | no | For command lines: run the remaining lines after a failure, except one that picks the composition or project |
| `steps` | number | no | For programs: how many steps may run before the script is stopped; 200000000 when left out |

### `footage_interpret`

**Interpret footage**. Says which color space a picture or movie was recorded in, such as a camera log curve, so it is converted into the working space correctly.

- MCP tool: `slate_footage_interpret`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `footage` | text | yes | Footage name from footage_list |
| `space` | text | yes | auto, or a space from color_spaces such as slog3, logc3, vlog, acescct, rec709, rec2020 or p3 |

### `footage_scenes`

**Scene edit detection**. Finds the cuts between shots in a movie and lists each shot's start and end, optionally as markers on a composition.

- MCP tool: `slate_footage_scenes`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `footage` | text | yes | Footage name, path or id:<number> |
| `sensitivity` | number | no | 0 finds only hard cuts, 100 finds soft changes too; 50 when left out |
| `markers` | true or false | no | true puts a marker at each cut on the composition |
| `comp` | text | no | Composition for the markers; the open one when left out |

### `footage_span`

**Clean span of a shot**. Says how long a movie runs from a time before the next cut inside it, and since the last one, so a clip can be used without a hidden cut showing.

- MCP tool: `slate_footage_span`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `footage` | text | yes | Footage name, path or id:<number> |
| `time` | number | yes | Time in the movie, in seconds |
| `sensitivity` | number | no | 0 finds only hard cuts, 100 finds soft changes too; 50 when left out |

### `psd_import`

**Import Photoshop layers**. Imports a Photoshop file as a composition with one layer per Photoshop layer, keeping their places, opacity, blend modes and visibility.

- MCP tool: `slate_psd_import`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | yes | The .psd file |
| `name` | text | no | Composition name; the file name when left out |
| `rate` | number | no | Frame rate; 24 when left out |
| `duration` | number | no | Length in seconds; 10 when left out |

### `screen_record`

**Record screen**. Records the whole screen to a Motion-JPEG movie for a number of seconds and brings it into the project as footage.

- MCP tool: `slate_screen_record`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | yes | Movie file to write, ending in .avi |
| `seconds` | number | no | How long to record; 3 when left out, at most 600 |
| `rate` | number | no | Frames per second, 1 to 60; 15 when left out |
| `scale` | number | no | Size in percent of the screen, 5 to 100; 50 when left out |
| `import` | true or false | no | false only writes the movie without adding it to the project |

### `scripts_debug`

**Debug script**. Runs the Scripts panel's script under the debugger: it stops at breakpoints, or on its first line when there are none, and reports the line, the variables in scope and the calls that led there.

- MCP tool: `slate_scripts_debug`
- Undo: not recorded
- Shortcut: Ctrl+F5

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `breakpoints` | text | no | Lines to stop at, such as 3,7; the panel's red dots when left out |
| `mode` | text | no | continue runs to a breakpoint, into stops on the first line |
| `language` | text | no | ssc, python or javascript; the panel's language when left out |
| `text` | text | no | A script to put in the panel first |
| `path` | text | no | A script file to open first |

### `scripts_step`

**Step the paused script**. Moves a paused script on: over the current line, into the function it calls, out of the current function, or on to the next breakpoint.

- MCP tool: `slate_scripts_step`
- Undo: not recorded
- Shortcut: Ctrl+F10

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `mode` | text | no | over, into, out or continue; over when left out |

### `scripts_break`

**Toggle breakpoint**. Puts a breakpoint on a line of the panel's script, or takes it away; works before and during debugging.

- MCP tool: `slate_scripts_break`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `line` | number | yes | Line number, from 1 |
| `on` | true or false | no | true sets it, false clears it; switches when left out |

### `scripts_console`

**Evaluate in the paused script**. Runs a line in the paused script's scope, reading and changing its variables, and prints the result in the panel's output.

- MCP tool: `slate_scripts_console`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `text` | text | yes | What to evaluate, such as total * 2 |

### `scripts_debug_stop`

**Stop debugging**. Stops the script being debugged and keeps what it printed.

- MCP tool: `slate_scripts_debug_stop`
- Undo: not recorded
- Shortcut: Ctrl+Shift+F5

Takes no arguments.

### `scripts_run_file`

**Run script file**. Runs a Slate Script, Python or JavaScript file, from a path or a file dialog, as one undo step, and shows what it printed in the Scripts panel.

- MCP tool: `slate_scripts_run_file`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | no | The script to run; a file dialog when left out |

### `scripts_startup`

**Run startup scripts**. Runs every script in the Startup folder inside the Scripts folder, in name order, the way Slate does when it starts, and shows their output in the Scripts panel.

- MCP tool: `slate_scripts_startup`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `folder` | text | no | A Scripts folder to use instead of the one in Slate's user folder |

### `scripts_folder`

**Scripts folder**. Lists the scripts in the Scripts folder, which appear under File > Scripts, and the ones in its Startup folder, which run when Slate starts.

- MCP tool: `slate_scripts_folder`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `folder` | text | no | A Scripts folder to use instead of the one in Slate's user folder |

### `footage_proxy`

**Make proxy**. Writes a smaller Motion-JPEG copy of a movie and links it to the footage, for faster previews. size=none unlinks it.

- MCP tool: `slate_footage_proxy`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `footage` | text | yes | Footage name |
| `size` | text | no | half, quarter, eighth or none; half when left out |
| `path` | text | no | Where to write the proxy; next to the footage with .proxy.avi when left out |

## Edit

### `edit_undo`

**Undo**. Takes back the last change.

- MCP tool: `slate_edit_undo`
- Undo: not recorded
- Shortcut: Ctrl+Z

Takes no arguments.

### `edit_redo`

**Redo**. Reapplies the change that was last undone.

- MCP tool: `slate_edit_redo`
- Undo: not recorded
- Shortcut: Ctrl+Shift+Z

Takes no arguments.

### `edit_history`

**Undo history**. Lists the changes that can be undone, oldest first.

- MCP tool: `slate_edit_history`
- Undo: not recorded

Takes no arguments.

### `multicam_angle`

**Add camera angle**. Adds a camera to a multicam composition's angle viewer, lined up to the first camera by sound unless an offset is given.

- MCP tool: `slate_multicam_angle`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `footage` | text | yes | Footage of the camera |
| `offset` | number | no | Seconds this camera started after the first; found from the sound when left out |

### `multicam_offset`

**Find camera offset**. Lines two recordings of the same moment up by their sound and reports how many seconds the second one starts after the first.

- MCP tool: `slate_multicam_offset`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `main` | text | yes | Footage the others are lined up to |
| `other` | text | yes | Footage to line up |
| `reach` | number | no | Largest offset to look for, in seconds; 30 when left out, 120 at most |

### `multicam_create`

**New multicam composition**. Makes a composition the size and length of one camera's footage, with that camera showing throughout and one sound track under it.

- MCP tool: `slate_multicam_create`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `main` | text | yes | Footage of the first camera |
| `audio` | text | no | Footage whose sound plays throughout; the first camera's when left out |
| `name` | text | no | Composition name; Multicam when left out |

### `multicam_switch`

**Cut to camera**. Cuts to another camera at a time and keeps it in step: the layer showing there ends, and the other camera's footage carries on from the same moment.

- MCP tool: `slate_multicam_switch`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `footage` | text | yes | Footage of the camera to cut to |
| `time` | number | no | Where to cut, in seconds; the playhead when left out |
| `offset` | number | no | Seconds this camera started after the first, as multicam_offset reports; the one used last for this camera when left out |

### `edit_insert`

**Insert footage**. Puts a clip in at a time and pushes everything from there on later to make room, splitting any layer it lands inside. The composition grows by the clip's length.

- MCP tool: `slate_edit_insert`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `footage` | text | yes | Name of the footage in the bin |
| `time` | number | no | Where it goes, in seconds; the playhead when left out |
| `seconds` | number | no | How much of the clip to use; all of it when left out |

### `edit_overwrite`

**Overwrite with footage**. Puts a clip in at a time and cuts away whatever footage and audio layers were in its way, without moving anything else.

- MCP tool: `slate_edit_overwrite`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `footage` | text | yes | Name of the footage in the bin |
| `time` | number | no | Where it goes, in seconds; the playhead when left out |
| `seconds` | number | no | How much of the clip to use; all of it when left out |

### `edit_ripple`

**Ripple trim**. Trims the start or end of a layer and moves everything after it so no gap or overlap is left.

- MCP tool: `slate_edit_ripple`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `side` | text | no | in or out; out when left out |
| `time` | number | no | Where the edge goes, in seconds; the playhead when left out |
| `by` | number | no | Move the edge by this many seconds instead |

### `edit_roll`

**Roll edit**. Moves the cut between a layer and the one that follows it, so one gets longer as the other gets shorter.

- MCP tool: `slate_edit_roll`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | The layer before the cut; the selected layer when left out |
| `time` | number | no | Where the cut goes, in seconds; the playhead when left out |
| `by` | number | no | Move the cut by this many seconds instead |

### `edit_slip`

**Slip edit**. Changes which part of the source a layer shows without moving the layer in the timeline.

- MCP tool: `slate_edit_slip`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `by` | number | yes | Seconds later in the source; negative for earlier |

### `edit_slide`

**Slide edit**. Moves a layer between its neighbors, which stretch and shrink to keep the cuts closed.

- MCP tool: `slate_edit_slide`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `by` | number | yes | Seconds later; negative for earlier |

### `edit_ripple_delete`

**Ripple delete**. Removes a layer and moves everything after it earlier to close the gap.

- MCP tool: `slate_edit_ripple_delete`
- Undo: one step, named after the action
- Shortcut: Shift+Delete

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `edit_gap`

**Insert gap**. Moves every layer that starts at or after a time later to open a gap, or earlier to close one.

- MCP tool: `slate_edit_gap`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `time` | number | no | Where the gap opens, in seconds; the playhead when left out |
| `seconds` | number | no | Length of the gap; negative closes one; 1 when left out |

### `audio_detach`

**Detach audio**. Moves a movie layer's sound onto its own audio layer and mutes the movie, so the two can be cut apart.

- MCP tool: `slate_audio_detach`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Movie layer name or its number from the top; the selected layer when left out |

### `edit_j_cut`

**J cut**. Starts a clip's sound before its picture, detaching the sound first when it is still part of the movie.

- MCP tool: `slate_edit_j_cut`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Movie or audio layer; the selected layer when left out |
| `seconds` | number | no | How much earlier the sound starts; 0.5 when left out |

### `edit_l_cut`

**L cut**. Lets a clip's sound run on after its picture ends, detaching the sound first when it is still part of the movie.

- MCP tool: `slate_edit_l_cut`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Movie or audio layer; the selected layer when left out |
| `seconds` | number | no | How much later the sound ends; 0.5 when left out |

### `plugin_load`

**Load plugin**. Loads a native plugin (a .slx file, or a plain .dll on Windows or .so on Linux that exports slate_plugin_main or slate_plugin_descriptor), or a script plugin folder with a plugin.json, and adds what it brings. A library that is not a Slate plugin is refused and listed as skipped. Plugins in the plugins folders next to Slate, in the user's Slate folder and next to a project load by themselves.

- MCP tool: `slate_plugin_load`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | yes | The .slx, .dll or .so file, or the script plugin's folder |

### `plugin_reload`

**Reload plugins**. Loads every native plugin whose file changed on disk again, calling term on the old build and init on the new one, and reads the plugin.json of every changed script plugin. On Windows Slate runs a copy of each plugin, so the original can be rebuilt while Slate runs. Plugins with SLATE_PLUGIN_FIX stay as they are.

- MCP tool: `slate_plugin_reload`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `plugin` | text | no | Reload this plugin now, by its name or command, whether or not its file changed |
| `all` | true or false | no | true reloads every native plugin, changed or not |

### `timeline_tool`

**Timeline tool**. Picks what dragging a clip in the timeline does: select moves and trims, ripple trims and closes gaps, roll moves a cut, slip changes the source shown and slide moves a clip between its neighbors.

- MCP tool: `slate_timeline_tool`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `tool` | text | yes | select, ripple, roll, slip or slide |

### `shortcut_set`

**Set a shortcut**. Gives an action a keyboard shortcut, or takes its shortcut away with keys left empty. A shortcut already used by another action is refused unless replace=true, which moves it. Changes are saved for the next start.

- MCP tool: `slate_shortcut_set`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `action` | text | yes | The action's name, such as layer_duplicate |
| `keys` | text | no | Ctrl+, Shift+ and a key: a letter, a digit, F1 to F12, Delete, Left, Right, Up, Down, Home, End, Enter, Space, PageUp, PageDown, Tab or Backspace; empty clears it |
| `replace` | true or false | no | true takes the keys from the action that has them |

### `shortcut_reset`

**Reset shortcuts**. Puts one action's shortcut, or every shortcut, back to Slate's default.

- MCP tool: `slate_shortcut_reset`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `action` | text | no | The action; every action when left out |

### `shortcut_list`

**List shortcuts**. Lists every action that has a shortcut, with Slate's default and whether it was changed.

- MCP tool: `slate_shortcut_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `changed` | true or false | no | true lists only the changed ones |

## Help

### `action_list`

**List actions**. Lists every action with its title, menu and description.

- MCP tool: `slate_action_list`
- Undo: not recorded

Takes no arguments.

### `view_help`

**What can I do here?**. Shows or hides the list of things you can do with what is selected.

- MCP tool: `slate_view_help`
- Undo: not recorded
- Shortcut: F1

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `open` | true or false | no | true shows it, false hides it; switches when left out |

## Composition

### `comp_create`

**New composition**. Creates a composition and opens it. Defaults: 1920 x 1080, 24 frames per second, 10 seconds.

- MCP tool: `slate_comp_create`
- Undo: one step, named after the action
- Shortcut: Ctrl+N

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `name` | text | no | Name; must be unique |
| `width` | number | no | Width in pixels |
| `height` | number | no | Height in pixels |
| `rate` | number | no | Frames per second |
| `duration` | number | no | Length in seconds |

### `comp_list`

**List compositions**. Lists every composition in the project.

- MCP tool: `slate_comp_list`
- Undo: not recorded

Takes no arguments.

### `comp_remove`

**Delete composition**. Deletes a composition and its layers.

- MCP tool: `slate_comp_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |

### `comp_set`

**Composition settings**. Changes the name, size, rate, duration or background of a composition.

- MCP tool: `slate_comp_set`
- Undo: one step, named after the action
- Shortcut: Ctrl+K

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `name` | text | no | New name |
| `width` | number | no | Width in pixels |
| `height` | number | no | Height in pixels |
| `rate` | number | no | Frames per second |
| `duration` | number | no | Length in seconds |
| `background` | text | no | Background color, for example #101820 |
| `shutter` | number | no | Motion blur shutter angle in degrees, 0 to 720; 180 is the film look |
| `blur_samples` | number | no | Motion blur quality, 1 to 64 samples per frame |
| `hide_shy` | true or false | no | Hide shy layers from the timeline; they still render |
| `motion_blur` | true or false | no | Master switch for motion blur on the layers that ask for it |
| `frame_blend` | true or false | no | Master switch for frame blending on the layers that ask for it |

### `comp_open`

**Open composition**. Makes a composition the one shown in the viewer and timeline.

- MCP tool: `slate_comp_open`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | yes | Composition name |

### `comp_step`

**Step frames**. Moves the playhead by a number of frames, or to the start or end.

- MCP tool: `slate_comp_step`
- Undo: not recorded
- Shortcut: Ctrl+Right

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `frames` | number | no | Frames to move; negative goes back; 1 when left out |
| `to` | text | no | start or end |

### `comp_time`

**Go to time**. Moves the playhead. Give seconds or a frame number.

- MCP tool: `slate_comp_time`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `time` | number | no | Time in seconds |
| `frame` | number | no | Frame number, starting at 0 |

### `render_add`

**Add to render queue**. Queues a composition for export as an MP4, QuickTime, Matroska, MXF or AVI movie with sound, an animated GIF, or a numbered PNG, JPEG, TIFF or OpenEXR sequence.

- MCP tool: `slate_render_add`
- Undo: not recorded
- Shortcut: Ctrl+M

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `path` | text | no | File to write: movie.mp4, movie.mov, movie.mkv, movie.mxf, movie.webm, movie.avi, movie.gif, or shot_####.png or shot_####.jpg where # is the frame number. Left out, the file is named after the composition and written with the output settings from render_preset |
| `format` | text | no | mp4, mov, mkv, mxf, webm, avi, gif, png, jpg, tif, exr or a plugin exporter's name; taken from the path when left out |
| `codec` | text | no | Picture coding for movies: jpeg, h264, or for mov prores_proxy, prores_lt, prores_422, prores_hq, prores_4444, prores_4444xq, and for mov or mxf dnxhr_lb, dnxhr_sq, dnxhr_hq, dnxhr_hqx or dnxhr_444, and vp8 for webm; h264 for mp4 and mkv, dnxhr_hq for mxf, vp8 for webm, jpeg otherwise when left out |
| `quality` | number | no | Picture quality for movies and jpg, 1 to 100; 90 when left out |
| `progressive` | true or false | no | true writes progressive JPEG files that sharpen as they load |
| `from` | number | no | Start time in seconds; the work area's start when left out |
| `to` | number | no | End time in seconds; the work area's end when left out |
| `scale` | number | no | Output size in percent, 5 to 100 |
| `resolution` | text | no | comp, 4k, 1440p, 1080p, 720p, vertical (1080 x 1920) or square (1080 x 1080) |
| `width` | number | no | Output width in pixels, with height; overrides resolution |
| `height` | number | no | Output height in pixels, with width |
| `rate` | number | no | Output frames a second, such as 23.976, 25, 29.97 or 60; the composition's rate when left out |
| `fit` | text | no | How a different shape is filled: fit (letterbox, the default), fill (crop) or stretch |
| `space` | text | no | Output color space from color_spaces, such as srgb, rec709, rec2020_pq or p3; the output settings' space when left out. OpenEXR keeps the working space |

### `render_preset`

**Output settings**. Sets or reads the output settings the render queue uses when a job is added without a path: format, quality, size and folder.

- MCP tool: `slate_render_preset`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `format` | text | no | mp4, mov_h264, mov_prores, mov_prores4444, mov_dnxhr, mkv, webm, mxf_dnxhr, mov_jpeg, avi, gif, png, jpg, exr or tif |
| `quality` | number | no | Picture quality, 1 to 100 |
| `scale` | number | no | Output size in percent, 5 to 100 |
| `resolution` | text | no | comp, 4k, 1440p, 1080p, 720p, vertical (1080 x 1920) or square (1080 x 1080) |
| `width` | number | no | Output width in pixels, with height |
| `height` | number | no | Output height in pixels, with width |
| `rate` | number | no | Output frames a second; 0 keeps the composition's rate |
| `fit` | text | no | fit (letterbox), fill (crop) or stretch |
| `folder` | text | no | Folder the files are written to; empty writes beside the saved project |
| `space` | text | no | Output color space for new jobs, such as srgb, rec709, rec2020, rec2020_pq or p3 |

### `render_list`

**List render queue**. Lists the render jobs with their state and progress.

- MCP tool: `slate_render_list`
- Undo: not recorded

Takes no arguments.

### `render_remove`

**Remove from render queue**. Removes one render job, or every job when no number is given.

- MCP tool: `slate_render_remove`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `job` | number | no | Job number from render_list |

### `render_start`

**Render**. Renders every waiting job in the queue. With the Slate window open the render runs in a separate background process, so the window never stalls; without a window it renders here and returns when done.

- MCP tool: `slate_render_start`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `wait` | true or false | no | Without a window: true returns when rendering has finished (the default); false renders while the interface stays live |
| `progress` | true or false | no | Without a window: print a progress line after every frame |
| `timing` | true or false | no | Without a window: true adds the seconds spent per stage (decode, draw, effects, blend, convert, encode, write, sound, other) to the result; H.264 frames are encoded on another thread while the next frame is drawn, so encode is the time the render waited for it |
| `here` | true or false | no | true renders in this process even when the window is open |
| `only` | number | no | Render only the job at this place in the queue, counting from 0 |
| `parts` | number | no | With only and part: split an H.264 movie job into this many slices of frames |
| `part` | number | no | With only and parts: encode just this slice, counting from 0, into a part file beside the movie for render_join |
| `processes` | true or false | no | Without a window: true renders in background processes on every core, splitting H.264 movies into slices, and returns when done |
| `remove_after` | text | no | With processes: the window's own hand-off files (slate_finish_ project and script, separated by ;) to delete when the render ends |

### `render_cancel`

**Cancel render**. Stops a waiting, rendering or paused job, ends its background processes and deletes its part files and the unfinished movie or frames. Every job when job is left out.

- MCP tool: `slate_render_cancel`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `job` | number | no | The job's id from render_list; every job when left out |

### `render_pause`

**Pause render**. Pauses a waiting or rendering job. Finished slices of a split movie are kept, so render_resume only encodes the rest, as long as the project has not changed in between. Every job when job is left out.

- MCP tool: `slate_render_pause`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `job` | number | no | The job's id from render_list; every job when left out |

### `render_resume`

**Resume render**. Carries on with paused jobs, reusing the slices that were already finished.

- MCP tool: `slate_render_resume`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `job` | number | no | The job's id from render_list; every paused job when left out |
| `wait` | true or false | no | Without a window: true (the default) returns when rendering has finished |

### `render_join`

**Join render parts**. Joins the slices that render_start part= wrote for an H.264 movie job into the finished movie, mixing its sound once, and removes the part files. The window's background render uses this to encode one movie on every core.

- MCP tool: `slate_render_join`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `only` | number | yes | The job's place in the queue, counting from 0 |
| `parts` | number | yes | How many slices the job was split into |
| `progress` | true or false | no | Print a progress line when the movie is written |

### `render_frame`

**Render frame**. Renders one frame of a composition to a PNG, JPEG, TIFF, OpenEXR, Photoshop or lossless WebP file, or returns the picture to the caller when no path is given.

- MCP tool: `slate_render_frame`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `time` | number | no | Time in seconds; the playhead when left out |
| `frame` | number | no | Frame number, starting at 0 |
| `path` | text | no | File to write, ending in .png, .jpg, .tif, .exr, .psd or .webp |
| `guides` | true or false | no | true keeps guide layers in the picture; they are left out by default, as in a render |
| `full` | true or false | no | true writes an .exr with 32-bit float channels instead of 16-bit half |
| `quality` | number | no | JPEG quality, 1 to 100; 90 when left out |
| `progressive` | true or false | no | true writes a progressive JPEG |
| `inline` | true or false | no | Return the picture itself; on by default when there is no path |
| `space` | text | no | Output color space from color_spaces; srgb when left out |

### `render_device`

**Render device**. Chooses whether effects that have a GPU version run on the graphics card or on the processor, and reports the choice. Both give the same picture within a small tolerance.

- MCP tool: `slate_render_device`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `device` | text | no | gpu or processor; reports the current choice when left out |
| `software` | true or false | no | true uses Direct3D's software device, the same on every machine |
| `threads` | number | no | Most processor threads for drawing and blending; 0 uses every core, 1 draws on one thread |

### `render_pixel`

**Read pixel**. Reads the color of one pixel of a rendered frame, for checking results without looking at a picture.

- MCP tool: `slate_render_pixel`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `x` | number | yes | Pixels from the left |
| `y` | number | yes | Pixels from the top |
| `time` | number | no | Time in seconds; the playhead when left out |

### `audio_export`

**Export audio**. Mixes the sound of a composition and writes it as a WAV or FLAC file.

- MCP tool: `slate_audio_export`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `path` | text | yes | File to write, ending in .wav or .flac |
| `from` | number | no | Start time in seconds |
| `to` | number | no | End time in seconds |
| `bits` | number | no | 16, 24 or 32 (floating point); 24 when left out |
| `rate` | number | no | Samples per second; 48000 when left out |

### `audio_level`

**Measure audio level**. Reports the peak and average level of a composition's mixed sound over a time range, for checking a mix without listening.

- MCP tool: `slate_audio_level`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `from` | number | no | Start time in seconds |
| `to` | number | no | End time in seconds |

### `comp_duplicate`

**Duplicate composition**. Copies a composition with all its layers and opens the copy.

- MCP tool: `slate_comp_duplicate`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `name` | text | no | Name for the copy |

### `marker_add`

**Add marker**. Puts a marker on the composition's time ruler, with an optional note.

- MCP tool: `slate_marker_add`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `time` | number | no | Where, in seconds; the playhead when left out |
| `text` | text | no | Note shown with the marker |

### `marker_remove`

**Remove marker**. Removes the marker at a time, or every marker.

- MCP tool: `slate_marker_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `time` | number | no | Time of the marker; the playhead when left out |
| `all` | true or false | no | true removes every marker |

### `marker_list`

**List markers**. Lists the composition's markers with their times and notes.

- MCP tool: `slate_marker_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |

### `marker_go`

**Go to marker**. Moves the playhead to the next or previous marker.

- MCP tool: `slate_marker_go`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `to` | text | no | next or previous; next when left out |

### `speech_find`

**Find speech**. Listens to the composition and reports where someone is talking and where it is quiet.

- MCP tool: `slate_speech_find`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `gap` | number | no | Pauses shorter than this stay inside one stretch, in seconds; 0.35 when left out |
| `shortest` | number | no | Sounds shorter than this are ignored, in seconds; 0.25 when left out |

### `speech_transcribe`

**Transcribe speech**. Runs the built-in speech recognizer over the composition's sound and returns what is said, sentence by sentence, with the start and end of every word.

- MCP tool: `slate_speech_transcribe`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `model` | text | no | Folder holding a Whisper model in safetensors form; SLATE_SPEECH_MODEL when left out |

### `beat_markers`

**Markers on beats**. Listens for beats and sharp hits in the sound and puts a marker on each one.

- MCP tool: `slate_beat_markers`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `sensitivity` | number | no | 0 marks only the hardest hits, 100 marks soft ones too; 50 when left out |
| `clear` | true or false | no | true removes the markers that were there first |
| `text` | text | no | Note for each marker; Beat when left out |

### `beat_grid`

**Find the beat grid**. Listens to the composition's sound and finds its tempo, where each beat and bar falls and how strong each beat is, then keeps that grid on the composition for snapping, cutting and the timeline's beat lines.

- MCP tool: `slate_beat_grid`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `markers` | text | no | none (the default), beats or bars: also put a marker on every beat or every bar |
| `clear` | true or false | no | true removes the markers that were there first |

### `beat_accents`

**Find the big hits**. Lists the strongest hits in the sound on the sixteenth-note grid, such as drops and heavy kicks, where flashes and big changes land best.

- MCP tool: `slate_beat_accents`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `count` | number | no | How many hits to list, 1 to 256; 8 when left out |
| `markers` | true or false | no | true also puts a marker on each hit |

### `comp_work_area`

**Set work area**. Limits playback and new renders to a stretch of the composition, or clears it so they cover the whole length.

- MCP tool: `slate_comp_work_area`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `from` | number | no | Start in seconds; the current start when left out |
| `to` | number | no | End in seconds; the current end when left out |
| `clear` | true or false | no | true clears the work area |

### `comp_fit`

**Trim composition to layers**. Sets the composition's length to where its last layer ends.

- MCP tool: `slate_comp_fit`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |

### `comp_trim`

**Trim composition to range**. Keeps only a stretch of time: everything moves so the range starts at zero, and layers outside it are removed.

- MCP tool: `slate_comp_trim`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `from` | number | no | Start of the range in seconds; 0 when left out |
| `to` | number | no | End of the range in seconds; the composition's end when left out |

### `comp_resize`

**Resize composition**. Changes the frame size and keeps every layer where it was relative to the center.

- MCP tool: `slate_comp_resize`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `width` | number | no | New width in pixels |
| `height` | number | no | New height in pixels |

### `marker_move`

**Move marker**. Moves a marker from one time to another.

- MCP tool: `slate_marker_move`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `from` | number | no | Time of the marker; the playhead when left out |
| `to` | number | yes | Where it goes, in seconds |

### `reframe_auto`

**Auto-reframe**. Makes a new composition in another shape, such as 9:16 for phones, holding the source and panning it frame by frame to keep the busiest, moving part of the picture in view.

- MCP tool: `slate_reframe_auto`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition to reframe; the open one when left out |
| `aspect` | text | no | New shape as width:height, such as 9:16, 1:1 or 4:5; 9:16 when left out |
| `smooth` | number | no | Seconds the framing is averaged over so it glides rather than jitters, 0 to 10; 0.5 when left out |
| `name` | text | no | Name of the new composition |

### `comp_expose`

**Expose control**. Adds a property, a text layer's words or the background to the composition's controls, so it can be changed from one place without opening the layers, as templates do.

- MCP tool: `slate_comp_expose`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name, text for a text layer's words, color for the layer's color, or background |
| `label` | text | no | Name shown for the control; the property's name when left out |

### `comp_unexpose`

**Remove control**. Takes a control off the composition's list; the property itself stays.

- MCP tool: `slate_comp_unexpose`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `label` | text | yes | Control name |

### `comp_controls`

**List controls**. Lists the composition's exposed controls with their kinds and current values.

- MCP tool: `slate_comp_controls`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |

### `comp_control_set`

**Set control**. Changes one of the composition's exposed controls: new words, a color, a number or a point.

- MCP tool: `slate_comp_control_set`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `label` | text | yes | Control name from comp_controls |
| `value` | text | yes | New words, a color such as #e6c34a, a number, or numbers separated by commas |

### `color_spaces`

**List color spaces**. Lists the color spaces Slate converts between, which ones can be the working space, and the project's working space.

- MCP tool: `slate_color_spaces`
- Undo: not recorded

Takes no arguments.

### `color_working`

**Working color space**. Sets the linear space the project blends and grades in: srgb_linear, rec2020_linear, p3_linear, acescg or aces. Colors you type stay sRGB; footage and renders are converted.

- MCP tool: `slate_color_working`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `space` | text | no | Working space name; reports the current one when left out |

### `audio_bus_add`

**Add audio bus**. Adds a bus to the composition's mixer. Layers routed to it are summed, then the bus's own volume, pan and mute apply before the master.

- MCP tool: `slate_audio_bus_add`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `name` | text | no | Bus name; Bus 1, Bus 2 and so on when left out |
| `volume` | number | no | Bus volume in dB, -96 to 24 |
| `pan` | number | no | Bus pan, -100 left to 100 right |

### `audio_bus_set`

**Change audio bus**. Renames a bus or changes its volume, pan or mute.

- MCP tool: `slate_audio_bus_set`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `bus` | text | yes | Bus name, its number or id:N |
| `name` | text | no | New name |
| `volume` | number | no | Bus volume in dB, -96 to 24 |
| `pan` | number | no | Bus pan, -100 left to 100 right |
| `muted` | true or false | no | true silences the bus |

### `audio_bus_remove`

**Remove audio bus**. Removes a bus; its layers go back to the master.

- MCP tool: `slate_audio_bus_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `bus` | text | yes | Bus name, its number or id:N |

### `audio_master`

**Master volume**. Sets the composition's master volume in dB, applied after every bus.

- MCP tool: `slate_audio_master`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `volume` | number | yes | Master volume in dB, -96 to 24 |

### `audio_buses`

**List audio buses**. Lists the composition's buses with their volume, pan, mute and how many layers they carry, and the master volume.

- MCP tool: `slate_audio_buses`
- Undo: not recorded

Takes no arguments.

### `play_toggle`

**Play or pause**. Starts playback of the open composition from the playhead, or pauses it.

- MCP tool: `slate_play_toggle`
- Undo: not recorded
- Shortcut: Space

Takes no arguments.

### `scope_read`

**Read scopes**. Measures a frame the way the scopes do: average, darkest and brightest level, how much is pure black or clipped, the red, green and blue averages, and the average and peak saturation with its hue.

- MCP tool: `slate_scope_read`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `time` | number | no | Time in seconds; the playhead when left out |

### `play_stop`

**Stop playback**. Stops playback and leaves the playhead where it is.

- MCP tool: `slate_play_stop`
- Undo: not recorded

Takes no arguments.

### `play_sound`

**Sound during playback**. Turns sound during playback on or off, and reports whether the speaker is in use.

- MCP tool: `slate_play_sound`
- Undo: not recorded
- Shortcut: Ctrl+Shift+M

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `on` | true or false | no | true plays sound, false mutes; switches when left out |

### `play_back`

**Step back**. Moves the playhead one frame back.

- MCP tool: `slate_play_back`
- Undo: not recorded
- Shortcut: Ctrl+Left

Takes no arguments.

### `play_start`

**Go to start**. Moves the playhead to the first frame.

- MCP tool: `slate_play_start`
- Undo: not recorded
- Shortcut: Home

Takes no arguments.

### `play_end`

**Go to end**. Moves the playhead to the last frame.

- MCP tool: `slate_play_end`
- Undo: not recorded
- Shortcut: End

Takes no arguments.

### `node_graph`

**Composition nodes**. Lists a composition as a graph: each layer, the footage or composition it comes from, the composition it feeds, and its track matte and parent links.

- MCP tool: `slate_node_graph`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |

### `preview_render`

**Render preview**. Renders the work area, or from and to, into the preview cache in memory at the viewer's size, so it plays back in real time. Frames already cached are skipped.

- MCP tool: `slate_preview_render`
- Undo: not recorded
- Shortcut: Ctrl+0

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `from` | number | no | Start time in seconds; the work area start when left out |
| `to` | number | no | End time in seconds; the work area end when left out |
| `width` | number | no | Picture width in pixels; the viewer's when left out |
| `height` | number | no | Picture height in pixels; the viewer's when left out |
| `quick` | true or false | no | Renders as while the playhead is dragged: a long-GOP H.264 frame more than six decodes away shows its group's key frame instead, and such rough frames are reported and never cached |

### `preview_clear`

**Clear preview cache**. Empties the preview cache in memory.

- MCP tool: `slate_preview_clear`
- Undo: not recorded

Takes no arguments.

### `preview_cache`

**Preview cache size**. Sets how much memory the preview cache may use and reports what it holds.

- MCP tool: `slate_preview_cache`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `budget_mb` | number | no | Memory for cached frames in megabytes; 0 turns the cache off |

## Layer

### `layer_add_solid`

**New solid**. Adds a solid color layer on top of the composition, centered.

- MCP tool: `slate_layer_add_solid`
- Undo: one step, named after the action
- Shortcut: Ctrl+Y

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `name` | text | no | Layer name |
| `color` | text | no | Color, for example #e6c34a |
| `width` | number | no | Width in pixels; the composition width when left out |
| `height` | number | no | Height in pixels; the composition height when left out |

### `layer_add_shape`

**New shape**. Adds a shape layer: a rectangle, ellipse, star or polygon with a fill and an optional stroke.

- MCP tool: `slate_layer_add_shape`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `name` | text | no | Layer name |
| `shape` | text | no | rectangle, ellipse, star or polygon |
| `width` | number | no | Width in pixels; the outer diameter for stars and polygons |
| `height` | number | no | Height in pixels; the width when left out |
| `color` | text | no | Fill color, for example #e6c34a |
| `stroke` | text | no | Stroke color; giving one turns the stroke on |
| `stroke_width` | number | no | Stroke width in pixels |
| `roundness` | number | no | Corner radius for rectangles |
| `points` | number | no | Number of points for stars and sides for polygons |

### `layer_add_text`

**New text**. Adds a text layer, centered. Use \n in the text for a new line.

- MCP tool: `slate_layer_add_text`
- Undo: one step, named after the action
- Shortcut: Ctrl+Shift+T

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `text` | text | yes | The words |
| `name` | text | no | Layer name; the words when left out |
| `size` | number | no | Font size in pixels |
| `color` | text | no | Fill color, for example #ffffff |
| `align` | text | no | left, center or right; justify_left, justify_center, justify_right or justify_all for paragraph text |
| `bold` | true or false | no | Use the bold face |

### `blend_list`

**List blend modes**. Lists the names of all 38 blend modes.

- MCP tool: `slate_blend_list`
- Undo: not recorded

Takes no arguments.

### `layer_add_null`

**New null**. Adds an invisible layer to parent other layers to.

- MCP tool: `slate_layer_add_null`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `name` | text | no | Layer name |

### `layer_add_adjustment`

**New adjustment layer**. Adds a layer whose effects apply to everything below it.

- MCP tool: `slate_layer_add_adjustment`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `name` | text | no | Layer name |

### `layer_list`

**List layers**. Lists the layers of a composition from top to bottom.

- MCP tool: `slate_layer_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |

### `layer_remove`

**Delete layer**. Deletes a layer. Layers parented to it are unparented.

- MCP tool: `slate_layer_remove`
- Undo: one step, named after the action
- Shortcut: Delete

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `layer_duplicate`

**Duplicate layer**. Copies a layer with its keyframes and puts the copy above it.

- MCP tool: `slate_layer_duplicate`
- Undo: one step, named after the action
- Shortcut: Ctrl+D

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `layer_move`

**Reorder layer**. Moves a layer to another place in the stack.

- MCP tool: `slate_layer_move`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `to` | number | yes | New place, 1 is the top |

### `layer_set`

**Layer settings**. Changes a layer's name, in and out points, switches, parent or color.

- MCP tool: `slate_layer_set`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `name` | text | no | New name |
| `start` | number | no | Where the layer's own time zero sits in the composition, in seconds; moves sound and nested compositions in time |
| `motion_blur` | true or false | no | Blur the layer along its movement, using the composition's shutter |
| `frame_blend` | true or false | no | Blend neighboring frames of a slowed-down movie instead of repeating them |
| `pixel_motion` | true or false | no | Build in-between frames of a retimed movie by moving pixels along their measured motion, instead of blending |
| `auto_orient` | true or false | no | Turn the layer to face along its motion path, on top of its own rotation |
| `in` | number | no | In point in seconds |
| `out` | number | no | Out point in seconds |
| `shown` | true or false | no | Whether the layer is visible |
| `solo` | true or false | no | Show only solo layers |
| `locked` | true or false | no | Protect the layer from edits in the interface |
| `muted` | true or false | no | Silences the layer's own sound and leaves its picture alone |
| `guide` | true or false | no | A guide layer shows while you work but is left out of renders and of compositions that nest this one |
| `shy` | true or false | no | Hide the layer from the timeline while the composition hides shy layers; it still renders |
| `collapse` | true or false | no | For a nested composition, render it at the size it is shown so scaling up stays sharp |
| `quality` | text | no | best or draft; draft places the layer with nearest-pixel sampling |
| `effects` | true or false | no | false turns off every effect on the layer without removing them |
| `preserve_transparency` | true or false | no | Draw the layer only where the layers below already have pixels |
| `label` | number | no | Label color, 0 for none or 1 to 16 |
| `adjustment` | true or false | no | Turn a solid into an adjustment layer whose effects change everything below it, or back |
| `parent` | text | no | Layer to follow; empty text removes the parent |
| `color` | text | no | Solid color, for example #e6c34a |
| `blend` | text | no | Blend mode, for example multiply or screen |
| `matte` | text | no | Layer whose shape cuts this one out; it is hidden for you. Empty text removes the matte |
| `matte_mode` | text | no | alpha, alpha_inverted, luma or luma_inverted |
| `text` | text | no | New words for a text layer |
| `align` | text | no | left, center or right, or justify_left, justify_center, justify_right or justify_all, for a text layer |
| `bold` | true or false | no | Bold, for a text layer |
| `underline` | true or false | no | Underline, for a text layer |
| `shape` | text | no | rectangle, ellipse, star or polygon, for a shape layer |

### `layer_select`

**Select layer**. Selects a layer so the inspector shows it.

- MCP tool: `slate_layer_select`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `mask_path_key`

**Mask path keyframe**. Keys the shape of a path mask at a time, so the path morphs between its keyframes point by point.

- MCP tool: `slate_mask_path_key`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `mask` | text | no | Mask name or number from 1; the only mask when left out |
| `time` | number | no | When, in seconds; the playhead when left out |
| `points` | text | yes | The path's points at that time, the same count as its other keyframes |

### `mask_feather_points`

**Feather mask points**. Gives each point of a path mask its own feather width, blended along the edges between them.

- MCP tool: `slate_mask_feather_points`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `mask` | text | no | Mask name or number from 1; the only mask when left out |
| `feathers` | text | yes | One feather width in pixels per point, separated by semicolons |

### `mask_add`

**New mask**. Adds a mask to a layer: a rectangle, an ellipse, or a path through the points you give. Coordinates are in the layer's own space.

- MCP tool: `slate_mask_add`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `name` | text | no | Mask name |
| `shape` | text | no | rectangle, ellipse or path |
| `x` | number | no | Center x; the layer's anchor when left out |
| `y` | number | no | Center y |
| `width` | number | no | Width in pixels |
| `height` | number | no | Height in pixels |
| `points` | text | no | Path points: "x,y x,y ...", or x,y,in_x,in_y,out_x,out_y for curves |
| `mode` | text | no | add, subtract, intersect, difference, lighten, darken or none |
| `feather` | number | no | Edge softness in pixels |
| `roundness` | number | no | Corner radius for rectangles |
| `inverted` | true or false | no | Keep the outside instead of the inside |

### `mask_set`

**Mask settings**. Changes a mask's mode, feather, opacity, expansion, position, size or path. Animated values get a keyframe at the playhead.

- MCP tool: `slate_mask_set`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `mask` | text | no | Mask name or number; may be left out when the layer has one mask |
| `name` | text | no | New name |
| `mode` | text | no | add, subtract, intersect, difference, lighten, darken or none |
| `inverted` | true or false | no | Keep the outside instead of the inside |
| `feather` | number | no | Edge softness in pixels |
| `opacity` | number | no | Strength, 0 to 100 |
| `expansion` | number | no | Grow the mask by this many pixels; negative shrinks it |
| `roundness` | number | no | Corner radius for rectangles |
| `x` | number | no | Center x |
| `y` | number | no | Center y |
| `width` | number | no | Width in pixels |
| `height` | number | no | Height in pixels |
| `points` | text | no | New path points in the layer's space; a rectangle or ellipse mask becomes a path |
| `closed` | true or false | no | With points: false leaves the path open |

### `mask_remove`

**Delete mask**. Removes a mask from a layer.

- MCP tool: `slate_mask_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `mask` | text | no | Mask name or number; may be left out when the layer has one mask |

### `mask_list`

**List masks**. Lists a layer's masks with their settings and path points at the playhead.

- MCP tool: `slate_mask_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `time` | number | no | Time in seconds; the playhead when left out |

### `layer_add_footage`

**New footage layer**. Adds an imported file to the composition as a layer: a picture centered at its own size, or a sound with volume and pan.

- MCP tool: `slate_layer_add_footage`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `footage` | text | yes | Footage name, path or id:<number> |
| `name` | text | no | Layer name |
| `start` | number | no | For sound, where it begins in the composition, in seconds |

### `layer_add_comp`

**Nest composition**. Adds another composition as a layer.

- MCP tool: `slate_layer_add_comp`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition to add to; the open one when left out |
| `source` | text | yes | Composition to nest |
| `name` | text | no | Layer name |

### `layer_add_path`

**New path**. Adds a shape layer drawn through the points you give, straight or curved, closed or open.

- MCP tool: `slate_layer_add_path`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `name` | text | no | Layer name |
| `points` | text | yes | "x,y x,y ..." in composition pixels; x,y,in_x,in_y,out_x,out_y makes a curved point |
| `closed` | true or false | no | Join the last point to the first; on by default |
| `color` | text | no | Fill color |
| `stroke` | text | no | Stroke color |
| `stroke_width` | number | no | Stroke width in pixels |

### `draw_stroke`

**Draw stroke**. Draws a freehand stroke through the points you give, as its own layer. The simplest way to sketch or annotate.

- MCP tool: `slate_draw_stroke`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `name` | text | no | Layer name |
| `points` | text | yes | "x,y x,y ..." in composition pixels |
| `color` | text | no | Stroke color, for example #e6c34a |
| `width` | number | no | Stroke width in pixels |

### `layer_stretch`

**Time stretch**. Slows a movie, sound or nested composition down or speeds it up, and resizes the layer to match.

- MCP tool: `slate_layer_stretch`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `stretch` | number | yes | Length in percent of normal: 200 is half speed, 50 is double speed |

### `layer_reverse`

**Time-reverse layer**. Plays a movie, sound or nested composition backward.

- MCP tool: `slate_layer_reverse`
- Undo: one step, named after the action
- Shortcut: Ctrl+Alt+R

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `on` | true or false | no | true plays backward, false forward; switches when left out |

### `layer_remap`

**Time remapping**. Gives a layer a time_remap property, in seconds of its source, so its speed can be keyframed.

- MCP tool: `slate_layer_remap`
- Undo: one step, named after the action
- Shortcut: Ctrl+Alt+T

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `on` | true or false | no | true turns remapping on, false removes it; switches when left out |

### `layer_freeze`

**Freeze frame**. Holds a movie or nested composition on the frame it shows at one moment.

- MCP tool: `slate_layer_freeze`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `time` | number | no | Composition time whose frame is held; the playhead when left out |

### `shape_repeat`

**Repeater**. Draws copies of a shape, each moved, turned and scaled a step further than the last. Adds repeat_copies, repeat_offset, repeat_rotation and repeat_scale to keyframe.

- MCP tool: `slate_shape_repeat`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Shape layer; the selected layer when left out |
| `copies` | number | no | How many in all, 1 to 500; 3 when left out |
| `offset` | text | no | Step between copies as x,y in pixels |
| `rotation` | number | no | Extra turn per copy in degrees, around the layer's own center |
| `scale` | number | no | Size of each copy relative to the one before, in percent |
| `remove` | true or false | no | true takes the repeater off again |

### `shape_trim`

**Trim path**. Shows only part of a shape's outline, so lines can draw themselves on. Adds trim_start, trim_end and trim_offset to keyframe.

- MCP tool: `slate_shape_trim`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Shape layer; the selected layer when left out |
| `start` | number | no | Where the visible part begins, in percent of the outline |
| `end` | number | no | Where it ends, in percent |
| `offset` | number | no | Slides the visible part around a closed shape, in percent |
| `draw_seconds` | number | no | Keyframes the outline to draw itself on over this many seconds from the layer's start |
| `remove` | true or false | no | true takes the trim off again |

### `layer_split`

**Split layer**. Cuts a layer in two at a time; the later half becomes its own layer above.

- MCP tool: `slate_layer_split`
- Undo: one step, named after the action
- Shortcut: Ctrl+Shift+D

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `time` | number | no | Where to cut, in seconds; the playhead when left out |

### `layer_trim`

**Trim layer**. Moves a layer's in or out point to a time, without moving its contents.

- MCP tool: `slate_layer_trim`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `side` | text | yes | in or out |
| `time` | number | no | New in or out point in seconds; the playhead when left out |

### `layer_slide`

**Move layer in time**. Moves a whole layer earlier or later, with its keyframes.

- MCP tool: `slate_layer_slide`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `by` | number | no | Seconds to move by; negative moves earlier |
| `to` | number | no | Or the time its in point should land on |

### `layer_center`

**Center in view**. Puts a layer in the middle of the composition.

- MCP tool: `slate_layer_center`
- Undo: one step, named after the action
- Shortcut: Ctrl+Home

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `axis` | text | no | both, across or down |

### `layer_fit`

**Fit to composition**. Scales and centers a layer so it fits or fills the frame.

- MCP tool: `slate_layer_fit`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `mode` | text | no | contain, cover, width, height or stretch; contain when left out |

### `layer_precompose`

**Pre-compose**. Moves a layer into a new composition of its own and leaves that composition in its place.

- MCP tool: `slate_layer_precompose`
- Undo: one step, named after the action
- Shortcut: Ctrl+Shift+C

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `name` | text | no | Name for the new composition |

### `layer_sequence`

**Sequence layers**. Lines the layers up one after another in time, bottom layer first, with an optional overlap.

- MCP tool: `slate_layer_sequence`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `overlap` | number | no | Seconds each layer overlaps the one before it |
| `from` | number | no | Time the first layer starts at |

### `caption_add`

**New caption**. Adds one caption at the bottom of the frame for a length of time.

- MCP tool: `slate_caption_add`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `text` | text | yes | The words; use \n for a second line |
| `time` | number | no | When it appears, in seconds; the playhead when left out |
| `seconds` | number | no | How long it stays; 2 when left out |
| `size` | number | no | Font size in pixels |
| `color` | text | no | Text color, for example #ffffff |

### `silence_remove`

**Remove silence**. Cuts the quiet stretches out of a layer and closes the gaps, leaving one piece for each stretch of speech.

- MCP tool: `slate_silence_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `padding` | number | no | Seconds kept before and after each stretch of speech; 0.05 when left out |
| `gap` | number | no | Pauses shorter than this are kept, in seconds; 0.35 when left out |
| `shortest` | number | no | Sounds shorter than this are treated as silence, in seconds; 0.25 when left out |

### `caption_detect`

**Captions from speech**. Listens for speech and adds a caption for each stretch of it. Give the words and they are spread over the speech in order; without words each caption is a placeholder to type into.

- MCP tool: `slate_caption_detect`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `words` | text | no | Everything that is said, in order |
| `per` | number | no | Most words in one caption; 7 when left out |
| `longest` | number | no | Longest placeholder caption in seconds when no words are given; 6 when left out |
| `gap` | number | no | Pauses shorter than this stay inside one caption stretch, in seconds |
| `shortest` | number | no | Sounds shorter than this are ignored, in seconds |
| `size` | number | no | Font size in pixels |
| `color` | text | no | Text color, for example #ffffff |

### `caption_transcribe`

**Captions from transcript**. Transcribes the composition's speech with the built-in recognizer and adds word-timed captions that follow what is said.

- MCP tool: `slate_caption_transcribe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `model` | text | no | Folder holding a Whisper model in safetensors form; SLATE_SPEECH_MODEL when left out |
| `per` | number | no | Most words in one caption; 7 when left out |
| `longest` | number | no | Longest caption in seconds; 6 when left out |
| `size` | number | no | Font size in pixels |
| `color` | text | no | Text color, for example #ffffff |

### `beat_snap`

**Snap layer to the beat**. Moves a layer's in and out points to the nearest beat of the composition's beat grid.

- MCP tool: `slate_beat_snap`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `edge` | text | no | in, out or both (the default) |
| `division` | number | no | 1 snaps to beats (the default), 2 to eighths, 4 to sixteenths |

### `beat_cut`

**Cut on the beat**. Splits a layer on the beat grid every so many beats, counted from the first bar line, so each piece starts on a beat.

- MCP tool: `slate_beat_cut`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `every` | number | no | Beats between cuts, 1 to 64; 2 when left out (4 cuts on every bar) |

### `layer_rename`

**Rename layer**. Gives a layer a new name.

- MCP tool: `slate_layer_rename`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `name` | text | yes | The new name |

### `layer_align`

**Align to frame**. Moves a layer against an edge of the frame, or to its center line.

- MCP tool: `slate_layer_align`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `edge` | text | no | left, right, top, bottom, center (across) or middle (up and down); center when left out |

### `layer_distribute`

**Distribute layers**. Spaces the visible layers evenly between the two outermost ones.

- MCP tool: `slate_layer_distribute`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `axis` | text | no | across or down; across when left out |

### `layer_solo_only`

**Solo this layer only**. Shows one layer alone; run it again to bring the others back.

- MCP tool: `slate_layer_solo_only`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `layer_guide`

**Guide layer**. Marks a layer as a guide, or clears the mark: it shows while you work but is left out of renders and of compositions that nest this one.

- MCP tool: `slate_layer_guide`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `on` | true or false | no | true or false; switches when left out |

### `layer_unlock_all`

**Unlock all layers**. Unlocks every layer in the composition.

- MCP tool: `slate_layer_unlock_all`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |

### `layer_show_all`

**Show all layers**. Turns every layer on and clears every solo.

- MCP tool: `slate_layer_show_all`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |

### `layer_flip`

**Flip layer**. Mirrors a layer left to right, or top to bottom.

- MCP tool: `slate_layer_flip`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `axis` | text | no | across or down; across when left out |

### `layer_reset`

**Reset transform**. Puts a layer back in the middle at full size, upright and solid, and removes the keyframes on those properties.

- MCP tool: `slate_layer_reset`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `layer_fill_time`

**Stretch to composition length**. Makes a layer start at the beginning of the composition and end at its end.

- MCP tool: `slate_layer_fill_time`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `layer_select_step`

**Select next layer**. Moves the selection to the layer below or above.

- MCP tool: `slate_layer_select_step`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `to` | text | no | next (the layer below) or previous; next when left out |

### `layer_reverse_order`

**Reverse layer order**. Turns the stack of layers upside down.

- MCP tool: `slate_layer_reverse_order`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |

### `paint_stroke`

**Paint stroke**. Paints a stroke on a layer with the brush, clones part of the layer over itself, or erases along a path.

- MCP tool: `slate_paint_stroke`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `tool` | text | no | brush, clone or eraser; brush when left out |
| `points` | text | yes | x,y pairs in the layer's own pixels, separated by semicolons |
| `size` | number | no | Brush diameter in pixels; 20 when left out |
| `hardness` | number | no | Hardness of the edge, 0 to 100; 80 when left out |
| `opacity` | number | no | Strength, 0 to 100; 100 when left out |
| `color` | text | no | Brush color as #rrggbb; white when left out |
| `clone_offset` | text | no | For the clone tool: x,y from the stroke to where it copies from |
| `from` | number | no | When the stroke appears, in composition seconds; 0 when left out |
| `to` | number | no | When it goes away; it stays to the end when left out |
| `write_on` | number | no | Seconds the stroke takes to draw itself on; 0 shows it whole |

### `paint_list`

**List paint strokes**. Lists the paint, clone and eraser strokes on a layer.

- MCP tool: `slate_paint_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `paint_remove`

**Remove paint stroke**. Removes one stroke from a layer.

- MCP tool: `slate_paint_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `stroke` | number | no | Stroke number from 1; the last one when left out |

### `paint_clear`

**Clear paint**. Removes every paint, clone and eraser stroke from a layer.

- MCP tool: `slate_paint_clear`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `roto_brush`

**Roto brush**. Cuts a subject out of a layer from a stroke drawn over it: learns its colors against the background, follows it from frame to frame and keeps a soft-edged matte.

- MCP tool: `slate_roto_brush`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `keep` | text | yes | x,y pairs in the layer's own pixels along the subject, separated by semicolons |
| `drop` | text | no | x,y pairs over background to leave out; a ring around the subject is used when left out |
| `size` | number | no | Brush diameter in pixels; 20 when left out |
| `reach` | number | no | How far past the stroke the subject may spread, in pixels; 60 when left out |
| `at` | number | no | The frame the strokes were drawn on, in seconds; the playhead when left out |
| `from` | number | no | First time to follow the subject to; the layer's start when left out |
| `to` | number | no | Last time to follow the subject to; the layer's end when left out |
| `track` | true or false | no | Follow the subject from frame to frame; true when left out |
| `feather` | number | no | Edge softness in pixels; 2 when left out |
| `choke` | number | no | Shrinks the matte (above 0) or grows it (below 0), -100 to 100 |
| `contrast` | number | no | Edge sharpness, 0 to 100; 50 when left out |

### `roto_refine`

**Refine roto edge**. Changes the feather, choke, contrast and reach of a layer's roto brush cutout, or turns it off and on.

- MCP tool: `slate_roto_refine`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `feather` | number | no | Edge softness in pixels |
| `choke` | number | no | Shrinks the matte (above 0) or grows it (below 0) |
| `contrast` | number | no | Edge sharpness, 0 to 100 |
| `reach` | number | no | How far past the stroke the subject may spread, in pixels |
| `on` | true or false | no | true or false; leaves it as it is when left out |

### `roto_clear`

**Remove roto brush**. Removes a layer's roto brush cutout and shows the whole layer again.

- MCP tool: `slate_roto_clear`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `fill_remove`

**Remove object**. Fills a region of a layer so what was in it disappears: borrows the background from other frames, or blends it in from the surrounding pixels.

- MCP tool: `slate_fill_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `region` | text | no | Corners of the area to fill as x,y pairs in the layer's own pixels, separated by semicolons |
| `box` | text | no | Or a rectangle as x,y,width,height in the layer's own pixels |
| `method` | text | no | time (borrow from other frames) or edge (blend from around it); time when left out |
| `samples` | number | no | How many frames the time method looks at, 3 to 31; 9 when left out |
| `from` | number | no | Start of the stretch it works on and borrows from, in seconds |
| `to` | number | no | End of that stretch; the composition's end when left out |
| `soften` | number | no | Softness of the fill's edge in pixels; 1 when left out |

### `fill_list`

**List object removals**. Lists the filled regions on a layer.

- MCP tool: `slate_fill_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `fill_clear`

**Clear object removals**. Removes every filled region from a layer.

- MCP tool: `slate_fill_clear`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `layer_add_light`

**New light**. Adds a point light that shades 3D layers by how squarely they face it.

- MCP tool: `slate_layer_add_light`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `name` | text | no | Layer name |
| `color` | text | no | Light color, for example #ffffff |
| `intensity` | number | no | Brightness in percent; 100 when left out |
| `ambient` | number | no | Light that reaches every surface regardless of angle, in percent; 20 when left out |

### `layer_3d`

**3D layer**. Gives a layer depth: a third position value and rotation around the X and Y axes, seen in perspective.

- MCP tool: `slate_layer_3d`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `on` | true or false | no | true makes it 3D, false flat again; switches when left out |

### `layer_add_camera`

**New camera**. Adds a camera that 3D layers are seen through; move it or change its zoom to fly through the scene.

- MCP tool: `slate_layer_add_camera`
- Undo: one step, named after the action
- Shortcut: Ctrl+Alt+Shift+C

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `name` | text | no | Layer name |
| `zoom` | number | no | Distance from the camera to the picture plane in pixels; a 50 mm lens when left out |

### `shape_part_add`

**Add shape to layer**. Adds another shape to a shape layer as part of one group, merged with what is already there by adding, subtracting, intersecting or excluding.

- MCP tool: `slate_shape_part_add`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Shape layer; the selected layer when left out |
| `shape` | text | no | rectangle, ellipse, star, polygon or path; rectangle when left out |
| `merge` | text | no | add, subtract, intersect or exclude; add when left out |
| `x` | number | no | Center across, from the layer's anchor |
| `y` | number | no | Center down, from the layer's anchor |
| `width` | number | no | Width in pixels |
| `height` | number | no | Height in pixels; the width when left out |
| `roundness` | number | no | Corner radius for rectangles |
| `points` | number | no | Points of a star or sides of a polygon |
| `inner` | number | no | Inner radius of a star in percent |
| `points_list` | text | no | For a path part, its points as x,y pairs |

### `shape_part_remove`

**Remove shape from layer**. Takes one added shape off a shape layer, or all of them with part 0.

- MCP tool: `slate_shape_part_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `layer` | text | no | Shape layer; the selected layer when left out |
| `part` | number | yes | Part number from 1, or 0 for all |

### `shape_operator`

**Path operators**. Reshapes a shape layer's outline: offset path grows or shrinks it, zig zag adds ridges, twist turns it more toward the edge, and wiggle paths shakes its points over time. Every value keyframes.

- MCP tool: `slate_shape_operator`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Shape layer; the selected layer when left out |
| `offset` | number | no | Pixels to grow the outline by, or shrink with a negative number |
| `zig_size` | number | no | Height of zig zag ridges in pixels |
| `zig_ridges` | number | no | Ridges per side |
| `twist` | number | no | Turn at the outer edge in degrees |
| `wiggle_size` | number | no | How far points wander, in pixels |
| `wiggle_detail` | number | no | How fast points wander |

### `audio_bus_route`

**Route layer to bus**. Sends a sound layer, movie or nested composition to a bus, or back to the master.

- MCP tool: `slate_audio_bus_route`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `bus` | text | yes | Bus name, or master |
| `layer` | text | no | Layer name, number or id:N; the selected layer when left out |

### `layer_material`

**3D material**. Sets how a 3D layer takes part in the scene: whether it casts and accepts shadows and accepts lights, how deep it is extruded, and the color of its extruded sides.

- MCP tool: `slate_layer_material`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `casts_shadows` | true or false | no | true lets lights with shadows cast this layer's shadow onto other 3D layers |
| `accepts_shadows` | true or false | no | false keeps shadows off this layer |
| `accepts_lights` | true or false | no | false shows the layer at full brightness whatever the lights |
| `extrusion` | number | no | Depth in pixels the layer's shape is extruded back into the scene; 0 is flat |
| `side_color` | text | no | Color of the extruded sides, such as #808080; the layer's own colors when left out |

### `light_set`

**Light options**. Sets a light's kind (point, spot, parallel or ambient), where it aims, its cone, and whether it casts shadows and how dark and soft they are.

- MCP tool: `slate_light_set`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `layer` | text | no | Light name; the first light when left out |
| `kind` | text | no | point, spot, parallel or ambient |
| `aim` | text | no | Point the light looks at for spot and parallel lights, such as 960,540,0 |
| `cone_angle` | number | no | Spot cone angle in degrees, 1 to 180 |
| `cone_feather` | number | no | Softness of the spot's edge in percent |
| `shadows` | true or false | no | true casts shadows from layers that cast them |
| `shadow_darkness` | number | no | Shadow darkness in percent |
| `shadow_diffusion` | number | no | Shadow softness in pixels |

### `camera_focus`

**Depth of field**. Turns a camera's depth of field on or off and sets the distance in focus and the aperture; 3D layers nearer or farther than the focus distance blur.

- MCP tool: `slate_camera_focus`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `layer` | text | no | Camera name; the first camera when left out |
| `on` | true or false | no | true blurs out-of-focus layers; switches when nothing else is given |
| `distance` | number | no | Distance from the camera in focus, in pixels |
| `aperture` | number | no | Lens opening in pixels; larger blurs more |

### `layer_cuts`

**Find hidden cuts in a layer**. Lists where a movie layer shows a cut from inside its source, in composition time, so a clip that jumps shots mid-way can be trimmed or replaced. The timeline marks them on the layer bar.

- MCP tool: `slate_layer_cuts`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `sensitivity` | number | no | 0 finds only hard cuts, 100 finds soft changes too; 50 when left out |

### `audio_duck`

**Duck under voice**. Lowers a layer's volume while another layer is speaking, with short fades in and out, so music sits under the voice.

- MCP tool: `slate_audio_duck`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer to lower, usually the music; the selected layer when left out |
| `voice` | text | yes | Layer whose sound sets when to lower it |
| `amount` | number | no | How far to lower it, in decibels; -12 when left out |
| `fade` | number | no | Seconds to fade down and back up; 0.25 when left out |
| `gap` | number | no | Pauses shorter than this stay ducked, in seconds; 0.5 when left out |

### `draw_shape`

**Draw shape**. Draws a rectangle, ellipse, line or arrow as its own layer, outlined or filled, for sketching and annotating.

- MCP tool: `slate_draw_shape`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `shape` | text | no | rectangle, ellipse, line or arrow; rectangle when left out |
| `x` | number | no | Left edge, or where a line starts, in composition pixels |
| `y` | number | no | Top edge, or where a line starts |
| `width` | number | no | Width, or how far a line goes across; 100 when left out |
| `height` | number | no | Height, or how far a line goes down; 100 when left out |
| `color` | text | no | Color, for example #e6c34a |
| `stroke_width` | number | no | Outline width in pixels; 6 when left out |
| `filled` | true or false | no | true fills a rectangle or ellipse instead of outlining it |
| `name` | text | no | Layer name |

### `draw_erase`

**Erase drawing**. Erases along the points you give on a layer's painting, like the eraser brush.

- MCP tool: `slate_draw_erase`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `points` | text | yes | x,y pairs in the layer's own pixels, separated by semicolons |
| `size` | number | no | Eraser diameter in pixels; 20 when left out |

### `draw_clear`

**Clear drawing**. Removes every painted, cloned and erased stroke from a layer.

- MCP tool: `slate_draw_clear`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `layer_handle`

**Drag a handle**. Drags one of a layer's handles on the picture from one composition point to another, the same as dragging it in the viewer: move, the anchor point (the layer stays put), rotate around the anchor, or one of the eight box handles to scale around the anchor. Keyed properties get a key at the current time.

- MCP tool: `slate_layer_handle`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or number; the selected layer when left out |
| `handle` | text | no | move, anchor, rotate, top_left, top, top_right, right, bottom_right, bottom, bottom_left or left; move when left out |
| `from_x` | number | no | Where the drag starts, in composition pixels; the layer's position when left out |
| `from_y` | number | no | Where the drag starts, down |
| `to_x` | number | yes | Where the drag ends, in composition pixels |
| `to_y` | number | yes | Where the drag ends, down |
| `even` | true or false | no | The same as holding Shift: moves along one axis, scales corners evenly, turns in 45 degree steps |
| `snap` | true or false | no | For moves: snap the layer's edges and center to the frame's edges and center and to other layers |
| `reach` | number | no | How close counts for snapping, in composition pixels; 8 when left out |

### `layer_handle_at`

**What is under a point**. Reports the top layer under a composition point and which handle of the selected layer a press there would grab.

- MCP tool: `slate_layer_handle_at`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `x` | number | yes | Composition pixel across |
| `y` | number | yes | Composition pixel down |
| `reach` | number | no | How close to a handle counts, in composition pixels; 6 when left out |

### `mask_point_move`

**Move mask point**. Moves one point of a mask, or one of its curve handles, to a place in the layer's own pixels. A rectangle or ellipse mask turns into a path the first time a point moves. A path with keyed shapes gets a shape key at the playhead.

- MCP tool: `slate_mask_point_move`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or number; the selected layer when left out |
| `mask` | text | no | Mask name or number from 1; the only mask when left out |
| `index` | number | yes | Which point, counting from 1 |
| `part` | text | no | vertex, in (the handle toward the previous point) or out; vertex when left out |
| `x` | number | yes | New place across, in layer pixels |
| `y` | number | yes | New place down, in layer pixels |
| `linked` | true or false | no | For handles: keep the opposite handle in line, as a smooth point; true when left out |

### `mask_point_add`

**Add mask point**. Adds a point to a mask's outline without changing its shape, either on a numbered segment at t, or where the outline passes nearest to x, y.

- MCP tool: `slate_mask_point_add`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or number; the selected layer when left out |
| `mask` | text | no | Mask name or number from 1; the only mask when left out |
| `segment` | number | no | Which segment, counting from 1 (from point 1 to point 2 is segment 1) |
| `t` | number | no | How far along the segment, between 0 and 1; 0.5 when left out |
| `x` | number | no | Or a place near the outline, across, in layer pixels |
| `y` | number | no | Down, in layer pixels |
| `reach` | number | no | How close x, y must be to the outline, in layer pixels; 8 when left out |

### `mask_point_remove`

**Delete mask point**. Removes one point from a mask. A closed mask keeps at least three points, an open one two.

- MCP tool: `slate_mask_point_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or number; the selected layer when left out |
| `mask` | text | no | Mask name or number from 1; the only mask when left out |
| `index` | number | yes | Which point, counting from 1 |

### `mask_pen`

**Pen**. Draws a mask point by point like the pen tool: the first click starts a new open path mask, each click adds a point, and a click on the first point closes it. Give out_x, out_y to drag a curve handle out of the new point.

- MCP tool: `slate_mask_pen`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or number; the selected layer when left out |
| `x` | number | yes | Point across, in layer pixels |
| `y` | number | yes | Point down, in layer pixels |
| `out_x` | number | no | Where the outgoing curve handle is dragged to, across |
| `out_y` | number | no | Where the outgoing curve handle is dragged to, down |
| `reach` | number | no | How close to the first point closes the path, in layer pixels; 8 when left out |

## Animation

### `expression_set`

**Set expression**. Drives a property with an expression, such as wiggle(2, 30) or thisComp.layer("Rig").transform.position. It is checked first and refused if it does not work.

- MCP tool: `slate_expression_set`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name |
| `expression` | text | yes | The expression; \n starts a new line |

### `expression_clear`

**Remove expression**. Removes the expression from a property, leaving its keyframes and value.

- MCP tool: `slate_expression_clear`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name |

### `expression_list`

**List expressions**. Lists every expression in a composition with its current value or its error.

- MCP tool: `slate_expression_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |

### `expression_errors`

**Expression errors**. Lists the expressions that failed when Slate last drew them, with the layer, the property and the error, so a broken expression is never silent.

- MCP tool: `slate_expression_errors`
- Undo: not recorded

Takes no arguments.

### `expression_eval`

**Try expression**. Evaluates an expression against a property without changing anything, and returns the value.

- MCP tool: `slate_expression_eval`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property the expression would drive |
| `expression` | text | yes | The expression |
| `time` | number | no | Time in seconds; the playhead when left out |

### `property_list`

**List properties**. Lists a layer's properties with their values at the playhead.

- MCP tool: `slate_property_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `property_get`

**Read property**. Reads a property's value at a time.

- MCP tool: `slate_property_get`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | anchor, position, scale, rotation or opacity |
| `effect` | text | no | Effect name or number when the property belongs to one of the layer's effects |
| `mask` | text | no | Mask name or number when the property belongs to one of the layer's masks |
| `time` | number | no | Time in seconds; the playhead when left out |

### `property_set`

**Set property**. Sets a property. If it has keyframes, this adds or changes the keyframe at the playhead.

- MCP tool: `slate_property_set`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | anchor, position, scale, rotation or opacity |
| `effect` | text | no | Effect name or number when the property belongs to one of the layer's effects |
| `mask` | text | no | Mask name or number when the property belongs to one of the layer's masks |
| `value` | text | yes | Numbers separated by commas, for example 960,540 |

### `key_add`

**Add keyframe**. Adds or changes a keyframe. Without a value it keys the current value.

- MCP tool: `slate_key_add`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | anchor, position, scale, rotation or opacity |
| `effect` | text | no | Effect name or number when the property belongs to one of the layer's effects |
| `mask` | text | no | Mask name or number when the property belongs to one of the layer's masks |
| `time` | number | no | Time in seconds; the playhead when left out |
| `value` | text | no | Numbers separated by commas |
| `ease` | text | no | linear, ease or hold |

### `key_remove`

**Remove keyframe**. Removes the keyframe at a time.

- MCP tool: `slate_key_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name |
| `effect` | text | no | Effect name or number when the property belongs to one of the layer's effects |
| `mask` | text | no | Mask name or number when the property belongs to one of the layer's masks |
| `time` | number | no | Time in seconds; the playhead when left out |

### `key_list`

**List keyframes**. Lists a property's keyframes in time order.

- MCP tool: `slate_key_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name |
| `effect` | text | no | Effect name or number when the property belongs to one of the layer's effects |
| `mask` | text | no | Mask name or number when the property belongs to one of the layer's masks |

### `key_clear`

**Remove all keyframes**. Removes every keyframe from a property and keeps the value at the playhead.

- MCP tool: `slate_key_clear`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name |
| `effect` | text | no | Effect name or number when the property belongs to one of the layer's effects |
| `mask` | text | no | Mask name or number when the property belongs to one of the layer's masks |

### `key_shift`

**Move keyframes**. Moves every keyframe of a property earlier or later by the same amount.

- MCP tool: `slate_key_shift`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name |
| `by` | number | yes | Seconds to move by; negative moves earlier |

### `key_scale`

**Stretch keyframes**. Spreads a property's keyframes out or squeezes them together, keeping the first in place.

- MCP tool: `slate_key_scale`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name |
| `factor` | number | yes | 2 makes the animation twice as long, 0.5 half as long |

### `key_reverse`

**Time-reverse keyframes**. Swaps a property's keyframe values end for end so the animation plays backward.

- MCP tool: `slate_key_reverse`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name |

### `key_ease`

**Ease keyframes**. Sets every keyframe of a property to ease, linear or hold.

- MCP tool: `slate_key_ease`
- Undo: one step, named after the action
- Shortcut: F9

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name |
| `ease` | text | no | ease, linear or hold; ease when left out |

### `key_copy`

**Copy keyframes**. Copies every keyframe of a property so it can be pasted elsewhere.

- MCP tool: `slate_key_copy`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name, such as position |

### `key_paste`

**Paste keyframes**. Pastes the copied keyframes onto a property, starting at a time.

- MCP tool: `slate_key_paste`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name, such as position |
| `time` | number | no | Where the first keyframe lands, in seconds; the playhead when left out |

### `key_snap`

**Snap keyframes to frames**. Moves every keyframe of a layer onto the nearest whole frame.

- MCP tool: `slate_key_snap`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `key_wiggle`

**Wiggle with keyframes**. Adds keyframes that jitter a property around its current path.

- MCP tool: `slate_key_wiggle`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name, such as position |
| `amount` | number | no | Largest jitter, in the property's own units; 20 when left out |
| `per_second` | number | no | Keyframes per second; 4 when left out |
| `from` | number | no | Start time in seconds |
| `to` | number | no | End time in seconds |
| `seed` | number | no | Picks a different jitter |

### `key_repeat`

**Repeat keyframes**. Repeats a property's keyframes end to end, to loop a move.

- MCP tool: `slate_key_repeat`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name, such as position |
| `times` | number | no | How many more times to play the pattern; 2 when left out |

### `expression_bake`

**Bake expression to keyframes**. Replaces a property's expression with one keyframe per frame holding what it worked out.

- MCP tool: `slate_expression_bake`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name, such as position |

### `key_shape`

**Keyframe velocity**. Sets a keyframe's Bezier handles: how far each reaches toward the neighboring keyframe and the speed it leaves or arrives with, the same as dragging them in the speed graph.

- MCP tool: `slate_key_shape`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name, such as position |
| `time` | number | no | Time of the keyframe; the playhead when left out |
| `side` | text | no | in, out or both; both when left out |
| `influence` | number | no | Reach of the handle in percent of the gap to the next keyframe, 0.1 to 100; 33.3 when left out |
| `speed` | number | no | Speed at the keyframe in the property's units a second; 0 eases to a stop |

### `key_rove`

**Rove across time**. Lets the keyframes between the first and last move in time so the property changes at an even speed, or pins them again.

- MCP tool: `slate_key_rove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name, such as position |
| `on` | true or false | no | true to rove, false to pin them in time again; true when left out |

### `key_smooth`

**Smoother**. Eases the bumps out of a run of keyframes, and can drop the ones that no longer change the path.

- MCP tool: `slate_key_smooth`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name, such as position |
| `strength` | number | no | How far each keyframe moves toward its neighbors, 0 to 1; 0.5 when left out |
| `passes` | number | no | How many times to smooth, 1 to 50; 1 when left out |
| `tolerance` | number | no | Removes keyframes that sit within this distance of the line between their neighbors; 0 keeps them all |

### `key_exponential`

**Exponential scale**. Turns the move between the first and last keyframes into an even-feeling exponential one, with a keyframe on every frame.

- MCP tool: `slate_key_exponential`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property name, such as scale |

### `motion_sketch`

**Motion sketch**. Records a drawn path as position keyframes, replacing the keyframes in the time it covers.

- MCP tool: `slate_motion_sketch`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `points` | text | yes | x,y,seconds triples separated by semicolons, seconds counted from the start |
| `start` | number | no | Where the sketch begins, in seconds; the playhead when left out |
| `speed` | number | no | Playback speed of the sketch; 2 plays it twice as fast; 1 when left out |

### `puppet_pin`

**Add puppet pin**. Pins a point of a layer so the picture can be bent by moving its pins, like a puppet.

- MCP tool: `slate_puppet_pin`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `at` | text | yes | x,y in the layer's own pixels |

### `puppet_move`

**Move puppet pin**. Moves a puppet pin and keyframes it, bending the layer around its other pins.

- MCP tool: `slate_puppet_move`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `pin` | text | no | Pin number from 1 or its name; the last pin when left out |
| `to` | text | yes | x,y in the layer's own pixels |
| `time` | number | no | When, in seconds; the playhead when left out |

### `puppet_list`

**List puppet pins**. Lists a layer's puppet pins with where they rest and where they are now.

- MCP tool: `slate_puppet_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `puppet_remove`

**Remove puppet pin**. Removes one puppet pin and its keyframes.

- MCP tool: `slate_puppet_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `pin` | text | no | Pin number from 1 or its name; the last pin when left out |

### `puppet_clear`

**Remove all puppet pins**. Removes every puppet pin from a layer so it is no longer bent.

- MCP tool: `slate_puppet_clear`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `camera_track`

**Track camera**. Finds corners in a layer, follows them through the shot and solves the moving camera that filmed it: a camera layer with position, pan, tilt and roll on every solved frame, plus 3D track points to put things on.

- MCP tool: `slate_camera_track`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `from` | number | no | Start of the shot in seconds; the layer's start when left out |
| `to` | number | no | End of the shot; the layer's end when left out |
| `points` | number | no | How many corners to follow, 6 to 120; 40 when left out |
| `zoom` | number | no | The lens as distance to the picture plane in pixels; the default camera's when left out |
| `depth` | number | no | Distance to the first tracked corner, which sets the scale of the scene; the zoom when left out |
| `markers` | number | no | How many 3D track points to add as nulls, 0 to 64; 8 when left out |
| `name` | text | no | Name of the camera layer; Track camera when left out |

### `stabilize_warp`

**Warp stabilizer**. Measures how the whole picture shakes from frame to frame, smooths that path and keys the layer to follow the smooth one, zooming in just enough to hide the edges.

- MCP tool: `slate_stabilize_warp`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer to steady; the selected layer when left out |
| `smoothness` | number | no | Seconds the camera path is smoothed over, 0.05 to 20; 1 when left out |
| `from` | number | no | Start of the shot in seconds; the layer's start when left out |
| `to` | number | no | End of the shot; the layer's end when left out |
| `crop` | true or false | no | Zoom in to hide the moving edges; true when left out |

### `track_plane`

**Track plane**. Follows a flat surface such as a screen, sign or wall through the shot from four corners and pins another layer onto it with a keyed corner pin.

- MCP tool: `slate_track_plane`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer to track; the selected layer when left out |
| `corners` | text | yes | Four x,y corners of the surface in composition pixels, clockwise from the top left |
| `target` | text | no | Layer to pin onto the surface; it gets a corner pin keyed on every frame |
| `from` | number | no | Start of the shot in seconds; the layer's start when left out |
| `to` | number | no | End of the shot; the layer's end when left out |

### `track_point`

**Track point**. Follows a spot in the picture from frame to frame and records its path on a new null layer.

- MCP tool: `slate_track_point`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `x` | number | no | Starting point across, in pixels; the center when left out |
| `y` | number | no | Starting point down, in pixels |
| `from` | number | no | Start time in seconds; the playhead when left out |
| `to` | number | no | End time in seconds; the end of the composition when left out, or its start when tracking backward |
| `direction` | text | no | forward (later frames) or backward (earlier frames); forward when left out |
| `size` | number | no | Size of the patch to follow, in pixels; 24 when left out |
| `search` | number | no | How far the spot may move between frames, in pixels; 32 when left out |
| `x2` | number | no | A second spot across, to track rotation and scale as well |
| `y2` | number | no | The second spot down |
| `name` | text | no | Name for the track layer |

### `track_stabilize`

**Stabilize with track**. Moves a layer against a tracked path so the tracked spot stays still.

- MCP tool: `slate_track_stabilize`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer to steady; the selected layer when left out |
| `track` | text | yes | Track layer made by track_point |

### `track_attach`

**Attach to track**. Makes a layer follow a tracked path while keeping where it sits on the first tracked frame.

- MCP tool: `slate_track_attach`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer that should follow; the selected layer when left out |
| `track` | text | yes | Track layer made by track_point |

### `text_range`

**Text selector**. Sets a text layer's range selector, by letters, words or lines, and what it does to the selected part: opacity, color, offset, scale and rotation. Every value keyframes.

- MCP tool: `slate_text_range`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Text layer; the selected layer when left out |
| `unit` | text | no | letters, words or lines |
| `start` | number | no | Start of the range in percent |
| `end` | number | no | End of the range in percent |
| `soft` | number | no | Softness of the range edges in percent |
| `opacity` | number | no | Opacity of the selected part in percent |
| `color` | text | no | Fill color of the selected part, such as #e6c34a |
| `offset` | text | no | Move of the selected part, as x,y |
| `scale` | number | no | Size of the selected part in percent |
| `rotation` | number | no | Turn of the selected part in degrees |

### `text_animate`

**Animate text by letter**. Brings a text layer in or out one letter at a time: typed, popped, risen or spun. The range and per-letter values it adds can be keyframed by hand afterward.

- MCP tool: `slate_text_animate`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Text layer; the selected layer when left out |
| `preset` | text | no | type, pop, rise, spin or fade; none removes the animation; type when left out |
| `at` | text | no | in for the layer's start, out for its end; in when left out |
| `seconds` | number | no | Length of the animation; 1 when left out |

### `transition_join`

**Join two clips**. Puts a transition across the cut between two clips that touch or overlap: dissolve, dip to black or white, push, slide, wipe, iris, zoom or luma dissolve. The clips are lengthened into each other around the cut and their sound crossfades.

- MCP tool: `slate_transition_join`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `from` | text | yes | The outgoing clip, which ends at the cut |
| `to` | text | no | The incoming clip, which starts at the cut; the selected layer when left out |
| `kind` | text | no | dissolve, dip_black, dip_white, push_left, push_right, push_up, push_down, slide, wipe, iris, zoom or luma; dissolve when left out |
| `seconds` | number | no | Length centered on the cut; 1 when left out |
| `softness` | number | no | Edge softness in pixels for wipe and iris, blend band in percent for luma |
| `sound` | true or false | no | Crossfade the clips' sound too; on by default |

### `shape_path_key`

**Path keyframe**. Keyframes the points of a pen path layer so its shape changes over time; keys with the same number of points blend into each other.

- MCP tool: `slate_shape_path_key`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Pen path layer; the selected layer when left out |
| `time` | number | no | Time in seconds; the playhead when left out |
| `points` | text | yes | Points as x,y pairs, such as "0,0 100,0 50,80" |

### `key_from_audio`

**Keys from sound**. Puts a keyframe on every frame of a property that follows how loud the composition's sound is: low when it is silent, high at its loudest.

- MCP tool: `slate_key_from_audio`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property to drive, for example scale or opacity |
| `low` | number | no | Value at silence; 0 when left out |
| `high` | number | no | Value at the loudest moment; 100 when left out |
| `part` | number | no | Which part of a property with several, from 0; every part when left out |
| `from` | number | no | Start time in seconds; 0 when left out |
| `to` | number | no | End time in seconds; the end when left out |

### `key_from_data`

**Keys from data**. Keys a property from a column of a CSV or tab-separated file: one row per frame, or at the times in a time column.

- MCP tool: `slate_key_from_data`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | yes | The data file |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | text | yes | Property to drive |
| `column` | text | no | Column heading or number holding the values; 2 when left out |
| `time` | text | no | Column heading or number holding the times in seconds; one row per frame when left out |
| `part` | number | no | Which part of a property with several, from 0; every part when left out |
| `start` | number | no | Time of the first row when there is no time column; 0 when left out |

### `key_path`

**Motion path handles**. Shapes the path a layer travels between keyframes: sets a key's incoming and outgoing path handles, makes it smooth from its neighbors, or makes it a straight corner. The layer still keeps its timing; it moves along the curve at the speed its keyframes give.

- MCP tool: `slate_key_path`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or number; the selected layer when left out |
| `property` | text | no | position or anchor; position when left out |
| `key` | number | no | Which keyframe, counting from 1; the one at the playhead when left out |
| `time` | number | no | Or the keyframe at this time, in seconds |
| `in_x` | number | no | Incoming handle, across, relative to the key's value |
| `in_y` | number | no | Incoming handle, down |
| `in_z` | number | no | Incoming handle, depth, for 3D layers |
| `out_x` | number | no | Outgoing handle, across, relative to the key's value |
| `out_y` | number | no | Outgoing handle, down |
| `out_z` | number | no | Outgoing handle, depth |
| `linked` | true or false | no | Mirror the handle you give onto the other side, as a smooth point |
| `smooth` | true or false | no | Work out smooth handles from the keys before and after |
| `straight` | true or false | no | Remove both handles so the path has a corner here |

### `expression_language`

**Expression language**. Lists the expression language menu: every group, such as Property or Text Style, with the text each item inserts and a working example.

- MCP tool: `slate_expression_language`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `group` | text | no | Only this group, such as Interpolation or Path Property |

### `expression_insert`

**Insert into expression**. Inserts text, or an item from the expression language menu, at the cursor of the inspector's open expression editor; opens the editor on a property first when one is given.

- MCP tool: `slate_expression_insert`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `text` | text | no | The text to insert |
| `item` | text | no | An item from expression_language, such as wiggle(freq, amp, octaves = 1, amp_mult = 0.5, t = time) |
| `group` | text | no | The item's group when the same text is in two groups |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or number; the selected layer when left out |
| `property` | text | no | Property whose expression editor to open, such as opacity |

### `expression_language_menu`

**Expression language menu**. Opens the expression language menu beside the inspector's expression editor, with every group of functions and properties to insert.

- MCP tool: `slate_expression_language_menu`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `group` | text | no | A group to open, such as Property |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or number; the selected layer when left out |
| `property` | text | no | Property whose expression editor to open first |

### `expression_error_show`

**Show expression error**. Goes to an expression error from the viewer's error bar: picks it in the bar, selects its layer and opens its expression in the inspector with the message under it.

- MCP tool: `slate_expression_error_show`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `index` | number | no | Which error, from 1; the one the error bar shows when left out |

### `tracker_set`

**Tracker panel point**. Sets the Tracker panel's point, patch size, search reach, track and target, the same as picking them in the panel; the viewer shows the patch and search boxes around the point.

- MCP tool: `slate_tracker_set`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `x` | number | no | Point across, in composition pixels |
| `y` | number | no | Point down, in composition pixels |
| `size` | number | no | Patch size in pixels, 4 to 256 |
| `search` | number | no | Search reach in pixels, 1 to 256 |
| `clear` | true or false | no | true forgets the point |
| `track` | text | no | The track layer the panel's Attach and Stabilize use |
| `target` | text | no | The layer the panel's Attach and Stabilize change |

## Effect

### `effect_add`

**Add effect**. Adds an effect to a layer by name. Any setting of that effect can be given as an extra argument, such as radius=20.

- MCP tool: `slate_effect_add`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `effect` | text | yes | Effect name, for example gaussian_blur; effect_kinds lists them |

### `effect_set`

**Effect settings**. Changes the settings of an effect on a layer, or turns it on or off. Give settings as extra arguments, such as radius=40.

- MCP tool: `slate_effect_set`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `effect` | text | no | Effect name or its number in the layer's list; may be left out when the layer has one effect |
| `on` | true or false | no | Whether the effect is applied |

### `effect_remove`

**Remove effect**. Removes an effect from a layer.

- MCP tool: `slate_effect_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `effect` | text | no | Effect name or number; may be left out when the layer has one effect |

### `effect_reset`

**Reset effect**. Puts every setting of an effect back to its default. Settings with keyframes get a key with the default at the playhead; expressions stay.

- MCP tool: `slate_effect_reset`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `effect` | text | no | Effect name or number; may be left out when the layer has one effect |

### `effect_move`

**Reorder effect**. Moves an effect earlier or later in a layer's list; effects apply from first to last.

- MCP tool: `slate_effect_move`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `effect` | text | no | Effect name or number |
| `to` | number | yes | New place, 1 is first |

### `effect_list`

**List effects**. Lists the effects on a layer with their settings at the playhead.

- MCP tool: `slate_effect_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |

### `effect_kinds`

**List available effects**. Lists every effect Slate has, with its group, what it does and its settings.

- MCP tool: `slate_effect_kinds`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `group` | text | no | Only this group: Blur, Color, Keying, Stylize, Distort or Generate |

### `fx_gaussian_blur`

**Gaussian blur**. Softens the layer evenly in every direction.

- MCP tool: `slate_fx_gaussian_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius` | number | no | Blur radius in pixels |

### `fx_box_blur`

**Box blur**. Blurs with separate horizontal and vertical amounts.

- MCP tool: `slate_fx_box_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `horizontal` | number | no | Horizontal radius in pixels |
| `vertical` | number | no | Vertical radius in pixels |

### `fx_directional_blur`

**Directional blur**. Smears the layer along one direction, like motion.

- MCP tool: `slate_fx_directional_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `angle` | number | no | Direction in degrees |
| `length` | number | no | Smear length in pixels |

### `fx_sharpen`

**Sharpen**. Raises the contrast of fine detail.

- MCP tool: `slate_fx_sharpen`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |
| `radius` | number | no | Size of the detail to sharpen, in pixels |

### `fx_brightness_contrast`

**Brightness and contrast**. Makes the layer lighter or darker and stretches or flattens its tones.

- MCP tool: `slate_fx_brightness_contrast`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `brightness` | number | no | Lighter or darker, -100 to 100 |
| `contrast` | number | no | Flatter or punchier, -100 to 100 |

### `fx_hue_saturation`

**Hue and saturation**. Rotates colors around the wheel and changes how vivid and how light they are.

- MCP tool: `slate_fx_hue_saturation`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `hue` | number | no | Rotation in degrees |
| `saturation` | number | no | Less or more color, -100 to 100 |
| `lightness` | number | no | Darker or lighter, -100 to 100 |

### `fx_levels`

**Levels**. Sets the black point, white point and midtone curve, then the output range.

- MCP tool: `slate_fx_levels`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `black` | number | no | Input value that becomes black, in percent |
| `white` | number | no | Input value that becomes white, in percent |
| `gamma` | number | no | Midtone curve; above 1 brightens |
| `out_black` | number | no | Darkest output, in percent |
| `out_white` | number | no | Brightest output, in percent |

### `fx_exposure`

**Exposure**. Brightens or darkens in photographic stops, in linear light.

- MCP tool: `slate_fx_exposure`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `stops` | number | no | Stops; each one doubles the light |
| `offset` | number | no | Lift added to every pixel, in percent |

### `fx_invert`

**Invert**. Turns every color into its opposite.

- MCP tool: `slate_fx_invert`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_tint`

**Tint**. Maps dark tones to one color and light tones to another.

- MCP tool: `slate_fx_tint`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `dark` | text | no | Color for the darkest tones |
| `light` | text | no | Color for the lightest tones |
| `amount` | number | no | Strength in percent |

### `fx_tritone`

**Tritone**. Maps shadows, midtones and highlights to three colors.

- MCP tool: `slate_fx_tritone`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `shadows` | text | no | Color for shadows |
| `midtones` | text | no | Color for midtones |
| `highlights` | text | no | Color for highlights |

### `fx_fill`

**Fill**. Replaces the layer's colors with one color, keeping its shape.

- MCP tool: `slate_fx_fill`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Fill color |
| `amount` | number | no | Strength in percent |

### `fx_posterize`

**Posterize**. Reduces each channel to a few flat steps.

- MCP tool: `slate_fx_posterize`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `levels` | number | no | Steps per channel |

### `fx_threshold`

**Threshold**. Turns the layer pure black and white around a brightness level.

- MCP tool: `slate_fx_threshold`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `level` | number | no | Brightness that splits black from white, in percent |

### `fx_black_white`

**Black and white**. Removes color, keeping brightness.

- MCP tool: `slate_fx_black_white`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_color_balance`

**Color balance**. Adds or removes red, green and blue.

- MCP tool: `slate_fx_color_balance`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `red` | number | no | Red shift, -100 to 100 |
| `green` | number | no | Green shift, -100 to 100 |
| `blue` | number | no | Blue shift, -100 to 100 |

### `fx_vibrance`

**Vibrance**. Boosts muted colors more than vivid ones.

- MCP tool: `slate_fx_vibrance`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength, -100 to 100 |

### `fx_temperature`

**Temperature**. Warms or cools the picture and shifts it between green and magenta.

- MCP tool: `slate_fx_temperature`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `warmth` | number | no | Cooler to warmer, -100 to 100 |
| `tint` | number | no | Green to magenta, -100 to 100 |

### `fx_sepia`

**Sepia**. Gives the layer a warm brown, old-photograph tone.

- MCP tool: `slate_fx_sepia`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_solarize`

**Solarize**. Inverts only the tones brighter than a level.

- MCP tool: `slate_fx_solarize`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `level` | number | no | Brightness above which tones invert, in percent |

### `fx_luma_key`

**Luma key**. Makes dark or bright areas transparent.

- MCP tool: `slate_fx_luma_key`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `level` | number | no | Brightness where the cut happens, in percent |
| `softness` | number | no | Width of the soft edge, in percent |
| `key_bright` | number | no | 0 removes dark areas, 1 removes bright areas |

### `fx_color_key`

**Color key**. Makes one color transparent, such as a green screen.

- MCP tool: `slate_fx_color_key`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Color to remove |
| `tolerance` | number | no | How far from the color still counts, in percent |
| `softness` | number | no | Width of the soft edge, in percent |

### `fx_mosaic`

**Mosaic**. Turns the layer into large flat blocks.

- MCP tool: `slate_fx_mosaic`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Block size in pixels |

### `fx_noise`

**Noise**. Adds film-like grain to the layer.

- MCP tool: `slate_fx_noise`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |
| `colored` | number | no | 1 for colored grain, 0 for gray |
| `moving` | number | no | 1 changes the grain every frame, 0 keeps it still |

### `fx_vignette`

**Vignette**. Darkens the corners of the frame.

- MCP tool: `slate_fx_vignette`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Darkness in percent |
| `size` | number | no | How far from the center the darkening starts, in percent |
| `softness` | number | no | Width of the falloff, in percent |

### `fx_glow`

**Glow**. Makes bright areas bleed light around them.

- MCP tool: `slate_fx_glow`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `threshold` | number | no | Brightness above which pixels glow, in percent |
| `radius` | number | no | Spread in pixels |
| `intensity` | number | no | Strength in percent |

### `fx_drop_shadow`

**Drop shadow**. Casts a soft shadow behind the layer.

- MCP tool: `slate_fx_drop_shadow`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Shadow color |
| `opacity` | number | no | Strength in percent |
| `angle` | number | no | Direction the shadow falls, in degrees |
| `distance` | number | no | Offset in pixels |
| `softness` | number | no | Blur in pixels |

### `fx_outline`

**Outline**. Draws a colored edge around the layer's shape.

- MCP tool: `slate_fx_outline`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Outline color |
| `width` | number | no | Thickness in pixels |

### `fx_emboss`

**Emboss**. Makes the layer look pressed into gray metal.

- MCP tool: `slate_fx_emboss`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `angle` | number | no | Light direction in degrees |
| `height` | number | no | Relief depth in pixels |

### `fx_find_edges`

**Find edges**. Keeps only the edges, bright on black.

- MCP tool: `slate_fx_find_edges`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_scanlines`

**Scanlines**. Darkens every other band of rows, like an old screen.

- MCP tool: `slate_fx_scanlines`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `spacing` | number | no | Rows per band pair |
| `darkness` | number | no | How dark the bands are, in percent |

### `fx_halftone`

**Halftone**. Redraws the layer as a grid of black dots sized by brightness.

- MCP tool: `slate_fx_halftone`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Dot grid size in pixels |

### `fx_offset`

**Offset**. Slides the picture and wraps what leaves one edge back in at the other.

- MCP tool: `slate_fx_offset`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `shift` | text | no | Pixels to move right and down |

### `fx_flip`

**Flip**. Flips the picture left to right, top to bottom, or both.

- MCP tool: `slate_fx_flip`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `horizontal` | number | no | 1 flips left to right |
| `vertical` | number | no | 1 flips top to bottom |

### `fx_mirror`

**Mirror**. Reflects the left part of the picture onto the right.

- MCP tool: `slate_fx_mirror`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | number | no | Where the mirror stands, in percent of the width |

### `fx_wave`

**Wave**. Bends the picture into a moving sine wave.

- MCP tool: `slate_fx_wave`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `height` | number | no | Wave height in pixels |
| `length` | number | no | Distance between crests in pixels |
| `phase` | number | no | Starting phase in degrees |
| `speed` | number | no | Cycles per second |

### `fx_bulge`

**Bulge**. Swells or pinches the picture around a point.

- MCP tool: `slate_fx_bulge`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Center, in percent of width and height |
| `radius` | number | no | Reach in pixels |
| `amount` | number | no | Positive swells, negative pinches |

### `fx_twirl`

**Twirl**. Spins the picture around a point, most at the center.

- MCP tool: `slate_fx_twirl`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Center, in percent of width and height |
| `radius` | number | no | Reach in pixels |
| `angle` | number | no | Turn at the center, in degrees |

### `fx_ripple`

**Ripple**. Sends rings outward from a point, like a drop in water.

- MCP tool: `slate_fx_ripple`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Center, in percent of width and height |
| `height` | number | no | Ring height in pixels |
| `length` | number | no | Distance between rings in pixels |
| `speed` | number | no | Rings per second |

### `fx_gradient`

**Gradient**. Fills the layer's shape with a straight blend between two colors.

- MCP tool: `slate_fx_gradient`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `start` | text | no | Color at the start |
| `end` | text | no | Color at the end |
| `angle` | number | no | Direction in degrees; 90 runs top to bottom |

### `fx_radial_gradient`

**Radial gradient**. Fills the layer's shape with a round blend from a center color to an outer color.

- MCP tool: `slate_fx_radial_gradient`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `inner` | text | no | Color at the center |
| `outer` | text | no | Color at the edge |
| `center` | text | no | Center, in percent of width and height |
| `radius` | number | no | Reach in pixels |

### `fx_checkerboard`

**Checkerboard**. Fills the layer's shape with a two-color checker pattern.

- MCP tool: `slate_fx_checkerboard`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `first` | text | no | First square color |
| `second` | text | no | Second square color |
| `size` | number | no | Square size in pixels |

### `fx_grid`

**Grid**. Draws grid lines over the layer.

- MCP tool: `slate_fx_grid`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Line color |
| `size` | number | no | Distance between lines in pixels |
| `width` | number | no | Line thickness in pixels |

### `fx_gamma`

**Gamma**. Bends the midtones lighter or darker without moving black or white.

- MCP tool: `slate_fx_gamma`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `gamma` | number | no | Above 1 brightens the midtones, below 1 darkens them |

### `fx_channel_mixer`

**Channel mixer**. Builds each output channel from a mix of the red, green and blue inputs.

- MCP tool: `slate_fx_channel_mixer`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `red` | text | no | How much red, green and blue go into the red output |
| `green` | text | no | How much red, green and blue go into the green output |
| `blue` | text | no | How much red, green and blue go into the blue output |

### `fx_shadows_highlights`

**Shadows and highlights**. Opens up dark areas and pulls back bright ones without touching the midtones.

- MCP tool: `slate_fx_shadows_highlights`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `shadows` | number | no | Lift for dark areas, -100 to 100 |
| `highlights` | number | no | Recovery for bright areas, -100 to 100 |

### `fx_lift_gamma_gain`

**Lift, gamma, gain**. The three classic grading controls: black level, midtone curve and white level.

- MCP tool: `slate_fx_lift_gamma_gain`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `lift` | number | no | Raises or lowers the blacks, in percent |
| `gamma` | number | no | Midtone curve; above 1 brightens |
| `gain` | number | no | Scales the whites, in percent |

### `fx_color_replace`

**Replace color**. Changes one color into another and keeps its shading.

- MCP tool: `slate_fx_color_replace`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `from` | text | no | Color to change |
| `to` | text | no | Color it becomes |
| `tolerance` | number | no | How far from the color still counts, in percent |
| `softness` | number | no | Width of the soft edge, in percent |

### `fx_leave_color`

**Leave color**. Keeps one color and drains the rest to gray.

- MCP tool: `slate_fx_leave_color`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Color to keep |
| `tolerance` | number | no | How far from the color still counts, in percent |
| `softness` | number | no | Width of the soft edge, in percent |
| `amount` | number | no | How much the other colors are drained, in percent |

### `fx_bleach_bypass`

**Bleach bypass**. The harsh, silvery film look: more contrast and less color.

- MCP tool: `slate_fx_bleach_bypass`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_s_curve`

**S-curve**. Adds contrast with a smooth curve that protects black and white, or flattens it.

- MCP tool: `slate_fx_s_curve`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Positive adds contrast, negative flattens |

### `fx_fade`

**Fade**. Lifts the blacks and lowers the whites for a washed, faded look.

- MCP tool: `slate_fx_fade`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_auto_levels`

**Auto levels**. Stretches the tones so the darkest become black and the brightest white.

- MCP tool: `slate_fx_auto_levels`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `clip` | number | no | Percent of the darkest and brightest pixels to ignore |

### `fx_equalize`

**Equalize**. Spreads the tones evenly from dark to light to bring out detail.

- MCP tool: `slate_fx_equalize`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_alpha_levels`

**Alpha levels**. Tightens or softens the transparency of a layer.

- MCP tool: `slate_fx_alpha_levels`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `black` | number | no | Opacity that becomes fully transparent, in percent |
| `white` | number | no | Opacity that becomes fully solid, in percent |
| `gamma` | number | no | Curve for the values in between |

### `fx_invert_alpha`

**Invert alpha**. Swaps the solid and transparent parts of a layer.

- MCP tool: `slate_fx_invert_alpha`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_unmultiply`

**Unmultiply**. Turns black into transparency, for fire, smoke and light shot on black.

- MCP tool: `slate_fx_unmultiply`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_spill_suppress`

**Spill suppressor**. Removes the green or blue cast a screen leaves on the subject.

- MCP tool: `slate_fx_spill_suppress`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `blue_screen` | number | no | 0 for a green screen, 1 for a blue screen |
| `amount` | number | no | Strength in percent |

### `fx_matte_choke`

**Matte choker**. Shrinks or grows the edge of a layer's transparency.

- MCP tool: `slate_fx_matte_choke`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Pixels to shrink the edge by; negative grows it |
| `softness` | number | no | Softness of the new edge, in percent |

### `fx_polar`

**Polar coordinates**. Wraps the picture around its center, or unwraps a round picture into a strip.

- MCP tool: `slate_fx_polar`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `to_polar` | number | no | 1 wraps the picture into a circle, 0 unwraps it |

### `fx_kaleidoscope`

**Kaleidoscope**. Mirrors one wedge of the picture around a center, like a kaleidoscope.

- MCP tool: `slate_fx_kaleidoscope`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Center, in percent of width and height |
| `segments` | number | no | Number of mirrored wedges |
| `angle` | number | no | Rotation of the pattern in degrees |

### `fx_tile`

**Tile**. Repeats the picture in rows and columns.

- MCP tool: `slate_fx_tile`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `columns` | number | no | Copies across |
| `rows` | number | no | Copies down |
| `mirror` | number | no | 1 flips every other copy so the edges meet |

### `fx_lens_distortion`

**Lens distortion**. Bends the picture like a wide or long lens: barrel or pincushion.

- MCP tool: `slate_fx_lens_distortion`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Positive bulges outward, negative pinches inward |

### `fx_chromatic_aberration`

**Chromatic aberration**. Pulls red and blue apart toward the edges, like a cheap lens.

- MCP tool: `slate_fx_chromatic_aberration`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Separation at the corners in pixels |

### `fx_rgb_split`

**RGB split**. Slides the red and blue channels apart in one direction.

- MCP tool: `slate_fx_rgb_split`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `distance` | number | no | How far the channels move in pixels |
| `angle` | number | no | Direction in degrees |

### `fx_glitch`

**Glitch**. Tears the picture into bands that jump sideways and split color, changing over time.

- MCP tool: `slate_fx_glitch`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Largest jump in pixels |
| `bands` | number | no | Number of horizontal bands |
| `speed` | number | no | Changes per second |
| `seed` | number | no | Picks a different random pattern |

### `fx_turbulent_displace`

**Turbulent displace**. Pushes pixels around with soft, cloud-like noise that can drift over time.

- MCP tool: `slate_fx_turbulent_displace`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Largest push in pixels |
| `size` | number | no | Size of the swirls in pixels |
| `evolution` | number | no | Shape of the noise, in degrees |
| `speed` | number | no | How fast the noise drifts on its own |

### `fx_transform`

**Transform**. Moves, scales and rotates the picture inside the layer, after other effects.

- MCP tool: `slate_fx_transform`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `position` | text | no | Where the center goes, in percent of width and height |
| `scale` | number | no | Size in percent |
| `rotation` | number | no | Rotation in degrees |

### `fx_fractal_noise`

**Fractal noise**. Fills the layer's shape with soft, cloud-like noise that can drift over time.

- MCP tool: `slate_fx_fractal_noise`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Size of the largest clouds in pixels |
| `detail` | number | no | Layers of finer noise added on top |
| `contrast` | number | no | Contrast in percent |
| `evolution` | number | no | Shape of the noise, in degrees |
| `speed` | number | no | How fast the noise drifts on its own |
| `amount` | number | no | How much of the noise replaces the layer, in percent |

### `fx_stripes`

**Stripes**. Fills the layer's shape with two-color stripes at any angle.

- MCP tool: `slate_fx_stripes`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `first` | text | no | First stripe color |
| `second` | text | no | Second stripe color |
| `width` | number | no | Stripe width in pixels |
| `angle` | number | no | Direction in degrees |

### `fx_dots`

**Dots**. Fills the layer's shape with a regular pattern of round dots.

- MCP tool: `slate_fx_dots`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Dot color |
| `background` | text | no | Color between the dots |
| `spacing` | number | no | Distance between dot centers in pixels |
| `size` | number | no | Dot size in percent of the spacing |

### `fx_cells`

**Cells**. Fills the layer's shape with an organic cell pattern that can move over time.

- MCP tool: `slate_fx_cells`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `inner` | text | no | Color at the cell centers |
| `outer` | text | no | Color at the cell edges |
| `size` | number | no | Cell size in pixels |
| `evolution` | number | no | Shape of the pattern, in degrees |
| `speed` | number | no | How fast the cells move on their own |

### `fx_circle`

**Circle**. Draws a filled circle over the layer, with a soft or hard edge.

- MCP tool: `slate_fx_circle`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Circle color |
| `center` | text | no | Center, in percent of width and height |
| `radius` | number | no | Radius in pixels |
| `feather` | number | no | Edge softness in pixels |
| `amount` | number | no | Opacity in percent |

### `fx_four_color`

**Four-color gradient**. Fills the layer's shape with a blend of four corner colors.

- MCP tool: `slate_fx_four_color`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `top_left` | text | no | Color at the top left |
| `top_right` | text | no | Color at the top right |
| `bottom_left` | text | no | Color at the bottom left |
| `bottom_right` | text | no | Color at the bottom right |

### `fx_zoom_blur`

**Zoom blur**. Streaks the picture toward a point, like zooming during the exposure.

- MCP tool: `slate_fx_zoom_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Point the streaks aim at, in percent of width and height |
| `amount` | number | no | Streak length in percent of the distance to the center |

### `fx_spin_blur`

**Spin blur**. Smears the picture around a point, like a spinning wheel.

- MCP tool: `slate_fx_spin_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Point to spin around, in percent of width and height |
| `angle` | number | no | Sweep in degrees |

### `fx_unsharp_mask`

**Unsharp mask**. Sharpens by boosting the difference from a blurred copy, with a threshold to spare flat areas.

- MCP tool: `slate_fx_unsharp_mask`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |
| `radius` | number | no | Size of the detail to sharpen, in pixels |
| `threshold` | number | no | Smallest difference that gets sharpened, in percent |

### `fx_tilt_shift`

**Tilt shift**. Keeps a horizontal band sharp and blurs above and below it, for a miniature look.

- MCP tool: `slate_fx_tilt_shift`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | number | no | Height of the sharp band, in percent from the top |
| `width` | number | no | Thickness of the sharp band, in percent of the height |
| `blur` | number | no | Blur radius outside the band, in pixels |

### `fx_median`

**Median**. Replaces each pixel with the middle value of its neighbors, which removes specks and keeps edges.

- MCP tool: `slate_fx_median`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius` | number | no | Neighborhood size in pixels |

### `fx_high_pass`

**High pass**. Keeps only fine detail on a gray base, for sharpening with a blend mode.

- MCP tool: `slate_fx_high_pass`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius` | number | no | Size of the detail to keep, in pixels |

### `fx_dither`

**Dither**. Reduces the picture to a few tones using an ordered dot pattern, like old screens and print.

- MCP tool: `slate_fx_dither`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `levels` | number | no | Tones per channel |
| `size` | number | no | Size of one pattern dot in pixels |

### `fx_long_shadow`

**Long shadow**. Casts a long, hard-edged shadow from the layer in one direction.

- MCP tool: `slate_fx_long_shadow`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Shadow color |
| `opacity` | number | no | Strength in percent |
| `angle` | number | no | Direction in degrees |
| `length` | number | no | Shadow length in pixels |

### `fx_inner_shadow`

**Inner shadow**. Shades the inside edge of the layer, as if it were cut out of the surface.

- MCP tool: `slate_fx_inner_shadow`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Shadow color |
| `opacity` | number | no | Strength in percent |
| `angle` | number | no | Direction in degrees |
| `distance` | number | no | Offset in pixels |
| `softness` | number | no | Blur radius in pixels |

### `fx_bevel`

**Bevel**. Lights one side of the layer's edge and shades the other, so it looks raised.

- MCP tool: `slate_fx_bevel`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `depth` | number | no | Width of the beveled edge in pixels |
| `angle` | number | no | Direction the light comes from, in degrees |
| `strength` | number | no | Strength in percent |

### `fx_cartoon`

**Cartoon**. Flattens colors into steps and draws dark lines along the edges.

- MCP tool: `slate_fx_cartoon`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `levels` | number | no | Color steps per channel |
| `edges` | number | no | Line strength in percent |

### `fx_strobe`

**Strobe**. Flashes the layer to a color, or blinks it off, at a steady rate.

- MCP tool: `slate_fx_strobe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `rate` | number | no | Flashes per second |
| `duty` | number | no | Percent of each cycle the layer looks normal |
| `color` | text | no | Flash color |
| `amount` | number | no | Strength of the flash in percent |
| `hide` | number | no | 1 makes the layer transparent instead of flashing a color |

### `fx_roughen_edges`

**Roughen edges**. Eats into the edge of the layer with noise, for torn, worn or organic outlines.

- MCP tool: `slate_fx_roughen_edges`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `border` | number | no | How deep the roughness reaches, in pixels |
| `size` | number | no | Size of the bumps in pixels |
| `evolution` | number | no | Shape of the noise, in degrees |
| `speed` | number | no | How fast the edge moves on its own |

### `fx_lut`

**Apply LUT**. Grades the layer through an imported .cube lookup table. Use lut_apply to pick the table by name.

- MCP tool: `slate_fx_lut`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `source` | number | no | Number of the imported lookup table, from footage_list |
| `amount` | number | no | Strength in percent |

### `fx_curves`

**Curves**. Reshapes tones with a smooth curve through five points, on all channels or one.

- MCP tool: `slate_fx_curves`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `blacks` | number | no | Output for the darkest tones, in percent |
| `shadows` | number | no | Output for tones a quarter of the way up |
| `midtones` | number | no | Output for the middle tones |
| `highlights` | number | no | Output for tones three quarters of the way up |
| `whites` | number | no | Output for the brightest tones |
| `channel` | number | no | 0 for all channels, 1 red, 2 green, 3 blue |

### `fx_point_curves`

**Point curves**. Reshapes tones with free curves: up to four points each on all channels, red, green and blue, joined smoothly without overshoot. Edit them by dragging in the Curves panel.

- MCP tool: `slate_fx_point_curves`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `master_a` | text | no | First two points of the curve for all channels, as input and output percent pairs; an input below 0 leaves a point unused |
| `master_b` | text | no | Third and fourth points of the curve for all channels |
| `red_a` | text | no | First two points of the red curve |
| `red_b` | text | no | Third and fourth points of the red curve |
| `green_a` | text | no | First two points of the green curve |
| `green_b` | text | no | Third and fourth points of the green curve |
| `blue_a` | text | no | First two points of the blue curve |
| `blue_b` | text | no | Third and fourth points of the blue curve |

### `fx_join`

**Join clips**. Blends the clip under it into this one over a span of time: a dissolve, a dip through black or white, a push, slide, wipe, iris, zoom or luma dissolve. transition_join sets it up between two clips.

- MCP tool: `slate_fx_join`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `kind` | number | no | 0 dissolve, 1 dip to black, 2 dip to white, 3 push left, 4 push right, 5 push up, 6 push down, 7 slide, 8 wipe, 9 iris, 10 zoom, 11 luma dissolve |
| `partner` | number | no | Layer number of the outgoing clip |
| `start` | number | no | Time the transition starts, in seconds |
| `length` | number | no | Length of the transition in seconds |
| `softness` | number | no | Edge softness in pixels for wipe and iris, and the blend band in percent for luma |

### `fx_night_vision`

**Night vision**. The green glow of an image intensifier.

- MCP tool: `slate_fx_night_vision`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `gain` | number | no | Brightness boost in percent |
| `amount` | number | no | Strength in percent |

### `fx_cross_process`

**Cross process**. Slide film developed in the wrong chemistry: hard reds, yellow highlights, blue shadows.

- MCP tool: `slate_fx_cross_process`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_teal_orange`

**Teal and orange**. Pushes shadows toward teal and highlights toward orange, the blockbuster grade.

- MCP tool: `slate_fx_teal_orange`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |
| `balance` | number | no | Moves the split toward the shadows or the highlights |

### `fx_duotone`

**Duotone**. Maps dark to one color and light to another.

- MCP tool: `slate_fx_duotone`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `dark` | text | no | Color for the darkest tones |
| `light` | text | no | Color for the brightest tones |
| `amount` | number | no | Strength in percent |

### `fx_film_negative`

**Film negative**. Turns the picture into a color negative, with the orange base of real film stock.

- MCP tool: `slate_fx_film_negative`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `base` | number | no | Strength of the orange base, in percent |

### `fx_infrared`

**Infrared**. Black and white as infrared film sees it: bright leaves, dark skies.

- MCP tool: `slate_fx_infrared`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |
| `warmth` | number | no | Adds a warm tone to the shadows |

### `fx_cyanotype`

**Cyanotype**. The deep blue of an old sun print.

- MCP tool: `slate_fx_cyanotype`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_two_strip`

**Two-strip color**. Early color film that only knew red and blue-green.

- MCP tool: `slate_fx_two_strip`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_pastel`

**Pastel**. Lifts the darks and softens the colors into a chalky, light palette.

- MCP tool: `slate_fx_pastel`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_four_shade`

**Four shades**. Reduces the picture to four steps between two colors, like an old handheld screen.

- MCP tool: `slate_fx_four_shade`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `dark` | text | no | Color of the darkest step |
| `light` | text | no | Color of the lightest step |

### `fx_luma_invert`

**Invert lightness**. Swaps light and dark but keeps every hue, so a white page turns dark without changing its colors.

- MCP tool: `slate_fx_luma_invert`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_zone_saturation`

**Saturation by tone**. Sets how colorful the shadows and the highlights are, separately.

- MCP tool: `slate_fx_zone_saturation`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `shadows` | number | no | Saturation of the dark tones, in percent |
| `highlights` | number | no | Saturation of the bright tones, in percent |

### `fx_dehaze`

**Dehaze**. Removes a veil of haze by taking its color back out of the picture.

- MCP tool: `slate_fx_dehaze`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `haze` | text | no | Color of the haze |
| `amount` | number | no | How much haze to remove, in percent |

### `fx_log_convert`

**Log convert**. Expands flat log footage to normal contrast, or flattens normal footage to log.

- MCP tool: `slate_fx_log_convert`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `flatten` | number | no | 0 expands log footage, 1 flattens to log |

### `fx_tone_map`

**Tone map**. Raises exposure while rolling the highlights off smoothly instead of clipping them.

- MCP tool: `slate_fx_tone_map`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `stops` | number | no | Exposure change in stops |

### `fx_color_blind`

**Color blindness preview**. Shows the picture roughly as someone with a color vision deficiency sees it, to check a design.

- MCP tool: `slate_fx_color_blind`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `kind` | number | no | 0 red-weak, 1 green-weak, 2 blue-weak |
| `amount` | number | no | Strength in percent |

### `fx_corner_pin`

**Corner pin**. Moves the four corners of the picture on their own, to fit it onto a screen or a sign.

- MCP tool: `slate_fx_corner_pin`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `top_left` | text | no | Where the top left corner goes, in percent of width and height |
| `top_right` | text | no | Where the top right corner goes |
| `bottom_left` | text | no | Where the bottom left corner goes |
| `bottom_right` | text | no | Where the bottom right corner goes |

### `fx_basic_3d`

**Basic 3D**. Swings and tilts the picture in depth, like a card turning.

- MCP tool: `slate_fx_basic_3d`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `swivel` | number | no | Turn around the upright axis, in degrees |
| `tilt` | number | no | Turn around the level axis, in degrees |
| `distance` | number | no | How far away the viewer is, in percent; closer is more dramatic |

### `fx_radial_shadow`

**Radial shadow**. A shadow thrown away from a light point, growing the farther it falls.

- MCP tool: `slate_fx_radial_shadow`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `light` | text | no | Where the light is, in percent of width and height |
| `distance` | number | no | How far the shadow is thrown, in percent |
| `color` | text | no | Shadow color |
| `opacity` | number | no | Shadow strength in percent |
| `softness` | number | no | Blur of the shadow in pixels |

### `fx_sphere`

**Sphere**. Wraps the picture around a ball that can spin.

- MCP tool: `slate_fx_sphere`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Center of the ball, in percent of width and height |
| `radius` | number | no | Radius in percent of the height |
| `rotation` | number | no | Spin in degrees |
| `light` | number | no | Shading toward the rim, in percent |

### `fx_cylinder`

**Cylinder**. Wraps the picture around an upright tube that can spin.

- MCP tool: `slate_fx_cylinder`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `width` | number | no | Width of the tube in percent of the frame |
| `rotation` | number | no | Spin in degrees |
| `light` | number | no | Shading toward the sides, in percent |

### `fx_anaglyph`

**3D glasses**. Splits the picture into a red and a cyan view for paper 3D glasses.

- MCP tool: `slate_fx_anaglyph`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `depth` | number | no | Distance between the two views in pixels |

### `fx_reflection`

**Reflection**. Mirrors the picture below a floor line and fades it out, like a glossy table.

- MCP tool: `slate_fx_reflection`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `floor` | number | no | Height of the floor line, in percent from the top |
| `opacity` | number | no | Strength of the mirror image in percent |
| `length` | number | no | How far the mirror image reaches, in percent of the height |

### `fx_extrude`

**Extrude**. Gives flat shapes and text a solid side by stacking darker copies behind them.

- MCP tool: `slate_fx_extrude`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `depth` | number | no | Thickness in pixels |
| `angle` | number | no | Direction the side falls toward, in degrees |
| `shade` | number | no | How much darker the side is, in percent |

### `fx_bilateral_blur`

**Surface blur**. Smooths flat areas and leaves edges sharp, the way skin retouching does.

- MCP tool: `slate_fx_bilateral_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius` | number | no | How far the smoothing reaches, in pixels |
| `tolerance` | number | no | How different a neighbor may be and still be blended in, in percent |

### `fx_lens_blur`

**Lens blur**. Blurs like an out-of-focus lens, with round, bright highlights.

- MCP tool: `slate_fx_lens_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius` | number | no | Size of the blur disc in pixels |
| `highlights` | number | no | How much bright spots bloom into discs, in percent |

### `fx_denoise`

**Remove noise**. Calms grain and speckle while keeping edges.

- MCP tool: `slate_fx_denoise`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_film_grain`

**Film grain**. Grain that sits in the midtones and stays out of pure black and white, like film.

- MCP tool: `slate_fx_film_grain`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |
| `size` | number | no | Size of each grain in pixels |
| `colored` | number | no | 1 gives each color its own grain |
| `moving` | number | no | 1 changes the grain on every frame |

### `fx_lens_flare`

**Lens flare**. A bright light source with a streak and a line of ghosts crossing the frame.

- MCP tool: `slate_fx_lens_flare`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Where the light is, in percent of width and height |
| `brightness` | number | no | Strength in percent |
| `size` | number | no | Size of the flare in percent of the frame |
| `color` | text | no | Tint of the light |

### `fx_texturize`

**Texturize**. Presses a paper or canvas grain into the picture with light from one side.

- MCP tool: `slate_fx_texturize`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Size of the grain in pixels |
| `depth` | number | no | How deep the grain looks, in percent |
| `angle` | number | no | Direction the light comes from, in degrees |

### `fx_oil_paint`

**Oil paint**. Flattens detail into dabs of even color with crisp edges, like thick paint.

- MCP tool: `slate_fx_oil_paint`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius` | number | no | Size of the dabs in pixels |

### `fx_crystallize`

**Crystallize**. Breaks the picture into flat, irregular facets.

- MCP tool: `slate_fx_crystallize`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Size of the facets in pixels |
| `seed` | number | no | Picks a different arrangement |

### `fx_pointillize`

**Pointillize**. Rebuilds the picture from dots of color on paper.

- MCP tool: `slate_fx_pointillize`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Spacing of the dots in pixels |
| `paper` | text | no | Color between the dots |

### `fx_stained_glass`

**Stained glass**. Flat panes of color held in dark leading.

- MCP tool: `slate_fx_stained_glass`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Size of the panes in pixels |
| `border` | number | no | Thickness of the leading in pixels |
| `lead` | text | no | Color of the leading |

### `fx_sketch`

**Sketch**. Draws the outlines of the picture in ink on paper.

- MCP tool: `slate_fx_sketch`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `strength` | number | no | How readily a line is drawn, in percent |
| `paper` | text | no | Paper color |
| `ink` | text | no | Ink color |

### `fx_displacement_map`

**Displace by brightness**. Pushes each pixel sideways and up or down by how bright it is.

- MCP tool: `slate_fx_displacement_map`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `across` | number | no | Furthest push left or right in pixels |
| `down` | number | no | Furthest push up or down in pixels |

### `fx_glass`

**Glass**. Bends the picture as if seen through glass shaped by its own light and dark.

- MCP tool: `slate_fx_glass`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength of the bending |
| `softness` | number | no | Smooths the glass surface, in pixels |

### `fx_light_rays`

**Light rays**. Streams light outward from the bright parts of the picture, away from a point.

- MCP tool: `slate_fx_light_rays`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Where the rays come from, in percent of width and height |
| `length` | number | no | How far the rays reach, in percent |
| `threshold` | number | no | Only parts brighter than this throw rays, in percent |
| `strength` | number | no | Brightness of the rays in percent |

### `fx_light_sweep`

**Light sweep**. A band of light that can be animated across a logo or title.

- MCP tool: `slate_fx_light_sweep`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `position` | number | no | Where the band is, from one side of the frame to the other, in percent |
| `angle` | number | no | Lean of the band in degrees |
| `width` | number | no | Width of the band in percent of the frame |
| `strength` | number | no | Brightness in percent |
| `color` | text | no | Color of the light |

### `fx_equalizer`

**Equalizer**. Three bands: turn the lows, a chosen middle frequency and the highs up or down.

- MCP tool: `slate_fx_equalizer`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `low` | number | no | Gain below 200 hertz, in decibels |
| `mid` | number | no | Gain around the middle frequency, in decibels |
| `mid_frequency` | number | no | Center of the middle band, in hertz |
| `high` | number | no | Gain above 5000 hertz, in decibels |

### `fx_noise_gate`

**Noise gate**. Shuts the sound off whenever it drops below a level, to hide hiss between words.

- MCP tool: `slate_fx_noise_gate`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `threshold` | number | no | Level below which the gate closes, in decibels |
| `release` | number | no | How slowly the gate closes, in milliseconds |

### `fx_limiter`

**Limiter**. Stops peaks from ever going above a ceiling, so nothing clips.

- MCP tool: `slate_fx_limiter`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `ceiling` | number | no | Highest level let through, in decibels |
| `release` | number | no | How fast the level recovers, in milliseconds |

### `fx_chorus`

**Chorus**. Doubles the sound with a copy that drifts in pitch, for a wide, shimmering feel.

- MCP tool: `slate_fx_chorus`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `rate` | number | no | Speed of the drift, in cycles per second |
| `depth` | number | no | Size of the drift, in milliseconds |
| `mix` | number | no | Strength in percent |

### `fx_flanger`

**Flanger**. A sweeping, jet-like whoosh made by a very short moving delay.

- MCP tool: `slate_fx_flanger`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `rate` | number | no | Speed of the sweep, in cycles per second |
| `depth` | number | no | Size of the sweep, in milliseconds |
| `feedback` | number | no | How strongly it resonates, in percent |
| `mix` | number | no | Strength in percent |

### `fx_phaser`

**Phaser**. A slow swirl of notches moving through the sound.

- MCP tool: `slate_fx_phaser`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `rate` | number | no | Speed of the swirl, in cycles per second |
| `depth` | number | no | How far the notches travel, in percent |
| `mix` | number | no | Strength in percent |

### `fx_bit_crusher`

**Bit crusher**. Cuts the detail of the sound for a crunchy, old-game feel.

- MCP tool: `slate_fx_bit_crusher`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `bits` | number | no | Bits kept per sample |
| `hold` | number | no | Samples each value is held for |

### `fx_pitch_shift`

**Pitch shift**. Raises or lowers the pitch without changing how long the sound lasts.

- MCP tool: `slate_fx_pitch_shift`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `semitones` | number | no | How far to move the pitch; 12 is one octave |

### `fx_telephone`

**Telephone**. Thins the sound to the narrow, slightly gritty band of a phone line.

- MCP tool: `slate_fx_telephone`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_bass_boost`

**Bass boost**. Lifts or trims everything below a frequency.

- MCP tool: `slate_fx_bass_boost`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `gain` | number | no | Change in decibels |
| `frequency` | number | no | Frequency below which it works, in hertz |

### `fx_auto_pan`

**Auto pan**. Swings the sound from one speaker to the other and back.

- MCP tool: `slate_fx_auto_pan`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `rate` | number | no | Swings per second |
| `depth` | number | no | How far it swings, in percent |

### `fx_ring_modulator`

**Ring modulator**. Multiplies the sound by a tone for a metallic, robot-like voice.

- MCP tool: `slate_fx_ring_modulator`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `frequency` | number | no | Pitch of the tone, in hertz |
| `mix` | number | no | Strength in percent |

### `fx_vibrato`

**Vibrato**. Wobbles the pitch up and down.

- MCP tool: `slate_fx_vibrato`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `rate` | number | no | Wobbles per second |
| `depth` | number | no | Size of the wobble, in milliseconds |

### `fx_diamond_wipe`

**Diamond wipe**. Closes a diamond in on a point until the layer is gone.

- MCP tool: `slate_fx_diamond_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far the diamond has closed, in percent |
| `center` | text | no | Center of the diamond, in percent |
| `feather` | number | no | Soft edge in pixels |

### `fx_random_bars`

**Random bars**. Removes the layer in upright bars, in no particular order.

- MCP tool: `slate_fx_random_bars`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How much is wiped away, in percent |
| `width` | number | no | Bar width in pixels |
| `seed` | number | no | Picks a different order |

### `fx_wave_wipe`

**Wave wipe**. Wipes the layer away along a wavy edge.

- MCP tool: `slate_fx_wave_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How much is wiped away, in percent |
| `waves` | number | no | Number of waves along the edge |
| `height` | number | no | Height of the waves, in percent of the width |

### `fx_spiral_wipe`

**Spiral wipe**. Unwinds the layer from the center outward in a spiral.

- MCP tool: `slate_fx_spiral_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How much is wiped away, in percent |
| `turns` | number | no | Number of turns in the spiral |

### `fx_pixel_wipe`

**Pixelate out**. Breaks the layer into bigger and bigger blocks as it fades away.

- MCP tool: `slate_fx_pixel_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far it has gone, in percent |
| `size` | number | no | Largest block size in pixels |

### `fx_blur_wipe`

**Blur out**. Melts the layer into a blur as it fades away.

- MCP tool: `slate_fx_blur_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far it has gone, in percent |
| `radius` | number | no | Largest blur in pixels |

### `fx_zoom_wipe`

**Zoom out of view**. Rushes the layer toward the viewer as it fades away.

- MCP tool: `slate_fx_zoom_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far it has gone, in percent |
| `amount` | number | no | How much it grows by the end, in percent |

### `fx_shrink_away`

**Shrink away**. Shrinks the layer into a point until nothing is left.

- MCP tool: `slate_fx_shrink_away`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far it has shrunk, in percent |
| `center` | text | no | Point it shrinks into, in percent |

### `fx_card_wipe`

**Card wipe**. Cuts the layer into cards that turn edge-on and vanish, sweeping across the frame.

- MCP tool: `slate_fx_card_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far the cards have turned, in percent |
| `columns` | number | no | Cards across |
| `rows` | number | no | Cards down |

### `fx_page_turn`

**Page turn**. Folds the layer back from the right like a page being turned.

- MCP tool: `slate_fx_page_turn`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far the page has turned, in percent |
| `back` | number | no | How pale the back of the page is, in percent |

### `fx_refine_matte`

**Refine matte**. Snaps a rough matte, such as one from the roto brush or a key, to the real edges in the picture, keeping fine detail and soft edges.

- MCP tool: `slate_fx_refine_matte`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius` | number | no | How far the edge may move to meet the picture, in pixels |
| `smoothness` | number | no | Higher follows the picture's edges less closely and softens more |
| `choke` | number | no | Shrinks the matte (above 0) or grows it (below 0), in percent |

### `fx_screen_key`

**Screen key**. Removes a green or blue screen by how much it stands out from the other colors, and takes the spill out of what is left.

- MCP tool: `slate_fx_screen_key`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `screen` | text | no | Color of the screen |
| `gain` | number | no | How readily the screen turns clear, in percent |
| `balance` | number | no | Which of the other two colors the screen is compared with more, in percent |
| `clip_black` | number | no | Matte values below this become fully clear, in percent |
| `clip_white` | number | no | Matte values above this become fully solid, in percent |
| `despill` | number | no | How much screen color is taken out of the subject, in percent |

### `fx_soften_matte`

**Soften matte**. Blurs only the transparency edge of a layer and leaves its colors sharp.

- MCP tool: `slate_fx_soften_matte`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius` | number | no | Softness in pixels |

### `fx_edge_tint`

**Edge tint**. Tints the rim of a keyed subject toward the color of its new background, so it sits in the scene.

- MCP tool: `slate_fx_edge_tint`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Color the rim takes on |
| `width` | number | no | Width of the rim in pixels |
| `amount` | number | no | Strength in percent |

### `fx_time_echo`

**Echo**. Lays earlier or later frames of the layer over the current one, each fainter than the last, for trails and smears.

- MCP tool: `slate_fx_time_echo`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `echo_time` | number | no | Seconds between echoes; below zero looks back in time |
| `echoes` | number | no | How many echoes |
| `starting_intensity` | number | no | Strength of the current frame, in percent |
| `decay` | number | no | Each echo's strength against the one before, in percent |
| `operator` | number | no | 0 add, 1 maximum, 2 minimum, 3 screen, 4 composite in back, 5 composite in front, 6 blend |

### `fx_posterize_time`

**Posterize time**. Holds each frame for a while so the layer moves at a lower frame rate.

- MCP tool: `slate_fx_posterize_time`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `frame_rate` | number | no | Frames per second the layer updates at |

### `fx_time_difference`

**Time difference**. Shows how the layer differs from itself a moment earlier or later, to find motion or line up clips.

- MCP tool: `slate_fx_time_difference`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `offset` | number | no | Seconds to the frame compared against |
| `contrast` | number | no | Strength of the difference, in percent |
| `absolute` | number | no | 1 shows the size of the change, 0 shows it around middle gray |

### `fx_time_displacement`

**Time displacement**. Takes each pixel from a different moment by its brightness: white looks ahead, black looks back, middle gray and clear areas stay.

- MCP tool: `slate_fx_time_displacement`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `max_shift` | number | no | Largest shift in seconds |
| `slices` | number | no | How many separate moments the brightness is split into |

### `fx_particles`

**Particle world**. Sprays glowing particles from a point; they fly out, fall under gravity, shrink and fade over their life.

- MCP tool: `slate_fx_particles`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `producer` | text | no | Where particles are born, in percent of width and height |
| `birth_rate` | number | no | Particles born each second |
| `longevity` | number | no | How long each particle lives, in seconds |
| `velocity` | number | no | Top launch speed in pixels a second |
| `gravity` | number | no | Pull downward in pixels a second squared; below zero floats up |
| `size` | number | no | Radius at birth in pixels |
| `color` | text | no | Particle color |
| `seed` | number | no | Picks a different spray |

### `fx_star_burst`

**Star burst**. Streams stars out from a center as if flying through space.

- MCP tool: `slate_fx_star_burst`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Where the stars come from, in percent of width and height |
| `amount` | number | no | Number of stars |
| `speed` | number | no | Trips from far to near each second |
| `size` | number | no | Radius of the nearest stars in pixels |
| `color` | text | no | Star color |
| `seed` | number | no | Picks different stars |

### `fx_shatter`

**Shatter**. Breaks the layer into square pieces that blow away from a point, spin and fall.

- MCP tool: `slate_fx_shatter`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `pieces` | number | no | Pieces across the frame |
| `center` | text | no | Where the blast comes from, in percent of width and height |
| `start` | number | no | When the layer breaks, in seconds |
| `force` | number | no | Blast speed in pixels a second |
| `gravity` | number | no | Pull downward in pixels a second squared |
| `spin` | number | no | Most spin in degrees a second |
| `seed` | number | no | Picks a different break |

### `fx_drizzle`

**Drizzle**. Rings of ripples spread across the layer as if rain were landing on water.

- MCP tool: `slate_fx_drizzle`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `drops` | number | no | Drops landing each second |
| `longevity` | number | no | How long a ripple lasts, in seconds |
| `ripple_speed` | number | no | How fast the rings spread, in pixels a second |
| `displacement` | number | no | How far the rings bend the picture, in pixels |
| `ripple_width` | number | no | Width of each ring in pixels |
| `seed` | number | no | Picks different drops |

### `fx_caustics`

**Caustics**. Plays the shifting net of light seen on the floor of a pool over the layer.

- MCP tool: `slate_fx_caustics`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `scale` | number | no | Size of the light cells in pixels |
| `speed` | number | no | How fast the pattern changes |
| `sharpness` | number | no | How thin the light lines are |
| `brightness` | number | no | Strength of the light in percent |
| `color` | text | no | Light color |
| `seed` | number | no | Picks a different pattern |

### `fx_ball_action`

**Ball action**. Rebuilds the layer from a grid of colored balls that can twist and scatter.

- MCP tool: `slate_fx_ball_action`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `spacing` | number | no | Distance between balls in pixels |
| `size` | number | no | Ball size against the spacing, in percent |
| `scatter` | number | no | How far the balls fly apart, in pixels |
| `twist` | number | no | Turn of the outer balls around the center, in degrees |
| `seed` | number | no | Picks a different scatter |

### `fx_match_grain`

**Match grain**. Measures the grain of another layer, its strength per color and its size, and adds just enough matching grain to this layer so the two sit together.

- MCP tool: `slate_fx_match_grain`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `reference_layer` | number | no | Id of the layer whose grain to match, as layer_list reports it |
| `amount` | number | no | How much of the measured grain to add, in percent |
| `moving` | number | no | 1 changes the grain on every frame |

### `fx_environment`

**Environment map**. Reflects another layer on the picture as if it were a shiny surface around the viewer, bent by the picture's own light and dark.

- MCP tool: `slate_fx_environment`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `environment_layer` | number | no | Id of the layer to reflect, as layer_list reports it |
| `strength` | number | no | How much of the reflection shows, in percent |
| `bump` | number | no | How much the picture's light and dark bend the reflection |
| `rotation` | number | no | Turns the surroundings around the viewer, in degrees |

### `fx_layer_displace`

**Displace by layer**. Pushes the layer's pixels by the brightness of another layer: bright moves one way, dark the other, middle gray stays.

- MCP tool: `slate_fx_layer_displace`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `map_layer` | number | no | Id of the layer whose brightness drives the push, as layer_list reports it, so it holds when layers are reordered; 0 uses this layer itself |
| `horizontal` | number | no | Largest push sideways in pixels |
| `vertical` | number | no | Largest push up and down in pixels |
| `wrap` | number | no | 1 wraps pixels pushed off one edge around to the other |

### `fx_mesh_warp`

**Mesh warp**. Bends the picture with eight handles on its corners and edge middles, each moved by an offset, for smooth bulges, leans and sways.

- MCP tool: `slate_fx_mesh_warp`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `top_left` | text | no | Offset of the top left corner in pixels |
| `top` | text | no | Offset of the middle of the top edge in pixels |
| `top_right` | text | no | Offset of the top right corner in pixels |
| `right` | text | no | Offset of the middle of the right edge in pixels |
| `bottom_right` | text | no | Offset of the bottom right corner in pixels |
| `bottom` | text | no | Offset of the middle of the bottom edge in pixels |
| `bottom_left` | text | no | Offset of the bottom left corner in pixels |
| `left` | text | no | Offset of the middle of the left edge in pixels |

### `fx_stroke`

**Stroke**. Draws a line along one of the layer's masks, from a start to an end point that can be animated to write the line on.

- MCP tool: `slate_fx_stroke`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `mask` | number | no | Which mask to follow, counting from 1 |
| `color` | text | no | Line color |
| `width` | number | no | Line width in pixels |
| `start` | number | no | Where the line begins along the mask, in percent |
| `end` | number | no | Where the line ends along the mask, in percent |
| `opacity` | number | no | Strength in percent |
| `alone` | number | no | 1 draws the line on a clear layer instead of over the picture |

### `fx_audio_spectrum`

**Audio spectrum**. Draws the composition's sound as bars along a line, one per frequency band, rising with how loud that band is right now.

- MCP tool: `slate_fx_audio_spectrum`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `start` | text | no | Where the line of bars starts, in percent of width and height |
| `end` | text | no | Where it ends, in percent of width and height |
| `bands` | number | no | Number of bars |
| `height` | number | no | Height of a full-volume bar in pixels |
| `color` | text | no | Bar color |
| `thickness` | number | no | Bar width against its share of the line, in percent |
| `top_frequency` | number | no | Highest frequency shown, in hertz |

### `fx_compound_blur`

**Compound blur**. Blurs the layer more where another layer is brighter, for depth-of-field and heat-haze looks driven by a map.

- MCP tool: `slate_fx_compound_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `blur_layer` | number | no | Id of the layer whose brightness sets the blur, as layer_list reports it |
| `maximum` | number | no | Blur where the map is white, in pixels |
| `invert` | number | no | 1 blurs more where the map is dark |

### `fx_smart_blur`

**Smart blur**. Smooths areas of similar color while keeping the edges between them sharp.

- MCP tool: `slate_fx_smart_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius` | number | no | How far to look for similar pixels |
| `threshold` | number | no | How different a pixel may be and still be blended, in percent |

### `fx_color_emboss`

**Color emboss**. Raises the picture's edges like an emboss while keeping its colors.

- MCP tool: `slate_fx_color_emboss`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `direction` | number | no | Direction of the light in degrees |
| `relief` | number | no | Height of the relief in pixels |
| `contrast` | number | no | Strength in percent |

### `fx_brush_strokes`

**Brush strokes**. Smears the picture along short strokes that wander in direction, like a painting.

- MCP tool: `slate_fx_brush_strokes`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `angle` | number | no | Main stroke direction in degrees |
| `length` | number | no | Stroke length in pixels |
| `randomness` | number | no | How much the direction wanders, in percent |
| `patch` | number | no | Size of the areas that share a direction, in pixels |
| `seed` | number | no | Picks different strokes |

### `fx_motion_tile`

**Motion tile**. Repeats the picture as tiles around itself, optionally mirrored and offset by row, to fill the frame.

- MCP tool: `slate_fx_motion_tile`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `tile_width` | number | no | Width of one tile in percent of the frame |
| `tile_height` | number | no | Height of one tile in percent of the frame |
| `mirror` | number | no | 1 mirrors every other tile so the edges meet |
| `phase` | number | no | How far each row is shifted, in percent of a tile |

### `fx_camera_shake`

**Camera shake**. Jolts the picture around as if the camera were hand-held or hit.

- MCP tool: `slate_fx_camera_shake`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Furthest jolt in pixels |
| `speed` | number | no | Jolts per second |
| `seed` | number | no | Picks a different shake |

### `fx_jitter_rows`

**Row jitter**. Knocks thin rows of the picture sideways, like a bad video signal.

- MCP tool: `slate_fx_jitter_rows`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Furthest a row moves, in pixels |
| `height` | number | no | Height of each row in pixels |
| `speed` | number | no | Changes per second; 0 holds still |

### `fx_pixel_stretch`

**Pixel stretch**. Smears one column of the picture out to the edge of the frame.

- MCP tool: `slate_fx_pixel_stretch`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `line` | number | no | Where the smear starts, in percent of the width |
| `right` | number | no | 1 smears to the right, 0 to the left |

### `fx_mirror_tile`

**Mirror tile**. Repeats the picture in every direction, flipping each copy so the edges always meet.

- MCP tool: `slate_fx_mirror_tile`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `scale` | number | no | Size of each copy in percent |
| `offset` | text | no | Slides the pattern, in percent of the frame |

### `fx_squeeze`

**Squeeze**. Stretches or squashes the picture across and down by different amounts.

- MCP tool: `slate_fx_squeeze`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `across` | number | no | Width in percent |
| `down` | number | no | Height in percent |

### `fx_hue_range_shift`

**Shift one color**. Turns one family of colors into another and leaves the rest alone.

- MCP tool: `slate_fx_hue_range_shift`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `from` | text | no | A color from the family to change |
| `range` | number | no | How wide the family is, in degrees of hue |
| `shift` | number | no | How far to turn it, in degrees of hue |

### `fx_channel_swap`

**Swap channels**. Reorders red, green and blue.

- MCP tool: `slate_fx_channel_swap`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `order` | number | no | 0 RGB, 1 RBG, 2 GRB, 3 GBR, 4 BRG, 5 BGR |

### `fx_shadow_tint`

**Tint shadows**. Washes a color into the dark parts of the picture only.

- MCP tool: `slate_fx_shadow_tint`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Color for the shadows |
| `amount` | number | no | Strength in percent |
| `range` | number | no | How bright a tone still counts as shadow, in percent |

### `fx_hatch`

**Cross-hatch**. Shades the picture with crossing pen lines, denser where it is darker.

- MCP tool: `slate_fx_hatch`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `spacing` | number | no | Distance between lines in pixels |
| `paper` | text | no | Paper color |
| `ink` | text | no | Ink color |

### `fx_line_screen`

**Line screen**. Redraws the picture as level lines that swell where it is darker, like an engraving.

- MCP tool: `slate_fx_line_screen`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `spacing` | number | no | Distance between lines in pixels |
| `paper` | text | no | Paper color |
| `ink` | text | no | Ink color |

### `fx_neon_edges`

**Neon edges**. Keeps only the outlines and lights them up like neon tubing.

- MCP tool: `slate_fx_neon_edges`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Color of the light |
| `strength` | number | no | How readily an edge lights up, in percent |
| `glow` | number | no | Size of the glow in pixels |

### `fx_tiles_shuffle`

**Shifted tiles**. Cuts the picture into squares and nudges each one out of place.

- MCP tool: `slate_fx_tiles_shuffle`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Tile size in pixels |
| `amount` | number | no | Furthest a tile moves, in pixels |
| `seed` | number | no | Picks a different arrangement |

### `fx_rain`

**Rain**. Falling streaks of rain over the picture.

- MCP tool: `slate_fx_rain`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | How heavy the rain is, in percent |
| `length` | number | no | Length of the streaks in pixels |
| `slant` | number | no | How far the rain leans, in percent |
| `speed` | number | no | Fall speed in pixels per second |

### `fx_snow`

**Snow**. Drifting snowflakes at three depths over the picture.

- MCP tool: `slate_fx_snow`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | How heavy the snow is, in percent |
| `size` | number | no | Size of the nearest flakes in pixels |
| `speed` | number | no | Fall speed in pixels per second |

### `fx_bokeh`

**Bokeh lights**. Soft discs of light scattered over the picture, like out-of-focus lamps.

- MCP tool: `slate_fx_bokeh`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `count` | number | no | Number of lights |
| `size` | number | no | Size of a typical light in pixels |
| `brightness` | number | no | Brightness in percent |
| `color` | text | no | Color of the lights |
| `seed` | number | no | Picks a different arrangement |

### `fx_speed_lines`

**Speed lines**. Comic-style lines rushing in toward a point, leaving the middle clear.

- MCP tool: `slate_fx_speed_lines`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Point the lines aim at, in percent |
| `count` | number | no | Number of lines around the frame |
| `clear` | number | no | Size of the clear middle, in percent |
| `color` | text | no | Line color |
| `speed` | number | no | Changes per second; 0 holds still |

### `fx_floor_grid`

**Floor grid**. A glowing grid floor running off to a horizon, the retro computer look.

- MCP tool: `slate_fx_floor_grid`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `horizon` | number | no | Height of the horizon, in percent from the top |
| `size` | number | no | Size of the grid squares |
| `speed` | number | no | How fast the floor rolls toward the viewer |
| `color` | text | no | Line color |

### `fx_frame`

**Frame**. A plain border drawn inside the edge of the frame.

- MCP tool: `slate_fx_frame`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `thickness` | number | no | Thickness in pixels |
| `inset` | number | no | Distance in from the edge, in pixels |
| `color` | text | no | Border color |

### `fx_confetti`

**Confetti**. Paper confetti tumbling down over the picture.

- MCP tool: `slate_fx_confetti`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `count` | number | no | Number of pieces |
| `size` | number | no | Size of a piece in pixels |
| `speed` | number | no | Fall speed in pixels per second |
| `seed` | number | no | Picks a different scatter |

### `fx_weave`

**Weave**. Gives the picture the over-and-under texture of woven cloth.

- MCP tool: `slate_fx_weave`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Width of a thread in pixels |
| `depth` | number | no | How deep the weave looks, in percent |

### `fx_hexagons`

**Hexagons**. A honeycomb of outlined hexagons.

- MCP tool: `slate_fx_hexagons`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Width of a cell in pixels |
| `thickness` | number | no | Line thickness in pixels |
| `color` | text | no | Line color |

### `fx_triangles`

**Triangles**. A field of triangles in two colors.

- MCP tool: `slate_fx_triangles`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Size of a square of two triangles, in pixels |
| `first` | text | no | First color |
| `second` | text | no | Second color |

### `fx_waves`

**Wave bands**. Rippling bands of color that can drift sideways.

- MCP tool: `slate_fx_waves`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Width of a band in pixels |
| `height` | number | no | Height of the ripple in pixels |
| `speed` | number | no | Drift in pixels per second |
| `color` | text | no | Band color |

### `fx_zigzag`

**Zigzag**. Chevron stripes across the frame.

- MCP tool: `slate_fx_zigzag`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Size of a chevron in pixels |
| `color` | text | no | Stripe color |

### `fx_nested_squares`

**Nested squares**. Square rings spreading out from the middle.

- MCP tool: `slate_fx_nested_squares`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Width of a ring in pixels |
| `speed` | number | no | How fast the rings grow, in pixels per second |
| `color` | text | no | Ring color |

### `fx_gradient_bars`

**Stepped bars**. Upright bars stepping from one color to another.

- MCP tool: `slate_fx_gradient_bars`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `count` | number | no | Number of bars |
| `first` | text | no | Color of the first bar |
| `second` | text | no | Color of the last bar |

### `fx_noise_bars`

**Flicker bars**. Darkens random upright bars, like an old projector.

- MCP tool: `slate_fx_noise_bars`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `width` | number | no | Bar width in pixels |
| `amount` | number | no | How dark a bar can get, in percent |
| `speed` | number | no | Changes per second; 0 holds still |

### `fx_scan_sweep`

**Scan sweep**. A bright band that travels down the picture again and again.

- MCP tool: `slate_fx_scan_sweep`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `height` | number | no | Height of the band in percent of the frame |
| `speed` | number | no | Sweeps per second, in hundredths |
| `strength` | number | no | Brightness in percent |

### `fx_spotlights`

**Spotlights**. Darkens the picture except under roaming pools of light.

- MCP tool: `slate_fx_spotlights`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `count` | number | no | Number of lights |
| `size` | number | no | Size of each pool in percent of the height |
| `darkness` | number | no | How dark the rest gets, in percent |
| `speed` | number | no | How fast the lights roam |

### `fx_bubbles`

**Bubbles**. Outlined bubbles rising through the picture.

- MCP tool: `slate_fx_bubbles`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `count` | number | no | Number of bubbles |
| `size` | number | no | Size of a typical bubble in pixels |
| `speed` | number | no | Rise speed in pixels per second |
| `color` | text | no | Bubble color |

### `fx_meter_bars`

**Meter bars**. A row of bars bouncing like a sound meter.

- MCP tool: `slate_fx_meter_bars`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `count` | number | no | Number of bars |
| `speed` | number | no | How fast they bounce |
| `color` | text | no | Bar color |

### `fx_dot_wave`

**Dot wave**. A grid of dots that swell and shrink in a passing wave.

- MCP tool: `slate_fx_dot_wave`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Spacing of the dots in pixels |
| `speed` | number | no | How fast the wave passes |
| `color` | text | no | Dot color |

### `fx_plus_grid`

**Plus grid**. A grid of small plus signs, a common design backdrop.

- MCP tool: `slate_fx_plus_grid`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Spacing in pixels |
| `arm` | number | no | Length of each arm, in percent of the spacing |
| `thickness` | number | no | Line thickness in pixels |
| `color` | text | no | Color of the signs |

### `fx_pinch`

**Pinch**. Pulls the picture in toward a point, or pushes it out.

- MCP tool: `slate_fx_pinch`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Center of the pinch, in percent |
| `radius` | number | no | Size of the area, in percent of the height |
| `amount` | number | no | Positive pinches in, negative pushes out |

### `fx_rotate_tiles`

**Turned tiles**. Cuts the picture into squares and turns each one in place.

- MCP tool: `slate_fx_rotate_tiles`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Tile size in pixels |
| `angle` | number | no | How far each tile turns, in degrees |

### `fx_slices`

**Slices**. Cuts the picture into level strips and slides alternate ones opposite ways.

- MCP tool: `slate_fx_slices`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `height` | number | no | Strip height in pixels |
| `amount` | number | no | How far the strips slide, in pixels |

### `fx_wobble`

**Wobble**. Sways the picture side to side in a rolling wave, like heat haze or a flag.

- MCP tool: `slate_fx_wobble`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Furthest sway in pixels |
| `size` | number | no | Length of one wave in pixels |
| `speed` | number | no | How fast the wave rolls |

### `fx_gradient_overlay`

**Gradient overlay**. Washes a two-color gradient over the picture.

- MCP tool: `slate_fx_gradient_overlay`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `first` | text | no | Color at the start |
| `second` | text | no | Color at the end |
| `amount` | number | no | Strength in percent |
| `angle` | number | no | Direction of the gradient in degrees |

### `fx_flash`

**Flash**. Fades the picture toward a flat color; keyframe it for a flash or a dip.

- MCP tool: `slate_fx_flash`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | How far toward the color, in percent |
| `color` | text | no | Color of the flash |

### `fx_show_channel`

**Show channel**. Shows one channel of the picture as gray, to inspect it.

- MCP tool: `slate_fx_show_channel`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `channel` | number | no | 0 red, 1 green, 2 blue, 3 alpha |

### `fx_level_bands`

**Contour lines**. Draws a line wherever the brightness crosses a step, like a height map.

- MCP tool: `slate_fx_level_bands`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `steps` | number | no | Number of brightness steps |
| `color` | text | no | Line color |

### `fx_led_dots`

**LED wall**. Rebuilds the picture from round lamps on black, like a stadium screen.

- MCP tool: `slate_fx_led_dots`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Spacing of the lamps in pixels |
| `fill` | number | no | Size of each lamp, in percent of the spacing |

### `fx_block_shimmer`

**Block shimmer**. Makes random blocks of the picture lighter and darker, changing over time.

- MCP tool: `slate_fx_block_shimmer`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Block size in pixels |
| `amount` | number | no | Strength in percent |
| `speed` | number | no | Changes per second; 0 holds still |

### `fx_shift_channels`

**Shift channels**. Fills each of red, green and blue from another channel, the brightness or the transparency.

- MCP tool: `slate_fx_shift_channels`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `red_from` | number | no | Source for red: 0 red, 1 green, 2 blue, 3 brightness, 4 alpha |
| `green_from` | number | no | Source for green, numbered the same way |
| `blue_from` | number | no | Source for blue, numbered the same way |

### `fx_minimax`

**Minimax**. Grows the bright or the dark parts of the picture outward, which thickens or thins shapes.

- MCP tool: `slate_fx_minimax`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius` | number | no | How far to grow, in pixels |
| `grow_bright` | number | no | 1 spreads bright and solid areas, 0 spreads dark and clear ones |

### `fx_alpha_from_luma`

**Alpha from brightness**. Makes the layer more transparent where it is darker, or the other way around.

- MCP tool: `slate_fx_alpha_from_luma`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `invert` | number | no | 1 makes bright areas transparent instead |

### `fx_channel_blur`

**Channel blur**. Blurs red, green and blue by different amounts for soft color fringes.

- MCP tool: `slate_fx_channel_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `red` | number | no | Blur radius for red, in pixels |
| `green` | number | no | Blur radius for green, in pixels |
| `blue` | number | no | Blur radius for blue, in pixels |

### `fx_solid_composite`

**Solid composite**. Puts a flat color behind the layer wherever it is transparent.

- MCP tool: `slate_fx_solid_composite`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Color behind the layer |
| `opacity` | number | no | How solid the color is, in percent |

### `fx_hue_key`

**Hue key**. Removes one band of the color wheel, whatever its brightness, and leaves grays alone.

- MCP tool: `slate_fx_hue_key`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `hue` | number | no | Center of the band in degrees; 120 is green, 240 blue |
| `width` | number | no | Half-width of the band in degrees |
| `softness` | number | no | Soft edge in degrees |

### `fx_extract`

**Extract**. Keeps only a range of brightness and makes everything darker or brighter transparent.

- MCP tool: `slate_fx_extract`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `black` | number | no | Darkest level kept, in percent |
| `white` | number | no | Brightest level kept, in percent |
| `softness` | number | no | Soft edge in percent |

### `fx_hue_cycle`

**Hue cycle**. Paints the picture with the color wheel by brightness, and can spin it over time.

- MCP tool: `slate_fx_hue_cycle`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `cycles` | number | no | Trips around the color wheel from black to white |
| `phase` | number | no | Starting angle in degrees |
| `speed` | number | no | Turns per second |
| `amount` | number | no | Strength in percent |

### `fx_thermal`

**Thermal**. Maps brightness to a heat-camera palette from deep blue through red to white.

- MCP tool: `slate_fx_thermal`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |

### `fx_photo_filter`

**Photo filter**. Tints the picture like a colored lens filter while keeping its brightness.

- MCP tool: `slate_fx_photo_filter`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Filter color |
| `density` | number | no | Strength in percent |

### `fx_white_balance`

**White balance**. Removes a color cast by making the color you give come out neutral gray.

- MCP tool: `slate_fx_white_balance`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `neutral` | text | no | A color in the picture that should be gray or white |

### `fx_split_tone`

**Split tone**. Tints the shadows one color and the highlights another.

- MCP tool: `slate_fx_split_tone`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `shadows` | text | no | Tint for dark areas |
| `highlights` | text | no | Tint for bright areas |
| `amount` | number | no | Strength in percent |
| `balance` | number | no | Shifts the split toward shadows or highlights |

### `fx_luma_contrast`

**Luma contrast**. Changes contrast in brightness only, so colors keep their hue.

- MCP tool: `slate_fx_luma_contrast`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `contrast` | number | no | Flatter or punchier, -100 to 100 |

### `fx_clamp_levels`

**Broadcast limits**. Clips every channel to a safe range so nothing is darker or brighter than allowed.

- MCP tool: `slate_fx_clamp_levels`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `low` | number | no | Darkest level allowed, in percent |
| `high` | number | no | Brightest level allowed, in percent |

### `fx_gamma_channels`

**Channel gamma**. Bends the midtones of red, green and blue separately.

- MCP tool: `slate_fx_gamma_channels`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `red` | number | no | Gamma for red; above 1 brightens |
| `green` | number | no | Gamma for green |
| `blue` | number | no | Gamma for blue |

### `fx_gain_channels`

**Channel gain**. Scales red, green and blue separately and adds a lift to all three.

- MCP tool: `slate_fx_gain_channels`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `red` | number | no | Red in percent |
| `green` | number | no | Green in percent |
| `blue` | number | no | Blue in percent |
| `lift` | number | no | Added to every channel, in percent |

### `fx_threshold_color`

**Two-color threshold**. Turns the picture into two flat colors split at a brightness level.

- MCP tool: `slate_fx_threshold_color`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `dark` | text | no | Color for dark areas |
| `light` | text | no | Color for bright areas |
| `level` | number | no | Brightness that splits the two, in percent |
| `softness` | number | no | Soft edge in percent |

### `fx_vhs`

**VHS**. Old videotape: color that bleeds sideways, lines that wobble and rolling static.

- MCP tool: `slate_fx_vhs`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `bleed` | number | no | How far red and blue smear apart, in pixels |
| `wobble` | number | no | How far lines slip sideways, in pixels |
| `static` | number | no | Strength of the line noise in percent |

### `fx_crt`

**CRT screen**. An old glass monitor: curved picture, dark scanlines and shaded corners.

- MCP tool: `slate_fx_crt`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `curve` | number | no | How much the glass bulges |
| `lines` | number | no | Scanline strength in percent |
| `corners` | number | no | Corner shading in percent |

### `fx_light_leak`

**Light leak**. A warm wash of light that drifts across the top of the picture, like a leaky film camera.

- MCP tool: `slate_fx_light_leak`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Color of the light |
| `amount` | number | no | Strength in percent |
| `size` | number | no | Reach in percent of the width |
| `speed` | number | no | Sweeps per second |

### `fx_spotlight`

**Spotlight**. Darkens everything outside a soft circle of light.

- MCP tool: `slate_fx_spotlight`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Center, in percent of width and height |
| `radius` | number | no | Radius of the lit circle in pixels |
| `softness` | number | no | Width of the soft edge in pixels |
| `darkness` | number | no | How dark the outside gets, in percent |

### `fx_edge_fade`

**Feather edges**. Fades the layer out toward its own edges.

- MCP tool: `slate_fx_edge_fade`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Width of the fade in pixels |

### `fx_shear`

**Shear**. Slants the picture sideways, upward or both.

- MCP tool: `slate_fx_shear`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `across` | number | no | Sideways slant in percent |
| `down` | number | no | Vertical slant in percent |

### `fx_mirror_four`

**Four-way mirror**. Mirrors the top-left corner into all four quarters around a point.

- MCP tool: `slate_fx_mirror_four`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Where the four copies meet, in percent |

### `fx_block_displace`

**Block displace**. Cuts the picture into squares and knocks each one out of place.

- MCP tool: `slate_fx_block_displace`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Square size in pixels |
| `amount` | number | no | Largest shift in pixels |
| `seed` | number | no | Picks a different random pattern |
| `speed` | number | no | New patterns per second |

### `fx_scatter`

**Scatter**. Shuffles nearby pixels for a frosted, grainy look.

- MCP tool: `slate_fx_scatter`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | How far pixels may move |
| `moving` | number | no | 1 reshuffles every frame |

### `fx_engrave`

**Engrave**. Redraws the picture as ruled lines that swell in the dark areas, like a banknote.

- MCP tool: `slate_fx_engrave`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `ink` | text | no | Line color |
| `paper` | text | no | Background color |
| `spacing` | number | no | Distance between lines in pixels |
| `angle` | number | no | Line direction in degrees |

### `fx_color_vignette`

**Color vignette**. Fades the corners toward any color, not only black.

- MCP tool: `slate_fx_color_vignette`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | Color at the corners |
| `amount` | number | no | Strength in percent |
| `size` | number | no | How much of the middle stays clear, in percent |

### `fx_crop`

**Crop**. Cuts the edges of the layer away, with an optional soft edge.

- MCP tool: `slate_fx_crop`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `left` | number | no | Cut from the left, in percent of the width |
| `right` | number | no | Cut from the right |
| `top` | number | no | Cut from the top, in percent of the height |
| `bottom` | number | no | Cut from the bottom |
| `feather` | number | no | Soft edge in pixels |

### `fx_color_bars`

**Color bars**. Fills the layer with television test bars and a gray ramp along the bottom.

- MCP tool: `slate_fx_color_bars`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `level` | number | no | Bar brightness in percent; 75 is the broadcast standard |

### `fx_plasma`

**Plasma**. Fills the layer with flowing bands of color that move on their own.

- MCP tool: `slate_fx_plasma`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Size of the waves in pixels |
| `speed` | number | no | How fast it flows |
| `evolution` | number | no | Shape of the pattern, in degrees |
| `hue` | number | no | Shifts every color around the wheel |

### `fx_sunburst`

**Sunburst**. Fills the layer with rays fanning out from a point, which can turn over time.

- MCP tool: `slate_fx_sunburst`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `first` | text | no | First ray color |
| `second` | text | no | Second ray color |
| `center` | text | no | Where the rays meet, in percent |
| `rays` | number | no | Number of rays of each color |
| `angle` | number | no | Rotation in degrees |
| `speed` | number | no | Degrees per second |

### `fx_rings`

**Rings**. Fills the layer with two-color rings around a point that can flow outward.

- MCP tool: `slate_fx_rings`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `first` | text | no | First ring color |
| `second` | text | no | Second ring color |
| `center` | text | no | Center, in percent |
| `width` | number | no | Ring width in pixels |
| `speed` | number | no | Rings per second flowing outward |

### `fx_starfield`

**Starfield**. Fills the layer with small twinkling stars on a flat sky.

- MCP tool: `slate_fx_starfield`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `stars` | text | no | Star color |
| `sky` | text | no | Sky color |
| `spacing` | number | no | Average distance between stars in pixels |
| `twinkle` | number | no | Twinkles per second |
| `seed` | number | no | Picks a different sky |

### `fx_spiral`

**Spiral**. Fills the layer with spiral arms around a point that can spin.

- MCP tool: `slate_fx_spiral`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `first` | text | no | First arm color |
| `second` | text | no | Second arm color |
| `center` | text | no | Center, in percent |
| `arms` | number | no | Number of arms |
| `tightness` | number | no | Distance between turns in pixels |
| `speed` | number | no | Turns per second |

### `fx_gradient_three`

**Three-color gradient**. Fills the layer's shape with a straight blend through three colors.

- MCP tool: `slate_fx_gradient_three`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `start` | text | no | Color at the start |
| `middle` | text | no | Color in the middle |
| `end` | text | no | Color at the end |
| `angle` | number | no | Direction in degrees |
| `midpoint` | number | no | Where the middle color sits, in percent |

### `fx_linear_wipe`

**Linear wipe**. Wipes the layer away along a straight edge at any angle.

- MCP tool: `slate_fx_linear_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How much is wiped away, in percent |
| `angle` | number | no | Direction the edge travels, in degrees |
| `feather` | number | no | Soft edge in pixels |

### `fx_radial_wipe`

**Radial wipe**. Wipes the layer away like a clock hand sweeping around a point.

- MCP tool: `slate_fx_radial_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How much is wiped away, in percent |
| `start` | number | no | Angle the sweep starts from, in degrees |
| `center` | text | no | Center of the sweep, in percent |

### `fx_iris_wipe`

**Iris wipe**. Closes a circle in on a point until the layer is gone.

- MCP tool: `slate_fx_iris_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far the circle has closed, in percent |
| `center` | text | no | Center of the circle, in percent |
| `feather` | number | no | Soft edge in pixels |

### `fx_blinds`

**Venetian blinds**. Wipes the layer away in parallel strips, like blinds turning.

- MCP tool: `slate_fx_blinds`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How much is wiped away, in percent |
| `width` | number | no | Strip width in pixels |
| `angle` | number | no | Direction across the strips, in degrees |

### `fx_checker_wipe`

**Checker wipe**. Wipes the layer away square by square in a checkerboard, half the squares first.

- MCP tool: `slate_fx_checker_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How much is wiped away, in percent |
| `size` | number | no | Square size in pixels |

### `fx_dissolve`

**Block dissolve**. Makes the layer vanish in random blocks or single pixels.

- MCP tool: `slate_fx_dissolve`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How much has vanished, in percent |
| `size` | number | no | Block size in pixels; 1 dissolves pixel by pixel |
| `seed` | number | no | Picks a different random pattern |

### `fx_gradient_wipe`

**Gradient wipe**. Wipes the layer away by its own brightness, darkest parts first.

- MCP tool: `slate_fx_gradient_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How much is wiped away, in percent |
| `softness` | number | no | Soft edge in percent |
| `invert` | number | no | 1 removes the brightest parts first |

### `fx_slide`

**Slide**. Pushes the layer out of the frame in one direction.

- MCP tool: `slate_fx_slide`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far it has moved out, in percent |
| `angle` | number | no | Direction of travel in degrees |

### `fx_barn_doors`

**Barn doors**. Opens the layer from the middle outward, like two doors sliding apart.

- MCP tool: `slate_fx_barn_doors`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far the doors have opened, in percent |
| `vertical` | number | no | 1 opens up and down instead of left and right |
| `feather` | number | no | Soft edge in pixels |

### `fx_noise_reduction`

**Noise reduction**. Takes steady background noise, hiss and hum out of a sound by learning its level in each frequency and turning those bands down where nothing louder is playing.

- MCP tool: `slate_fx_noise_reduction`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `strength` | number | no | How hard the learned noise is pushed down, in percent |
| `reduction` | number | no | Most the noise is turned down, in decibels |

### `fx_high_cut`

**High cut**. Removes the high end of a sound above a frequency, for a muffled or distant feel.

- MCP tool: `slate_fx_high_cut`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `cutoff` | number | no | Frequency above which sound fades away, in hertz |

### `fx_low_cut`

**Low cut**. Removes the low end of a sound below a frequency, to clear rumble or thin it out.

- MCP tool: `slate_fx_low_cut`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `cutoff` | number | no | Frequency below which sound fades away, in hertz |

### `fx_echo`

**Echo**. Repeats the sound after a delay, each repeat quieter than the last.

- MCP tool: `slate_fx_echo`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `delay` | number | no | Time between repeats in seconds |
| `feedback` | number | no | How much of each repeat feeds the next, in percent |
| `mix` | number | no | Loudness of the repeats in percent |

### `fx_reverb`

**Reverb**. Puts the sound in a room, from a small booth to a long hall.

- MCP tool: `slate_fx_reverb`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `size` | number | no | Room size in percent |
| `mix` | number | no | How much room sound is added, in percent |

### `fx_compressor`

**Compressor**. Turns down the loud parts so the whole sound sits at a more even level.

- MCP tool: `slate_fx_compressor`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `threshold` | number | no | Level where it starts working, in decibels |
| `ratio` | number | no | How hard it turns down; 4 means 4 to 1 |
| `attack` | number | no | How fast it reacts, in milliseconds |
| `release` | number | no | How fast it lets go, in milliseconds |
| `makeup` | number | no | Gain added afterward, in decibels |

### `fx_distortion`

**Distortion**. Overdrives the sound for grit, from a little warmth to heavy fuzz.

- MCP tool: `slate_fx_distortion`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `drive` | number | no | How hard it is pushed, in decibels |
| `mix` | number | no | Strength in percent |

### `fx_tremolo`

**Tremolo**. Makes the volume pulse up and down at a steady rate.

- MCP tool: `slate_fx_tremolo`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `rate` | number | no | Pulses per second |
| `depth` | number | no | How far the volume dips, in percent |

### `fx_stereo_width`

**Stereo width**. Narrows a sound toward mono or spreads it wider between the speakers.

- MCP tool: `slate_fx_stereo_width`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `width` | number | no | 0 is mono, 100 unchanged, 200 twice as wide |

### `fx_slider_control`

**Slider Control**. Holds a number for expressions to read, as effect("Slider Control")("Slider"); it leaves the picture alone.

- MCP tool: `slate_fx_slider_control`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `slider` | number | no | The number expressions read |

### `fx_angle_control`

**Angle Control**. Holds an angle in degrees for expressions to read, as effect("Angle Control")("Angle"); it leaves the picture alone.

- MCP tool: `slate_fx_angle_control`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `angle` | number | no | The angle in degrees |

### `fx_checkbox_control`

**Checkbox Control**. Holds an on or off switch for expressions to read, as effect("Checkbox Control")("Checkbox"), 1 when on; it leaves the picture alone.

- MCP tool: `slate_fx_checkbox_control`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `checkbox` | number | no | 1 is on, 0 is off |

### `fx_color_control`

**Color Control**. Holds a color for expressions to read, as effect("Color Control")("Color"); it leaves the picture alone.

- MCP tool: `slate_fx_color_control`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `color` | text | no | The color expressions read |

### `fx_point_control`

**Point Control**. Holds a point for expressions to read, as effect("Point Control")("Point"); it leaves the picture alone.

- MCP tool: `slate_fx_point_control`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `point` | text | no | The point in composition pixels |

### `fx_3d_point_control`

**3D Point Control**. Holds a point in depth for expressions to read, as effect("3D Point Control")("3D Point"); it leaves the picture alone.

- MCP tool: `slate_fx_3d_point_control`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `3d_point` | text | no | x, y and z in composition pixels |

### `fx_dropdown_control`

**Dropdown Menu Control**. Holds the number of a chosen menu item, counting from 1, for expressions to read, as effect("Dropdown Menu Control")("Menu"); it leaves the picture alone.

- MCP tool: `slate_fx_dropdown_control`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `menu` | number | no | The chosen item, counting from 1 |

### `fx_layer_control`

**Layer Control**. Holds a layer id, as layer_list reports it, for expressions to read, as effect("Layer Control")("Layer"); 0 means none; it leaves the picture alone.

- MCP tool: `slate_fx_layer_control`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `layer` | number | no | The layer's id, 0 for none |

### `fx_change_color`

**Change color**. Shifts the hue, lightness and saturation of one color range, leaving the rest alone.

- MCP tool: `slate_fx_change_color`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `hue` | number | no | Hue shift in degrees |
| `lightness` | number | no | Lightness change, -100 to 100 |
| `saturation` | number | no | Saturation change, -100 to 100 |
| `color` | text | no | The color range to change |
| `tolerance` | number | no | How far in hue still counts fully, in percent of the wheel's half |
| `softness` | number | no | Width of the soft edge past the tolerance, in percent |

### `fx_change_to_color`

**Change to color**. Turns one color range into another color, keeping shading.

- MCP tool: `slate_fx_change_to_color`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `from` | text | no | The color range to change |
| `to` | text | no | The color it becomes |
| `tolerance` | number | no | How far in hue still counts fully, in percent of the wheel's half |
| `softness` | number | no | Width of the soft edge past the tolerance, in percent |
| `change` | number | no | 0 changes hue, 1 hue and saturation, 2 hue, saturation and lightness |

### `fx_color_balance_hls`

**Color balance (HLS)**. Turns the hue and changes lightness and saturation across the whole layer.

- MCP tool: `slate_fx_color_balance_hls`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `hue` | number | no | Hue turn in degrees |
| `lightness` | number | no | Lightness change, -100 to 100 |
| `saturation` | number | no | Saturation change, -100 to 100 |

### `fx_colorama`

**Colorama**. Remaps the layer's brightness through a cycling palette for psychedelic, heat-map or banded looks.

- MCP tool: `slate_fx_colorama`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `cycles` | number | no | How many times the palette repeats from black to white |
| `phase` | number | no | Turns the palette, in degrees; animate it to cycle the colors |
| `blend` | number | no | Strength in percent |
| `palette` | number | no | 0 hue wheel, 1 fire, 2 ice, 3 gray |

### `fx_selective_color`

**Selective color**. Adds or removes cyan, magenta, yellow and black in one color family, like a print correction.

- MCP tool: `slate_fx_selective_color`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `colors` | number | no | 0 reds, 1 yellows, 2 greens, 3 cyans, 4 blues, 5 magentas, 6 whites, 7 neutrals, 8 blacks |
| `cyan` | number | no | Cyan, -100 to 100 |
| `magenta` | number | no | Magenta, -100 to 100 |
| `yellow` | number | no | Yellow, -100 to 100 |
| `black` | number | no | Black, -100 to 100 |

### `fx_broadcast_colors`

**Broadcast colors**. Keeps the signal of each pixel under a broadcast limit by lowering saturation or brightness only where it is too hot.

- MCP tool: `slate_fx_broadcast_colors`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `method` | number | no | 0 lowers saturation, 1 lowers brightness |
| `limit` | number | no | Highest signal allowed, in IRE |

### `fx_video_limiter`

**Video limiter**. Clamps brightness to a legal range and caps color strength, for broadcast delivery.

- MCP tool: `slate_fx_video_limiter`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `luma_min` | number | no | Lowest brightness, in percent |
| `luma_max` | number | no | Highest brightness, in percent |
| `chroma_max` | number | no | Strongest color allowed, in percent |

### `fx_color_offset`

**Color offset**. Rotates each channel's values around the range, wrapping, clamping or mirroring past white.

- MCP tool: `slate_fx_color_offset`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `red_phase` | number | no | Red offset in degrees of the full range |
| `green_phase` | number | no | Green offset in degrees of the full range |
| `blue_phase` | number | no | Blue offset in degrees of the full range |
| `overflow` | number | no | 0 wraps around, 1 clamps, 2 mirrors back |

### `fx_kernel`

**Kernel**. Runs a 3 x 3 convolution over the picture for custom sharpening, embossing or edge finding.

- MCP tool: `slate_fx_kernel`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `top_row` | text | no | Weights left, middle and right of the row above |
| `middle_row` | text | no | Weights left, middle and right of the pixel's own row |
| `bottom_row` | text | no | Weights left, middle and right of the row below |
| `divisor` | number | no | The sum is divided by this; 0 counts as 1 |
| `offset` | number | no | Brightness added after dividing, in percent |

### `fx_color_neutralizer`

**Color neutralizer**. Removes a color cast separately in the shadows, midtones and highlights by naming the colors that should be gray.

- MCP tool: `slate_fx_color_neutralizer`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `shadows` | text | no | A shadow color that should be neutral |
| `midtones` | text | no | A midtone color that should be neutral |
| `highlights` | text | no | A highlight color that should be neutral |
| `amount` | number | no | Strength in percent |

### `fx_arbitrary_map`

**Arbitrary map**. Remaps channel values through a repeating curve for solarized, banded or inverted tones.

- MCP tool: `slate_fx_arbitrary_map`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `frequency` | number | no | How many times the curve rises and falls across the range |
| `phase` | number | no | Shifts the curve, in degrees |
| `amount` | number | no | Strength in percent |
| `channel` | number | no | 0 all channels, 1 red, 2 green, 3 blue |

### `fx_basic_correction`

**Basic correction**. One-stop grade in the order a colorist works: white balance, exposure, contrast, highlights, shadows, saturation and vibrance.

- MCP tool: `slate_fx_basic_correction`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `temperature` | number | no | Cooler to warmer |
| `tint` | number | no | Magenta to green |
| `exposure` | number | no | Exposure in stops |
| `contrast` | number | no | Contrast, -100 to 100 |
| `highlights` | number | no | Brighter or darker highlights |
| `shadows` | number | no | Brighter or darker shadows |
| `saturation` | number | no | Saturation in percent |
| `vibrance` | number | no | Boosts muted colors more than vivid ones |

### `fx_auto_color`

**Auto color**. Stretches each channel on its own to the full range, removing casts and flat contrast in one step.

- MCP tool: `slate_fx_auto_color`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `black_clip` | number | no | Share of pixels allowed to clip to black, in percent |
| `white_clip` | number | no | Share of pixels allowed to clip to white, in percent |
| `blend` | number | no | Strength in percent |

### `fx_auto_contrast`

**Auto contrast**. Stretches brightness to the full range without changing the balance of the colors.

- MCP tool: `slate_fx_auto_contrast`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `clip` | number | no | Share of pixels allowed to clip at each end, in percent |

### `fx_arithmetic`

**Arithmetic**. Combines each color channel with a fixed value by a bitwise or arithmetic operator, on 0 to 255 values.

- MCP tool: `slate_fx_arithmetic`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `operator` | number | no | 0 and, 1 or, 2 xor, 3 add, 4 subtract, 5 difference, 6 min, 7 max, 8 block above, 9 block below, 10 slice, 11 multiply, 12 screen |
| `red` | number | no | Red value, 0 to 255 |
| `green` | number | no | Green value, 0 to 255 |
| `blue` | number | no | Blue value, 0 to 255 |
| `clip` | number | no | 1 clips results to 0 to 255, 0 wraps them around |

### `fx_set_channels`

**Set channels**. Builds each of red, green, blue and alpha from any channel of a source layer.

- MCP tool: `slate_fx_set_channels`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `source_layer` | number | no | Id of the source layer, as layer_list reports it; 0 uses this layer |
| `red` | number | no | 0 red, 1 green, 2 blue, 3 alpha, 4 luminance, 5 hue, 6 lightness, 7 saturation, 8 full, 9 off |
| `green` | number | no | 0 red, 1 green, 2 blue, 3 alpha, 4 luminance, 5 hue, 6 lightness, 7 saturation, 8 full, 9 off |
| `blue` | number | no | 0 red, 1 green, 2 blue, 3 alpha, 4 luminance, 5 hue, 6 lightness, 7 saturation, 8 full, 9 off |
| `alpha` | number | no | 0 red, 1 green, 2 blue, 3 alpha, 4 luminance, 5 hue, 6 lightness, 7 saturation, 8 full, 9 off |

### `fx_set_matte`

**Set matte**. Takes the layer's transparency from any channel of another layer.

- MCP tool: `slate_fx_set_matte`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `matte_layer` | number | no | Id of the layer the matte comes from, as layer_list reports it; 0 uses this layer |
| `channel` | number | no | 0 red, 1 green, 2 blue, 3 alpha, 4 luminance, 5 hue, 6 lightness, 7 saturation, 8 full, 9 off |
| `invert` | number | no | 1 inverts the matte |
| `combine` | number | no | 0 replaces the layer's transparency, 1 multiplies it |

### `fx_channel_combiner`

**Channel combiner**. Converts between RGB, HLS and YUV, or spreads one channel across all three.

- MCP tool: `slate_fx_channel_combiner`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `mode` | number | no | 0 RGB to HLS, 1 HLS to RGB, 2 RGB to YUV, 3 YUV to RGB, 4 luminance, 5 hue, 6 lightness, 7 saturation, 8 alpha, 9 max of RGB, 10 min of RGB |

### `fx_layer_blend`

**Blend**. Blends the layer with another layer by crossfading or taking only its color, tint, darker or lighter values.

- MCP tool: `slate_fx_layer_blend`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `blend_layer` | number | no | Id of the layer to blend with, as layer_list reports it |
| `mode` | number | no | 0 crossfade, 1 color only, 2 tint only, 3 darken only, 4 lighten only |
| `amount` | number | no | How much of the other layer, in percent |

### `fx_calculations`

**Calculations**. Blends one channel of this layer with one channel of another layer into a gray picture.

- MCP tool: `slate_fx_calculations`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `input` | number | no | 0 red, 1 green, 2 blue, 3 alpha, 4 luminance, 5 hue, 6 lightness, 7 saturation, 8 full, 9 off |
| `second_layer` | number | no | Id of the second layer, as layer_list reports it; 0 uses this layer |
| `second_channel` | number | no | 0 red, 1 green, 2 blue, 3 alpha, 4 luminance, 5 hue, 6 lightness, 7 saturation, 8 full, 9 off |
| `opacity` | number | no | Strength of the second layer, in percent |
| `mode` | number | no | 0 normal, 1 multiply, 2 screen, 3 overlay, 4 add, 5 subtract, 6 difference, 7 darken, 8 lighten |
| `invert_second` | number | no | 1 inverts the second channel first |
| `keep_transparency` | number | no | 1 keeps the layer's transparency, 0 makes it solid |

### `fx_compound_arithmetic`

**Compound arithmetic**. Combines the layer with another layer channel by channel: add, subtract, multiply, difference, darken, lighten or screen.

- MCP tool: `slate_fx_compound_arithmetic`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `second_layer` | number | no | Id of the second layer, as layer_list reports it; 0 uses this layer |
| `operator` | number | no | 0 copy, 1 add, 2 subtract, 3 multiply, 4 difference, 5 darken, 6 lighten, 7 screen |
| `channels` | number | no | 0 color, 1 color and alpha, 2 alpha only |
| `blend_original` | number | no | How much of the original to keep, in percent |

### `fx_remove_color_matting`

**Remove color matting**. Takes out the background color baked into the soft edges of a premultiplied picture.

- MCP tool: `slate_fx_remove_color_matting`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `background` | text | no | The color the picture was matted against |

### `fx_noise_alpha`

**Noise alpha**. Scatters random holes and specks through the layer's transparency.

- MCP tool: `slate_fx_noise_alpha`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | Strength in percent |
| `squared` | number | no | 1 squares the noise so specks are rarer and stronger |
| `moving` | number | no | 1 changes the noise every frame, 0 holds it still |

### `fx_noise_hls`

**Noise HLS**. Adds noise to hue, lightness and saturation separately, in grains of any size.

- MCP tool: `slate_fx_noise_hls`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `hue` | number | no | Hue noise in percent |
| `lightness` | number | no | Lightness noise in percent |
| `saturation` | number | no | Saturation noise in percent |
| `grain_size` | number | no | Size of one grain in pixels |
| `squared` | number | no | 1 squares the noise so grains are rarer and stronger |
| `moving` | number | no | 1 changes the noise every frame, 0 holds it still |

### `fx_noise_hls_auto`

**Noise HLS auto**. Hue, lightness and saturation noise that changes on its own at a set speed.

- MCP tool: `slate_fx_noise_hls_auto`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `hue` | number | no | Hue noise in percent |
| `lightness` | number | no | Lightness noise in percent |
| `saturation` | number | no | Saturation noise in percent |
| `grain_size` | number | no | Size of one grain in pixels |
| `speed` | number | no | How many times a second the noise changes |

### `fx_dust_and_scratches`

**Dust and scratches**. Replaces only the pixels that differ sharply from their neighbors with the neighbors' median, removing specks and keeping the rest sharp.

- MCP tool: `slate_fx_dust_and_scratches`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius` | number | no | Neighborhood size in pixels |
| `threshold` | number | no | Smallest difference that counts as a speck, 0 to 255 |

### `fx_curl_noise`

**Curl noise**. Pushes pixels along swirling, flowing currents that never bunch up, like smoke or ink in water.

- MCP tool: `slate_fx_curl_noise`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | How far pixels flow, in pixels |
| `size` | number | no | Size of the swirls in pixels |
| `evolution` | number | no | Moves through the currents, in degrees |
| `speed` | number | no | Evolution cycles per second |

### `fx_magnify`

**Magnify**. Enlarges a round area of the picture like a loupe.

- MCP tool: `slate_fx_magnify`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Center of the loupe, in percent of width and height |
| `radius` | number | no | Size of the loupe in pixels |
| `magnification` | number | no | Enlargement in percent; 200 doubles |
| `feather` | number | no | Soft edge of the loupe in pixels |

### `fx_color_range`

**Color range**. Makes every color between two colors transparent, channel by channel.

- MCP tool: `slate_fx_color_range`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `low` | text | no | One end of the range |
| `high` | text | no | The other end of the range |
| `softness` | number | no | Width of the soft edge, in percent |

### `fx_difference_key`

**Difference key**. Keys a green, blue or red screen by how far its channel stands above the other two.

- MCP tool: `slate_fx_difference_key`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `screen` | number | no | 0 green, 1 blue, 2 red |
| `threshold` | number | no | Difference that still counts as foreground, in percent |
| `gain` | number | no | How hard the matte cuts, in percent |

### `fx_hdr_compander`

**HDR compander**. Squeezes bright values into 0 to 1 for effects that clip, then stretches them back.

- MCP tool: `slate_fx_hdr_compander`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `expand` | number | no | 0 compresses, 1 expands |
| `gain` | number | no | Range factor |
| `gamma` | number | no | Curve applied with the range |

### `fx_overbrights`

**Overbrights**. Paints values above white and below black in warning colors.

- MCP tool: `slate_fx_overbrights`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `over` | text | no | Color for values above white |
| `under` | text | no | Color for values below black |

### `fx_flicker_filter`

**Flicker filter**. Softens thin horizontal lines that flicker on interlaced screens.

- MCP tool: `slate_fx_flicker_filter`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `softness` | number | no | How much each row blends with its neighbors, in percent |

### `fx_ellipse`

**Ellipse**. Draws a soft-edged ellipse ring over the layer.

- MCP tool: `slate_fx_ellipse`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Center, in percent of width and height |
| `width` | number | no | Width in pixels |
| `height` | number | no | Height in pixels |
| `thickness` | number | no | Ring thickness in pixels |
| `softness` | number | no | Edge softness in pixels |
| `color` | text | no | Ring color |

### `fx_eyedropper_fill`

**Eyedropper fill**. Fills the layer with the color found at one point of it.

- MCP tool: `slate_fx_eyedropper_fill`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `point` | text | no | Where the color is picked, in percent of width and height |
| `amount` | number | no | Strength in percent |

### `fx_line_sweep`

**Line sweep**. Wipes the layer away along an edge broken into slanted steps.

- MCP tool: `slate_fx_line_sweep`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How much is wiped away, in percent |
| `angle` | number | no | Direction of the sweep, in degrees |
| `thickness` | number | no | Height of each step in pixels |
| `slant` | number | no | How far each step leans, in pixels |

### `fx_jaws_wipe`

**Jaws wipe**. Opens a toothed gap across the layer until it is gone.

- MCP tool: `slate_fx_jaws_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far the gap has opened, in percent |
| `width` | number | no | Width of each tooth in pixels |
| `height` | number | no | Height of each tooth in pixels |
| `center` | number | no | Where the gap opens, in percent of the height |

### `fx_split`

**Split**. Splits the picture open along a line between two points.

- MCP tool: `slate_fx_split`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `start` | text | no | One end of the split, in percent |
| `end` | text | no | The other end of the split, in percent |
| `opening` | number | no | Widest opening in pixels |

### `fx_light_wipe`

**Light wipe**. Opens a growing circle with a glowing rim until the layer is gone.

- MCP tool: `slate_fx_light_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far the circle has grown, in percent |
| `center` | text | no | Center of the circle, in percent |
| `glow` | number | no | Width of the glowing rim in pixels |
| `color` | text | no | Color of the rim |

### `fx_radial_scale_wipe`

**Radial scale wipe**. Opens a hole that pushes the picture outward until it is gone.

- MCP tool: `slate_fx_radial_scale_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far the hole has opened, in percent |
| `center` | text | no | Center of the hole, in percent |

### `fx_scale_wipe`

**Scale wipe**. Stretches the picture from a moving line until one row fills the layer.

- MCP tool: `slate_fx_scale_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far the line has moved, in percent |
| `angle` | number | no | Direction of the stretch, in degrees |

### `fx_block_load`

**Block load**. Builds the picture up from large blocks to full detail.

- MCP tool: `slate_fx_block_load`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How far the picture has resolved, in percent |
| `start_size` | number | no | Block size at the start, in pixels |

### `fx_glass_wipe`

**Glass wipe**. Wipes the layer away by its brightness, bending the picture like glass along the edge.

- MCP tool: `slate_fx_glass_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How much is wiped away, in percent |
| `softness` | number | no | Width of the bending edge, in percent of brightness |
| `bend` | number | no | How far the edge bends the picture, in pixels |

### `fx_burn_film`

**Burn film**. Burns holes through the layer with charred edges until it is gone.

- MCP tool: `slate_fx_burn_film`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `progress` | number | no | How much has burned away, in percent |
| `scale` | number | no | Size of the burn pattern in pixels |
| `seed` | number | no | Picks a different pattern |

### `fx_smear`

**Smear**. Drags the picture from one point to another inside a soft round area.

- MCP tool: `slate_fx_smear`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `from` | text | no | Where the smear starts, in percent |
| `to` | text | no | Where the smear ends, in percent |
| `radius` | number | no | Size of the smeared area in pixels |
| `amount` | number | no | Strength in percent |

### `fx_flow`

**Flow**. Pulls the picture toward one point and pushes it from another, like liquid.

- MCP tool: `slate_fx_flow`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `first` | text | no | First point, in percent |
| `first_amount` | number | no | Pull toward the first point; negative pushes |
| `second` | text | no | Second point, in percent |
| `second_amount` | number | no | Pull toward the second point; negative pushes |
| `radius` | number | no | Reach of each point in pixels |

### `fx_color_profile`

**Color profile converter**. Reads the layer's colors as if they were written in one color space and rewrites them for another, such as S-Log3 to Rec.709 or Display P3 to sRGB.

- MCP tool: `slate_fx_color_profile`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `input` | number | no | Space the colors are read in: 0 sRGB, 1 linear sRGB, 2 Rec.709, 3 Rec.2020, 4 linear Rec.2020, 5 Rec.2020 PQ, 6 Rec.2020 HLG, 7 Display P3, 8 linear P3, 9 ACEScg, 10 ACES2065-1, 11 ACEScct, 12 ARRI LogC3, 13 Sony S-Log3, 14 Panasonic V-Log, 15 gamma 2.2 |
| `linearize_input` | number | no | 1 reads the input space without its curve, as linear values |
| `output` | number | no | Space the colors are written in, numbered as for input |
| `linearize_output` | number | no | 1 writes the output space without its curve, as linear values |
| `intent` | number | no | 0 relative colorimetric clips colors the output cannot hold, 1 perceptual eases them in toward gray |

### `fx_highlight_compression`

**HDR highlight compression**. Rolls bright values above white smoothly back under it, so a high dynamic range picture keeps its highlight detail in an ordinary one.

- MCP tool: `slate_fx_highlight_compression`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | How far down the roll-off starts, in percent; 0 leaves the picture alone |

### `fx_grow_bounds`

**Grow bounds**. Kept for After Effects projects and presets: Slate draws every layer across the whole frame, so effects after this one can already reach past the layer's edges.

- MCP tool: `slate_fx_grow_bounds`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `pixels` | number | no | How far After Effects would widen the layer's box, in pixels; the picture is left as it is |

### `fx_levels_channels`

**Levels (individual controls)**. Sets black point, white point, midtone curve and output range for red, green, blue and alpha one by one, then for all three colors together.

- MCP tool: `slate_fx_levels_channels`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `input_black` | text | no | Input value that becomes black for red, green, blue and alpha, in percent |
| `input_white` | text | no | Input value that becomes white for red, green, blue and alpha, in percent |
| `gamma` | text | no | Midtone curve for red, green, blue and alpha; above 1 brightens |
| `output_black` | text | no | Darkest output for red, green, blue and alpha, in percent |
| `output_white` | text | no | Brightest output for red, green, blue and alpha, in percent |
| `rgb_levels` | text | no | Input black, input white, output black and output white for all three colors, in percent |
| `rgb_gamma` | number | no | Midtone curve for all three colors; above 1 brightens |

### `fx_composite_original`

**Composite original**. Lays the layer as it was before its effects back over, under or into the result, with a blend mode and strength.

- MCP tool: `slate_fx_composite_original`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `opacity` | number | no | Strength of the original, in percent |
| `mode` | number | no | 0 original in front, 1 behind, 2 add, 3 multiply, 4 screen, 5 overlay, 6 soft light, 7 hard light, 8 darken, 9 lighten, 10 difference, 11 color dodge, 12 color burn, 13 exclusion |
| `rgb_only` | number | no | 1 keeps the result's transparency and changes only its colors |

### `fx_color_link`

**Color link**. Takes one color from a layer, such as its average, median, brightest or darkest, and lays it over this layer with a blend mode, so the two stay matched as the source changes.

- MCP tool: `slate_fx_color_link`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `source_layer` | number | no | Id of the layer the color comes from; 0 uses this layer |
| `sample` | number | no | 0 average, 1 median, 2 brightest, 3 darkest, 4 highest of each channel, 5 lowest of each channel, 6 average alpha, 7 median alpha, 8 highest alpha, 9 lowest alpha |
| `clip` | number | no | Share of the most extreme values left out of the sample, in percent |
| `stencil` | number | no | 1 keeps this layer's own transparency, so the color shows only where the layer does |
| `opacity` | number | no | Strength of the color, in percent |
| `mode` | number | no | 0 normal, 1 add, 2 multiply, 3 screen, 4 overlay, 5 soft light, 6 hard light, 7 darken, 8 lighten, 9 difference, 10 color dodge, 11 color burn, 12 exclusion |

### `fx_color_stabilizer`

**Color stabilizer**. Holds brightness or color steady over time: samples small areas at a reference moment and now, then corrects every frame to match by gain, levels or a three-point curve.

- MCP tool: `slate_fx_color_stabilizer`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `method` | number | no | 0 brightness from the middle point, 1 levels from the black and white points, 2 curves through all three points |
| `black_point` | text | no | Where a dark area is sampled, in percent of width and height |
| `mid_point` | text | no | Where a middle area is sampled, in percent of width and height |
| `white_point` | text | no | Where a bright area is sampled, in percent of width and height |
| `sample_size` | number | no | Radius of each sampled square, in pixels |
| `reference_time` | number | no | The moment whose colors are kept, in seconds |

### `fx_cross_blur`

**Cross blur**. Blurs across and down separately and combines the two, for a soft cross-shaped spread instead of an even round one.

- MCP tool: `slate_fx_cross_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius_x` | number | no | Blur across, in pixels |
| `radius_y` | number | no | Blur down, in pixels |
| `transfer_mode` | number | no | How the two blurs combine: 0 blend, 1 add, 2 screen, 3 multiply, 4 lighten, 5 darken |
| `repeat_edges` | number | no | 1 repeats the edge pixels outward so the borders do not fade |

### `fx_vector_blur`

**Vector blur**. Smears the picture along the slopes of a map, by default its own brightness, for brushed, flowing or swirled looks.

- MCP tool: `slate_fx_vector_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `type` | number | no | 0 natural, along the slope and as long as it is steep; 1 constant length; 2 across the slope; 3 direction from the map's value; 4 the same, fading with the value |
| `amount` | number | no | Longest smear, in pixels |
| `angle_offset` | number | no | Turns every direction by this angle, in degrees |
| `ridge_smoothness` | number | no | Slope, in percent per pixel, that already gives the full length; higher evens out sharp ridges |
| `map_layer` | number | no | Id of the layer whose values steer the smear; 0 uses this layer |
| `property` | number | no | Value read from the map: 0 red, 1 green, 2 blue, 3 alpha, 4 luminance, 5 lightness, 6 hue, 7 saturation |
| `map_softness` | number | no | Blur on the map before its slopes are read, in pixels |

### `fx_shake_deblur`

**Camera-shake deblur**. Finds how the camera moved between this frame and its neighbors and takes the matching motion blur back out of the picture.

- MCP tool: `slate_fx_shake_deblur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `blur_duration` | number | no | How much of one frame's movement was smeared into the picture, in frames |
| `strength` | number | no | How hard each pass sharpens back, in percent |
| `iterations` | number | no | Number of sharpening passes |
| `search_range` | number | no | Largest movement between frames that is looked for, in pixels |

### `fx_bezier_warp`

**Bezier warp**. Reshapes the picture inside four curved edges, each a Bezier curve with its own two handles, for page curls, bulges and bent screens.

- MCP tool: `slate_fx_bezier_warp`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `top_left` | text | no | Top left corner, in percent of width and height |
| `top_right` | text | no | Top right corner, in percent of width and height |
| `bottom_right` | text | no | Bottom right corner, in percent of width and height |
| `bottom_left` | text | no | Bottom left corner, in percent of width and height |
| `top_tangents` | text | no | Handles of the top edge, near the left corner then the right, as x, y, x, y in percent |
| `right_tangents` | text | no | Handles of the right edge, near the top corner then the bottom, as x, y, x, y in percent |
| `bottom_tangents` | text | no | Handles of the bottom edge, near the right corner then the left, as x, y, x, y in percent |
| `left_tangents` | text | no | Handles of the left edge, near the bottom corner then the top, as x, y, x, y in percent |

### `fx_warp`

**Warp**. Bends the layer into one of fifteen shapes, from arcs and flags to a fisheye or a twist, with extra horizontal and vertical perspective.

- MCP tool: `slate_fx_warp`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `style` | number | no | 0 arc, 1 arc lower, 2 arc upper, 3 arch, 4 bulge, 5 shell lower, 6 shell upper, 7 flag, 8 wave, 9 fish, 10 rise, 11 fisheye, 12 inflate, 13 squeeze, 14 twist |
| `axis` | number | no | 0 bends along the width, 1 along the height |
| `bend` | number | no | How strong the shape is, in percent; negative bends the other way |
| `horizontal_distortion` | number | no | Makes one side taller than the other, in percent |
| `vertical_distortion` | number | no | Makes the top wider than the bottom or the other way, in percent |

### `fx_optics_compensation`

**Optics compensation**. Adds the barrel bend of a wide lens with a given field of view, or with reverse on takes that bend back out of footage shot through one.

- MCP tool: `slate_fx_optics_compensation`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `field_of_view` | number | no | Field of view of the lens, in degrees; larger bends more |
| `reverse` | number | no | 1 removes the lens bend instead of adding it |
| `orientation` | number | no | Which size the field of view spans: 0 width, 1 height, 2 diagonal |
| `view_center` | text | no | Center of the lens, in percent of width and height |

### `fx_power_pin`

**Power pin**. Pins the four corners of the picture anywhere, with a perspective amount that eases from flat to full depth and an expansion that brings in what lies past the edges.

- MCP tool: `slate_fx_power_pin`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `top_left` | text | no | Where the top left corner goes, in percent of width and height |
| `top_right` | text | no | Where the top right corner goes, in percent of width and height |
| `bottom_left` | text | no | Where the bottom left corner goes, in percent of width and height |
| `bottom_right` | text | no | Where the bottom right corner goes, in percent of width and height |
| `perspective` | number | no | How much depth the pinned picture keeps, in percent; 0 stretches it flat |
| `expansion` | number | no | How far past each edge the pinned area reaches, in percent of the size |

### `fx_ripple_pulse`

**Ripple pulse**. Sends a ring outward from a point every time the pulse level changes, pushing the picture as it passes; key the level to set off pulses.

- MCP tool: `slate_fx_ripple_pulse`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Where the rings start, in percent of width and height |
| `pulse_level` | number | no | Key this; each change sends out a ring as strong as the change, in percent |
| `time_span` | number | no | Seconds a ring takes to cross the frame |
| `amplitude` | number | no | How far a full ring pushes the picture, in pixels |
| `bump_map` | number | no | 1 draws the rings as a gray height map instead |

### `fx_griddler`

**Griddler**. Cuts the picture into square tiles and scales and turns what each tile shows around its own center.

- MCP tool: `slate_fx_griddler`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `horizontal_scale` | number | no | Width of each tile's picture, in percent |
| `vertical_scale` | number | no | Height of each tile's picture, in percent |
| `tile_size` | number | no | Size of a tile in pixels |
| `rotation` | number | no | Turn of each tile's picture, in degrees |
| `cut_tiles` | number | no | 1 keeps each tile's picture inside its square |

### `fx_bend_it`

**Bend it**. Bends the stretch of picture between a start and an end point into an arc, like a bent stick, with what lies past the end carried along.

- MCP tool: `slate_fx_bend_it`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `bend` | number | no | How far the stretch curls, in degrees |
| `start` | text | no | Where the bend begins, in percent of width and height |
| `end` | text | no | Where the bend ends, in percent of width and height |
| `prestart` | number | no | What happens before the start: 0 hidden, 1 left as it is, 2 bent the other way |

### `fx_bender`

**Bender**. Bends the layer sideways from a base point toward a top point, like a flexing tube, in four curve styles.

- MCP tool: `slate_fx_bender`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `amount` | number | no | How far the top swings sideways, in percent of the length |
| `style` | number | no | 0 bend, 1 marilyn, 2 sharp, 3 boxer |
| `adjust_to_distance` | number | no | 1 measures the swing against the base to top distance, 0 against the frame height |
| `top` | text | no | Top of the bend, in percent of width and height |
| `base` | text | no | Base that stays put, in percent of width and height |

### `fx_blobbylize`

**Blobbylize**. Turns the layer into lit, glossy blobs shaped by a softened map, cutting away its thin parts and bending the picture through the bulges.

- MCP tool: `slate_fx_blobbylize`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `blob_layer` | number | no | Id of the layer that shapes the blobs; 0 uses this layer |
| `property` | number | no | Value that makes the blobs: 0 alpha, 1 luminance |
| `softness` | number | no | How rounded the blobs are, in pixels |
| `cut_away` | number | no | How much of the thin edge is cut away, in percent |
| `light_direction` | number | no | Direction the light comes from, in degrees |
| `light_intensity` | number | no | Strength of the light, in percent |
| `shine` | number | no | Strength of the glossy highlight, in percent |
| `refraction` | number | no | How far the bulges bend the picture, in pixels for a steep slope |

### `fx_detail_upscale`

**Detail-preserving upscale**. Enlarges the picture with a sharp cubic filter and restores fine detail, so a small source holds up at a larger size.

- MCP tool: `slate_fx_detail_upscale`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `scale` | number | no | Enlargement in percent |
| `detail` | number | no | How much fine detail is brought back, in percent |
| `reduce_noise` | number | no | Smooths the source before it is enlarged, in percent |
| `center` | text | no | Point the picture grows from, in percent of width and height |

### `fx_liquify`

**Liquify**. Paints a distortion along one of the layer's masks as a brush stroke: push, turbulence, twirl either way, pucker, bloat, shift or reflect.

- MCP tool: `slate_fx_liquify`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `tool` | number | no | 0 warp, 1 turbulence, 2 twirl clockwise, 3 twirl counterclockwise, 4 pucker, 5 bloat, 6 shift pixels, 7 reflection |
| `mask` | number | no | Mask whose path is the brush stroke, counting from 1 |
| `brush_size` | number | no | Radius of the brush in pixels |
| `brush_pressure` | number | no | How hard each dab of the brush works, in percent |
| `distortion` | number | no | Overall strength, in percent; key it to grow the distortion in |
| `turbulent_jitter` | number | no | How far the turbulence tool scatters, in percent |
| `seed` | number | no | Picks a different turbulence |

### `fx_reshape`

**Reshape**. Moves what lies inside one mask into the shape of another, easing the rest of the picture along, with an optional boundary mask that holds everything outside it still.

- MCP tool: `slate_fx_reshape`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `source_mask` | number | no | Mask around the area to move, counting from 1 |
| `destination_mask` | number | no | Mask with the shape it moves into, counting from 1 |
| `boundary_mask` | number | no | Mask outside which nothing moves; 0 for none |
| `percent` | number | no | How far along the change is, in percent |
| `elasticity` | number | no | How far outside the shape the movement eases out, in pixels |

### `fx_rolling_shutter`

**Rolling shutter repair**. Straightens the lean and wobble of a rolling-shutter camera by measuring the motion against the neighboring frames and moving each line back to where it was when the frame began.

- MCP tool: `slate_fx_rolling_shutter`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `rate` | number | no | Share of the frame time the camera takes to read from first to last line, in percent |
| `scan_direction` | number | no | 0 top to bottom, 1 bottom to top, 2 left to right, 3 right to left |
| `method` | number | no | 0 one motion for the whole frame, 1 a motion for each band of lines |
| `search_range` | number | no | Largest movement between frames that is looked for, in pixels |

### `fx_numbers`

**Numbers**. Writes a number, a time, a timecode, a date or a hexadecimal value on the layer, from a keyable value, the composition time or a random draw each frame.

- MCP tool: `slate_fx_numbers`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `type` | number | no | 0 number, 1 number with leading zeros, 2 timecode, 3 time, 4 hexadecimal, 5 numerical date, 6 long date |
| `value` | number | no | The value shown; seconds for times, days since January 1, 2000 for dates |
| `decimal_places` | number | no | Digits after the point |
| `random` | number | no | 1 shows a new random value between 0 and the value every frame |
| `position` | text | no | Center of the text, in percent of width and height |
| `size` | number | no | Text size in pixels |
| `fill_color` | text | no | Color of the text |
| `current_time` | number | no | 1 shows the composition time instead of the value, and for dates adds it to the value |

### `fx_timecode`

**Timecode**. Burns the time in as SMPTE timecode, drop-frame timecode, frames, 35 mm feet and frames or seconds, on a box behind the digits.

- MCP tool: `slate_fx_timecode`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `format` | number | no | 0 SMPTE hours:minutes:seconds:frames, 1 drop-frame SMPTE, 2 frames, 3 feet and frames at 16 frames a foot, 4 seconds |
| `time_units` | number | no | Frames per second to count in; 0 uses the composition rate |
| `starting_frame` | number | no | Frame number shown at time zero |
| `position` | text | no | Center of the timecode, in percent of width and height |
| `size` | number | no | Text size in pixels |
| `text_color` | text | no | Color of the digits |
| `box_color` | text | no | Color of the box behind the digits |
| `box_opacity` | number | no | Strength of the box, in percent; 0 hides it |

### `fx_path_text`

**Path text**. Sets the words of a text layer along one of this layer's masks, letter by letter, with size, tracking, a margin, a baseline shift and a write-on.

- MCP tool: `slate_fx_path_text`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `mask` | number | no | Mask whose path carries the text, counting from 1 |
| `text_layer` | number | no | Id of the text layer whose words are set; 0 uses this layer when it is a text layer |
| `size` | number | no | Letter size in pixels |
| `tracking` | number | no | Extra space after each letter, in pixels |
| `left_margin` | number | no | Where the first letter sits along the path, in percent of its length |
| `baseline_shift` | number | no | Lifts the letters off the path, in pixels |
| `fill_color` | text | no | Color of the letters |
| `visible_characters` | number | no | Share of the letters shown, in percent; key it to type the text on |

### `fx_scribble`

**Scribble**. Fills a mask with a zigzag pen stroke, or scribbles along its edge, and can write the stroke on over time.

- MCP tool: `slate_fx_scribble`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `mask` | number | no | Mask to scribble in, counting from 1 |
| `fill_type` | number | no | 0 inside, 1 centered on the edge, 2 inside the edge, 3 outside the edge |
| `color` | text | no | Stroke color |
| `angle` | number | no | Direction of the zigzag lines, in degrees |
| `stroke_width` | number | no | Width of the stroke in pixels |
| `spacing` | number | no | Distance between zigzag lines in pixels |
| `wiggle` | number | no | How far each turn of the stroke strays, in pixels |
| `end` | number | no | How much of the stroke is drawn, in percent; key it to write the scribble on |

### `fx_vegas`

**Vegas**. Runs dashes of light around a mask or around the edges of the picture, like marquee bulbs chasing each other.

- MCP tool: `slate_fx_vegas`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `source` | number | no | 0 follows a mask, 1 follows the edges of the layer's alpha |
| `mask` | number | no | Mask to follow, counting from 1 |
| `segments` | number | no | Number of dashes around each path |
| `length` | number | no | How much of each dash's share of the path it covers, in percent |
| `rotation` | number | no | Moves the dashes along the path; a full turn of 360 moves them by one dash |
| `width` | number | no | Width of the dashes in pixels |
| `color` | text | no | Dash color |
| `threshold` | number | no | Alpha level the edges are traced at, in percent |

### `fx_audio_waveform`

**Audio waveform**. Draws the composition's sound around the playhead as a waveform along a line: bars, a line or dots.

- MCP tool: `slate_fx_audio_waveform`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `start` | text | no | Where the waveform starts, in percent of width and height |
| `end` | text | no | Where it ends, in percent of width and height |
| `displayed_samples` | number | no | Number of points or bars drawn |
| `maximum_height` | number | no | Height of a full-scale sample in pixels |
| `audio_duration` | number | no | Length of sound shown, in milliseconds around the playhead |
| `thickness` | number | no | Width of bars, lines or dots in pixels |
| `color` | text | no | Waveform color |
| `display` | number | no | 0 digital bars, 1 analog line, 2 analog dots |

### `fx_write_on`

**Write-on**. Paints a brush stroke that follows the brush position as it is keyed over time, on the picture, on its own, or revealing the picture.

- MCP tool: `slate_fx_write_on`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `brush_position` | text | no | Key this; the stroke follows where it has been, in percent of width and height |
| `color` | text | no | Paint color |
| `brush_size` | number | no | Brush diameter in pixels |
| `brush_hardness` | number | no | How crisp the brush edge is, in percent |
| `brush_opacity` | number | no | Strength of each dab, in percent |
| `stroke_length` | number | no | Seconds of stroke kept behind the brush; 0 keeps it all |
| `brush_spacing` | number | no | Seconds between dabs |
| `paint_style` | number | no | 0 on the picture, 1 on a clear layer, 2 reveals the picture where painted |

### `fx_glue_gun`

**Glue gun**. Lays a glossy bead of glue along the keyed brush position, bending the picture beneath it and catching a highlight.

- MCP tool: `slate_fx_glue_gun`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `brush_position` | text | no | Key this; the bead follows where it has been, in percent of width and height |
| `stroke_width` | number | no | Width of the bead in pixels |
| `density` | number | no | How closely the blobs of glue sit, in percent |
| `time_span` | number | no | Seconds of bead kept behind the brush |
| `reflection` | number | no | Strength of the highlight, in percent |
| `strength` | number | no | How much the glue bends the picture, in percent |
| `light_direction` | number | no | Direction the light comes from, in degrees |
| `glue_color` | text | no | Tint of the glue |

### `fx_beam`

**Beam**. Fires a beam of light along a line from a start to an end point, with its length, travel, thickness at each end, softness and inside and outside colors.

- MCP tool: `slate_fx_beam`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `start` | text | no | Where the beam starts, in percent of width and height |
| `end` | text | no | Where it ends, in percent of width and height |
| `length` | number | no | Length of the beam as a share of the line, in percent |
| `time` | number | no | How far the beam has travelled, in percent; key it to fire |
| `thickness` | text | no | Thickness at the start and at the end, in pixels |
| `softness` | number | no | Share of the edge that fades, in percent |
| `inside_color` | text | no | Color along the middle |
| `outside_color` | text | no | Color at the edge |

### `fx_lightning`

**Lightning**. Draws a branching bolt of lightning between two points that flickers and rewrites itself over time.

- MCP tool: `slate_fx_lightning`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `start` | text | no | Where the bolt starts, in percent of width and height |
| `end` | text | no | Where it ends, in percent of width and height |
| `segments` | number | no | Number of main zigzags |
| `amplitude` | number | no | How far the bolt strays from the line, in percent of its length |
| `branching` | number | no | Chance of a branch at each bend, in percent |
| `speed` | number | no | How fast the bolt changes shape, per second |
| `width` | number | no | Width of the bright core in pixels |
| `outside_color` | text | no | Color of the glow |

### `fx_advanced_lightning`

**Advanced lightning**. Lightning that strikes, breaks, bounces, spreads in all directions, falls straight down or meets in the middle, with a core, a glow, forks and an evolving conductivity.

- MCP tool: `slate_fx_advanced_lightning`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `type` | number | no | 0 direction, 1 strike, 2 breaking, 3 bounce, 4 omni, 5 anywhere, 6 vertical, 7 two-way strike |
| `origin` | text | no | Where the lightning starts, in percent of width and height |
| `direction` | text | no | Where it heads or strikes, in percent of width and height |
| `conductivity` | number | no | Key this to make the lightning wander smoothly from one shape to the next |
| `core_radius` | number | no | Radius of the bright core in pixels |
| `glow_radius` | number | no | Radius of the glow in pixels |
| `glow_color` | text | no | Color of the glow |
| `forking` | number | no | Chance of a fork at each bend, in percent |

### `fx_fractal`

**Fractal**. Draws the Mandelbrot or Julia set, plain or inverted, colored through a cycling palette.

- MCP tool: `slate_fx_fractal`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `set` | number | no | 0 Mandelbrot, 1 Julia, 2 inverted Mandelbrot, 3 inverted Julia |
| `center` | text | no | Point of the complex plane at the middle of the layer |
| `zoom` | number | no | Magnification in percent; 100 fits the whole set in the height |
| `julia` | text | no | The constant of the Julia set |
| `escape_limit` | number | no | Most steps tried before a point counts as inside the set |
| `palette` | number | no | 0 hue cycle, 1 lightness, 2 black and white, 3 fire |
| `cycle_steps` | number | no | Steps for one trip through the palette |
| `cycle_offset` | number | no | Turns the palette, in degrees; key it to make the colors flow |

### `fx_light_burst`

**Light burst**. Throws rays of the layer's own light out from a center, straight, fading or gathering toward the center, in the picture's colors or one color.

- MCP tool: `slate_fx_light_burst`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `center` | text | no | Where the rays come from, in percent of width and height |
| `intensity` | number | no | Strength of the rays, in percent |
| `ray_length` | number | no | Length of the rays toward the center, in percent |
| `burst` | number | no | 0 straight, 1 fade, 2 center |
| `set_color` | number | no | 1 paints the rays in one color |
| `color` | text | no | Ray color when set_color is on |

### `fx_radio_waves`

**Radio waves**. Sends out rings or polygons from a producer point at a steady rate; they grow, spin, thin out and fade over their life.

- MCP tool: `slate_fx_radio_waves`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `producer` | text | no | Where the waves start, in percent of width and height |
| `sides` | number | no | 0 for circles, or the number of sides of a polygon |
| `frequency` | number | no | Waves sent out each second |
| `velocity` | number | no | How fast the waves grow, in pixels a second |
| `lifespan` | number | no | Seconds each wave lasts |
| `spin` | number | no | How fast polygons turn, in degrees a second |
| `color` | text | no | Wave color |
| `stroke_width` | text | no | Width of a new wave and of a dying one, in pixels |

### `fx_threads`

**Threads**. Weaves the layer into threads running across and down, passing over and under each other, with rounded shading and a fiber texture.

- MCP tool: `slate_fx_threads`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `width` | number | no | Spacing of the threads running down, in pixels |
| `height` | number | no | Spacing of the threads running across, in pixels |
| `overlaps` | number | no | How many threads one thread passes over before it goes under |
| `direction` | number | no | Turn of the weave, in degrees |
| `center` | text | no | Center of the weave, in percent of width and height |
| `coverage` | number | no | How much of each cell the thread fills, in percent |
| `shadowing` | number | no | How dark the threads get toward their edges, in percent |
| `texture` | number | no | Strength of the fiber texture, in percent |

### `fx_paint_bucket`

**Paint bucket**. Floods the area around a point with a color, spreading through pixels alike in color, straight color, transparency, opacity or alpha, with a soft edge.

- MCP tool: `slate_fx_paint_bucket`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `fill_point` | text | no | Where the fill starts, in percent of width and height |
| `fill_selector` | number | no | What must match: 0 color and alpha, 1 straight color, 2 transparency, 3 opacity, 4 alpha channel |
| `tolerance` | number | no | How different a pixel may be and still fill, in percent |
| `color` | text | no | Fill color |
| `opacity` | number | no | Strength of the fill, in percent |
| `feather` | number | no | Softness of the fill's edge, in pixels |
| `blend` | number | no | 0 over the picture, 1 behind it, 2 the fill alone |

### `fx_linear_color_key`

**Linear color key**. Keys or keeps a color by how far each pixel is from it in RGB, in hue or in chroma, with a matching tolerance and softness.

- MCP tool: `slate_fx_linear_color_key`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `key_color` | text | no | The color to match |
| `match_colors` | number | no | 0 using RGB, 1 using hue, 2 using chroma |
| `matching_tolerance` | number | no | How far from the color still counts as a full match, in percent |
| `matching_softness` | number | no | Width of the soft edge past the tolerance, in percent |
| `key_operation` | number | no | 0 makes the matching colors transparent, 1 keeps only them |

### `fx_spill_suppressor`

**Advanced spill suppressor**. Takes screen spill out of a keyed subject: standard limits the screen color, ultra works only near the key hue and can desaturate, correct the color and restore lost brightness.

- MCP tool: `slate_fx_spill_suppressor`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `method` | number | no | 0 standard, 1 ultra |
| `key_color` | text | no | The screen color whose spill is removed |
| `tolerance` | number | no | How far from the key hue the ultra method still works, in percent |
| `desaturate` | number | no | How much spilled areas lose their color, in percent |
| `spill_range` | number | no | How hard the ultra method limits the screen color, in percent |
| `spill_color_correction` | number | no | How much of the removed spill comes back as the opposite color, in percent |
| `luma_correction` | number | no | How much of the lost brightness is restored, in percent |

### `fx_wire_removal`

**Simple wire removal**. Paints out a thin wire or rig between two points by filling it from either side, from another frame or by pushing the edges in, with a soft edge and mirror blending.

- MCP tool: `slate_fx_wire_removal`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `point_a` | text | no | One end of the wire, in percent of width and height |
| `point_b` | text | no | The other end, in percent of width and height |
| `removal_style` | number | no | 0 fade across, 1 frame offset, 2 displace, 3 displace horizontally |
| `thickness` | number | no | Width of the wire in pixels |
| `slope` | number | no | Softness of the edge, in percent of the half width |
| `mirror_blend` | number | no | Mixes in the picture mirrored across the wire, in percent |
| `frame_offset` | number | no | Frames away from which the frame offset style takes its fill |

### `fx_difference_matte`

**Difference matte**. Makes transparent whatever matches a clean plate on another layer, with tolerance, softness and a blur before the comparison.

- MCP tool: `slate_fx_difference_matte`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `difference_layer` | number | no | Id of the clean plate layer; 0 for none |
| `view` | number | no | 0 the keyed result, 1 the matte alone |
| `matching_tolerance` | number | no | How different a pixel must be to stay, in percent |
| `matching_softness` | number | no | Width of the soft edge past the tolerance, in percent |
| `blur_before_difference` | number | no | Blur on both layers before comparing, in pixels |

### `fx_inner_outer_key`

**Inner/outer key**. Pulls a soft-edged subject from between a mask around its inside and a mask around its outside, or across the edge of a single mask, by comparing each edge pixel with the colors on either side.

- MCP tool: `slate_fx_inner_outer_key`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `foreground` | number | no | Mask inside the subject, counting from 1 |
| `background` | number | no | Mask outside the subject; 0 uses the foreground mask alone |
| `single_mask_highlight_radius` | number | no | Half the width of the edge band around a single mask, in pixels |
| `edge_thin` | number | no | Pulls the edge in, in pixels |
| `edge_feather` | number | no | Softens the edge, in pixels |
| `edge_threshold` | number | no | Edge values below this become transparent, in percent |
| `invert_extraction` | number | no | 1 keeps the outside instead |
| `blend_with_original` | number | no | Mixes the result back with the untouched layer, in percent |

### `fx_key_cleaner`

**Key cleaner**. Rebuilds detail in a keyed edge by smoothing the matte only between pixels of like color, steadies it against the neighboring frames, and sets its contrast.

- MCP tool: `slate_fx_key_cleaner`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `edge_radius` | number | no | How far the edge is rebuilt, in pixels |
| `reduce_chatter` | number | no | 1 averages the edge with the frames before and after |
| `alpha_contrast` | number | no | Contrast of the cleaned edge, in percent |
| `strength` | number | no | How much of the cleaning is used, in percent |

### `fx_keylight`

**Keylight**. Screen keyer with screen gain and balance, clip black and white, despot, shrink or grow, softness and despill, viewed as the result, the screen matte or its status.

- MCP tool: `slate_fx_keylight`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `screen_color` | text | no | Color of the screen |
| `screen_gain` | number | no | How strongly the screen color is taken out, in percent |
| `screen_balance` | number | no | Which of the other two colors the screen is measured against, in percent |
| `clip` | text | no | Clip black and clip white of the screen matte, in percent |
| `shrink_grow` | number | no | Pulls the matte in or pushes it out, in pixels |
| `softness` | number | no | Blurs the matte, in pixels |
| `despot` | number | no | Removes specks and holes up to this size from the matte, in pixels |
| `view` | number | no | 0 final result, 1 screen matte, 2 status: black, white and gray for partly keyed |

### `fx_hex_tile`

**Hex tile**. Tiles the layer in hexagons that repeat its middle hexagon, turned and centered anywhere, with smearing back toward the untiled picture.

- MCP tool: `slate_fx_hex_tile`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `radius` | number | no | Size of a hexagon from its center to a corner, in pixels |
| `center` | text | no | Center of the tiling, in percent of width and height |
| `rotate` | number | no | Turn of the tiling, in degrees |
| `smearing` | number | no | How far each tile slides back to its own part of the picture, in percent |

### `fx_mr_smoothie`

**Mr. Smoothie**. Recolors the layer with a smooth, liquid palette taken from a line across the picture, indexed by a softened brightness, channel, hue or saturation.

- MCP tool: `slate_fx_mr_smoothie`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `property` | number | no | Value that picks the color: 0 luminance, 1 red, 2 green, 3 blue, 4 alpha, 5 hue, 6 saturation |
| `smoothness` | number | no | How much the picture is softened first, in pixels |
| `sample_a` | text | no | Start of the line the palette is taken from, in percent of width and height |
| `sample_b` | text | no | End of that line, in percent of width and height |
| `phase` | number | no | Shifts the palette, in degrees; key it to make the colors flow |
| `color_loop` | number | no | How many times the palette repeats |
| `flip` | number | no | 1 runs the palette the other way |

### `fx_plastic`

**Plastic**. Raises the layer into a lit plastic relief shaped by its own brightness, with height, softness, cut, light direction and strength, ambient light, highlight and roughness.

- MCP tool: `slate_fx_plastic`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `height` | number | no | How tall the relief is, in percent |
| `softness` | number | no | How rounded the relief is, in pixels |
| `cut_min` | number | no | Brightness below which the surface stays flat, in percent |
| `light_direction` | number | no | Direction the light comes from, in degrees |
| `light_intensity` | number | no | Strength of the light, in percent |
| `ambient` | number | no | Light that reaches every part, in percent |
| `specular` | number | no | Strength of the highlight, in percent |
| `roughness` | number | no | How broad and dull the highlight is, in percent |

### `fx_grid_wipe`

**Grid wipe**. Wipes the layer away as a grid of tiles that shrink in turn from a center, in doors, radial or rectangular order, turned to any angle.

- MCP tool: `slate_fx_grid_wipe`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `completion` | number | no | How far the wipe has gone, in percent |
| `center` | text | no | Where the wipe starts, in percent of width and height |
| `rotation` | number | no | Turn of the grid, in degrees |
| `border` | number | no | Softness of the tile edges, in pixels |
| `tiles` | number | no | Number of tiles across |
| `shape` | number | no | Order the tiles go in: 0 doors, 1 radial, 2 rectangular |
| `reverse_transition` | number | no | 1 starts from the outside instead |

### `fx_twister`

**Twister**. Twists the layer over like a ribbon along an axis, showing a backside layer as it turns, with shading.

- MCP tool: `slate_fx_twister`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `completion` | number | no | How far the twist has travelled, in percent |
| `backside` | number | no | Id of the layer seen on the back; 0 uses this layer |
| `shading` | number | no | 1 darkens the ribbon as it turns away |
| `center` | text | no | A point on the axis, in percent of width and height |
| `axis` | number | no | Direction the twist travels along, in degrees |

### `fx_warpomatic`

**WarpoMatic**. Dissolves the layer into another in the order of its brightness, contrast or difference, warping both along the slopes as they pass.

- MCP tool: `slate_fx_warpomatic`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `completion` | number | no | How far the change has gone, in percent |
| `layer_to_reveal` | number | no | Id of the layer that shows through; 0 reveals nothing |
| `reactor` | number | no | What sets the order: 0 brightness, 1 contrast, 2 difference from the revealed layer |
| `smoothness` | number | no | How much the order map is softened, in pixels |
| `warp_amount` | number | no | How far the pictures are pushed while they change, in pixels for a steep slope |
| `warp_direction` | number | no | 0 both pushed the same way, 1 opposing, 2 twisting |
| `blend_span` | number | no | How gradual the change is at each point, in percent |

### `fx_turbulent_noise`

**Turbulent noise**. Fills the layer with fractal noise, basic, turbulent smooth, turbulent sharp or dynamic, with contrast, brightness, scale, complexity, evolution, an offset and invert.

- MCP tool: `slate_fx_turbulent_noise`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `fractal_type` | number | no | 0 basic, 1 turbulent smooth, 2 turbulent sharp, 3 dynamic |
| `contrast` | number | no | Contrast in percent |
| `brightness` | number | no | Brightness shift in percent |
| `scale` | number | no | Size of the largest features in pixels |
| `complexity` | number | no | Layers of finer noise |
| `evolution` | number | no | Shape of the noise, in degrees; key it to make the noise move |
| `offset_turbulence` | text | no | Moves the noise, in percent of width and height |
| `invert` | number | no | 1 swaps light and dark |

### `fx_force_motion_blur`

**Force motion blur**. Blurs the layer's own motion by averaging it at several moments across a shutter, even for nested and effect-made movement.

- MCP tool: `slate_fx_force_motion_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `motion_blur_samples` | number | no | Moments averaged |
| `shutter_angle` | number | no | How long the shutter stays open, in degrees of one frame |
| `shutter_phase` | number | no | When the shutter opens, in degrees of one frame from the current time |

### `fx_wide_time`

**Wide time**. Averages the layer over a span of frames before and after the current one, for long, smeared motion.

- MCP tool: `slate_fx_wide_time`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `forward_steps` | number | no | Frames after the current one that are averaged in |
| `backward_steps` | number | no | Frames before the current one that are averaged in |
| `step` | number | no | Frames between the averaged moments |

### `fx_pixel_motion_blur`

**Pixel motion blur**. Measures how every part of the picture moves to the next frame and blurs it along that motion, like a camera shutter.

- MCP tool: `slate_fx_pixel_motion_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `shutter_angle` | number | no | How long the shutter stays open, in degrees of one frame |
| `shutter_samples` | number | no | Samples taken along each motion |

### `fx_timewarp`

**Timewarp**. Retimes the layer by a speed or a keyed source frame, showing whole frames, mixed frames or frames built from the motion between them, with source crops.

- MCP tool: `slate_fx_timewarp`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `speed` | number | no | Playback speed in percent of real time |
| `adjust_time_by` | number | no | 0 by speed, 1 by the source frame |
| `source_frame` | number | no | The source frame shown; key it to drive the timing |
| `method` | number | no | 0 whole frames, 1 frame mix, 2 pixel motion |
| `source_crops` | text | no | Pixels at the left, top, right and bottom replaced by the nearest pixels inside |

### `fx_card_dance`

**Card dance**. Cuts the layer into a grid of cards that lift, turn and grow in depth by the brightness of a gradient layer, seen through a perspective camera.

- MCP tool: `slate_fx_card_dance`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `rows` | number | no | Rows of cards |
| `columns` | number | no | Columns of cards |
| `gradient_layer` | number | no | Id of the layer whose brightness drives the cards; 0 uses this layer |
| `z_position` | number | no | How far a bright card moves toward or away from the camera, in pixels |
| `x_rotation` | number | no | Tilt of a bright card, in degrees |
| `y_rotation` | number | no | Swing of a bright card, in degrees |
| `z_rotation` | number | no | Spin of a bright card, in degrees |
| `scale` | number | no | Growth of a bright card, in percent |

### `fx_pixel_polly`

**Pixel polly**. Breaks the layer into squares or triangles that fly out from a force center, spin and fall.

- MCP tool: `slate_fx_pixel_polly`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `force` | number | no | How hard the pieces are thrown |
| `gravity` | number | no | How fast the pieces fall |
| `spinning` | number | no | How fast the pieces spin, in degrees a second |
| `force_center` | text | no | Where the pieces are thrown from, in percent of width and height |
| `grid_spacing` | number | no | Size of the pieces in pixels |
| `object` | number | no | 0 squares, 1 triangles |
| `start_time` | number | no | When the layer breaks, in seconds |
| `direction_randomness` | number | no | How much the pieces stray from flying straight out, in percent |

### `fx_wave_world`

**Wave world**. Simulates water waves spreading from two pulsing producers and draws the water's height as a gray map, ready to displace or light other layers.

- MCP tool: `slate_fx_wave_world`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `grid_resolution` | number | no | Cells across the simulated water |
| `wave_speed` | number | no | How fast the waves travel, in cells a step |
| `damping` | number | no | How fast the waves die away, in percent a second |
| `producer_1` | text | no | First wave source, in percent of width and height |
| `producer_2` | text | no | Second wave source, in percent of width and height |
| `amplitude` | number | no | Height of the pulses |
| `frequency` | number | no | Pulses a second |
| `brightness` | number | no | How strongly height shows as light and dark, in percent |

### `fx_hair`

**Hair**. Grows strands of hair from the layer, colored by the layer or one color, that droop under their weight.

- MCP tool: `slate_fx_hair`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `length` | number | no | Length of a strand in pixels |
| `thickness` | number | no | Width of a strand in pixels |
| `weight` | number | no | How much the strands droop |
| `density` | number | no | Strands for every thousand pixels of the frame |
| `hairfall` | number | no | Alpha the layer needs for a strand to grow there, in percent |
| `fixed_color` | number | no | 1 colors every strand with the color below |
| `color` | text | no | Strand color when fixed color is on |
| `seed` | number | no | Picks a different arrangement |

### `fx_mr_mercury`

**Mr. Mercury**. Squirts lit, liquid-metal blobs from a producer that fly, fall and run together, colored by the layer at the producer.

- MCP tool: `slate_fx_mr_mercury`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `producer` | text | no | Where the blobs come from, in percent of width and height |
| `radius` | number | no | Size of a blob in pixels |
| `birth_rate` | number | no | Blobs a second |
| `longevity` | number | no | Seconds a blob lasts |
| `velocity` | number | no | Starting speed in pixels a second |
| `gravity` | number | no | Pull downward in pixels a second squared |
| `light_direction` | number | no | Direction the light comes from, in degrees |
| `influence` | number | no | How far each blob reaches to run into others |

### `fx_foam`

**Foam**. Blows bubbles from a producer that rise, wobble, grow and pop, drawn with a colored rim and a highlight.

- MCP tool: `slate_fx_foam`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `producer` | text | no | Where the bubbles come from, in percent of width and height |
| `size` | number | no | Size of a bubble in pixels |
| `birth_rate` | number | no | Bubbles a second |
| `lifespan` | number | no | Seconds a bubble lasts before it pops |
| `velocity` | number | no | How fast the bubbles rise, in pixels a second |
| `wobble` | number | no | How far the bubbles sway, in pixels |
| `color` | text | no | Color of the bubble rims |
| `seed` | number | no | Picks a different stream of bubbles |

### `fx_particle_playground`

**Particle playground**. Fires particles from a cannon or releases a grid of them, with a direction, speed and gravity.

- MCP tool: `slate_fx_particle_playground`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `emitter` | number | no | 0 cannon, 1 grid |
| `position` | text | no | Where the cannon sits, in percent of width and height |
| `direction` | number | no | Direction the particles fly, in degrees |
| `velocity` | number | no | Starting speed in pixels a second |
| `rate` | number | no | Particles a second from the cannon, or particles across the grid |
| `gravity` | number | no | Pull downward in pixels a second squared |
| `radius` | number | no | Size of a particle in pixels |
| `color` | text | no | Particle color |

### `fx_particle_world_3d`

**Particle world 3D**. Sprays particles into a 3D world where they fall, bounce off a floor and are seen through an orbiting camera.

- MCP tool: `slate_fx_particle_world_3d`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `producer` | text | no | Where the particles start, in percent of width and height |
| `birth_rate` | number | no | Particles a second |
| `longevity` | number | no | Seconds a particle lasts |
| `physics` | text | no | Starting speed and gravity, in pixels a second and a second squared |
| `floor` | number | no | How far below the producer the floor is, in pixels |
| `camera` | text | no | Turn and tilt of the camera around the producer, in degrees |
| `size` | number | no | Size of a particle in pixels at the producer's distance |
| `color` | text | no | Particle color |

### `fx_channel_extract`

**3D channel extract**. Shows one channel of a render pass layer as a picture: depth between a black and a white point, object IDs as colors, surface normals worked out from the depth, or coverage.

- MCP tool: `slate_fx_channel_extract`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `depth_layer` | number | no | Id of the pass layer, brighter meaning farther or a higher ID; 0 uses this layer |
| `channel` | number | no | 0 Z depth, 1 object ID, 2 surface normals, 3 coverage |
| `black_point` | number | no | Value shown as black, in percent |
| `white_point` | number | no | Value shown as white, in percent |

### `fx_depth_matte`

**Depth matte**. Keeps what is nearer than a depth read from a pass layer, with a soft edge, or what is farther when inverted.

- MCP tool: `slate_fx_depth_matte`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `depth_layer` | number | no | Id of the depth pass layer, brighter meaning farther; 0 uses this layer |
| `depth` | number | no | Depth where the cut happens, in percent |
| `feather` | number | no | Width of the soft edge, in percent of the depth range |
| `invert` | number | no | 1 keeps what is farther instead |

### `fx_depth_of_field`

**Depth of field**. Blurs the layer by how far each point lies from a focal plane, read from a depth pass layer, with a focal thickness and a bias toward near or far.

- MCP tool: `slate_fx_depth_of_field`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `depth_layer` | number | no | Id of the depth pass layer, brighter meaning farther; 0 uses this layer |
| `focal_distance` | number | no | Depth in sharp focus, in percent |
| `maximum_radius` | number | no | Largest blur in pixels |
| `focal_thickness` | number | no | Depth range kept sharp around the focal distance, in percent |
| `focal_bias` | number | no | How fast the blur grows away from focus; higher grows sooner, in percent |

### `fx_fog_3d`

**Fog 3D**. Fills the distance with fog by the depth from a pass layer, between a start and an end depth, with an opacity and a density.

- MCP tool: `slate_fx_fog_3d`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `depth_layer` | number | no | Id of the depth pass layer, brighter meaning farther; 0 uses this layer |
| `fog_color` | text | no | Color of the fog |
| `fog_start_depth` | number | no | Depth where the fog begins, in percent |
| `fog_end_depth` | number | no | Depth where the fog is thickest, in percent |
| `fog_opacity` | number | no | Strength of the fog, in percent |
| `scattering_density` | number | no | How quickly the fog thickens with depth |

### `fx_id_matte`

**ID matte**. Keeps only the object with one ID, read from an ID pass layer, with a feathered edge, inversion and coverage.

- MCP tool: `slate_fx_id_matte`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `depth_layer` | number | no | Id of the ID pass layer, whose brightness times 255 is the object ID; 0 uses this layer |
| `id_selection` | number | no | The object ID kept |
| `feather` | number | no | Softens the matte edge, in pixels |
| `invert` | number | no | 1 keeps everything but that object |
| `use_coverage` | number | no | 1 multiplies by the pass layer's alpha for clean edges |

### `fx_identifier`

**Identifier**. Shows the object IDs of a pass layer as distinct colors or gray levels, and can pick one object out.

- MCP tool: `slate_fx_identifier`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `depth_layer` | number | no | Id of the ID pass layer; 0 uses this layer |
| `display` | number | no | 0 a color for each ID, 1 the ID as a gray level |
| `highlight_id` | number | no | ID shown at full strength while the rest are dimmed; -1 for none |
| `opacity` | number | no | How much the IDs cover the layer, in percent |

### `fx_backwards`

**Backwards**. Plays the layer's sound in reverse, from the end of the layer to its start, with the left and right channels swapped if wanted.

- MCP tool: `slate_fx_backwards`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `swap_channels` | number | no | 1 swaps left and right |

### `fx_bass_treble`

**Bass and treble**. Raises or lowers the low end below 250 hertz and the high end above 4 kilohertz.

- MCP tool: `slate_fx_bass_treble`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `bass` | number | no | Low end, -100 to 100; 100 adds 15 decibels |
| `treble` | number | no | High end, -100 to 100; 100 adds 15 decibels |

### `fx_stereo_mixer`

**Stereo mixer**. Sets the level and the place between the speakers of the left and right channels on their own, and can invert the phase.

- MCP tool: `slate_fx_stereo_mixer`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `left_level` | number | no | Level of the left channel, in percent |
| `right_level` | number | no | Level of the right channel, in percent |
| `left_pan` | number | no | Where the left channel sits, -100 left to 100 right |
| `right_pan` | number | no | Where the right channel sits, -100 left to 100 right |
| `invert_phase` | number | no | 1 turns both channels upside down |

### `fx_tone`

**Tone**. Makes sound from up to five tones of one wave shape, on any layer, such as a solid, for beeps, hums and test tones.

- MCP tool: `slate_fx_tone`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `waveform` | number | no | 0 sine, 1 triangle, 2 saw, 3 square |
| `frequency_1` | number | no | First tone in hertz; 0 turns it off |
| `frequency_2` | number | no | Second tone in hertz; 0 turns it off |
| `frequency_3` | number | no | Third tone in hertz; 0 turns it off |
| `frequency_4` | number | no | Fourth tone in hertz; 0 turns it off |
| `frequency_5` | number | no | Fifth tone in hertz; 0 turns it off |
| `level` | number | no | Loudness of all tones together, in percent of full scale |

### `fx_rotate_sphere`

**VR rotate sphere**. Turns a 360 degree equirectangular picture by tilt, pan and roll, wrapping cleanly across the seam and the poles.

- MCP tool: `slate_fx_rotate_sphere`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `tilt` | number | no | Rotation around the side axis, in degrees |
| `pan` | number | no | Rotation around the up axis, in degrees |
| `roll` | number | no | Rotation around the view axis, in degrees |

### `fx_sphere_to_plane`

**VR sphere to plane**. Pulls an ordinary flat view out of a 360 degree picture, aimed by pan, tilt and roll with a field of view.

- MCP tool: `slate_fx_sphere_to_plane`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `field_of_view` | number | no | Width of the view, in degrees |
| `pan` | number | no | Where the view looks around, in degrees |
| `tilt` | number | no | Where the view looks up or down, in degrees |
| `roll` | number | no | Turn of the view, in degrees |

### `fx_plane_to_sphere`

**VR plane to sphere**. Places the flat layer onto a 360 degree picture at a pan, tilt and roll with a field of view, so it sits right in a headset.

- MCP tool: `slate_fx_plane_to_sphere`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `field_of_view` | number | no | How wide the layer appears, in degrees |
| `pan` | number | no | Where around the viewer the layer sits, in degrees |
| `tilt` | number | no | How high or low the layer sits, in degrees |
| `roll` | number | no | Turn of the layer, in degrees |

### `fx_vr_projection`

**VR projection**. Shows a 360 degree picture through a rectilinear, fisheye, little planet or mirror ball lens, aimed anywhere.

- MCP tool: `slate_fx_vr_projection`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `projection` | number | no | 0 rectilinear, 1 fisheye, 2 little planet, 3 mirror ball |
| `field_of_view` | number | no | How much of the sphere the lens takes in, in degrees |
| `pan` | number | no | Where the lens looks around, in degrees |
| `tilt` | number | no | Where the lens looks up or down, in degrees; -90 looks straight down |
| `roll` | number | no | Turn of the lens, in degrees |

### `fx_vr_converter`

**VR converter**. Converts a 360 degree picture between equirectangular, a 3 by 2 cube map and a 4 by 3 cube map cross.

- MCP tool: `slate_fx_vr_converter`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `input` | number | no | Layout of the layer: 0 equirectangular, 1 cube map 3 by 2, 2 cube map 4 by 3 cross |
| `output` | number | no | Layout to make, numbered as for input |

### `fx_vr_blur`

**VR blur**. Blurs a 360 degree equirectangular picture evenly on the sphere, wider toward the poles and wrapping across the seam, in pixels at the horizon.

- MCP tool: `slate_fx_vr_blur`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `blur_amount` | number | no | Blur radius at the horizon, in pixels |

### `fx_vr_sharpen`

**VR sharpen**. Sharpens a 360 degree equirectangular picture evenly on the sphere, with no seam at the edges, using a radius in pixels at the horizon.

- MCP tool: `slate_fx_vr_sharpen`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `sharpen_amount` | number | no | Strength in percent |
| `radius` | number | no | Size of the detail to bring out, in pixels at the horizon |

### `fx_vr_glow`

**VR glow**. Makes the bright parts of a 360 degree equirectangular picture glow, spread evenly on the sphere and across the seam, in pixels at the horizon.

- MCP tool: `slate_fx_vr_glow`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `luminance_threshold` | number | no | Brightness above which parts glow, in percent |
| `glow_radius` | number | no | Spread of the glow, in pixels at the horizon |
| `glow_brightness` | number | no | Strength of the glow, in percent |
| `glow_saturation` | number | no | Color of the glow, from gray at 0 to extra vivid, in percent |
| `use_tint_color` | number | no | 1 colors the glow with the tint color |
| `tint_color` | text | no | Color of the glow when the tint is on |

### `fx_vr_denoise`

**VR de-noise**. Smooths noise and grain in a 360 degree equirectangular picture while keeping edges, wider toward the poles and across the seam, in pixels at the horizon.

- MCP tool: `slate_fx_vr_denoise`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `denoise_level` | number | no | How different a neighbor may be and still be averaged in, in percent |
| `radius` | number | no | Size of the area averaged, in pixels at the horizon |

### `fx_vr_chromatic`

**VR chromatic aberrations**. Splits the red, green and blue of a 360 degree equirectangular picture around a center on the sphere, like a lens, with a falloff and no seam.

- MCP tool: `slate_fx_vr_chromatic`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `aberration_red` | number | no | How far red spreads out from the center, in percent |
| `aberration_green` | number | no | How far green spreads out from the center, in percent |
| `aberration_blue` | number | no | How far blue spreads out from the center, in percent |
| `center_point` | text | no | Center of the effect, in percent of width and height |
| `falloff_distance` | number | no | Angle from the center where the effect is full, in degrees |
| `reverse_falloff` | number | no | 1 makes the effect strongest near the center instead |

### `fx_vr_color_gradients`

**VR color gradients**. Fills a 360 degree equirectangular picture with smooth color from three points on the sphere, blending across the seam and the poles.

- MCP tool: `slate_fx_vr_color_gradients`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `point_1` | text | no | Place of the first color, in percent of width and height |
| `color_1` | text | no | First color |
| `point_2` | text | no | Place of the second color, in percent of width and height |
| `color_2` | text | no | Second color |
| `point_3` | text | no | Place of the third color, in percent of width and height |
| `color_3` | text | no | Third color |
| `gradient_power` | number | no | How tightly each color holds around its point |
| `opacity` | number | no | How much of the gradient covers the layer, in percent |

### `fx_vr_digital_glitch`

**VR digital glitch**. Tears a 360 degree equirectangular picture into jumping bands and blocks with split color and scan lines, wrapping across the seam, changing over time.

- MCP tool: `slate_fx_vr_digital_glitch`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `master_amplitude` | number | no | Strength of all the glitches, in percent |
| `distortion` | number | no | Largest jump of a torn band, in percent of the width |
| `bands` | number | no | Number of horizontal bands |
| `color_split` | number | no | Distance between red, green and blue, in pixels |
| `blocks` | number | no | Share of blocks that jump and swap colors, in percent |
| `scan_lines` | number | no | Darkening of every other line, in percent |
| `speed` | number | no | Changes per second |
| `random_seed` | number | no | Picks a different random pattern |

### `fx_vr_fractal_noise`

**VR fractal noise**. Fills a 360 degree equirectangular picture with fractal noise made on the sphere, so it has no seam and no pinching at the poles.

- MCP tool: `slate_fx_vr_fractal_noise`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `fractal_type` | number | no | 0 basic, 1 turbulent smooth, 2 turbulent sharp, 3 dynamic |
| `contrast` | number | no | Contrast in percent |
| `brightness` | number | no | Brightness shift in percent |
| `scale` | number | no | Size of the largest features, in pixels at the horizon |
| `complexity` | number | no | Layers of finer noise |
| `evolution` | number | no | Shape of the noise, in degrees; key it to make the noise change |
| `offset` | text | no | Turns the noise around the sphere, in percent of width and height |
| `invert` | number | no | 1 swaps light and dark |

### `fx_lumetri_color`

**Lumetri color**. One grade in Lumetri's order: white balance and tone, saturation, vibrance, faded film and sharpening, a hue band that shifts hue, saturation and lightness, shadow, midtone and highlight wheels, and a vignette.

- MCP tool: `slate_fx_lumetri_color`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `basic` | text | no | Temperature, tint, exposure in stops and contrast |
| `tone` | text | no | Highlights, shadows, whites and blacks |
| `creative` | text | no | Saturation in percent, vibrance, faded film and sharpen |
| `shadow_wheel` | text | no | Red, green and blue pushed into the shadows, then their lightness |
| `midtone_wheel` | text | no | Red, green and blue pushed into the midtones, then their lightness |
| `highlight_wheel` | text | no | Red, green and blue pushed into the highlights, then their lightness |
| `hue_curves` | text | no | Center hue in degrees, then saturation, hue shift in degrees and lightness for the hues around it |
| `vignette` | text | no | Amount, midpoint, roundness and feather |

### `preset_save`

**Save effect preset**. Saves a layer's effects, with their settings, keyframes and expressions, as a named preset in the project. Keyframe times are kept relative to the playhead, so applying the preset later starts its animation at the playhead then.

- MCP tool: `slate_preset_save`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `name` | text | yes | Name of the preset; an existing preset with that name is replaced |
| `about` | text | no | One line about what the preset does |

### `preset_apply`

**Apply effect preset**. Adds a preset's effects to the end of a layer's effects, with its animation starting at the playhead.

- MCP tool: `slate_preset_apply`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `name` | text | yes | Name of the preset |

### `preset_list`

**List effect presets**. Lists the project's effect presets with their effects and how many keyframes they hold.

- MCP tool: `slate_preset_list`
- Undo: not recorded

Takes no arguments.

### `preset_remove`

**Remove effect preset**. Deletes an effect preset from the project.

- MCP tool: `slate_preset_remove`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `name` | text | yes | Name of the preset |

### `preset_export`

**Export effect preset**. Writes an effect preset to a .slp file so other projects can import it.

- MCP tool: `slate_preset_export`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `name` | text | yes | Name of the preset |
| `path` | text | yes | File to write, ending in .slp |

### `preset_import`

**Import effect preset**. Reads an effect preset from a .slp file into the project.

- MCP tool: `slate_preset_import`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | yes | The .slp file |
| `name` | text | no | Name to give it; the name stored in the file when left out |

### `transition_add`

**Add transition**. Brings a layer in or takes it out with a wipe, dissolve or slide, keyframed for you at the layer's start or end.

- MCP tool: `slate_transition_add`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `kind` | text | no | linear_wipe, radial_wipe, iris_wipe, blinds, checker_wipe, dissolve, gradient_wipe, slide or barn_doors |
| `at` | text | no | in for the layer's start, out for its end; in when left out |
| `seconds` | number | no | Length of the transition; 0.5 when left out |

### `lut_apply`

**Apply LUT**. Grades a layer through an imported .cube lookup table.

- MCP tool: `slate_lut_apply`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `lut` | text | yes | Name of an imported .cube file |
| `amount` | number | no | Strength in percent |

### `lut_export`

**Export look as LUT**. Bakes a layer's color effects into a .cube lookup table that other programs and cameras can load.

- MCP tool: `slate_lut_export`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `path` | text | yes | File to write, ending in .cube |
| `size` | number | no | Points per side, 2 to 65; 33 when left out |

### `curves_set`

**Set curve points**. Sets the points of a layer's point curves for all channels or one, adding the effect when the layer has none. Each point maps an input tone to an output tone, in percent.

- MCP tool: `slate_curves_set`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `channel` | text | no | master, red, green or blue; master when left out |
| `points` | text | yes | Up to four input,output pairs from 0 to 100, such as "25,15 75,90"; the curve also runs through 0,0 and 100,100 unless a point sits on those ends |

### `curves_reset`

**Reset curves**. Straightens a layer's point curves again, for one channel or all of them.

- MCP tool: `slate_curves_reset`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Layer name or its number from the top; the selected layer when left out |
| `channel` | text | no | all, master, red, green or blue; all when left out |

## Text

### `text_paragraph`

**Paragraph settings**. Sets a text layer's paragraph alignment, indents and spacing. Justified alignments stretch every line of paragraph text to the box width except the last, which goes left, center or right (justify_all stretches it too). Indents push lines in from the box edges, with indent_first adding to the first line of each paragraph; spacing adds room before and after each paragraph.

- MCP tool: `slate_text_paragraph`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Text layer; the selected layer when left out |
| `align` | text | no | left, center, right, justify_left, justify_center, justify_right or justify_all |
| `indent_left` | number | no | Indent from the left edge, in pixels |
| `indent_right` | number | no | Indent from the right edge, in pixels |
| `indent_first` | number | no | Extra indent for the first line of each paragraph, in pixels; negative hangs it out |
| `space_before` | number | no | Room before each paragraph after the first, in pixels |
| `space_after` | number | no | Room after each paragraph, in pixels |

### `text_box`

**Paragraph box**. Turns a text layer into paragraph text that wraps inside a box, or back to point text with width 0. The box's top left corner sits at the layer's position.

- MCP tool: `slate_text_box`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Text layer; the selected layer when left out |
| `width` | number | yes | Box width in pixels; 0 for point text |
| `height` | number | no | Box height in pixels; lines below it are left out; 0 for no limit |

### `font_list`

**List fonts**. Lists the font families installed on this computer with their styles, read by Slate's own TrueType and OpenType reader.

- MCP tool: `slate_font_list`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `family` | text | no | Only families whose name contains this |
| `most` | number | no | Most families to list; 200 when left out |

### `font_add`

**Add font file**. Adds a .ttf, .otf or .ttc file from any folder to this session's fonts without installing it, for fonts that travel with a project.

- MCP tool: `slate_font_add`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | yes | Path to the font file |

### `text_font`

**Set font**. Sets a text layer's font family and style from the installed fonts. Leave the family out to go back to the system face.

- MCP tool: `slate_text_font`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `layer` | text | no | Text layer; the selected layer when left out |
| `family` | text | no | Font family from font_list, such as Georgia |
| `style` | text | no | Style such as Bold or Italic; the layer's bold switch picks Bold or Regular when left out |

## Plugin

### `plugin_tool_use`

**Use a plugin tool**. Uses a viewer tool a plugin added, the same as pressing in the viewer at x and y, dragging to to_x and to_y and letting go, as one undo step. Points are in composition pixels.

- MCP tool: `slate_plugin_tool_use`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `tool` | text | yes | The tool's name or title, as plugin_list reports it |
| `comp` | text | no | Composition name; the open one when left out |
| `x` | number | yes | Where the press starts, in composition pixels from the left |
| `y` | number | yes | Where the press starts, in composition pixels from the top |
| `to_x` | number | no | Where the drag ends; x when left out |
| `to_y` | number | no | Where the drag ends; y when left out |
| `shift` | true or false | no | true holds Shift down |

### `plugin_panel_press`

**Press a plugin panel item**. Presses a button or flips a checkbox in a panel a plugin added, the same as clicking it in the Plugin panels view. Script panels run the action the button names and return its result.

- MCP tool: `slate_plugin_panel_press`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `panel` | text | yes | The panel's name or title, as plugin_list reports it |
| `item` | text | yes | The label of the button or checkbox |

### `plugin_list`

**List plugins**. Lists the plugins Slate has loaded with what each adds, its command, hotkey and flags, whether it is on, loaded or asleep until its next run, how often it ran and its last problem; the plugin files that could not be loaded and why; the libraries skipped because they are not Slate plugins; and the plugin options.

- MCP tool: `slate_plugin_list`
- Undo: not recorded

Takes no arguments.

### `plugin_run`

**Run a plugin command**. Runs a plugin's command, the run function of its descriptor, with an argument, the same as choosing it in Edit > Plugins, pressing its hotkey or picking it in the finder. The run is one undo step. A plugin asleep since its last run is loaded first, and one marked SLATE_PLUGIN_UNLOAD is unloaded again afterwards. Returns what the plugin wrote to the log during the run.

- MCP tool: `slate_plugin_run`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `name` | text | yes | The plugin's name or its command's name, as plugin_list reports it |
| `arg` | text | no | Text handed to the plugin's run function; empty when left out |

### `plugin_option`

**Set a plugin option**. Sets an option plugins read with host->option, the same as starting Slate with --plugin-option name:value, or reads it back when value is left out.

- MCP tool: `slate_plugin_option`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `name` | text | yes | The option's name, usually the plugin's own |
| `value` | text | no | The option's text; left out, the current value is returned |

### `plugin_enable`

**Turn a plugin on or off**. Turns a plugin's effects and actions on or off. A plugin that crashed is turned off; turning it on again clears the problem.

- MCP tool: `slate_plugin_enable`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `plugin` | text | yes | The plugin's name, as plugin_list reports it |
| `on` | true or false | no | true turns it on, false off; switches when left out |

### `plugin_log`

**Plugin messages**. Returns what plugins wrote to Slate's log and how many plugin crashes were caught.

- MCP tool: `slate_plugin_log`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `clear` | true or false | no | true empties the log afterwards |

## View

### `timeline_reveal`

**Reveal properties**. Opens the selected layer, or every layer when none is selected, in the timeline to show one property, the animated ones, the effects, the masks, everything or nothing.

- MCP tool: `slate_timeline_reveal`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `show` | text | no | position, scale, rotation, opacity, anchor, keyed, effects, masks, all or none; all when left out |

### `reveal_position`

**Show position**. Shows only Position for the selected layers in the timeline.

- MCP tool: `slate_reveal_position`
- Undo: not recorded
- Shortcut: P

Takes no arguments.

### `reveal_scale`

**Show scale**. Shows only Scale for the selected layers in the timeline.

- MCP tool: `slate_reveal_scale`
- Undo: not recorded
- Shortcut: S

Takes no arguments.

### `reveal_rotation`

**Show rotation**. Shows only Rotation for the selected layers in the timeline.

- MCP tool: `slate_reveal_rotation`
- Undo: not recorded
- Shortcut: R

Takes no arguments.

### `reveal_opacity`

**Show opacity**. Shows only Opacity for the selected layers in the timeline.

- MCP tool: `slate_reveal_opacity`
- Undo: not recorded
- Shortcut: T

Takes no arguments.

### `reveal_anchor`

**Show anchor point**. Shows only the anchor point for the selected layers in the timeline.

- MCP tool: `slate_reveal_anchor`
- Undo: not recorded
- Shortcut: A

Takes no arguments.

### `reveal_keyed`

**Show animated properties**. Shows every property with keyframes for the selected layers in the timeline, effect and mask settings included.

- MCP tool: `slate_reveal_keyed`
- Undo: not recorded
- Shortcut: U

Takes no arguments.

### `reveal_effects`

**Show effects**. Shows the effects and their settings for the selected layers in the timeline.

- MCP tool: `slate_reveal_effects`
- Undo: not recorded
- Shortcut: E

Takes no arguments.

### `reveal_masks`

**Show masks**. Shows the masks for the selected layers in the timeline.

- MCP tool: `slate_reveal_masks`
- Undo: not recorded
- Shortcut: M

Takes no arguments.

### `view_columns`

**Switches or modes**. Shows the layer switches or the blend mode, preserve transparency and track matte columns in the timeline.

- MCP tool: `slate_view_columns`
- Undo: not recorded
- Shortcut: F4

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `show` | text | no | switches or modes; swaps when left out |

### `view_bin_search`

**Search the bin**. Shows only the compositions and footage in the bin whose names contain the text, ignoring case, and lists them. Empty text shows everything.

- MCP tool: `slate_view_bin_search`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `text` | text | no | Part of a name; leave out to show everything |

### `view_theme`

**Switch theme**. Switches between the dark and light theme, or sets the one named.

- MCP tool: `slate_view_theme`
- Undo: not recorded
- Shortcut: Ctrl+T

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `theme` | text | no | dark or light; switches when left out |

### `view_motion`

**Interface motion**. Sets how much the interface animates: full, reduced or off. Steps to the next level when none is named.

- MCP tool: `slate_view_motion`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `level` | text | no | full, reduced or off |

### `view_finder`

**Find anything**. Opens the finder, which lists every action and runs typed commands.

- MCP tool: `slate_view_finder`
- Undo: not recorded
- Shortcut: Ctrl+F

Takes no arguments.

### `inspector_open`

**Open inspector list**. Opens the blend mode, track matte or matte type list under its row in the inspector for the selected layer, or a property's expression editor, or closes them.

- MCP tool: `slate_inspector_open`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `list` | text | yes | blend, matte, matte_mode, expression or none |
| `property` | text | no | For list=expression, the property to edit, such as opacity or fx1.radius |

### `graph_mode`

**Value or speed graph**. Shows the graph editor with value curves or with speed graphs, where each keyframe's Bezier handles can be dragged.

- MCP tool: `slate_graph_mode`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `mode` | text | yes | value or speed |

### `scope_view`

**Choose scope**. Shows the waveform, the red, green and blue parade or the vectorscope in the Scopes panel. Steps to the next one when none is named.

- MCP tool: `slate_scope_view`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `scope` | text | no | waveform, parade or vectorscope |

### `view_angles`

**Multicam angles**. Shows every camera of a multicam composition beside the program picture. Click one, or press its number, to cut to it at the playhead, also while playing.

- MCP tool: `slate_view_angles`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `on` | true or false | no | true shows the angles, false hides them; switches when left out |

### `view_timeline`

**Zoom and scroll timeline**. Zooms the timeline in on time and scrolls it sideways to a time or down to a layer row, the same as Ctrl+wheel, Shift+wheel, the wheel and the scroll bars.

- MCP tool: `slate_view_timeline`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `zoom` | number | no | How far to zoom in, from 1 (the whole composition fits) to 64 |
| `start` | number | no | Seconds to show at the left edge of the lanes |
| `row` | number | no | Layer row to show at the top, counting from 0 |
| `fit` | true or false | no | true zooms back out so the whole composition fits |

### `view_graph`

**Graph editor**. Switches the timeline between layer bars and the value curves of the selected layer's animated properties.

- MCP tool: `slate_view_graph`
- Undo: not recorded
- Shortcut: Shift+F3

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `on` | true or false | no | true shows the curves, false the layer bars; switches when left out |

### `view_watch`

**Watch mode**. Shows an agent's work as it happens: its cursor moves to what it is about to change, the change is highlighted, and a strip says in plain words what it did. Off by default.

- MCP tool: `slate_view_watch`
- Undo: not recorded
- Shortcut: Ctrl+Shift+W

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `on` | true or false | no | true turns it on, false off; switches when nothing else is given |
| `pace` | text | no | slow, normal or fast |
| `paused` | true or false | no | Hold the agent's next steps until resumed |
| `stopped` | true or false | no | Refuse the agent's steps until allowed again |

### `view_state`

**Interface state**. Reports the workspace, theme, motion level and whether the finder is open.

- MCP tool: `slate_view_state`
- Undo: not recorded

Takes no arguments.

### `viewer_region`

**Region of interest**. Renders only a rectangle of the composition in the viewer, which makes heavy compositions preview faster. Effects that spread pixels see only what is inside it. Final renders are never cut.

- MCP tool: `slate_viewer_region`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `on` | true or false | no | true uses a region, false the whole frame; switches when nothing is given |
| `x` | number | no | Left edge in composition pixels |
| `y` | number | no | Top edge in composition pixels |
| `width` | number | no | Width in composition pixels |
| `height` | number | no | Height in composition pixels |

### `preview_proxies`

**Use proxies**. Shows movie footage from its smaller proxy files in the viewer when it has them. Final renders always use the full footage.

- MCP tool: `slate_preview_proxies`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `on` | true or false | no | true uses proxies, false the full footage; switches when left out |

### `preview_drafts`

**Draft resolution**. Composes the viewer at a half or a quarter of the composition size when the viewer is that much smaller and nothing in the frame is measured in pixels: no effects, masks, paint, pins, roto, fills, 3D or adjustment layers. Final renders are always full size.

- MCP tool: `slate_preview_drafts`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `on` | true or false | no | true allows draft resolution, false always composes at full size; switches when left out |

### `video_hardware`

**Hardware video decoding**. Decodes H.264 footage on the graphics card when it can, through Direct3D 11 video decoding, and falls back to the processor for anything it cannot take. Reports whether it is on, whether the card offers it and how many frames it has decoded.

- MCP tool: `slate_video_hardware`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `on` | true or false | no | true decodes on the graphics card where possible, false always on the processor; reports the setting when left out |

### `viewer_set`

**Viewer options**. Sets how the viewer shows the composition: zoom, where it is centered, resolution, which channel, exposure, and the rulers, guides, grid, thirds, safe margins and alpha boundary. Reports every option.

- MCP tool: `slate_viewer_set`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `zoom` | text | no | fit, in, out or a percentage such as 50, 100 or 400 |
| `center_x` | number | no | Composition pixel shown at the middle of the viewer, across |
| `center_y` | number | no | Composition pixel shown at the middle of the viewer, down |
| `resolution` | text | no | auto, full, half, third or quarter; auto follows the viewer size |
| `channel` | text | no | rgb, red, green, blue, alpha or straight (colors without their transparency) |
| `exposure` | number | no | Brighten or darken the view only, in stops from -10 to 10 |
| `boundary` | true or false | no | Outline where the picture turns transparent |
| `rulers` | true or false | no | Show pixel rulers along the top and left; drag from them to make guides |
| `guides` | true or false | no | Show the guides |
| `grid` | true or false | no | Show a square grid |
| `grid_step` | number | no | Grid spacing in composition pixels; 100 when left out |
| `thirds` | true or false | no | Show lines that divide the frame in thirds |
| `safe` | true or false | no | Show the action-safe and title-safe margins and the center |
| `snap` | true or false | no | Snap layers you move to the frame's edges and center, guides and other layers; Ctrl while dragging flips it |

### `viewer_guide`

**Viewer guides**. Adds a guide at a composition pixel, removes one or removes them all.

- MCP tool: `slate_viewer_guide`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `change` | text | no | add, remove or clear; add when left out |
| `axis` | text | no | x for a vertical guide, y for a horizontal one |
| `at` | number | no | Place of a new guide in composition pixels |
| `index` | number | no | Which guide to remove, counting from 1 along its axis |

### `viewer_snapshot`

**Take snapshot**. Keeps a full-size picture of the current frame to compare against later.

- MCP tool: `slate_viewer_snapshot`
- Undo: not recorded
- Shortcut: Shift+F5

Takes no arguments.

### `viewer_snapshot_show`

**Show snapshot**. Shows the kept snapshot in the viewer instead of the composition, or goes back.

- MCP tool: `slate_viewer_snapshot_show`
- Undo: not recorded
- Shortcut: F5

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `on` | true or false | no | true shows the snapshot, false the composition; switches when left out |

### `viewer_view3d`

**3D view**. Picks which view of the 3D scene a viewer pane shows: the active camera, the front, left, top, back, right or bottom straight on, or one of three custom views that orbit the composition's center. Only the viewer changes; renders always use the active camera.

- MCP tool: `slate_viewer_view3d`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `view` | text | no | active, front, left, top, back, right, bottom, custom1, custom2 or custom3 |
| `pane` | number | no | Which pane of a 2 or 4 view layout, counting from 1; it becomes the active pane. The active pane when left out |
| `orbit_across` | number | no | For a custom view: degrees it is turned around the composition's center, left and right |
| `orbit_down` | number | no | For a custom view: degrees it looks down from above (negative) or up from below, -89 to 89 |
| `distance` | number | no | For a custom view: how far away it is, as a multiple of the standard camera distance, 0.2 to 20 |

### `viewer_layout`

**Viewer layout**. Splits the viewer into 1, 2 or 4 views, each with its own 3D view; click a view to make it the active one.

- MCP tool: `slate_viewer_layout`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `views` | number | yes | 1, 2 or 4 |

### `viewer_tool`

**Viewer tool**. Picks what a press in the viewer does: select (move, scale and rotate layers, drag mask points) or pen (draw mask points on the selected layer, add points on an outline, delete a point by clicking it), paint (drag to paint a stroke on the selected layer with the Paint panel's settings), or a tool a plugin added.

- MCP tool: `slate_viewer_tool`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `tool` | text | yes | select, pen, paint or a plugin tool's name |

### `viewer_tool_select`

**Selection tool**. Switches the viewer to the selection tool.

- MCP tool: `slate_viewer_tool_select`
- Undo: not recorded
- Shortcut: V

Takes no arguments.

### `viewer_tool_pen`

**Pen tool**. Switches the viewer to the pen tool for drawing masks.

- MCP tool: `slate_viewer_tool_pen`
- Undo: not recorded
- Shortcut: G

Takes no arguments.

### `viewer_tool_hand`

**Hand tool**. Switches the viewer to the hand tool: dragging moves the picture around in the viewer.

- MCP tool: `slate_viewer_tool_hand`
- Undo: not recorded
- Shortcut: H

Takes no arguments.

### `viewer_tool_zoom`

**Zoom tool**. Switches the viewer to the zoom tool: a click zooms in around the point, with Alt or Shift it zooms out.

- MCP tool: `slate_viewer_tool_zoom`
- Undo: not recorded
- Shortcut: Z

Takes no arguments.

### `viewer_tool_rotate`

**Rotate tool**. Switches the viewer to the rotate tool: dragging turns the selected layer around its anchor point.

- MCP tool: `slate_viewer_tool_rotate`
- Undo: not recorded
- Shortcut: W

Takes no arguments.

### `viewer_tool_anchor`

**Anchor tool**. Switches the viewer to the anchor tool: dragging moves the selected layer's anchor point while the picture stays put.

- MCP tool: `slate_viewer_tool_anchor`
- Undo: not recorded
- Shortcut: Y

Takes no arguments.

### `viewer_tool_shape`

**Shape tool**. Switches the viewer to the shape tool: dragging draws a new rectangle layer, Shift keeps it square.

- MCP tool: `slate_viewer_tool_shape`
- Undo: not recorded
- Shortcut: Q

Takes no arguments.

### `viewer_tool_type`

**Type tool**. Switches the viewer to the type tool: a click adds a text layer there.

- MCP tool: `slate_viewer_tool_type`
- Undo: not recorded

Takes no arguments.

### `viewer_tool_brush`

**Brush tool**. Switches the viewer to the brush, painting on the selected layer with the Paint panel's settings.

- MCP tool: `slate_viewer_tool_brush`
- Undo: not recorded
- Shortcut: Ctrl+B

Takes no arguments.

### `viewer_tool_puppet`

**Puppet tool**. Switches the viewer to the puppet tool: a click adds a pin to the selected layer, dragging a pin bends the layer.

- MCP tool: `slate_viewer_tool_puppet`
- Undo: not recorded

Takes no arguments.

### `viewer_front`

**Front view**. Shows the 3D scene straight from the front in the active pane.

- MCP tool: `slate_viewer_front`
- Undo: not recorded
- Shortcut: F10

Takes no arguments.

### `viewer_custom`

**Custom view 1**. Shows custom view 1 in the active pane; drag to orbit it and use the wheel to move closer.

- MCP tool: `slate_viewer_custom`
- Undo: not recorded
- Shortcut: F11

Takes no arguments.

### `viewer_camera`

**Active camera view**. Shows the scene through the active camera in the active pane.

- MCP tool: `slate_viewer_camera`
- Undo: not recorded
- Shortcut: F12

Takes no arguments.

### `viewer_rulers`

**Rulers**. Shows or hides the viewer's pixel rulers.

- MCP tool: `slate_viewer_rulers`
- Undo: not recorded
- Shortcut: Ctrl+R

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `on` | true or false | no | true shows them; switches when left out |

### `info_read`

**Read the Info panel**. Reports what the Info panel shows for a composition point: the color in 8-bit display values and in linear light, the top layer there, the time and frame. With x and y it also pins the Info panel to that point while the pointer is away from the viewer; without them it reads the point under the pointer.

- MCP tool: `slate_info_read`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `comp` | text | no | Composition name; the open one when left out |
| `x` | number | no | Composition pixels from the left; the pointer's point when left out |
| `y` | number | no | Composition pixels from the top |
| `pin` | true or false | no | false reads the point without pinning the panel to it; true when x and y are given |

### `paint_settings`

**Paint panel settings**. Sets the Paint panel's tool, color, brush size, hardness, opacity, duration and clone offset, which the viewer's paint tool uses for the next stroke; reports them all.

- MCP tool: `slate_paint_settings`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `tool` | text | no | brush, clone or eraser |
| `color` | text | no | Brush color as #rrggbb |
| `size` | number | no | Brush diameter in pixels, 1 to 500 |
| `hardness` | number | no | Edge hardness, 0 to 100 |
| `opacity` | number | no | Strength, 0 to 100 |
| `duration` | text | no | constant (from the playhead on), single_frame or write_on |
| `write_on` | number | no | Seconds a write-on stroke takes |
| `clone_x` | number | no | Clone source offset across, in pixels |
| `clone_y` | number | no | Clone source offset down, in pixels |

## Window

### `node_view`

**Node view**. Shows the open composition as connected nodes in a panel: sources on the left, layers in the middle and the composition's output on the right. Click a layer to select it, or a nested composition to open it.

- MCP tool: `slate_node_view`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `slot` | text | no | left, right or bottom; bottom when left out |

### `view_workspace`

**Go to workspace**. Shows one of the workspaces: edit, motion, color, audio, text, track or deliver.

- MCP tool: `slate_view_workspace`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `name` | text | yes | Workspace name |

### `panel_place`

**Move panel**. Puts a panel on the left, right or bottom of a workspace. A panel already shown elsewhere in that workspace trades places with the one it replaces. Dragging a panel by its title does the same.

- MCP tool: `slate_panel_place`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `slot` | text | yes | left, right or bottom |
| `panel` | text | yes | bin, inspector, timeline, effects, scopes, mixer, templates, character, tracker, queue, curves, nodes, scripts, script_panels, plugins or none |
| `workspace` | text | no | The workspace to change; the one shown when left out |

### `panel_size`

**Resize panels**. Sets the width of the left and right panels in pixels and the bottom panel's share of the height. Dragging the lines between panels does the same.

- MCP tool: `slate_panel_size`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `left` | number | no | Left panel width, 160 to 1200 pixels |
| `right` | number | no | Right panel width, 160 to 1200 pixels |
| `bottom` | number | no | Bottom panel share of the height, 0.15 to 0.7 |
| `workspace` | text | no | The workspace to change; the one shown when left out |

### `panel_reset`

**Reset panels**. Puts a workspace's panels back where they started, or every workspace's with workspace=all.

- MCP tool: `slate_panel_reset`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `workspace` | text | no | A workspace name or all; the one shown when left out |

### `panel_layout`

**Panel layout**. Reports which panel sits on the left, right and bottom of a workspace and their sizes.

- MCP tool: `slate_panel_layout`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `workspace` | text | no | A workspace name; the one shown when left out |

### `scriptui_list`

**Script windows**. Lists the windows, dialogs and panels JavaScript scripts opened with ScriptUI, with every control's kind, name, text, value and place.

- MCP tool: `slate_scriptui_list`
- Undo: not recorded

Takes no arguments.

### `scriptui_press`

**Press a script control**. Clicks a button, checkbox or radio button in a script window, the same as clicking it in the Script panels view, and runs its onClick. Pressing a dialog's OK or Cancel closes it and lets the script go on.

- MCP tool: `slate_scriptui_press`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `window` | text | no | The window's title or its number in scriptui_list, from 1; the first window when left out |
| `control` | text | yes | The control's name, its text, or #id from scriptui_list |

### `scriptui_set`

**Set a script control**. Types into a text field, moves a slider, ticks a checkbox or picks a list item in a script window, and runs its onChanging and onChange, the same as doing it by hand.

- MCP tool: `slate_scriptui_set`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `window` | text | no | The window's title or its number in scriptui_list, from 1; the first window when left out |
| `control` | text | yes | The control's name, its text, or #id from scriptui_list |
| `value` | text | yes | Text for text fields, true or false for checkboxes and radio buttons, a number for sliders and progress bars, an item's index from 0 or its text for lists |

### `scriptui_close`

**Close a script window**. Closes a script window, dialog or panel and runs its onClose. A dialog's show() gives the result, 2 when left out, and the script goes on.

- MCP tool: `slate_scriptui_close`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `window` | text | no | The window's title or its number in scriptui_list, from 1; the first window when left out |
| `result` | number | no | What a dialog's show() returns; 2 (cancel) when left out |

### `scriptui_panel`

**Open a script panel**. Runs a script from the ScriptUI Panels folder inside the Scripts folder as a dockable panel: the script's this is a Panel it builds into, shown as a tab in the Script panels view.

- MCP tool: `slate_scriptui_panel`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `name` | text | yes | The script's file name, such as Renamer.jsx |
| `folder` | text | no | A Scripts folder to use instead of the one in Slate's user folder |

### `scriptui_view`

**Script panels**. Shows the Script panels view, where ScriptUI windows, dialogs and panels from JavaScript scripts open as tabs.

- MCP tool: `slate_scriptui_view`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `slot` | text | no | left, right or bottom; right when left out |

## Script

### `scripts_set`

**Put a script in the panel**. Shows a script in the Scripts panel's editor: typed text, or a file whose ending picks the language. Leaves the project alone.

- MCP tool: `slate_scripts_set`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `language` | text | no | ssc, python or javascript; the panel's language when left out |
| `text` | text | no | The script itself |
| `path` | text | no | A .ssc, .py, .js or .jsx file to open instead of text |

### `scripts_run`

**Run the panel's script**. Runs the script in the Scripts panel's editor, the same as its Run button, as one undo step, and reports what it printed and the line of any error.

- MCP tool: `slate_scripts_run`
- Undo: not recorded
- Shortcut: Ctrl+Enter

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `language` | text | no | ssc, python or javascript; the panel's language when left out |

### `scripts_open`

**Open a script**. Opens a script file in the Scripts panel, from a path or a file dialog.

- MCP tool: `slate_scripts_open`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | no | The file to open; a file dialog when left out |

### `scripts_save`

**Save the panel's script**. Saves the script in the Scripts panel's editor to its file, or to a new path.

- MCP tool: `slate_scripts_save`
- Undo: not recorded

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `path` | text | no | Where to save; the file it was opened from when left out |

## 

### `scripts_menu_run`

**Run from the Scripts menu**. Runs a script from the Scripts folder by its file name, the same as picking it under File > Scripts.

- MCP tool: `slate_scripts_menu_run`
- Undo: one step, named after the action

| Argument | Type | Required | Meaning |
| --- | --- | --- | --- |
| `name` | text | yes | The script's file name, such as titles.jsx |

