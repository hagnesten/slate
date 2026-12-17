#include "script/py_modules/py_toolkit/py_toolkit.h"

const char* const script::py_types_source = R"py(
def __load_types():
    class SimpleNamespace:
        def __init__(self, mapping=(), /, **kwargs):
            for key, value in dict(mapping).items():
                setattr(self, key, value)
            for key, value in kwargs.items():
                setattr(self, key, value)
        def __repr__(self):
            name = "namespace" if type(self) is SimpleNamespace else type(self).__name__
            return name + "(" + ", ".join("%s=%r" % (key, value) for key, value in vars(self).items()) + ")"
        def __eq__(self, other):
            if not isinstance(other, SimpleNamespace):
                return NotImplemented
            return vars(self) == vars(other)
        def __replace__(self, **changes):
            made = type(self)(**vars(self))
            for key, value in changes.items():
                setattr(made, key, value)
            return made
    class MappingProxyType:
        def __init__(self, mapping):
            if not hasattr(mapping, "keys") or not hasattr(mapping, "__getitem__"):
                raise TypeError("mappingproxy() argument must be a mapping, not %s" % type(mapping).__name__)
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
            return self._mapping.copy()
        def __or__(self, other):
            return dict(self._mapping) | dict(other)
        def __eq__(self, other):
            return self._mapping == other
        def __repr__(self):
            return "mappingproxy(%r)" % (self._mapping,)
    def _function():
        pass
    def _generator():
        yield 1
    class _Probe:
        def method(self):
            pass
    def new_class(name, bases=(), kwds=None, exec_body=None):
        namespace = {}
        if exec_body is not None:
            exec_body(namespace)
        meta = (kwds or {}).get("metaclass", type)
        return meta(name, tuple(bases), namespace)
    def resolve_bases(bases):
        made = []
        for base in bases:
            if not isinstance(base, type) and hasattr(base, "__mro_entries__"):
                made.extend(base.__mro_entries__(tuple(bases)))
            else:
                made.append(base)
        return tuple(made)
    def coroutine(function):
        return function
    return __pymodule__("types", SimpleNamespace=SimpleNamespace, MappingProxyType=MappingProxyType, FunctionType=type(_function), LambdaType=type(_function), BuiltinFunctionType=type(len), BuiltinMethodType=type(len), MethodType=type(_Probe().method), GeneratorType=type(_generator()), NoneType=type(None), EllipsisType=type(...), NotImplementedType=type(NotImplemented), GenericAlias=__GenericAlias, UnionType=__UnionType, new_class=new_class, resolve_bases=resolve_bases, coroutine=coroutine, DynamicClassAttribute=property)

__module_types = __load_types()
)py";

const char* const script::py_numbers_source = R"py(
def __load_numbers():
    ABCMeta = __module_abc.ABCMeta
    class Number(metaclass=ABCMeta):
        __hash__ = None
    class Complex(Number):
        pass
    class Real(Complex):
        pass
    class Rational(Real):
        pass
    class Integral(Rational):
        pass
    for kind in (int, bool):
        Integral.register(kind)
    Real.register(float)
    for kind in (Number, Complex, Real, Rational, Integral):
        kind.__module__ = "numbers"
    return __pymodule__("numbers", Number=Number, Complex=Complex, Real=Real, Rational=Rational, Integral=Integral)

__module_numbers = __load_numbers()
)py";

const char* const script::py_keyword_source = R"py(
def __load_keyword():
    kwlist = ["False", "None", "True", "and", "as", "assert", "async", "await", "break", "class", "continue", "def", "del", "elif", "else", "except", "finally", "for", "from", "global", "if", "import", "in", "is", "lambda", "nonlocal", "not", "or", "pass", "raise", "return", "try", "while", "with", "yield"]
    softkwlist = ["_", "case", "match", "type"]
    hard = frozenset(kwlist)
    soft = frozenset(softkwlist)
    def iskeyword(word):
        return word in hard
    def issoftkeyword(word):
        return word in soft
    return __pymodule__("keyword", kwlist=kwlist, softkwlist=softkwlist, iskeyword=iskeyword, issoftkeyword=issoftkeyword)

