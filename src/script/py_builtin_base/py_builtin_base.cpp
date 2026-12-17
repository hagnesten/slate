#include "script/py_builtin_base/py_builtin_base.h"
#include "script/py_class/py_class.h"
#include "script/py_meta/py_meta.h"
#include "script/py_extras/py_extras.h"
#include "base/strings/strings.h"

bool script::py_payload ( const value& one, value& out ) {
	if ( one.type != kind::INSTANCE || !one.ref || one.ref->role == py_role_super )
		return false;

	int32_t at = map_find_text ( *one.ref, "\x01value" );

	if ( at < 0 )
		return false;

	out = one.ref->items [ at ];

	return true;
}

int32_t script::py_builtin_kind ( const value& cls ) {
	if ( cls.type != kind::CLASS || !cls.ref )
		return -1;

	int32_t at = map_find_text ( *cls.ref, "\x01" "builtin" );

	return at >= 0 && cls.ref->items [ at ].type == kind::INT ? static_cast < int32_t > ( cls.ref->items [ at ].whole ) : -1;
}

bool script::py_builtin_layout ( int32_t kind_of ) {
	py which = static_cast < py > ( kind_of );

	return which == py::INT || which == py::FLOAT || which == py::STR || which == py::BYTES_TYPE || which == py::BYTEARRAY_TYPE || which == py::TUPLE || which == py::LIST || which == py::DICT || which == py::SET || which == py::FROZENSET;
}

bool script::py_builtin_mutable ( int32_t kind_of ) {
	py which = static_cast < py > ( kind_of );

	return which == py::LIST || which == py::DICT || which == py::SET || which == py::BYTEARRAY_TYPE;
}

bool script::py_builtin_has ( int32_t kind_of, const char* name ) {
	py which = static_cast < py > ( kind_of );
	bool number = which == py::INT || which == py::FLOAT;
	bool whole = which == py::INT;
	bool text = which == py::STR || which == py::BYTES_TYPE || which == py::BYTEARRAY_TYPE;
	bool sequence = text || which == py::TUPLE || which == py::LIST;
	bool group = which == py::SET || which == py::FROZENSET;
	bool container = sequence || group || which == py::DICT;
	bool hashable = number || which == py::STR || which == py::BYTES_TYPE || which == py::TUPLE || which == py::FROZENSET;
	bool changeable = which == py::LIST || which == py::DICT || which == py::BYTEARRAY_TYPE;
	const char* common [ 11 ] = { "__repr__", "__str__", "__format__", "__bool__", "__eq__", "__ne__", "__init__", "__lt__", "__le__", "__gt__", "__ge__" };
	const char* numeric [ 22 ] = { "__add__", "__radd__", "__sub__", "__rsub__", "__mul__", "__rmul__", "__truediv__", "__rtruediv__", "__floordiv__", "__rfloordiv__", "__mod__", "__rmod__", "__pow__", "__rpow__", "__neg__", "__pos__", "__abs__", "__int__", "__float__", "__round__", "__trunc__", "__divmod__" };
	const char* bits [ 12 ] = { "__index__", "__and__", "__rand__", "__or__", "__ror__", "__xor__", "__rxor__", "__lshift__", "__rlshift__", "__rshift__", "__rrshift__", "__invert__" };
	const char* sets [ 8 ] = { "__and__", "__rand__", "__or__", "__ror__", "__xor__", "__rxor__", "__sub__", "__rsub__" };

	for ( const char* each : common )
		if ( base::equal ( name, each ) )
			return true;

	if ( hashable && base::equal ( name, "__hash__" ) )
		return true;

	if ( container && ( base::equal ( name, "__len__" ) || base::equal ( name, "__iter__" ) || base::equal ( name, "__contains__" ) ) )
		return true;

	if ( ( sequence || which == py::DICT ) && base::equal ( name, "__getitem__" ) )
		return true;

	if ( changeable && ( base::equal ( name, "__setitem__" ) || base::equal ( name, "__delitem__" ) ) )
		return true;

	if ( ( which == py::LIST || which == py::DICT ) && base::equal ( name, "__reversed__" ) )
		return true;

	if ( number )
		for ( const char* each : numeric )
			if ( base::equal ( name, each ) )
				return true;

	if ( whole )
		for ( const char* each : bits )
			if ( base::equal ( name, each ) )
				return true;

	if ( group )
		for ( const char* each : sets )
			if ( base::equal ( name, each ) )
				return true;

	if ( sequence && ( base::equal ( name, "__add__" ) || base::equal ( name, "__mul__" ) || base::equal ( name, "__rmul__" ) ) )
		return true;

	if ( text && base::equal ( name, "__mod__" ) )
		return true;

	return which == py::DICT && ( base::equal ( name, "__or__" ) || base::equal ( name, "__ror__" ) );
}

