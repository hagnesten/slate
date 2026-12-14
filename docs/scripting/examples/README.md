# Script examples

Each example is written three times, once in each scripting language. The three versions build the same project, print the same lines and render the same picture; the self-test `scripting_examples_match` runs all eighteen files and compares them byte for byte.

| Example | What it shows | Slate Script | Python | JavaScript |
| --- | --- | --- | --- | --- |
| Titles | A background, three text layers placed down the frame, staggered fade-ins | [titles.ssc](titles.ssc) | [titles.py](titles.py) | [titles.js](titles.js) |
| Grid | Nested loops, a 4 by 3 grid of rounded rectangles that drop in one after another | [grid.ssc](grid.ssc) | [grid.py](grid.py) | [grid.js](grid.js) |
| Number layers | Reading the layer list back and renaming every layer by its place | [number_layers.ssc](number_layers.ssc) | [number_layers.py](number_layers.py) | [number_layers.js](number_layers.js) |
| Bounce | A helper function and running totals, a ball that bounces lower each time | [bounce.ssc](bounce.ssc) | [bounce.py](bounce.py) | [bounce.js](bounce.js) |
| Color bars | Seven solids laid side by side from a list of colors | [color_bars.ssc](color_bars.ssc) | [color_bars.py](color_bars.py) | [color_bars.js](color_bars.js) |
| Chart | A bar chart built from a list of records, with the best day picked out and labeled | [chart.ssc](chart.ssc) | [chart.py](chart.py) | [chart.js](chart.js) |

Run any of them with `Slate --script docs/scripting/examples/chart.py`, or add `--capture chart.png` to save the picture afterwards.

The JavaScript versions use After Effects' object model (`app.project.items.addComp`, `comp.layers.addSolid`, `layer.position.setValueAtTime`) where it covers the step, and the `slate` actions for the rest, such as text with a size and color or shapes. AE takes colors as `[r, g, b]` from 0 to 1, so `#16181d` is written `[22 / 255, 24 / 255, 29 / 255]`.

Slate Script divides two whole numbers to a whole number, like C; Python's `//` does the same, and the examples only divide even numbers so that JavaScript's `/` gives the same result.