# Script plugins

A script plugin is a folder with a `plugin.json` and one or more scripts in Slate Script, Python or JavaScript. It adds actions, which Slate lists with its own, puts in the finder and offers over MCP as `slate_<name>`. Nothing is compiled: Slate reads each script fresh every time its action runs, and reads `plugin.json` again within a second of it changing, so a plugin can be edited while Slate runs.

## plugin.json

```json
{
	"name": "Lower Third",
	"about": "Builds an animated lower third.",
	"actions": [
		{
			"name": "lower_third",
			"title": "Add a lower third",
			"about": "Adds a bar with a name and a title that slide in at the playhead.",
			"script": "lower_third.ssc",
			"changes": true,
			"arguments": [
				{ "name": "name", "about": "The person's name", "required": true },
				{ "name": "title", "about": "The line under the name" }
			]
		}
	]
}
```

| Field | Meaning |
| --- | --- |
| `name` | The plugin's name, unique among loaded plugins |
| `about` | One sentence shown in the Plugins panel |
| `actions` | The actions it adds |
| `actions[].name` | The action's name; over MCP it is `slate_` followed by it |
| `actions[].title`, `actions[].about` | Shown in the finder, menus, the Plugins panel and MCP |
| `actions[].script` | The script file in the folder; its ending picks the language (`.ssc`, `.py`, `.js` or `.jsx`) |
| `actions[].changes` | Whether the action changes the project; true when left out, which makes each run one undo step named after the action |
| `actions[].arguments` | Each with a `name`, an `about` and whether it is `required` |
| `menus` | Menu items, at most 32, each with a unique `name`, the `menu` it goes in (`File`, `Edit`, `Composition`, `Layer`, `Effect`, `Animation`, `View`, `Window` or `Help`), an optional `group` for a submenu, a `title`, the `action` it runs and its `arguments` |
| `tools` | Viewer tools, at most 16, each with a unique `name`, a `title` for its button, an `about` and the `script` that runs when the pointer is let go; the script gets `x`, `y`, `start_x`, `start_y`, `time`, `shift`, `width` and `height` in `args`, and everything it does is one undo step |
| `layer_types` | Layer types, at most 16, each with a unique `name`, a `title`, an `about`, the generator `effect` that draws it (any of Slate's or a native plugin's) and its `settings`; each becomes `layer_add_<name>` and New *title* under Layer > New plugin layer |
| `panels` | The panels it adds, at most 16, shown as tabs in the Plugin panels view |
| `panels[].name`, `panels[].title`, `panels[].about` | The panel's unique name, its tab label and a line of help under the tabs |
| `panels[].items` | What the panel shows, from the top: `{ "heading": "..." }`, `{ "text": "..." }`, `{ "columns": 2 }` to put the following items side by side, and `{ "button": "Label", "action": "name", "arguments": { ... } }`, which runs any action, built-in or from a plugin, when pressed |

```json
"panels": [
	{
		"name": "lower_thirds",
		"title": "Lower thirds",
		"items": [
			{ "heading": "Speakers" },
			{ "columns": 2 },
			{ "button": "Host", "action": "lower_third", "arguments": { "name": "Sam Ortiz", "title": "Host" } },
			{ "button": "Guest", "action": "lower_third", "arguments": { "name": "Robin Hale", "title": "Guest" } }
		]
	}
]
```

Panels reload with `plugin.json`, so a new button shows up within a second of saving. `plugin_panel_press panel=lower_thirds item=Guest` presses a button from a script or over MCP and returns the action's result.

## The script

The script sees its arguments as a global `args`: a map in Slate Script, a dict in Python and an object in JavaScript. Arguments arrive as text when typed in a command line and as numbers or text over MCP, so convert numbers with `float` or `Number`. Everything a script prints and the value of its last line come back as the action's `output` and `last`; an error stops the action with the script's file, line and column.

```python
import slate

layer = args.get("layer") or slate.layer_list()["layers"][0]["name"]
slate.effect_add(layer=layer, effect="glow", radius=float(args.get("size") or 30))
```

A Python script can pass an action's arguments as one dict, which is how to give arguments whose names are Python keywords, such as `in`: `slate.layer_set({"layer": name, "in": 2, "out": 4})`. `slate.file_read_text(path=...)` reads a text file, so a script plugin can import data formats such as CSV or JSON.

## Loading and reloading

Script plugin folders load from the same places as native plugins: a folder with a `plugin.json` inside the `plugins` folder next to Slate or next to a project, or `plugin_load path=` with the folder. Background and split renders load them too.

| Change | When Slate sees it |
| --- | --- |
| A script's text | The next time its action runs |
| `plugin.json` | Within a second while the window is open, or at once with `plugin_reload`; new actions appear, changed ones take their new title, arguments and script, and removed ones refuse to run |

## Samples

The samples are in [sdk/samples/scripts](../../sdk/samples/scripts), one folder each. The self-test `script_plugins_run_and_reload` runs every one and checks its result, then edits a script and a `plugin.json` in a scratch plugin and checks that both changes apply without restarting.

| Sample | Language | Adds | What the test checks |
| --- | --- | --- | --- |
| [neon_glow](../../sdk/samples/scripts/neon_glow) | Python | `neon_glow`: fills a layer with one color and stacks two glows | The layer gets the three effects |
| [soft_wipe](../../sdk/samples/scripts/soft_wipe) | JavaScript | `soft_wipe_in`: a feathered, angled wipe in that starts at the playhead, a custom transition | The layer is hidden at the start and fully shown after the wipe, with two keys on the wipe's progress |
| [beat_bounce](../../sdk/samples/scripts/beat_bounce) | Slate Script | `beat_bounce`: finds the beats and keys the layer's scale to jump on each | A 120 BPM click track gives a key at every beat and one between |
| [csv_titles](../../sdk/samples/scripts/csv_titles) | Python | `import_csv_titles`: an importer that turns CSV rows into timed text layers | Two rows, one with a quoted comma, become two text layers at their times |
| [backdrops](../../sdk/samples/scripts/backdrops) | none (only `plugin.json`) | Layer types Sunset backdrop and Studio backdrop, built from Slate's gradient generators | `layer_add_sunset_backdrop` adds the layer with its gradient as one undo step |
| [note_stamp](../../sdk/samples/scripts/note_stamp) | JavaScript | Viewer tool Note: drops a text note where the press started and a line toward where it was let go | A drag gives the note and its line as one undo step |
| [lower_third](../../sdk/samples/scripts/lower_third) | Slate Script | `lower_third`: an MCP action that builds an animated lower third, a Lower thirds panel with a button per speaker, and the same speakers under Layer > Lower third | Three layers with four position keys each, as one undo step; pressing the panel's Guest button and running the Host menu item each build that speaker's lower third, and the item sits in the Layer menu's Lower third submenu |