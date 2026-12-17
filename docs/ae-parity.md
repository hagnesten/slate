# After Effects parity

A feature-by-feature audit of Slate against After Effects, using After Effects' own menus, panels and Effects and Presets list as the source. Each row gives the After Effects feature, what Slate has, and its state. States are Done (Slate does the same job at the same depth), Partial (Slate has it but with less depth or a missing piece) and Missing. Slate uses its own names; the After Effects name is only the reference.

When a row reaches Done it also has its `slate_` tool, a self-test, an entry in [docs/mcp](mcp/README.md), a row in [coverage.md](coverage.md) and pictures.

## Summary

| Area | Done | Partial | Missing |
| --- | --- | --- | --- |
| Effects (rows by After Effects category; the VR row stands for 13 effects) | 267 | 0 | 1 |
| Panels and interface | 14 | 8 | 3 |
| Timeline | 18 | 6 | 1 |
| Viewer | 13 | 6 | 1 |
| Layers, keyframes, masks, text, 3D | 21 | 13 | 4 |
| Tracking, roto, paint | 6 | 3 | 2 |
| Expressions and scripting | 12 | 0 | 0 |
| Plugins | 5 | 0 | 0 |
| Project, import, render, preferences | 16 | 9 | 9 |

## Panels and interface

| After Effects | Slate | State |
| --- | --- | --- |
| Project panel (folders, columns, search, thumbnails, interpret footage) | Bin with search, interpret | Partial: no folders, columns, thumbnails or sort |
| Composition panel | Viewer | Partial: see Viewer |
| Timeline panel | Timeline | Partial: see Timeline |
| Effect Controls panel | Effect controls panel for the selected layer: a twirl-down group per effect with its settings, keyframe diamonds and expressions, an on/off eye, Up and Down to reorder, Reset to defaults (`effect_reset`) and Remove, each one undo step. [Picture](media/effect_controls.png), [light](media/effect_controls_light.png) | Done |
| Info panel (color under cursor, position) | Info panel with the color under the pointer (swatch, hex, 8-bit and linear values), position, layer, and the composition's size, rate, time and selection; `info_read` reads and pins any point. [Picture](media/info_panel.png), [light](media/info_panel_light.png) | Done |
| Preview panel (play options, range, frame rate, skip, resolution) | Transport, drafts, region | Partial |
| Audio panel (levels meter) | Mixer | Done |
| Effects & Presets panel (search, categories, presets, drag onto layer) | Effects and presets panel: a search field over effects, groups and presets, effects by group, the project's presets on top; click adds to the selected layer, dragging drops onto a layer in the viewer or a timeline row; Save effects as preset; presets keep settings, keyframes (relative to the playhead) and expressions, live in the project and move between projects as .slp files (`preset_save`, `preset_apply`, `preset_list`, `preset_remove`, `preset_export`, `preset_import`). [Picture](media/effects_presets.png), [light](media/effects_presets_light.png) | Done |
| Character panel | Text rows in the inspector | Partial |
| Paragraph panel | Paragraph section of the Character panel: left, center and right, the four justify modes (last line left, center or right, or justify all), left, right and first-line indents, space before and after paragraphs, and the paragraph box; `text_paragraph`, `text_box`, `layer_set align=`. [Picture](media/paragraph_panel.png), [light](media/paragraph_panel_light.png) | Done |
| Align panel | Align panel with left, center, right, top, middle and bottom against the composition and even spacing across or down; `layer_align` lines up what the layer actually draws (text letters, rotated and scaled shapes, parented layers) and `layer_distribute` spaces layers. [Picture](media/align_panel.png), [light](media/align_panel_light.png) | Done |
| Tracker panel | Tracker panel: pick the track point on the viewer (patch and search boxes drawn over the picture), patch size and search reach, Track backward and Track forward from the playhead (`track_point direction=`), a list of tracks, a target layer with Attach and Stabilize, plus plane, warp and camera tools; `tracker_set` sets the same from scripts. [Picture](media/tracker_panel.png), [light](media/tracker_panel_light.png) | Done |
| Paint and Brushes panels | Paint panel: brush, clone and eraser, color swatches, size, hardness and opacity, duration (constant from the playhead, one frame, or write on over a set time), clone offset, and the layer's strokes with Remove and Clear; the viewer's Paint tool turns a drag into a stroke on the selected layer; `paint_settings`, `paint_stroke`, `paint_list`, `paint_remove`, `paint_clear`. [Picture](media/paint_panel.png), [light](media/paint_panel_light.png) | Done |
| Content-Aware Fill panel | `fill_remove` | Missing as a panel |
| Essential Graphics panel | Template controls | Partial |
| Libraries / Learn / Properties panels | none | Missing (Properties panel replaces with inspector: Done) |
| Lumetri Scopes panel | Scopes | Done |
| Metadata / Markers panel | Markers panel listing the composition's markers by timecode with their notes; clicking one moves the playhead there and loads its note, Mark playhead adds or renames the marker at the playhead, Remove deletes one; `marker_add`, `marker_remove`, `marker_list`, `marker_go`, `marker_move`. [Picture](media/markers_panel.png), [light](media/markers_panel_light.png) | Partial: no file metadata panel, no marker durations |
| Flowchart | Node view | Done |
| Render Queue panel | Render queue | Done |
| Scripts panel (script editor, run, open, save) | Scripts panel with an editor for Slate Script, Python and JavaScript, output with clickable errors, `scripts_set`, `scripts_run`, `scripts_open`, `scripts_save`. [Picture](media/scripts_panel.png), [light](media/scripts_panel_light.png) | Done |
| Workspaces, save and reset | Workspaces, `panel_layout`, `panel_reset` | Done |
| Dockable, tearable panel groups with tabs | Fixed docks per workspace | Missing: free docking, tab groups, drag to dock |
| Keyboard shortcut editor | Shortcuts panel: search every action, Changed only, pick an action and press its new keys (Esc keeps the old ones), Clear, Reset to Slate's default, and Move it here when the keys belong to another action; changes are saved to shortcuts.json in the user's Slate folder and load at start; `shortcut_set`, `shortcut_reset`, `shortcut_list`. [Picture](media/shortcuts_panel.png), [light](media/shortcuts_panel_light.png) | Done |
| Tools panel (selection, hand, zoom, rotate, camera, pan behind, shapes, pen, type, brush, clone, eraser, roto, puppet) | Tools bar over the viewer: Select (V), Hand (H) pans the picture, Zoom (Z) zooms in on a click and out with Alt or Shift, Rotate (W) turns the selected layer around its anchor, Anchor (Y) moves the anchor while the picture stays, Rectangle (Q) and Ellipse draw new shape layers by dragging (Shift keeps them even), Pen (G), Type adds a text layer where clicked, Brush (Ctrl+B), Clone and Eraser paint with the Paint panel's settings, Puppet adds pins and bends by dragging them; each drag is one undo step; `viewer_tool tool=`. [Picture](media/tools_bar.png), [light](media/tools_bar_light.png) | Partial: no camera orbit or roto brush tool on the picture |

## Timeline

