#include "script/py_modules/py_operator/py_operator.h"

const char* const script::py_operator_source = R"py(
def __load_operator():
    def add(a, b):
        return a + b
    def sub(a, b):
        return a - b
    def mul(a, b):
        return a * b
    def truediv(a, b):
        return a / b
    def floordiv(a, b):
        return a // b
    def mod(a, b):
        return a % b
    def pow(a, b):
        return a ** b
    def neg(a):
        return -a
    def pos(a):
        return +a
    def abs(a):
        return a if a >= 0 else -a
    def eq(a, b):
        return a == b
    def ne(a, b):
        return a != b
    def lt(a, b):
        return a < b
    def le(a, b):
        return a <= b
    def gt(a, b):
        return a > b
    def ge(a, b):
        return a >= b
    def not_(a):
        return not a
    def truth(a):
        return bool(a)
    def is_(a, b):
        return a is b
    def is_not(a, b):
        return a is not b
    def and_(a, b):
        return a & b
    def or_(a, b):
        return a | b
    def xor(a, b):
        return a ^ b
    def invert(a):
        return ~a
    def lshift(a, b):
        return a << b
    def rshift(a, b):
        return a >> b
    def contains(a, b):
        return b in a
    def getitem(a, b):
        return a[b]
    def setitem(a, b, c):
        a[b] = c
    def delitem(a, b):
        del a[b]
    def concat(a, b):
        return a + b
    def index(a):
        return int(a)
    def countOf(a, b):
        return sum(1 for item in a if item is b or item == b)
    def indexOf(a, b):
        for at, item in enumerate(a):
            if item is b or item == b:
                return at
        raise ValueError("sequence.index(x): x not in sequence")
    class itemgetter:
        def __init__(self, *items):
            self._items = items
        def __call__(self, thing):
            if len(self._items) == 1:
                return thing[self._items[0]]
            return tuple(thing[item] for item in self._items)
    class attrgetter:
        def __init__(self, *names):
            self._names = names
        def _one(self, thing, name):
            for part in name.split("."):
                thing = getattr(thing, part)
            return thing
        def __call__(self, thing):
            if len(self._names) == 1:
                return self._one(thing, self._names[0])
            return tuple(self._one(thing, name) for name in self._names)
    class methodcaller:
        def __init__(self, name, *args, **kwargs):
            self._name = name
            self._args = args
            self._kwargs = kwargs
        def __call__(self, thing):
            return getattr(thing, self._name)(*self._args, **self._kwargs)
    return __pymodule__("operator", add=add, sub=sub, mul=mul, truediv=truediv, floordiv=floordiv, mod=mod, pow=pow, neg=neg, pos=pos, abs=abs, eq=eq, ne=ne, lt=lt, le=le, gt=gt, ge=ge, not_=not_, truth=truth, is_=is_, is_not=is_not, and_=and_, or_=or_, xor=xor, invert=invert, lshift=lshift, rshift=rshift, contains=contains, getitem=getitem, setitem=setitem, delitem=delitem, concat=concat, index=index, countOf=countOf, indexOf=indexOf, itemgetter=itemgetter, attrgetter=attrgetter, methodcaller=methodcaller)

__module_operator = __load_operator()
)py";

const char* const script::py_string_source = R"py(
def __load_string():
    ascii_lowercase = "abcdefghijklmnopqrstuvwxyz"
    ascii_uppercase = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    ascii_letters = ascii_lowercase + ascii_uppercase
    digits = "0123456789"
    hexdigits = "0123456789abcdefABCDEF"
    octdigits = "01234567"
    punctuation = "!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"
    whitespace = " \t\n\r\x0b\x0c"
    printable = digits + ascii_letters + punctuation + whitespace
    def capwords(text, sep=None):
        return (sep or " ").join(word.capitalize() for word in text.split(sep))
    class Template:
        delimiter = "$"
        def __init__(self, template):
            self.template = template
        def _fill(self, mapping, strict):
            out = []
            text = self.template
            at = 0
            while at < len(text):
                if text[at] != "$":
                    out.append(text[at])
                    at += 1
                    continue
                if text[at + 1:at + 2] == "$":
                    out.append("$")
                    at += 2
                    continue
                braced = text[at + 1:at + 2] == "{"
                start = at + (2 if braced else 1)
                end = start
                while end < len(text) and (text[end].isalnum() or text[end] == "_"):
                    end += 1
                name = text[start:end]
                if not name or (braced and text[end:end + 1] != "}"):
                    if strict:
                        raise ValueError("Invalid placeholder in string: line 1, col " + str(at + 1))
                    out.append(text[at])
                    at += 1
                    continue
                stop = end + (1 if braced else 0)
                if name in mapping:
                    out.append(str(mapping[name]))
                elif strict:
                    raise KeyError(name)
                else:
                    out.append(text[at:stop])
                at = stop
            return "".join(out)
        def substitute(self, mapping=None, **extra):
            merged = dict(mapping or {})
            merged.update(extra)
            return self._fill(merged, True)
        def safe_substitute(self, mapping=None, **extra):
            merged = dict(mapping or {})
            merged.update(extra)
            return self._fill(merged, False)
    return __pymodule__("string", ascii_lowercase=ascii_lowercase, ascii_uppercase=ascii_uppercase, ascii_letters=ascii_letters, digits=digits, hexdigits=hexdigits, octdigits=octdigits, punctuation=punctuation, whitespace=whitespace, printable=printable, capwords=capwords, Template=Template)

__module_string = __load_string()
)py";