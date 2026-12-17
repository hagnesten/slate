#include "script/py_modules/py_dataclasses/py_dataclasses.h"

const char* const script::py_dataclasses_source = R"py(
def __load_dataclasses():
    copy = __module_copy
    typing = __module_typing
    class _MissingType:
        def __repr__(self):
            return "MISSING"
    MISSING = _MissingType()
    class _KwOnlyType:
        def __repr__(self):
            return "KW_ONLY"
    KW_ONLY = _KwOnlyType()
    class FrozenInstanceError(AttributeError):
        pass
    class InitVar:
        def __init__(self, type):
            self.type = type
        def __repr__(self):
            return "dataclasses.InitVar[%s]" % __type_repr(self.type)
        @classmethod
        def __class_getitem__(cls, type):
            return InitVar(type)
    class Field:
        def __init__(self, default, default_factory, init, repr, hash, compare, metadata, kw_only):
            self.name = None
            self.type = None
            self.default = default
            self.default_factory = default_factory
            self.init = init
            self.repr = repr
            self.hash = hash
            self.compare = compare
            self.metadata = dict(metadata) if metadata else {}
            self.kw_only = kw_only
            self._kind = "field"
        def __repr__(self):
            return "Field(name=%r,type=%r,default=%r,default_factory=%r,init=%r,repr=%r,hash=%r,compare=%r,metadata=%r,kw_only=%r,_field_type=%s)" % (self.name, self.type, self.default, self.default_factory, self.init, self.repr, self.hash, self.compare, self.metadata, self.kw_only, "_FIELD" if self._kind == "field" else "_FIELD_CLASSVAR" if self._kind == "classvar" else "_FIELD_INITVAR")
        def __set_name__(self, owner, name):
            pass
    def field(*, default=MISSING, default_factory=MISSING, init=True, repr=True, hash=None, compare=True, metadata=None, kw_only=MISSING):
        if default is not MISSING and default_factory is not MISSING:
            raise ValueError("cannot specify both default and default_factory")
        return Field(default, default_factory, init, repr, hash, compare, metadata, kw_only)
    def _annotations(cls):
        stored = vars(cls).get("__annotations__", {})
        found = {}
        for name, value in stored.items():
            if callable(value) and getattr(value, "__name__", "") == "__annotate__":
                thunk = value
                try:
                    value = thunk()
                except NameError:
                    value = getattr(thunk, "__forward__", name)
            found[name] = value
        return found
    def _is_classvar(kind):
        if kind is typing.ClassVar:
            return True
        if getattr(kind, "_name", None) == "ClassVar":
            return True
        return isinstance(kind, str) and (kind.startswith("ClassVar") or kind.startswith("typing.ClassVar"))
    def _is_initvar(kind):
        return isinstance(kind, InitVar) or kind is InitVar or (isinstance(kind, str) and kind.startswith("InitVar"))
    def _listed(names):
        quoted = ["'" + name + "'" for name in names]
        if len(quoted) == 1:
            return quoted[0]
        if len(quoted) == 2:
            return quoted[0] + " and " + quoted[1]
        return ", ".join(quoted[:-1]) + ", and " + quoted[-1]
    def _make_init(cls, chosen, frozen, has_post):
        qual = cls.__qualname__
        positional = [each for each in chosen if each.init and not each.kw_only]
        keywords = [each for each in chosen if each.init and each.kw_only]
        named = {each.name for each in chosen if each.init}
        required = [each for each in positional if each.default is MISSING and each.default_factory is MISSING]
        def __init__(self, *args, **kwargs):
            if len(args) > len(positional):
                low = len(required) + 1
                high = len(positional) + 1
                given = len(args) + 1
                if low == high:
                    raise TypeError("%s.__init__() takes %d positional argument%s but %d were given" % (qual, high, "" if high == 1 else "s", given))
                raise TypeError("%s.__init__() takes from %d to %d positional arguments but %d were given" % (qual, low, high, given))
            values = {}
            for each, value in zip(positional, args):
                values[each.name] = value
            for key, value in kwargs.items():
                if key not in named:
                    raise TypeError("%s.__init__() got an unexpected keyword argument '%s'" % (qual, key))
                if key in values:
                    raise TypeError("%s.__init__() got multiple values for argument '%s'" % (qual, key))
                values[key] = value
            missing = [each.name for each in positional if each.name not in values and each.default is MISSING and each.default_factory is MISSING]
            if missing:
                raise TypeError("%s.__init__() missing %d required positional argument%s: %s" % (qual, len(missing), "" if len(missing) == 1 else "s", _listed(missing)))
            missing = [each.name for each in keywords if each.name not in values and each.default is MISSING and each.default_factory is MISSING]
            if missing:
                raise TypeError("%s.__init__() missing %d required keyword-only argument%s: %s" % (qual, len(missing), "" if len(missing) == 1 else "s", _listed(missing)))
            extras = []
            for each in chosen:
                if each.name in values:
                    value = values[each.name]
                elif each.default_factory is not MISSING:
                    value = each.default_factory()
                elif each.default is not MISSING:
                    value = each.default
                else:
                    continue
                if each._kind == "initvar":
                    extras.append(value)
                    continue
                if frozen:
                    object.__setattr__(self, each.name, value)
                else:
                    setattr(self, each.name, value)
            if has_post:
                self.__post_init__(*extras)
        __init__.__qualname__ = qual + ".__init__"
        return __init__
    def _process(cls, init, repr, eq, order, unsafe_hash, frozen, match_args, kw_only, slots):
        collected = {}
        for base in reversed(cls.__mro__[1:]):
            for each in getattr(base, "__dataclass_fields__", {}).values():
                collected[each.name] = each
        notes = _annotations(cls)
        keyword_mode = kw_only
        own = []
        for name, kind in notes.items():
            if kind is KW_ONLY or (isinstance(kind, str) and kind in ("KW_ONLY", "dataclasses.KW_ONLY")):
                keyword_mode = True
                continue
            default = vars(cls).get(name, MISSING)
            made = default if isinstance(default, Field) else field(default=default)
            made.name = name
            made.type = kind
            if made.kw_only is MISSING:
                made.kw_only = keyword_mode
            if _is_classvar(kind):
                made._kind = "classvar"
            elif _is_initvar(kind):
                made._kind = "initvar"
            if made._kind == "field" and made.default is not MISSING and isinstance(made.default, (list, dict, set)):
                raise ValueError("mutable default %r for field %s is not allowed: use default_factory" % (type(made.default), name))
            if isinstance(default, Field):
                if made.default is MISSING:
                    try:
                        delattr(cls, name)
                    except AttributeError:
                        pass
                else:
                    setattr(cls, name, made.default)
            collected[name] = made
            own.append(made)
        chosen = [each for each in collected.values() if each._kind != "classvar"]
        seen_default = None
        for each in chosen:
            if not each.init or each.kw_only:
                continue
            if each.default is MISSING and each.default_factory is MISSING:
                if seen_default is not None:
                    raise TypeError("non-default argument %r follows default argument %r" % (each.name, seen_default))
            else:
                seen_default = each.name
        real = [each for each in chosen if each._kind == "field"]
        cls.__dataclass_fields__ = {each.name: each for each in collected.values()}
        cls.__dataclass_params__ = dict(init=init, repr=repr, eq=eq, order=order, unsafe_hash=unsafe_hash, frozen=frozen)
        if init and "__init__" not in vars(cls):
            cls.__init__ = _make_init(cls, chosen, frozen, hasattr(cls, "__post_init__"))
        if repr and "__repr__" not in vars(cls):
            shown = [each for each in real if each.repr]
            def __repr__(self):
                return type(self).__qualname__ + "(" + ", ".join(each.name + "=" + builtins_repr(getattr(self, each.name)) for each in shown) + ")"
            __repr__.__dataclass_repr__ = True
            cls.__repr__ = __repr__
        compared = [each for each in real if each.compare]
        def _values(self):
            return tuple(getattr(self, each.name) for each in compared)
        if eq and "__eq__" not in vars(cls):
            def __eq__(self, other):
                if other.__class__ is self.__class__:
                    return _values(self) == _values(other)
                return NotImplemented
            cls.__eq__ = __eq__
        if order:
            def _ordered(test):
                def method(self, other):
                    if other.__class__ is self.__class__:
                        return test(_values(self), _values(other))
                    return NotImplemented
                return method
            cls.__lt__ = _ordered(lambda a, b: a < b)
            cls.__le__ = _ordered(lambda a, b: a <= b)
            cls.__gt__ = _ordered(lambda a, b: a > b)
            cls.__ge__ = _ordered(lambda a, b: a >= b)
        hashed = [each for each in real if (each.compare if each.hash is None else each.hash)]
        explicit = "__hash__" in vars(cls)
        if unsafe_hash or (eq and frozen and not explicit):
            def __hash__(self):
                return hash(tuple(getattr(self, each.name) for each in hashed))
            cls.__hash__ = __hash__
        elif eq and not frozen and not explicit:
            cls.__hash__ = None
        if frozen:
            names = {each.name for each in real}
            def __setattr__(self, name, value):
                if type(self) is cls or name in names:
                    raise FrozenInstanceError("cannot assign to field %r" % (name,))
                object.__setattr__(self, name, value)
            def __delattr__(self, name):
                if type(self) is cls or name in names:
                    raise FrozenInstanceError("cannot delete field %r" % (name,))
                object.__delattr__(self, name)
            cls.__setattr__ = __setattr__
            cls.__delattr__ = __delattr__
        if match_args and "__match_args__" not in vars(cls):
            cls.__match_args__ = tuple(each.name for each in chosen if each.init and not each.kw_only and each._kind == "field")
        return cls
    builtins_repr = repr
    def dataclass(cls=None, /, *, init=True, repr=True, eq=True, order=False, unsafe_hash=False, frozen=False, match_args=True, kw_only=False, slots=False, weakref_slot=False):
        def wrap(target):
            return _process(target, init, repr, eq, order, unsafe_hash, frozen, match_args, kw_only, slots)
        if cls is None:
            return wrap
        return wrap(cls)
    def fields(class_or_instance):
        found = getattr(class_or_instance, "__dataclass_fields__", None)
        if found is None:
            raise TypeError("must be called with a dataclass type or instance")
        return tuple(each for each in found.values() if each._kind == "field")
    def is_dataclass(obj):
        cls = obj if isinstance(obj, type) else type(obj)
        return hasattr(cls, "__dataclass_fields__")
    def _convert(obj, factory, as_tuple):
        if is_dataclass(obj) and not isinstance(obj, type):
            parts = [(each.name, _convert(getattr(obj, each.name), factory, as_tuple)) for each in fields(obj)]
            return factory([value for name, value in parts]) if as_tuple else factory(parts)
        if isinstance(obj, tuple) and hasattr(obj, "_fields"):
            return type(obj)(*[_convert(each, factory, as_tuple) for each in obj])
        if isinstance(obj, (list, tuple)):
            return type(obj)(_convert(each, factory, as_tuple) for each in obj)
        if isinstance(obj, dict):
            return type(obj)((_convert(key, factory, as_tuple), _convert(value, factory, as_tuple)) for key, value in obj.items())
        return copy.deepcopy(obj)
    def asdict(obj, *, dict_factory=dict):
        if not is_dataclass(obj) or isinstance(obj, type):
            raise TypeError("asdict() should be called on dataclass instances")
        return _convert(obj, dict_factory, False)
    def astuple(obj, *, tuple_factory=tuple):
        if not is_dataclass(obj) or isinstance(obj, type):
            raise TypeError("astuple() should be called on dataclass instances")
        return _convert(obj, tuple_factory, True)
    def replace(obj, /, **changes):
        if not is_dataclass(obj) or isinstance(obj, type):
            raise TypeError("replace() should be called on dataclass instances")
        for each in type(obj).__dataclass_fields__.values():
            if each._kind == "classvar":
                continue
            if not each.init:
                if each.name in changes:
                    raise ValueError("field %s is declared with init=False, it cannot be specified with replace()" % each.name)
                continue
            if each.name not in changes:
                if each._kind == "initvar" and each.default is MISSING:
                    raise TypeError("InitVar %r must be specified with replace()" % each.name)
                if each._kind == "field":
                    changes[each.name] = getattr(obj, each.name)
        return type(obj)(**changes)
    def make_dataclass(cls_name, fields, *, bases=(), namespace=None, init=True, repr=True, eq=True, order=False, unsafe_hash=False, frozen=False, match_args=True, kw_only=False, slots=False, weakref_slot=False, module=None):
        body = dict(namespace or {})
        notes = {}
        for item in fields:
            if isinstance(item, str):
                notes[item] = "typing.Any"
            elif len(item) == 2:
                notes[item[0]] = item[1]
            else:
                notes[item[0]] = item[1]
                body[item[0]] = item[2]
        body["__annotations__"] = notes
        made = type(cls_name, bases, body)
        return dataclass(made, init=init, repr=repr, eq=eq, order=order, unsafe_hash=unsafe_hash, frozen=frozen, match_args=match_args, kw_only=kw_only, slots=slots)
    return __pymodule__("dataclasses", dataclass=dataclass, field=field, Field=Field, fields=fields, asdict=asdict, astuple=astuple, replace=replace, is_dataclass=is_dataclass, make_dataclass=make_dataclass, FrozenInstanceError=FrozenInstanceError, InitVar=InitVar, KW_ONLY=KW_ONLY, MISSING=MISSING)

__module_dataclasses = __load_dataclasses()
)py";