| After Effects | Slate | State |
| --- | --- | --- |
| Layer rows with name, number, label color | Rows with number, name and one of 16 label colors, clicked to change (`layer_set label`) | Done |
| Twirl-down property groups (Transform, Masks, Effects, Audio, Text, Contents, Material Options) | Twirl-downs for Transform, Text or Contents, Audio, Masks (each mask) and Effects (each effect, with its own fx switch); `timeline_reveal`, P, S, R, T, A, U, E, M | Partial: no Material Options group |
| Stopwatch per property, keyframe navigator, keys in the row | Each property row has a stopwatch, previous/add/next key buttons, scrubbable values and its own keys; effect and mask settings take keys | Done |
| A/V switches: video, audio, solo, lock | Eye, audio, solo and lock in every row | Done |
| Switches column: shy, collapse/continuous rasterize, quality, effects, frame blending, motion blur, adjustment, 3D | All eight in the switches column, each a `layer_set` flag (3D through `layer_3d`) | Done |
| Modes column: blend mode, preserve transparency, track matte | Modes column with blend mode, preserve transparency and track matte (alpha, alpha inverted, luma, luma inverted on the layer above); F4 swaps it with the switches | Done |
| Parent pick-whip and parent column | Parent column with a pick-whip dragged onto another row, or clicked to step through layers | Done |
| Expression pick-whip | A whip on every property row that has an expression; dragged onto another property row it writes `thisComp.layer("Name").transform.opacity` (or that property's path) as the expression, through `expression_set` so it is checked first and undoable; the row shows the expression's result (`expression_pick_whip_links`). [Picture](media/expression_whip.png), [light](media/expression_whip_light.png) | Done |
| Work area bar and markers | Work area, markers | Done |
| Comp markers and layer markers with comments and duration | Comp markers | Partial: no layer markers, durations or comments in the UI |
| Current time indicator, scrubbable timecode | Playhead, timecode dragged sideways to scrub | Partial: timecode not typeable |
| Zoom and scroll | Ctrl+wheel zoom, scroll bars | Done |
| Graph editor (value, speed, separate dimensions, auto-select) | Graph view | Partial: no separate dimensions |
| Layer bar trimming, slipping, sliding by dragging | Timeline tools | Done |
| Shy layers and hide shy | Shy switch per layer and the hide shy button in the column header (`comp_set hide_shy`) | Done |
| Search field (filter properties) | none | Missing |
| Comp mini-flowchart, toggle switches/modes | Switches/modes toggle (F4, `view_columns`); node view | Partial: no mini-flowchart button |
| Frame blending and motion blur master switches | Comp settings | Done |
| Draft 3D | 3D renderer | Done |
| Time remap row | `layer_remap` | Done |
| Keyframe interpolation dialog, temporal/spatial, rove | `key_ease`, `key_rove`, `key_shape` | Done |
| Keyframe velocity dialog | `key_shape` numbers | Partial: no dialog-equivalent row |
| Copy/paste keys across layers | `key_copy`, `key_paste` | Done |
| Sequence layers, keyframe assistants | `layer_sequence`, assistants | Done |
| Audio waveform in the row | Waveforms on bars | Done |

## Viewer

| After Effects | Slate | State |
| --- | --- | --- |
| Magnification, fit, resolution (full, half, third, quarter, custom) | Options strip with fit, 1.5% to 3200% zoom steps and auto, full, half, third and quarter resolution (`viewer_set zoom resolution`) | Partial: no custom resolution |
| Region of interest | `viewer_region` | Done |
| Transparency grid | Checker | Done |
| Channels: RGB, R, G, B, alpha, RGB straight | Channel button in the options strip (`viewer_set channel`) | Done |
| Exposure adjustment | Exposure scrub in the options strip, -10 to 10 stops, view only (`viewer_set exposure`) | Done |
| Guides, rulers, grid, proportional grid, safe margins | Rulers (Ctrl+R) with guides dragged out of them, grid with its own step, thirds, action-safe and title-safe margins (`viewer_set`, `viewer_guide`) | Done |
| 3D view: active camera, front/left/top/back/right/bottom, custom views, 1/2/4-view layouts | 3D view button and `viewer_view3d` (active camera, the six straight-on views, three custom views orbited by dragging and moved closer with the wheel), `viewer_layout` for 1, 2 or 4 panes each with its own view; F10 front, F11 custom view 1, F12 active camera. Only the viewer changes; renders use the active camera | Done |
| Multiple viewers, locked viewer | 2 and 4 pane layouts of one composition | Partial: no second viewer of another composition, no lock |
| On-picture transform handles (move, scale, rotate, anchor) | The selected layer's box with eight scale handles and its anchor point; drag inside to move (Shift keeps one axis), a handle to scale around the anchor (Shift keeps the shape at corners), just outside a corner to rotate (Shift in 45 degree steps), Alt-drag to move the anchor with the layer staying put; click a layer to select it. Each drag is one undo step and keys keyed properties (`layer_handle`, `layer_handle_at`) | Partial: 3D layers move through their properties |
| Mask, pen, shape drawing and editing on the picture | Masks of the selected layer drawn on the picture in their own colors; drag points and curve handles (Alt breaks the handle pair), the Pen tool (G) draws a new mask point by point with drag-out curves and closes on the first point, adds points on an outline and deletes a point by clicking it; V goes back to selection. Rectangles and ellipses turn into paths when edited, keyed paths get a shape key (`mask_point_move`, `mask_point_add`, `mask_point_remove`, `mask_pen`, `viewer_tool`) | Partial: shape layer paths are edited through actions |
| Motion paths and keyframes on the picture | The selected layer's position path drawn with a dot per frame and its keys; drag a key to move it, drag its path handles to curve the path (Alt breaks the pair). Keys carry spatial handles that are saved, and the layer moves along the curve at the speed its keyframes give (`key_path` sets, smooths or straightens them) | Done |
| Snapping | Snap button and `viewer_set snap`: a moved layer's edges and center snap to the frame's edges and center, guides and other layers' edges and centers, with a line showing what it caught; Ctrl flips it for one drag (`layer_handle snap`) | Done |
| Fast previews, adaptive resolution | Drafts | Done |
| Take snapshot / show snapshot | Shift+F5 takes one, F5 shows it (`viewer_snapshot`, `viewer_snapshot_show`) | Done |
| Comparison view (A/B) | Multicam angles view | Partial |
| Color management display, view LUT | Working space | Partial |
| Pixel aspect correction | none | Missing |
| Show channel / alpha boundary | Channel button and the Edges toggle, which outlines where the picture turns transparent (`viewer_set boundary`) | Done |
| Preview with audio, cache bar | Playback, cache line | Done |
| Viewer zoom and pan with mouse | Wheel zooms around the cursor, dragging pans when zoomed in (`viewer_set center_x center_y`) | Done |

## Layers, keyframes, masks, text and 3D

| After Effects | Slate | State |
| --- | --- | --- |
| Solid, null, adjustment, shape, text, camera, light, footage, precomp, guide layers | All | Done |
| Data-driven layers, audio-driven keys | `key_from_data`, `key_from_audio` | Done |
| 3D model layers (OBJ, glTF) | glTF, Kiln scenes | Done |
| Environment light | Lights | Partial: no image-based environment light |
| Layer styles (drop shadow, inner shadow, outer glow, inner glow, bevel and emboss, satin, color overlay, gradient overlay, stroke) | Effects with the same looks | Partial: not grouped as layer styles |
| Blend modes (38), preserve transparency, track mattes (alpha, luma, inverted, any layer) | 38 modes, mattes | Done |
| Collapse transformations / continuous rasterize | `collapse` switch renders a nested composition at the size it is shown | Partial: nested blend modes do not pass through |
| Motion blur per layer with shutter angle, phase, samples | Done | Done |
| Frame blending (frame mix, pixel motion) | Done | Done |
| Time stretch, reverse, freeze, time remap | Done | Done |
| Auto-orient (off, along path, towards camera) | Along path | Partial: no towards camera |
| Parenting and pick-whip | Parenting | Done |
| Keyframes: linear, Bezier, continuous/auto Bezier, hold, roving, easy ease in/out | Done | Done |
| Spatial interpolation and motion path handles | Bezier spatial | Partial: no handle editing on the picture |
| Separate dimensions | none | Missing |
| Motion sketch, smoother, wiggler | Done | Done |
| Masks: add, subtract, intersect, lighten, darken, difference, none, inverted | Mask modes | Done |
| Mask feather, variable-width feather points, expansion, opacity | Feather points | Done |
| Mask path animation, RotoBezier | Animated paths | Partial: no RotoBezier |
| Mask tracking | Point tracking to masks | Partial |
| Shape layers: rectangle, ellipse, polygon, star, path, fill, stroke, gradient fill/stroke | Shapes | Done |
| Shape operators: merge, offset, pucker and bloat, repeater, round corners, trim paths, twist, wiggle paths, wiggle transform, zig zag | Path operators | Done |
| Shape groups with own transform | Shape parts | Partial |
| Create shapes from text, from vector layer, masks from text | none | Missing |
| Text: point and paragraph, character and paragraph styles, fonts | Text, boxes, fonts | Partial: no paragraph styles |
| Text animators: properties, range/wiggly/expression selectors, per-character 3D | Animators, selectors | Partial: no per-character 3D |
| Text on a path | none | Missing |
| Source text animation, text presets | Source text keys | Partial: no text presets library |
| Cameras: one/two-node, depth of field, iris shape | Camera, focus | Partial: no iris shapes |
| Lights: parallel, spot, point, ambient, shadows | Lights with shadows | Done |
| Material options: casts/accepts shadows, light transmission, ambient, diffuse, specular, metal | `layer_material` | Done |
| Extrude and bevel (3D renderer) | Extrusion | Done |
| Ray-traced renderer (reflections, refraction) | none | Missing |
| Camera from 3D camera tracker, create solids and text on track points | `camera_track` | Done |
| Puppet: pins, advanced, bend, starch, overlap | Pins | Partial: no starch, overlap, bend |
| Expressions on any property | Done | Done |
| Markers driving expressions | Done | Done |
| Undo history panel | `edit_history` | Done |

## Tracking, roto and paint

| After Effects | Slate | State |
| --- | --- | --- |
| Point tracker (one-point, two-point, corner pin, perspective) | `track_point`, corner pin | Done |
| Planar tracker (mocha-style) | `track_plane` | Done |
| 3D camera tracker | `camera_track` | Done |
| Warp stabilizer | `stabilize_warp` | Done |
| Stabilize motion | `track_stabilize` | Done |
| Face tracking (outline, detailed features) | none | Missing |
| Roto brush with propagation, refine edge, matte freeze | `roto_brush`, `roto_refine` | Partial: no freeze, no propagation controls in the UI |
| Content-aware fill (object, surface, edge blend, reference frames) | `fill_remove` | Partial: one fill method |
| Paint: brush, clone stamp, eraser, strokes with duration, write-on | Paint, clone, eraser | Done |
| Tracking mask paths | Point track to mask | Partial |
| Rotobrush 3.0-style object selection | none | Missing |

## Expressions and scripting

| After Effects | Slate | State |
| --- | --- | --- |
| Expression language (JavaScript engine, ES2018+) | Expressions run on Slate's own JavaScript engine, the one scripts use (classes, `Map` and `Set`, regular expressions, `Date`, generators, destructuring, `Proxy`, `BigInt`, `Intl`), compiled once and kept, with vector math on arrays, each expression's variables kept to itself, errors with their line, and the memory they make collected as they run (`expressions_run_full_javascript`, `expressions_collect_their_memory`) | Done |
| Expression methods (wiggle, loopIn/Out, valueAtTime, linear/ease, toComp, sampleImage, etc.) | The whole After Effects vocabulary in 25 groups: global, vector, random, interpolation, color, time conversion, comp, footage, layer, layer properties, 3D, space transforms, camera, light, effect, mask, property (`velocity`, `speed`, `smooth`, `temporalWiggle`, `loopInDuration`...), path (`pointOnPath`, `createPath`...), key, marker key, text and text style (`setFontSize`, `setFillColor`... drawn on the layer); every item has a working example run by `expression_language_menu_works`, and `expressions_know_every_method` checks their values | Done |
| Expression controls | Eight controls | Done |
| Expression pick-whip, error bar, language menu | Pick-whip on timeline rows; the error bar above the viewer's transport names the failing expression with its line, steps through every error with arrows and opens it in the inspector with Show (`expression_error_show`), and the failing property is marked with `!` in the inspector and the timeline; the `fx` language menu beside the expression editor inserts any of 230 items from 25 groups (`expression_language`, `expression_insert`, `expression_language_menu`). [Error bar](media/expression_errors.png), [light](media/expression_errors_light.png); [language menu](media/expression_language_menu.png), [light](media/expression_language_menu_light.png) | Done |
| Scripting language (ExtendScript / JavaScript) with object model | Slate's own JavaScript engine (classes, destructuring, spread, optional chaining, template literals, regular expressions, generators, async, `Proxy`, `BigInt`, `Intl`, exceptions with V8's messages) with AE's `app.project` object model: project items, compositions with every setting, footage items and `importFile`, the root folder, every layer kind and switch, layer order, parents and duplicates, transform properties with keyframes, interpolation and expressions, effects (`addProperty` by AE match name, settings, on and off, order), masks (mode, inversion, feather, opacity, expansion and `Shape` paths), `TextDocument`, composition markers, the render queue with output files and `render()`, `File` and `Folder`, `$.writeln` and undo groups (`javascript_drives_the_ae_model`, `javascript_drives_the_whole_ae_model`). [Picture](media/scripting_ae_model.png), [light](media/scripting_ae_model_light.png) | Done |
| Script UI panels (ScriptUI), dockable script panels | Slate's own ScriptUI for JavaScript: `Window` (dialog, palette, window and resource strings), panels, groups, buttons, static and edit text, checkboxes, radio buttons, sliders, drop-down lists, list boxes and progress bars with ScriptUI's orientation, alignment, margins and spacing layout and its onClick, onChanging, onChange, onShow and onClose events. Windows open as tabs in the Script panels view inside Slate's window, in Slate's style; a dialog's `show()` waits for the answer while the script stays paused, palettes keep their script alive, and scripts in the ScriptUI Panels folder open as dockable panels from Window > Script panels with `this` as their `Panel`. Picked controls show in the inspector; `scriptui_list`, `scriptui_press`, `scriptui_set`, `scriptui_close`, `scriptui_panel` and `scriptui_view` drive them (`scriptui_runs_dialogs`, `scriptui_runs_palettes_and_panels`). [Dialog](media/scriptui_dialog.png), [light](media/scriptui_dialog_light.png); [palette and docked panel](media/scriptui_panels.png), [light](media/scriptui_panels_light.png) | Done |
| Run script file, scripts menu, startup scripts | A dockable Scripts panel with an editor per language (syntax colors, line numbers, undo, indenting, clipboard), Open, Save, Run and Ctrl+Enter, output with clickable error lines; `--script` runs command files and programs in all three languages; `run_script` and `scripts_run` over MCP; File > Scripts lists the scripts of the Scripts folder and runs them (`scripts_menu_run`), File > Scripts > Run script file runs any file (`scripts_run_file`), and the scripts in its Startup folder run in name order when Slate opens (`scripts_startup`, `scripts_folders_run_at_startup`) | Done |
| Slate's own language, Python, JavaScript on one API | Slate Script, Slate's own Python 3 and Slate's own JavaScript run on one shared runtime (syntax tree, bytecode compiler, VM with exceptions) that reaches every action and the whole project, and build byte-identical projects and renders; Python has classes with inheritance, `super()` and special methods, generators, `with` blocks, `*args` and `**kwargs`, sets and frozensets, and integers of any size | Done |
| Scripting docs and examples | [docs/scripting](scripting/README.md) with Slate Script, Python and JavaScript pages and [six examples](scripting/examples/README.md) written in all three, checked to build the same project, output and picture | Done |
| JIT and interpreter | Bytecode interpreter with step, call-depth and memory limits, and a JIT for x86-64 and ARM64 that writes machine code for locals, constants, whole-number math and comparisons and jumps, hands everything else to the interpreter and gives the same output, errors and step counts (`jit_matches_the_interpreter`, passing on Windows, Linux and the ARM64 Linux build under qemu-user) | Done |
| Debugging scripts (breakpoints, console) | A debugger in the Scripts panel for all three languages: breakpoints in the gutter, Continue, Over, Into, Out and Stop, the variables in scope and the call stack, and a console that reads and changes the paused script's variables (`scripts_debug`, `scripts_step`, `scripts_break`, `scripts_console`, `scripts_debug_stop`). [Picture](media/script_debugger.png), [light](media/script_debugger_light.png) | Done |
| Bake expressions | `expression_bake` | Done |

