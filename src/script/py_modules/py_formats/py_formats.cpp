#include "script/py_modules/py_formats/py_formats.h"

const char* const script::py_secrets_source = R"py(
def __load_secrets():
    os = __module_os
    random = __module_random
    hmac = __module_hmac
    base64 = __module_base64
    _system = random.SystemRandom()
    DEFAULT_ENTROPY = 32
    def randbelow(exclusive_upper_bound):
        if exclusive_upper_bound <= 0:
            raise ValueError("Upper bound must be positive.")
        return _system.randrange(exclusive_upper_bound)
    def randbits(k):
        return _system.getrandbits(k)
    def choice(seq):
        return _system.choice(seq)
    def token_bytes(nbytes=None):
        if nbytes is None:
            nbytes = DEFAULT_ENTROPY
        return os.urandom(nbytes)
    def token_hex(nbytes=None):
        return token_bytes(nbytes).hex()
    def token_urlsafe(nbytes=None):
        return base64.urlsafe_b64encode(token_bytes(nbytes)).rstrip(b"=").decode("ascii")
    return __pymodule__("secrets", randbelow=randbelow, randbits=randbits, choice=choice, token_bytes=token_bytes, token_hex=token_hex, token_urlsafe=token_urlsafe, compare_digest=hmac.compare_digest, SystemRandom=random.SystemRandom, DEFAULT_ENTROPY=DEFAULT_ENTROPY)

__module_secrets = __load_secrets()
)py";

