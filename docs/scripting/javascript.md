# JavaScript

Slate runs JavaScript (`.js`, `.jsx`) with its own engine, built into the program; V8, Node and ExtendScript are not used or needed. Scripts reach Slate two ways, and can mix them:

- `app.project`, an object model shaped like After Effects' scripting API, so AE scripts that build compositions, import footage, add layers, effects, masks, text, keyframes, expressions and markers, read and write files and fill the render queue run as they are
- `slate`, where every action in [the API reference](../api/actions.md) is a function that takes one object of arguments and returns an object

```js
app.beginUndoGroup("Titles");
const comp = app.project.items.addComp("Titles", 1920, 1080, 1, 6, 24);
comp.layers.addSolid([0.1, 0.1, 0.12], "Background");

["One", "Two", "Three"].forEach((line, i) => {
  const title = comp.layers.addText(line);
  title.property("Position").setValue([960, 300 + i * 200]);
  title.transform.opacity.setValueAtTime(i, 0);
  title.transform.opacity.setValueAtTime(i + 0.5, 100);
});
app.endUndoGroup();

console.log(`made ${comp.numLayers} layers`);
```

Run it with `Slate --script titles.js`, or over MCP with `slate_run_script` and `language: "javascript"` (or a `path` ending in `.js` or `.jsx`).

## The After Effects object model

