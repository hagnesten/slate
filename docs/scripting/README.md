# Scripting Slate

Slate runs programs written in its own languages, all built into the program with no outside runtime. Every language reaches the same API: each action in [the API reference](../api/actions.md) is a function, and `project()` returns the whole project.

| Language | Files | State |
| --- | --- | --- |
| [Slate Script](slate-script.md) | `.ssc` | Runs |
| [Python 3](python.md) (Slate's own) | `.py` | Runs, classes, generators, `with`, `*args`, `**kwargs`, sets and integers of any size included |
| [JavaScript](javascript.md) (ES2023, AE's object model, ScriptUI, expressions) | `.js`, `.jsx` | Runs, with regular expressions, generators, async, Proxy, BigInt and Intl; ScriptUI windows, dialogs and dockable panels open as tabs in the Script panels view; also the language of expressions |

The same edit written in Slate Script, Python and JavaScript builds a byte-identical project and a pixel-identical render; the self-tests `languages_build_the_same_project` and `scripting_examples_match` check it. [Six examples](examples/README.md) are written in all three languages side by side.

## Running a script

| From | How |
| --- | --- |
| Scripts panel | Type or open a script and press Run or Ctrl+Enter; see below |
| Command line | `Slate --script edit.ssc` prints what the script prints; add `--capture out.png` to save a picture afterwards, `--steps N` to change the step limit |
| MCP | tool `slate_run_script` with `language` = `ssc`, `python` or `javascript` and `script` text, or a `path` whose ending picks the language |
| Another script | `run_script(path: "other.ssc")` |

## The Scripts panel

![The Scripts panel running the chart example](../media/scripts_panel.png)

The Scripts panel holds one editor for each language, picked with the tabs at its top. Put it in a workspace by dragging any panel's title onto a slot and choosing Scripts, or with `panel_place slot=bottom panel=scripts`. A [light version](../media/scripts_panel_light.png) of the picture is also in the docs.

| Control | What it does |
| --- | --- |
| Slate Script, Python, JavaScript | Switch between the three editors; each keeps its own text, file and undo |
| Open | Picks a `.ssc`, `.py`, `.js` or `.jsx` file and shows it under the tab its ending names |
| Save | Writes the editor back to the file it came from; shown once a file is open |
| Run, Ctrl+Enter | Runs the editor's script as one undo step |
| Output | What the script printed, then the value of its last line or its error; click an error line to jump to it |

When a run stops on an error, the line it stopped on is marked in red and the editor scrolls to it. The status at the right of the output shows how many steps the run took and how long.

The editor keeps the usual keys: arrows, Home (once to the first letter, again to the line start), End, Page Up and Down, Ctrl with the arrows or Backspace and Delete for whole words, Shift to select, Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V, Ctrl+Z and Ctrl+Y. Enter keeps the line's indent and adds one after `{`, `[`, `(` or, in Python, `:`. Tab indents (a tab in Slate Script, four spaces in Python, two in JavaScript); with several lines chosen, Tab and Shift+Tab move them all. Words, text, numbers and notes are colored for the language.

The panel's actions work without the window too: `scripts_set` puts text or a file in the editor, `scripts_run` runs it and reports the output and error line, `scripts_open` and `scripts_save` read and write files. Over MCP they are `slate_scripts_set`, `slate_scripts_run`, `slate_scripts_open` and `slate_scripts_save`.

## Effects from scripts

Every effect is an action named `fx_` and the effect's name, which adds it to the selected layer (or the one named by `layer`) with any of its settings; [the API reference](../api/actions.md) lists each one with its settings. Settings that hold several numbers, such as a point or the four channels of `levels_channels`, take a list.

| Language | Adding Color link and Levels (individual controls) |
| --- | --- |
| Slate Script | `fx_color_link(source_layer: 2, sample: 1, mode: 5)` and `fx_levels_channels(input_white: [80, 100, 100, 100])` |
| Python | `slate.fx_color_link(source_layer=2, sample=1, mode=5)` and `slate.fx_levels_channels(input_white=[80, 100, 100, 100])` |
| JavaScript | `slate.fx_color_link({ source_layer: 2, sample: 1, mode: 5 })` and `slate.fx_levels_channels({ input_white: [80, 100, 100, 100] })` |

Once added, a setting is an ordinary property named `fx1.radius_x`, `fx2.sample` and so on, so `key_add`, `expression_set` and `effect_set` animate and change it.

## Debugging

![The Scripts panel paused inside a function, with its variables, call stack and console](../media/script_debugger.png)

Click in the gutter left of the line numbers to put a red breakpoint on a line, and press Debug (Ctrl+F5) instead of Run. The script runs until it reaches a breakpoint, or stops on its first line when there are none, and the line it will run next is marked in amber. While it is paused the panel shows:

| Part | What it does |
| --- | --- |
| Continue | Runs on to the next breakpoint or the end |
| Over (Ctrl+F10) | Runs the current line, stepping over the functions it calls, and stops on the next line; at the end of a function it stops back in the caller |
| Into | Stops on the first line of the function the current line calls |
| Out | Runs to the end of the current function and stops in its caller |
| Stop (Ctrl+Shift+F5) | Ends the run and keeps what it printed |
| Variables | The local variables in scope with their values, the outer variables the function closes over, and the script's own top-level names |
| Call stack | The functions that led to the current line, innermost first, each with its line |
| Console | Type an expression and press Enter: it runs in the paused scope, so it can read the variables and change them (`i = 3` changes the loop's next pass), and the result is printed in the output |

Breakpoints can be added and taken away while the script is paused. The debugger works the same for Slate Script, Python and JavaScript, steps into callbacks that run after the main script (JavaScript promise jobs and timers), and holds the whole run as one undo step like Run. The same controls are actions: `scripts_debug` (with `breakpoints` such as `3,7`), `scripts_step` (`mode` over, into, out or continue), `scripts_break`, `scripts_console` and `scripts_debug_stop`; each returns the paused line, the variables, the calls and the output. The self-tests `scripts_debug_and_step` and `scripts_debug_python_and_stop` debug scripts in all three languages through these steps. [Light picture](../media/script_debugger_light.png).

## The Scripts folder and startup scripts

Slate keeps a Scripts folder in its user folder (`%APPDATA%/Slate/Scripts` on Windows, `~/.config/slate/Scripts` on Linux). Every `.ssc`, `.py`, `.js` and `.jsx` file in it appears under File > Scripts and runs when picked; File > Scripts > Run script file runs any file from a dialog. Scripts in its `Startup` folder run in name order each time Slate opens its window, before the first frame, and their output shows in the Scripts panel. `Slate --scripts <folder>` uses another Scripts folder for one session. The actions are `scripts_folder`, `scripts_menu_run`, `scripts_run_file` and `scripts_startup`; the self-test `scripts_folders_run_at_startup` runs a JavaScript and a Python startup script, a menu script and a loose file.

## Plugins from scripts

Native plugin commands (see [Plugin commands](../plugins/commands.md)) run with `plugin_run`, or with the action each command adds, `plugin_run_` and its name; the run is one undo step and returns what the plugin logged as `output`. `plugin_option` sets an option the plugin reads with `host->option`, and `plugin_reload` loads again the plugins whose files changed.

| Language | Setting an option, running Hello Slate and reloading rebuilt plugins |
| --- | --- |
| Commands | `plugin_option name=hello value=Howdy`, `plugin_run name="Hello Slate" arg=world` and `plugin_reload` |
| Slate Script | `plugin_option(name: "hello", value: "Howdy")`, `plugin_run_hello_slate(arg: "world")` and `plugin_reload()` |
| Python | `slate.plugin_option(name="hello", value="Howdy")`, `slate.plugin_run(name="Hello Slate", arg="world")` and `slate.plugin_reload()` |
| JavaScript | `slate.plugin_option({ name: "hello", value: "Howdy" })`, `slate.plugin_run({ name: "Hello Slate", arg: "world" })` and `slate.plugin_reload()` |

## JIT and interpreter

On x86-64 (Windows, Linux and Intel Macs) and on ARM64 Linux, scripts run through a JIT: the first time a function runs, Slate writes machine code for its hot instructions (reading and writing local variables, constants, whole-number adding, subtracting, multiplying and comparing, `if` and loop jumps, `and` and `or`; in JavaScript, adding and comparing) and hands every other instruction to the interpreter, one at a time, before going back into the machine code. The machine code checks the same things the interpreter does before each instruction: the step limit, and that the values are the kinds it handles. When anything is different, for example a number that overflows 64 bits or a JavaScript sum past 2^53, it stops and the interpreter does that instruction instead. So a script prints the same, stops on the same line with the same error and counts the same steps either way.

| | Interpreter | JIT |
| --- | --- | --- |
| A Python loop adding 3,000,000 numbers in a function, Windows | 313 ms | 82 ms |
| The same loop, Linux | 292 ms | 84 ms |
| The same loop, ARM64 Linux build under qemu-user (whole run, debug build) | 5,958 ms | 511 ms |

The ARM64 code writer (`src/script/jit/jit_arm`, `src/script/jit/jit_arm_compile`) produces the same instructions in A64 form: loads and stores against the machine and frame, `adds`, `subs` and `mul` with `smulh` for overflow checks, `cset` for comparisons, and a jump table reached with `br`; it flushes the data and instruction caches before the code runs. ARM64 Macs and Windows on ARM still use the interpreter. `Slate --script edit.py --interpret` turns the JIT off for one run. The self-test `jit_matches_the_interpreter` runs loops, overflows, step-limit stops, errors, chained comparisons and all eighteen example files both ways and requires the same output, errors, last value, step count and project, and that the JIT compiled code; it passes on x86-64 Windows and Linux and on the ARM64 Linux build run under qemu-user.

## What every run guarantees

- The whole program is read and checked before anything runs. A syntax error stops the script with nothing changed and names the file, line and column.
- Everything a run changes is one undo step, named "Run script". A run that stops on an error keeps what it did so far, and one undo removes all of it.
- Errors while running name the file, line and column, followed by the chain of calls that led there.
- A script that runs more than 200,000,000 steps, nests calls more than 400 deep or keeps more than 1 GB in use at once is stopped with an error, so a stuck loop cannot hang Slate.
- Values a script can no longer reach are freed while it runs, so a long loop that makes temporary text, lists and objects stays in steady memory.
- Scripts never prompt and never open windows.
- MCP and `run_script` return what the script printed (`output`) and the value of its last statement (`last`).