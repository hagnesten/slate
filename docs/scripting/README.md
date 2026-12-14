# Scripting Slate

Slate runs programs written in its own languages, all built into the program with no outside runtime. Every language reaches the same API: each action in [the API reference](../api/actions.md) is a function, and `project()` returns the whole project.

| Language | Files | State |
| --- | --- | --- |
| [Slate Script](slate-script.md) | `.ssc` | Runs |
| [Python 3](python.md) (Slate's own) | `.py` | Runs; classes, generators and big integers still to come |
| [JavaScript](javascript.md) (ES2020, AE's object model) | `.js`, `.jsx` | Runs; regular expressions, generators and async still to come |

The same edit written in Slate Script, Python and JavaScript builds a byte-identical project and a pixel-identical render; the self-tests `languages_build_the_same_project` and `scripting_examples_match` check it. [Six examples](examples/README.md) are written in all three languages side by side.

## Running a script

| From | How |
| --- | --- |
| Command line | `Slate --script edit.ssc` prints what the script prints; add `--capture out.png` to save a picture afterwards, `--steps N` to change the step limit |
| MCP | tool `slate_run_script` with `language` = `ssc`, `python` or `javascript` and `script` text, or a `path` whose ending picks the language |
| Another script | `run_script(path: "other.ssc")` |

## What every run guarantees

- The whole program is read and checked before anything runs. A syntax error stops the script with nothing changed and names the file, line and column.
- Everything a run changes is one undo step, named "Run script". A run that stops on an error keeps what it did so far, and one undo removes all of it.
- Errors while running name the file, line and column, followed by the chain of calls that led there.
- A script that runs more than 200,000,000 steps, nests calls more than 400 deep or uses more than 1 GB is stopped with an error, so a stuck loop cannot hang Slate.
- Scripts never prompt and never open windows.
- MCP and `run_script` return what the script printed (`output`) and the value of its last statement (`last`).