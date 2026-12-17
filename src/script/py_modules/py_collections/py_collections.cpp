#include "script/py_modules/py_collections/py_collections.h"

const char* const script::py_collections_source = R"py(
def __load_collections():
    class deque:
        def __init__(self, items=(), maxlen=None):
            self.maxlen = maxlen
            self._items = []
            for item in items:
                self.append(item)
        def append(self, item):
            self._items.append(item)
            if self.maxlen is not None and len(self._items) > self.maxlen:
                self._items.pop(0)
        def appendleft(self, item):
            self._items.insert(0, item)
            if self.maxlen is not None and len(self._items) > self.maxlen:
                self._items.pop()
        def pop(self):
            if not self._items:
                raise IndexError("pop from an empty deque")
            return self._items.pop()
        def popleft(self):
            if not self._items:
                raise IndexError("pop from an empty deque")
            return self._items.pop(0)
        def extend(self, items):
            for item in items:
                self.append(item)
        def extendleft(self, items):
            for item in items:
                self.appendleft(item)
        def rotate(self, n=1):
            if self._items:
                n = n % len(self._items)
                self._items = self._items[-n:] + self._items[:-n]
        def clear(self):
            self._items = []
        def count(self, item):
            return self._items.count(item)
        def remove(self, item):
            self._items.remove(item)
        def index(self, item):
            return self._items.index(item)
        def reverse(self):
            self._items.reverse()
        def copy(self):
            return deque(self._items, self.maxlen)
        def __len__(self):
            return len(self._items)
        def __getitem__(self, index):
            return self._items[index]
        def __setitem__(self, index, item):
            self._items[index] = item
        def __iter__(self):
            return iter(self._items)
        def __contains__(self, item):
            return item in self._items
        def __eq__(self, other):
            return isinstance(other, deque) and self._items == other._items
        def __bool__(self):
            return len(self._items) > 0
        def __repr__(self):
            if self.maxlen is None:
                return "deque(" + repr(self._items) + ")"
            return "deque(" + repr(self._items) + ", maxlen=" + str(self.maxlen) + ")"

    def _counter(items=None, **counts):
        made = {}
        if items is not None:
            if isinstance(items, dict):
                for key, value in items.items():
                    made[key] = made.get(key, 0) + value
            else:
                for item in items:
                    made[item] = made.get(item, 0) + 1
        for key, value in counts.items():
            made[key] = made.get(key, 0) + value
        return made

    class Counter:
        def __init__(self, items=None, **counts):
            self._data = _counter(items, **counts)
        def __getitem__(self, key):
            return self._data.get(key, 0)
        def __setitem__(self, key, value):
            self._data[key] = value
        def __delitem__(self, key):
            if key in self._data:
                del self._data[key]
        def __contains__(self, key):
            return key in self._data
        def __len__(self):
            return len(self._data)
        def __iter__(self):
            return iter(list(self._data))
        def __eq__(self, other):
            mine = {k: v for k, v in self._data.items() if v != 0}
            theirs = {k: v for k, v in (other._data if isinstance(other, Counter) else other).items() if v != 0}
            return mine == theirs
        def get(self, key, default=None):
            return self._data.get(key, default)
        def keys(self):
            return self._data.keys()
        def values(self):
            return self._data.values()
        def items(self):
            return self._data.items()
        def update(self, items=None, **counts):
            for key, value in _counter(items, **counts).items():
                self._data[key] = self._data.get(key, 0) + value
        def subtract(self, items=None, **counts):
            for key, value in _counter(items, **counts).items():
                self._data[key] = self._data.get(key, 0) - value
        def most_common(self, n=None):
            ranked = sorted(self._data.items(), key=lambda pair: pair[1], reverse=True)
            return ranked if n is None else ranked[:n]
        def elements(self):
            for key, value in self._data.items():
                for _ in range(value):
                    yield key
        def total(self):
            return sum(self._data.values())
        def copy(self):
            return Counter(self._data)
        def clear(self):
            self._data = {}
        def pop(self, key, *default):
            return self._data.pop(key, *default)
        def __add__(self, other):
            made = Counter()
            for key in list(self._data) + [k for k in other._data if k not in self._data]:
                value = self[key] + other[key]
                if value > 0:
                    made._data[key] = value
            return made
        def __sub__(self, other):
            made = Counter()
            for key in self._data:
                value = self[key] - other[key]
                if value > 0:
                    made._data[key] = value
            return made
        def __or__(self, other):
            made = Counter()
            for key in list(self._data) + [k for k in other._data if k not in self._data]:
                value = max(self[key], other[key])
                if value > 0:
                    made._data[key] = value
            return made
        def __and__(self, other):
            made = Counter()
            for key in self._data:
                value = min(self[key], other[key])
                if value > 0:
                    made._data[key] = value
            return made
        def __repr__(self):
            if not self._data:
                return "Counter()"
            ranked = sorted(self._data.items(), key=lambda pair: pair[1], reverse=True)
            return "Counter({" + ", ".join(repr(k) + ": " + repr(v) for k, v in ranked) + "})"

    class defaultdict:
        def __init__(self, default_factory=None, items=None, **extra):
            self.default_factory = default_factory
            self._data = dict(items) if items is not None else {}
            self._data.update(extra)
        def __getitem__(self, key):
            if key not in self._data:
                if self.default_factory is None:
                    raise KeyError(key)
                self._data[key] = self.default_factory()
            return self._data[key]
        def __setitem__(self, key, value):
            self._data[key] = value
        def __delitem__(self, key):
            del self._data[key]
        def __contains__(self, key):
            return key in self._data
        def __len__(self):
            return len(self._data)
        def __iter__(self):
            return iter(list(self._data))
        def __eq__(self, other):
            return self._data == (other._data if isinstance(other, defaultdict) else other)
        def get(self, key, default=None):
            return self._data.get(key, default)
        def keys(self):
            return self._data.keys()
        def values(self):
            return self._data.values()
        def items(self):
            return self._data.items()
        def pop(self, key, *default):
            return self._data.pop(key, *default)
        def setdefault(self, key, default=None):
            return self._data.setdefault(key, default)
        def update(self, *items, **extra):
            for group in items:
                self._data.update(group)
            self._data.update(extra)
        def copy(self):
            return defaultdict(self.default_factory, self._data)
        def __repr__(self):
            factory = "None" if self.default_factory is None else "<class '" + self.default_factory.__name__ + "'>"
            return "defaultdict(" + factory + ", " + repr(self._data) + ")"

    class OrderedDict(defaultdict):
        def __init__(self, items=None, **extra):
            defaultdict.__init__(self, None, items, **extra)
        def move_to_end(self, key, last=True):
            value = self._data.pop(key)
            if last:
                self._data[key] = value
            else:
                self._data = dict([(key, value)] + list(self._data.items()))
        def popitem(self, last=True):
            if not self._data:
                raise KeyError("dictionary is empty")
            key = list(self._data)[-1 if last else 0]
            return (key, self._data.pop(key))
        def copy(self):
            return OrderedDict(self._data)
        def __repr__(self):
            if not self._data:
                return "OrderedDict()"
            return "OrderedDict(" + repr(self._data) + ")"

    def namedtuple(typename, field_names, *, defaults=None, rename=False, module=None):
        if isinstance(field_names, str):
            field_names = field_names.replace(",", " ").split()
        fields = tuple(field_names)
        given_defaults = tuple(defaults) if defaults is not None else ()
        start = len(fields) - len(given_defaults)
        def __new__(cls, *args, **kwargs):
            values = list(args)
            if len(values) > len(fields):
                raise TypeError(typename + ".__new__() takes " + str(len(fields) + 1) + " positional arguments but " + str(len(values) + 1) + " were given")
            for name in kwargs:
                if name not in fields:
                    raise TypeError(typename + ".__new__() got an unexpected keyword argument '" + name + "'")
            missing = []
            for at, name in enumerate(fields):
                if at < len(args):
                    if name in kwargs:
                        raise TypeError(typename + ".__new__() got multiple values for argument '" + name + "'")
                    continue
                if name in kwargs:
                    values.append(kwargs[name])
                elif at >= start:
                    values.append(given_defaults[at - start])
                else:
                    missing.append(name)
            if missing:
                listed = " and ".join("'" + name + "'" for name in missing) if len(missing) <= 2 else ", ".join("'" + name + "'" for name in missing[:-1]) + ", and '" + missing[-1] + "'"
                raise TypeError(typename + ".__new__() missing " + str(len(missing)) + " required positional argument" + ("s" if len(missing) > 1 else "") + ": " + listed)
            return tuple.__new__(cls, values)
        def __repr__(self):
            return type(self).__name__ + "(" + ", ".join(name + "=" + repr(value) for name, value in zip(fields, self)) + ")"
        def _asdict(self):
            return dict(zip(fields, self))
        def _replace(self, **changes):
            for name in changes:
                if name not in fields:
                    raise TypeError("Got unexpected field names: " + repr(list(changes)))
            return type(self)(*[changes.get(name, value) for name, value in zip(fields, self)])
        def _make(cls, iterable):
            return tuple.__new__(cls, tuple(iterable))
        def __getnewargs__(self):
            return tuple(self)
        namespace = {"__new__": __new__, "__repr__": __repr__, "_asdict": _asdict, "_replace": _replace, "_make": classmethod(_make), "__getnewargs__": __getnewargs__, "_fields": fields, "_field_defaults": dict(zip(fields[start:], given_defaults)), "__slots__": (), "__match_args__": fields}
        for index, name in enumerate(fields):
            namespace[name] = property(lambda self, index=index: self[index])
        made = type(typename, (tuple,), namespace)
        made.__module__ = module if module is not None else "__main__"
        return made

    class ChainMap:
        def __init__(self, *maps):
            self.maps = list(maps) if maps else [{}]
        def __getitem__(self, key):
            for mapping in self.maps:
                if key in mapping:
                    return mapping[key]
            raise KeyError(key)
        def __setitem__(self, key, value):
            self.maps[0][key] = value
        def __contains__(self, key):
            return any(key in mapping for mapping in self.maps)
        def get(self, key, default=None):
            return self[key] if key in self else default
        def keys(self):
            seen = []
            for mapping in reversed(self.maps):
                for key in mapping:
                    if key not in seen:
                        seen.append(key)
            return seen
        def __iter__(self):
            return iter(self.keys())
        def __len__(self):
            return len(self.keys())
        def items(self):
            return [(key, self[key]) for key in self.keys()]
        def values(self):
            return [self[key] for key in self.keys()]
        def new_child(self, mapping=None):
            return ChainMap(mapping if mapping is not None else {}, *self.maps)
        @property
        def parents(self):
            return ChainMap(*self.maps[1:])
        def __repr__(self):
            return "ChainMap(" + ", ".join(repr(mapping) for mapping in self.maps) + ")"

    return __pymodule__("collections", deque=deque, Counter=Counter, defaultdict=defaultdict, OrderedDict=OrderedDict, namedtuple=namedtuple, ChainMap=ChainMap, abc=__module_collections_abc)

__module_collections = __load_collections()
)py";