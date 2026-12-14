# JavaScript

Slate runs JavaScript (`.js`, `.jsx`) with its own engine, built into the program; V8, Node and ExtendScript are not used or needed. Scripts reach Slate two ways, and can mix them:

- `app.project`, an object model shaped like After Effects' scripting API, so most AE scripts that build compositions, layers and keyframes run as they are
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
| `app` | `project`, `version`, `beginUndoGroup(name)`, `endUndoGroup()` |
| `app.project` | `items`, `numItems`, `item(index)` (from 1), `activeItem` (the open composition or `null`) |
| `app.project.items` | `addComp(name, width, height, pixelAspect, duration, frameRate)`, `length` |
| `CompItem` | `name`, `width`, `height`, `duration`, `frameRate`, `time`, `numLayers`, `layers`, `layer(index or name)` (`null` when missing), `openInViewer()` |
| `comp.layers` | `addSolid(color, name, width, height)` with color as `[r, g, b]` from 0 to 1, `addText(text)`, `addShape()`, `length` |
| `Layer` | `name` (setting it renames the layer), `index`, `containingComp`, `transform`, `position`, `scale`, `rotation`, `opacity`, `anchorPoint`, `property(name)`, `remove()` |
| `layer.transform` | `position`, `scale`, `rotation`, `opacity`, `anchorPoint`, `property(name)` |
| `Property` | `value`, `valueAtTime(time)`, `setValue(value)`, `setValueAtTime(time, value)`, `setValuesAtTimes(times, values)`, `numKeys` |
| `$` | `$.writeln(text)` prints a line, like ExtendScript's console |
| `alert(text)` | prints the text; scripts never open windows |

`property(name)` takes AE's display names (`"Position"`, `"Anchor Point"`) and match names (`"ADBE Position"`, `"ADBE Transform Group"`), in any case. Positions read back with three numbers, since every Slate layer can move in depth.

The whole run is one undo step whether or not the script calls `beginUndoGroup`. The object model is itself a JavaScript file built into Slate; an error inside it names the file `(ae)`.

## What works