| Object | What it has |
| --- | --- |
| `app` | `project`, `version`, `language`, `newProject()`, `open(file)`, `beginUndoGroup(name)`, `endUndoGroup()`, `purge()` |
| `app.project` | `items` (also `items[index]` from 1), `numItems`, `item(index)`, `activeItem` (the open composition or `null`), `rootFolder`, `renderQueue`, `file`, `importFile(importOptions or file)`, `save(file)`, `close()`, `bitsPerChannel` |
| `app.project.items` | `addComp(name, width, height, pixelAspect, duration, frameRate)`, `length`, `[index]` |
| `CompItem` | `id`, `name`, `width`, `height`, `duration`, `frameRate`, `frameDuration`, `time`, `bgColor`, `workAreaStart`, `workAreaDuration`, `hideShyLayers`, `motionBlur`, `frameBlending`, `numLayers`, `layers`, `layer(index, name, or otherLayer and offset)` (`null` when missing), `markerProperty`, `openInViewer()`, `duplicate()`, `remove()`; every setting can be written |
| `FootageItem` | `id`, `name`, `file`, `mainSource` (`file`, `isStill`, `nativeFrameRate`), `width`, `height`, `duration`, `frameRate`, `frameDuration`, `hasVideo`, `hasAudio`, `footageMissing`, `missingFootagePath`, `usedIn` |
| `FolderItem` | `app.project.rootFolder`, with `items`, `numItems` and `item(index)` |
| `ImportOptions` | `new ImportOptions(file)`, `file`, `importAs`, `canImportAs(type)` |
| `comp.layers` | `add(footageOrComp)`, `addSolid(color, name, width, height)` with color as `[r, g, b]` from 0 to 1, `addText(textOrDocument)`, `addBoxText([width, height], text)`, `addShape()`, `addNull()`, `addCamera(name)`, `addLight(name)`, `byName(name)`, `precompose([index], name)`, `length`, `[index]` |
| `Layer` | `id`, `name` (setting it renames the layer), `index`, `containingComp`, `source`, `parent` (settable, or `setParentWithJump(layer)`), `enabled`, `solo`, `shy`, `locked`, `label`, `inPoint`, `outPoint`, `startTime`, `threeDLayer`, `motionBlur`, `blendingMode` (with `BlendingMode`), `guideLayer`, `audioEnabled`, `effectsActive`, `preserveTransparency`, `collapseTransformation`, `nullLayer`, `adjustmentLayer`, `hasVideo`, `hasAudio`, `quality`; `transform`, `position`, `scale`, `rotation`, `opacity`, `anchorPoint`, `Effects`, `effect(name or index)`, `Masks`, `mask(name or index)`, `text`, `sourceText`, `property(name)`, `moveToBeginning()`, `moveToEnd()`, `moveBefore(layer)`, `moveAfter(layer)`, `duplicate()`, `remove()` |
| `layer.transform` | `position`, `scale`, `rotation`, `xRotation`, `yRotation`, `zRotation`, `opacity`, `anchorPoint`, `property(name)` |
| `Property` | `value`, `valueAtTime(time)`, `setValue(value)`, `setValueAtTime(time, value)`, `setValuesAtTimes(times, values)`, `numKeys`, `addKey(time)`, `removeKey(index)`, `keyTime(index)`, `keyValue(index)`, `nearestKeyIndex(time)`, `keyInInterpolationType(index)`, `keyOutInterpolationType(index)`, `setInterpolationTypeAtKey(index, in, out)` (with `KeyframeInterpolationType`), `expression` (read and write), `expressionEnabled`, `expressionError`, `propertyValueType`, `isTimeVarying`, `parentProperty`, `name`, `matchName` |
| `layer.Effects` | `addProperty(name)` (AE match names such as `"ADBE Gaussian Blur 2"`, AE or Slate titles, or Slate names such as `gaussian_blur`), `canAddProperty(name)`, `property(name or index)`, `numProperties` |
| `Effect` | `name`, `matchName` (Slate's effect name), `enabled`, `active`, `propertyIndex`, `numProperties`, `property(name or index)` giving a `Property` for each setting (AE names such as `"Blurriness"` are understood), `moveTo(index)`, `remove()` |
| `layer.Masks` | `addProperty("Mask")`, `property(name or index)`, `numProperties` |
| `MaskProperty` | `name`, `maskMode` (with `MaskMode`), `inverted`, `maskShape`, `maskFeather`, `maskOpacity`, `maskExpansion`, `property(name)` (`"ADBE Mask Shape"` and the others), `remove()` |
| `Shape` | `vertices`, `inTangents`, `outTangents`, `closed`; `maskShape.value` reads one and `maskShape.setValue(shape)` writes it, turning a rectangle or ellipse mask into a path; `setValueAtTime(time, shape)` keys the path |
| `TextDocument` | `text`, `fontSize`, `font`, `fillColor`, `strokeColor`, `strokeWidth`, `applyFill`, `applyStroke`, `justification` (with `ParagraphJustification`), `tracking`, `leading`, `fauxBold`, `underline`, `boxText`, `boxTextSize`; `layer.sourceText.value` gives one and `setValue(document)` writes it back |
| `comp.markerProperty` | `numKeys`, `keyTime(index)`, `keyValue(index)` giving a `MarkerValue`, `setValueAtTime(time, new MarkerValue(comment))`, `removeKey(index)`, `nearestKeyIndex(time)` |
| `app.project.renderQueue` | `items` with `add(comp)`, `numItems`, `item(index)`, `render()` (renders the queue and returns when it is done), `rendering`, `stopRendering()`, `pauseRendering(paused)` |
| `RenderQueueItem` | `comp`, `status` (with `RQItemStatus`), `numOutputModules`, `outputModule(1)` with `file` (setting it picks where and, from the ending, how the job writes) and `format`, `remove()` |
| `File` and `Folder` | `new File(path)` or `File(path)`: `name`, `fsName`, `path`, `parent`, `exists`, `length`, `open(mode)` with `"r"`, `"w"`, `"a"` and `"e"`, `read(chars)`, `readln()`, `write(...)`, `writeln(...)`, `eof`, `close()`, `copy(target)`, `remove()`; `new Folder(path)`: `exists`, `create()`, `getFiles(mask)` with a wildcard such as `"*.png"` or a test function |
| `$` | `$.writeln(text)` prints a line, like ExtendScript's console |
| `alert(text)` | prints the text; scripts never open windows |

```js
const comp = app.project.items.addComp("Titles", 1920, 1080, 1, 6, 30);
const glow = comp.layers.addSolid([0.95, 0.75, 0.2], "Glow", 900, 900);
glow.Effects.addProperty("ADBE Gaussian Blur 2").property("Blurriness").setValue(60);
const shape = new Shape();
shape.vertices = [[450, 60], [840, 450], [450, 840], [60, 450]];
glow.Masks.addProperty("Mask").maskShape.setValue(shape);
const title = comp.layers.addText("Slate");
const doc = title.sourceText.value;
doc.fontSize = 220;
doc.fauxBold = true;
title.sourceText.setValue(doc);
comp.markerProperty.setValueAtTime(1, new MarkerValue("Title in"));
const job = app.project.renderQueue.items.add(comp);
job.outputModule(1).file = new File("C:/renders/titles.mp4");
```

[Picture](../media/scripting_ae_model.png), [light](../media/scripting_ae_model_light.png): the script above, run from the Scripts panel.

`property(name)` takes AE's display names (`"Position"`, `"Anchor Point"`, `"Effects"`, `"Masks"`, `"Source Text"`) and match names (`"ADBE Position"`, `"ADBE Transform Group"`, `"ADBE Effect Parade"`, `"ADBE Mask Parade"`), in any case. Positions read back with three numbers, since every Slate layer can move in depth. Layers are found by their id, so renaming or moving a layer keeps the objects a script holds working.

Where Slate's model differs from After Effects:

- Markers belong to compositions: `comp.markerProperty` holds them and `layer.marker` throws.
- The project has no folders: `rootFolder` holds every item and `items.addFolder` throws.
- `renderQueue.items.add(comp)` makes a job right away when Slate knows where to write (an output folder from `render_preset`, or a saved project); otherwise the item waits with `RQItemStatus.NEEDS_OUTPUT` until its output module's `file` is set, and `render()` refuses to start while one waits. Setting `file` moves the job to the end of the queue.
- Files are read and written as UTF-8 text.

The whole run is one undo step whether or not the script calls `beginUndoGroup`. The object model is itself a JavaScript file built into Slate (`src/script/js_ae`); an error inside it names the file `(ae)`.

## ScriptUI

Scripts build windows with After Effects' ScriptUI. They open as tabs in the Script panels view inside Slate's window, drawn in Slate's own style; nothing opens a window of its own. The view shows itself on the right when a script opens its first window, and Window > Script panels shows it any time.

```js
const dlg = new Window("dialog", "Rename layers");
dlg.alignChildren = ["fill", "top"];
const row = dlg.add("group");
row.add("statictext", undefined, "Name:");
const name = row.add("edittext", undefined, "Shot");
name.characters = 16;
const options = dlg.add("panel", undefined, "Options");
const numbers = options.add("checkbox", undefined, "Keep numbers");
const buttons = dlg.add("group");
buttons.alignment = "right";
buttons.add("button", undefined, "OK", { name: "ok" });
buttons.add("button", undefined, "Cancel", { name: "cancel" });

if (dlg.show() === 1) console.log("rename to", name.text, numbers.value);
```

[Picture](../media/scriptui_dialog.png), [light](../media/scriptui_dialog_light.png).

| Part | What it has |
| --- | --- |
| Windows | `new Window(type, title, bounds, properties)` with `dialog`, `palette` or `window`, or a resource string such as `"dialog { text: 'Hi', ok: Button { text: 'OK' } }"`; `show()`, `close(result)`, `hide()`, `center()`, `update()`, `layout.layout(recalculate)`, `layout.resize()`, `defaultElement`, `cancelElement`, `text`, `properties.resizeable`; `Window.alert`, `Window.confirm` and `Window.prompt` |
| Elements | `add(type, bounds, text or items, properties)` and `add(resource)` for `panel`, `group`, `button`, `iconbutton`, `statictext`, `edittext` (`characters`, `properties.multiline` and `readonly`), `checkbox`, `radiobutton`, `slider` and `scrollbar` (`value`, `minvalue`, `maxvalue`), `dropdownlist` and `listbox` (`items`, `selection` as an item, an index or text, `add("item", text)`, `remove`, `removeAll`, `find`), `progressbar` (`value`, `maxvalue`); `children`, `parent`, `window`, `remove`, `findElement(name)`; named elements in a resource string are properties of their parent |
| Every element | `text`, `name`, `enabled`, `visible`, `helpTip`, `bounds`, `size`, `location`, `preferredSize`, `minimumSize`, `maximumSize`, `alignment`, `properties`, `graphics` (`font`, colors, `newPen`, `newBrush`, `measureString`), `show()`, `hide()`, `notify(event)`, `addEventListener`, `removeEventListener`, `dispatchEvent` |
| Layout | containers lay out their children with `orientation` (`column`, `row`, `stack`), `alignChildren` and each child's `alignment` (`left`, `right`, `top`, `bottom`, `center`, `fill`, one value or a pair), `margins` (a number or `[left, top, right, bottom]`) and `spacing`; windows and panels start in a column with margins 15 and 12, groups in a row with no margins, spacing 10 everywhere. An element with `bounds` keeps its place. Children whose `alignment` fills along the row or column share the space left over |
| Events | `onClick` (buttons, checkboxes, radio buttons), `onChanging` and `onChange` (text fields, sliders, lists), `onDoubleClick`, `onShow`, `onClose` (returning `false` keeps the window open), `onResize` |

How windows behave:

- A dialog's `show()` waits for the answer: the script stops there while the dialog is open in its tab and goes on when the dialog closes, with `close(result)`'s value, 1 for its OK button (named or labelled OK), 2 for Cancel, the tab's Close button or Escape. Enter presses OK.
- A palette's or window's `show()` returns at once; the script finishes and its windows stay open, with their `onClick` and the other handlers running when they are used. The script ends when its last window closes.
- Each click, edit or change that alters the project is one undo step.
- A dialog shown from inside `onClick`, a timer or a promise cannot wait, because the script's own lines have already finished; `show()` there throws an error that names the reason.
- Scripts in the `ScriptUI Panels` folder inside the Scripts folder are listed under Window > Script panels. Picking one runs it with `this` set to a `Panel` it builds into, the usual `this instanceof Panel ? this : new Window("palette")` pattern; the panel fills its tab and is laid out again when the tab changes size.

Clicking a control picks it, and the inspector shows its window, kind, name, id, text, value, place and size until a layer is selected. The `scriptui_list`, `scriptui_press`, `scriptui_set`, `scriptui_close`, `scriptui_panel` and `scriptui_view` actions drive the same windows from scripts, the finder and MCP. [Picture of a palette and a docked panel](../media/scriptui_panels.png), [light](../media/scriptui_panels_light.png).

## What works

| Area | Supported |
| --- | --- |
| Values | numbers (doubles, with whole numbers kept exact), strings, booleans, `null`, `undefined`, symbols (`Symbol(description)`, `description`, `Symbol.for`, `Symbol.keyFor`; symbol keys stay out of `Object.keys`, `for...in` and `JSON.stringify` but are copied by spread and `Object.assign`), arrays, objects, functions, classes, `Map` and `Set` (`get`, `set`, `has`, `delete`, `clear`, `size`, `forEach`, `keys`, `values` and `entries` giving iterators, `for...of`, spread and `Array.from`; keys compare like `===` with `NaN` equal to itself), `Date` (`Date.now`, `Date.UTC`, `Date.parse` and `new Date(...)` for ISO dates and times with `Z` or an offset, every `get`/`set`/`getUTC`/`setUTC` method, `getTimezoneOffset`, `toISOString`, `toJSON`, `toUTCString`, `toString`, `toDateString`, `toTimeString` and US-style `toLocale...String`; subtracting and comparing dates; the local zone comes from Windows, and is UTC on Linux) |
| Generators | `function*` declarations and expressions, `*name()` methods in classes and object literals, `yield`, `yield value`, `yield* iterable` (values passed to `next()` reach the inner generator and `const r = yield* inner()` gets its return value), `next()` (also handing a value back to the paused `yield`), `throw()` (raising the error at the paused `yield`, where a `try` in the generator can catch it) and `return()` (running the generator's `finally` blocks, which may still `yield`) giving `{ value, done }` with the function's return value at the end; leaving a `for...of` with `break`, `return` or a labeled `continue` and destructuring only the first items close the iterator the same way; `yield` works inside `try`, `catch` and `finally`; generators work in `for...of`, spread, `Array.from`, `new Set` and `new Map`, and endless ones stop at `break`; arrow functions made inside a generator share its variables across every `yield` |
| Async | `async` functions, arrow functions, class and object methods; `await` on promises, other thenables and plain values; `Promise` with `then`, `catch`, `finally`, `Promise.resolve`, `reject`, `all`, `allSettled`, `race`, `any` (rejecting with `AggregateError`) and `withResolvers`; `queueMicrotask`. Async generators (`async function*`, `async *name()` methods) with `yield`, `await`, `yield*` over async and ordinary iterables, and `next()`, `return()` and `throw()` that may be called again before the last one settles; `for await (... of ...)` over async generators, ordinary generators and arrays of promises. Jobs run after the script in the same order as Node, one microtask queue, so `then` callbacks, `await` and `queueMicrotask` interleave exactly as they do there |
| Objects to values | `valueOf` and `toString` on your own classes are used by arithmetic, comparisons, `+`, template literals and `String()`; `toJSON` is used by `JSON.stringify` |
| Destructuring | array and object patterns in `let`, `const`, assignments, `for...of` heads and function and arrow parameters, with defaults (`{ size = 2 }`, `[a = 1]`, used only for `undefined`), renaming (`{ s: t }`), nesting, array rest (`[first, ...rest]`) and object rest (`{ a, ...others }`) |
| Declarations | `let`, `const` (assigning again is an error), `var` (one binding for the whole function, usable before its line as `undefined`), function declarations (usable before the line that defines them), destructuring of arrays and objects in `let`, `const`, assignments and `for ... of`; `let` in a `for (;;)` head is a new binding on every pass, so closures made in the loop keep their own value |
| Operators | `+ - * / % **`, `== != === !==`, `< <= > >=`, `&& || ??`, `&&= ||= ??=` and every other compound assignment, `?.` on members, indexes, calls and method calls (a missing link makes the whole rest of the chain `undefined`), bit operators including `>>>`, `typeof`, `void`, `delete`, `in`, `instanceof`, `++` and `--` both ways, `? :`, the comma operator, spread in arrays, objects and calls |
| Statements | `if/else`, `while`, `do ... while`, `for (;;)`, `for ... of`, `for ... in`, `switch` with fall-through, `break`, `continue`, labels on loops, switches and blocks with `break label` and `continue label`, `return`, `throw`, `try/catch/finally` (the binding in `catch` is optional) |
| Functions | default parameters, rest parameters, `arguments` (what was passed, also seen by arrow functions inside), `new.target`, arrow functions with the outer `this`, closures, methods, getters and setters in object literals, `call` and `apply` |
| Iteration | `[Symbol.iterator]()` on your own classes and objects, returning a generator or any object with `next()`; such objects work in `for...of` (lazily, so endless ones stop at `break`), spread, `Array.from`, destructuring, `new Map`, `new Set` and `for await`; arrays and strings have `[Symbol.iterator]()` too. `Symbol.asyncIterator`, `Symbol.hasInstance` (custom `instanceof`) and `Symbol.toPrimitive` (with the `string` or `default` hint) are used where JavaScript uses them |
| Classes | `constructor`, methods, getters and setters, `static` methods and fields, `static { ... }` blocks, instance fields, private `#fields`, `#methods` and `static #fields` with `#name in object`, class expressions including `class extends`, `extends`, `super(...)` and `super.method(...)`, `new`, `instanceof`; classes can extend `Error` and the other error types, so `class NotFound extends Error` makes errors with your own name, fields and methods that `throw`, `catch`, `instanceof Error` and `String()` treat like built-in ones |
| Text | template literals with `${...}`, tagged templates (the tag gets the cooked strings, their `raw` text and the values), `\n \t \r \b \f \v \0 \x41 \u0041 \u{1F600}` escapes, old octal escapes like `\101`, any other escaped character as itself and a backslash at the end of a line to continue it; a UTF-8 byte order mark at the start of a file is skipped |
| Built-ins | `globalThis`, `console.log`, `String`, `Number`, `Boolean`, `parseInt`, `parseFloat`, `isNaN`, `isFinite`, `Error` and `TypeError`, `RangeError`, `ReferenceError`, `SyntaxError`, `EvalError`, `AggregateError`, `URIError`, `DOMException`, `Promise`, `queueMicrotask`, `setTimeout`, `setInterval`, `setImmediate` and their `clear` functions (timers run after the script in order of their due time on a script clock, without real waiting), `WeakMap`, `WeakSet`, `WeakRef`, `FinalizationRegistry`, `structuredClone` (cycles, arrays, objects, `Date`, `Map`, `Set`, errors, regular expressions), `encodeURIComponent`, `encodeURI`, `decodeURIComponent`, `decodeURI`, `escape`, `unescape`, `btoa`, `atob` |
| `Math` | `abs`, `floor`, `ceil`, `round`, `trunc`, `sign`, `sqrt`, `cbrt`, `pow`, `min`, `max`, `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`, `sinh`, `cosh`, `tanh`, `asinh`, `acosh`, `atanh`, `log`, `log2`, `log10`, `log1p`, `exp`, `expm1`, `hypot`, `clz32`, `imul`, `fround`, `random`, `PI`, `E`, `LN2`, `LN10`, `LOG2E`, `LOG10E`, `SQRT2`, `SQRT1_2` |
| `JSON` | `stringify` with a replacer function or list of keys and an indent, `parse` with a reviver |
| `Object` | `keys`, `values`, `entries`, `assign`, `create`, `getPrototypeOf`, `setPrototypeOf`, `defineProperty` and `defineProperties` (values, getters and setters, `enumerable`, `writable` and `configurable`), `getOwnPropertyDescriptor(s)`, `getOwnPropertyNames`, `getOwnPropertySymbols`, `freeze`, `seal`, `preventExtensions` with `isFrozen`, `isSealed` and `isExtensible` (writes to locked objects are ignored and locked arrays refuse `push` and the rest with V8's errors), `is`, `hasOwn`, `fromEntries`, `groupBy`; `Object.prototype` has `hasOwnProperty`, `isPrototypeOf`, `propertyIsEnumerable` and `toString` for the `Object.prototype.toString.call(x)` idiom |
| `Array` | `Array(n)`, `new Array(...)`, `Array.isArray`, `Array.from` (with a map function), `Array.of`, and on arrays `push`, `pop`, `shift`, `unshift`, `slice`, `splice`, `toSpliced`, `concat`, `join`, `indexOf`, `lastIndexOf`, `includes`, `reverse`, `toReversed`, `sort` (stable, with or without a compare function), `toSorted`, `with`, `at`, `map`, `filter`, `forEach`, `reduce`, `reduceRight`, `find`, `findIndex`, `findLast`, `findLastIndex`, `some`, `every`, `fill`, `copyWithin`, `flat`, `flatMap`, `keys`, `values`, `entries`, `length`; `Array.prototype.slice.call(...)` and the other methods work on array-like objects and strings, and methods you add to `Array.prototype`, `String.prototype`, `Number.prototype` or `Function.prototype` are found on every array, string, number or function |
| BigInt | `123n`, `0x1fn` and `1_000n` literals, `BigInt()` from numbers and strings, `+ - * / % **` with truncating division, the bit operators and shifts, comparisons and `==` against numbers and strings, `++` and `--`, `typeof` giving `bigint`, `toString(radix)`, `toLocaleString`, `BigInt.asIntN` and `asUintN`; mixing with numbers, `>>>`, unary `+`, `JSON.stringify` and division by zero give V8's errors (`src/script/js_bigint`, on `src/base/bigint`) |
| Binary data | `ArrayBuffer` (with `slice` and `isView`), `Int8Array`, `Uint8Array`, `Uint8ClampedArray`, `Int16Array`, `Uint16Array`, `Int32Array`, `Uint32Array`, `Float32Array`, `Float64Array`, `BigInt64Array` and `BigUint64Array` over shared buffers (indexes wrap or clamp like V8, 64-bit values wrap like `BigInt.asIntN(64)` and `asUintN(64)`, writing a number into a BigInt array or a BigInt into a number array gives V8's `TypeError`, little-endian, with `from`, `of`, `subarray`, `set`, `slice` and the array methods), `DataView` with every `get` and `set` in either byte order, `getBigInt64`, `getBigUint64`, `setBigInt64` and `setBigUint64` included, `TextEncoder` and `TextDecoder` for UTF-8 (bad bytes become U+FFFD) (`src/script/js_typed`) |
| Unicode text | strings are stored as UTF-8 but measured the way JavaScript measures them: `length`, indexes, `charAt`, `charCodeAt`, `codePointAt`, `slice`, `substring`, `indexOf` and its position argument, `padStart`, `split('')`, `match.index`, `lastIndex` and replacer offsets count UTF-16 units, so an emoji has length 2 and can be split into its two halves; `for...of`, spread and `Array.from` walk whole characters; `toUpperCase` and `toLowerCase` cover Latin (with `ß` becoming `SS`), Greek, Cyrillic, Armenian and full-width letters; `trim` removes every Unicode space; `normalize` gives `NFC`, `NFD`, `NFKC` and `NFKD` for accented Latin, Greek and Cyrillic letters, Hangul syllables, ligatures and full-width forms; `localeCompare` sorts the way ICU does for these scripts: letters by their base letter, then accents, then lowercase before uppercase, with punctuation before digits before letters |
| Strings | `String.fromCharCode`, `String.fromCodePoint`, `String.raw`, and on strings `toUpperCase`, `toLowerCase`, `trim`, `trimStart`, `trimEnd`, `split`, `indexOf`, `lastIndexOf`, `includes`, `startsWith`, `endsWith`, `slice`, `substring`, `substr`, `at`, `charAt`, `charCodeAt`, `codePointAt`, `concat`, `localeCompare`, `replace`, `replaceAll`, `padStart`, `padEnd`, `repeat`, `length`, `match`, `matchAll`, `search` |
| Functions | `bind` (with leading arguments), `call`, `apply`, `name`, `length`; `instanceof Function`, `instanceof Array` and `instanceof Object` work |
| Regular expressions | `/pattern/flags` literals and `new RegExp(text, flags)` with Slate's own engine: classes and ranges, `\d \w \s \b` and their opposites, `.`, `^ $`, greedy and lazy `* + ? {n,m}`, alternation, capturing, non-capturing and named groups `(?<name>...)`, backreferences `\1` and `\k<name>`, lookahead and lookbehind, the flags `g i m s u y d`; `test`, `exec` (with `index`, `input`, `groups` and `lastIndex`), `source`, `flags` and the flag properties; strings take them in `match`, `matchAll`, `search`, `split` (with captures and a limit), `replace` and `replaceAll` with `$&`, `` $` ``, `$'`, `$1`, `$<name>`, `$$` or a function. A pattern that would backtrack without end stops with `RangeError` instead of hanging. With the `u` flag, `\p{...}` and `\P{...}` match every general category and group (`L`, `LC`, `Lu`, `Ll`, `Lt`, `Lm`, `Lo`, `M`, `Mn`, `Mc`, `Me`, `N`, `Nd`, `Nl`, `No`, `P` and its seven kinds, `S`, `Sm`, `Sc`, `Sk`, `So`, `Z`, `Zs`, `Zl`, `Zp`, `C`, `Cc`, `Cf`, `Cs`, `Co`, `Cn`, their long names and `General_Category=` or `gc=` forms) over the whole Unicode 16.0 database, `White_Space`, `Alphabetic`, `Uppercase`, `Lowercase`, `Emoji`, `Emoji_Presentation`, `Extended_Pictographic`, `ASCII`, `Any`, `Hex_Digit` and `Script=` or `sc=` Latin, Greek, Cyrillic, Armenian, Hebrew, Arabic, Devanagari, Thai, Georgian, Hangul, Hiragana, Katakana and Han (`src/base/unicode`) |
| Numbers | `toFixed`, `toPrecision` and `toExponential` (rounded from the exact binary value, as V8 does, so `(0.1).toFixed(20)` is `0.10000000000000000555` and `(1e20).toFixed(2)` keeps every digit), `toString(radix)` with fractions (`(255.5).toString(16)` is `ff.8`), `toLocaleString` through `Intl.NumberFormat`, `Number.isInteger`, `isSafeInteger`, `isFinite`, `isNaN`, `parseFloat`, `parseInt`, `EPSILON`, `MAX_SAFE_INTEGER`, `MIN_SAFE_INTEGER`, `MAX_VALUE`, `MIN_VALUE`, `POSITIVE_INFINITY`, `NEGATIVE_INFINITY` |
| `Proxy` and `Reflect` | `new Proxy(target, handler)` with every trap: `get`, `set`, `has`, `deleteProperty`, `ownKeys`, `getOwnPropertyDescriptor`, `defineProperty`, `getPrototypeOf`, `setPrototypeOf`, `isExtensible`, `preventExtensions`, `apply` and `construct`; a missing trap passes the operation to the target. Traps run for property reads and writes, `in`, `delete`, method calls, calls and `new`, `Object.keys`, `values`, `entries`, `for...in`, spread, `JSON.stringify`, `instanceof` and array methods; `typeof` gives `function` for a proxy of a function, `Array.isArray` sees through to the target and `console.log` shows the target. `Proxy.revocable` gives a `revoke` function, after which every operation throws V8's `Cannot perform 'get' on a proxy that has been revoked`. V8's invariant checks for read-only targets and its errors for bad trap results are kept. `Reflect` has `get` and `set` with a receiver, `has`, `deleteProperty`, `ownKeys`, `apply`, `construct` with a new target, `getPrototypeOf`, `setPrototypeOf`, `defineProperty`, `getOwnPropertyDescriptor`, `isExtensible` and `preventExtensions` (`src/script/js_proxy`). `new F(...args)` spreads arguments into constructors |
| `Intl` | `NumberFormat` (decimal, percent, currency with symbol, code or name, units with short, narrow or long names, compact notation, `signDisplay`, fraction, integer and significant digits, `formatToParts`, `formatRange`, BigInt values), `DateTimeFormat` (`dateStyle`, `timeStyle`, each field, `hour12`, `timeZone: 'UTC'`, `formatToParts`), `Collator` (`numeric`, and `sensitivity` base, accent, case or variant), `PluralRules` (cardinal and ordinal), `ListFormat` (and, or, unit), `RelativeTimeFormat` (with `numeric: 'auto'` giving `yesterday` and `next week`), `getCanonicalLocales` and `supportedValuesOf`; the locales are English (US, UK, India with lakh grouping), German, French, Spanish, Italian, Portuguese, Dutch, Swedish, Japanese and Chinese, with the separators, spaces and month and day names ICU uses; `toLocaleString`, `toLocaleDateString` and `toLocaleTimeString` on numbers, BigInts and dates go through it |

`console.log` prints the way Node does: `0.1 + 0.2` shows `0.30000000000000004`, strings inside arrays and objects get single quotes, nesting deeper than two levels shows `[Array]` or `[Object]`, lines longer than 80 columns break with two-space indents, arrays of more than six short items are laid out in columns, and objects made by a class start with the class name, as in `Counter { count: 13 }`.

## Errors

Errors use V8's names and messages, with the file, line and column where they happened and the calls that led there:

```
edit.js:2:20: RangeError: deep
  called from outer at edit.js:1
  called from (script) at edit.js:3
```

Some of the messages: `TypeError: Cannot read properties of null (reading 'x')`, `ReferenceError: name is not defined`, `TypeError: 5 is not a function`, `TypeError: Assignment to constant variable.`, `RangeError: Maximum call stack size exceeded`. Throwing a value that is not an error shows it as `Uncaught value`. A syntax error stops the script before anything runs, for example `edit.js:1:13: SyntaxError: Unexpected token`.

A promise that is rejected and still has no handler once every job has run fails the script the way Node does, with the place the error was thrown:

```
edit.js:3:3: Uncaught (in promise) TypeError: lost value
```

Handling it later in the same run, for example in a `then` added by another job, is fine.

Errors are objects: `throw` and `catch` hand over the same error, the place shown is where it was made, `new Error(message, { cause })` keeps the cause, your own properties such as `error.code` stay on it and print after the message, and `message` and `name` can be changed. `Error.captureStackTrace(object)` is there for code written for Node and fills in `object.stack`. `await` and `for await` outside an `async` function are syntax errors.

## Expressions

Expressions are JavaScript too. They run on the same engine as scripts, with everything above, and the After Effects expression vocabulary on top. Each expression is read and compiled once, then run each time its property is drawn; the value of its last statement is the result.

```js
// Position: follow the leader with a delay and a little drift
const lead = thisComp.layer("Lead").transform.position;
const late = lead.valueAtTime(time - 0.2);
late + [0, 40] + wiggle(1, 6) - value
```

| Group | Names |
| --- | --- |
| Global | `time`, `value`, `thisComp`, `thisLayer`, `thisProperty`, `thisProject`, `comp(name)`, `footage(name)`, `colorDepth`, `posterizeTime(fps)` |
| Vector math | `add`, `sub`, `mul`, `div`, `clamp`, `dot`, `cross`, `normalize`, `length(vec)`, `length(a, b)`, `lookAt(from, at)` (a 3D orientation for 3D points) |
| Random numbers | `seedRandom(offset, timeless)`, `random()`, `random(max)`, `random(min, max)`, `gaussRandom(...)` with the same forms, `noise(valueOrArray)` |
| Interpolation | `linear`, `ease`, `easeIn`, `easeOut`, each with 3 or 5 values, on numbers and arrays |
| Color | `rgbToHsl`, `hslToRgb`, `hexToRgb` |
| Time | `timeToFrames`, `framesToTime`, `timeToTimecode`, `timeToNTSCTimecode` (with drop frame), `timeToFeetAndFrames`, `timeToCurrentFormat`, `degreesToRadians`, `radiansToDegrees` |
| Composition | `layer(index)`, `layer(name)`, `layer(otherLayer, offset)`, `numLayers`, `marker`, `activeCamera`, `width`, `height`, `duration`, `frameDuration`, `bgColor`, `shutterAngle`, `shutterPhase`, `pixelAspect`, `displayStartTime`, `ntscDropFrame`, `name` |
| Footage | `width`, `height`, `duration`, `frameDuration`, `pixelAspect`, `ntscDropFrame`, `name` |
| Layer | `name`, `index`, `parent`, `hasParent`, `inPoint`, `outPoint`, `startTime`, `width`, `height`, `hasVideo`, `hasAudio`, `active`, `enabled`, `audioActive`, `source`, `sourceTime(t)`, `sourceRectAtTime(t, includeExtents)`, `sampleImage(point, radius, postEffect, t)`, `effect(nameOrIndex)`, `mask(nameOrIndex)`, `marker`, `text`, `transform` |
| Layer properties | `anchorPoint`, `position`, `scale`, `rotation`, `xRotation`, `yRotation`, `zRotation`, `opacity`, `timeRemap`, `audioLevels`; cameras' `zoom`, `focusDistance`, `aperture`; lights' `intensity`, `color`, `coneAngle`, `coneFeather`; Slate's own `size`, `roundness`, `fill`, `stroke`, `strokeWidth`, `fontSize`, `tracking`, `leading`, `volume`, `pan` |
| Space transforms | `toComp`, `fromComp`, `toWorld`, `fromWorld`, `toCompVec`, `fromCompVec`, `toWorldVec`, `fromWorldVec`, `fromCompToSurface` |
| Property | `value`, `valueAtTime(t)`, `velocity`, `velocityAtTime(t)`, `speed`, `speedAtTime(t)`, `wiggle(freq, amp, octaves, ampMult, t)` (with an array amount per dimension), `temporalWiggle`, `smooth(width, samples, t)`, `loopIn` and `loopOut` (`cycle`, `pingpong`, `offset`, `continue`, with a number of keyframes), `loopInDuration`, `loopOutDuration`, `key(index)`, `nearestKey(t)`, `numKeys`, `name`, `propertyGroup(countUp)`, `propertyIndex`; a property also reads like its value, so `position[0]` and `position + [10, 0]` work |
| Effects and masks | `effect("Blur")("Radius")`, `effect(1).param(2)`, `effect(1).name`, `active`; `mask("Mask 1").maskOpacity`, `maskFeather`, `maskExpansion`, `invert`, `maskPath` |
| Paths | `points(t)`, `inTangents(t)`, `outTangents(t)`, `isClosed()`, `pointOnPath(percentage, t)`, `tangentOnPath`, `normalOnPath`, `createPath(points, inTangents, outTangents, isClosed)` on mask paths and shape layers' paths |
| Keys and markers | `key(n).value`, `.time`, `.index`; `marker.key(n)` or `marker.key("comment")` with `time`, `duration`, `comment`, `chapter`, `url`, `frameTarget`, `eventCuePoint`, `cuePointName`, `parameters`, `protectedRegion`, and `marker.nearestKey(t)` |
| Text | `text.sourceText` (it acts as its string: `length`, `toUpperCase()`, `split()`), `text.sourceText.style`, `getStyleAt(index, t)`, `createStyle()` |
| Text style | `font`, `fontSize`, `fillColor`, `strokeColor`, `strokeWidth`, `isFauxBold`, `isFauxItalic`, `isAllCaps`, `isSmallCaps`, `tracking`, `leading`, `autoLeading`, `baselineShift`, `applyFill`, `applyStroke`, and a `set...` for each plus `setText`; a text expression that ends in a style draws the text with it, so `text.sourceText.style.setFontSize(80).setFillColor([1, 0, 0]).setText("Big")` makes large red words |

The names a layer or property has can be used bare, as in After Effects: `position`, `effect("Slider")`, `wiggle(2, 30)` and `loopOut()` mean `thisLayer.position`, `thisLayer.effect(...)` and `thisProperty.wiggle(...)`. The same groups, with a working example for each item, are listed by the `expression_language` action and shown by the language menu.

How expressions differ from scripts:

- `+`, `-`, `*`, `/` and `%` work on arrays as vectors: `[10, 20] + [1, 2] * 3` is `[13, 26]`; a single number is spread over an array for `*` and `/`.
- Variables an expression assigns without declaring stay inside that expression, so nothing leaks from one property or frame to the next.
- A line that starts with `[` or `(` starts a new statement, so `x = 3` followed by `[x, x * 2]` on the next line works without a semicolon.
- An expression cannot change the project: `slate` and `app` are not there. Promise callbacks and timers do not run.
- One frame of an expression can run 5,000,000 steps; a stuck loop stops with "the expression runs for too long". A result that is not a number (dividing by zero, text for a number) is an error rather than a silent zero.
- Errors name the line: `line 2: ReferenceError: speed2 is not defined`. They show in the viewer's error bar, with arrows to step through them and Show to open the expression in the inspector; the property's name turns amber with a `!` in the inspector and the timeline.
- Memory the expressions make is collected as they run, so long renders and previews do not grow.

The language menu is the `fx` button left of the inspector's expression editor: its groups open into their items, and picking one inserts it at the cursor. [Picture](../media/expression_language_menu.png), [light](../media/expression_language_menu_light.png).

## Not yet

These are part of the plan and not done:

- project folders, which Slate's bin does not have yet
- ScriptUI's `onDraw` custom drawing and images on buttons