# Slate Script

Slate Script (`.ssc`) is a small language with C and JavaScript syntax, made for driving Slate. It has 64-bit ints and doubles, text, lists and maps, functions with closures, and calls any Slate action by name.

```
comp_create(name: "Titles", width: 1920, height: 1080, duration: 6)

fn title(text, y) {
	layer_add_text(text: text, size: 96, color: "#ffffff")
	property_set(property: "position", value: [960, y])
}

let lines = ["One", "Two", "Three"]

for (i in len(lines)) {
	title(lines[i], 300 + i * 200)
}

print("made", len(lines), "titles")
```

## Values

| Type | Written as | Notes |
| --- | --- | --- |
| `int` | `42`, `-7`, `0xff`, `1_000_000` | 64-bit; overflow is an error, never a wrap |
| `float` | `2.5`, `1e-3`, `2.0` | 64-bit double; printed in the shortest form that reads back exactly |
| `text` | `"double"` or `'single'` | escapes `\n`, `\t`, `\r`, `\0`, `\\`, `\"`, `\'`, `\x41`, `é`, `\u{1f600}` |
| `bool` | `true`, `false` | |
| `null` | `null` | |
| `list` | `[1, "two", [3]]` | |
| `map` | `{name: "Card", "two words": 2, [1 + 1]: "key from an expression"}` | keeps keys in the order they were added |
| `function` | `fn (a) { return a }` | functions are values and close over the variables around them |

Lists and maps are shared, not copied: `let b = a` makes `b` the same list as `a`.

`false`, `null`, `0`, `0.0`, `""`, `[]` and `{}` count as false; everything else is true.

## Variables

```
let x = 1        // var and const are accepted too
x += 2
```

Variables declared at the top of a script are global and visible in every function. Variables declared inside a block or function belong to that block. A name that is not a variable or function can be an action or a built-in.

## Operators

From loosest to tightest:

| Operators | Meaning |
| --- | --- |
| `=` `+=` `-=` `*=` `/=` `%=` `**=` `<<=` `>>=` | assignment, to a name, `list[i]`, `map[key]` or `map.name` |
| `c ? a : b` | choice |
| `\|\|` | either; gives the first true value, or the last |
| `&&` | both; gives the first false value, or the last |
| `\|` `^` `&` | bits of ints |
| `==` `!=` | equal by value: `1 == 1.0`, `[1] == [1]` |
| `<` `<=` `>` `>=` | numbers, or texts letter by letter |
| `<<` `>>` | bit shifts |
| `+` `-` | numbers; `+` also joins texts (anything added to text becomes text) and lists |
| `*` `/` `%` | numbers; `text * n` and `list * n` repeat. Two ints give an int: `7 / 2` is `3`, `-7 % 3` is `-1` |
| `-x` `!x` `~x` | negate, not, bit not |
| `**` | power, right to left; `-2 ** 2` is `-4` |
| `a(...)` `a[i]` `a.name` | call, index, member |

Dividing by zero is an error. Negative list and text indexes count from the end.

## Statements

```
if (x > 0) { ... } else if (x < 0) { ... } else { ... }

while (busy) { ... }

for (let i = 0; i < 10; i += 1) { ... }

for (item in list) { ... }    // also: each key of a map, each letter of text, 0 to n - 1 for an int n

switch (kind) {
	case "solid": ...; break
	case "text":
	case "shape": ...           // falls through, as in C
	default: ...
}

break
continue
return value

include "helpers.ssc"         // compiled in place, relative to this file; each file at most once
```

A statement ends at a new line or a `;`. `//` and `/* */` are comments.

## Functions

```
fn area(width, height) { return width * height }

area(4, 5)
area(height: 5, width: 4)     // named arguments
area(4, height: 5)            // positional first, then named
```

Functions declared at the top of a file can be called from anywhere in it, even before the declaration. Missing arguments are `null`. A function may hold on to the variables around it:

```
fn counter() {
	let n = 0
	return { up: fn() { n += 1; return n } }
}
```

## Methods

`x.name(args)` calls a function stored in map `x` under `name` when there is one. Otherwise it calls the built-in `name` with `x` first, so `names.join(", ")` is `join(names, ", ")` and `title.upper()` is `upper(title)`. `list.count` and `text.count` give the length.

## Calling Slate

Every action is a function of the same name that takes named arguments and returns its result as a map:

```
let made = layer_add_solid(name: "Card", color: "#e6c34a", width: 400, height: 200)
print(made.index, made.name)

property_set(layer: "Card", property: "position", value: [960, 540])
```

Lists given where an action wants text become comma-separated values, so `value: [960, 540]` is the same as `value=960,540` in a command script. `slate("layer_add_solid", {name: "Card"})` calls an action named by text. When an action fails, the script stops with the action's own message, for example `layer_add_solid: unknown argument 'colour' for layer_add_solid`.

`project()` returns the whole saved project as maps and lists, the same shape as a `.slate` file: `project().compositions`, each with its `layers` and their `properties` and keyframes, and `project().media`.

## Built-in functions

| Function | Does |
| --- | --- |
| `print(a, b, ...)` | writes the values separated by spaces, then a new line |
| `len(x)` | length of text, a list or a map |
| `type(x)` | `"int"`, `"float"`, `"text"`, `"bool"`, `"null"`, `"list"`, `"map"` or `"function"` |
| `text(x)` `int(x)` `float(x)` `bool(x)` | conversions; `int` cuts toward zero and reads text |
| `range(n)` `range(a, b)` `range(a, b, step)` | a list of ints |
| `push(list, x)` `pop(list)` `insert(list, at, x)` `remove(list, at)` `remove(map, key)` | change a list or map in place |
| `keys(map)` `values(map)` `has(map, key)` `contains(x, item)` | look inside |
| `sort(list)` `reverse(list)` `slice(x, from, to)` | new lists or text; `slice` takes negative places |
| `split(text, sep)` `join(list, sep)` `upper` `lower` `trim` `starts` `ends` `find` `replace(text, find, with)` | text |
| `format("{} of {}", a, b)` | fills each `{}` with the next value |
| `abs` `min` `max` `floor` `ceil` `round(x, places)` `sqrt` `pow` `sin` `cos` `tan` `atan2` `log` `exp` | math in radians; `floor`, `ceil` and `round` of a float give an int |
| `json(x)` `parse_json(text)` | to and from JSON |
| `slate(name, args)` | call an action by name |
| `project()` | the project as maps and lists |
| `error(message)` | stop the script with a message |

## Catching errors

```
try {
	layer_add_footage(footage: "missing.mp4")
} catch (e) {
	print("skipped:", e.message)     // e.type names the kind, such as "IndexError"
} finally {
	print("done")
}

throw "a message"                  // stops the script unless a catch is waiting
```

`catch` without `(e)` catches without naming the error, and `throw` alone inside a `catch` throws the same error again. The step, call-depth and memory limits cannot be caught. A `finally` block runs when the `try` ends normally or with an error; it does not run when `return`, `break` or `continue` leaves the `try`.

## Errors

Errors give the file, line and column, then the calls that led there:

```
edit.ssc:12:9: index 5 is outside the list of 3
  called from place_clips at edit.ssc:30
```

| Limit | Value |
| --- | --- |
| Steps a run may take | 200,000,000 (`--steps`, `run_script steps:`) |
| Nested calls | 400 |
| Memory in use at once | 1 GB (values the script can no longer reach are freed while it runs) |
| Local variables in one function | 250 |
| Nested includes | 16 |