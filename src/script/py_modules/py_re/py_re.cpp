#include "script/py_modules/py_re/py_re.h"

const char* const script::py_re_source_text = R"py(
def __load_re():
    _maxsize = 9223372036854775807
    _flag_names = (("ASCII", 256), ("IGNORECASE", 2), ("LOCALE", 4), ("UNICODE", 32), ("MULTILINE", 8), ("DOTALL", 16), ("VERBOSE", 64), ("DEBUG", 128))
    _pattern_names = ((2, "re.IGNORECASE"), (4, "re.LOCALE"), (8, "re.MULTILINE"), (16, "re.DOTALL"), (32, "re.UNICODE"), (64, "re.VERBOSE"), (128, "re.DEBUG"), (256, "re.ASCII"))
    _special = {code: "\\" + chr(code) for code in b"()[]{}?*+-|^$\\.&~# \t\n\r\v\f"}
    _cache = {}
    _templates = {}
    class PatternError(Exception):
        def __init__(self, msg, pattern=None, pos=None):
            self.msg = msg
            self.pattern = pattern
            self.pos = pos
            if pattern is not None and pos is not None:
                msg = "%s at position %d" % (msg, pos)
                newline = "\n" if isinstance(pattern, str) else b"\n"
                self.lineno = pattern.count(newline, 0, pos) + 1
                self.colno = pos - pattern.rfind(newline, 0, pos)
                if newline in pattern:
                    msg = "%s (line %d, column %d)" % (msg, self.lineno, self.colno)
            else:
                self.lineno = None
                self.colno = None
            super().__init__(msg)
    class RegexFlag:
        def __init__(self, value):
            self._value_ = int(value)
        @property
        def value(self):
            return self._value_
        @property
        def name(self):
            if self._value_ == 0:
                return "NOFLAG"
            parts = [name for name, bit in _flag_names if self._value_ & bit]
            return "|".join(parts) if parts else None
        def __repr__(self):
            if self._value_ == 0:
                return "re.NOFLAG"
            parts = ["re." + name for name, bit in _flag_names if self._value_ & bit]
            rest = self._value_ & ~510
            if rest:
                parts.append(hex(rest))
            return "|".join(parts)
        def __str__(self):
            return self.__repr__()
        def __format__(self, spec):
            return format(self._value_, spec)
        def __int__(self):
            return self._value_
        def __index__(self):
            return self._value_
        def __hash__(self):
            return hash(self._value_)
        def __eq__(self, other):
            if isinstance(other, RegexFlag):
                return self._value_ == other._value_
            if isinstance(other, int):
                return self._value_ == other
            return NotImplemented
        def __ne__(self, other):
            same = self.__eq__(other)
            return same if same is NotImplemented else not same
        def __bool__(self):
            return self._value_ != 0
        def __or__(self, other):
            return RegexFlag(self._value_ | int(other))
        def __ror__(self, other):
            return RegexFlag(int(other) | self._value_)
        def __and__(self, other):
            return RegexFlag(self._value_ & int(other))
        def __rand__(self, other):
            return RegexFlag(int(other) & self._value_)
        def __xor__(self, other):
            return RegexFlag(self._value_ ^ int(other))
        def __rxor__(self, other):
            return RegexFlag(int(other) ^ self._value_)
        def __invert__(self):
            return RegexFlag(511 & ~self._value_)
        def __add__(self, other):
            return self._value_ + int(other)
        def __radd__(self, other):
            return int(other) + self._value_
        def __contains__(self, other):
            return (int(other) & self._value_) == int(other)
    class mappingproxy:
        def __init__(self, mapping):
            self._mapping = mapping
        def __getitem__(self, key):
            return self._mapping[key]
        def __iter__(self):
            return iter(self._mapping)
        def __len__(self):
            return len(self._mapping)
        def __contains__(self, key):
            return key in self._mapping
        def get(self, key, default=None):
            return self._mapping.get(key, default)
        def keys(self):
            return self._mapping.keys()
        def values(self):
            return self._mapping.values()
        def items(self):
            return self._mapping.items()
        def copy(self):
            return dict(self._mapping)
        def __eq__(self, other):
            if isinstance(other, mappingproxy):
                other = other._mapping
            return self._mapping == other
        def __repr__(self):
            return "mappingproxy(%r)" % (self._mapping,)
    def _raise(made, pattern):
        if made[1] == 1:
            raise PatternError(made[2], pattern, made[3])
        if made[1] == 2:
            raise OverflowError(made[2])
        if made[1] == 3:
            raise ValueError(made[2])
        raise IndexError(made[2])
    def _template(pattern, repl):
        key = (isinstance(pattern.pattern, bytes), pattern.pattern, pattern.flags, isinstance(repl, bytes), repl)
        found = _templates.get(key)
        if found is None:
            made = __regex__(4, pattern.pattern, pattern.flags, repl)
            if not made[0]:
                if made[1] == 4:
                    raise IndexError(made[2])
                raise PatternError(made[2], repl, made[3])
            found = made[1]
            if len(_templates) >= 512:
                _templates.clear()
            _templates[key] = found
        return found
    class Match:
        def __init__(self, re, string, spans, last, pos, endpos):
            size = len(string)
            self.re = re
            self.string = string
            self._spans = spans
            self.lastindex = last
            self.pos = 0 if pos < 0 else size if pos > size else pos
            self.endpos = 0 if endpos < 0 else size if endpos > size else endpos
        @property
        def lastgroup(self):
            if self.lastindex is None:
                return None
            for name, index in self.re._index.items():
                if index == self.lastindex:
                    return name
            return None
        @property
        def regs(self):
            return tuple((self._spans[i * 2], self._spans[i * 2 + 1]) for i in range(self.re.groups + 1))
        def _group_index(self, group):
            if isinstance(group, str):
                index = self.re._index.get(group)
                if index is None:
                    raise IndexError("no such group")
                return index
            if isinstance(group, int) and 0 <= group <= self.re.groups:
                return int(group)
            raise IndexError("no such group")
        def _value(self, index, default=None):
            start = self._spans[index * 2]
            if start < 0:
                return default
            piece = self.string[start:self._spans[index * 2 + 1]]
            if isinstance(piece, bytearray):
                return bytes(piece)
            return piece
        def group(self, *groups):
            if not groups:
                return self._value(0)
            if len(groups) == 1:
                return self._value(self._group_index(groups[0]))
            return tuple(self._value(self._group_index(each)) for each in groups)
        def __getitem__(self, group):
            return self._value(self._group_index(group))
        def groups(self, default=None):
            return tuple(self._value(i, default) for i in range(1, self.re.groups + 1))
        def groupdict(self, default=None):
            return {name: self._value(index, default) for name, index in self.re._index.items()}
        def start(self, group=0):
            return self._spans[self._group_index(group) * 2]
        def end(self, group=0):
            return self._spans[self._group_index(group) * 2 + 1]
        def span(self, group=0):
            index = self._group_index(group)
            return (self._spans[index * 2], self._spans[index * 2 + 1])
        def expand(self, template):
            return __regex__(5, _template(self.re, template), self.string, self._spans)
        def __repr__(self):
            return "<re.Match object; span=(%d, %d), match=%r>" % (self._spans[0], self._spans[1], self._value(0))
        def __bool__(self):
            return True
        def __copy__(self):
            return self
        def __deepcopy__(self, memo):
            return self
    class Pattern:
        def __init__(self, pattern, flags, groups, index):
            self.pattern = pattern
            self.flags = flags
            self.groups = groups
            self._index = index
        @property
        def groupindex(self):
            if not self._index:
                return {}
            return mappingproxy(self._index)
        def _check(self, string):
            if isinstance(self.pattern, str):
                if isinstance(string, (bytes, bytearray)):
                    raise TypeError("cannot use a string pattern on a bytes-like object")
            elif isinstance(string, str):
                raise TypeError("cannot use a bytes pattern on a string-like object")
        def _run(self, string, pos, endpos, mode):
            self._check(string)
            found = __regex__(1, self.pattern, self.flags, string, pos, endpos, mode)
            if found is None:
                return None
            return Match(self, string, found[0], found[1], pos, endpos)
        def search(self, string, pos=0, endpos=_maxsize):
            return self._run(string, pos, endpos, 0)
        def match(self, string, pos=0, endpos=_maxsize):
            return self._run(string, pos, endpos, 1)
        def fullmatch(self, string, pos=0, endpos=_maxsize):
            return self._run(string, pos, endpos, 2)
        def findall(self, string, pos=0, endpos=_maxsize):
            self._check(string)
            return __regex__(3, self.pattern, self.flags, string, pos, endpos)
        def finditer(self, string, pos=0, endpos=_maxsize):
            self._check(string)
            found = __regex__(2, self.pattern, self.flags, string, pos, endpos, 0)
            return iter([Match(self, string, each[0], each[1], pos, endpos) for each in found])
        def split(self, string, maxsplit=0):
            self._check(string)
            return __regex__(7, self.pattern, self.flags, string, maxsplit)
        def sub(self, repl, string, count=0):
            return self.subn(repl, string, count)[0]
        def subn(self, repl, string, count=0):
            self._check(string)
            if callable(repl):
                found = __regex__(2, self.pattern, self.flags, string, 0, _maxsize, count)
                pieces = []
                last = 0
                for each in found:
                    spans = each[0]
                    pieces.append(string[last:spans[0]])
                    made = repl(Match(self, string, spans, each[1], 0, _maxsize))
                    if made is not None:
                        pieces.append(made)
                    last = spans[1]
                pieces.append(string[last:])
                joiner = "" if isinstance(self.pattern, str) else b""
                return (joiner.join(pieces), len(found))
            return __regex__(6, self.pattern, self.flags, _template(self, repl), string, count)
        def __repr__(self):
            flags = self.flags
            if isinstance(self.pattern, str) and (flags & 292) == 32:
                flags = flags & ~32
            text = repr(self.pattern)[:200]
            if not flags:
                return "re.compile(%s)" % text
            names = []
            for bit, name in _pattern_names:
                if flags & bit:
                    names.append(name)
                    flags = flags & ~bit
            if flags:
                names.append(hex(flags))
            return "re.compile(%s, %s)" % (text, "|".join(names))
        def __eq__(self, other):
            if not isinstance(other, Pattern):
                return NotImplemented
            return self.pattern == other.pattern and self.flags == other.flags and isinstance(self.pattern, bytes) == isinstance(other.pattern, bytes)
        def __hash__(self):
            return hash((self.pattern, self.flags))
        def __copy__(self):
            return self
        def __deepcopy__(self, memo):
            return self
    def _compile(pattern, flags):
        if isinstance(flags, RegexFlag):
            flags = flags._value_
        if isinstance(pattern, Pattern):
            if flags:
                raise ValueError("cannot process flags argument with a compiled pattern")
            return pattern
        if not isinstance(pattern, (str, bytes)):
            raise TypeError("first argument must be string or compiled pattern")
        if not isinstance(flags, int):
            raise TypeError("unsupported operand type(s) for &: '%s' and 'int'" % type(flags).__name__)
        key = (isinstance(pattern, bytes), pattern, flags)
        found = _cache.get(key)
        if found is not None:
            return found
        made = __regex__(0, pattern, flags)
        if not made[0]:
            _raise(made, pattern)
        found = Pattern(pattern, made[3], made[1], dict(made[2]))
        if len(_cache) >= 512:
            _cache.clear()
        _cache[key] = found
        return found
    def compile(pattern, flags=0):
        return _compile(pattern, flags)
    def search(pattern, string, flags=0):
        return _compile(pattern, flags).search(string)
    def match(pattern, string, flags=0):
        return _compile(pattern, flags).match(string)
    def fullmatch(pattern, string, flags=0):
        return _compile(pattern, flags).fullmatch(string)
    def findall(pattern, string, flags=0):
        return _compile(pattern, flags).findall(string)
    def finditer(pattern, string, flags=0):
        return _compile(pattern, flags).finditer(string)
    def split(pattern, string, maxsplit=0, flags=0):
        return _compile(pattern, flags).split(string, maxsplit)
    def sub(pattern, repl, string, count=0, flags=0):
        return _compile(pattern, flags).sub(repl, string, count)
    def subn(pattern, repl, string, count=0, flags=0):
        return _compile(pattern, flags).subn(repl, string, count)
    def escape(pattern):
        if isinstance(pattern, str):
            return pattern.translate(_special)
        return str(pattern, "latin1").translate(_special).encode("latin1")
    def purge():
        _cache.clear()
        _templates.clear()
    A = ASCII = RegexFlag(256)
    I = IGNORECASE = RegexFlag(2)
    L = LOCALE = RegexFlag(4)
    U = UNICODE = RegexFlag(32)
    M = MULTILINE = RegexFlag(8)
    S = DOTALL = RegexFlag(16)
    X = VERBOSE = RegexFlag(64)
    DEBUG = RegexFlag(128)
    NOFLAG = RegexFlag(0)
    return __pymodule__("re", compile=compile, search=search, match=match, fullmatch=fullmatch, findall=findall, finditer=finditer, split=split, sub=sub, subn=subn, escape=escape, purge=purge, error=PatternError, PatternError=PatternError, Pattern=Pattern, Match=Match, RegexFlag=RegexFlag, A=A, ASCII=ASCII, I=I, IGNORECASE=IGNORECASE, L=L, LOCALE=LOCALE, U=U, UNICODE=UNICODE, M=M, MULTILINE=MULTILINE, S=S, DOTALL=DOTALL, X=X, VERBOSE=VERBOSE, DEBUG=DEBUG, NOFLAG=NOFLAG)

__module_re = __load_re()
)py";