## Plugins

| After Effects | Slate | State |
| --- | --- | --- |
| Native plugin SDK (effects, AEGP, artisans, AEIO importers) | Slate's own versioned C interface in [sdk/slate_plugin.h](../sdk/slate_plugin.h): native plugins, plain `.dll` or `.so` files or `.slx`, add effects, transitions, generators, MCP actions and IDA-style commands in Edit > Plugins with hotkeys, init, run and term, flags and command-line options ([picture](media/plugin_commands.png), [light](media/plugin_commands_light.png)); loaded from the plugins folder, the user's Slate folder, the project's folder or `plugin_load`, with other libraries skipped, and loaded again after a rebuild with `plugin_reload`; script plugins (a `plugin.json` with Slate Script, Python or JavaScript files) add actions, panels, menu items and viewer tools and reload while Slate runs; viewer tools get the press, drag and release in composition pixels as one undo step ([picture](media/plugin_tools.png), [light](media/plugin_tools_light.png)); layer types add full-frame layers drawn by a generator with preset settings under Layer > New plugin layer ([picture](media/plugin_layers.png), [light](media/plugin_layers_light.png)); docs in [docs/plugins](plugins/README.md) | Done |
| Effect plugins with parameters, keyframes, GPU | Plugin effects get up to eight settings that keyframe and take expressions, float frames, time, draft scale and Slate's thread pool, and render in previews, the queue and background and split renders; four samples (glow, block wipe transition, beat pulse, star field action) built and checked by `plugins_build_load_and_render`. An effect can carry a GPU path written in Slate's shading language, checked when the plugin loads and used when the render device is the GPU; the sky sample's GPU path is checked against its processor path | Done |
| Import/export plugins | Plugin importers read still pictures (and numbered sequences of them) in formats Slate does not know; the PPM sample reads text and binary pixmaps. Plugin exporters add file formats to the render queue, picked by ending or name; the Y4M sample writes YUV4MPEG2 video that ffprobe reads frame for frame. Plugin movie importers decode any frame on demand; the same sample reads its own files and ffmpeg's 4:2:0 ones back, matching ffmpeg's decode | Done |
| Panel and menu plugins | Native plugins add panels drawn immediate-mode with headings, text, buttons, checkboxes, sliders and columns; script plugins describe panels in `plugin.json` with buttons that run any action; both show as tabs in the Plugin panels view, reload with the plugin and are pressed by scripts and MCP with `plugin_panel_press`; samples quick_panel and lower_third. Native and script plugins add menu items to any of Slate's menus, alone or in a submenu, each running an action with arguments as one undo step (star_field adds Layer > Star field, lower_third adds Layer > Lower third). [Panels](media/plugin_panels.png), [light](media/plugin_panels_light.png); [menus](media/plugin_menus.png), [light](media/plugin_menus_light.png) | Done |
| Plugin manager, crash isolation | Crashes in plugin effects, actions and importers, on any thread, are caught; the plugin is turned off and reported and the render carries on; a Plugins panel lists plugins with on and off buttons, details and problems; `plugin_list`, `plugin_enable`, `plugin_log`. [Picture](media/plugins_panel.png), [light](media/plugins_panel_light.png) | Done |

