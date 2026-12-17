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
    raise TypeError("'" + kind + "' object is not iterable")

class __TextFile:
    def __init__(self, path, mode, binary=False, encoding=None, errors=None, newline=None):
        self.name = path
        self.mode = mode
        self.closed = False
        self._binary = binary
        self._encoding = encoding or "utf-8"
        self._errors = errors or "strict"
        self._text = b"" if binary else ""
        self._at = 0
        if "r" in mode or "+" in mode:
            data = __file_read__(path, True)
            if binary:
                self._text = data
            else:
                text = data.decode(self._encoding, self._errors)
                if newline is None:
                    text = text.replace("\r\n", "\n").replace("\r", "\n")
                self._text = text
        if "x" in mode and __file_exists__(path):
            raise FileExistsError("[Errno 17] File exists: '" + path + "'")
        if "w" in mode or "x" in mode:
            __file_write__(path, "", False)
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
        __file_write__(self.name, bytes(text) if self._binary else text.encode(self._encoding, self._errors), True)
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

def open(file, mode="r", buffering=-1, encoding=None, errors=None, newline=None):
    if "b" in mode and encoding is not None:
        raise ValueError("binary mode doesn't take an encoding argument")
    return __TextFile(str(file), mode, "b" in mode, encoding, errors, newline)
)py";