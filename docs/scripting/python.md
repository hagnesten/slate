# Python

Slate runs Python 3 scripts (`.py`) with its own implementation, built into the program; CPython is not used or needed. Scripts reach Slate through `import slate`, where every action is a function that takes keyword arguments and returns a dict.

```python
import slate

slate.comp_create(name="Titles", width=1920, height=1080, duration=6)

def title(text, y):
    slate.layer_add_text(text=text, size=96, color="#ffffff")
    slate.property_set(property="position", value=[960, y])

for i, line in enumerate(["One", "Two", "Three"]):
    title(line, 300 + i * 200)

print(f"made {len(slate.project()['compositions'][0]['layers'])} titles")
```

Run it with `Slate --script titles.py`, or over MCP with `slate_run_script` and `language: "python"` (or a `path` ending in `.py`).

## What works

| Area | Supported |
| --- | --- |
| Values | `int` (any size: past 64 bits it grows like CPython's, with `+ - * // % **`, `divmod`-style signs, shifts, `&`, `\|`, `^` and `~` on negatives, `int(text, base)` for bases 2 to 36 and 0, exact comparisons with floats, and `float(n)` rounded exactly), `float` (read and printed exactly the way CPython does, shortest digits that read back the same), `str`, `bool`, `None`, `list`, `tuple`, `dict`, `set`, `frozenset` |
| Sets | `{1, 2}` literals, set comprehensions, `set(...)` and `frozenset(...)` from any iterable; `in`, `len`, iteration; `\|`, `&`, `-`, `^` and the subset comparisons `<=`, `<`, `>=`, `>`; methods `add`, `remove`, `discard`, `pop`, `clear`, `copy`, `update`, `intersection_update`, `difference_update`, `symmetric_difference_update`, `union`, `intersection`, `difference`, `symmetric_difference` (all taking any iterables), `issubset`, `issuperset`, `isdisjoint`; frozensets work as dict keys and set members, and lists, dicts and sets raise `unhashable type`. Sets keep the order items went in, where CPython uses hash order |
| Operators | `+ - * / // % **`, `== != < <= > >=` chained like `1 < x < 3`, `and or not`, `in`, `not in`, `is`, `is not`, bit operators, `x if c else y` |
| Statements | assignment with unpacking (`a, (b, c) = ...`), augmented assignment, `if/elif/else`, `while`, `for` over lists, tuples, dicts, strings and `range`, `for ... else` and `while ... else` (the `else` runs when the loop ends without `break`), `break`, `continue`, `pass`, `del`, `assert`, `global`, `nonlocal`, `return` |
| Displays | `[*a, *b]`, `(*a, x)` and `{*a, *b}` unpack any iterable into lists, tuples and sets, and `{**a, 'k': 1, **b}` merges dicts, later keys winning |
| Functions | `def` with defaults worked out once when the function is defined, as CPython does (so `def f(x, into=[])` shares one list between calls and `lambda x=i: x` keeps each `i`), keyword arguments, `*args` (a tuple of the extra positional arguments), keyword-only parameters after `*` or `*args`, `**kwargs` (a dict of the extra keyword arguments), nested functions and closures, `lambda`, decorators |
| Calls | `f(*items)` spreads any sequence, generator or string into positional arguments and `f(**options)` spreads a dict into keyword arguments; both mix with plain arguments, as in `f(0, *rest, scale=2, **more)` |
| `with` | `with a as x, b as y:` and the parenthesized form; `__enter__` runs first and its result goes to the `as` name, `__exit__(type, value, traceback)` always runs, also on `return`, `break` and `continue`, and a true result from it swallows the exception |
| Classes | `class` with any number of base classes, searched in CPython's C3 method order (a clash raises `Cannot create a consistent method resolution order (MRO) for bases A, B`, and `super()` moves along that order), class decorators, any statements in a class body (assignments that use earlier names, `if`, `for`, comprehensions) with methods seeing module names rather than the class body's, as in CPython, `__init__`, methods, class attributes, instance attributes, `super().method(...)`, `@staticmethod`, `@classmethod`, `@property` with `@name.setter` and `property(get, set)`, `isinstance`, `issubclass`, `type(x)`, `x.__class__`, `Name.__name__`, `getattr` (with a default), `hasattr`, `setattr`, bound methods kept in variables |
| Special methods | `__str__` and `__repr__` (used by `print`, `str`, `repr`, f-strings and inside lists and dicts), `__eq__`, `__ne__`, `__lt__`, `__le__`, `__gt__`, `__ge__` (so `sorted` works on objects), `__add__`, `__sub__`, `__mul__`, `__truediv__`, `__floordiv__`, `__mod__`, `__pow__` and their reflected forms such as `__radd__`, `__len__`, `__getitem__`, `__setitem__`, `__contains__` for `in`, `__iter__` returning a list or an iterator object with `__next__` (ended by `raise StopIteration`) for `for`, comprehensions, `list()`, `sum`, unpacking and `next(it, default)` |
| Generators | functions with `yield` and `yield from`, used by `for`, `next` (with a default), `list`, `sum`, `sorted`, `enumerate`, unpacking and anything else that walks a sequence; endless generators stopped with `break`; generator methods; `yield` inside `try`, `except` and `finally`; `yield` as a value (`x = yield`, `y = yield x * 2`, `(yield)`), `send` (refusing a value for a generator that has not started, as CPython does), `throw` with an exception class or object, and `close`, which raises `GeneratorExit` inside so `finally` blocks run; `result = yield from inner()` passes sent values through and takes the inner generator's `return` value; generator expressions `(x * x for x in items)` are real generators that run one item at a time, with the first iterable read straight away as in CPython, and closures made inside a generator keep seeing its variables after each `yield` |
| Async | `async def` coroutines, `await` on coroutines, tasks, futures and anything with `__await__`, `async with` (`__aenter__` and `__aexit__`, also on `return`, `break` and errors), `async for` with `else` over anything with `__aiter__` and `__anext__`, async generators (`yield` inside `async def`) with `asend` and `aclose`, async comprehensions (`[x async for x in s]`, set and dict forms, `await` inside comprehensions) and async generator expressions. `asyncio` is Slate's own: `run`, `sleep` (with a result), `gather` (with `return_exceptions`), `wait_for` (raising `TimeoutError`), `create_task`, `ensure_future`, `current_task`, `get_running_loop`, `get_event_loop`, `new_event_loop`, `Future`, `Task` (with `cancel`, `cancelled`, `done`, `result`, names), `Event`, `Lock`, `Semaphore`, `Queue` (with `join` and `task_done`), `CancelledError`, `QueueEmpty`, `QueueFull`; the loop runs callbacks and wakes tasks in CPython's order on a virtual clock, so `sleep(5)` takes no real time and `loop.time()` counts virtual seconds from 0 |
| Exceptions | `try/except/else/finally` (`finally` also runs when `return`, `break` or `continue` leaves the `try`), `except (A, B) as e`, `raise`, bare `raise` to re-raise, the built-in exception classes and their hierarchy (`except LookupError` catches `KeyError` and `IndexError`), your own exception classes based on them (`class ClipMissing(AppError)`) with `args`, extra attributes, `super().__init__(message)`, `__str__`, `raise Name` without a call, and `except` and `isinstance` following the whole chain |
| Expressions | list and dict comprehensions with several `for` and `if` clauses, generator expressions in calls (`sum(x for x in items)`), slices with steps (`items[::-1]`), f-strings with format specs and `!r` |
| Built-ins | `print` (`sep`, `end`), `len`, `range`, `str`, `int`, `float`, `bool`, `list`, `tuple`, `dict`, `abs`, `min`, `max`, `sum`, `sorted` and `list.sort` (`key`, `reverse`, stable), `reversed`, `enumerate`, `zip`, `any`, `all`, `round` (to even), `repr`, `ascii`, `map`, `filter`, `chr`, `ord`, `bin`, `hex`, `oct` (also past 64 bits), `isinstance`, `issubclass`, `callable`, `pow` (with a modulus), `divmod`, `format`, `iter` (also `iter(function, sentinel)`), `next`, `aiter`, `anext`, `object` (sentinels and `isinstance(x, object)`), `hash` (CPython's own numbers for ints, floats and tuples), `id`, `vars`, `dir` (with CPython's names for plain objects), `getattr`, `setattr`, `hasattr`, `delattr`, `globals`, `input` (scripts have no keyboard, so it shows the prompt and raises `EOFError` like CPython with a closed input), `open` for text files (`r`, `w`, `a`, `x`, `+`, `read`, `readline`, `readlines`, iteration, `write`, `writelines`, `seek`, `tell`, `with`); objects with `__call__` can be called |
| Text | `str` is Unicode: `len`, indexes, slices (with steps), `for`, `list(s)`, `ord`, `chr` and every position a method returns count code points, so `len('héllo \U0001F600')` is 7; `\x`, `\u` and `\U` escapes; case changes follow Unicode (`'straße'.upper()` is `'STRASSE'`) and `strip`/`split` treat every Unicode space as whitespace. `printf`-style `%` formatting with `%s %r %a %d %i %u %x %X %o %e %E %f %F %g %G %c %%`, flags `- + space # 0`, widths and precisions (also `*`) and `%(name)s` keys from a dict, raising CPython's errors for too few or too many arguments. Format specs (`format`, f-strings, `str.format`) take any fill character, `#` prefixes, `,` and `_` grouping, and round `f`, `e`, `g` and `%` exactly from the binary value half-to-even the way CPython does (`f'{2.675:.2f}'` is `2.67`, `f'{1e20:.1f}'` shows every digit) |
| `str` methods | `upper`, `lower`, `title`, `capitalize`, `swapcase`, `casefold`, `strip`, `lstrip`, `rstrip`, `split`, `rsplit`, `splitlines`, `partition`, `rpartition`, `join`, `replace`, `startswith`, `endswith` (with start and end), `find`, `rfind`, `index`, `rindex`, `count` (with start and end), `center`, `ljust`, `rjust`, `zfill`, `expandtabs`, `removeprefix`, `removesuffix`, `translate`, `maketrans` (also as `str.maketrans`), `format`, `format_map`, `isdigit`, `isdecimal`, `isnumeric`, `isalpha`, `isalnum`, `isspace`, `isupper`, `islower`, `istitle`, `isidentifier`, `isprintable`, `isascii`; methods can also be called through the type, as in `str.upper('a')` |
| `list` methods | `append`, `extend`, `insert`, `pop`, `remove`, `index`, `count`, `sort`, `reverse`, `clear`, `copy` |
| `dict` methods | `keys`, `values`, `items`, `get`, `update`, `pop`, `setdefault`, `clear`, `copy` |
| More statements | slice assignment and deletion (`x[1:3] = [9]`, `del x[::2]`, with CPython's errors for extended slices of the wrong size), `del obj.attr`, attributes on functions (`f.calls = 3`), `f.__name__`, and methods of built-in values taken as values (`getattr('hi', 'upper')()`) |
| Standard modules | `itertools` (all of it: `count`, `cycle`, `repeat`, `accumulate`, `chain` with `from_iterable`, `compress`, `dropwhile`, `takewhile`, `filterfalse`, `islice`, `starmap`, `tee`, `zip_longest`, `pairwise`, `batched`, `groupby`, `product`, `permutations`, `combinations`, `combinations_with_replacement`), `functools` (`reduce`, `partial`, `wraps`, `update_wrapper`, `lru_cache` with `cache_info` and `cache_clear`, `cache`, `cmp_to_key`, `total_ordering`, `cached_property`), `collections` (`deque` with `maxlen`, `Counter` with arithmetic and `most_common`, `defaultdict`, `OrderedDict`, `namedtuple` with defaults, `_asdict`, `_replace` and `_make`, `ChainMap`), `operator` (every function plus `itemgetter`, `attrgetter`, `methodcaller`), `string` (the constants, `capwords`, `Template`), `bisect` (with `key`), `heapq` (`heappush`, `heappop`, `heapify`, `heapreplace`, `heappushpop`, `nlargest`, `nsmallest`, `merge`), `copy` (`copy`, `deepcopy` with shared and cyclic parts, `__copy__`, `__deepcopy__`), `textwrap` (`wrap`, `fill`, `shorten`, `dedent`, `indent`) and `statistics` (`mean`, `fmean`, `median` and its low and high forms, `mode`, `multimode`, `variance`, `pvariance`, `stdev`, `pstdev`, `geometric_mean`, `harmonic_mean`, `quantiles`), written in Python and compiled with the script (`src/script/py_modules`) |
| Modules | `slate`, `math` (`sqrt`, `floor`, `ceil`, `sin`, `cos`, `tan`, `atan2`, `log`, `exp`, `pow`, `fabs`, `radians`, `degrees`, `hypot`, `isclose`, `pi`, `e`, `tau`, `inf`, `nan`), `json` (`dumps`, `loads`); `import x as y` and `from x import a, b` |

Every Slate action also takes its arguments as one dict, which is how to pass names that are Python keywords: `slate.layer_set({"layer": "Title", "in": 2, "out": 4})`.

Printing follows CPython: `print(0.1 + 0.2)` shows `0.30000000000000004`, `repr("it's")` shows `"it's"`, a one-item tuple prints as `(1,)`, and `json.dumps` escapes non-ASCII text the way CPython's default does.

## Errors

Errors use CPython's exception names and messages, with the file, line and column where they happened and the calls that led there:

```
edit.py:4:5: ValueError: deep
  called from outer at edit.py:2
  called from (script) at edit.py:5
```

A syntax error stops the script before anything runs, for example `edit.py:1:6: SyntaxError: '(' was never closed`.

## Not yet

These are part of the plan and not done:

- objects without `__str__` or `__repr__` print as `<__main__.Name object>`, without CPython's memory address
- powers and shifts that would build an integer of more than 64 million bits stop with `MemoryError`
- other standard library modules