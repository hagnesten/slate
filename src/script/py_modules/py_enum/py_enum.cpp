#include "script/py_modules/py_enum/py_enum.h"

const char* const script::py_enum_source = R"py(
def __load_enum():
    _unset = object()
    class auto:
        def __init__(self, value=_unset):
            self.value = value
        def __repr__(self):
            return "auto(" + ("_auto_null" if self.value is _unset else repr(self.value)) + ")"
    class member:
        def __init__(self, value):
            self.value = value
    class nonmember:
        def __init__(self, value):
            self.value = value
    def _is_member(name, value):
        if isinstance(value, member):
            return True
        if isinstance(value, nonmember):
            return False
        if name.startswith("_") or callable(value) or isinstance(value, type):
            return isinstance(value, auto)
        return True
    def _data_type(bases):
        for base in bases:
            for kind in (int, str, float, bytes, tuple):
                if base is kind or issubclass(base, kind):
                    return kind
        return object
    class EnumType(type):
        def __new__(metacls, cls, bases, classdict, boundary=None, **kwds):
            names = [key for key, value in classdict.items() if _is_member(key, value)]
            values = {key: classdict[key] for key in names}
            for key in names:
                del classdict[key]
            maker = classdict.get("__new__")
            enum_class = super().__new__(metacls, cls, bases, classdict)
            enum_class._member_names_ = []
            enum_class._member_map_ = {}
            enum_class._value2member_map_ = {}
            enum_class._flag_mask_ = 0
            kind = _data_type(bases)
            enum_class._member_type_ = kind
            last = []
            for name in names:
                value = values[name]
                if isinstance(value, member):
                    value = value.value
                if isinstance(value, auto):
                    value = value.value if value.value is not _unset else enum_class._generate_next_value_(name, 1, len(enum_class._member_names_), last[:])
                args = value if isinstance(value, tuple) and kind is not tuple else (value,)
                if maker is not None:
                    made = maker(enum_class, *args)
                elif kind is object:
                    made = object.__new__(enum_class)
                else:
                    made = kind.__new__(enum_class, *args)
                if not hasattr(made, "_value_"):
                    made._value_ = value if kind is object else kind(*args)
                made._name_ = name
                made._sort_order_ = len(enum_class._member_names_)
                init = getattr(enum_class, "__init__", None)
                if init is not None and init is not Enum.__init__ and kind is object:
                    init(made, *args)
                existing = None
                for other in enum_class._member_map_.values():
                    if other._value_ == made._value_:
                        existing = other
                        break
                if existing is not None:
                    enum_class._member_map_[name] = existing
                    setattr(enum_class, name, existing)
                    continue
                if issubclass(enum_class, Flag) and isinstance(made._value_, int):
                    enum_class._flag_mask_ = enum_class._flag_mask_ | made._value_
                    if made._value_ & (made._value_ - 1) == 0 and made._value_:
                        enum_class._member_names_.append(name)
                    else:
                        enum_class._member_names_.append(name)
                        made._sort_order_ = -1
                else:
                    enum_class._member_names_.append(name)
                enum_class._member_map_[name] = made
                try:
                    enum_class._value2member_map_[made._value_] = made
                except TypeError:
                    pass
                setattr(enum_class, name, made)
                last.append(value)
            return enum_class
        def __call__(cls, value, names=None, *, module=None, qualname=None, type=None, start=1, boundary=None):
            if names is None:
                return cls._lookup_(value)
            if isinstance(names, str):
                names = names.replace(",", " ").split()
            namespace = {}
            if isinstance(names, dict):
                namespace.update(names)
            else:
                for index, item in enumerate(names):
                    if isinstance(item, str):
                        namespace[item] = cls._generate_next_value_(item, start, index, list(namespace.values()))
                    else:
                        namespace[item[0]] = item[1]
            bases = (cls,) if type is None else (type, cls)
            return EnumType.__new__(EnumType, value, bases, namespace)
        def __iter__(cls):
            return iter([cls._member_map_[name] for name in cls._member_names_ if getattr(cls._member_map_[name], "_sort_order_", 0) >= 0])
        def __reversed__(cls):
            return iter(list(cls)[::-1])
        def __len__(cls):
            return len(list(cls))
        def __contains__(cls, value):
            if isinstance(value, cls):
                return True
            for item in cls._member_map_.values():
                if item._value_ == value:
                    return True
            return False
        def __getitem__(cls, name):
            return cls._member_map_[name]
        def __bool__(cls):
            return True
        def __repr__(cls):
            if issubclass(cls, Flag):
                return "<flag %r>" % cls.__name__
            return "<enum %r>" % cls.__name__
        @property
        def __members__(cls):
            return dict(cls._member_map_)
    class Enum(metaclass=EnumType):
        @classmethod
        def _lookup_(cls, value):
            if isinstance(value, cls):
                return value
            try:
                found = cls._value2member_map_.get(value)
            except TypeError:
                found = None
            if found is None:
                for item in cls._member_map_.values():
                    if item._value_ == value:
                        found = item
                        break
            if found is not None:
                return found
            found = cls._missing_(value)
            if isinstance(found, cls):
                return found
            if found is not None:
                raise TypeError("error in %s._missing_: returned %r instead of None or a valid member" % (cls.__name__, found))
            raise ValueError("%r is not a valid %s" % (value, cls.__qualname__))
        @classmethod
        def _missing_(cls, value):
            return None
        @staticmethod
        def _generate_next_value_(name, start, count, last_values):
            if not last_values:
                return start
            try:
                return max(last_values) + 1
            except TypeError:
                return last_values[-1] + 1
        def __init__(self, *args, **kwargs):
            pass
        @property
        def name(self):
            return self._name_
        @property
        def value(self):
            return self._value_
        def __repr__(self):
            return "<%s.%s: %r>" % (type(self).__name__, self._name_, self._value_)
        def __str__(self):
            return "%s.%s" % (type(self).__name__, self._name_)
        def __format__(self, spec):
            return format(str(self), spec)
        def __hash__(self):
            return hash(self._name_)
        def __copy__(self):
            return self
        def __deepcopy__(self, memo):
            return self
        def __reduce_ex__(self, protocol):
            return (type(self), (self._value_,))
    class ReprEnum(Enum):
        pass
    class IntEnum(int, ReprEnum):
        def __str__(self):
            return str(self._value_)
        def __format__(self, spec):
            return format(self._value_, spec)
        def __hash__(self):
            return hash(self._value_)
        def __repr__(self):
            return "<%s.%s: %r>" % (type(self).__name__, self._name_, self._value_)
    class StrEnum(str, ReprEnum):
        def __str__(self):
            return self._value_
        def __format__(self, spec):
            return format(self._value_, spec)
        def __hash__(self):
            return hash(self._value_)
        @staticmethod
        def _generate_next_value_(name, start, count, last_values):
            return name.lower()
    class Flag(Enum):
        @staticmethod
        def _generate_next_value_(name, start, count, last_values):
            if not last_values:
                return start
            high = max(last_values)
            return 1 << high.bit_length() if high > 0 else 1
        @classmethod
        def _missing_(cls, value):
            if not isinstance(value, int):
                raise ValueError("%r is not a valid %s" % (value, cls.__qualname__))
            if value < 0:
                value = value & cls._flag_mask_
            if not issubclass(cls, int) and value & ~cls._flag_mask_:
                raise ValueError("%r is not a valid %s" % (value, cls.__qualname__))
            pseudo = int.__new__(cls, value) if issubclass(cls, int) else object.__new__(cls)
            pseudo._value_ = value
            pseudo._sort_order_ = -1
            parts = [item._name_ for item in sorted(cls, key=lambda item: item._value_) if item._value_ and item._value_ & value == item._value_]
            rest = value
            for item in cls:
                if item._value_ & value == item._value_:
                    rest = rest & ~item._value_
            if rest and issubclass(cls, int):
                parts.append(hex(rest) if False else str(rest))
            pseudo._name_ = "|".join(parts) if parts else None
            cls._value2member_map_[value] = pseudo
            return pseudo
        def __repr__(self):
            if self._name_ is None:
                return "<%s: %r>" % (type(self).__name__, self._value_)
            return "<%s.%s: %r>" % (type(self).__name__, self._name_, self._value_)
        def __str__(self):
            if self._name_ is None:
                return "%s(%r)" % (type(self).__name__, self._value_)
            return "%s.%s" % (type(self).__name__, self._name_)
        def __bool__(self):
            return bool(self._value_)
        def __contains__(self, other):
            if not isinstance(other, type(self)):
                raise TypeError("unsupported operand type(s) for 'in': %r and %r" % (type(other).__qualname__, type(self).__qualname__))
            return other._value_ & self._value_ == other._value_
        def __iter__(self):
            return iter([item for item in sorted(type(self), key=lambda item: item._value_) if item._value_ and item._value_ & self._value_ == item._value_])
        def __len__(self):
            return len(list(self))
        def __or__(self, other):
            if isinstance(other, type(self)):
                other = other._value_
            elif not (isinstance(other, int) and issubclass(type(self), int)):
                return NotImplemented
            return type(self)(self._value_ | other)
        def __and__(self, other):
            if isinstance(other, type(self)):
                other = other._value_
            elif not (isinstance(other, int) and issubclass(type(self), int)):
                return NotImplemented
            return type(self)(self._value_ & other)
        def __xor__(self, other):
            if isinstance(other, type(self)):
                other = other._value_
            elif not (isinstance(other, int) and issubclass(type(self), int)):
                return NotImplemented
            return type(self)(self._value_ ^ other)
        __ror__ = __or__
        __rand__ = __and__
        __rxor__ = __xor__
        def __invert__(self):
            return type(self)(type(self)._flag_mask_ & ~self._value_)
        def __hash__(self):
            return hash(self._value_)
        def __eq__(self, other):
            if isinstance(other, Flag):
                return type(self) is type(other) and self._value_ == other._value_
            if isinstance(self, int) and isinstance(other, int):
                return self._value_ == other
            return NotImplemented
    class IntFlag(int, ReprEnum, Flag):
        def __str__(self):
            return str(self._value_)
        def __format__(self, spec):
            return format(self._value_, spec)
    def unique(enumeration):
        duplicates = [(name, item._name_) for name, item in enumeration.__members__.items() if name != item._name_]
        if duplicates:
            raise ValueError("duplicate values found in %r: %s" % (enumeration, ", ".join("%s -> %s" % pair for pair in duplicates)))
        return enumeration
    def global_enum(cls, update_str=False):
        def shown(self):
            module = type(self).__module__.split(".")[-1]
            if self._name_ is None:
                return "%s.%s(%r)" % (module, type(self).__name__, self._value_)
            return "|".join("%s.%s" % (module, part) for part in self._name_.split("|"))
        def text(self):
            if self._name_ is None:
                return "%s(%r)" % (type(self).__name__, self._value_)
            return self._name_
        cls.__repr__ = shown
        if not issubclass(cls, ReprEnum) or update_str:
            cls.__str__ = text
        return cls
    EnumMeta = EnumType
    return __pymodule__("enum", Enum=Enum, IntEnum=IntEnum, StrEnum=StrEnum, Flag=Flag, IntFlag=IntFlag, ReprEnum=ReprEnum, EnumType=EnumType, EnumMeta=EnumMeta, auto=auto, unique=unique, member=member, nonmember=nonmember, global_enum=global_enum)

__module_enum = __load_enum()
)py";