__module_keyword = __load_keyword()
)py";

const char* const script::py_fnmatch_source = R"py(
def __load_fnmatch():
    re = __module_re
    os = __module_os
    _star = object()
    def _translate(pattern, star, question_mark):
        made = []
        star_indices = []
        at = 0
        size = len(pattern)
        while at < size:
            letter = pattern[at]
            at += 1
            if letter == "*":
                star_indices.append(len(made))
                made.append(star)
                while at < size and pattern[at] == "*":
                    at += 1
            elif letter == "?":
                made.append(question_mark)
            elif letter == "[":
                end = at
                if end < size and pattern[end] == "!":
                    end += 1
                if end < size and pattern[end] == "]":
                    end += 1
                while end < size and pattern[end] != "]":
                    end += 1
                if end >= size:
                    made.append("\\[")
                    continue
                inside = pattern[at:end]
                if "-" not in inside:
                    inside = inside.replace("\\", "\\\\")
                else:
                    chunks = []
                    look = at + 2 if pattern[at] == "!" else at + 1
                    start = at
                    while True:
                        look = pattern.find("-", look, end)
                        if look < 0:
                            break
                        chunks.append(pattern[start:look])
                        start = look + 1
                        look = look + 3
                    chunk = pattern[start:end]
                    if chunk:
                        chunks.append(chunk)
                    else:
                        chunks[-1] += "-"
                    for index in range(len(chunks) - 1, 0, -1):
                        if chunks[index - 1][-1] > chunks[index][0]:
                            chunks[index - 1] = chunks[index - 1][:-1] + chunks[index][1:]
                            del chunks[index]
                    inside = "-".join(each.replace("\\", "\\\\").replace("-", "\\-") for each in chunks)
                inside = re.sub(r"([&~|])", r"\\\1", inside)
                at = end + 1
                if not inside:
                    made.append("(?!)")
                elif inside == "!":
                    made.append(".")
                else:
                    if inside[0] == "!":
                        inside = "^" + inside[1:]
                    elif inside[0] in ("^", "["):
                        inside = "\\" + inside
                    made.append("[" + inside + "]")
            else:
                made.append(re.escape(letter))
        return made, star_indices
    def translate(pattern):
        parts = _translate(pattern, _star, ".")[0]
        result = []
        at = 0
        size = len(parts)
        while at < size and parts[at] is not _star:
            result.append(parts[at])
            at += 1
        while at < size:
            at += 1
            if at == size:
                result.append(".*")
                break
            fixed = []
            while at < size and parts[at] is not _star:
                fixed.append(parts[at])
                at += 1
            fixed = "".join(fixed)
            if at == size:
                result.append(".*")
                result.append(fixed)
            else:
                result.append("(?>.*?" + fixed + ")")
        return "(?s:" + "".join(result) + ")\\z"
    def fnmatchcase(name, pattern):
        return re.match(translate(pattern), name) is not None
    def fnmatch(name, pattern):
        return fnmatchcase(os.path.normcase(name), os.path.normcase(pattern))
    def filter(names, pattern):
        compiled = re.compile(translate(os.path.normcase(pattern)))
        return [name for name in names if compiled.match(os.path.normcase(name))]
    def filterfalse(names, pattern):
        compiled = re.compile(translate(os.path.normcase(pattern)))
        return [name for name in names if not compiled.match(os.path.normcase(name))]
    return __pymodule__("fnmatch", fnmatch=fnmatch, fnmatchcase=fnmatchcase, filter=filter, filterfalse=filterfalse, translate=translate, _translate=_translate)

__module_fnmatch = __load_fnmatch()
)py";

