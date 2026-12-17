#include "script/py_modules/py_typing/py_typing.h"

const char* const script::py_typing_source = R"py(
def __load_typing():
    abcs = __module_collections_abc
    collections = __module_collections
    Union = __UnionType
    GenericAlias = __GenericAlias
    ABCMeta = __module_abc.ABCMeta
    _overloads = {}
    def _show(item):
        if isinstance(item, list):
            return "[" + ", ".join(_show(each) for each in item) + "]"
        return __type_repr(item)
    class _Form:
        def __init__(self, name, getitem=None):
            self._name = name
            self._getitem = getitem
        def __repr__(self):
            return "typing." + self._name
        def __getitem__(self, params):
            if self._getitem is None:
                raise TypeError("typing.%s is not subscriptable" % self._name)
            return self._getitem(self, params)
        def __call__(self, *args, **kwargs):
            raise TypeError("Cannot instantiate typing.%s" % self._name)
        def __or__(self, other):
            return __union__(self, other)
        def __ror__(self, other):
            return __union__(other, self)
        def __mro_entries__(self, bases):
            raise TypeError("Cannot subclass typing.%s" % self._name)
    class _Alias:
        def __init__(self, origin, args, name=None, metadata=()):
            self.__origin__ = origin
            self.__args__ = args if isinstance(args, tuple) else (args,)
            self._name = name
            self.__metadata__ = metadata
            self.__parameters__ = tuple(each for each in self.__args__ if isinstance(each, TypeVar))
        def __repr__(self):
            if self._name == "Callable" and self.__args__:
                given = self.__args__[:-1]
                shown = "..." if len(given) == 1 and given[0] is Ellipsis else "[" + ", ".join(_show(each) for each in given) + "]"
                return "typing.Callable[%s, %s]" % (shown, _show(self.__args__[-1]))
            if self._name == "Literal":
                return "typing.Literal[" + ", ".join(repr(each) for each in self.__args__) + "]"
            if self._name == "Annotated":
                return "typing.Annotated[" + _show(self.__origin__) + ", " + ", ".join(repr(each) for each in self.__metadata__) + "]"
            head = "typing." + self._name if self._name else _show(self.__origin__)
            if not self.__args__:
                return head + "[()]"
            return head + "[" + ", ".join(_show(each) for each in self.__args__) + "]"
        def __call__(self, *args, **kwargs):
            if isinstance(self.__origin__, _Form):
                raise TypeError("Cannot instantiate " + repr(self))
            made = self.__origin__(*args, **kwargs)
            try:
                made.__orig_class__ = self
            except Exception:
                pass
            return made
        def __getitem__(self, params):
            if not isinstance(params, tuple):
                params = (params,)
            mapping = dict(zip(self.__parameters__, params))
            return _Alias(self.__origin__, tuple(mapping.get(each, each) for each in self.__args__), self._name, self.__metadata__)
        def __eq__(self, other):
            if not isinstance(other, _Alias):
                return NotImplemented
            return self.__origin__ == other.__origin__ and self.__args__ == other.__args__ and self.__metadata__ == other.__metadata__
        def __hash__(self):
            return hash((self._name, self.__args__))
        def __or__(self, other):
            return __union__(self, other)
        def __ror__(self, other):
            return __union__(other, self)
        def __mro_entries__(self, bases):
            if isinstance(self.__origin__, _Form):
                raise TypeError("Cannot subclass " + repr(self))
            return (self.__origin__,)
    class _Generic:
        def __init__(self, name, origin, arity=-1):
            self._name = name
            self.__origin__ = origin
            self._arity = arity
        def __repr__(self):
            return "typing." + self._name
        def __getitem__(self, params):
            if not isinstance(params, tuple):
                params = (params,)
            if self._name == "Callable" and len(params) == 2 and isinstance(params[0], list):
                params = tuple(params[0]) + (params[1],)
            elif self._name == "Callable" and len(params) == 2 and params[0] is Ellipsis:
                params = (Ellipsis, params[1])
            return _Alias(self.__origin__, params, self._name)
        def __call__(self, *args, **kwargs):
            return self.__origin__(*args, **kwargs)
        def __mro_entries__(self, bases):
            return (self.__origin__,)
        def __or__(self, other):
            return __union__(self, other)
        def __ror__(self, other):
            return __union__(other, self)
    def _optional(form, params):
        return __union__(params, None)
    def _wrapped(form, params):
        return _Alias(form, params, form._name)
    def _annotated(form, params):
        if not isinstance(params, tuple) or len(params) < 2:
            raise TypeError("Annotated[...] should be used with at least two arguments (a type and an annotation).")
        return _Alias(params[0], (params[0],), "Annotated", tuple(params[1:]))
    Any = _Form("Any")
    NoReturn = _Form("NoReturn")
    Never = _Form("Never")
    Self = _Form("Self")
    LiteralString = _Form("LiteralString")
    TypeAlias = _Form("TypeAlias")
    Optional = _Form("Optional", _optional)
    ClassVar = _Form("ClassVar", _wrapped)
    Final = _Form("Final", _wrapped)
    Literal = _Form("Literal", _wrapped)
    Required = _Form("Required", _wrapped)
    NotRequired = _Form("NotRequired", _wrapped)
    ReadOnly = _Form("ReadOnly", _wrapped)
    TypeGuard = _Form("TypeGuard", _wrapped)
    TypeIs = _Form("TypeIs", _wrapped)
    Unpack = _Form("Unpack", _wrapped)
    Concatenate = _Form("Concatenate", _wrapped)
    Annotated = _Form("Annotated", _annotated)
    List = _Generic("List", list)
    Dict = _Generic("Dict", dict)
    Set = _Generic("Set", set)
    FrozenSet = _Generic("FrozenSet", frozenset)
    Tuple = _Generic("Tuple", tuple)
    Type = _Generic("Type", type)
    Deque = _Generic("Deque", collections.deque)
    DefaultDict = _Generic("DefaultDict", collections.defaultdict)
    OrderedDict = _Generic("OrderedDict", collections.OrderedDict)
    Counter = _Generic("Counter", collections.Counter)
    ChainMap = _Generic("ChainMap", collections.ChainMap)
    Callable = _Generic("Callable", abcs.Callable)
    Iterable = _Generic("Iterable", abcs.Iterable)
    Iterator = _Generic("Iterator", abcs.Iterator)
    Generator = _Generic("Generator", abcs.Generator)
    Reversible = _Generic("Reversible", abcs.Reversible)
    Sequence = _Generic("Sequence", abcs.Sequence)
    MutableSequence = _Generic("MutableSequence", abcs.MutableSequence)
    Mapping = _Generic("Mapping", abcs.Mapping)
    MutableMapping = _Generic("MutableMapping", abcs.MutableMapping)
    AbstractSet = _Generic("AbstractSet", abcs.Set)
    MutableSet = _Generic("MutableSet", abcs.MutableSet)
    Collection = _Generic("Collection", abcs.Collection)
    Container = _Generic("Container", abcs.Container)
    Hashable = abcs.Hashable
    Sized = abcs.Sized
    Awaitable = _Generic("Awaitable", abcs.Awaitable)
    Coroutine = _Generic("Coroutine", abcs.Coroutine)
    AsyncIterable = _Generic("AsyncIterable", abcs.AsyncIterable)
    AsyncIterator = _Generic("AsyncIterator", abcs.AsyncIterator)
    AsyncGenerator = _Generic("AsyncGenerator", abcs.AsyncGenerator)
    KeysView = _Generic("KeysView", abcs.KeysView)
    ItemsView = _Generic("ItemsView", abcs.ItemsView)
    ValuesView = _Generic("ValuesView", abcs.ValuesView)
    MappingView = _Generic("MappingView", abcs.MappingView)
    class TypeVar:
        def __init__(self, name, *constraints, bound=None, covariant=False, contravariant=False, infer_variance=False, default=None):
            self.__name__ = name
            self.__constraints__ = constraints
            self.__bound__ = bound
            self.__covariant__ = covariant
            self.__contravariant__ = contravariant
            self.__infer_variance__ = infer_variance
            self.__default__ = default
        def __repr__(self):
            if self.__infer_variance__:
                return self.__name__
            return ("+" if self.__covariant__ else "-" if self.__contravariant__ else "~") + self.__name__
        def __or__(self, other):
            return __union__(self, other)
        def __ror__(self, other):
            return __union__(other, self)
    class ParamSpec:
        def __init__(self, name, *, bound=None, covariant=False, contravariant=False, default=None):
            self.__name__ = name
            self.args = _Form(name + ".args")
            self.kwargs = _Form(name + ".kwargs")
        def __repr__(self):
            return "~" + self.__name__
    class TypeVarTuple:
        def __init__(self, name, *, default=None):
            self.__name__ = name
        def __repr__(self):
            return self.__name__
        def __iter__(self):
            return iter([Unpack[self]])
    class ForwardRef:
        def __init__(self, arg, is_argument=True, module=None, *, is_class=False):
            self.__forward_arg__ = arg
        def __repr__(self):
            return "ForwardRef(%r)" % (self.__forward_arg__,)
        def __eq__(self, other):
            return isinstance(other, ForwardRef) and self.__forward_arg__ == other.__forward_arg__
        def __hash__(self):
            return hash(self.__forward_arg__)
    class Generic:
        @classmethod
        def __class_getitem__(cls, params):
            if not isinstance(params, tuple):
                params = (params,)
            if cls is Generic or cls is Protocol:
                return _Alias(cls, params, cls.__name__)
            return _Alias(cls, params)
        def __init_subclass__(cls, **kwargs):
            found = []
            for base in vars(cls).get("__orig_bases__", ()):
                for each in getattr(base, "__parameters__", ()):
                    if each not in found:
                        found.append(each)
            cls.__parameters__ = tuple(found)
    def _protocol_members(cls):
        names = []
        for base in cls.__mro__:
            if base is Protocol or base is Generic or base is object or not getattr(base, "_is_protocol", False):
                continue
            for name in list(vars(base)) + list(getattr(base, "__annotations__", {})):
                if name.startswith("_") or name in names:
                    continue
                names.append(name)
        return names
    class _ProtocolMeta(ABCMeta):
        def __new__(mcls, name, bases, namespace, **kwargs):
            cls = super().__new__(mcls, name, bases, namespace, **kwargs)
            cls._is_protocol = name == "Protocol" or any(base is Protocol for base in bases)
            return cls
        def __instancecheck__(cls, instance):
            if not getattr(cls, "_is_protocol", False) or cls is Protocol:
                return ABCMeta.__instancecheck__(cls, instance)
            if not getattr(cls, "_is_runtime_protocol", False):
                raise TypeError("Instance and class checks can only be used with @runtime_checkable protocols")
            if ABCMeta.__instancecheck__(cls, instance):
                return True
            for name in _protocol_members(cls):
                if not hasattr(instance, name):
                    return False
            return True
        def __subclasscheck__(cls, other):
            if getattr(cls, "_is_protocol", False) and cls is not Protocol and not getattr(cls, "_is_runtime_protocol", False):
                raise TypeError("Instance and class checks can only be used with @runtime_checkable protocols")
            if getattr(cls, "_is_protocol", False) and cls is not Protocol:
                for name in _protocol_members(cls):
                    if not hasattr(other, name):
                        return ABCMeta.__subclasscheck__(cls, other)
                return True
            return ABCMeta.__subclasscheck__(cls, other)
    class Protocol(Generic, metaclass=_ProtocolMeta):
        pass
    def runtime_checkable(cls):
        if not getattr(cls, "_is_protocol", False):
            raise TypeError("@runtime_checkable can be only applied to protocol classes, got %r" % (cls,))
        cls._is_runtime_protocol = True
        return cls
    class _NamedTupleMeta(type):
        def __new__(mcls, typename, bases, namespace, **kwargs):
            if namespace.get("_root", False):
                return super().__new__(mcls, typename, bases, namespace)
            notes = namespace.get("__annotations__", {})
            fields = list(notes)
            defaults = []
            for name in fields:
                if name in namespace:
                    defaults.append(namespace[name])
                elif defaults:
                    raise TypeError("Non-default namedtuple field %s cannot follow default field%s %s" % (name, "s" if len(defaults) > 1 else "", ", ".join(fields[fields.index(name) - len(defaults):fields.index(name)])))
            made = collections.namedtuple(typename, fields, defaults=defaults)
            for key, value in namespace.items():
                if key not in fields and key not in ("__annotations__", "_root", "__orig_bases__", "__qualname__"):
                    setattr(made, key, value)
            made.__annotations__ = notes
            return made
    class _NamedTupleRoot(metaclass=_NamedTupleMeta):
        _root = True
    class _NamedTupleFactory:
        def __call__(self, typename, fields=None, **kwargs):
            if fields is None:
                fields = list(kwargs.items())
            made = collections.namedtuple(typename, [name for name, kind in fields])
            made.__annotations__ = dict(fields)
            return made
        def __mro_entries__(self, bases):
            return (_NamedTupleRoot,)
        def __repr__(self):
            return "<function NamedTuple>"
    NamedTuple = _NamedTupleFactory()
    class _TypedDictMeta(type):
        def __new__(mcls, name, bases, namespace, total=True, **kwargs):
            notes = {}
            for base in bases:
                notes.update(getattr(base, "__annotations__", {}))
            notes.update(namespace.get("__annotations__", {}))
            made = super().__new__(mcls, name, tuple(base for base in bases if base is not _TypedDictRoot), namespace)
            made.__annotations__ = notes
            made.__total__ = total
            made.__required_keys__ = frozenset(notes) if total else frozenset()
            made.__optional_keys__ = frozenset() if total else frozenset(notes)
            return made
        def __call__(cls, *args, **kwargs):
            return dict(*args, **kwargs)
        def __subclasscheck__(cls, other):
            raise TypeError("TypedDict does not support instance and class checks")
        def __instancecheck__(cls, other):
            raise TypeError("TypedDict does not support instance and class checks")
    class _TypedDictRoot(metaclass=_TypedDictMeta):
        pass
    class _TypedDictFactory:
        def __call__(self, typename, fields=None, *, total=True, **kwargs):
            namespace = {"__annotations__": dict(fields or {})}
            return _TypedDictMeta(typename, (), namespace, total=total)
        def __mro_entries__(self, bases):
            return (_TypedDictRoot,)
    TypedDict = _TypedDictFactory()
    def is_typeddict(tp):
        return isinstance(tp, _TypedDictMeta)
    class NewType:
        def __init__(self, name, tp):
            self.__name__ = name
            self.__qualname__ = name
            self.__supertype__ = tp
            self.__module__ = "__main__"
        def __call__(self, value):
            return value
        def __repr__(self):
            return self.__module__ + "." + self.__qualname__
        def __or__(self, other):
            return __union__(self, other)
    def cast(typ, value):
        return value
    def assert_type(value, typ):
        return value
    def assert_never(arg):
        raise AssertionError("Expected code to be unreachable, but got: %r" % (arg,))
    def reveal_type(obj):
        return obj
    def _overload_dummy(*args, **kwargs):
        raise NotImplementedError("You should not call an overloaded function. A series of @typing.overload-decorated functions outside a stub module should always be followed by an implementation that is not @typing.overload-decorated.")
    def overload(func):
        _overloads.setdefault(getattr(func, "__qualname__", func.__name__), []).append(func)
        return _overload_dummy
    def get_overloads(func):
        return list(_overloads.get(getattr(func, "__qualname__", func.__name__), []))
    def clear_overloads():
        _overloads.clear()
    def final(item):
        try:
            item.__final__ = True
        except Exception:
            pass
        return item
    def override(item):
        try:
            item.__override__ = True
        except Exception:
            pass
        return item
    def no_type_check(item):
        return item
    def type_check_only(item):
        return item
    def dataclass_transform(**kwargs):
        def apply(item):
            item.__dataclass_transform__ = kwargs
            return item
        return apply
    def get_origin(tp):
        if isinstance(tp, _Alias):
            if tp._name == "Annotated":
                return Annotated
            return tp.__origin__
        if isinstance(tp, GenericAlias):
            return tp.__origin__
        if isinstance(tp, Union):
            return Union
        if isinstance(tp, _Generic):
            return tp.__origin__
        if tp is Generic:
            return Generic
        return None
    def get_args(tp):
        if isinstance(tp, _Alias):
            if tp._name == "Annotated":
                return (tp.__origin__,) + tp.__metadata__
            if tp._name == "Callable" and tp.__args__:
                given = tp.__args__[:-1]
                return (Ellipsis if len(given) == 1 and given[0] is Ellipsis else list(given), tp.__args__[-1])
            return tp.__args__
        if isinstance(tp, (GenericAlias, Union)):
            return tp.__args__
        return ()
    def _resolve(text, namespace):
        text = text.strip()
        if "|" in text:
            parts = [_resolve(part, namespace) for part in text.split("|")]
            made = parts[0]
            for part in parts[1:]:
                made = __union__(made, part)
            return made
        if text.endswith("]") and "[" in text:
            head = text[:text.index("[")]
            inner = text[text.index("[") + 1:-1]
            pieces = []
            depth = 0
            current = ""
            for letter in inner:
                if letter == "[":
                    depth += 1
                elif letter == "]":
                    depth -= 1
                if letter == "," and depth == 0:
                    pieces.append(current)
                    current = ""
                else:
                    current += letter
            pieces.append(current)
            args = [_resolve(piece, namespace) for piece in pieces if piece.strip()]
            return _resolve(head, namespace)[tuple(args) if len(args) != 1 else args[0]]
        if text in ("None", "..."):
            return None if text == "None" else Ellipsis
        if text[:1] in ("'", '"'):
            return text[1:-1]
        parts = text.split(".")
        if parts[0] in namespace:
            found = namespace[parts[0]]
        elif parts[0] in _builtin_names:
            found = _builtin_names[parts[0]]
        else:
            raise NameError("name %r is not defined" % parts[0])
        for part in parts[1:]:
            found = getattr(found, part)
        return found
    _builtin_names = {"int": int, "str": str, "float": float, "bool": bool, "bytes": bytes, "list": list, "dict": dict, "set": set, "tuple": tuple, "frozenset": frozenset, "object": object, "type": type, "complex": float, "bytearray": bytearray}
    def get_type_hints(obj, globalns=None, localns=None, include_extras=False):
        namespace = dict(globals())
        namespace.update(_exports)
        if globalns:
            namespace.update(globalns)
        if localns:
            namespace.update(localns)
        found = {}
        if isinstance(obj, type):
            for base in reversed(getattr(obj, "__mro__", (obj,))):
                found.update(getattr(base, "__annotations__", {}) if isinstance(base, type) else {})
        else:
            found.update(getattr(obj, "__annotations__", {}))
        hints = {}
        for name, value in found.items():
            if value is None:
                value = type(None)
            if isinstance(value, str):
                value = _resolve(value, namespace)
            if isinstance(value, ForwardRef):
                value = _resolve(value.__forward_arg__, namespace)
            if not include_extras and isinstance(value, _Alias) and value._name == "Annotated":
                value = value.__origin__
            hints[name] = value
        return hints
    class IO:
        pass
    class TextIO(IO):
        pass
    class BinaryIO(IO):
        pass
    AnyStr = TypeVar("AnyStr", bytes, str)
    Text = str
    TYPE_CHECKING = False
    _exports = dict(Any=Any, NoReturn=NoReturn, Never=Never, Self=Self, LiteralString=LiteralString, TypeAlias=TypeAlias, Optional=Optional, Union=Union, ClassVar=ClassVar, Final=Final, Literal=Literal, Required=Required, NotRequired=NotRequired, ReadOnly=ReadOnly, TypeGuard=TypeGuard, TypeIs=TypeIs, Unpack=Unpack, Concatenate=Concatenate, Annotated=Annotated, List=List, Dict=Dict, Set=Set, FrozenSet=FrozenSet, Tuple=Tuple, Type=Type, Deque=Deque, DefaultDict=DefaultDict, OrderedDict=OrderedDict, Counter=Counter, ChainMap=ChainMap, Callable=Callable, Iterable=Iterable, Iterator=Iterator, Generator=Generator, Reversible=Reversible, Sequence=Sequence, MutableSequence=MutableSequence, Mapping=Mapping, MutableMapping=MutableMapping, AbstractSet=AbstractSet, MutableSet=MutableSet, Collection=Collection, Container=Container, Hashable=Hashable, Sized=Sized, Awaitable=Awaitable, Coroutine=Coroutine, AsyncIterable=AsyncIterable, AsyncIterator=AsyncIterator, AsyncGenerator=AsyncGenerator, KeysView=KeysView, ItemsView=ItemsView, ValuesView=ValuesView, MappingView=MappingView, TypeVar=TypeVar, ParamSpec=ParamSpec, TypeVarTuple=TypeVarTuple, ForwardRef=ForwardRef, Generic=Generic, Protocol=Protocol, runtime_checkable=runtime_checkable, NamedTuple=NamedTuple, TypedDict=TypedDict, is_typeddict=is_typeddict, NewType=NewType, cast=cast, assert_type=assert_type, assert_never=assert_never, reveal_type=reveal_type, overload=overload, get_overloads=get_overloads, clear_overloads=clear_overloads, final=final, override=override, no_type_check=no_type_check, type_check_only=type_check_only, dataclass_transform=dataclass_transform, get_origin=get_origin, get_args=get_args, get_type_hints=get_type_hints, IO=IO, TextIO=TextIO, BinaryIO=BinaryIO, AnyStr=AnyStr, Text=Text, TYPE_CHECKING=TYPE_CHECKING)
    return __pymodule__("typing", **_exports)

__module_typing = __load_typing()
)py";