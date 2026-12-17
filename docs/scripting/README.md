# Scripting Slate

Slate runs programs written in its own languages, all built into the program with no outside runtime. Every language reaches the same API: each action in [the API reference](../api/actions.md) is a function, and `project()` returns the whole project.

| Language | Files | State |
| --- | --- | --- |
| [Slate Script](slate-script.md) | `.ssc` | Runs |
| [Python 3](python.md) (Slate's own) | `.py` | Runs, classes, generators, `with`, `*args`, `**kwargs`, sets and integers of any size included |
| [JavaScript](javascript.md) (ES2020, AE's object model) | `.js`, `.jsx` | Runs, regular expressions included; generators and async still to come |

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

## JIT and interpreter

On x86-64 (Windows, Linux and Intel Macs) scripts run through a JIT: the first time a function runs, Slate writes machine code for its hot instructions (reading and writing local variables, constants, whole-number adding, subtracting, multiplying and comparing, `if` and loop jumps, `and` and `or`; in JavaScript, adding and comparing) and hands every other instruction to the interpreter, one at a time, before going back into the machine code. The machine code checks the same things the interpreter does before each instruction: the step limit, and that the values are the kinds it handles. When anything is different, for example a number that overflows 64 bits or a JavaScript sum past 2^53, it stops and the interpreter does that instruction instead. So a script prints the same, stops on the same line with the same error and counts the same steps either way.

| | Interpreter | JIT |
| --- | --- | --- |
| A Python loop adding 3,000,000 numbers in a function, Windows | 313 ms | 82 ms |
| The same loop, Linux | 292 ms | 84 ms |

On ARM64 the interpreter runs everything. `Slate --script edit.py --interpret` turns the JIT off for one run. The self-test `jit_matches_the_interpreter` runs loops, overflows, step-limit stops, errors, chained comparisons and all eighteen example files both ways and requires the same output, errors, last value, step count and project.

## What every run guarantees

- The whole program is read and checked before anything runs. A syntax error stops the script with nothing changed and names the file, line and column.
- Everything a run changes is one undo step, named "Run script". A run that stops on an error keeps what it did so far, and one undo removes all of it.
- Errors while running name the file, line and column, followed by the chain of calls that led there.
- A script that runs more than 200,000,000 steps, nests calls more than 400 deep or uses more than 1 GB is stopped with an error, so a stuck loop cannot hang Slate.
- Scripts never prompt and never open windows.
- MCP and `run_script` return what the script printed (`output`) and the value of its last statement (`last`).