const char* const script::py_shlex_source = R"py(
def __load_shlex():
    re = __module_re
    _unsafe = re.compile(r"[^\w@%+=:,./-]", re.ASCII)
    def split(s, comments=False, posix=True):
        if s is None:
            raise ValueError("s argument must not be None")
        words = []
        current = []
        started = False
        at = 0
        size = len(s)
        while at < size:
            letter = s[at]
            if letter in " \t\r\n":
                if started:
                    words.append("".join(current))
                    current = []
                    started = False
                at += 1
            elif letter == "#" and comments and not started:
                while at < size and s[at] != "\n":
                    at += 1
            elif letter == "\\" and posix:
                if at + 1 >= size:
                    raise ValueError("No escaped character")
                current.append(s[at + 1])
                started = True
                at += 2
            elif letter in "'\"":
                quote = letter
                at += 1
                started = True
                while True:
                    if at >= size:
                        raise ValueError("No closing quotation")
                    piece = s[at]
                    if piece == quote:
                        at += 1
                        break
                    if quote == '"' and piece == "\\" and posix and at + 1 < size and s[at + 1] in "\\\"$`\n":
                        current.append(s[at + 1])
                        at += 2
                        continue
                    current.append(piece)
                    at += 1
                if not posix:
                    current.insert(0, quote)
                    current.append(quote)
            else:
                current.append(letter)
                started = True
                at += 1
        if started:
            words.append("".join(current))
        return words
    def quote(s):
        if not s:
            return "''"
        if _unsafe.search(s) is None:
            return s
        return "'" + s.replace("'", "'\"'\"'") + "'"
    def join(split_command):
        return " ".join(quote(each) for each in split_command)
    class shlex:
        def __init__(self, instream=None, infile=None, posix=False, punctuation_chars=False):
            self.instream = instream if isinstance(instream, str) or instream is None else instream.read()
            self.posix = posix
            self.commenters = "#"
            self.whitespace_split = False
            self._tokens = None
        def _load(self):
            if self._tokens is None:
                self._tokens = split(self.instream or "", "#" in self.commenters, self.posix)
        def get_token(self):
            self._load()
            if not self._tokens:
                return "" if self.posix is False else None
            return self._tokens.pop(0)
        def push_token(self, token):
            self._load()
            self._tokens.insert(0, token)
        def __iter__(self):
            self._load()
            return iter(list(self._tokens))
    return __pymodule__("shlex", split=split, quote=quote, join=join, shlex=shlex)

__module_shlex = __load_shlex()
)py";

