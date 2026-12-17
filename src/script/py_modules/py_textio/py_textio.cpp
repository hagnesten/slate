#include "script/py_modules/py_textio/py_textio.h"

const char* const script::py_contextlib_source = R"py(
def __load_contextlib():
    class AbstractContextManager:
        def __enter__(self):
            return self
        def __exit__(self, kind, value, traceback):
            return None
    class AbstractAsyncContextManager:
        async def __aenter__(self):
            return self
        async def __aexit__(self, kind, value, traceback):
            return None
    class ContextDecorator:
        def _recreate_cm(self):
            return self
        def __call__(self, function):
            def inner(*args, **kwargs):
                with self._recreate_cm():
                    return function(*args, **kwargs)
            inner.__name__ = getattr(function, "__name__", "inner")
            inner.__wrapped__ = function
            return inner
    class _GeneratorContextManager(ContextDecorator, AbstractContextManager):
        def __init__(self, function, args, kwargs):
            self.gen = function(*args, **kwargs)
            self.func = function
            self.args = args
            self.kwds = kwargs
        def _recreate_cm(self):
            return type(self)(self.func, self.args, self.kwds)
        def __enter__(self):
            try:
                return next(self.gen)
            except StopIteration:
                raise RuntimeError("generator didn't yield") from None
        def __exit__(self, kind, value, traceback):
            if kind is None:
                try:
                    next(self.gen)
                except StopIteration:
                    return False
                raise RuntimeError("generator didn't stop")
            if value is None:
                value = kind()
            try:
                self.gen.throw(value)
            except StopIteration as stopped:
                return stopped is not value
            except RuntimeError as failed:
                if failed is value:
                    return False
                raise
            except BaseException as other:
                if other is not value:
                    raise
                return False
            raise RuntimeError("generator didn't stop after throw()")
    class _AsyncGeneratorContextManager(AbstractAsyncContextManager):
        def __init__(self, function, args, kwargs):
            self.gen = function(*args, **kwargs)
        async def __aenter__(self):
            try:
                return await anext(self.gen)
            except StopAsyncIteration:
                raise RuntimeError("generator didn't yield") from None
        async def __aexit__(self, kind, value, traceback):
            if kind is None:
                try:
                    await anext(self.gen)
                except StopAsyncIteration:
                    return False
                raise RuntimeError("generator didn't stop")
            if value is None:
                value = kind()
            try:
                await self.gen.athrow(value)
            except StopAsyncIteration as stopped:
                return stopped is not value
            except BaseException as other:
                if other is not value:
                    raise
                return False
            raise RuntimeError("generator didn't stop after athrow()")
    def contextmanager(function):
        def helper(*args, **kwargs):
            return _GeneratorContextManager(function, args, kwargs)
        helper.__name__ = getattr(function, "__name__", "helper")
        helper.__wrapped__ = function
        return helper
    def asynccontextmanager(function):
        def helper(*args, **kwargs):
            return _AsyncGeneratorContextManager(function, args, kwargs)
        helper.__name__ = getattr(function, "__name__", "helper")
        return helper
    class closing(AbstractContextManager):
        def __init__(self, thing):
            self.thing = thing
        def __enter__(self):
            return self.thing
        def __exit__(self, *details):
            self.thing.close()
    class aclosing(AbstractAsyncContextManager):
        def __init__(self, thing):
            self.thing = thing
        async def __aenter__(self):
            return self.thing
        async def __aexit__(self, *details):
            await self.thing.aclose()
    class suppress(AbstractContextManager):
        def __init__(self, *exceptions):
            self._exceptions = exceptions
        def __enter__(self):
            pass
        def __exit__(self, kind, value, traceback):
            return kind is not None and issubclass(kind, self._exceptions)
    class nullcontext(AbstractContextManager, AbstractAsyncContextManager):
        def __init__(self, enter_result=None):
            self.enter_result = enter_result
        def __enter__(self):
            return self.enter_result
        def __exit__(self, *details):
            pass
        async def __aenter__(self):
            return self.enter_result
        async def __aexit__(self, *details):
            pass
    class _Redirect(AbstractContextManager):
        _stream = "stdout"
        def __init__(self, new_target):
            self._new_target = new_target
            self._old = []
        def __enter__(self):
            system = __module_sys
            self._old.append(getattr(system, self._stream))
            setattr(system, self._stream, self._new_target)
            return self._new_target
        def __exit__(self, *details):
            setattr(__module_sys, self._stream, self._old.pop())
    class redirect_stdout(_Redirect):
        _stream = "stdout"
    class redirect_stderr(_Redirect):
        _stream = "stderr"
    class chdir(AbstractContextManager):
        def __init__(self, path):
            self.path = path
            self._old = []
        def __enter__(self):
            self._old.append(__module_os.getcwd())
            __module_os.chdir(self.path)
        def __exit__(self, *details):
            __module_os.chdir(self._old.pop())
    class ExitStack(AbstractContextManager):
        def __init__(self):
            self._exits = []
        def pop_all(self):
            made = type(self)()
            made._exits = self._exits
            self._exits = []
            return made
        def push(self, exit):
            hook = getattr(exit, "__exit__", None)
            self._exits.append(hook if hook is not None else exit)
            return exit
        def enter_context(self, manager):
            enter = getattr(manager, "__enter__", None)
            leave = getattr(manager, "__exit__", None)
            if enter is None or leave is None:
                raise TypeError("'%s' object does not support the context manager protocol" % type(manager).__name__)
            result = enter()
            self._exits.append(leave)
            return result
        def callback(self, callback, *args, **kwargs):
            def unwind(kind, value, traceback):
                callback(*args, **kwargs)
            unwind.__wrapped__ = callback
            self._exits.append(unwind)
            return callback
        def close(self):
            self.__exit__(None, None, None)
        def __exit__(self, kind, value, traceback):
            received = kind is not None
            suppressed = False
            pending = False
            while self._exits:
                hook = self._exits.pop()
                try:
                    if hook(kind, value, traceback):
                        suppressed = True
                        pending = False
                        kind = value = traceback = None
                except BaseException as error:
                    kind, value, traceback = type(error), error, None
                    pending = True
            if pending:
                raise value
            return received and suppressed
    class AsyncExitStack(ExitStack):
        async def enter_async_context(self, manager):
            result = await manager.__aenter__()
            async def leave(kind, value, traceback):
                return await manager.__aexit__(kind, value, traceback)
            self._exits.append(leave)
            return result
        async def __aenter__(self):
            return self
        async def __aexit__(self, kind, value, traceback):
            received = kind is not None
            suppressed = False
            pending = False
            while self._exits:
                hook = self._exits.pop()
                try:
                    result = hook(kind, value, traceback)
                    if hasattr(result, "__await__") or type(result).__name__ == "coroutine":
                        result = await result
                    if result:
                        suppressed = True
                        pending = False
                        kind = value = traceback = None
                except BaseException as error:
                    kind, value, traceback = type(error), error, None
                    pending = True
            if pending:
                raise value
            return received and suppressed
        async def aclose(self):
            await self.__aexit__(None, None, None)
    return __pymodule__("contextlib", AbstractContextManager=AbstractContextManager, AbstractAsyncContextManager=AbstractAsyncContextManager, ContextDecorator=ContextDecorator, contextmanager=contextmanager, asynccontextmanager=asynccontextmanager, closing=closing, aclosing=aclosing, suppress=suppress, nullcontext=nullcontext, redirect_stdout=redirect_stdout, redirect_stderr=redirect_stderr, chdir=chdir, ExitStack=ExitStack, AsyncExitStack=AsyncExitStack)

