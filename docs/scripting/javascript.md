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
| Values | numbers (doubles, with whole numbers kept exact), strings, booleans, `null`, `undefined`, symbols (`Symbol(description)`, `description`, `Symbol.for`, `Symbol.keyFor`; symbol keys stay out of `Object.keys`, `for...in` and `JSON.stringify` but are copied by spread and `Object.assign`), arrays, objects, functions, classes, `Map` and `Set` (`get`, `set`, `has`, `delete`, `clear`, `size`, `forEach`, `keys`, `values` and `entries` giving iterators, `for...of`, spread and `Array.from`; keys compare like `===` with `NaN` equal to itself), `Date` (`Date.now`, `Date.UTC`, `Date.parse` and `new Date(...)` for ISO dates and times with `Z` or an offset, every `get`/`set`/`getUTC`/`setUTC` method, `getTimezoneOffset`, `toISOString`, `toJSON`, `toUTCString`, `toString`, `toDateString`, `toTimeString` and US-style `toLocale...String`; subtracting and comparing dates; the local zone comes from Windows, and is UTC on Linux) |
| Generators | `function*` declarations and expressions, `*name()` methods in classes and object literals, `yield`, `yield value`, `yield* iterable`, `next()` (also handing a value back to the paused `yield`), `throw()` (raising the error at the paused `yield`, where a `try` in the generator can catch it) and `return()` giving `{ value, done }` with the function's return value at the end; `yield` works inside `try`, `catch` and `finally`; generators work in `for...of`, spread, `Array.from`, `new Set` and `new Map`, and endless ones stop at `break` |
| Async | `async` functions, arrow functions, class and object methods; `await` on promises, other thenables and plain values; `Promise` with `then`, `catch`, `finally`, `Promise.resolve`, `reject`, `all`, `allSettled`, `race`, `any` (rejecting with `AggregateError`) and `withResolvers`; `queueMicrotask`. Async generators (`async function*`, `async *name()` methods) with `yield`, `await`, `yield*` over async and ordinary iterables, and `next()`, `return()` and `throw()` that may be called again before the last one settles; `for await (... of ...)` over async generators, ordinary generators and arrays of promises. Jobs run after the script in the same order as Node, one microtask queue, so `then` callbacks, `await` and `queueMicrotask` interleave exactly as they do there |
| Objects to values | `valueOf` and `toString` on your own classes are used by arithmetic, comparisons, `+`, template literals and `String()`; `toJSON` is used by `JSON.stringify` |
| Destructuring | array and object patterns in `let`, `const`, assignments, `for...of` heads and function and arrow parameters, with defaults (`{ size = 2 }`, `[a = 1]`, used only for `undefined`), renaming (`{ s: t }`), nesting, array rest (`[first, ...rest]`) and object rest (`{ a, ...others }`) |
| Declarations | `let`, `const` (assigning again is an error), `var` (one binding for the whole function, usable before its line as `undefined`), function declarations (usable before the line that defines them), destructuring of arrays and objects in `let`, `const`, assignments and `for ... of`; `let` in a `for (;;)` head is a new binding on every pass, so closures made in the loop keep their own value |
| Operators | `+ - * / % **`, `== != === !==`, `< <= > >=`, `&& || ??`, `&&= ||= ??=` and every other compound assignment, `?.` on members, indexes, calls and method calls (a missing link makes the whole rest of the chain `undefined`), bit operators including `>>>`, `typeof`, `void`, `delete`, `in`, `instanceof`, `++` and `--` both ways, `? :`, the comma operator, spread in arrays, objects and calls |
| Statements | `if/else`, `while`, `do ... while`, `for (;;)`, `for ... of`, `for ... in`, `switch` with fall-through, `break`, `continue`, labels on loops, switches and blocks with `break label` and `continue label`, `return`, `throw`, `try/catch/finally` (the binding in `catch` is optional) |
| Functions | default parameters, rest parameters, `arguments` (what was passed, also seen by arrow functions inside), `new.target`, arrow functions with the outer `this`, closures, methods, getters and setters in object literals, `call` and `apply` |
| Iteration | `[Symbol.iterator]()` on your own classes and objects, returning a generator or any object with `next()`; such objects work in `for...of` (lazily, so endless ones stop at `break`), spread, `Array.from`, destructuring, `new Map`, `new Set` and `for await`; arrays and strings have `[Symbol.iterator]()` too. `Symbol.asyncIterator`, `Symbol.hasInstance` (custom `instanceof`) and `Symbol.toPrimitive` (with the `string` or `default` hint) are used where JavaScript uses them |
| Classes | `constructor`, methods, getters and setters, `static` methods and fields, `static { ... }` blocks, instance fields, private `#fields`, `#methods` and `static #fields` with `#name in object`, class expressions including `class extends`, `extends`, `super(...)` and `super.method(...)`, `new`, `instanceof`; classes can extend `Error` and the other error types, so `class NotFound extends Error` makes errors with your own name, fields and methods that `throw`, `catch`, `instanceof Error` and `String()` treat like built-in ones |
| Text | template literals with `${...}`, tagged templates (the tag gets the cooked strings, their `raw` text and the values), `\n \t \r \b \f \v \0 \x41 A \u{1F600}` escapes, old octal escapes like `\101`, any other escaped character as itself and a backslash at the end of a line to continue it; a UTF-8 byte order mark at the start of a file is skipped |
| Built-ins | `globalThis`, `console.log`, `String`, `Number`, `Boolean`, `parseInt`, `parseFloat`, `isNaN`, `isFinite`, `Error` and `TypeError`, `RangeError`, `ReferenceError`, `SyntaxError`, `EvalError`, `AggregateError`, `Promise`, `queueMicrotask` |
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

A promise that is rejected and still has no handler once every job has run fails the script the way Node does, with the place the error was thrown:

```
edit.js:3:3: Uncaught (in promise) TypeError: lost value
```

Handling it later in the same run, for example in a `then` added by another job, is fine. `await` and `for await` outside an `async` function are syntax errors.

## Not yet

These are part of the plan and not done:

- `WeakMap`, typed arrays, `BigInt`, `Intl` and locale-aware formatting
- the rest of AE's object model: footage and folder items, effects (`property("Effects")`), masks, text documents, markers and render queue