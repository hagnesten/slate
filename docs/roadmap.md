# Roadmap

The order of work toward version 1.0. Each step ends with the self-test passing on Windows and Linux, pictures in both themes, the spacing audit clean at 1920 and 1100 wide, and the docs current. [ae-parity.md](ae-parity.md) and [coverage.md](coverage.md) list every row; 1.0 means neither has a Partial or Missing row left.

| Step | Delivers | State |
| --- | --- | --- |
| 0 | Repository, base library, platform layer, window, theme, motion, spacing audit, capture and self-test modes | Done |
| 1 | Image, sound and video decoding; bin, viewer, playback with sound | Done |
| 2 | Compositions, layers, keyframes, timeline, inspector, undo, `.slate` projects, MCP tools | Done |
| 3 | GPU compositor, blend modes, masks, mattes, motion blur, cache, encoding, render queue | Done |
| 4 | Track timeline with the editing tool set, transitions, audio mixer | Done |
| 5 | Shape layers, text engine with animators, graph editor, expressions | Done |
| 6 | Effects library with color tools and scopes | Done |
| 7 | 3D layers, cameras, lights, extrusion, particles | Done |
| 8 | Tracking, stabilizing, roto brush, object removal, puppet, optical flow | Done |
| 9 | Templates, captions, data-driven tools | Done |
| 10 | Remaining codecs and formats, node view, watch mode, scripting, plugin SDK | Done |
| 11 | Stability: safe GPU export with a processor fallback and a soak test, no render hang over MCP, frame-exact cuts | Done: one background render process uses the graphics card at a time, a failing card finishes the frame on the processor, MCP replies stay alone on standard output, and a 30-minute soak exported 273 GPU movies with hardware decoding, all identical, none failed |
| 12 | Expressions and scripting: full JavaScript in expressions, every expression method, error bar, pick-whip, debugger, startup scripts, ARM64 JIT | In progress |
| 13 | Panels, timeline and viewer: free docking, project folders and columns, typeable timecode, layer markers, property search, separate dimensions, second viewer | Not started |
| 14 | Layers, text and 3D: layer styles, text on a path, paragraph styles, per-character 3D, environment light, ray-traced renderer, puppet depth | Not started |
| 15 | Tracking: face tracking with Slate's own model, roto propagation and freeze, object selection, every fill method | Not started |
| 16 | Every remaining effect, on the processor and the GPU | Not started |
| 17 | Project, import, render and preferences rows | Not started |
| 18 | Real-use review: three real edits made in Slate alone, every gap fixed | Not started |
| 19 | Speed budgets as tests, version 1.0 release builds for Windows and Linux | Not started |
| 20 | macOS | Not started |