__module_contextlib = __load_contextlib()
)py";

const char* const script::py_io_source = R"py(
def __load_io():
    class IOBase:
        def __enter__(self):
            self._check()
            return self
        def __exit__(self, *details):
            self.close()
        def __iter__(self):
            self._check()
            return self
        def __next__(self):
            line = self.readline()
            if not line:
                raise StopIteration
            return line
        def readable(self):
            self._check()
            return True
        def writable(self):
            self._check()
            return True
        def seekable(self):
            self._check()
            return True
        def isatty(self):
            self._check()
            return False
        def flush(self):
            self._check()
        def fileno(self):
            raise UnsupportedOperation("fileno")
        def close(self):
            self.closed = True
        def _check(self):
            if self.closed:
                raise ValueError("I/O operation on closed file.")
        def readlines(self, hint=-1):
            self._check()
            lines = []
            total = 0
            while True:
                line = self.readline()
                if not line:
                    return lines
                lines.append(line)
                total += len(line)
                if hint is not None and hint > 0 and total >= hint:
                    return lines
        def writelines(self, lines):
            for line in lines:
                self.write(line)
    class RawIOBase(IOBase):
        pass
    class BufferedIOBase(IOBase):
        pass
    class TextIOBase(IOBase):
        pass
    class _Memory:
        def _setup(self, value):
            self._data = value
            self._at = 0
            self.closed = False
        def getvalue(self):
            self._check()
            return self._data
        def read(self, size=-1):
            self._check()
            end = len(self._data) if size is None or size < 0 else min(len(self._data), self._at + size)
            part = self._data[self._at:end]
            self._at = max(self._at, end)
            return part
        def readline(self, size=-1):
            self._check()
            end = self._data.find(self._line, self._at)
            end = len(self._data) if end < 0 else end + 1
            if size is not None and size >= 0:
                end = min(end, self._at + size)
            part = self._data[self._at:end]
            self._at = max(self._at, end)
            return part
        def write(self, piece):
            self._check()
            piece = self._accept(piece)
            if self._at > len(self._data):
                self._data = self._data + self._blank * (self._at - len(self._data))
            self._data = self._data[:self._at] + piece + self._data[self._at + len(piece):]
            self._at += len(piece)
            return len(piece)
        def seek(self, position, whence=0):
            self._check()
            if whence == 0:
                if position < 0:
                    raise ValueError("Negative seek position %d" % position)
                self._at = position
            elif whence == 1:
                if position != 0 and self._text:
                    raise OSError("Can't do nonzero cur-relative seeks")
                self._at = max(0, self._at + position)
            elif whence == 2:
                if position != 0 and self._text:
                    raise OSError("Can't do nonzero end-relative seeks")
                self._at = max(0, len(self._data) + position)
            else:
                raise ValueError("Invalid whence (%d, should be 0, 1 or 2)" % whence)
            return self._at
        def tell(self):
            self._check()
            return self._at
        def truncate(self, size=None):
            self._check()
            if size is None:
                size = self._at
            if size < 0:
                raise ValueError("Negative size value %d" % size)
            self._data = self._data[:size]
            return size
    class StringIO(_Memory, TextIOBase):
        _text = True
        _line = "\n"
        _blank = "\0"
        def __init__(self, initial_value="", newline="\n"):
            if initial_value is None:
                initial_value = ""
            if not isinstance(initial_value, str):
                raise TypeError("initial_value must be str or None, not %s" % type(initial_value).__name__)
            self._setup(initial_value)
            self.newline = newline
        def _accept(self, piece):
            if not isinstance(piece, str):
                raise TypeError("string argument expected, got '%s'" % type(piece).__name__)
            return piece
        def __repr__(self):
            return "<_io.StringIO object>"
    class BytesIO(_Memory, BufferedIOBase):
        _text = False
        _line = b"\n"
        _blank = b"\0"
        def __init__(self, initial_bytes=b""):
            self._setup(bytes(initial_bytes or b""))
        def _accept(self, piece):
            if isinstance(piece, str):
                raise TypeError("a bytes-like object is required, not 'str'")
            return bytes(piece)
        def getbuffer(self):
            return bytearray(self._data)
        def read1(self, size=-1):
            return self.read(size)
        def __repr__(self):
            return "<_io.BytesIO object>"
    class TextIOWrapper(TextIOBase):
        def __init__(self, buffer, encoding=None, errors=None, newline=None, line_buffering=False, write_through=False):
            self.buffer = buffer
            self.encoding = encoding or "utf-8"
            self.errors = errors or "strict"
            self.closed = False
        def read(self, size=-1):
            return self.buffer.read(size).decode(self.encoding, self.errors)
        def readline(self, size=-1):
            return self.buffer.readline(size).decode(self.encoding, self.errors)
        def write(self, text):
            self.buffer.write(text.encode(self.encoding, self.errors))
            return len(text)
        def seek(self, position, whence=0):
            return self.buffer.seek(position, whence)
        def tell(self):
            return self.buffer.tell()
        def detach(self):
            return self.buffer
    return __pymodule__("io", IOBase=IOBase, RawIOBase=RawIOBase, BufferedIOBase=BufferedIOBase, TextIOBase=TextIOBase, StringIO=StringIO, BytesIO=BytesIO, TextIOWrapper=TextIOWrapper, UnsupportedOperation=UnsupportedOperation, open=open, SEEK_SET=0, SEEK_CUR=1, SEEK_END=2, DEFAULT_BUFFER_SIZE=8192)