## Project, import, render and preferences

| After Effects | Slate | State |
| --- | --- | --- |
| Projects with folders, collect files, reduce project, remove unused | Project file | Partial: no folders, collect, reduce |
| Increment and save, auto-save, project versions | Save | Missing: auto-save and increment |
| Import: footage, sequences, PSD layers, AI/PDF/EPS, AEP projects, C4D | Footage, sequences, PSD, SVG | Partial: no AI/PDF/EPS |
| Interpret footage: frame rate, alpha, fields, pixel aspect, loop, color | Rate, space | Partial: no fields, pixel aspect, loop |
| Replace footage, reload, relink missing | Reload, missing shown | Partial: no replace or relink UI |
| Proxies and placeholders | Proxies | Done |
| Dependencies: missing fonts, effects, footage | Missing footage | Partial |
| Render queue with templates, output modules, post-render actions | Queue, output settings | Partial: no templates or post-render actions |
| Multiple output modules per item | One per job | Missing |
| Render settings: quality, resolution, field render, motion blur, time span, frame rate | Size, rate, range | Done |
| Output: H.264, HEVC, ProRes, DNx, AVI, QuickTime, image sequences, audio only | All | Done |
| Background rendering in another process, multiple frames at once | Background and split renders | Done |
| Send to encoder / queue to another app | none | Missing (not needed: built in) |
| Preferences: general, previews, display, import, output, grids and guides, labels, media cache, video preview, appearance, auto-save, memory, audio | Settings | Partial |
| Media and disk cache management | Preview cache | Done |
| Color settings per project (working space, linearize, blend colors using 1.0 gamma) | Working space | Done |
| HDR, OCIO-style transforms | Spaces and LUTs | Done |
| Team projects / sharing | none | Missing |
| Essential Graphics templates (.mogrt) | Templates | Done |
| Templates gallery | Templates in ten groups | Done |
| Undo history | Done | Done |
| Find and replace across project | none | Missing |
| Scripts and expressions library | none | Missing |
| Keyboard shortcuts, customizable | Fixed set | Partial |
| Snapping and grids (preferences) | none | Missing |
| Labels (preferences, colors, defaults) | 16 label colors per layer, kind colors by default | Partial: no label preferences |
| Audio hardware and mapping | Speaker | Done |
| Video preview to external monitor | none | Missing |
| Cineware / C4D | Kiln scenes | Done |
| Data from CSV/JSON (data-driven animation) | `key_from_data` | Done |
| Speech to text, captions | Done | Done |
| Scene edit detection | Done | Done |
| Auto-reframe | Done | Done |
| Content credentials | none | Missing |

## Effects

Rows follow After Effects' Effects and Presets categories. The Slate column names the Slate effect that does the same job; several After Effects effects map onto one Slate effect when they differ only in name.

### 3D Channel

| After Effects | Slate | State |
| --- | --- | --- |
| 3D Channel Extract | `channel_extract` (3D channel extract): a render pass layer's depth between black and white points, object IDs as colors, normals worked out from depth, or coverage [Picture](media/fx_channel_extract.png), [light](media/fx_channel_extract_light.png) | Done |
| Depth Matte | `depth_matte` (Depth matte): keeps what is nearer than a depth read from a pass layer, with feather and invert [Picture](media/fx_depth_matte.png), [light](media/fx_depth_matte_light.png) | Done |
| Depth of Field | `depth_of_field` (Depth of field): blurs by the distance from a focal plane read from a depth pass layer, with maximum radius, focal thickness and focal bias [Picture](media/fx_depth_of_field.png), [light](media/fx_depth_of_field_light.png) | Done |
| EXtractoR (multichannel EXR) | none | Missing |
| Fog 3D | `fog_3d` (Fog 3D): fog by depth from a pass layer between a start and an end depth, with color, opacity and scattering density [Picture](media/fx_fog_3d.png), [light](media/fx_fog_3d_light.png) | Done |
| ID Matte | `id_matte` (ID matte): keeps one object ID from an ID pass layer, with feather, invert and coverage [Picture](media/fx_id_matte.png), [light](media/fx_id_matte_light.png) | Done |
| IDentifier | `identifier` (Identifier): shows a pass layer's object IDs as distinct colors or gray levels and highlights one [Picture](media/fx_identifier.png), [light](media/fx_identifier_light.png) | Done |

### Audio