script::value script::py_builtin_type ( machine& m, int32_t kind_of ) {
	return py_native ( *m.memory, static_cast < py > ( kind_of ), py_names [ kind_of ] );
}

bool script::py_call_named ( machine& m, const value& callee, const value* args, int32_t count, bool named, value& out ) {
	int32_t depth = m.frames.count ( );

	m.stack.push ( callee );

	for ( int32_t i = 0; i < count; i++ )
		m.stack.push ( args [ i ] );

	if ( !vm_call ( m, count, named ) )
		return false;

	if ( m.frames.count ( ) > depth && !vm_run ( m ) )
		return false;

	out = vm_pop ( m );

	return true;
}

bool script::py_payload_build ( machine& m, int32_t kind_of, const value* args, int32_t count, bool named, value& out ) {
	return py_call_named ( m, py_builtin_type ( m, kind_of ), args, count, named, out );
}

bool script::py_payload_new ( machine& m, const value& cls, const value* args, int32_t count, bool named, value& out ) {
	int32_t kind_of = py_builtin_kind ( cls );

	out.type = kind::INSTANCE;
	out.ref = heap_new ( *m.memory, kind::INSTANCE );
	out.ref->held = cls;

	if ( kind_of < 0 )
		return true;

	value payload;
	bool mutable_kind = py_builtin_mutable ( kind_of );

	if ( !py_payload_build ( m, kind_of, args, mutable_kind ? 0 : count, mutable_kind ? false : named, payload ) )
		return false;

	map_put ( *m.memory, *out.ref, "\x01value", payload );

	return true;
}

bool script::py_value_init ( machine& m, int32_t kind_of, const value& payload, const value* args, int32_t count, bool named ) {
	if ( kind_of < 0 || !py_builtin_mutable ( kind_of ) || !payload.ref )
		return true;

	value built;

	if ( !py_payload_build ( m, kind_of, args, count, named, built ) )
		return false;

	payload.ref->keys = built.ref->keys;
	payload.ref->items = built.ref->items;
	payload.ref->text = built.ref->text;

	return true;
}

bool script::py_payload_init ( machine& m, const value& self, const value* args, int32_t count, bool named ) {
	value payload;
	int32_t kind_of = self.type == kind::INSTANCE ? py_builtin_kind ( self.ref->held ) : -1;

	if ( !py_payload ( self, payload ) )
		return true;

	return py_value_init ( m, kind_of, payload, args, count, named );
}

bool script::py_payload_dunder ( machine& m, const value& self, const value& payload, const char* name, const value* args, int32_t count, bool named, value& out, bool& found ) {
	int32_t kind_of = self.type == kind::INSTANCE ? py_builtin_kind ( self.ref->held ) : -1;
	op how = op::NONE;

	if ( py_in_place_index ( name, how ) >= 0 ) {
		value target = payload;
		value other = count > 0 ? args [ 0 ] : make_none ( );
		value inner;

		if ( py_payload ( other, inner ) )
			other = inner;

		if ( !py_in_place ( m, how, target, other, out, found ) )
			return false;

		if ( found )
			out = self;

		return true;
	}

	if ( base::equal ( name, "__str__" ) && kind_of != static_cast < int32_t > ( py::STR ) ) {
		value repr;

		if ( py_class_find ( self.ref->held, "__repr__", repr ) && repr.type == kind::FUNCTION ) {
			found = true;

			return py_call_value ( m, repr, &self, 1, out );
		}
	}

	return py_value_dunder ( m, kind_of, payload, name, args, count, named, out, found );
}