| Area | Supported |
| --- | --- |
| Values | numbers (doubles, with whole numbers kept exact), strings, booleans, `null`, `undefined`, arrays, objects, functions, classes, `Map` and `Set` (`get`, `set`, `has`, `delete`, `clear`, `size`, `forEach`, `keys`, `values`, `entries`, `for...of`, spread and `Array.from`; keys compare like `===` with `NaN` equal to itself), `Date` (`Date.now`, `Date.UTC`, `Date.parse` and `new Date(...)` for ISO dates and times with `Z` or an offset, every `get`/`set`/`getUTC`/`setUTC` method, `getTimezoneOffset`, `toISOString`, `toJSON`, `toUTCString`, `toString`, `toDateString`, `toTimeString` and US-style `toLocale...String`; subtracting and comparing dates; the local zone comes from Windows, and is UTC on Linux) |
| Generators | `function*` declarations and expressions, `*name()` methods in classes and object literals, `yield`, `yield value`, `yield* iterable`, `next()` (also handing a value back to the paused `yield`) and `return()` giving `{ value, done }` with the function's return value at the end; generators work in `for...of`, spread, `Array.from`, `new Set` and `new Map`, and endless ones stop at `break`. `yield` inside `try` is not there yet |
| Objects to values | `valueOf` and `toString` on your own classes are used by arithmetic, comparisons, `+`, template literals and `String()`; `toJSON` is used by `JSON.stringify` |
| Destructuring | array and object patterns in `let`, `const`, assignments, `for...of` heads and function and arrow parameters, with defaults (`{ size = 2 }`, `[a = 1]`, used only for `undefined`), renaming (`{ s: t }`), nesting and array rest (`[first, ...rest]`) |
| Declarations | `let`, `const` (assigning again is an error), `var`, function declarations (usable before the line that defines them), destructuring of arrays and objects in `let`, `const`, assignments and `for ... of` |
| Operators | `+ - * / % **`, `== != === !==`, `< <= > >=`, `&& || ??`, `&&= ||= ??=` and every other compound assignment, `?.` on members, indexes and calls, bit operators including `>>>`, `typeof`, `void`, `delete`, `in`, `instanceof`, `++` and `--` both ways, `? :`, spread in arrays, objects and calls |
| Statements | `if/else`, `while`, `do ... while`, `for (;;)`, `for ... of`, `for ... in`, `switch` with fall-through, `break`, `continue`, `return`, `throw`, `try/catch/finally` (the binding in `catch` is optional) |
| Functions | default parameters, rest parameters, arrow functions with the outer `this`, closures, methods, getters and setters in object literals, `call` and `apply` |
| Classes | `constructor`, methods, getters and setters, `static` methods and fields, instance fields, `extends`, `super(...)` and `super.method(...)`, `new`, `instanceof` |
| Text | template literals with `${...}`, `\n \t \x41 é` escapes |
| Built-ins | `console.log`, `String`, `Number`, `Boolean`, `parseInt`, `parseFloat`, `isNaN`, `isFinite`, `Error` and `TypeError`, `RangeError`, `ReferenceError`, `SyntaxError`, `EvalError` |
| `Math` | `abs`, `floor`, `ceil`, `round`, `trunc`, `sign`, `sqrt`, `pow`, `min`, `max`, `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`, `log`, `exp`, `hypot`, `random`, `PI`, `E` |
| `JSON` | `stringify` (with an indent as its third argument), `parse` |
| `Object` | `keys`, `values`, `entries`, `assign`, `freeze`, `hasOwnProperty` |
| `Array` | `isArray`, `from`, and on arrays `push`, `pop`, `shift`, `unshift`, `slice`, `splice`, `concat`, `join`, `indexOf`, `lastIndexOf`, `includes`, `reverse`, `sort` (stable, with or without a compare function), `map`, `filter`, `forEach`, `reduce`, `find`, `findIndex`, `some`, `every`, `fill`, `flat`, `length` |
| Strings | `toUpperCase`, `toLowerCase`, `trim`, `trimStart`, `trimEnd`, `split`, `indexOf`, `lastIndexOf`, `includes`, `startsWith`, `endsWith`, `slice`, `substring`, `charAt`, `charCodeAt`, `replace`, `replaceAll`, `padStart`, `padEnd`, `repeat`, `length`, `match`, `matchAll`, `search` |
| Regular expressions | `/pattern/flags` literals and `new RegExp(text, flags)` with Slate's own engine: classes and ranges, `\d \w \s \b` and their opposites, `.`, `^ $`, greedy and lazy `* + ? {n,m}`, alternation, capturing, non-capturing and named groups `(?<name>...)`, backreferences `\1` and `\k<name>`, lookahead and lookbehind, the flags `g i m s u y d`; `test`, `exec` (with `index`, `input`, `groups` and `lastIndex`), `source`, `flags` and the flag properties; strings take them in `match`, `matchAll`, `search`, `split` (with captures and a limit), `replace` and `replaceAll` with `$&`, `` $` ``, `$'`, `$1`, `$<name>`, `$$` or a function. A pattern that would backtrack without end stops with `RangeError` instead of hanging. `\p{...}` Unicode properties are not there yet |
| Numbers | `toFixed`, `toString(radix)`, `Number.isInteger` |

`console.log` prints the way Node does: `0.1 + 0.2` shows `0.30000000000000004`, strings inside arrays and objects get single quotes, nesting deeper than two levels shows `[Array]` or `[Object]`, lines longer than 80 columns break with two-space indents, arrays of more than six short items are laid out in columns, and objects made by a class start with the class name, as in `Counter { count: 13 }`.

## Errors

Errors use V8's names and messages, with the file, line and column where they happened and the calls that led there:

```
edit.js:2:20: RangeError: deep
  called from outer at edit.js:1
  called from (script) at edit.js:3
```

Some of the messages: `TypeError: Cannot read properties of null (reading 'x')`, `ReferenceError: name is not defined`, `TypeError: 5 is not a function`, `TypeError: Assignment to constant variable.`, `RangeError: Maximum call stack size exceeded`. Throwing a value that is not an error shows it as `Uncaught value`. A syntax error stops the script before anything runs, for example `edit.js:1:13: SyntaxError: Unexpected token`.

## Not yet

These are part of the plan and not done:

- `async` and `await`, `yield` inside `try`, labels, the comma operator, tagged templates
- `WeakMap`, `Symbol` (so `[Symbol.iterator]` on your own classes), `Promise`, typed arrays, `Intl` and locale-aware formatting
- object rest in patterns (`{ a, ...others }`)
- `let` in a `for (;;)` loop is one binding for the whole loop rather than a new one for each pass
- the rest of AE's object model: footage and folder items, effects (`property("Effects")`), masks, text documents, markers and render queue