#include "script/py_modules/py_base/py_base.h"

const char* const script::py_base_source = R"py(
class object:
    pass

__iter_missing = object()

def __iter_items(items):
    for item in items:
        yield item

def __iter_call(function, sentinel):
    while True:
        got = function()
        if got == sentinel:
            return
        yield got

def __raise_from__(error, cause):
    if isinstance(error, type):
        error = error()
    if not isinstance(error, BaseException):
        raise TypeError("exceptions must derive from BaseException")
    if isinstance(cause, type):
        cause = cause()
    if cause is not None and not isinstance(cause, BaseException):
        raise TypeError("exception causes must derive from BaseException")
    error.__cause__ = cause
    error.__suppress_context__ = True
    return error

def __iter_sequence(thing):
    at = 0
    while True:
        try:
            got = thing[at]
        except (IndexError, StopIteration):
            return
        yield got
        at += 1

def iter(thing, sentinel=__iter_missing):
    if sentinel is not __iter_missing:
        if not callable(thing):
            raise TypeError("iter(v, w): v must be callable")
        return __iter_call(thing, sentinel)
    kind = type(thing).__name__
    if kind == "generator":
        return thing
    if isinstance(thing, (list, tuple, str, dict, set, frozenset)):
        return __iter_items(thing)
    if hasattr(thing, "__iter__"):
        got = thing.__iter__()
        if type(got).__name__ == "generator" or hasattr(got, "__next__"):
            return got
        if isinstance(got, (list, tuple)):
            return __iter_items(got)
        raise TypeError("iter() returned non-iterator of type '" + type(got).__name__ + "'")
    if hasattr(thing, "__getitem__") and not isinstance(thing, type):
        return __iter_sequence(thing)
    raise TypeError("'" + kind + "' object is not iterable")

class __TextFile:
    def __init__(self, path, mode, binary=False, encoding=None, errors=None, newline=None):
        self.name = path
        self._path = path
        self.mode = mode
        self.closed = False
        self._binary = binary
        self._encoding = encoding or "utf-8"
        self._errors = errors or "strict"
        self._text = b"" if binary else ""
        self._at = 0
        if "x" in mode and __file_exists__(path):
            raise FileExistsError("[Errno 17] File exists: '" + path + "'")
        if "w" in mode or "x" in mode:
            __file_write__(path, "", False)
        elif "r" in mode or ("+" in mode and __file_exists__(path)):
            data = __file_read__(path, True)
            if binary:
                self._text = data
            else:
                text = data.decode(self._encoding, self._errors)
                if newline is None:
                    text = text.replace("\r\n", "\n").replace("\r", "\n")
                self._text = text
            if "a" in mode:
                self._at = len(self._text)
    def _check(self):
        if self.closed:
            raise ValueError("I/O operation on closed file.")
    def read(self, size=-1):
        self._check()
        if size is None or size < 0:
            part = self._text[self._at:]
        else:
            part = self._text[self._at:self._at + size]
        self._at += len(part)
        return part
    def readline(self, size=-1):
        self._check()
        end = self._text.find(b"\n" if self._binary else "\n", self._at)
        end = len(self._text) if end < 0 else end + 1
        if size is not None and size >= 0:
            end = min(end, self._at + size)
        part = self._text[self._at:end]
        self._at = end
        return part
    def readlines(self):
        return list(self)
    def __iter__(self):
        while True:
            line = self.readline()
            if not line:
                return
            yield line
    def write(self, text):
        self._check()
        if self._binary and not isinstance(text, (bytes, bytearray)):
            raise TypeError("a bytes-like object is required, not '" + type(text).__name__ + "'")
        if not self._binary and not isinstance(text, str):
            raise TypeError("write() argument must be str, not " + type(text).__name__)
        if "r" in self.mode and "+" not in self.mode:
            raise UnsupportedOperation("not writable")
        __file_write__(self._path, bytes(text) if self._binary else text.encode(self._encoding, self._errors), True)
        if "+" in self.mode:
            self._text = self._text + (bytes(text) if self._binary else text)
            self._at = len(self._text)
        return len(text)
    def writelines(self, lines):
        for line in lines:
            self.write(line)
    def flush(self):
        self._check()
    def seek(self, offset, whence=0):
        self._at = offset if whence == 0 else self._at + offset if whence == 1 else len(self._text) + offset
        return self._at
    def tell(self):
        return self._at
    def readable(self):
        return "r" in self.mode or "+" in self.mode
    def writable(self):
        return "r" not in self.mode or "+" in self.mode
    def close(self):
        self.closed = True
    def __enter__(self):
        return self
    def __exit__(self, kind, error, trace):
        self.close()
        return False