const char* const script::py_pprint_source = R"py(
def __load_pprint():
    re = __module_re
    io = __module_io
    sys = __module_sys
    collections = __module_collections
    types = __module_types
    class _safe_key:
        def __init__(self, obj):
            self.obj = obj
        def __lt__(self, other):
            try:
                return self.obj < other.obj
            except TypeError:
                return (str(type(self.obj)), id(self.obj)) < (str(type(other.obj)), id(other.obj))
    def _safe_tuple(pair):
        return _safe_key(pair[0]), _safe_key(pair[1])
    def _recursion(object):
        return "<Recursion on %s with id=%s>" % (type(object).__name__, id(object))
    _builtin_scalars = (str, bytes, bytearray, float, bool, type(None))
    def _wrap_bytes_repr(object, width, allowance):
        current = b""
        last = len(object) // 4 * 4
        for at in range(0, len(object), 4):
            part = object[at:at + 4]
            candidate = current + part
            if at == last:
                width -= allowance
            if len(repr(candidate)) > width:
                if current:
                    yield repr(current)
                current = part
            else:
                current = candidate
        if current:
            yield repr(current)
    class PrettyPrinter:
        def __init__(self, indent=1, width=80, depth=None, stream=None, *, compact=False, sort_dicts=True, underscore_numbers=False):
            indent = int(indent)
            width = int(width)
            if indent < 0:
                raise ValueError("indent must be >= 0")
            if depth is not None and depth <= 0:
                raise ValueError("depth must be > 0")
            if not width:
                raise ValueError("width must be != 0")
            self._depth = depth
            self._indent_per_level = indent
            self._width = width
            self._stream = stream if stream is not None else sys.stdout
            self._compact = bool(compact)
            self._sort_dicts = sort_dicts
            self._underscore_numbers = underscore_numbers
            self._readable = True
            self._recursive = False
        def pprint(self, object):
            if self._stream is not None:
                self._format(object, self._stream, 0, 0, {}, 0)
                self._stream.write("\n")
        def pformat(self, object):
            out = io.StringIO()
            self._format(object, out, 0, 0, {}, 0)
            return out.getvalue()
        def isrecursive(self, object):
            return self.format(object, {}, 0, 0)[2]
        def isreadable(self, object):
            text, readable, recursive = self.format(object, {}, 0, 0)
            return readable and not recursive
        def _format(self, object, stream, indent, allowance, context, level):
            objid = id(object)
            if objid in context:
                stream.write(_recursion(object))
                self._recursive = True
                self._readable = False
                return
            rep = self._repr(object, context, level)
            max_width = self._width - indent - allowance
            if len(rep) > max_width:
                handler = _dispatch.get(type(object).__repr__, None)
                if handler is not None:
                    context[objid] = 1
                    handler(self, object, stream, indent, allowance, context, level + 1)
                    del context[objid]
                    return
                if not isinstance(object, type) and hasattr(type(object), "__dataclass_fields__") and getattr(type(object).__repr__, "__dataclass_repr__", False):
                    context[objid] = 1
                    self._pprint_dataclass(object, stream, indent, allowance, context, level + 1)
                    del context[objid]
                    return
            stream.write(rep)
        def _pprint_dataclass(self, object, stream, indent, allowance, context, level):
            name = object.__class__.__name__
            indent += len(name) + 1
            items = [(each.name, getattr(object, each.name)) for each in type(object).__dataclass_fields__.values() if each._kind == "field" and each.repr]
            stream.write(name + "(")
            self._format_namespace_items(items, stream, indent, allowance, context, level)
            stream.write(")")
        def _pprint_dict(self, object, stream, indent, allowance, context, level):
            write = stream.write
            write("{")
            if self._indent_per_level > 1:
                write((self._indent_per_level - 1) * " ")
            if len(object):
                if self._sort_dicts:
                    items = sorted(object.items(), key=_safe_tuple)
                else:
                    items = list(object.items())
                self._format_dict_items(items, stream, indent, allowance + 1, context, level)
            write("}")
        def _pprint_ordered_dict(self, object, stream, indent, allowance, context, level):
            if not len(object):
                stream.write(repr(object))
                return
            name = object.__class__.__name__
            stream.write(name + "(")
            self._format(list(object.items()), stream, indent + len(name) + 1, allowance + 1, context, level)
            stream.write(")")
        def _pprint_list(self, object, stream, indent, allowance, context, level):
            stream.write("[")
            self._format_items(object, stream, indent, allowance + 1, context, level)
            stream.write("]")
        def _pprint_tuple(self, object, stream, indent, allowance, context, level):
            stream.write("(")
            endchar = ",)" if len(object) == 1 else ")"
            self._format_items(object, stream, indent, allowance + len(endchar), context, level)
            stream.write(endchar)
        def _pprint_set(self, object, stream, indent, allowance, context, level):
            if not len(object):
                stream.write(repr(object))
                return
            kind = object.__class__
            if kind is set:
                stream.write("{")
                endchar = "}"
            else:
                stream.write(kind.__name__ + "({")
                endchar = "})"
                indent += len(kind.__name__) + 1
            object = sorted(object, key=_safe_key)
            self._format_items(object, stream, indent, allowance + len(endchar), context, level)
            stream.write(endchar)
        def _pprint_str(self, object, stream, indent, allowance, context, level):
            write = stream.write
            if not len(object):
                write(repr(object))
                return
            chunks = []
            lines = object.splitlines(True)
            if level == 1:
                indent += 1
                allowance += 1
            max_width1 = max_width = self._width - indent
            for at, line in enumerate(lines):
                rep = repr(line)
                if at == len(lines) - 1:
                    max_width1 -= allowance
                if len(rep) <= max_width1:
                    chunks.append(rep)
                else:
                    parts = re.findall(r"\S*\s*", line)
                    parts.pop()
                    max_width2 = max_width
                    current = ""
                    for index, part in enumerate(parts):
                        candidate = current + part
                        if index == len(parts) - 1 and at == len(lines) - 1:
                            max_width2 -= allowance
                        if len(repr(candidate)) > max_width2:
                            if current:
                                chunks.append(repr(current))
                            current = part
                        else:
                            current = candidate
                    if current:
                        chunks.append(repr(current))
            if len(chunks) == 1:
                write(rep)
                return
            if level == 1:
                write("(")
            for at, rep in enumerate(chunks):
                if at > 0:
                    write("\n" + " " * indent)
                write(rep)
            if level == 1:
                write(")")
)py" R"py(
        def _pprint_bytes(self, object, stream, indent, allowance, context, level):
            write = stream.write
            if len(object) <= 4:
                write(repr(object))
                return
            parens = level == 1
            if parens:
                indent += 1
                allowance += 1
                write("(")
            delim = ""
            for rep in _wrap_bytes_repr(object, self._width - indent, allowance):
                write(delim)
                write(rep)
                if not delim:
                    delim = "\n" + " " * indent
            if parens:
                write(")")
        def _pprint_bytearray(self, object, stream, indent, allowance, context, level):
            stream.write("bytearray(")
            self._pprint_bytes(bytes(object), stream, indent + 10, allowance + 1, context, level + 1)
            stream.write(")")
        def _pprint_mappingproxy(self, object, stream, indent, allowance, context, level):
            stream.write("mappingproxy(")
            self._format(object.copy(), stream, indent + 13, allowance + 1, context, level)
            stream.write(")")
        def _pprint_simplenamespace(self, object, stream, indent, allowance, context, level):
            name = "namespace" if type(object) is types.SimpleNamespace else object.__class__.__name__
            indent += len(name) + 1
            stream.write(name + "(")
            self._format_namespace_items(list(vars(object).items()), stream, indent, allowance, context, level)
            stream.write(")")
        def _format_dict_items(self, items, stream, indent, allowance, context, level):
            write = stream.write
            indent += self._indent_per_level
            delimnl = ",\n" + " " * indent
            last_index = len(items) - 1
            for at, (key, ent) in enumerate(items):
                last = at == last_index
                rep = self._repr(key, context, level)
                write(rep)
                write(": ")
                self._format(ent, stream, indent + len(rep) + 2, allowance if last else 1, context, level)
                if not last:
                    write(delimnl)
        def _format_namespace_items(self, items, stream, indent, allowance, context, level):
            write = stream.write
            delimnl = ",\n" + " " * indent
            last_index = len(items) - 1
            for at, (key, ent) in enumerate(items):
                last = at == last_index
                write(key)
                write("=")
                if id(ent) in context:
                    write("...")
                else:
                    self._format(ent, stream, indent + len(key) + 1, allowance if last else 1, context, level)
                if not last:
                    write(delimnl)
        def _format_items(self, items, stream, indent, allowance, context, level):
            write = stream.write
            indent += self._indent_per_level
            if self._indent_per_level > 1:
                write((self._indent_per_level - 1) * " ")
            delimnl = ",\n" + " " * indent
            delim = ""
            width = max_width = self._width - indent + 1
            walker = iter(items)
            try:
                next_ent = next(walker)
            except StopIteration:
                return
            last = False
            while not last:
                ent = next_ent
                try:
                    next_ent = next(walker)
                except StopIteration:
                    last = True
                    max_width -= allowance
                    width -= allowance
                if self._compact:
                    rep = self._repr(ent, context, level)
                    needed = len(rep) + 2
                    if width < needed:
                        width = max_width
                        if delim:
                            delim = delimnl
                    if width >= needed:
                        width -= needed
                        write(delim)
                        delim = ", "
                        write(rep)
                        continue
                write(delim)
                delim = delimnl
                self._format(ent, stream, indent, allowance if last else 1, context, level)
        def _repr(self, object, context, level):
            rep, readable, recursive = self.format(object, dict(context), self._depth, level)
            if not readable:
                self._readable = False
            if recursive:
                self._recursive = True
            return rep
        def format(self, object, context, maxlevels, level):
            return self._safe_repr(object, context, maxlevels, level)
        def _pprint_default_dict(self, object, stream, indent, allowance, context, level):
            if not len(object):
                stream.write(repr(object))
                return
            rdf = self._repr(object.default_factory, context, level)
            name = object.__class__.__name__
            indent += len(name) + 1
            stream.write("%s(%s,\n%s" % (name, rdf, " " * indent))
            self._pprint_dict(object, stream, indent, allowance + 1, context, level)
            stream.write(")")
        def _pprint_counter(self, object, stream, indent, allowance, context, level):
            if not len(object):
                stream.write(repr(object))
                return
            name = object.__class__.__name__
            stream.write(name + "({")
            if self._indent_per_level > 1:
                stream.write((self._indent_per_level - 1) * " ")
            self._format_dict_items(object.most_common(), stream, indent + len(name) + 1, allowance + 2, context, level)
            stream.write("})")
        def _pprint_chain_map(self, object, stream, indent, allowance, context, level):
            if not len(object.maps):
                stream.write(repr(object))
                return
            name = object.__class__.__name__
            stream.write(name + "(")
            indent += len(name) + 1
            for at, each in enumerate(object.maps):
                if at == len(object.maps) - 1:
                    self._format(each, stream, indent, allowance + 1, context, level)
                    stream.write(")")
                else:
                    self._format(each, stream, indent, 1, context, level)
                    stream.write(",\n" + " " * indent)
        def _pprint_deque(self, object, stream, indent, allowance, context, level):
            if not len(object):
                stream.write(repr(object))
                return
            name = object.__class__.__name__
            stream.write(name + "(")
            indent += len(name) + 1
            stream.write("[")
            if object.maxlen is None:
                self._format_items(object, stream, indent, allowance + 2, context, level)
                stream.write("])")
            else:
                self._format_items(object, stream, indent, 2, context, level)
                rml = self._repr(object.maxlen, context, level)
                stream.write("],\n%smaxlen=%s)" % (" " * indent, rml))
        def _safe_repr(self, object, context, maxlevels, level):
            kind = type(object)
            if kind in _builtin_scalars:
                return repr(object), True, False
            shown = getattr(kind, "__repr__", None)
            if issubclass(kind, int) and shown is int.__repr__:
                if self._underscore_numbers:
                    return format(object, "_d"), True, False
                return repr(object), True, False
            if issubclass(kind, dict) and shown is dict.__repr__:
                if not object:
                    return "{}", True, False
                objid = id(object)
                if maxlevels and level >= maxlevels:
                    return "{...}", False, objid in context
                if objid in context:
                    return _recursion(object), False, True
                context[objid] = 1
                readable = True
                recursive = False
                components = []
                level += 1
                if self._sort_dicts:
                    items = sorted(object.items(), key=_safe_tuple)
                else:
                    items = object.items()
                for key, value in items:
                    krepr, kreadable, krecur = self.format(key, context, maxlevels, level)
                    vrepr, vreadable, vrecur = self.format(value, context, maxlevels, level)
                    components.append("%s: %s" % (krepr, vrepr))
                    readable = readable and kreadable and vreadable
                    if krecur or vrecur:
                        recursive = True
                del context[objid]
                return "{%s}" % ", ".join(components), readable, recursive
            if (issubclass(kind, list) and shown is list.__repr__) or (issubclass(kind, tuple) and shown is tuple.__repr__):
                if issubclass(kind, list):
                    if not object:
                        return "[]", True, False
                    pattern = "[%s]"
                elif len(object) == 1:
                    pattern = "(%s,)"
                else:
                    if not object:
                        return "()", True, False
                    pattern = "(%s)"
                objid = id(object)
                if maxlevels and level >= maxlevels:
                    return pattern % "...", False, objid in context
                if objid in context:
                    return _recursion(object), False, True
                context[objid] = 1
                readable = True
                recursive = False
                components = []
                level += 1
                for each in object:
                    orepr, oreadable, orecur = self.format(each, context, maxlevels, level)
                    components.append(orepr)
                    if not oreadable:
                        readable = False
                    if orecur:
                        recursive = True
                del context[objid]
                return pattern % ", ".join(components), readable, recursive
            rep = repr(object)
            return rep, bool(rep and not rep.startswith("<")), False
    _dispatch = {}
    _dispatch[dict.__repr__] = PrettyPrinter._pprint_dict
    _dispatch[list.__repr__] = PrettyPrinter._pprint_list
    _dispatch[tuple.__repr__] = PrettyPrinter._pprint_tuple
    _dispatch[set.__repr__] = PrettyPrinter._pprint_set
    _dispatch[frozenset.__repr__] = PrettyPrinter._pprint_set
    _dispatch[str.__repr__] = PrettyPrinter._pprint_str
    _dispatch[bytes.__repr__] = PrettyPrinter._pprint_bytes
    _dispatch[bytearray.__repr__] = PrettyPrinter._pprint_bytearray
    _dispatch[types.MappingProxyType.__repr__] = PrettyPrinter._pprint_mappingproxy
    _dispatch[types.SimpleNamespace.__repr__] = PrettyPrinter._pprint_simplenamespace
    _dispatch[collections.OrderedDict.__repr__] = PrettyPrinter._pprint_ordered_dict
    _dispatch[collections.defaultdict.__repr__] = PrettyPrinter._pprint_default_dict
    _dispatch[collections.Counter.__repr__] = PrettyPrinter._pprint_counter
    _dispatch[collections.ChainMap.__repr__] = PrettyPrinter._pprint_chain_map
    _dispatch[collections.deque.__repr__] = PrettyPrinter._pprint_deque
    def pprint(object, stream=None, indent=1, width=80, depth=None, *, compact=False, sort_dicts=True, underscore_numbers=False):
        PrettyPrinter(stream=stream, indent=indent, width=width, depth=depth, compact=compact, sort_dicts=sort_dicts, underscore_numbers=underscore_numbers).pprint(object)
    def pformat(object, indent=1, width=80, depth=None, *, compact=False, sort_dicts=True, underscore_numbers=False):
        return PrettyPrinter(indent=indent, width=width, depth=depth, compact=compact, sort_dicts=sort_dicts, underscore_numbers=underscore_numbers).pformat(object)
    def pp(object, *args, sort_dicts=False, **kwargs):
        pprint(object, *args, sort_dicts=sort_dicts, **kwargs)
    def saferepr(object):
        return PrettyPrinter()._safe_repr(object, {}, None, 0)[0]
    def isreadable(object):
        return PrettyPrinter()._safe_repr(object, {}, None, 0)[1]
    def isrecursive(object):
        return PrettyPrinter()._safe_repr(object, {}, None, 0)[2]
    PrettyPrinter.__module__ = "pprint"
    return __pymodule__("pprint", pprint=pprint, pformat=pformat, pp=pp, saferepr=saferepr, isreadable=isreadable, isrecursive=isrecursive, PrettyPrinter=PrettyPrinter)

__module_pprint = __load_pprint()
)py";

