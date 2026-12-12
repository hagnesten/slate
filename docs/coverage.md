# Coverage

Every feature Slate aims to match from After Effects, its state, and where it lives in the app. States are Done, Partial or Missing. "Done" means it works, is reachable from a menu, the finder and an inspector panel, has its own `slate_` tool and script command, is tested on Windows and Linux, documented and shown in pictures.

## Foundation

| Item | State | Where |
| --- | --- | --- |
| Builds with no runtime or outside code on Windows and Linux | Done | `slate.vcxproj`, `Makefile` |
| Window with its own title bar | Partial | `src/host/window`, `src/studio/session`; Windows done, Linux and macOS windows not yet |
| Theme, dark and light | Done | `src/studio/theme` |
| Interface motion with a pixel-exact landing test | Done | `src/studio/motion`; View > Interface motion sets full, reduced or off; clips in `docs/media/motion_*.gif` |
| Workspaces: Edit, Motion, Color, Audio, Text, Track, Deliver | Partial | `src/studio/workspaces`, `src/workbench/dock`; layouts switch. Bin, viewer, timeline, inspector, render queue, the Effects and Templates panels (`src/workbench/views/shelf`, click to add), Scopes (histogram, luma waveform and level readouts, `scope_read`) Mixer (output and per-layer meters, mute) and Character (words, size, tracking, leading, fill, stroke, alignment, bold) and Tracker (track, stabilize and attach tools, list of tracks) are live. Panels cannot be rearranged or floated yet |
| Spacing audit on a 4 px grid | Done | `slate --audit`, `src/studio/audit` |
| Self-test and capture modes | Done | `slate --self-test`, `slate --capture` |
| Finder, menus, shortcuts, inspector with "What can I do here?" | Done | `src/studio/finder`, `src/studio/menus`, `src/studio/command`, `src/workbench/views/inspector`; menus, finder and shortcuts run every action, and the inspector's "What can I do here?" (F1) lists what fits the selection |
| MCP server | Partial | `slate --mcp`, `src/mcp/server`, [docs/mcp](mcp/README.md); 32 tools so far, each also a script command |
| Watch mode for agents | Done | `src/studio/watch`; `slate --mcp --window`, View > Watch Agent (Ctrl+Shift+W). Labeled cursor, outline on the changed spot, workspace follows, plain-words strip with pace, Pause and Stop. Off by default; tools cannot switch it |

## Compositions and layers

| Item | State | Where |
| --- | --- | --- |
| Compositions, nesting, precompose, markers, work area | Partial | `src/comp/composition`; create, list, settings, open, remove, and nesting one composition in another; no precompose, markers or work area yet |
| Footage, still, sequence, audio, solid, null, adjustment, guide layers | Partial | `src/comp/layer`; solid, shape, text, null, adjustment, nested, still-picture, movie and audio layers; pictures import from PNG and JPEG, sound from WAV, movies from Motion-JPEG or uncompressed AVI, Motion-JPEG QuickTime and the MP4 or MOV files Slate renders in H.264, with their sound; no picture sequences as footage or guide layers yet |
| Transform, parenting, switches, trims, slip, time stretch | Partial | `src/comp/compose`, `src/actions/time_actions`; anchor, position, scale, rotation, opacity, parenting, shown, solo, in and out points, start offset, time stretch and time-reverse for movies, sounds and nested compositions; split, trim, slide in time, sequence, center, fit to frame and pre-compose in `src/actions/arrange_actions`. No slip tool in the timeline yet |
| Masks with feather, modes and animated paths | Partial | `src/comp/mask`; rectangle, ellipse and path masks with seven modes, invert, feather, opacity and expansion, with position, size and the rest animatable; path points cannot be keyframed yet, no per-point feather; the inspector shows each mask's settings and adds masks, but mode and invert are set through the finder or a tool |
| Track mattes and 38 blend modes | Partial | `src/draw/blend`; all 38 blend modes work per layer, blended in linear light; alpha and luma track mattes, plain or inverted, through `layer_set matte=`; the inspector's Blend and Matte buttons open the finder with the command started rather than a picker |
| Shape layers with path operators | Partial | `src/draw/path`, `src/comp/compose`; rectangle, ellipse, star and polygon with animatable size, roundness, points, fill and round-joined stroke; pen paths with straight and curved points, closed or open (`layer_add_path`, `draw_stroke`); trim paths with start, end and offset, and a one-step draw-on (`shape_trim`); a repeater with copies, offset, rotation and scale per copy (`shape_repeat`). No groups, merge, offset-path or other operators yet, and path points cannot be keyframed |
| Text with animators and selectors | Partial | `src/comp/letters`; point text from font outlines with size, tracking, leading, alignment, bold, fill and stroke, all animatable; uses the system regular and bold faces. A range selector (`range_start`, `range_end`, `range_soft`) drives per-letter offset, scale and rotation, and `text_animate` sets up typed, popped, risen and spun entrances and exits. No per-letter opacity or color, paragraph boxes, or word and line selectors yet |
| Cameras, lights, 3D layers, extrusion | Partial | `src/comp/compose`, `src/actions/depth_actions`; `layer_3d` gives a layer depth, X and Y rotation and true perspective, `layer_add_camera` adds a camera with position and zoom, and `layer_add_light` adds a point light with color, intensity and ambient level that shades 3D layers by angle, all keyframable. 3D layers draw in layer order, not sorted by depth, and only what fits the frame before the turn is drawn. One light at a time; no shadows, camera rotation, depth of field or extrusion yet |