class UnsupportedOperation(OSError):
    pass

class slice:
    def __init__(self, *args):
        if not 1 <= len(args) <= 3:
            raise TypeError("slice expected at least 1 argument, got 0" if not args else "slice expected at most 3 arguments, got " + str(len(args)))
        if len(args) == 1:
            self.start, self.stop, self.step = None, args[0], None
        else:
            self.start, self.stop, self.step = (tuple(args) + (None,))[:3]
    def indices(self, length):
        if length < 0:
            raise ValueError("length should not be negative")
        step = 1 if self.step is None else self.step
        if step == 0:
            raise ValueError("slice step cannot be zero")
        lower, upper = (-1, length - 1) if step < 0 else (0, length)
        def clamp(value, default):
            if value is None:
                return default
            if value < 0:
                value += length
                return lower if value < lower else value
            return upper if value > upper else value
        return clamp(self.start, upper if step < 0 else lower), clamp(self.stop, lower if step < 0 else upper), step
    def __repr__(self):
        return "slice(" + repr(self.start) + ", " + repr(self.stop) + ", " + repr(self.step) + ")"
    def __eq__(self, other):
        return isinstance(other, slice) and (self.start, self.stop, self.step) == (other.start, other.stop, other.step)
    def __hash__(self):
        return hash((self.start, self.stop, self.step))

def __type_repr(item):
    if item is None or item is type(None):
        return "None"
    if item is Ellipsis:
        return "..."
    if isinstance(item, type):
        module = getattr(item, "__module__", "builtins")
        return item.__name__ if module in ("builtins", None) else module + "." + item.__qualname__
    return repr(item)

def __make_alias_types():
    class GenericAlias:
        def __init__(self, origin, args):
            self.__origin__ = origin
            self.__args__ = args if isinstance(args, tuple) else (args,)
        def __repr__(self):
            if not self.__args__:
                return __type_repr(self.__origin__) + "[()]"
            return __type_repr(self.__origin__) + "[" + ", ".join(__type_repr(each) for each in self.__args__) + "]"
        def __call__(self, *args, **kwargs):
            return self.__origin__(*args, **kwargs)
        def __eq__(self, other):
            if not isinstance(other, GenericAlias):
                return NotImplemented
            return self.__origin__ == other.__origin__ and self.__args__ == other.__args__
        def __hash__(self):
            return hash((self.__origin__, self.__args__))
        def __or__(self, other):
            return __union__(self, other)
        def __ror__(self, other):
            return __union__(other, self)
        def __mro_entries__(self, bases):
            return (self.__origin__,)
    class Union:
        def __init__(self, args):
            self.__args__ = args
        def __repr__(self):
            return " | ".join(__type_repr(each) for each in self.__args__)
        def __eq__(self, other):
            if not isinstance(other, Union):
                return NotImplemented
            return set(self.__args__) == set(other.__args__)
        def __hash__(self):
            return hash(frozenset(self.__args__))
        def __or__(self, other):
            return __union__(self, other)
        def __ror__(self, other):
            return __union__(other, self)
        @classmethod
        def __class_getitem__(cls, params):
            if not isinstance(params, tuple):
                params = (params,)
            if not params:
                raise TypeError("Cannot take a Union of no types.")
            made = type(None) if params[0] is None else params[0]
            for each in params[1:]:
                made = __union__(made, each)
            return made
    GenericAlias.__module__ = "types"
    Union.__module__ = "typing"
    return GenericAlias, Union

__GenericAlias, __UnionType = __make_alias_types()

def __generic_alias__(origin, args):
    return __GenericAlias(origin, args)

def __union__(left, right):
    parts = []
    for side in (left, right):
        pieces = side.__args__ if isinstance(side, __UnionType) else (side,)
        for piece in pieces:
            piece = type(None) if piece is None else piece
            if piece not in parts:
                parts.append(piece)
    if len(parts) == 1:
        return parts[0]
    return __UnionType(tuple(parts))

__fd_table = {}

def open(file, mode="r", buffering=-1, encoding=None, errors=None, newline=None, closefd=True, opener=None):
    if "b" in mode and encoding is not None:
        raise ValueError("binary mode doesn't take an encoding argument")
    if isinstance(file, int) and not isinstance(file, bool):
        if file not in __fd_table:
            raise OSError("[Errno 9] Bad file descriptor")
        made = __TextFile(__fd_table[file][0], mode.replace("w", "a").replace("x", "a"), "b" in mode, encoding, errors, newline)
        made.name = file
        return made
    return __TextFile(str(file), mode, "b" in mode, encoding, errors, newline)
)py";