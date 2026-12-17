#include "script/py_modules/py_unicode/py_unicode.h"

const char* const script::py_unicodedata_source = R"py(
def __load_unicodedata():
    native = __unicodedata__
    absent = object()
    forms = {"NFC": 0, "NFD": 1, "NFKC": 2, "NFKD": 3}
    def character(function, value, position):
        if not isinstance(value, str):
            raise TypeError(function + "() argument" + position + " must be a unicode character, not " + ("None" if value is None else type(value).__name__))
        if len(value) != 1:
            raise TypeError(function + "(): argument" + position + " must be a unicode character, not a string of length " + str(len(value)))
        return value
    def text_form(function, form, unistr):
        if not isinstance(form, str):
            raise TypeError(function + "() argument 1 must be str, not " + type(form).__name__)
        if not isinstance(unistr, str):
            raise TypeError(function + "() argument 2 must be str, not " + type(unistr).__name__)
        if form not in forms:
            raise ValueError("invalid normalization form")
        return forms[form]
    def run_lookup(old, name):
        if isinstance(name, (bytes, bytearray)):
            name = bytes(name).decode("latin-1")
        elif not isinstance(name, str):
            raise TypeError("a bytes-like object is required, not '" + type(name).__name__ + "'")
        if len(name) > 256:
            raise KeyError("name too long")
        found = native(1, old, name)
        if found is None:
            raise KeyError("undefined character name '" + name + "'")
        return found
    def run_name(old, chr, default):
        found = native(0, old, character("name", chr, " 1"))
        if found is None:
            if default is absent:
                raise ValueError("no such name")
            return default
        return found
    def run_number(old, operation, function, problem, chr, default):
        found = native(operation, old, character(function, chr, " 1"))
        if found is None:
            if default is absent:
                raise ValueError(problem)
            return default
        return found
    def run_normalize(old, form, unistr):
        index = text_form("normalize", form, unistr)
        return native(11, old, unistr, index)
    def run_is_normalized(old, form, unistr):
        index = text_form("is_normalized", form, unistr)
        return native(11, old, unistr, index) == unistr
    class UCD:
        def __init__(self, old, version):
            self._old = old
            self.unidata_version = version
        def lookup(self, name, /):
            return run_lookup(self._old, name)
        def name(self, chr, default=absent, /):
            return run_name(self._old, chr, default)
        def decimal(self, chr, default=absent, /):
            return run_number(self._old, 8, "decimal", "not a decimal", chr, default)
        def digit(self, chr, default=absent, /):
            return run_number(self._old, 9, "digit", "not a digit", chr, default)
        def numeric(self, chr, default=absent, /):
            return run_number(self._old, 10, "numeric", "not a numeric character", chr, default)
        def category(self, chr, /):
            return native(2, self._old, character("category", chr, ""))
        def bidirectional(self, chr, /):
            return native(3, self._old, character("bidirectional", chr, ""))
        def combining(self, chr, /):
            return native(4, self._old, character("combining", chr, ""))
        def east_asian_width(self, chr, /):
            return native(5, self._old, character("east_asian_width", chr, ""))
        def mirrored(self, chr, /):
            return native(6, self._old, character("mirrored", chr, ""))
        def decomposition(self, chr, /):
            return native(7, self._old, character("decomposition", chr, ""))
        def normalize(self, form, unistr, /):
            return run_normalize(self._old, form, unistr)
        def is_normalized(self, form, unistr, /):
            return run_is_normalized(self._old, form, unistr)
    UCD.__module__ = "unicodedata"
    def lookup(name, /):
        return run_lookup(False, name)
    def name(chr, default=absent, /):
        return run_name(False, chr, default)
    def decimal(chr, default=absent, /):
        return run_number(False, 8, "decimal", "not a decimal", chr, default)
    def digit(chr, default=absent, /):
        return run_number(False, 9, "digit", "not a digit", chr, default)
    def numeric(chr, default=absent, /):
        return run_number(False, 10, "numeric", "not a numeric character", chr, default)
    def category(chr, /):
        return native(2, False, character("category", chr, ""))
    def bidirectional(chr, /):
        return native(3, False, character("bidirectional", chr, ""))
    def combining(chr, /):
        return native(4, False, character("combining", chr, ""))
    def east_asian_width(chr, /):
        return native(5, False, character("east_asian_width", chr, ""))
    def mirrored(chr, /):
        return native(6, False, character("mirrored", chr, ""))
    def decomposition(chr, /):
        return native(7, False, character("decomposition", chr, ""))
    def normalize(form, unistr, /):
        return run_normalize(False, form, unistr)
    def is_normalized(form, unistr, /):
        return run_is_normalized(False, form, unistr)
    return __pymodule__("unicodedata", UCD=UCD, ucd_3_2_0=UCD(True, "3.2.0"), unidata_version="16.0.0", lookup=lookup, name=name, decimal=decimal, digit=digit, numeric=numeric, category=category, bidirectional=bidirectional, combining=combining, east_asian_width=east_asian_width, mirrored=mirrored, decomposition=decomposition, normalize=normalize, is_normalized=is_normalized)

__module_unicodedata = __load_unicodedata()
)py";