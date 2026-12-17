#include "script/py_modules/py_functools/py_functools.h"

const char* const script::py_functools_source = R"py(
def __load_functools():
    missing = object()

    def reduce(function, items, initial=missing):
        walker = iter(items)
        if initial is missing:
            total = next(walker, missing)
            if total is missing:
                raise TypeError("reduce() of empty iterable with no initial value")
        else:
            total = initial
        for item in walker:
            total = function(total, item)
        return total

    class partial:
        def __init__(self, func, *args, **keywords):
            if not callable(func):
                raise TypeError("the first argument must be callable")
            self.func = func
            self.args = args
            self.keywords = keywords
        def __call__(self, *args, **keywords):
            merged = dict(self.keywords)
            merged.update(keywords)
            return self.func(*self.args, *args, **merged)
        def __repr__(self):
            parts = [repr(self.func)] + [repr(arg) for arg in self.args] + [key + "=" + repr(value) for key, value in self.keywords.items()]
            return "functools.partial(" + ", ".join(parts) + ")"

    def wraps(wrapped, assigned=None, updated=None):
        def apply(wrapper):
            wrapper.__wrapped__ = wrapped
            wrapper.__name__ = wrapped.__name__
            wrapper.__doc__ = getattr(wrapped, "__doc__", None)
            return wrapper
        return apply

    def update_wrapper(wrapper, wrapped, assigned=None, updated=None):
        return wraps(wrapped)(wrapper)

    class _CacheInfo:
        def __init__(self, hits, misses, maxsize, currsize):
            self.hits = hits
            self.misses = misses
            self.maxsize = maxsize
            self.currsize = currsize
        def __repr__(self):
            return "CacheInfo(hits=" + str(self.hits) + ", misses=" + str(self.misses) + ", maxsize=" + str(self.maxsize) + ", currsize=" + str(self.currsize) + ")"
        def __eq__(self, other):
            return (self.hits, self.misses, self.maxsize, self.currsize) == (other.hits, other.misses, other.maxsize, other.currsize)

    def lru_cache(maxsize=128, typed=False):
        if callable(maxsize):
            return lru_cache(128)(maxsize)
        def decorate(function):
            store = {}
            order = []
            counts = {"hits": 0, "misses": 0}
            def cached(*args, **kwargs):
                key = (args, tuple(sorted(kwargs.items())))
                if key in store:
                    counts["hits"] += 1
                    if maxsize is not None:
                        order.remove(key)
                        order.append(key)
                    return store[key]
                counts["misses"] += 1
                result = function(*args, **kwargs)
                store[key] = result
                if maxsize is not None:
                    order.append(key)
                    if len(order) > maxsize:
                        oldest = order.pop(0)
                        del store[oldest]
                return result
            def cache_info():
                return _CacheInfo(counts["hits"], counts["misses"], maxsize, len(store))
            def cache_clear():
                store.clear()
                order.clear()
                counts["hits"] = 0
                counts["misses"] = 0
            cached.cache_info = cache_info
            cached.cache_clear = cache_clear
            cached.__wrapped__ = function
            cached.__name__ = function.__name__
            return cached
        return decorate

    def cache(function):
        return lru_cache(None)(function)

    def cmp_to_key(compare):
        class Key:
            def __init__(self, item):
                self.item = item
            def __lt__(self, other):
                return compare(self.item, other.item) < 0
            def __gt__(self, other):
                return compare(self.item, other.item) > 0
            def __eq__(self, other):
                return compare(self.item, other.item) == 0
            def __le__(self, other):
                return compare(self.item, other.item) <= 0
            def __ge__(self, other):
                return compare(self.item, other.item) >= 0
        return Key

    def total_ordering(cls):
        has = lambda name: name in vars(cls)
        if has("__lt__"):
            if not has("__le__"):
                cls.__le__ = lambda self, other: self < other or self == other
            if not has("__gt__"):
                cls.__gt__ = lambda self, other: not (self < other or self == other)
            if not has("__ge__"):
                cls.__ge__ = lambda self, other: not self < other
        elif has("__gt__"):
            if not has("__ge__"):
                cls.__ge__ = lambda self, other: self > other or self == other
            if not has("__lt__"):
                cls.__lt__ = lambda self, other: not (self > other or self == other)
            if not has("__le__"):
                cls.__le__ = lambda self, other: not self > other
        else:
            raise ValueError("must define at least one ordering operation: < > <= >=")
        return cls

    def cached_property(function):
        name = function.__name__
        def getter(self):
            store = vars(self)
            if "__cached_" + name not in store:
                setattr(self, "__cached_" + name, function(self))
            return getattr(self, "__cached_" + name)
        return property(getter)

    return __pymodule__("functools", reduce=reduce, partial=partial, wraps=wraps, update_wrapper=update_wrapper, lru_cache=lru_cache, cache=cache, cmp_to_key=cmp_to_key, total_ordering=total_ordering, cached_property=cached_property)

__module_functools = __load_functools()
)py";