| After Effects | Slate | State |
| --- | --- | --- |
| Backwards | `backwards` (Backwards): plays the layer's sound from its out point to its in point, with effects above it heard forward and below it heard on the reversed sound, and an option to swap channels | Done |
| Bass & Treble | `bass_treble` (Bass and treble): low shelf below 250 hertz and high shelf above 4 kilohertz, each up to 15 decibels up or down | Done |
| Delay | `echo` | Done |
| Flange & Chorus | `flanger`, `chorus` | Done |
| High-Low Pass | `high_cut`, `low_cut` | Done |
| Modulator | `ring_modulator`, `tremolo` | Done |
| Parametric EQ | `equalizer` | Done |
| Reverb | `reverb` | Done |
| Stereo Mixer | `stereo_mixer` (Stereo mixer): level and pan of the left and right channels on their own, and phase inversion | Done |
| Tone | `tone` (Tone): up to five tones of a sine, triangle, saw or square wave on any layer, such as a solid, heard only while the layer is on | Done |

### Blur & Sharpen

| After Effects | Slate | State |
| --- | --- | --- |
| Bilateral Blur | `bilateral_blur` | Done |
| Camera Lens Blur | `lens_blur` | Done |
| Camera-Shake Deblur | `shake_deblur` (Camera-shake deblur): measures how the camera moved against the frames before and after, then sharpens that motion blur back out in up to eight passes, with blur duration, strength and search range | Done |
| CC Cross Blur | `cross_blur` (Cross blur): blurs across and down separately and joins the two by blend, add, screen, multiply, lighten or darken, with repeated edges | Done |
| CC Radial Blur | `spin_blur`, `zoom_blur` | Done |
| CC Radial Fast Blur | `zoom_blur` | Done |
| CC Vector Blur | `vector_blur` (Vector blur): smears along the slopes of any layer's red, green, blue, alpha, luminance, lightness, hue or saturation, as natural, constant, perpendicular, direction center or direction fading, with angle offset, ridge smoothness and map softness | Done |
| Channel Blur | `channel_blur` | Done |
| Compound Blur | `compound_blur` | Done |
| Directional Blur | `directional_blur` | Done |
| Fast Box Blur | `box_blur` | Done |
| Gaussian Blur | `gaussian_blur` | Done |
| Radial Blur | `spin_blur`, `zoom_blur` | Done |
| Reduce Interlace Flicker | `flicker_filter` (Flicker filter): blends each row with the rows above and below [Picture](media/fx_flicker_filter.png), [light](media/fx_flicker_filter_light.png) | Done |
| Sharpen | `sharpen` | Done |
| Smart Blur | `smart_blur` | Done |
| Unsharp Mask | `unsharp_mask` | Done |

### Channel

| After Effects | Slate | State |
| --- | --- | --- |
| Arithmetic | `arithmetic` | Done |
| Blend | `layer_blend` | Done |
| Calculations | `calculations` | Done |
| CC Composite | `composite_original` (Composite original): lays the layer as it was before its effects in front, behind or into the result with twelve blend modes, an opacity and an RGB-only switch | Done |
| Channel Combiner | `channel_combiner` | Done |
| Compound Arithmetic | `compound_arithmetic` | Done |
| Invert | `invert` | Done |
| Minimax | `minimax` | Done |
| Remove Color Matting | `remove_color_matting` | Done |
| Set Channels | `set_channels` | Done |
| Set Matte | `set_matte` | Done |
| Shift Channels | `shift_channels` | Done |
| Solid Composite | `solid_composite` | Done |

### Color Correction

| After Effects | Slate | State |
| --- | --- | --- |
| Auto Color | `auto_color` | Done |
| Auto Contrast | `auto_contrast` | Done |
| Auto Levels | `auto_levels` | Done |
| Black & White | `black_white` | Done |
| Brightness & Contrast | `brightness_contrast` | Done |
| Broadcast Colors | `broadcast_colors` | Done |
| CC Color Neutralizer | `color_neutralizer` | Done |
| CC Color Offset | `color_offset` | Done |
| CC Kernel | `kernel` | Done |
| CC Toner | `tritone`, `duotone` | Done |
| Change Color | `change_color` | Done |
| Change to Color | `change_to_color` | Done |
| Channel Mixer | `channel_mixer` | Done |
| Color Balance | `color_balance` | Done |
| Color Balance (HLS) | `color_balance_hls` | Done |
| Color Link | `color_link` (Color link): takes the average, median, brightest, darkest, highest or lowest color or alpha of any layer, with clip, and lays it over this one with a blend mode, opacity and stencil | Done |
| Color Stabilizer | `color_stabilizer` (Color stabilizer): samples black, middle and white points at a reference moment and now, and holds brightness, levels or a three-point curve steady | Done |
| Colorama | `colorama` | Done |
| Curves | `curves` | Done |
| Equalize | `equalize` | Done |
| Exposure | `exposure` | Done |
| Gamma/Pedestal/Gain | `gamma_channels`, `gain_channels` | Done |
| Hue/Saturation | `hue_saturation` | Done |
| Leave Color | `leave_color` | Done |
| Levels | `levels` | Done |
| Levels (Individual Controls) | `levels_channels` (Levels, individual controls): input black and white, gamma and output black and white for red, green, blue and alpha, then for all three colors | Done |
| Lumetri Color (basic, creative, curves, hue vs, color wheels, vignette) | `lumetri_color` (Lumetri color): one grade in Lumetri's order with temperature, tint, exposure, contrast, highlights, shadows, whites and blacks, saturation, vibrance, faded film and sharpen, a hue band that shifts hue, saturation and lightness, shadow, midtone and highlight wheels and a vignette with amount, midpoint, roundness and feather; `point_curves` adds the free RGB curves [Picture](media/fx_lumetri_color.png), [light](media/fx_lumetri_color_light.png) | Done |
| Photo Filter | `photo_filter` | Done |
| PS Arbitrary Map | `arbitrary_map` | Done |
| Selective Color | `selective_color` | Done |
| Shadow/Highlight | `shadows_highlights` | Done |
| Tint | `tint` | Done |
| Tritone | `tritone` | Done |
| Vibrance | `vibrance` | Done |
| Video Limiter | `video_limiter` | Done |

### Distort