const char* const script::py_calendar_source = R"py(
def __load_calendar():
    datetime = __module_datetime
    enum = __module_enum
    class IllegalMonthError(ValueError, IndexError):
        def __init__(self, month):
            self.month = month
        def __str__(self):
            return "bad month number %r; must be 1-12" % self.month
    class IllegalWeekdayError(ValueError):
        def __init__(self, weekday):
            self.weekday = weekday
        def __str__(self):
            return "bad weekday number %r; must be 0 (Monday) to 6 (Sunday)" % self.weekday
    class Month(enum.IntEnum):
        __module__ = "calendar"
        JANUARY = 1
        FEBRUARY = 2
        MARCH = 3
        APRIL = 4
        MAY = 5
        JUNE = 6
        JULY = 7
        AUGUST = 8
        SEPTEMBER = 9
        OCTOBER = 10
        NOVEMBER = 11
        DECEMBER = 12
    class Day(enum.IntEnum):
        __module__ = "calendar"
        MONDAY = 0
        TUESDAY = 1
        WEDNESDAY = 2
        THURSDAY = 3
        FRIDAY = 4
        SATURDAY = 5
        SUNDAY = 6
    Month = enum.global_enum(Month)
    Day = enum.global_enum(Day)
    for kind in (IllegalMonthError, IllegalWeekdayError):
        kind.__module__ = "calendar"
    mdays = [0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]
    _month_names = ["", "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"]
    _day_names = ["Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"]
    class _localized_month:
        def __init__(self, length):
            self._length = length
        def __getitem__(self, at):
            if isinstance(at, slice):
                return [name[:self._length] if self._length else name for name in _month_names[at]]
            name = _month_names[at]
            return name[:self._length] if self._length else name
        def __len__(self):
            return 13
    class _localized_day:
        def __init__(self, length):
            self._length = length
        def __getitem__(self, at):
            if isinstance(at, slice):
                return [name[:self._length] if self._length else name for name in _day_names[at]]
            name = _day_names[at]
            return name[:self._length] if self._length else name
        def __len__(self):
            return 7
    day_name = _localized_day(0)
    day_abbr = _localized_day(3)
    month_name = _localized_month(0)
    month_abbr = _localized_month(3)
    def isleap(year):
        return year % 4 == 0 and (year % 100 != 0 or year % 400 == 0)
    def leapdays(y1, y2):
        y1 -= 1
        y2 -= 1
        return (y2 // 4 - y1 // 4) - (y2 // 100 - y1 // 100) + (y2 // 400 - y1 // 400)
    def weekday(year, month, day):
        if not datetime.MINYEAR <= year <= datetime.MAXYEAR:
            year = 2000 + year % 400
        return Day(datetime.date(year, month, day).weekday())
    def _validate_month(month):
        if not 1 <= month <= 12:
            raise IllegalMonthError(month)
    def monthrange(year, month):
        _validate_month(month)
        return weekday(year, month, 1), mdays[month] + (month == 2 and isleap(year))
    def _monthlen(year, month):
        return mdays[month] + (month == 2 and isleap(year))
    def _prevmonth(year, month):
        if month == 1:
            return year - 1, 12
        return year, month - 1
    def _nextmonth(year, month):
        if month == 12:
            return year + 1, 1
        return year, month + 1
    class Calendar:
        def __init__(self, firstweekday=0):
            self.firstweekday = firstweekday
        def getfirstweekday(self):
            return self._firstweekday % 7
        def setfirstweekday(self, firstweekday):
            self._firstweekday = firstweekday
        firstweekday = property(getfirstweekday, setfirstweekday)
        def iterweekdays(self):
            for at in range(self.firstweekday, self.firstweekday + 7):
                yield at % 7
        def itermonthdates(self, year, month):
            for y, m, d in self.itermonthdays3(year, month):
                yield datetime.date(y, m, d)
        def itermonthdays(self, year, month):
            day1, ndays = monthrange(year, month)
            days_before = (day1 - self.firstweekday) % 7
            for _ in range(days_before):
                yield 0
            yield from range(1, ndays + 1)
            for _ in range((self.firstweekday - day1 - ndays) % 7):
                yield 0
        def itermonthdays2(self, year, month):
            for at, d in enumerate(self.itermonthdays(year, month), self.firstweekday):
                yield d, at % 7
        def itermonthdays3(self, year, month):
            day1, ndays = monthrange(year, month)
            days_before = (day1 - self.firstweekday) % 7
            days_after = (self.firstweekday - day1 - ndays) % 7
            y, m = _prevmonth(year, month)
            end = _monthlen(y, m) + 1
            for d in range(end - days_before, end):
                yield y, m, d
            for d in range(1, ndays + 1):
                yield year, month, d
            y, m = _nextmonth(year, month)
            for d in range(1, days_after + 1):
                yield y, m, d
        def itermonthdays4(self, year, month):
            for at, (y, m, d) in enumerate(self.itermonthdays3(year, month)):
                yield y, m, d, (self.firstweekday + at) % 7
        def monthdatescalendar(self, year, month):
            dates = list(self.itermonthdates(year, month))
            return [dates[at:at + 7] for at in range(0, len(dates), 7)]
        def monthdays2calendar(self, year, month):
            days = list(self.itermonthdays2(year, month))
            return [days[at:at + 7] for at in range(0, len(days), 7)]
        def monthdayscalendar(self, year, month):
            days = list(self.itermonthdays(year, month))
            return [days[at:at + 7] for at in range(0, len(days), 7)]
        def yeardatescalendar(self, year, width=3):
            months = [self.monthdatescalendar(year, m) for m in range(1, 13)]
            return [months[at:at + width] for at in range(0, len(months), width)]
        def yeardays2calendar(self, year, width=3):
            months = [self.monthdays2calendar(year, m) for m in range(1, 13)]
            return [months[at:at + width] for at in range(0, len(months), width)]
        def yeardayscalendar(self, year, width=3):
            months = [self.monthdayscalendar(year, m) for m in range(1, 13)]
            return [months[at:at + width] for at in range(0, len(months), width)]
    def formatstring(cols, colwidth=20, spacing=6):
        spacing *= " "
        return spacing.join(each.center(colwidth) for each in cols)
    class TextCalendar(Calendar):
        def prweek(self, theweek, width):
            print(self.formatweek(theweek, width), end="")
        def formatday(self, day, weekday, width):
            text = "" if day == 0 else "%2i" % day
            return text.center(width)
        def formatweek(self, theweek, width):
            return " ".join(self.formatday(d, wd, width) for (d, wd) in theweek)
        def formatweekday(self, day, width):
            names = day_name if width >= 9 else day_abbr
            return names[day][:width].center(width)
        def formatweekheader(self, width):
            return " ".join(self.formatweekday(at, width) for at in self.iterweekdays())
        def formatmonthname(self, theyear, themonth, width, withyear=True):
            _validate_month(themonth)
            text = month_name[themonth]
            if withyear:
                text = "%s %r" % (text, theyear)
            return text.center(width)
        def prmonth(self, theyear, themonth, w=0, l=0):
            print(self.formatmonth(theyear, themonth, w, l), end="")
        def formatmonth(self, theyear, themonth, w=0, l=0):
            w = max(2, w)
            l = max(1, l)
            text = self.formatmonthname(theyear, themonth, 7 * (w + 1) - 1).rstrip()
            text += "\n" * l
            text += self.formatweekheader(w).rstrip()
            text += "\n" * l
            for week in self.monthdays2calendar(theyear, themonth):
                text += self.formatweek(week, w).rstrip()
                text += "\n" * l
            return text
        def formatyear(self, theyear, w=2, l=1, c=6, m=3):
            w = max(2, w)
            l = max(1, l)
            c = max(2, c)
            colwidth = (w + 1) * 7 - 1
            parts = []
            parts.append(repr(theyear).center(colwidth * m + c * (m - 1)).rstrip())
            parts.append("\n" * l)
            header = self.formatweekheader(w)
            for at, row in enumerate(self.yeardays2calendar(theyear, m)):
                months = range(m * at + 1, min(m * (at + 1) + 1, 13))
                parts.append("\n" * l)
                parts.append(formatstring([self.formatmonthname(theyear, k, colwidth, False) for k in months], colwidth, c).rstrip())
                parts.append("\n" * l)
                parts.append(formatstring([header for k in months], colwidth, c).rstrip())
                parts.append("\n" * l)
                height = max(len(cal) for cal in row)
                for j in range(height):
                    weeks = []
                    for cal in row:
                        if j >= len(cal):
                            weeks.append("")
                        else:
                            weeks.append(self.formatweek(cal[j], w))
                    parts.append(formatstring(weeks, colwidth, c).rstrip())
                    parts.append("\n" * l)
            return "".join(parts)
        def pryear(self, theyear, w=0, l=0, c=6, m=3):
            print(self.formatyear(theyear, w, l, c, m), end="")
    class HTMLCalendar(Calendar):
        cssclasses = ["mon", "tue", "wed", "thu", "fri", "sat", "sun"]
        cssclasses_weekday_head = cssclasses
        cssclass_noday = "noday"
        cssclass_month_head = "month"
        cssclass_month = "month"
        cssclass_year_head = "year"
        cssclass_year = "year"
        def formatday(self, day, weekday):
            if day == 0:
                return '<td class="%s">&nbsp;</td>' % self.cssclass_noday
            return '<td class="%s">%d</td>' % (self.cssclasses[weekday], day)
        def formatweek(self, theweek):
            return "<tr>%s</tr>" % "".join(self.formatday(d, wd) for (d, wd) in theweek)
        def formatweekday(self, day):
            return '<th class="%s">%s</th>' % (self.cssclasses_weekday_head[day], day_abbr[day])
        def formatweekheader(self):
            return "<tr>%s</tr>" % "".join(self.formatweekday(at) for at in self.iterweekdays())
        def formatmonthname(self, theyear, themonth, withyear=True):
            _validate_month(themonth)
            text = "%s %s" % (month_name[themonth], theyear) if withyear else "%s" % month_name[themonth]
            return '<tr><th colspan="7" class="%s">%s</th></tr>' % (self.cssclass_month_head, text)
        def formatmonth(self, theyear, themonth, withyear=True):
            parts = ['<table border="0" cellpadding="0" cellspacing="0" class="%s">' % self.cssclass_month, "\n", self.formatmonthname(theyear, themonth, withyear=withyear), "\n", self.formatweekheader(), "\n"]
            for week in self.monthdays2calendar(theyear, themonth):
                parts.append(self.formatweek(week))
                parts.append("\n")
            parts.append("</table>")
            parts.append("\n")
            return "".join(parts)
        def formatyear(self, theyear, width=3):
            width = max(width, 1)
            parts = ['<table border="0" cellpadding="0" cellspacing="0" class="%s">' % self.cssclass_year, "\n", '<tr><th colspan="%d" class="%s">%s</th></tr>' % (width, self.cssclass_year_head, theyear)]
            for at in range(1, 13, width):
                parts.append("<tr>")
                for m in range(at, min(at + width, 13)):
                    parts.append("<td>")
                    parts.append(self.formatmonth(theyear, m, withyear=False))
                    parts.append("</td>")
                parts.append("</tr>")
            parts.append("</table>")
            return "".join(parts)
    for kind in (Calendar, TextCalendar, HTMLCalendar):
        kind.__module__ = "calendar"
    _text = TextCalendar()
    def setfirstweekday(firstweekday):
        if not 0 <= firstweekday <= 6:
            raise IllegalWeekdayError(firstweekday)
        _text.firstweekday = firstweekday
    def firstweekday():
        return _text.getfirstweekday()
    def format(cols, colwidth=20, spacing=6):
        print(formatstring(cols, colwidth, spacing))
    _epoch_ordinal = datetime.date(1970, 1, 1).toordinal()
    def timegm(moment):
        year, month, day, hour, minute, second = moment[:6]
        days = datetime.date(year, month, 1).toordinal() - _epoch_ordinal + day - 1
        return ((days * 24 + hour) * 60 + minute) * 60 + second
    exports = dict(IllegalMonthError=IllegalMonthError, IllegalWeekdayError=IllegalWeekdayError, error=ValueError, Month=Month, Day=Day, mdays=mdays, day_name=day_name, day_abbr=day_abbr, month_name=month_name, month_abbr=month_abbr, isleap=isleap, leapdays=leapdays, weekday=weekday, monthrange=monthrange, Calendar=Calendar, TextCalendar=TextCalendar, HTMLCalendar=HTMLCalendar, LocaleTextCalendar=TextCalendar, LocaleHTMLCalendar=HTMLCalendar, setfirstweekday=setfirstweekday, firstweekday=firstweekday, monthcalendar=_text.monthdayscalendar, prweek=_text.prweek, week=_text.formatweek, weekheader=_text.formatweekheader, prmonth=_text.prmonth, month=_text.formatmonth, calendar=_text.formatyear, prcal=_text.pryear, format=format, formatstring=formatstring, timegm=timegm, EPOCH=1970)
    for member in Month:
        exports[member.name] = member
    for member in Day:
        exports[member.name] = member
    return __pymodule__("calendar", **exports)

__module_calendar = __load_calendar()
)py";