## Animation

| Item | State | Where |
| --- | --- | --- |
| Keyframes: linear, Bezier, hold, roving, easy ease | Partial | `src/comp/property`; linear, eased Bezier and hold work through tools; no roving, no interface yet |
| Graph editor with value and speed graphs | Partial | `src/workbench/views/graph`; the Graph button in the timeline (Shift+F3, `view_graph`) shows value curves for the selected layer's keyframed and expression-driven properties, and keyframes drag in time and value with undo. No speed graph or Bezier handles yet |
| Expressions with the After Effects vocabulary | Partial | `src/anim/expressions`; Slate's own lexer, parser and evaluator. Variables, arithmetic on numbers and arrays, comparisons, `if`, `for`, `while`, ternary; `time`, `value`, `index`, `thisComp`, `thisLayer`, `thisProperty`, `transform`, `layer()`, `comp()`, `effect()()`, `parent`, `valueAtTime`, `key`, `nearestKey`, `numKeys`, `wiggle`, `loopIn`, `loopOut`, `linear`, `ease`, `easeIn`, `easeOut`, `clamp`, `random`, `seedRandom`, `noise`, `length`, `normalize`, `dot`, `cross`, `lookAt`, `posterizeTime`, time and angle conversions and `Math`. No function definitions, objects, text source expressions, layer space transforms (`toComp`) or expressions on mask and effect properties yet; set through the finder or tools, with no editor in the timeline |
| Motion sketch, smoother, wiggler, keyframe assistants | Missing | |
| Time remap, frame blending, optical-flow retiming, motion blur | Partial | `src/comp/compose`, `src/comp/mix`; a keyframable `time_remap` property and freeze frame for movies, sounds and nested compositions, with sound following the remapped time; frame blending for retimed movies; motion blur per layer with the composition's shutter angle and sample count. No optical-flow retiming yet |
| Puppet pins | Missing | |

## Effects