| After Effects | Slate | State |
| --- | --- | --- |
| Bezier Warp | `bezier_warp` (Bezier warp): four corners and eight tangent handles make four curved edges, and the picture is mapped inside them | Done |
| Bulge | `bulge` | Done |
| CC Bend It | `bend_it` (Bend it): bends the stretch between a start and an end point into an arc, with what lies before the start hidden, left or bent | Done |
| CC Bender | `bender` (Bender): swings the layer sideways from a base toward a top point in bend, marilyn, sharp or boxer curves, measured against the distance or the frame | Done |
| CC Blobbylize | `blobbylize` (Blobbylize): blobs shaped by any layer's softened alpha or luminance, with cut away, light direction and intensity, shine and refraction | Done |
| CC Flo Motion | `flow` (Flow): two points that pull or push the picture with their own strength and a shared reach [Picture](media/fx_flow.png), [light](media/fx_flow_light.png) | Done |
| CC Griddler | `griddler` (Griddler): square tiles whose pictures are scaled across and down and turned about their own centers, cut to the tile or not | Done |
| CC Lens | `lens_distortion` | Done |
| CC Page Turn | `page_turn` | Done |
| CC Power Pin | `power_pin` (Power pin): four pins with a perspective amount from flat to full depth and an expansion past the edges | Done |
| CC Ripple Pulse | `ripple_pulse` (Ripple pulse): each change of the keyed pulse level sends a ring out from the center over the time span, pushing the picture by the amplitude, or drawn as a bump map | Done |
| CC Slant | `shear` | Done |
| CC Smear | `smear` (Smear): drags the picture from one point to another inside a soft round area, the same from, to, reach and radius controls | Done |
| CC Split, CC Split 2 | `split` (Split): splits the picture open between two points with a tapered opening [Picture](media/fx_split.png), [light](media/fx_split_light.png) | Done |
| CC Tiler | `tile` | Done |
| Corner Pin | `corner_pin` | Done |
| Detail-preserving Upscale | `detail_upscale` (Detail-preserving upscale): enlarges about a point with a sharp cubic filter, with detail and noise reduction amounts | Done |
| Displacement Map | `displacement_map` | Done |
| Liquify | `liquify` (Liquify): brushes warp, turbulence, twirl either way, pucker, bloat, shift pixels or reflection along a mask path, with brush size, pressure, a keyable distortion amount and turbulent jitter | Done |
| Magnify | `magnify` (Magnify): a round loupe with center, radius, magnification and feather [Picture](media/fx_magnify.png), [light](media/fx_magnify_light.png) | Done |
| Mesh Warp | `mesh_warp` | Done |
| Mirror | `mirror` | Done |
| Offset | `offset` | Done |
| Optics Compensation | `optics_compensation` (Optics compensation): adds or, with reverse, removes the bend of a lens with a field of view across the width, height or diagonal, about a view center | Done |
| Polar Coordinates | `polar` | Done |
| Reshape | `reshape` (Reshape): moves what is inside a source mask into a destination mask's shape with a percent and an elasticity, held still outside a boundary mask | Done |
| Ripple | `ripple` | Done |
| Rolling Shutter Repair | `rolling_shutter` (Rolling shutter repair): measures the motion against the neighboring frames for the whole frame or band by band and moves each line back by its read-out delay, for any scan direction and rate | Done |
| Smear | `smear` (Smear): drags the picture from one point to another inside a soft round area [Picture](media/fx_smear.png), [light](media/fx_smear_light.png) | Done |
| Spherize | `bulge` | Done |
| Transform | `transform` | Done |
| Turbulent Displace | `turbulent_displace` | Done |
| Twirl | `twirl` | Done |
| Warp (arc, bulge, flag, wave, fish, rise, squeeze, twist) | `warp` (Warp): all fifteen styles (arc, arc lower and upper, arch, bulge, shell lower and upper, flag, wave, fish, rise, fisheye, inflate, squeeze, twist) along either axis, with bend and horizontal and vertical distortion | Done |
| Warp Stabilizer | `stabilize_warp` | Done |
| Wave Warp | `wave` | Done |

### Expression Controls

| After Effects | Slate | State |
| --- | --- | --- |
| 3D Point, Angle, Checkbox, Color, Dropdown Menu, Layer, Point, Slider controls | Eight controls | Done |

### Generate

| After Effects | Slate | State |
| --- | --- | --- |
| 4-Color Gradient | `four_color` | Done |
| Advanced Lightning | `advanced_lightning` (Advanced lightning): direction, strike, breaking, bounce, omni, anywhere, vertical and two-way strike bolts from an origin toward a point, with core and glow radius, glow color, forking and a conductivity that morphs the shape smoothly when keyed [Picture](media/fx_advanced_lightning.png), [light](media/fx_advanced_lightning_light.png) | Done |
| Audio Spectrum | `audio_spectrum` | Done |
| Audio Waveform | `audio_waveform` (Audio waveform): the composition's sound around the playhead along a line as digital bars, an analog line or analog dots, with displayed samples, maximum height, duration, thickness and color | Done |
| Beam | `beam` (Beam): a beam of light from a start to an end point with its length, travel time, a thickness at each end, softness and inside and outside colors [Picture](media/fx_beam.png), [light](media/fx_beam_light.png) | Done |
| CC Glue Gun | `glue_gun` (Glue gun): a glossy bead along the keyed brush position over a time span, with density, reflection, refraction strength, light direction and a tint | Done |
| CC Light Burst 2.5 | `light_burst` (Light burst): rays of the layer's own light thrown out from a center, straight, fading or gathering toward the center, with intensity, ray length and an optional single color [Picture](media/fx_light_burst.png), [light](media/fx_light_burst_light.png) | Done |
| CC Light Rays | `light_rays` | Done |
| CC Light Sweep | `light_sweep` | Done |
| CC Threads | `threads` (Threads): the layer woven into threads across and down that pass over and under each other, with width, height, overlaps, direction, center, coverage, shadowing and fiber texture [Picture](media/fx_threads.png), [light](media/fx_threads_light.png) | Done |
| Cell Pattern | `cells` | Done |
| Checkerboard | `checkerboard` | Done |
| Circle | `circle` | Done |
| Ellipse | `ellipse` (Ellipse): a soft ellipse ring with center, width, height, thickness, softness and color [Picture](media/fx_ellipse.png), [light](media/fx_ellipse_light.png) | Done |
| Eyedropper Fill | `eyedropper_fill` (Eyedropper fill): fills with the color picked at a point, with a strength [Picture](media/fx_eyedropper_fill.png), [light](media/fx_eyedropper_fill_light.png) | Done |
| Fill | `fill` | Done |
| Fractal | `fractal` (Fractal): the Mandelbrot or Julia set, plain or inverted, with center, zoom, Julia constant, escape limit and a cycling hue, lightness, black and white or fire palette [Picture](media/fx_fractal.png), [light](media/fx_fractal_light.png) | Done |
| Fractal Noise | `fractal_noise` | Done |
| Grid | `grid` | Done |
| Lens Flare | `lens_flare` | Done |
| Paint Bucket | `paint_bucket` (Paint bucket): a flood fill from a point through pixels alike in color, straight color, transparency, opacity or alpha within a tolerance, with color, opacity, feather and over, behind or alone [Picture](media/fx_paint_bucket.png), [light](media/fx_paint_bucket_light.png) | Done |
| Radio Waves | `radio_waves` (Radio waves): circles or polygons sent out from a producer at a steady frequency that grow at a velocity, spin, change stroke width and fade over their lifespan [Picture](media/fx_radio_waves.png), [light](media/fx_radio_waves_light.png) | Done |
| Gradient Ramp | `gradient`, `radial_gradient` | Done |
| Scribble | `scribble` (Scribble): zigzags inside a mask or along its edge (centered, inside or outside), with angle, stroke width, spacing, wiggle and a keyable end | Done |
| Stroke | `stroke` | Done |
| Vegas | `vegas` (Vegas): dashes around a mask or around traced alpha contours at any threshold, with segment count, length, rotation, width and color | Done |
| Write-on | `write_on` (Write-on): a brush stroke along the keyed brush position, with size, hardness, opacity, stroke length, spacing and paint on the picture, on a clear layer or revealing the picture | Done |

### Immersive Video

| After Effects | Slate | State |
| --- | --- | --- |
| VR Blur, VR Chromatic Aberrations, VR Color Gradients, VR De-Noise, VR Digital Glitch, VR Fractal Noise, VR Glow, VR Plane to Sphere, VR Projection, VR Rotate Sphere, VR Sharpen, VR Sphere to Plane, VR Converter | `vr_blur`, `vr_chromatic`, `vr_color_gradients`, `vr_denoise`, `vr_digital_glitch`, `vr_fractal_noise`, `vr_glow`, `plane_to_sphere`, `vr_projection`, `rotate_sphere`, `vr_sharpen`, `sphere_to_plane`, `vr_converter`: every one works on the sphere of a 360 degree equirectangular picture, so blurs widen toward the poles, nothing shows a seam where the left and right edges meet, rotations, flat views and placed layers are aimed by pan, tilt and roll, the projection shows rectilinear, fisheye, little planet or mirror ball views, and the converter turns equirectangular into a 3 by 2 or 4 by 3 cube map and back [Picture](media/fx_vr_projection.png), [light](media/fx_vr_projection_light.png) | Done (13 effects) |

### Keying

