#include "script/py_modules/py_async/py_async.h"

const char* const script::py_async_source = R"py(
class __AsyncYield:
    def __init__(self, value):
        self.value = value

def __async_yield__(value):
    return __AsyncYield(value)

def __awaitable__(thing):
    if type(thing).__name__ == "generator":
        return thing
    method = getattr(thing, "__await__", None)
    if method is None:
        raise TypeError("object " + type(thing).__name__ + " can't be used in 'await' expression")
    return method()

def __aiter_of__(thing):
    method = getattr(thing, "__aiter__", None)
    if method is None:
        raise TypeError("'async for' requires an object with __aiter__ method, got " + type(thing).__name__)
    return method()

__anext_missing = object()

def aiter(thing):
    return __aiter_of__(thing)

async def anext(walker, default=__anext_missing):
    if default is __anext_missing:
        return await walker.__anext__()
    try:
        return await walker.__anext__()
    except StopAsyncIteration:
        return default

async def __anext_step__(walker):
    try:
        return (True, await walker.__anext__())
    except StopAsyncIteration:
        return (False, None)

class __AsyncGenerator:
    def __init__(self, gen):
        self._gen = gen
        self._done = False
    def __aiter__(self):
        return self
    def __anext__(self):
        return self._step(None)
    def asend(self, value):
        return self._step(value)
    async def aclose(self):
        self._done = True
        self._gen.close()
    def _step(self, value):
        if self._done:
            raise StopAsyncIteration
        while True:
            try:
                got = self._gen.send(value)
            except StopIteration:
                self._done = True
                raise StopAsyncIteration
            if isinstance(got, __AsyncYield):
                return got.value
            value = yield got

def __asyncgen__(function):
    def make(*args, **kwargs):
        return __AsyncGenerator(function(*args, **kwargs))
    return make

async def __async_collect__(source, kind):
    if kind == "set":
        out = set()
    elif kind == "dict":
        out = {}
    else:
        out = []
    async for item in source:
        if kind == "set":
            out.add(item)
        elif kind == "dict":
            out[item[0]] = item[1]
        else:
            out.append(item)
    return out
)py";