| Item | State | Where |
| --- | --- | --- |
| Effect system | Partial | `src/fx/catalog`, `src/comp/effect`; every effect is one catalog entry that becomes a tool, a menu item, a finder entry and an inspector section with keyframable settings; adjustment layers apply effects to what is below. Effects run on the processor, not the GPU, and after the layer's transform |
| Blur and sharpen | Partial | `src/fx/blurs`, `src/fx/finishes`; Gaussian, box, directional, zoom, spin, tilt shift, median, sharpen, unsharp mask, high pass, channel blur. Surface (bilateral) blur and lens blur with blooming highlights are in `src/fx/crafts` |
| Color correction and grading | Partial | `src/fx/colors`, `src/fx/grades`; brightness and contrast, hue and saturation, levels, exposure, invert, tint, tritone, fill, posterize, threshold, black and white, color balance, vibrance, temperature, sepia, solarize, gamma, channel mixer, shadows and highlights, lift-gamma-gain, replace color, leave color, bleach bypass, S-curve, fade, auto levels, equalize, five-point curves and .cube LUTs (`src/fx/looks`), plus hue cycle, thermal, photo filter, white balance, split tone, luma contrast, broadcast limits, two-color threshold and the channel tools in `src/fx/channels` (shift channels, minimax, channel gamma and gain, solid composite, alpha from brightness). `src/fx/tones` adds night vision, cross process, teal and orange, duotone, film negative, infrared, cyanotype, two-strip color, pastel, four shades, invert lightness, saturation by tone, dehaze, log convert, tone map and a color blindness preview. No free-point curve editor yet |
| Distort | Partial | `src/fx/distort`, `src/fx/warps`; offset, flip, mirror, wave, bulge, twirl, ripple, polar coordinates, kaleidoscope, tile, lens distortion, chromatic aberration, RGB split, glitch, turbulent displace, transform, shear, four-way mirror, block displace, crop. Effects work in composition space, so centers are measured on the frame. Displace by brightness and glass (in `src/fx/crafts`) bend the picture by its own light and dark. No mesh warp or displacement driven by another layer yet |
| Generate | Partial | `src/fx/generate`, `src/fx/patterns`; gradient, radial gradient, four-color gradient, checkerboard, grid, stripes, dots, cells, circle, fractal noise, and in `src/fx/scenes` color bars, plasma, sunburst, rings, starfield, spiral and a three-color gradient. Lens flare, light rays and light sweep are in `src/fx/crafts`; rain, snow, bokeh lights, speed lines, floor grid, frame and confetti are in `src/fx/extras`, which also adds camera shake, row jitter, pixel stretch, mirror tile, squeeze, shift one color, swap channels, tint shadows, cross-hatch, line screen, neon edges, shifted tiles and weave. No stroke or audio spectrum yet |
| Keying and matte tools | Partial | `src/fx/colors`, `src/fx/grades`; luma key, color key, alpha levels, invert alpha, unmultiply, spill suppressor, matte choker, hue key and extract. `src/fx/keying` adds a screen keyer for green or blue screens (gain, balance, black and white clip, despill), soften matte and edge tint. No roto-based refinement yet |
| Noise and grain | Partial | `src/fx/stylize`; noise with gray or colored, still or moving grain. `src/fx/crafts` adds noise removal that keeps edges and film grain that sits in the midtones. No grain matched to a reference clip yet |
| Perspective | Partial | `src/fx/perspective`, with drop shadow and bevel in `src/fx/stylize` and `src/fx/finishes`; corner pin, basic 3D swivel and tilt, radial shadow, sphere, cylinder, 3D glasses, reflection and extrude. No environment map or camera-tracked placement yet |
| Simulation and particles | Missing | |
| Stylize | Partial | `src/fx/stylize`, `src/fx/finishes`; mosaic, vignette, glow, drop shadow, inner shadow, long shadow, bevel, outline, emboss, find edges, scanlines, halftone, dither, cartoon, strobe, roughen edges, VHS, CRT screen, light leak, spotlight, feather edges, scatter, engrave, color vignette. `src/fx/crafts` adds texturize, oil paint, crystallize, pointillize, stained glass and sketch |
| Time | Missing | |
| Transitions | Partial | `src/fx/transitions`; linear wipe, radial wipe, iris, blinds, checker wipe, block dissolve, gradient wipe, slide and barn doors, each with a keyframable progress, and `transition_add` to put one on a layer's start or end in one step. `src/fx/wipes` adds diamond, random bars, wave, spiral, pixelate out, blur out, zoom out of view, shrink away, card wipe and a flat-fold page turn. No transitions that blend two clips by themselves yet: each one removes a layer to show what is under it |
| Audio effects | Partial | `src/fx/sounds`, applied by the mixer in `src/comp/mix`; high cut, low cut, echo, reverb, compressor, distortion, tremolo and stereo width, added and keyframed like picture effects and heard in playback, export and the meters. `src/fx/voices` adds a three-band equalizer, noise gate, limiter, chorus, flanger, phaser, bit crusher, pitch shift, telephone, bass boost, auto pan, ring modulator and vibrato. The pitch shifter is a simple two-tap one and warbles on sustained notes; no spectral noise removal yet |