const char* const script::py_csv_source = R"py(
def __load_csv():
    io = __module_io
    re = __module_re
    QUOTE_MINIMAL = 0
    QUOTE_ALL = 1
    QUOTE_NONNUMERIC = 2
    QUOTE_NONE = 3
    QUOTE_STRINGS = 4
    QUOTE_NOTNULL = 5
    _limit = [131072]
    _dialects = {}
    _eol = object()
    class Error(Exception):
        pass
    Error.__module__ = "_csv"
    def field_size_limit(*args, **kwargs):
        if kwargs:
            raise TypeError("field_size_limit() takes no keyword arguments")
        if len(args) > 1:
            raise TypeError("field_size_limit expected at most 1 argument, got %d" % len(args))
        old = _limit[0]
        if args:
            if not isinstance(args[0], int):
                raise TypeError("limit must be an integer")
            _limit[0] = args[0]
        return old
    def _one_char(name, value, optional):
        if value is None and optional:
            return None
        if not isinstance(value, str):
            raise TypeError('"%s" must be a unicode character%s, not %s' % (name, " or None" if optional else "", type(value).__name__))
        if len(value) != 1:
            raise TypeError('"%s" must be a unicode character%s, not a string of length %d' % (name, " or None" if optional else "", len(value)))
        return value
    class Dialect:
        def __init__(self, dialect=None, **kwargs):
            if isinstance(dialect, str):
                dialect = get_dialect(dialect)
            def pick(name, default):
                if name in kwargs:
                    return kwargs[name]
                if dialect is not None:
                    return getattr(dialect, name, default)
                return default
            for name in kwargs:
                if name not in ("delimiter", "doublequote", "escapechar", "lineterminator", "quotechar", "quoting", "skipinitialspace", "strict"):
                    raise TypeError("this function got an unexpected keyword argument '%s'" % name)
            delimiter = pick("delimiter", ",")
            doublequote = pick("doublequote", True)
            escapechar = pick("escapechar", None)
            lineterminator = pick("lineterminator", "\r\n")
            quotechar = pick("quotechar", '"')
            quoting = pick("quoting", QUOTE_MINIMAL)
            skipinitialspace = pick("skipinitialspace", False)
            strict = pick("strict", False)
            delimiter = _one_char("delimiter", delimiter, False)
            quotechar = _one_char("quotechar", quotechar, True)
            escapechar = _one_char("escapechar", escapechar, True)
            if not isinstance(lineterminator, str):
                raise TypeError('"lineterminator" must be a string, not %s' % type(lineterminator).__name__)
            if not isinstance(quoting, int) or isinstance(quoting, bool):
                raise TypeError('"quoting" must be an integer, not %s' % type(quoting).__name__)
            if quoting not in (QUOTE_MINIMAL, QUOTE_ALL, QUOTE_NONNUMERIC, QUOTE_NONE, QUOTE_STRINGS, QUOTE_NOTNULL):
                raise TypeError('bad "quoting" value')
            if quotechar is None and quoting not in (QUOTE_NONE, QUOTE_MINIMAL):
                raise TypeError("quotechar must be set if quoting enabled")
            if delimiter in ("\r", "\n") or delimiter == " " and skipinitialspace:
                raise ValueError("bad delimiter value")
            if quotechar in ("\r", "\n"):
                raise ValueError("bad quotechar value")
            if escapechar in ("\r", "\n"):
                raise ValueError("bad escapechar value")
            if "\r" in lineterminator or "\n" in lineterminator:
                if lineterminator not in ("\r\n", "\n", "\r"):
                    raise ValueError("bad lineterminator value")
            if delimiter == quotechar:
                raise ValueError("bad delimiter or quotechar value")
            if delimiter == escapechar:
                raise ValueError("bad delimiter or escapechar value")
            if escapechar is not None and escapechar == quotechar:
                raise ValueError("bad escapechar or quotechar value")
            object.__setattr__(self, "delimiter", delimiter)
            object.__setattr__(self, "doublequote", bool(doublequote))
            object.__setattr__(self, "escapechar", escapechar)
            object.__setattr__(self, "lineterminator", lineterminator)
            object.__setattr__(self, "quotechar", quotechar)
            object.__setattr__(self, "quoting", quoting)
            object.__setattr__(self, "skipinitialspace", bool(skipinitialspace))
            object.__setattr__(self, "strict", bool(strict))
        def __setattr__(self, name, value):
            raise AttributeError("attribute '%s' of '_csv.Dialect' objects is not writable" % name)
    _CDialect = Dialect
    _CDialect.__module__ = "_csv"
    def _make_dialect(dialect, kwargs):
        if isinstance(dialect, _CDialect) and not kwargs:
            return dialect
        return _CDialect(dialect, **kwargs)
    def register_dialect(name, dialect=None, **fmtparams):
        if not isinstance(name, str):
            raise TypeError("dialect name must be a string")
        _dialects[name] = _make_dialect(dialect, fmtparams)
    def unregister_dialect(name):
        if name not in _dialects:
            raise Error("unknown dialect")
        del _dialects[name]
    def get_dialect(name):
        if name not in _dialects:
            raise Error("unknown dialect")
        return _dialects[name]
    def list_dialects():
        return list(_dialects)
    def _numeric(value):
        if isinstance(value, (int, float)):
            return True
        kind = type(value)
        return hasattr(kind, "__float__") or hasattr(kind, "__index__") or hasattr(kind, "__int__")
    class _Writer:
        def __init__(self, fileobj, dialect="excel", **kwargs):
            write = getattr(fileobj, "write", None)
            if write is None:
                raise TypeError('argument 1 must have a "write" method')
            self._write = write
            self.dialect = _make_dialect(dialect, kwargs)
        def _field(self, text, quoted, only):
            d = self.dialect
            unquoted = d.quoting == QUOTE_NONE or d.quotechar is None
            made = []
            for letter in text:
                escape = False
                if letter == d.delimiter or letter == d.escapechar or letter == d.quotechar or letter == "\n" or letter == "\r" or letter in d.lineterminator:
                    if unquoted:
                        escape = True
                    else:
                        if letter == d.quotechar:
                            if d.doublequote:
                                made.append(d.quotechar)
                            else:
                                escape = True
                        elif letter == d.escapechar:
                            escape = True
                        if not escape:
                            quoted = True
                    if escape:
                        if d.escapechar is None:
                            raise Error("need to escape, but no escapechar set")
                        made.append(d.escapechar)
                made.append(letter)
            if not text and d.delimiter == " " and d.skipinitialspace:
                if unquoted:
                    raise Error("empty field must be quoted if delimiter is a space and skipinitialspace is true")
                quoted = True
            body = "".join(made)
            if quoted:
                return d.quotechar + body + d.quotechar
            return body
        def writerow(self, row):
            try:
                fields = list(row)
            except TypeError:
                raise Error("iterable expected, not %s" % type(row).__name__) from None
            d = self.dialect
            parts = []
            for field in fields:
                if d.quoting == QUOTE_NONNUMERIC:
                    quoted = not _numeric(field)
                elif d.quoting == QUOTE_ALL:
                    quoted = True
                elif d.quoting == QUOTE_STRINGS:
                    quoted = isinstance(field, str)
                elif d.quoting == QUOTE_NOTNULL:
                    quoted = field is not None
                else:
                    quoted = False
                if field is None:
                    text = ""
                elif isinstance(field, float):
                    text = repr(field)
                else:
                    text = str(field)
                parts.append(self._field(text, quoted, len(fields) == 1))
            line = d.delimiter.join(parts)
            if len(parts) == 1 and line == "":
                if d.quoting == QUOTE_NONE or d.quotechar is None:
                    raise Error("single empty field record must be quoted")
                line = d.quotechar + d.quotechar
            return self._write(line + d.lineterminator)
        def writerows(self, rows):
            for row in rows:
                self.writerow(row)
)py" R"py(
    class _Reader:
        def __init__(self, iterable, dialect="excel", **kwargs):
            self._lines = iter(iterable)
            self.dialect = _make_dialect(dialect, kwargs)
            self.line_num = 0
        def __iter__(self):
            return self
        def _save(self):
            text = "".join(self._field)
            quoting = self.dialect.quoting
            if self._unquoted and not text and quoting in (QUOTE_NOTNULL, QUOTE_STRINGS):
                value = None
            elif self._unquoted and text and quoting in (QUOTE_NONNUMERIC, QUOTE_STRINGS):
                value = float(text)
            else:
                value = text
            self._fields.append(value)
            self._field = []
            self._unquoted = True
        def _add(self, letter):
            if len(self._field) >= _limit[0]:
                raise Error("field larger than field limit (%d)" % _limit[0])
            self._field.append(letter)
        def _step(self, c):
            d = self.dialect
            state = self._state
            line_end = c is _eol
            newline = c == "\n" or c == "\r"
            if state == 0:
                if line_end:
                    return
                if newline:
                    self._state = 7
                    return
                state = self._state = 1
            if state == 1:
                if line_end or newline:
                    self._save()
                    self._state = 0 if line_end else 7
                elif c == d.quotechar and d.quoting != QUOTE_NONE:
                    self._unquoted = False
                    self._state = 4
                elif c == d.escapechar:
                    self._state = 2
                elif c == " " and d.skipinitialspace:
                    pass
                elif c == d.delimiter:
                    self._save()
                else:
                    self._add(c)
                    self._state = 3
            elif state == 2:
                if newline:
                    self._add(c)
                    self._state = 8
                    return
                self._add("\n" if line_end else c)
                self._state = 3
            elif state == 3 or state == 8:
                if state == 8 and line_end:
                    return
                if line_end or newline:
                    self._save()
                    self._state = 0 if line_end else 7
                elif c == d.escapechar:
                    self._state = 2
                elif c == d.delimiter:
                    self._save()
                    self._state = 1
                else:
                    self._add(c)
            elif state == 4:
                if line_end:
                    pass
                elif c == d.escapechar:
                    self._state = 5
                elif c == d.quotechar and d.quoting != QUOTE_NONE:
                    self._state = 6 if d.doublequote else 3
                else:
                    self._add(c)
            elif state == 5:
                self._add("\n" if line_end else c)
                self._state = 4
            elif state == 6:
                if d.quoting != QUOTE_NONE and c == d.quotechar:
                    self._add(c)
                    self._state = 4
                elif c == d.delimiter:
                    self._save()
                    self._state = 1
                elif line_end or newline:
                    self._save()
                    self._state = 0 if line_end else 7
                elif not d.strict:
                    self._add(c)
                    self._state = 3
                else:
                    raise Error("'%s' expected after '%s'" % (d.delimiter, d.quotechar))
            elif state == 7:
                if newline:
                    pass
                elif line_end:
                    self._state = 0
                else:
                    raise Error("new-line character seen in unquoted field - do you need to open the file with newline=''?")
        def __next__(self):
            self._fields = []
            self._field = []
            self._state = 0
            self._unquoted = True
            while True:
                try:
                    line = next(self._lines)
                except StopIteration:
                    if self._field or self._state == 4:
                        if self.dialect.strict:
                            raise Error("unexpected end of data") from None
                        self._save()
                        break
                    raise
                if not isinstance(line, str):
                    raise Error("iterator should return strings, not %s (the file should be opened in text mode)" % type(line).__name__)
                self.line_num += 1
                for c in line:
                    self._step(c)
                self._step(_eol)
                if self._state == 0:
                    break
            return self._fields
    def reader(csvfile, dialect="excel", **fmtparams):
        return _Reader(csvfile, dialect, **fmtparams)
    def writer(csvfile, dialect="excel", **fmtparams):
        return _Writer(csvfile, dialect, **fmtparams)
    class Dialect:
        _name = ""
        _valid = False
        delimiter = None
        quotechar = None
        escapechar = None
        doublequote = None
        skipinitialspace = None
        lineterminator = None
        quoting = None
        strict = None
        def __init__(self):
            if self.__class__ != Dialect:
                self._valid = True
            self._validate()
        def _validate(self):
            try:
                _CDialect(self)
            except TypeError as error:
                raise Error(str(error)) from None
    class excel(Dialect):
        delimiter = ","
        quotechar = '"'
        doublequote = True
        skipinitialspace = False
        lineterminator = "\r\n"
        quoting = QUOTE_MINIMAL
    class excel_tab(excel):
        delimiter = "\t"
    class unix_dialect(Dialect):
        delimiter = ","
        quotechar = '"'
        doublequote = True
        skipinitialspace = False
        lineterminator = "\n"
        quoting = QUOTE_ALL
    for kind in (Dialect, excel, excel_tab, unix_dialect):
        kind.__module__ = "csv"
    register_dialect("excel", excel)
    register_dialect("excel-tab", excel_tab)
    register_dialect("unix", unix_dialect)
    class DictReader:
        def __init__(self, f, fieldnames=None, restkey=None, restval=None, dialect="excel", *args, **kwds):
            if fieldnames is not None and iter(fieldnames) is fieldnames:
                fieldnames = list(fieldnames)
            self._fieldnames = fieldnames
            self.restkey = restkey
            self.restval = restval
            self.reader = reader(f, dialect, *args, **kwds)
            self.dialect = dialect
            self.line_num = 0
        def __iter__(self):
            return self
        @property
        def fieldnames(self):
            if self._fieldnames is None:
                try:
                    self._fieldnames = next(self.reader)
                except StopIteration:
                    pass
            self.line_num = self.reader.line_num
            return self._fieldnames
        @fieldnames.setter
        def fieldnames(self, value):
            self._fieldnames = value
        def __next__(self):
            if self.line_num == 0:
                self.fieldnames
            row = next(self.reader)
            self.line_num = self.reader.line_num
            while row == []:
                row = next(self.reader)
            names = self.fieldnames
            made = dict(zip(names, row))
            if len(names) < len(row):
                made[self.restkey] = row[len(names):]
            elif len(names) > len(row):
                for key in names[len(row):]:
                    made[key] = self.restval
            return made
    class DictWriter:
        def __init__(self, f, fieldnames, restval="", extrasaction="raise", dialect="excel", *args, **kwds):
            if fieldnames is not None and iter(fieldnames) is fieldnames:
                fieldnames = list(fieldnames)
            self.fieldnames = fieldnames
            self.restval = restval
            extrasaction = extrasaction.lower()
            if extrasaction not in ("raise", "ignore"):
                raise ValueError("extrasaction (%s) must be 'raise' or 'ignore'" % extrasaction)
            self.extrasaction = extrasaction
            self.writer = writer(f, dialect, *args, **kwds)
        def writeheader(self):
            return self.writerow(dict(zip(self.fieldnames, self.fieldnames)))
        def _dict_to_list(self, rowdict):
            if self.extrasaction == "raise":
                wrong = [key for key in rowdict if key not in self.fieldnames]
                if wrong:
                    raise ValueError("dict contains fields not in fieldnames: " + ", ".join([repr(key) for key in wrong]))
            return [rowdict.get(key, self.restval) for key in self.fieldnames]
        def writerow(self, rowdict):
            return self.writer.writerow(self._dict_to_list(rowdict))
        def writerows(self, rowdicts):
            return self.writer.writerows([self._dict_to_list(each) for each in rowdicts])
)py" R"py(
    def _complex_text(text):
        body = text.strip()
        if body[:1] == "(" and body[-1:] == ")":
            body = body[1:-1].strip()
        try:
            float(body)
            return
        except ValueError:
            pass
        if body[-1:] in ("j", "J"):
            core = body[:-1]
            if core in ("", "+", "-"):
                return
            try:
                float(core)
                return
            except ValueError:
                pass
            for at in range(len(core) - 1, 0, -1):
                if core[at] in "+-" and core[at - 1] not in "eE":
                    head = core[:at]
                    tail = core[at:]
                    try:
                        float(head)
                        if tail not in ("+", "-"):
                            float(tail)
                        return
                    except ValueError:
                        break
        raise ValueError("complex() arg is a malformed string")
    _number_kind = object()
    class Sniffer:
        def __init__(self):
            self.preferred = [",", "\t", ";", " ", ":"]
        def sniff(self, sample, delimiters=None):
            quotechar, doublequote, delimiter, skipinitialspace = self._guess_quote_and_delimiter(sample, delimiters)
            if not delimiter:
                delimiter, skipinitialspace = self._guess_delimiter(sample, delimiters)
            if not delimiter:
                raise Error("Could not determine delimiter")
            class dialect(Dialect):
                _name = "sniffed"
                lineterminator = "\r\n"
                quoting = QUOTE_MINIMAL
            dialect.doublequote = doublequote
            dialect.delimiter = delimiter
            dialect.quotechar = quotechar or '"'
            dialect.skipinitialspace = skipinitialspace
            return dialect
        def _guess_quote_and_delimiter(self, data, delimiters):
            matches = []
            for pattern in (r"(?P<delim>[^\w\n" + '"' + r"'])(?P<space> ?)(?P<quote>[" + '"' + r"']).*?(?P=quote)(?P=delim)", r"(?:^|\n)(?P<quote>[" + '"' + r"']).*?(?P=quote)(?P<delim>[^\w\n" + '"' + r"'])(?P<space> ?)", r"(?P<delim>[^\w\n" + '"' + r"'])(?P<space> ?)(?P<quote>[" + '"' + r"']).*?(?P=quote)(?:$|\n)", r"(?:^|\n)(?P<quote>[" + '"' + r"']).*?(?P=quote)(?:$|\n)"):
                regexp = re.compile(pattern, re.DOTALL | re.MULTILINE)
                matches = regexp.findall(data)
                if matches:
                    break
            if not matches:
                return ("", False, None, 0)
            quotes = {}
            delims = {}
            spaces = 0
            groupindex = regexp.groupindex
            for match in matches:
                if not isinstance(match, tuple):
                    match = (match,)
                key = match[groupindex["quote"] - 1]
                if key:
                    quotes[key] = quotes.get(key, 0) + 1
                if "delim" not in groupindex:
                    continue
                key = match[groupindex["delim"] - 1]
                if key and (delimiters is None or key in delimiters):
                    delims[key] = delims.get(key, 0) + 1
                if "space" not in groupindex:
                    continue
                if match[groupindex["space"] - 1]:
                    spaces += 1
            quotechar = max(quotes, key=quotes.get)
            if delims:
                delim = max(delims, key=delims.get)
                skipinitialspace = delims[delim] == spaces
                if delim == "\n":
                    delim = ""
            else:
                delim = ""
                skipinitialspace = 0
            dq_regexp = re.compile(r"((%(delim)s)|^)\W*%(quote)s[^%(delim)s\n]*%(quote)s[^%(delim)s\n]*%(quote)s\W*((%(delim)s)|$)" % {"delim": re.escape(delim), "quote": quotechar}, re.MULTILINE)
            doublequote = bool(dq_regexp.search(data))
            return (quotechar, doublequote, delim, skipinitialspace)
        def _guess_delimiter(self, data, delimiters):
            data = [line for line in data.split("\n") if line]
            ascii = [chr(code) for code in range(127)]
            chunk_length = min(10, len(data))
            iteration = 0
            char_frequency = {}
            modes = {}
            delims = {}
            start, end = 0, chunk_length
            while start < len(data):
                iteration += 1
                for line in data[start:end]:
                    for char in ascii:
                        meta = char_frequency.get(char, {})
                        freq = line.count(char)
                        meta[freq] = meta.get(freq, 0) + 1
                        char_frequency[char] = meta
                for char in list(char_frequency.keys()):
                    items = list(char_frequency[char].items())
                    if len(items) == 1 and items[0][0] == 0:
                        continue
                    if len(items) > 1:
                        best = items[0]
                        for item in items[1:]:
                            if item[1] > best[1]:
                                best = item
                        items.remove(best)
                        modes[char] = (best[0], best[1] - sum(item[1] for item in items))
                    else:
                        modes[char] = items[0]
                total = float(min(chunk_length * iteration, len(data)))
                consistency = 1.0
                threshold = 0.9
                while len(delims) == 0 and consistency >= threshold:
                    for key, value in list(modes.items()):
                        if value[0] > 0 and value[1] > 0:
                            if value[1] / total >= consistency and (delimiters is None or key in delimiters):
                                delims[key] = value
                    consistency -= 0.01
                if len(delims) == 1:
                    delim = list(delims.keys())[0]
                    return (delim, data[0].count(delim) == data[0].count("%c " % delim))
                start = end
                end += chunk_length
            if not delims:
                return ("", 0)
            if len(delims) > 1:
                for each in self.preferred:
                    if each in delims:
                        return (each, data[0].count(each) == data[0].count("%c " % each))
            items = sorted([(value, key) for (key, value) in delims.items()])
            delim = items[-1][1]
            return (delim, data[0].count(delim) == data[0].count("%c " % delim))
        def has_header(self, sample):
            rows = reader(io.StringIO(sample), self.sniff(sample))
            header = next(rows)
            columns = len(header)
            column_types = {}
            for at in range(columns):
                column_types[at] = None
            checked = 0
            for row in rows:
                if checked > 20:
                    break
                checked += 1
                if len(row) != columns:
                    continue
                for col in list(column_types.keys()):
                    this_type = _number_kind
                    try:
                        _complex_text(row[col])
                    except (ValueError, OverflowError):
                        this_type = len(row[col])
                    if this_type != column_types[col]:
                        if column_types[col] is None:
                            column_types[col] = this_type
                        else:
                            del column_types[col]
            has_header = 0
            for col, col_type in column_types.items():
                if isinstance(col_type, int):
                    if len(header[col]) != col_type:
                        has_header += 1
                    else:
                        has_header -= 1
                else:
                    try:
                        _complex_text(header[col])
                    except (ValueError, TypeError):
                        has_header += 1
                    else:
                        has_header -= 1
            return has_header > 0
    return __pymodule__("csv", Error=Error, QUOTE_MINIMAL=QUOTE_MINIMAL, QUOTE_ALL=QUOTE_ALL, QUOTE_NONNUMERIC=QUOTE_NONNUMERIC, QUOTE_NONE=QUOTE_NONE, QUOTE_STRINGS=QUOTE_STRINGS, QUOTE_NOTNULL=QUOTE_NOTNULL, Dialect=Dialect, excel=excel, excel_tab=excel_tab, unix_dialect=unix_dialect, reader=reader, writer=writer, register_dialect=register_dialect, unregister_dialect=unregister_dialect, get_dialect=get_dialect, list_dialects=list_dialects, field_size_limit=field_size_limit, DictReader=DictReader, DictWriter=DictWriter, Sniffer=Sniffer, __version__="1.0")

__module_csv = __load_csv()
)py";