| After Effects | Slate | State |
| --- | --- | --- |
| Advanced Spill Suppressor | `spill_suppressor` (Advanced spill suppressor): standard, or ultra that works only near the key hue, with tolerance, desaturation, spill range, spill color correction and luma correction [Picture](media/fx_spill_suppressor.png), [light](media/fx_spill_suppressor_light.png) | Done |
| CC Simple Wire Removal | `wire_removal` (Simple wire removal): paints out a wire between two points by fading across it, filling from another frame or pushing the edges in, with thickness, slope and mirror blend [Picture](media/fx_wire_removal.png), [light](media/fx_wire_removal_light.png) | Done |
| Color Difference Key | `difference_key` (Difference key): keys a green, blue or red screen by how far its channel stands above the others, with threshold and gain [Picture](media/fx_difference_key.png), [light](media/fx_difference_key_light.png) | Done |
| Color Range | `color_range` (Color range): keys every color between two colors, with a soft edge [Picture](media/fx_color_range.png), [light](media/fx_color_range_light.png) | Done |
| Difference Matte | `difference_matte` (Difference matte): keys out what matches a clean plate layer, with tolerance, softness, a blur before comparing and a matte view [Picture](media/fx_difference_matte.png), [light](media/fx_difference_matte_light.png) | Done |
| Extract | `extract` | Done |
| Inner/Outer Key | `inner_outer_key` (Inner/outer key): pulls a soft edge between an inside and an outside mask, or across one mask's edge band, with edge thin, feather, threshold, invert and blend with the original [Picture](media/fx_inner_outer_key.png), [light](media/fx_inner_outer_key_light.png) | Done |
| Key Cleaner | `key_cleaner` (Key cleaner): rebuilds a keyed edge by smoothing the matte between like colors, with edge radius, chatter reduction against the neighboring frames, alpha contrast and strength [Picture](media/fx_key_cleaner.png), [light](media/fx_key_cleaner_light.png) | Done |
| Keylight (screen matte, clip black/white, despill, screen gain/balance) | `keylight` (Keylight): screen color, gain and balance, clip black and white, despot, shrink or grow, softness and despill, viewed as the result, the screen matte or its status [Picture](media/fx_keylight.png), [light](media/fx_keylight_light.png) | Done |
| Linear Color Key | `linear_color_key` (Linear color key): keys or keeps a color by its distance in RGB, hue or chroma, with matching tolerance and softness [Picture](media/fx_linear_color_key.png), [light](media/fx_linear_color_key_light.png) | Done |
| Luma Key | `luma_key` | Done |
| Color Key | `color_key` | Done |
| Hue key | `hue_key` | Done |

### Matte

| After Effects | Slate | State |
| --- | --- | --- |
| Matte Choker | `matte_choke` | Done |
| Refine Hard Matte | `refine_matte` | Done |
| Refine Soft Matte | `refine_matte` | Done |
| Simple Choker | `matte_choke` | Done |
| Mocha shape | `track_plane` masks | Done |

### Noise & Grain

| After Effects | Slate | State |
| --- | --- | --- |
| Add Grain | `film_grain` | Done |
| Dust & Scratches | `dust_and_scratches` | Done |
| Fractal Noise | `fractal_noise` | Done |
| Match Grain | `match_grain` | Done |
| Median | `median` | Done |
| Noise | `noise` | Done |
| Noise Alpha | `noise_alpha` | Done |
| Noise HLS | `noise_hls` | Done |
| Noise HLS Auto | `noise_hls_auto` | Done |
| Remove Grain | `denoise` | Done |
| Turbulent Noise | `turbulent_noise` (Turbulent noise): basic, turbulent smooth, turbulent sharp or dynamic fractal noise with contrast, brightness, scale, complexity, evolution, offset and invert [Picture](media/fx_turbulent_noise.png), [light](media/fx_turbulent_noise_light.png) | Done |

### Perspective

| After Effects | Slate | State |
| --- | --- | --- |
| 3D Camera Tracker | `camera_track` | Done |
| 3D Glasses | `anaglyph` | Done |
| Bevel Alpha | `bevel` | Done |
| Bevel Edges | `bevel` | Done |
| CC Cylinder | `cylinder` | Done |
| CC Environment | `environment` | Done |
| CC Sphere | `sphere` | Done |
| CC Spotlight | `spotlight` | Done |
| Drop Shadow | `drop_shadow` | Done |
| Radial Shadow | `radial_shadow` | Done |
| Basic 3D | `basic_3d` | Done |

### Simulation

| After Effects | Slate | State |
| --- | --- | --- |
| Card Dance | `card_dance` (Card dance): cuts the layer into a grid of cards that move in depth, turn on three axes and grow by a gradient layer's brightness, seen through a perspective camera [Picture](media/fx_card_dance.png), [light](media/fx_card_dance_light.png) | Done |
| Caustics | `caustics` | Done |
| CC Ball Action | `ball_action` | Done |
| CC Bubbles | `bubbles` | Done |
| CC Drizzle | `drizzle` | Done |
| CC Hair | `hair` (Hair): strands grown from the layer's alpha with length, thickness, weight, density, hairfall and the layer's colors or one color [Picture](media/fx_hair.png), [light](media/fx_hair_light.png) | Done |
| CC Mr. Mercury | `mr_mercury` (Mr. Mercury): lit liquid-metal blobs squirted from a producer that fly, fall and run together, with radius, birth rate, longevity, velocity, gravity, light direction and influence [Picture](media/fx_mr_mercury.png), [light](media/fx_mr_mercury_light.png) | Done |
| CC Particle Systems II | `particles` | Done |
| CC Particle World | `particle_world_3d` (Particle world 3D): particles sprayed into a 3D world where they fall and bounce off a floor, seen through an orbiting camera, with birth rate, longevity, speed, gravity, size and color [Picture](media/fx_particle_world_3d.png), [light](media/fx_particle_world_3d_light.png) | Done |
| CC Pixel Polly | `pixel_polly` (Pixel polly): breaks the layer into squares or triangles thrown from a force center that spin and fall, with grid spacing, start time and direction randomness [Picture](media/fx_pixel_polly.png), [light](media/fx_pixel_polly_light.png) | Done |
| CC Rainfall | `rain` | Done |
| CC Scatterize | `scatter` | Done |
| CC Snowfall | `snow` | Done |
| CC Star Burst | `star_burst` | Done |
| Foam | `foam` (Foam): bubbles from a producer that rise, wobble, grow and pop, with size, birth rate, lifespan, velocity, wobble, rim color and seed [Picture](media/fx_foam.png), [light](media/fx_foam_light.png) | Done |
| Particle Playground | `particle_playground` (Particle playground): particles fired from a cannon or released as a grid, with direction, velocity, rate, gravity, radius and color [Picture](media/fx_particle_playground.png), [light](media/fx_particle_playground_light.png) | Done |
| Shatter | `shatter` | Done |
| Wave World | `wave_world` (Wave world): water waves simulated from two pulsing producers and drawn as a height map, with grid resolution, wave speed, damping, amplitude, frequency and brightness [Picture](media/fx_wave_world.png), [light](media/fx_wave_world_light.png) | Done |

### Stylize