## Tracking and roto

| Item | State | Where |
| --- | --- | --- |
| Point and planar tracking | Partial | `src/actions/track_actions`; `track_point` follows a patch frame to frame with sub-pixel matching and writes the path to a null layer, with a confidence figure; `track_attach` makes a layer follow it. One point only: no rotation, scale or planar tracking yet |
| 3D camera tracking | Missing | |
| Stabilizing | Partial | `track_stabilize` moves a layer against a tracked path so the tracked spot holds still. Position only; no rotation or warp stabilizing yet |
| Roto brush and refine edge | Missing | |
| Paint, clone, eraser | Missing | |
| Object removal | Missing | |

## Editing

| Item | State | Where |
| --- | --- | --- |
| Track timeline: insert, overwrite, ripple, roll, slip, slide | Partial | `src/actions/edit_actions`; insert and overwrite of footage at a time, ripple trim on either edge, roll, slip, slide, ripple delete and insert or close gap work as actions on layers, with keyframes carried along and neighbors found where one layer ends as the next begins. Insert splits the clips it lands inside and lengthens the composition; overwrite cuts away only footage and audio layers. They run from the Edit menu, the finder and tools; there are no drag tools for them in the timeline yet |
| Multicam, nested sequences, J and L cuts | Missing | |
| Captions, silence removal, beat markers, auto-reframe | Partial | `src/media/sound/listen`, `src/actions/listen_actions`; `speech_find` reports where speech and silence are, `caption_detect` adds a caption for each stretch of speech and spreads the words you give over them in order, `beat_markers` puts a marker on each beat, and `silence_remove` cuts the quiet stretches out of a layer and closes the gaps (keyframes on the layer are not moved with the pieces). Slate does not recognize the words itself: there is no speech-to-text model. No auto-reframe yet |

## Color, audio and output

| Item | State | Where |
| --- | --- | --- |
| 8, 16 and 32-bit float, linear working space, color transforms, LUTs | Partial | Compositing is 32-bit float in linear light throughout; 3D LUTs import, apply with a strength, and a layer's color effects bake out to a .cube (`lut_apply`, `lut_export`). No choice of working space or camera transforms yet |
| Scopes: waveform, vectorscope, histogram, parade | Missing | |
| Audio mixer, levels, keyframed volume and pan | Partial | `src/comp/mix`, `src/actions/audio_actions`; audio layers with volume in decibels and pan, both keyframable and expression-driven, mute and solo, sound carried through nested compositions, `audio_level` to measure a mix and `audio_export` to write it. Sound plays through the speakers during playback on Windows (`play_sound` mutes it), and the timeline draws waveforms. No mixer panel or meters yet, and no speaker output on Linux |
| Cached real-time preview, proxies, region of interest | Partial | `src/workbench/playback`; play, pause, frame stepping and go to start or end from the transport, shortcuts and tools. Frames are composited on the processor as they play, with no cache, so heavy compositions play below real time; no proxies or region of interest |
| Render queue with output modules | Partial | `src/output/queue`, `src/output/preset`, Deliver workspace; output settings (format, quality, size, folder) sit under the queue and `Add to queue` uses them; queues compositions and renders MP4, QuickTime, Matroska and AVI movies with sound, in H.264 or Motion-JPEG, numbered PNG and JPEG sequences and animated GIFs, with a time range, output scale and quality, while the interface stays live. Movies are built in memory, so about 2 GB is the limit, and the queue is not saved with the project |

## Formats

