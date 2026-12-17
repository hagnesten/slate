# Plugin commands

A plugin command is the simplest kind of native plugin, shaped like an IDA plugin: an ordinary `.dll` on Windows or `.so` on Linux that exports one descriptor. Slate puts the command in Edit > Plugins, gives it the hotkey it asks for, calls `init` when it loads, `run` each time the command is chosen and `term` before it unloads. A command needs nothing else from the SDK, and a full plugin with effects, panels and the rest can carry a command too.

![Edit > Plugins with the three command samples and their hotkey](../media/plugin_commands.png)

The picture shows the Edit menu with the Plugins submenu open: Load plugin and Reload plugins, then the commands of the hello sample, with its hotkey Ctrl+Shift+H, and the run_once sample. A [light version](../media/plugin_commands_light.png) is also in the docs.

## The smallest command

```c
#include "slate_plugin.h"

int hello_run ( const slate_host* host, const char* argument ) {
	host->log ( argument && argument [ 0 ] ? argument : "Hello from a plugin" );

	return 1;
}

SLATE_EXPORT const slate_descriptor slate_plugin_descriptor = {
	SLATE_PLUGIN_VERSION, 0, 0, hello_run, 0,
	"Writes its argument to the plugin log.", 0, "Say Hello", "Ctrl+Shift+H"
};
```