int32_t script::py_kind_named ( const char* name ) {
	for ( int32_t i = 0; i < static_cast < int32_t > ( py::COUNT ); i++ )
		if ( py_builtin_layout ( i ) && base::equal ( py_names [ i ], name ) )
			return i;

	return -1;
}

bool script::py_type_new ( machine& m, py_args& given, value& out ) {
	if ( given.count < 1 || given.items [ 0 ].type != kind::CLASS ) {
		base::writer text;

		text.add ( "object.__new__(X): X is not a type object (" ).add ( given.count > 0 ? type_name_in ( given.items [ 0 ], style::PYTHON ) : "nothing" ).add ( ")" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( py_is_metaclass ( given.items [ 0 ] ) )
		return py_type_new_class ( m, given.items [ 0 ], given.items + 1, given.count - 1 + ( given.named ? 1 : 0 ), given.named != nullptr, out );

	return py_payload_new ( m, given.items [ 0 ], given.items + 1, given.count - 1 + ( given.named ? 1 : 0 ), given.named != nullptr, out );
}

bool script::py_object_dunder ( machine& m, const value& self, const char* name, const value* args, int32_t count, value& out, bool& found ) {
	found = true;
	out = make_none ( );

	if ( base::equal ( name, "__init__" ) || base::equal ( name, "__init_subclass__" ) )
		return true;

	if ( base::equal ( name, "__setattr__" ) || base::equal ( name, "__delattr__" ) ) {
		if ( self.type != kind::INSTANCE || count < 1 || args [ 0 ].type != kind::TEXT )
			return vm_raise ( m, "TypeError", "attribute name must be string" );

		if ( name [ 2 ] == 's' )
			return count > 1 && py_attribute_store ( m, self, args [ 0 ].ref->text.get ( ), args [ 1 ] );

		int32_t at = map_find_text ( *self.ref, args [ 0 ].ref->text.get ( ) );

		if ( at < 0 ) {
			base::writer text;

			text.add ( "'" ).add ( type_name_in ( self, style::PYTHON ) ).add ( "' object has no attribute '" ).add ( args [ 0 ].ref->text.get ( ) ).add ( "'" );

			return vm_raise ( m, "AttributeError", text.get ( ) );
		}

		self.ref->keys.remove_at ( at );
		self.ref->items.remove_at ( at );

		return true;
	}

	if ( base::equal ( name, "__getattribute__" ) ) {
		bool known = false;

		if ( count < 1 || args [ 0 ].type != kind::TEXT )
			return vm_raise ( m, "TypeError", "attribute name must be string" );

		if ( !py_attribute ( m, self, args [ 0 ].ref->text.get ( ), out, known ) )
			return false;

		if ( !known ) {
			base::writer text;

			text.add ( "'" ).add ( type_name_in ( self, style::PYTHON ) ).add ( "' object has no attribute '" ).add ( args [ 0 ].ref->text.get ( ) ).add ( "'" );

			return vm_raise ( m, "AttributeError", text.get ( ) );
		}

		return true;
	}

	if ( base::equal ( name, "__repr__" ) || base::equal ( name, "__str__" ) ) {
		base::writer shown;

		write_value ( self, shown, true );
		out = make_text ( *m.memory, shown.size ( ) ? shown.get ( ) : "", shown.size ( ) );

		return true;
	}

	if ( base::equal ( name, "__hash__" ) ) {
		uint64_t address = reinterpret_cast < uint64_t > ( self.ref );

		out = make_int ( static_cast < int64_t > ( ( address >> 4 ) | ( address << 60 ) ) );

		return true;
	}

	if ( base::equal ( name, "__eq__" ) || base::equal ( name, "__ne__" ) ) {
		bool same_object = count > 0 && args [ 0 ].type == self.type && args [ 0 ].ref == self.ref;

		out = same_object ? make_bool ( name [ 2 ] == 'e' ) : py_native ( *m.memory, py::NOT_IMPLEMENTED, "NotImplemented" );

		return true;
	}

	if ( base::equal ( name, "__format__" ) ) {
		base::writer shown;

		if ( count > 0 && args [ 0 ].type == kind::TEXT && args [ 0 ].ref->text.size > 0 ) {
			shown.add ( "unsupported format string passed to " ).add ( type_name_in ( self, style::PYTHON ) ).add ( ".__format__" );

			return vm_raise ( m, "TypeError", shown.get ( ) );
		}

		if ( !py_show ( m, self, shown, false ) )
			return false;

		out = make_text ( *m.memory, shown.size ( ) ? shown.get ( ) : "", shown.size ( ) );

		return true;
	}

	found = false;

	return true;
}

bool script::py_object_has ( const char* name ) {
	const char* names [ 10 ] = { "__init__", "__init_subclass__", "__setattr__", "__delattr__", "__getattribute__", "__repr__", "__str__", "__hash__", "__eq__", "__ne__" };

	for ( const char* each : names )
		if ( base::equal ( each, name ) )
			return true;

	return base::equal ( name, "__format__" );
}

bool script::py_type_dunder ( machine& m, py_args& given, value& out ) {
	const char* label = given.label ? given.label : "";
	int32_t dot = -1;

	for ( int32_t i = 0; label [ i ]; i++ )
		if ( label [ i ] == '.' )
			dot = i;

	base::writer type_name;

	type_name.add ( label, dot < 0 ? 0 : dot );

	const char* name = label + dot + 1;
	int32_t kind_of = py_kind_named ( type_name.size ( ) ? type_name.get ( ) : "" );
	bool found = false;

	if ( given.count < 1 ) {
		base::writer text;

		text.add ( "descriptor '" ).add ( name ).add ( "' of '" ).add ( type_name.size ( ) ? type_name.get ( ) : "object" ).add ( "' object needs an argument" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	value self = given.items [ 0 ];
	value payload = self;

	if ( base::equal ( name, "__call__" ) && self.type == kind::CLASS ) {
		m.skip_meta = true;

		return py_call_named ( m, self, given.items + 1, given.count - 1 + ( given.named ? 1 : 0 ), given.named != nullptr, out );
	}

	if ( kind_of >= 0 ) {
		py_payload ( self, payload );

		if ( !py_value_dunder ( m, kind_of, payload, name, given.items + 1, given.count - 1 + ( given.named ? 1 : 0 ), given.named != nullptr, out, found ) )
			return false;

		if ( found )
			return true;
	}

	if ( !py_object_dunder ( m, self, name, given.items + 1, given.count - 1, out, found ) )
		return false;

	if ( found )
		return true;

	base::writer text;

	text.add ( "type object '" ).add ( type_name.size ( ) ? type_name.get ( ) : "object" ).add ( "' has no attribute '" ).add ( name ).add ( "'" );

	return vm_raise ( m, "AttributeError", text.get ( ) );
}

bool script::py_value_dunder ( machine& m, int32_t kind_of, const value& payload, const char* name, const value* args, int32_t count, bool named, value& out, bool& found ) {
	const char* binary_names [ 30 ] = { "__add__", "__sub__", "__mul__", "__truediv__", "__floordiv__", "__mod__", "__pow__", "__and__", "__or__", "__xor__", "__lshift__", "__rshift__", "__eq__", "__ne__", "__lt__", "__le__", "__gt__", "__ge__", "__radd__", "__rsub__", "__rmul__", "__rtruediv__", "__rfloordiv__", "__rmod__", "__rpow__", "__rand__", "__ror__", "__rxor__", "__rlshift__", "__rrshift__" };
	const op binary_ops [ 18 ] = { op::ADD, op::SUBTRACT, op::MULTIPLY, op::DIVIDE, op::FLOOR_DIVIDE, op::REMAINDER, op::POWER, op::BIT_AND, op::BIT_OR, op::BIT_XOR, op::SHIFT_LEFT, op::SHIFT_RIGHT, op::EQUAL, op::NOT_EQUAL, op::LESS, op::LESS_EQUAL, op::GREATER, op::GREATER_EQUAL };
	const char* calls [ 8 ] [ 2 ] = { { "__len__", "len" }, { "__reversed__", "reversed" }, { "__abs__", "abs" }, { "__int__", "int" }, { "__index__", "int" }, { "__float__", "float" }, { "__round__", "round" }, { "__trunc__", "int" } };
	value other = count > 0 ? args [ 0 ] : make_none ( );
	value inner;

	found = false;

	if ( kind_of < 0 || !py_builtin_has ( kind_of, name ) )
		return true;

	found = true;
	out = make_none ( );

	if ( py_payload ( other, inner ) )
		other = inner;

	if ( base::equal ( name, "__init__" ) )
		return py_value_init ( m, kind_of, payload, args, count, named );

	if ( base::equal ( name, "__repr__" ) || base::equal ( name, "__str__" ) ) {
		base::writer shown;

		if ( !py_show ( m, payload, shown, name [ 2 ] == 'r' ) )
			return false;

		out = make_text ( *m.memory, shown.size ( ) ? shown.get ( ) : "", shown.size ( ) );

		return true;
	}

	if ( base::equal ( name, "__format__" ) ) {
		base::writer shown;

		if ( !py_format_spec ( m, payload, other.type == kind::TEXT && other.ref->text.get ( ) ? other.ref->text.get ( ) : "", shown ) )
			return false;

		out = make_text ( *m.memory, shown.size ( ) ? shown.get ( ) : "", shown.size ( ) );

		return true;
	}

	if ( base::equal ( name, "__hash__" ) ) {
		int64_t hashed = 0;

		if ( !py_hash_value ( m, payload, hashed ) )
			return false;

		out = make_int ( hashed );

		return true;
	}

	if ( base::equal ( name, "__bool__" ) ) {
		out = make_bool ( truthy ( payload ) );

		return true;
	}

	if ( base::equal ( name, "__iter__" ) ) {
		out = payload;

		return true;
	}

	if ( base::equal ( name, "__contains__" ) )
		return vm_binary ( m, op::IN, other, payload, out );

	if ( base::equal ( name, "__getitem__" ) )
		return vm_index ( m, payload, other, out );

	if ( base::equal ( name, "__setitem__" ) ) {
		value into = payload;

		return count > 1 && vm_set_index ( m, into, other, args [ 1 ] );
	}

	if ( base::equal ( name, "__delitem__" ) ) {
		value given [ 2 ] = { payload, other };

		return py_call_value ( m, py_native ( *m.memory, py::DELETE, "__delete__" ), given, 2, out );
	}

	if ( base::equal ( name, "__pos__" ) ) {
		out = payload.type == kind::BOOL ? make_int ( payload.flag ? 1 : 0 ) : payload;

		return true;
	}

	if ( base::equal ( name, "__neg__" ) || base::equal ( name, "__invert__" ) )
		return vm_unary ( m, name [ 2 ] == 'n' ? op::NEGATE : op::BIT_NOT, payload, out );

	if ( base::equal ( name, "__divmod__" ) ) {
		value given [ 2 ] = { payload, other };

		return py_call_value ( m, py_global ( m, "divmod" ), given, 2, out );
	}

	for ( const auto& each : calls ) {
		if ( !base::equal ( name, each [ 0 ] ) )
			continue;

		value given [ 2 ] = { payload, other };

		return py_call_value ( m, py_global ( m, each [ 1 ] ), given, base::equal ( name, "__round__" ) && count > 0 ? 2 : 1, out );
	}

	for ( int32_t i = 0; i < 30; i++ ) {
		if ( !base::equal ( name, binary_names [ i ] ) )
			continue;

		op how = binary_ops [ i < 18 ? i : i - 18 ];

		return i < 18 ? vm_binary ( m, how, payload, other, out ) : vm_binary ( m, how, other, payload, out );
	}

	found = false;

	return true;
}

int32_t script::py_in_place_index ( const char* name, op& how ) {
	const char* names [ 12 ] = { "__iadd__", "__isub__", "__imul__", "__itruediv__", "__ifloordiv__", "__imod__", "__ipow__", "__iand__", "__ior__", "__ixor__", "__ilshift__", "__irshift__" };
	const op hows [ 12 ] = { op::ADD, op::SUBTRACT, op::MULTIPLY, op::DIVIDE, op::FLOOR_DIVIDE, op::REMAINDER, op::POWER, op::BIT_AND, op::BIT_OR, op::BIT_XOR, op::SHIFT_LEFT, op::SHIFT_RIGHT };

	for ( int32_t i = 0; i < 12; i++ ) {
		if ( base::equal ( name, names [ i ] ) ) {
			how = hows [ i ];

			return i;
		}
	}

	return -1;
}

bool script::py_in_place ( machine& m, op how, value& left, const value& right, value& out, bool& handled ) {
	const char* names [ 12 ] = { "__iadd__", "__isub__", "__imul__", "__itruediv__", "__ifloordiv__", "__imod__", "__ipow__", "__iand__", "__ior__", "__ixor__", "__ilshift__", "__irshift__" };
	const op hows [ 12 ] = { op::ADD, op::SUBTRACT, op::MULTIPLY, op::DIVIDE, op::FLOOR_DIVIDE, op::REMAINDER, op::POWER, op::BIT_AND, op::BIT_OR, op::BIT_XOR, op::SHIFT_LEFT, op::SHIFT_RIGHT };

	handled = false;

	if ( left.type == kind::INSTANCE ) {
		for ( int32_t i = 0; i < 12; i++ ) {
			if ( hows [ i ] != how )
				continue;

			bool found = false;

			if ( !py_dunder ( m, left, names [ i ], &right, 1, out, found ) )
				return false;

			handled = found && !py_is_not_implemented ( out );
		}

		return true;
	}

	bool list = left.type == kind::LIST && !left.ref->frozen;
	bool group = value_is_set ( left ) && !left.ref->frozen;
	bool dict = left.type == kind::MAP && !value_is_set ( left );
	bool buffer = left.type == kind::BYTES && !left.ref->frozen;

	if ( list && how == op::ADD ) {
		base::list < value > items;

		if ( !py_iterate ( m, right, items ) )
			return false;

		for ( const value& each : items )
			left.ref->items.push ( each );

		out = left;
		handled = true;

		return true;
	}

	bool fits = ( list && how == op::MULTIPLY ) || ( group && ( how == op::BIT_OR || how == op::BIT_AND || how == op::BIT_XOR || how == op::SUBTRACT ) ) || ( dict && how == op::BIT_OR ) || ( buffer && ( how == op::ADD || how == op::MULTIPLY ) );

	if ( !fits )
		return true;

	value made;

	if ( dict && how == op::BIT_OR && right.type != kind::MAP ) {
		value given [ 2 ] = { left, right };
		value ignored;
		bool known = false;
		py which = py_method_find ( left, "update", known );

		if ( !known || !py_call_value ( m, py_native ( *m.memory, which, "update" ), given, 2, ignored ) )
			return false;

		out = left;
		handled = true;

		return true;
	}

	if ( !vm_binary ( m, how, left, right, made ) )
		return false;

	left.ref->items = made.ref->items;
	left.ref->keys = made.ref->keys;
	left.ref->text = made.ref->text;
	left.ref->keyed = left.ref->keyed || made.ref->keyed;
	out = left;
	handled = true;

	return true;
}

bool script::py_unwraps ( py which ) {
	if ( ( which >= py::LIST_APPEND && which <= py::LIST_COPY ) || ( which >= py::STR_UPPER && which <= py::STR_MAKETRANS ) || ( which >= py::DICT_KEYS && which <= py::DICT_FROMKEYS ) || ( which >= py::MATH_SQRT && which <= py::MATH_FMA ) )
		return true;

	if ( ( which >= py::NUM_TO_BYTES && which <= py::NUM_FROMHEX ) || ( which >= py::STR_ENCODE && which <= py::BYTES_COPY ) || ( which >= py::SET_ADD && which <= py::SET_ISDISJOINT ) )
		return true;

	const py listed [ 16 ] = { py::JSON_DUMPS, py::CHR, py::ORD, py::POW, py::BIN, py::HEX, py::OCT, py::RANGE, py::STRUCT_CALL, py::BINASCII_CALL, py::REGEX_CALL, py::UNICODEDATA_CALL, py::HASH_DIGEST, py::HASH_PBKDF2, py::SYSTEM_CALL, py::DICT };

	for ( py each : listed )
		if ( each == which )
			return true;

	return false;
}

void script::py_unwrap_all ( value* args, int32_t count ) {
	for ( int32_t i = 0; i < count; i++ ) {
		value inner;

		if ( py_payload ( args [ i ], inner ) )
			args [ i ] = inner;
	}
}