| Item | State | Where |
| --- | --- | --- |
| MP4, MOV, MKV, WebM, AVI, MXF containers | Partial | `src/media/video/avi`, `src/media/video/mov`; AVI reads and writes with an index and interleaved 16-bit sound. QuickTime MOV reads and writes Motion-JPEG pictures with 16-bit sound through its own atom writer and sample tables, and Windows reads the result. MP4 is written by the same atom writer with an `avc1` track; its sound is uncompressed 16-bit until AAC is built, which some players skip. MP4 and MOV files read back when their video is Motion-JPEG or the H.264 subset decoded here. Matroska MKV (`src/media/video/mkv`) reads and writes through its own EBML code, with H.264 or Motion-JPEG pictures and 16-bit sound; ffmpeg decodes Slate's files without errors and Slate reads ffmpeg's Motion-JPEG ones. MKV files are written without a seek index. WebM and MXF are not built |
| H.264, HEVC, VP9, AV1, ProRes, DNxHR video | Partial | `src/media/video/h264`, `src/media/video/h264_tables`; an H.264 encoder written here: Constrained Baseline, every frame a key frame, 16x16 intra prediction (vertical, horizontal or flat, picked per block), the 4x4 integer transform with both DC passes, quantization from the quality setting, and CAVLC coding, tagged BT.709. ffmpeg decodes the output without errors at every quality, the decoded picture matches the source, and Windows reads the files' length, size and frame rate. `src/media/video/h264_read` decodes the same subset (CAVLC, key frames made of 16x16 intra and raw blocks, one slice per picture) and matches the encoder's reconstruction bit for bit, so movies rendered here import again. No prediction between frames, 4x4 intra blocks, CABAC or loop filter yet, so H.264 from cameras and other encoders is refused. Motion-JPEG and uncompressed video go through `src/media/images/jpeg`. HEVC, VP9, AV1, ProRes and DNxHR are not built |
| AAC, MP3, Opus, FLAC, PCM audio | Partial | `src/media/sound`; WAV reads 8, 16, 24 and 32-bit whole and 32 and 64-bit floating samples at any rate and channel count, and writes 16, 24 and 32-bit; resampling is windowed-sinc. FLAC (`src/media/sound/flac`) reads every subframe kind (constant, verbatim, fixed and LPC predictors, all stereo modes) up to 24 bits with both checksums verified, and writes 16 and 24-bit mono or stereo with fixed predictors, partitioned Rice coding and mid/side choice; ffmpeg decodes Slate's files to the exact samples, and Slate decodes ffmpeg's the same way. AAC, MP3 and Opus are not built |
| PNG, JPEG, EXR, TIFF, WebP, GIF, PSD, SVG stills | Partial | `src/media/images`; PNG reads and writes. JPEG reads baseline and progressive files with any chroma layout, restart markers, gray, YCbCr, RGB and CMYK color and EXIF orientation, and writes baseline or progressive files with per-file Huffman tables and a quality setting. GIF writes (animated, with frame differencing) and reads back, animated ones as movie footage with transparency, interlacing and all disposal modes. TIFF reads strips that are uncompressed, PackBits, LZW or Deflate, 8 or 16 bits, gray, palette, RGB or RGBA, with the horizontal predictor and either byte order, and writes uncompressed RGBA; checked both ways against Windows. The rest are not built |
| Fonts: TrueType and OpenType | Partial | `media/fonts/truetype` reads outlines and metrics; nothing draws with it yet |
| .cube LUTs, .srt and .vtt captions | Partial | `src/media/color/cube`; `src/media/text/captions`; 3D .cube reads and writes, with domain lines; .srt and .vtt captions import as timed text layers and export back (`caption_import`, `caption_add`, `caption_export`). 1D tables and caption styling tags are not built |

## Templates

| Item | State | Where |
| --- | --- | --- |
| Template format with exposed controls | Partial | `src/templates/library`, `src/actions/template_actions`; a template is a script of ordinary actions with a title, second line, accent color and background to fill in, and the result is a normal editable composition. The Templates panel in the Text workspace lists them by group and builds one on a click. No per-template controls beyond those four yet |
| Built-in templates in ten groups | Partial | 230 templates in ten groups, 43 of them transitions, and `template_save` keeps any composition as a template of your own (`src/templates/custom`, one file in the user's settings folder). The Templates panel shows a picture of each one, rendered from the template off to the side without touching the open project or its history (`src/workbench/views/thumbs`): Titles, Social, Logos, Callouts, Backgrounds, Promo, Lists, Frames, Transitions, Countdowns |
