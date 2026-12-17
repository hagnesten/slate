#include "script/py_modules/py_abc/py_abc.h"

const char* const script::py_abc_source = R"py(
def __load_abc():
    _token = [0]
    def abstractmethod(function):
        function.__isabstractmethod__ = True
        return function
    def abstractclassmethod(function):
        function.__isabstractmethod__ = True
        return classmethod(function)
    def abstractstaticmethod(function):
        function.__isabstractmethod__ = True
        return staticmethod(function)
    def abstractproperty(function):
        function.__isabstractmethod__ = True
        return property(function)
    def _abstract(value):
        return getattr(value, "__isabstractmethod__", False) is True
    class ABCMeta(type):
        def __new__(mcls, name, bases, namespace, **kwargs):
            cls = super().__new__(mcls, name, bases, namespace, **kwargs)
            found = [key for key, value in namespace.items() if _abstract(value)]
            for base in bases:
                for key in getattr(base, "__abstractmethods__", ()):
                    if key not in found and _abstract(getattr(cls, key, None)):
                        found.append(key)
            cls.__abstractmethods__ = frozenset(found)
            cls._abc_registry = []
            cls._abc_children = []
            for base in bases:
                children = getattr(base, "_abc_children", None)
                if children is not None:
                    children.append(cls)
            return cls
        def __call__(cls, *args, **kwargs):
            missing = sorted(cls.__abstractmethods__)
            if missing:
                raise TypeError("Can't instantiate abstract class %s without an implementation for abstract method%s %s" % (cls.__name__, "s" if len(missing) > 1 else "", ", ".join("'%s'" % key for key in missing)))
            return super().__call__(*args, **kwargs)
        def register(cls, subclass):
            if not isinstance(subclass, type):
                raise TypeError("Can only register classes")
            if subclass not in cls._abc_registry:
                cls._abc_registry.append(subclass)
            _token[0] += 1
            return subclass
        def __instancecheck__(cls, instance):
            return cls.__subclasscheck__(type(instance))
        def __subclasscheck__(cls, subclass):
            if not isinstance(subclass, type):
                raise TypeError("issubclass() arg 1 must be a class")
            if subclass is cls or cls in getattr(subclass, "__mro__", ()):
                return True
            hook = getattr(cls, "__subclasshook__", None)
            if hook is not None:
                answer = hook(subclass)
                if answer is not NotImplemented:
                    return bool(answer)
            for registered in cls._abc_registry:
                if registered is subclass or issubclass(subclass, registered):
                    return True
            for child in cls._abc_children:
                if issubclass(subclass, child):
                    return True
            return False
    class ABC(metaclass=ABCMeta):
        pass
    def get_cache_token():
        return _token[0]
    def update_abstractmethods(cls):
        if not hasattr(cls, "__abstractmethods__"):
            return cls
        found = [key for key in dir(cls) if _abstract(getattr(cls, key, None))]
        cls.__abstractmethods__ = frozenset(found)
        return cls
    return __pymodule__("abc", ABCMeta=ABCMeta, ABC=ABC, abstractmethod=abstractmethod, abstractclassmethod=abstractclassmethod, abstractstaticmethod=abstractstaticmethod, abstractproperty=abstractproperty, get_cache_token=get_cache_token, update_abstractmethods=update_abstractmethods)

__module_abc = __load_abc()
)py";

const char* const script::py_collections_abc_source = R"py(
def __load_collections_abc():
    ABCMeta = __module_abc.ABCMeta
    abstractmethod = __module_abc.abstractmethod
    def _has(cls, *names):
        for name in names:
            if getattr(cls, name, None) is None:
                return NotImplemented
        return True
    def _hooked(names, holder):
        def hook(cls, subclass):
            if not holder or cls is not holder[0]:
                return NotImplemented
            return _has(subclass, *names)
        return classmethod(hook)
    def _make(name, bases, names, register=(), hooked=True):
        namespace = {}
        holder = []
        if hooked and names:
            namespace["__subclasshook__"] = _hooked(names, holder)
        for key in names:
            def stub(self, *args, **kwargs):
                raise NotImplementedError
            stub.__isabstractmethod__ = True
            namespace[key] = stub
        made = ABCMeta(name, bases, namespace)
        holder.append(made)
        made.__module__ = "collections.abc"
        for kind in register:
            made.register(kind)
        return made
    Hashable = _make("Hashable", (), ["__hash__"])
    Awaitable = _make("Awaitable", (), ["__await__"])
    Coroutine = _make("Coroutine", (Awaitable,), ["send", "throw", "close"], hooked=False)
    AsyncIterable = _make("AsyncIterable", (), ["__aiter__"])
    AsyncIterator = _make("AsyncIterator", (AsyncIterable,), ["__anext__", "__aiter__"])
    AsyncGenerator = _make("AsyncGenerator", (AsyncIterator,), ["asend", "athrow"], hooked=False)
    Iterable = _make("Iterable", (), ["__iter__"])
    Iterator = _make("Iterator", (Iterable,), ["__next__", "__iter__"])
    Reversible = _make("Reversible", (Iterable,), ["__reversed__", "__iter__"])
    Generator = _make("Generator", (Iterator,), ["send", "throw", "close", "__next__", "__iter__"])
    Sized = _make("Sized", (), ["__len__"])
    Container = _make("Container", (), ["__contains__"])
    Callable = _make("Callable", (), ["__call__"])
    Collection = _make("Collection", (Sized, Iterable, Container), ["__len__", "__iter__", "__contains__"])
    Buffer = _make("Buffer", (), ["__buffer__"], (bytes, bytearray))
    Set = _make("Set", (Collection,), [], (frozenset, set))
    MutableSet = _make("MutableSet", (Set,), [], (set,))
    Mapping = _make("Mapping", (Collection,), [], (dict,))
    MutableMapping = _make("MutableMapping", (Mapping,), [], (dict,))
    Sequence = _make("Sequence", (Reversible, Collection), [], (tuple, str, range, list, bytes, bytearray))
    MutableSequence = _make("MutableSequence", (Sequence,), [], (list, bytearray))
    ByteString = _make("ByteString", (Sequence,), [], (bytes, bytearray))
    MappingView = _make("MappingView", (Sized,), [])
    KeysView = _make("KeysView", (MappingView, Set), [])
    ItemsView = _make("ItemsView", (MappingView, Set), [])
    ValuesView = _make("ValuesView", (MappingView, Collection), [])
    def _sample():
        yield 1
    _generator = type(_sample())
    for kind in (Iterable, Iterator, Generator):
        kind.register(_generator)
    return __pymodule__("collections.abc", Hashable=Hashable, Awaitable=Awaitable, Coroutine=Coroutine, AsyncIterable=AsyncIterable, AsyncIterator=AsyncIterator, AsyncGenerator=AsyncGenerator, Iterable=Iterable, Iterator=Iterator, Reversible=Reversible, Generator=Generator, Sized=Sized, Container=Container, Callable=Callable, Collection=Collection, Buffer=Buffer, Set=Set, MutableSet=MutableSet, Mapping=Mapping, MutableMapping=MutableMapping, Sequence=Sequence, MutableSequence=MutableSequence, ByteString=ByteString, MappingView=MappingView, KeysView=KeysView, ItemsView=ItemsView, ValuesView=ValuesView)

__module_collections_abc = __load_collections_abc()
)py";