__module_io = __load_io()
)py";

const char* const script::py_json_source = R"py(
def __load_json():
    re = __module_re
    flags = re.VERBOSE | re.MULTILINE | re.DOTALL
    NUMBER = re.compile(r"(-?(?:0|[1-9][0-9]*))(\.[0-9]+)?([eE][-+]?[0-9]+)?", flags)
    CHUNK = re.compile(r'(.*?)(["\\\x00-\x1f])', flags)
    SPACE = re.compile(r"[ \t\n\r]*", flags)
    PLAIN = re.compile(r'[ !#-\[\]-~]*\Z')
    ESCAPES = {'"': '"', "\\": "\\", "/": "/", "b": "\b", "f": "\f", "n": "\n", "r": "\r", "t": "\t"}
    SHOWN = {'"': '\\"', "\\": "\\\\", "\n": "\\n", "\r": "\\r", "\t": "\\t", "\b": "\\b", "\f": "\\f"}
    class JSONDecodeError(ValueError):
        def __init__(self, msg, doc, pos):
            lineno = doc.count("\n", 0, pos) + 1
            colno = pos - doc.rfind("\n", 0, pos)
            super().__init__("%s: line %d column %d (char %d)" % (msg, lineno, colno, pos))
            self.msg = msg
            self.doc = doc
            self.pos = pos
            self.lineno = lineno
            self.colno = colno
    class _Stop(Exception):
        def __init__(self, at):
            self.at = at
    def _unicode(text, at):
        digits = text[at + 1:at + 5]
        if len(digits) == 4 and digits[1] not in "xX":
            try:
                return int(digits, 16)
            except ValueError:
                pass
        raise JSONDecodeError("Invalid \\uXXXX escape", text, at)
    def scanstring(text, end, strict=True):
        chunks = []
        begin = end - 1
        while True:
            found = CHUNK.match(text, end)
            if found is None:
                raise JSONDecodeError("Unterminated string starting at", text, begin)
            end = found.end()
            content, terminator = found.groups()
            if content:
                chunks.append(content)
            if terminator == '"':
                break
            if terminator != "\\":
                if strict:
                    raise JSONDecodeError("Invalid control character at", text, end - 1)
                chunks.append(terminator)
                continue
            if end >= len(text):
                raise JSONDecodeError("Unterminated string starting at", text, begin)
            escape = text[end]
            if escape != "u":
                if escape not in ESCAPES:
                    raise JSONDecodeError("Invalid \\escape", text, end - 1)
                chunks.append(ESCAPES[escape])
                end += 1
                continue
            code = _unicode(text, end)
            end += 5
            if 0xD800 <= code <= 0xDBFF and text[end:end + 2] == "\\u":
                low = _unicode(text, end + 1)
                if 0xDC00 <= low <= 0xDFFF:
                    code = 0x10000 + (((code - 0xD800) << 10) | (low - 0xDC00))
                    end += 6
            chunks.append(chr(code))
        return "".join(chunks), end
    class JSONDecoder:
        def __init__(self, *, object_hook=None, parse_float=None, parse_int=None, parse_constant=None, strict=True, object_pairs_hook=None):
            self.object_hook = object_hook
            self.parse_float = parse_float or float
            self.parse_int = parse_int or int
            self.parse_constant = parse_constant or {"-Infinity": float("-inf"), "Infinity": float("inf"), "NaN": float("nan")}.__getitem__
            self.strict = strict
            self.object_pairs_hook = object_pairs_hook
        def _value(self, text, at):
            if at >= len(text):
                raise _Stop(at)
            letter = text[at]
            if letter == '"':
                return scanstring(text, at + 1, self.strict)
            if letter == "{":
                return self._object(text, at + 1)
            if letter == "[":
                return self._array(text, at + 1)
            if letter == "n" and text.startswith("null", at):
                return None, at + 4
            if letter == "t" and text.startswith("true", at):
                return True, at + 4
            if letter == "f" and text.startswith("false", at):
                return False, at + 5
            found = NUMBER.match(text, at)
            if found is not None:
                whole, fraction, exponent = found.groups()
                if fraction or exponent:
                    return self.parse_float(whole + (fraction or "") + (exponent or "")), found.end()
                return self.parse_int(whole), found.end()
            if letter == "N" and text.startswith("NaN", at):
                return self.parse_constant("NaN"), at + 3
            if letter == "I" and text.startswith("Infinity", at):
                return self.parse_constant("Infinity"), at + 8
            if letter == "-" and text.startswith("-Infinity", at):
                return self.parse_constant("-Infinity"), at + 9
            raise _Stop(at)
        def _object(self, text, at):
            pairs = []
            at = SPACE.match(text, at).end()
            if text[at:at + 1] != '"':
                if text[at:at + 1] == "}":
                    return self._finish(pairs), at + 1
                raise JSONDecodeError("Expecting property name enclosed in double quotes", text, at)
            at += 1
            while True:
                key, at = scanstring(text, at, self.strict)
                if text[at:at + 1] != ":":
                    at = SPACE.match(text, at).end()
                    if text[at:at + 1] != ":":
                        raise JSONDecodeError("Expecting ':' delimiter", text, at)
                at = SPACE.match(text, at + 1).end()
                try:
                    item, at = self._value(text, at)
                except _Stop as stop:
                    raise JSONDecodeError("Expecting value", text, stop.at) from None
                pairs.append((key, item))
                at = SPACE.match(text, at).end()
                letter = text[at:at + 1]
                at += 1
                if letter == "}":
                    break
                if letter != ",":
                    raise JSONDecodeError("Expecting ',' delimiter", text, at - 1)
                comma = at - 1
                at = SPACE.match(text, at).end()
                letter = text[at:at + 1]
                at += 1
                if letter != '"':
                    if letter == "}":
                        raise JSONDecodeError("Illegal trailing comma before end of object", text, comma)
                    raise JSONDecodeError("Expecting property name enclosed in double quotes", text, at - 1)
            return self._finish(pairs), at
        def _finish(self, pairs):
            if self.object_pairs_hook is not None:
                return self.object_pairs_hook(pairs)
            made = dict(pairs)
            if self.object_hook is not None:
                return self.object_hook(made)
            return made
        def _array(self, text, at):
            items = []
            at = SPACE.match(text, at).end()
            if text[at:at + 1] == "]":
                return items, at + 1
            while True:
                try:
                    item, at = self._value(text, at)
                except _Stop as stop:
                    raise JSONDecodeError("Expecting value", text, stop.at) from None
                items.append(item)
                at = SPACE.match(text, at).end()
                letter = text[at:at + 1]
                at += 1
                if letter == "]":
                    break
                if letter != ",":
                    raise JSONDecodeError("Expecting ',' delimiter", text, at - 1)
                comma = at - 1
                at = SPACE.match(text, at).end()
                if text[at:at + 1] == "]":
                    raise JSONDecodeError("Illegal trailing comma before end of array", text, comma)
            return items, at
        def raw_decode(self, text, idx=0):
            try:
                return self._value(text, idx)
            except _Stop as stop:
                raise JSONDecodeError("Expecting value", text, stop.at) from None
        def decode(self, text):
            item, end = self.raw_decode(text, SPACE.match(text, 0).end())
            end = SPACE.match(text, end).end()
            if end != len(text):
                raise JSONDecodeError("Extra data", text, end)
            return item
    def _quote(text, ascii):
        if PLAIN.match(text):
            return '"' + text + '"'
        parts = ['"']
        for letter in text:
            code = ord(letter)
            if letter in SHOWN:
                parts.append(SHOWN[letter])
            elif code < 0x20 or (ascii and code > 0x7E):
                if code > 0xFFFF:
                    code -= 0x10000
                    parts.append("\\u%04x\\u%04x" % (0xD800 | ((code >> 10) & 0x3FF), 0xDC00 | (code & 0x3FF)))
                else:
                    parts.append("\\u%04x" % code)
            else:
                parts.append(letter)
        parts.append('"')
        return "".join(parts)
    class JSONEncoder:
        item_separator = ", "
        key_separator = ": "
        def __init__(self, *, skipkeys=False, ensure_ascii=True, check_circular=True, allow_nan=True, sort_keys=False, indent=None, separators=None, default=None):
            self.skipkeys = skipkeys
            self.ensure_ascii = ensure_ascii
            self.check_circular = check_circular
            self.allow_nan = allow_nan
            self.sort_keys = sort_keys
            self.indent = indent
            if separators is not None:
                self.item_separator, self.key_separator = separators
            elif indent is not None:
                self.item_separator = ","
            if default is not None:
                self.default = default
        def default(self, o):
            raise TypeError("Object of type %s is not JSON serializable" % type(o).__name__)
        def encode(self, o):
            if isinstance(o, str):
                return _quote(o, self.ensure_ascii)
            return "".join(self.iterencode(o))
        def _float(self, o):
            if o != o:
                text = "NaN"
            elif o == float("inf"):
                text = "Infinity"
            elif o == float("-inf"):
                text = "-Infinity"
            else:
                return float.__repr__(o)
            if not self.allow_nan:
                raise ValueError("Out of range float values are not JSON compliant: " + repr(o))
            return text
        def iterencode(self, o, _one_shot=False):
            indent = self.indent
            if indent is not None and not isinstance(indent, str):
                indent = " " * indent
            markers = {} if self.check_circular else None
            parts = []
            def emit(o, level):
                if isinstance(o, str):
                    parts.append(_quote(o, self.ensure_ascii))
                elif o is None:
                    parts.append("null")
                elif o is True:
                    parts.append("true")
                elif o is False:
                    parts.append("false")
                elif isinstance(o, int):
                    parts.append(int.__repr__(o))
                elif isinstance(o, float):
                    parts.append(self._float(o))
                elif isinstance(o, (list, tuple)):
                    if not o:
                        parts.append("[]")
                        return
                    mark = id(o)
                    if markers is not None:
                        if mark in markers:
                            raise ValueError("Circular reference detected")
                        markers[mark] = o
                    parts.append("[")
                    inner = None if indent is None else "\n" + indent * (level + 1)
                    if inner is not None:
                        parts.append(inner)
                    first = True
                    for item in o:
                        if not first:
                            parts.append(self.item_separator + (inner or ""))
                        first = False
                        emit(item, level + 1)
                    if inner is not None:
                        parts.append("\n" + indent * level)
                    parts.append("]")
                    if markers is not None:
                        del markers[mark]
                elif isinstance(o, dict):
                    if not o:
                        parts.append("{}")
                        return
                    mark = id(o)
                    if markers is not None:
                        if mark in markers:
                            raise ValueError("Circular reference detected")
                        markers[mark] = o
                    parts.append("{")
                    inner = None if indent is None else "\n" + indent * (level + 1)
                    if inner is not None:
                        parts.append(inner)
                    items = sorted(o.items()) if self.sort_keys else list(o.items())
                    first = True
                    for key, item in items:
                        if isinstance(key, str):
                            pass
                        elif isinstance(key, float):
                            key = self._float(key)
                        elif key is True:
                            key = "true"
                        elif key is False:
                            key = "false"
                        elif key is None:
                            key = "null"
                        elif isinstance(key, int):
                            key = int.__repr__(key)
                        elif self.skipkeys:
                            continue
                        else:
                            raise TypeError("keys must be str, int, float, bool or None, not %s" % type(key).__name__)
                        if not first:
                            parts.append(self.item_separator + (inner or ""))
                        first = False
                        parts.append(_quote(key, self.ensure_ascii))
                        parts.append(self.key_separator)
                        emit(item, level + 1)
                    if inner is not None:
                        parts.append("\n" + indent * level)
                    parts.append("}")
                    if markers is not None:
                        del markers[mark]
                else:
                    mark = id(o)
                    if markers is not None:
                        if mark in markers:
                            raise ValueError("Circular reference detected")
                        markers[mark] = o
                    emit(self.default(o), level)
                    if markers is not None:
                        del markers[mark]
            emit(o, 0)
            return iter(parts)
    def dumps(obj, *, skipkeys=False, ensure_ascii=True, check_circular=True, allow_nan=True, cls=None, indent=None, separators=None, default=None, sort_keys=False, **kw):
        kind = JSONEncoder if cls is None else cls
        return kind(skipkeys=skipkeys, ensure_ascii=ensure_ascii, check_circular=check_circular, allow_nan=allow_nan, indent=indent, separators=separators, default=default, sort_keys=sort_keys, **kw).encode(obj)
    def dump(obj, fp, **kw):
        fp.write(dumps(obj, **kw))
    def loads(s, *, cls=None, object_hook=None, parse_float=None, parse_int=None, parse_constant=None, object_pairs_hook=None, **kw):
        if isinstance(s, (bytes, bytearray)):
            s = bytes(s).decode("utf-8-sig" if bytes(s).startswith(b"\xef\xbb\xbf") else "utf-8")
        elif not isinstance(s, str):
            raise TypeError("the JSON object must be str, bytes or bytearray, not %s" % type(s).__name__)
        elif s.startswith("﻿"):
            raise JSONDecodeError("Unexpected UTF-8 BOM (decode using utf-8-sig)", s, 0)
        kind = JSONDecoder if cls is None else cls
        return kind(object_hook=object_hook, parse_float=parse_float, parse_int=parse_int, parse_constant=parse_constant, object_pairs_hook=object_pairs_hook, **kw).decode(s)
    def load(fp, **kw):
        return loads(fp.read(), **kw)
    return __pymodule__("json", dumps=dumps, dump=dump, loads=loads, load=load, JSONEncoder=JSONEncoder, JSONDecoder=JSONDecoder, JSONDecodeError=JSONDecodeError)

__module_json = __load_json()
)py";