const char* const script::py_fractions_source = R"py(
def __load_fractions():
    import math
    numbers = __module_numbers
    _modulus = 2305843009213693951
    _infinite = 314159
    def _power_mod(base, exponent, modulus):
        result = 1
        base = base % modulus
        while exponent:
            if exponent & 1:
                result = result * base % modulus
            base = base * base % modulus
            exponent >>= 1
        return result
    def _parse(text):
        given = text
        text = text.strip().replace("_", "")
        if not text:
            raise ValueError("Invalid literal for Fraction: %r" % given)
        if "/" in text:
            top, bottom = text.split("/", 1)
            try:
                return int(top.strip()), int(bottom.strip())
            except ValueError:
                raise ValueError("Invalid literal for Fraction: %r" % given) from None
        sign = -1 if text[0] == "-" else 1
        if text[0] in "+-":
            text = text[1:]
        exponent = 0
        lowered = text.lower()
        if "e" in lowered:
            at = lowered.index("e")
            try:
                exponent = int(text[at + 1:])
            except ValueError:
                raise ValueError("Invalid literal for Fraction: %r" % given) from None
            text = text[:at]
        whole, dot, part = text.partition(".")
        digits = whole + part
        if not digits or not digits.isdigit() or not (whole + part).isascii():
            raise ValueError("Invalid literal for Fraction: %r" % given)
        top = int(digits)
        bottom = 10 ** len(part)
        if exponent >= 0:
            top *= 10 ** exponent
        else:
            bottom *= 10 ** -exponent
        return sign * top, bottom
    class Fraction(numbers.Rational):
        def __new__(cls, numerator=0, denominator=None):
            self = object.__new__(cls)
            if denominator is None:
                if isinstance(numerator, int):
                    top, bottom = int(numerator), 1
                elif isinstance(numerator, Fraction):
                    top, bottom = numerator._numerator, numerator._denominator
                elif isinstance(numerator, float):
                    top, bottom = numerator.as_integer_ratio()
                elif isinstance(numerator, str):
                    top, bottom = _parse(numerator)
                elif hasattr(numerator, "as_integer_ratio"):
                    top, bottom = numerator.as_integer_ratio()
                else:
                    raise TypeError("argument should be a string or a Rational instance")
            elif isinstance(numerator, int) and isinstance(denominator, int):
                top, bottom = int(numerator), int(denominator)
            elif isinstance(numerator, (int, Fraction)) and isinstance(denominator, (int, Fraction)):
                first = Fraction(numerator)
                second = Fraction(denominator)
                top, bottom = first._numerator * second._denominator, second._numerator * first._denominator
            else:
                raise TypeError("both arguments should be Rational instances")
            if bottom == 0:
                raise ZeroDivisionError("Fraction(%s, 0)" % top)
            common = math.gcd(top, bottom)
            if bottom < 0:
                common = -common
            self._numerator = top // common
            self._denominator = bottom // common
            return self
        @classmethod
        def from_float(cls, number):
            if isinstance(number, int):
                return cls(number)
            if not isinstance(number, float):
                raise TypeError("%s.from_float() only takes floats, not %r (%s)" % (cls.__name__, number, type(number).__name__))
            return cls(*number.as_integer_ratio())
        @property
        def numerator(self):
            return self._numerator
        @property
        def denominator(self):
            return self._denominator
        def as_integer_ratio(self):
            return (self._numerator, self._denominator)
        def is_integer(self):
            return self._denominator == 1
        def limit_denominator(self, max_denominator=1000000):
            if max_denominator < 1:
                raise ValueError("max_denominator should be at least 1")
            if self._denominator <= max_denominator:
                return Fraction(self)
            p0, q0, p1, q1 = 0, 1, 1, 0
            top, bottom = self._numerator, self._denominator
            while True:
                step = top // bottom
                q2 = q0 + step * q1
                if q2 > max_denominator:
                    break
                p0, q0, p1, q1 = p1, q1, p0 + step * p1, q2
                top, bottom = bottom, top - step * bottom
            k = (max_denominator - q0) // q1
            if 2 * bottom * (q0 + k * q1) <= self._denominator:
                return Fraction(p1, q1)
            return Fraction(p0 + k * p1, q0 + k * q1)
        def __repr__(self):
            return "%s(%d, %d)" % (type(self).__name__, self._numerator, self._denominator)
        def __str__(self):
            if self._denominator == 1:
                return str(self._numerator)
            return "%d/%d" % (self._numerator, self._denominator)
        def __format__(self, spec):
            if not spec:
                return str(self)
            return format(float(self), spec)
        def _pair(self, other):
            if isinstance(other, Fraction):
                return other
            if isinstance(other, int):
                return Fraction(other)
            return None
        def __add__(self, other):
            given = self._pair(other)
            if given is not None:
                return Fraction(self._numerator * given._denominator + given._numerator * self._denominator, self._denominator * given._denominator)
            if isinstance(other, float):
                return float(self) + other
            return NotImplemented
        def __radd__(self, other):
            given = self._pair(other)
            if given is not None:
                return given + self
            if isinstance(other, float):
                return other + float(self)
            return NotImplemented
        def __sub__(self, other):
            given = self._pair(other)
            if given is not None:
                return Fraction(self._numerator * given._denominator - given._numerator * self._denominator, self._denominator * given._denominator)
            if isinstance(other, float):
                return float(self) - other
            return NotImplemented
        def __rsub__(self, other):
            given = self._pair(other)
            if given is not None:
                return given - self
            if isinstance(other, float):
                return other - float(self)
            return NotImplemented
        def __mul__(self, other):
            given = self._pair(other)
            if given is not None:
                return Fraction(self._numerator * given._numerator, self._denominator * given._denominator)
            if isinstance(other, float):
                return float(self) * other
            return NotImplemented
        def __rmul__(self, other):
            given = self._pair(other)
            if given is not None:
                return given * self
            if isinstance(other, float):
                return other * float(self)
            return NotImplemented
        def __truediv__(self, other):
            given = self._pair(other)
            if given is not None:
                return Fraction(self._numerator * given._denominator, self._denominator * given._numerator)
            if isinstance(other, float):
                return float(self) / other
            return NotImplemented
        def __rtruediv__(self, other):
            given = self._pair(other)
            if given is not None:
                return given / self
            if isinstance(other, float):
                return other / float(self)
            return NotImplemented
        def __floordiv__(self, other):
            given = self._pair(other)
            if given is not None:
                return (self._numerator * given._denominator) // (self._denominator * given._numerator)
            if isinstance(other, float):
                return float(self) // other
            return NotImplemented
        def __rfloordiv__(self, other):
            given = self._pair(other)
            if given is not None:
                return given // self
            if isinstance(other, float):
                return other // float(self)
            return NotImplemented
        def __mod__(self, other):
            given = self._pair(other)
            if given is not None:
                return Fraction((self._numerator * given._denominator) % (given._numerator * self._denominator), self._denominator * given._denominator)
            if isinstance(other, float):
                return float(self) % other
            return NotImplemented
        def __rmod__(self, other):
            given = self._pair(other)
            if given is not None:
                return given % self
            if isinstance(other, float):
                return other % float(self)
            return NotImplemented
        def __divmod__(self, other):
            return (self // other, self % other)
        def __rdivmod__(self, other):
            return (other // self, other % self)
        def __pow__(self, other):
            if isinstance(other, int) or (isinstance(other, Fraction) and other._denominator == 1):
                power = int(other) if isinstance(other, int) else other._numerator
                if power >= 0:
                    return Fraction(self._numerator ** power, self._denominator ** power)
                if self._numerator == 0:
                    raise ZeroDivisionError("Fraction(%s, 0)" % (self._denominator ** -power))
                return Fraction(self._denominator ** -power, self._numerator ** -power)
            return float(self) ** (float(other) if isinstance(other, Fraction) else other)
        def __rpow__(self, other):
            if self._denominator == 1 and self._numerator >= 0:
                return other ** self._numerator
            if isinstance(other, int):
                return Fraction(other) ** self
            return other ** float(self)
        def __pos__(self):
            return Fraction(self._numerator, self._denominator)
        def __neg__(self):
            return Fraction(-self._numerator, self._denominator)
        def __abs__(self):
            return Fraction(abs(self._numerator), self._denominator)
        def __int__(self):
            if self._numerator < 0:
                return -(-self._numerator // self._denominator)
            return self._numerator // self._denominator
        def __trunc__(self):
            return self.__int__()
        def __floor__(self):
            return self._numerator // self._denominator
        def __ceil__(self):
            return -(-self._numerator // self._denominator)
        def __round__(self, ndigits=None):
            if ndigits is None:
                floor, remainder = divmod(self._numerator, self._denominator)
                if remainder * 2 < self._denominator:
                    return floor
                if remainder * 2 > self._denominator:
                    return floor + 1
                return floor if floor % 2 == 0 else floor + 1
            shift = 10 ** abs(ndigits)
            if ndigits > 0:
                return Fraction(round(self * shift), shift)
            return Fraction(round(self / shift) * shift)
        def __float__(self):
            return self._numerator / self._denominator
        def __bool__(self):
            return self._numerator != 0
        def __hash__(self):
            inverse = _power_mod(self._denominator, _modulus - 2, _modulus)
            if not inverse:
                hashed = _infinite
            else:
                hashed = hash(hash(abs(self._numerator)) * inverse)
            result = hashed if self._numerator >= 0 else -hashed
            return -2 if result == -1 else result
        def _compare(self, other, test):
            given = self._pair(other)
            if given is not None:
                return test(self._numerator * given._denominator, given._numerator * self._denominator)
            if isinstance(other, float):
                if other != other or other in (float("inf"), float("-inf")):
                    return test(0.0, other - float(self)) if False else test(float(self), other)
                return self._compare(Fraction.from_float(other), test)
            return NotImplemented
        def __eq__(self, other):
            return self._compare(other, lambda a, b: a == b)
        def __lt__(self, other):
            return self._compare(other, lambda a, b: a < b)
        def __le__(self, other):
            return self._compare(other, lambda a, b: a <= b)
        def __gt__(self, other):
            return self._compare(other, lambda a, b: a > b)
        def __ge__(self, other):
            return self._compare(other, lambda a, b: a >= b)
        def __copy__(self):
            return self
        def __deepcopy__(self, memo):
            return self
    Fraction.__module__ = "fractions"
    return __pymodule__("fractions", Fraction=Fraction)

__module_fractions = __load_fractions()
)py";

const char* const script::py_uuid_source = R"py(
def __load_uuid():
    hashlib = __module_hashlib
    os = __module_os
    time = __module_time
    _whole = int
    _raw = bytes
    RESERVED_NCS = "reserved for NCS compatibility"
    RFC_4122 = "specified in RFC 4122"
    RESERVED_MICROSOFT = "reserved for Microsoft compatibility"
    RESERVED_FUTURE = "reserved for future definition"
    class SafeUUID:
        safe = 0
        unsafe = -1
        unknown = None
    class UUID:
        def __init__(self, hex=None, bytes=None, bytes_le=None, fields=None, int=None, version=None, *, is_safe=SafeUUID.unknown):
            if [hex, bytes, bytes_le, fields, int].count(None) != 4:
                raise TypeError("one of the hex, bytes, bytes_le, fields, or int arguments must be given")
            if hex is not None:
                hex = hex.replace("urn:", "").replace("uuid:", "").strip("{}").replace("-", "")
                if len(hex) != 32:
                    raise ValueError("badly formed hexadecimal UUID string")
                int = _whole(hex, 16)
            if bytes_le is not None:
                if len(bytes_le) != 16:
                    raise ValueError("bytes_le is not a 16-char string")
                bytes = bytes_le[3::-1] + bytes_le[5:3:-1] + bytes_le[7:5:-1] + bytes_le[8:]
            if bytes is not None:
                if len(bytes) != 16:
                    raise ValueError("bytes is not a 16-char string")
                int = _whole.from_bytes(bytes, "big")
            if fields is not None:
                if len(fields) != 6:
                    raise ValueError("fields is not a 6-tuple")
                low, mid, high, seq_high, seq_low, node = fields
                int = (low << 96) | (mid << 80) | (high << 64) | (((seq_high << 8) | seq_low) << 48) | node
            if not 0 <= int < (1 << 128):
                raise ValueError("int is out of range (need a 128-bit value)")
            if version is not None:
                if not 1 <= version <= 8:
                    raise ValueError("illegal version number")
                int = int & ~(0xC000 << 48)
                int = int | (0x8000 << 48)
                int = int & ~(0xF000 << 64)
                int = int | (version << 76)
            object.__setattr__(self, "int", int)
            object.__setattr__(self, "is_safe", is_safe)
        def __setattr__(self, name, value):
            raise TypeError("UUID objects are immutable")
        def __str__(self):
            text = self.hex
            return "%s-%s-%s-%s-%s" % (text[:8], text[8:12], text[12:16], text[16:20], text[20:])
        def __repr__(self):
            return "%s(%r)" % (type(self).__name__, str(self))
        def __eq__(self, other):
            if isinstance(other, UUID):
                return self.int == other.int
            return NotImplemented
        def __lt__(self, other):
            if isinstance(other, UUID):
                return self.int < other.int
            return NotImplemented
        def __le__(self, other):
            if isinstance(other, UUID):
                return self.int <= other.int
            return NotImplemented
        def __gt__(self, other):
            if isinstance(other, UUID):
                return self.int > other.int
            return NotImplemented
        def __ge__(self, other):
            if isinstance(other, UUID):
                return self.int >= other.int
            return NotImplemented
        def __hash__(self):
            return hash(self.int)
        def __int__(self):
            return self.int
        @property
        def hex(self):
            return "%032x" % self.int
        @property
        def bytes(self):
            return self.int.to_bytes(16, "big")
        @property
        def bytes_le(self):
            raw = self.bytes
            return raw[3::-1] + raw[5:3:-1] + raw[7:5:-1] + raw[8:]
        @property
        def urn(self):
            return "urn:uuid:" + str(self)
        @property
        def variant(self):
            if not self.int & (0x8000 << 48):
                return RESERVED_NCS
            if not self.int & (0x4000 << 48):
                return RFC_4122
            if not self.int & (0x2000 << 48):
                return RESERVED_MICROSOFT
            return RESERVED_FUTURE
        @property
        def version(self):
            if self.variant == RFC_4122:
                return _whole((self.int >> 76) & 0xF)
            return None
        @property
        def time_low(self):
            return self.int >> 96
        @property
        def time_mid(self):
            return (self.int >> 80) & 0xFFFF
        @property
        def time_hi_version(self):
            return (self.int >> 64) & 0xFFFF
        @property
        def clock_seq_hi_variant(self):
            return (self.int >> 56) & 0xFF
        @property
        def clock_seq_low(self):
            return (self.int >> 48) & 0xFF
        @property
        def node(self):
            return self.int & 0xFFFFFFFFFFFF
        @property
        def fields(self):
            return (self.time_low, self.time_mid, self.time_hi_version, self.clock_seq_hi_variant, self.clock_seq_low, self.node)
        @property
        def clock_seq(self):
            return ((self.clock_seq_hi_variant & 0x3F) << 8) | self.clock_seq_low
        @property
        def time(self):
            return ((self.time_hi_version & 0x0FFF) << 48) | (self.time_mid << 32) | self.time_low
    def _named(namespace, name):
        return namespace.bytes + (name if isinstance(name, _raw) else name.encode("utf-8"))
    def uuid3(namespace, name):
        return UUID(bytes=hashlib.md5(_named(namespace, name)).digest()[:16], version=3)
    def uuid5(namespace, name):
        return UUID(bytes=hashlib.sha1(_named(namespace, name)).digest()[:16], version=5)
    def uuid4():
        return UUID(bytes=os.urandom(16), version=4)
    def uuid1(node=None, clock_seq=None):
        stamp = time.time_ns() // 100 + 0x01B21DD213814000
        if clock_seq is None:
            clock_seq = _whole.from_bytes(os.urandom(2), "big") & 0x3FFF
        if node is None:
            node = _whole.from_bytes(os.urandom(6), "big") | 0x010000000000
        return UUID(fields=(stamp & 0xFFFFFFFF, (stamp >> 32) & 0xFFFF, (stamp >> 48) & 0x0FFF, (clock_seq >> 8) & 0x3F, clock_seq & 0xFF, node), version=1)
    def uuid7():
        millis = time.time_ns() // 1000000
        tail = _whole.from_bytes(os.urandom(10), "big")
        return UUID(int=(millis << 80) | (tail & ((1 << 80) - 1)), version=7)
    def uuid8(a=None, b=None, c=None):
        a = _whole.from_bytes(os.urandom(6), "big") if a is None else a
        b = _whole.from_bytes(os.urandom(2), "big") if b is None else b
        c = _whole.from_bytes(os.urandom(8), "big") if c is None else c
        return UUID(int=((a & 0xFFFFFFFFFFFF) << 80) | ((b & 0xFFF) << 64) | (c & 0x3FFFFFFFFFFFFFFF), version=8)
    def getnode():
        return _whole.from_bytes(os.urandom(6), "big") | 0x010000000000
    NAMESPACE_DNS = UUID("6ba7b810-9dad-11d1-80b4-00c04fd430c8")
    NAMESPACE_URL = UUID("6ba7b811-9dad-11d1-80b4-00c04fd430c8")
    NAMESPACE_OID = UUID("6ba7b812-9dad-11d1-80b4-00c04fd430c8")
    NAMESPACE_X500 = UUID("6ba7b814-9dad-11d1-80b4-00c04fd430c8")
    UUID.__module__ = "uuid"
    return __pymodule__("uuid", UUID=UUID, SafeUUID=SafeUUID, uuid1=uuid1, uuid3=uuid3, uuid4=uuid4, uuid5=uuid5, uuid7=uuid7, uuid8=uuid8, getnode=getnode, NAMESPACE_DNS=NAMESPACE_DNS, NAMESPACE_URL=NAMESPACE_URL, NAMESPACE_OID=NAMESPACE_OID, NAMESPACE_X500=NAMESPACE_X500, NIL=UUID(int=0), MAX=UUID(int=(1 << 128) - 1), RESERVED_NCS=RESERVED_NCS, RFC_4122=RFC_4122, RESERVED_MICROSOFT=RESERVED_MICROSOFT, RESERVED_FUTURE=RESERVED_FUTURE)

__module_uuid = __load_uuid()
)py";