Build it like any other plugin (see [Building](sdk.md#building)), name the output `say_hello.dll` or `say_hello.so`, and put it in a plugins folder. Edit > Plugins > Say Hello now runs it, and so do Ctrl+Shift+H, the finder (type "Say Hello"), `plugin_run name="Say Hello" arg=text` in a script and the MCP tool `slate_plugin_run`.

## The descriptor

```c
typedef struct slate_descriptor {
	int version;
	int flags;
	int ( *init ) ( const slate_host* host );
	int ( *run ) ( const slate_host* host, const char* argument );
	void ( *term ) ( const slate_host* host );
	const char* comment;
	const char* help;
	const char* name;
	const char* hotkey;
} slate_descriptor;
```

| Field | Meaning |
| --- | --- |
| `version` | `SLATE_PLUGIN_VERSION` at the time the plugin was built; descriptors start at version 2 |
| `flags` | Any of the flags below, joined with `\|`, or 0 |
| `init` | Called once after loading, and again each time a plugin that was unloaded is loaded for a run; returns `SLATE_PLUGIN_SKIP`, `SLATE_PLUGIN_OK` or `SLATE_PLUGIN_KEEP`. May be 0, which counts as `SLATE_PLUGIN_KEEP` |
| `run` | Called when the command is chosen, with the argument as text (empty when there is none); returns 1 when it worked and 0 when it failed |
| `term` | Called before Slate unloads the plugin, and when Slate closes; may be 0 |
| `comment` | One line shown in the finder, the API and the Plugins panel |
| `help` | Longer help, shown in the Plugins panel and by `plugin_list` |
| `name` | The command's name in Edit > Plugins and the finder, and the name `plugin_run` takes. Slate also adds an action named `plugin_run_` followed by the name in lowercase with underscores, such as `plugin_run_say_hello` |
| `hotkey` | The keys it would like, such as `Ctrl+Shift+H`, or 0. A hotkey that another action already has is not taken, and the plugin log says so |

A library exports the descriptor as `slate_plugin_descriptor`. A full plugin that exports `slate_plugin_main` sets the `descriptor` field of its `slate_plugin` instead.

## What init answers

| Answer | Slate |
| --- | --- |
| `SLATE_PLUGIN_SKIP` | Unloads the library without calling `term` and lists it under Not Slate plugins in the Plugins panel and under `skipped` in `plugin_list`, with "declined to load" as the reason. The command does not appear |
| `SLATE_PLUGIN_OK` | Adds the command and its hotkey, calls `term` and unloads the library until the command is first run; the first run loads it again, calls `init`, then `run` |
| `SLATE_PLUGIN_KEEP` | Adds the command and keeps the library loaded |

A plugin that adds more than a command (effects, actions, panels, menu items, tools, layer types, importers or exporters) always stays loaded, whatever `init` answers, because those parts are used at any time.

## Flags

| Flag | Meaning |
| --- | --- |
| `SLATE_PLUGIN_UNLOAD` | Unload after every run: Slate calls `term` and unloads the library once `run` returns, and loads it again (calling `init`) for the next run |
| `SLATE_PLUGIN_HIDE` | Leave the command out of Edit > Plugins; it still runs from the finder, its hotkey, scripts and MCP |
| `SLATE_PLUGIN_STARTUP` | Load at startup and stay loaded, even when `init` answers `SLATE_PLUGIN_OK` |
| `SLATE_PLUGIN_FIX` | Never unloaded while Slate runs: not after a run, and not by `plugin_reload` |
| `SLATE_PLUGIN_NEEDS_COMP` | Needs an open composition; without one the run is refused with a message and `run` is not called |

## Running

Every way of running a command goes through the same path:

| From | How |
| --- | --- |
| Menu | Edit > Plugins > the command's name |
| Hotkey | The keys from the descriptor; change them like any other shortcut with `shortcut_set action=plugin_run_say_hello keys=...` or the Shortcuts panel. The change is saved with the other shortcuts and kept while the plugin is not installed, so it comes back with the plugin |
| Finder | Ctrl+F and the command's name |
| Plugins panel | Choose the plugin and press Run |
| Script | `plugin_run name="Say Hello" arg="some text"` or `plugin_run_say_hello arg="some text"` |
| MCP | `slate_plugin_run` with `name` and `arg`, or `slate_plugin_run_say_hello` with `arg` |

A run is one undo step: everything the plugin changes through `host->call` is undone together, and a run that changes nothing leaves no step behind. A run that returns 0 is undone. The result holds what the plugin wrote with `host->log` during the run as `output`, whether the library had to be loaded first (`woke`), whether it was unloaded afterwards (`unloaded`) and how many times it has run. A crash in `init`, `run` or `term` is caught like any other plugin crash: the plugin is turned off, the run fails with the crash and Slate carries on.

## Options

Options reach plugins the way `-O` does in IDA. Start Slate with

```
Slate --plugin-option hello:Howdy --plugin-option decline:load
```

and a plugin reads them with `host->option ( "hello" )`, which returns `Howdy`, or 0 when no such option was given. The name is the text before the first colon, compared without regard to case; a plugin usually reads its own name. `plugin_option name=hello value=Howdy` sets an option while Slate runs, and `plugin_option name=hello` reads it back. Background and split renders get the same options.

## Loading, unloading and reloading

Slate loads `.slx` files and plain libraries alike: `.dll` on Windows, `.so` on Linux. Before loading a plain library it reads its export table from the file, without running any of its code, and skips it quietly when it exports neither `slate_plugin_main` nor `slate_plugin_descriptor`, or when it is built for another processor; such libraries are usually ones a plugin needs, kept next to it. Skipped files are listed under Not Slate plugins in the Plugins panel, under `skipped` in `plugin_list` and in `plugin_log`.

On Windows Slate copies each native plugin into a folder of its own under `%TEMP%\slate_plugin_copies` and loads the copy, so the original file can be rebuilt while Slate runs; libraries next to the original are still found, since Slate adds the original's folder to the places Windows looks. On Linux the plugin is loaded where it is; linkers write a new file when they rebuild one, so the loaded build is never overwritten. Copies are removed when a plugin is unloaded and when Slate closes.

`plugin_reload` checks every native plugin's file and loads again the ones that changed: Slate calls `term` on the old build, unloads it, loads the new file and calls `init`. Its effects, actions, panels, tools, menu items, layer types and command are matched by name and updated in place, so layers that use its effects keep them and its hotkey keeps any change made to it. `plugin_reload plugin=Name` reloads one plugin whether or not its file changed, and `plugin_reload all=true` reloads them all. The Plugins panel's Reload button does the same as `plugin_reload`. A plugin with `SLATE_PLUGIN_FIX` is never reloaded.

## Samples

| Sample | Shows |
| --- | --- |
| [hello](../../sdk/samples/hello/hello.c) | A plain library with only a descriptor: Edit > Plugins > Hello Slate with Ctrl+Shift+H adds a text layer greeting the argument; `init` answers `SLATE_PLUGIN_OK`, so it stays unloaded until first run; `SLATE_PLUGIN_NEEDS_COMP`; reads the `hello` option for its greeting |
| [decline](../../sdk/samples/decline/decline.c) | `init` answers `SLATE_PLUGIN_SKIP` unless the `decline` option is `load` |
| [run_once](../../sdk/samples/run_once/run_once.c) | `SLATE_PLUGIN_UNLOAD`: unloaded after every run, so its run count starts over each time; logs its `init` and `term` |

The self-test `plugin_commands_run_unload_and_reload` builds them as `.dll` or `.so` files with clang, together with a library that is not a plugin, a text file named like a library, a test plugin that crashes in `run` and one built twice, and checks that:

- scanning the folder loads hello and run_once by their `.dll` or `.so` names, skips the plain library as "not a Slate plugin", the text file as "not a shared library" and decline as "declined to load", and lists none of them as failed;
- hello sits in Edit > Plugins with Ctrl+Shift+H, which `shortcut_list` shows with that default, and is asleep until its first run;
- without a composition hello is refused; with one, `plugin_run name="Hello Slate" arg=world` loads it, adds the layer Hello, world as one undo step, and one undo removes it; with the option `hello` set to Howdy, `plugin_run_hello_slate arg=again` adds Howdy, again; pressing Ctrl+Shift+H in the window adds Hello, world; moving the hotkey to Ctrl+Shift+J saves it next to a saved shortcut of a plugin that is not loaded, which is kept, and the move survives reading the file again;
- run_once is unloaded after its run (its `term` is logged), and the next run loads it again, logs its `init` and counts run 1 again, leaving no undo step;
- with the option `decline` set to load, decline loads and its command appears;
- the crash plugin's hidden command crashes in `run`, the crash is caught, the plugin is turned off and no undo step is left open;
- the twice-built plugin reports its first word, is rebuilt over its own file while loaded, and after `plugin_reload` its command and action report the second word; `plugin_reload plugin="Hello Slate"` reloads hello and puts it back to sleep;
- `plugin_load` of the plain library is refused as not a Slate plugin.