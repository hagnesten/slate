# Slate API

Everything Slate can do is an action: a named operation with typed arguments that returns a JSON object. The menus, the finder, keyboard shortcuts, command scripts, the MCP server and the scripting languages all go through the same actions, so there is one API and the interface can never do something a script cannot.

- [actions.md](actions.md) lists every action with its arguments, generated from the program.
- [../shortcuts.md](../shortcuts.md) lists every keyboard shortcut and the action it runs.
- [../mcp/README.md](../mcp/README.md) covers the MCP server and how to address compositions, layers and properties.

## Calling an action

The same call written four ways:

| From | Form |
| --- | --- |
| Command script (`--run`, `--script`, `.txt`) | `layer_handle layer=Card handle=rotate from_x=1020 from_y=460 to_x=1020 to_y=420` |
| MCP | tool `slate_layer_handle` with `{ "layer": "Card", "handle": "rotate", "from_x": 1020, "from_y": 460, "to_x": 1020, "to_y": 420 }` |
| Command line | `Slate --run "layer_handle layer=Card handle=rotate to_x=1020 to_y=420"` |
| Inside the program | `actions::registry_call ( "layer_handle", args, result, error )` |

In a command script, each line is one action. Values with spaces go in double quotes, lists of numbers are written `x,y` or `x,y,z`, flags are `true` or `false`, and `;` also separates actions on one line.

## Arguments

Each argument has a type:

| Type | Written as |
| --- | --- |
| text | a word, or `"several words"` in a script |
| number | `12`, `-3.5`, `1e3` |
| true or false | `true` or `false` |

Text arguments that name a composition, layer, mask or effect accept the name or its number counting from 1. Most actions take `comp` and `layer` and fall back to the open composition and the selected layer when they are left out.

Missing required arguments, unknown argument names, wrong types and out-of-range values are refused before the action runs, with a message that says which argument and why.

## Results and errors

A successful action returns a JSON object describing what it did, usually the new state of the thing it changed. A failed action returns a plain-language error, for example `index must be from 1 to 4, the mask's point count`, and leaves the project exactly as it was: anything it changed before failing is rolled back.

In a command script the result of each line is printed as `name: {json}` and an error as `error: message`; the script stops at the first error (`run_script keep_going=true` carries on) and the program exits with code 1.

## Undo

Actions that change the project are one undo step each, named after the action; [actions.md](actions.md) marks which ones. A script run through `run_script` (from MCP, the menus or another script) is one undo step for all its lines. View actions such as zoom, guides or the 3D view are not recorded.

## Coordinates

| Space | Used by |
| --- | --- |
| Composition pixels, origin at the top left | `layer_handle`, `layer_handle_at`, `viewer_guide`, `viewer_set center_x` |
| Layer pixels, the layer's own space before its transform | masks (`mask_add`, `mask_point_move`, `mask_pen`), paint and puppet pins |
| Seconds | every `time` argument; `frame` arguments count frames from 0 |

## Keeping these files current

`docs/api/actions.md` and `docs/shortcuts.md` are written by the program:

```
Slate --docs docs
```

The self-test `api_docs_match_the_program` fails when either file differs from what the program would write, when an action or argument has no description, or when two actions share a name or a shortcut.