| After Effects | Slate | State |
| --- | --- | --- |
| Brush Strokes | `brush_strokes` | Done |
| Cartoon | `cartoon` | Done |
| CC Block Load | `block_load` (Block load): resolves from large blocks to full detail [Picture](media/fx_block_load.png), [light](media/fx_block_load_light.png) | Done |
| CC Burn Film | `burn_film` (Burn film): burns noise-shaped holes with charred edges, with scale and seed [Picture](media/fx_burn_film.png), [light](media/fx_burn_film_light.png) | Done |
| CC Glass | `glass` | Done |
| CC HexTile | `hex_tile` (Hex tile): tiles the layer in hexagons that repeat its middle hexagon, with radius, center, rotation and smearing [Picture](media/fx_hex_tile.png), [light](media/fx_hex_tile_light.png) | Done |
| CC Kaleida | `kaleidoscope` | Done |
| CC Mr. Smoothie | `mr_smoothie` (Mr. Smoothie): recolors the layer from a palette sampled along a line, indexed by softened luminance, a channel, hue or saturation, with phase, color loops and flip [Picture](media/fx_mr_smoothie.png), [light](media/fx_mr_smoothie_light.png) | Done |
| CC Plastic | `plastic` (Plastic): a lit plastic relief from the layer's brightness, with height, softness, cut, light direction and intensity, ambient, specular and roughness [Picture](media/fx_plastic.png), [light](media/fx_plastic_light.png) | Done |
| CC RepeTile | `motion_tile` | Done |
| CC Threshold | `threshold` | Done |
| CC Threshold RGB | `threshold_color` | Done |
| CC Vignette | `vignette` | Done |
| Color Emboss | `color_emboss` | Done |
| Emboss | `emboss` | Done |
| Find Edges | `find_edges` | Done |
| Glow | `glow` | Done |
| Mosaic | `mosaic` | Done |
| Motion Tile | `motion_tile` | Done |
| Posterize | `posterize` | Done |
| Roughen Edges | `roughen_edges` | Done |
| Scatter | `scatter` | Done |
| Strobe Light | `strobe` | Done |
| Texturize | `texturize` | Done |
| Threshold | `threshold` | Done |

### Text

| After Effects | Slate | State |
| --- | --- | --- |
| Numbers | `numbers` (Numbers): a number, a number with leading zeros, timecode, time, hexadecimal or a numerical or long date from a value, the composition time or a random draw, with decimal places, position, size and color | Done |
| Timecode | `timecode` (Timecode): SMPTE, drop-frame SMPTE, frames, 35 mm feet and frames or seconds in any frame rate with a starting frame, on a box of any color and opacity | Done |

### Time

| After Effects | Slate | State |
| --- | --- | --- |
| CC Force Motion Blur | `force_motion_blur` (Force motion blur): averages the layer at several moments across a shutter angle and phase, for any movement including nested and effect-made motion [Picture](media/fx_force_motion_blur.png), [light](media/fx_force_motion_blur_light.png) | Done |
| CC Wide Time | `wide_time` (Wide time): averages the frames before and after the current one, with forward and backward steps and a step size [Picture](media/fx_wide_time.png), [light](media/fx_wide_time_light.png) | Done |
| Echo | `time_echo` | Done |
| Pixel Motion Blur | `pixel_motion_blur` (Pixel motion blur): measures each pixel's motion to the next frame and blurs along it, with shutter angle and samples [Picture](media/fx_pixel_motion_blur.png), [light](media/fx_pixel_motion_blur_light.png) | Done |
| Posterize Time | `posterize_time` | Done |
| Time Difference | `time_difference` | Done |
| Time Displacement | `time_displacement` | Done |
| Timewarp | `timewarp` (Timewarp): retimes the layer by speed or a keyed source frame, as whole frames, frame mix or pixel motion, with source crops [Picture](media/fx_timewarp.png), [light](media/fx_timewarp_light.png) | Done |

### Transition

| After Effects | Slate | State |
| --- | --- | --- |
| Block Dissolve | `dissolve` | Done |
| Card Wipe | `card_wipe` | Done |
| CC Glass Wipe | `glass_wipe` (Glass wipe): wipes by brightness and bends the picture along the edge like glass [Picture](media/fx_glass_wipe.png), [light](media/fx_glass_wipe_light.png) | Done |
| CC Grid Wipe | `grid_wipe` (Grid wipe): tiles that shrink in turn from a center in doors, radial or rectangular order, with rotation, border, tile count and reverse [Picture](media/fx_grid_wipe.png), [light](media/fx_grid_wipe_light.png) | Done |
| CC Image Wipe | `gradient_wipe` | Done |
| CC Jaws | `jaws_wipe` (Jaws wipe): opens a toothed gap with tooth width and height and where it opens [Picture](media/fx_jaws_wipe.png), [light](media/fx_jaws_wipe_light.png) | Done |
| CC Light Wipe | `light_wipe` (Light wipe): a growing circle with a glowing rim in any color [Picture](media/fx_light_wipe.png), [light](media/fx_light_wipe_light.png) | Done |
| CC Line Sweep | `line_sweep` (Line sweep): a stepped, slanted wipe at any angle [Picture](media/fx_line_sweep.png), [light](media/fx_line_sweep_light.png) | Done |
| CC Radial ScaleWipe | `radial_scale_wipe` (Radial scale wipe): opens a hole that pushes the picture outward [Picture](media/fx_radial_scale_wipe.png), [light](media/fx_radial_scale_wipe_light.png) | Done |
| CC Scale Wipe | `scale_wipe` (Scale wipe): stretches the picture from a moving line at any angle [Picture](media/fx_scale_wipe.png), [light](media/fx_scale_wipe_light.png) | Done |
| CC Twister | `twister` (Twister): twists the layer over like a ribbon along an axis, showing another layer or itself on the back, with shading [Picture](media/fx_twister.png), [light](media/fx_twister_light.png) | Done |
| CC WarpoMatic | `warpomatic` (WarpoMatic): dissolves into another layer in the order of brightness, contrast or difference, warping both along the slopes, with smoothness, warp amount and direction and blend span [Picture](media/fx_warpomatic.png), [light](media/fx_warpomatic_light.png) | Done |
| Gradient Wipe | `gradient_wipe` | Done |
| Iris Wipe | `iris_wipe` | Done |
| Linear Wipe | `linear_wipe` | Done |
| Radial Wipe | `radial_wipe` | Done |
| Venetian Blinds | `blinds` | Done |

### Utility

| After Effects | Slate | State |
| --- | --- | --- |
| Apply Color LUT | `lut` | Done |
| CC Overbrights | `overbrights` (Overbrights): paints values above white and below black in two warning colors [Picture](media/fx_overbrights.png), [light](media/fx_overbrights_light.png) | Done |
| Cineon Converter | `log_convert` | Done |
| Color Profile Converter | `color_profile` (Color profile converter): reads the colors in any of sixteen spaces (sRGB, Rec.709, Rec.2020 with PQ and HLG, Display P3, ACES, LogC3, S-Log3, V-Log and more) and writes them in another, with linearize switches and a relative or perceptual intent | Done |
| Grow Bounds | `grow_bounds` (Grow bounds): kept for After Effects projects and presets; Slate draws every layer across the whole frame, so effects after it already reach past the layer's edges | Done |
| HDR Compander | `hdr_compander` (HDR compander): squeezes or stretches the range by a gain and gamma, a round trip back to the same values [Picture](media/fx_hdr_compander.png), [light](media/fx_hdr_compander_light.png) | Done |
| HDR Highlight Compression | `highlight_compression` (HDR highlight compression): rolls values above white smoothly back under it, starting lower as the amount rises | Done |

### Obsolete (kept for old projects)

| After Effects | Slate | State |
| --- | --- | --- |
| Basic Text | `text` layers | Done |
| Path Text | `path_text` (Path text): the words of any text layer set letter by letter along a mask path, with size, tracking, left margin, baseline shift, color and visible characters | Done |
| Lightning | `lightning` (Lightning): a branching bolt between a start and an end point with segments, amplitude, branching, width and glow color that rewrites itself at a set speed [Picture](media/fx_lightning.png), [light](media/fx_lightning_light.png) | Done |
| Gaussian Blur (Legacy), Fast Blur | `gaussian_blur`, `box_blur` | Done |

## Order of work

1. Frame-exact cuts, beat grid, hidden cuts, batch safety, render cancel (the known bugs).
2. Timeline twirl-downs, switches and modes columns, stopwatches, then the viewer (handles, rulers, guides, channels, 3D views).
3. Dockable panels: Effect Controls, Info, Align, Tracker, Character, Paragraph, Effects & Presets with presets.
4. Scripting: shared API, Slate Script, JavaScript, Python, Scripts panel.
5. Plugin SDK and samples.
6. Missing effects, category by category.
7. Remaining project, import and render rows.