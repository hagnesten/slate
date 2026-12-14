#include "script/py_class/py_class.h"
#include "script/py_builtins/py_builtins.h"
#include "base/strings/strings.h"

bool script::py_class_make ( machine& m, const value* args, int32_t count, value& out ) {
	if ( count != 3 || args [ 0 ].type != kind::TEXT || args [ 2 ].type != kind::MAP )
		return vm_raise ( m, "TypeError", "the class could not be built" );

	const value& parent = args [ 1 ];

	if ( parent.type != kind::NONE && parent.type != kind::CLASS ) {
		if ( parent.type == kind::NATIVE && parent.ref->native == py_base + static_cast < int32_t > ( py::EXCEPTION ) )
			return vm_raise ( m, "TypeError", "classes based on exceptions are not supported yet" );

		return vm_raise ( m, "TypeError", "a class can only be based on another class" );
	}

	out.type = kind::CLASS;
	out.ref = heap_new ( *m.memory, kind::CLASS );
	out.ref->text = args [ 0 ].ref->text;
	out.ref->keys = args [ 2 ].ref->keys;
	out.ref->items = args [ 2 ].ref->items;
	out.ref->held = parent;

	return true;
}

bool script::py_super_make ( machine& m, const value* args, int32_t count, value& out ) {
	if ( count != 2 || args [ 0 ].type != kind::CLASS || args [ 1 ].type != kind::INSTANCE )
		return vm_raise ( m, "TypeError", "super(type, obj): obj must be an instance or subtype of type" );

	out.type = kind::INSTANCE;
	out.ref = heap_new ( *m.memory, kind::INSTANCE );
	out.ref->role = py_role_super;
	out.ref->held = args [ 0 ];
	out.ref->items.push ( args [ 1 ] );

	return true;
}

bool script::py_role_make ( machine& m, const value& function, int32_t role, value& out ) {
	if ( function.type != kind::FUNCTION ) {
		base::writer text;

		text.add ( "'" ).add ( type_name_in ( function, style::PYTHON ) ).add ( "' object is not callable" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	out.type = kind::FUNCTION;
	out.ref = heap_new ( *m.memory, kind::FUNCTION );
	out.ref->proto = function.ref->proto;
	out.ref->ups = function.ref->ups;
	out.ref->text = function.ref->text;
	out.ref->role = role;

	return true;
}

bool script::py_class_find ( const value& start, const char* name, value& out ) {
	value walk = start;

	for ( int32_t depth = 0; depth < 200 && walk.type == kind::CLASS; depth++ ) {
		int32_t at = map_find_text ( *walk.ref, name );

		if ( at >= 0 ) {
			out = walk.ref->items [ at ];

			return true;
		}

		walk = walk.ref->held;
	}

	return false;
}

bool script::py_is_subclass ( const value& cls, const value& wanted ) {
	value walk = cls;

	for ( int32_t depth = 0; depth < 200 && walk.type == kind::CLASS; depth++ ) {
		if ( walk.ref == wanted.ref )
			return true;

		walk = walk.ref->held;
	}

	return false;
}

script::value script::py_bind ( machine& m, const value& function, const value& self ) {
	value made;

	made.type = kind::FUNCTION;
	made.ref = heap_new ( *m.memory, kind::FUNCTION );
	made.ref->proto = function.ref->proto;
	made.ref->ups = function.ref->ups;
	made.ref->text = function.ref->text;
	made.ref->bound = true;
	made.ref->held = self;

	return made;
}

bool script::py_attribute ( machine& m, const value& owner, const char* name, value& out, bool& found ) {
	found = false;

	if ( owner.type == kind::NATIVE && base::equal ( name, "__name__" ) ) {
		out = make_text ( *m.memory, owner.ref->text.get ( ) ? owner.ref->text.get ( ) : "" );
		found = true;

		return true;
	}

	if ( owner.type == kind::CLASS ) {
		value item;

		if ( base::equal ( name, "__name__" ) ) {
			out = make_text ( *m.memory, owner.ref->text.get ( ) ? owner.ref->text.get ( ) : "" );
			found = true;

			return true;
		}

		if ( !py_class_find ( owner, name, item ) )
			return true;

		found = true;
		out = item.type == kind::FUNCTION && item.ref->role == py_role_class ? py_bind ( m, item, owner ) : item;

		return true;
	}

	if ( owner.type != kind::INSTANCE )
		return true;

	bool proxy = owner.ref->role == py_role_super;
	value self = proxy ? owner.ref->items [ 0 ] : owner;
	value start = proxy ? owner.ref->held.ref->held : owner.ref->held;
	value item;

	if ( !proxy && base::equal ( name, "__class__" ) ) {
		out = owner.ref->held;
		found = true;

		return true;
	}

	if ( !proxy ) {
		int32_t at = map_find_text ( *owner.ref, name );

		if ( at >= 0 ) {
			out = owner.ref->items [ at ];
			found = true;

			return true;
		}
	}

	if ( !py_class_find ( start, name, item ) )
		return true;

	found = true;

	if ( item.type != kind::FUNCTION ) {
		out = item;

		return true;
	}

	if ( item.ref->role == py_role_static ) {
		out = item;

		return true;
	}

	if ( item.ref->role == py_role_class ) {
		out = py_bind ( m, item, self.ref->held );

		return true;
	}

	if ( item.ref->role == py_role_property )
		return py_call_value ( m, item, &self, 1, out );

	out = py_bind ( m, item, self );

	return true;
}

bool script::py_attribute_set ( machine& m, const value& owner, const char* name, const value& item ) {
	if ( owner.type == kind::CLASS ) {
		map_put ( *m.memory, *owner.ref, name, item );

		return true;
	}

	if ( owner.ref->role == py_role_super )
		return vm_raise ( m, "AttributeError", "'super' object has no attribute to set" );

	value existing;

	if ( py_class_find ( owner.ref->held, name, existing ) && existing.type == kind::FUNCTION && existing.ref->role == py_role_property ) {
		base::writer text;

		text.add ( "property '" ).add ( name ).add ( "' of '" ).add ( type_name_in ( owner, style::PYTHON ) ).add ( "' object has no setter" );

		return vm_raise ( m, "AttributeError", text.get ( ) );
	}

	map_put ( *m.memory, *owner.ref, name, item );

	return true;
}

bool script::py_method ( machine& m, int32_t self, const char* name, int32_t count, bool named ) {
	value owner = m.stack [ self ];
	value item;

	if ( owner.type == kind::INSTANCE && owner.ref->role != py_role_super ) {
		int32_t at = map_find_text ( *owner.ref, name );

		if ( at >= 0 ) {
			m.stack [ self ] = owner.ref->items [ at ];

			return vm_call ( m, count, named );
		}
	}

	bool proxy = owner.type == kind::INSTANCE && owner.ref->role == py_role_super;
	value target = proxy ? owner.ref->items [ 0 ] : owner;
	value start = owner.type == kind::CLASS ? owner : proxy ? owner.ref->held.ref->held : owner.ref->held;

	if ( !py_class_find ( start, name, item ) ) {
		base::writer text;

		if ( owner.type == kind::CLASS )
			text.add ( "type object '" ).add ( owner.ref->text.get ( ) ).add ( "' has no attribute '" ).add ( name ).add ( "'" );
		else if ( proxy )
			text.add ( "'super' object has no attribute '" ).add ( name ).add ( "'" );
		else
			text.add ( "'" ).add ( type_name_in ( owner, style::PYTHON ) ).add ( "' object has no attribute '" ).add ( name ).add ( "'" );

		return vm_raise ( m, "AttributeError", text.get ( ) );
	}

	if ( item.type != kind::FUNCTION || item.ref->role == py_role_static ) {
		m.stack [ self ] = item;

		return vm_call ( m, count, named );
	}

	if ( item.ref->role == py_role_property ) {
		value got;

		if ( owner.type == kind::CLASS ) {
			m.stack [ self ] = item;

			return vm_call ( m, count, named );
		}

		if ( !py_call_value ( m, item, &target, 1, got ) )
			return false;

		m.stack [ self ] = got;

		return vm_call ( m, count, named );
	}

	if ( item.ref->role == py_role_class ) {
		m.stack [ self ] = owner.type == kind::CLASS ? owner : target.ref->held;
		m.stack.insert ( self, item );

		return vm_call ( m, count + 1, named );
	}

	if ( owner.type == kind::CLASS ) {
		m.stack [ self ] = item;

		return vm_call ( m, count, named );
	}

	m.stack [ self ] = target;
	m.stack.insert ( self, item );

	return vm_call ( m, count + 1, named );
}

bool script::py_instantiate ( machine& m, int32_t base, int32_t count, bool named ) {
	value cls = m.stack [ base - 1 ];
	value made;
	value init;

	made.type = kind::INSTANCE;
	made.ref = heap_new ( *m.memory, kind::INSTANCE );
	made.ref->held = cls;

	if ( py_class_find ( cls, "__init__", init ) && init.type == kind::FUNCTION ) {
		int32_t depth = m.frames.count ( );

		m.stack [ base - 1 ] = init;
		m.stack.insert ( base, made );

		if ( !vm_call ( m, count + 1, named ) )
			return false;

		if ( m.frames.count ( ) > depth )
			m.frames.back ( ).made = made.ref;

		return true;
	}

	if ( count > 0 ) {
		base::writer text;

		text.add ( cls.ref->text.get ( ) ).add ( "() takes no arguments" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	m.stack.resize ( base - 1 );
	m.stack.push ( made );

	return true;
}

bool script::py_dunder ( machine& m, const value& self, const char* name, const value* args, int32_t count, value& out, bool& found ) {
	value item;

	found = false;

	if ( self.type != kind::INSTANCE || self.ref->role == py_role_super || !py_class_find ( self.ref->held, name, item ) || item.type != kind::FUNCTION )
		return true;

	value given [ 4 ];

	given [ 0 ] = self;

	for ( int32_t i = 0; i < count && i < 3; i++ )
		given [ i + 1 ] = args [ i ];

	found = true;

	return py_call_value ( m, item, given, count + 1, out );
}

bool script::py_binary_dunder ( machine& m, op how, const value& a, const value& b, value& out, bool& handled ) {
	const op hows [ 13 ] = { op::ADD, op::SUBTRACT, op::MULTIPLY, op::DIVIDE, op::FLOOR_DIVIDE, op::REMAINDER, op::POWER, op::EQUAL, op::NOT_EQUAL, op::LESS, op::LESS_EQUAL, op::GREATER, op::GREATER_EQUAL };
	const char* lefts [ 13 ] = { "__add__", "__sub__", "__mul__", "__truediv__", "__floordiv__", "__mod__", "__pow__", "__eq__", "__ne__", "__lt__", "__le__", "__gt__", "__ge__" };
	const char* rights [ 13 ] = { "__radd__", "__rsub__", "__rmul__", "__rtruediv__", "__rfloordiv__", "__rmod__", "__rpow__", "__eq__", "__ne__", "__gt__", "__ge__", "__lt__", "__le__" };
	bool found = false;

	handled = false;

	if ( how == op::IN || how == op::NOT_IN ) {
		if ( b.type != kind::INSTANCE )
			return true;

		value got;

		if ( !py_dunder ( m, b, "__contains__", &a, 1, got, found ) )
			return false;

		if ( !found ) {
			base::writer text;

			text.add ( "argument of type '" ).add ( type_name_in ( b, style::PYTHON ) ).add ( "' is not iterable" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		handled = true;
		out = make_bool ( truthy ( got ) == ( how == op::IN ) );

		return true;
	}

	for ( int32_t i = 0; i < 13; i++ ) {
		if ( hows [ i ] != how )
			continue;

		if ( !py_dunder ( m, a, lefts [ i ], &b, 1, out, found ) )
			return false;

		if ( !found && !py_dunder ( m, b, rights [ i ], &a, 1, out, found ) )
			return false;

		if ( !found && how == op::NOT_EQUAL ) {
			value equal;

			if ( !py_dunder ( m, a, "__eq__", &b, 1, equal, found ) )
				return false;

			if ( found )
				out = make_bool ( !truthy ( equal ) );
		}

		if ( !found && ( how == op::EQUAL || how == op::NOT_EQUAL ) ) {
			found = true;
			out = make_bool ( ( a.type == b.type && a.ref == b.ref ) == ( how == op::EQUAL ) );
		}

		handled = found;

		return true;
	}

	return true;
}

bool script::py_has_objects ( const value& one, int32_t depth ) {
	if ( one.type == kind::INSTANCE || one.type == kind::CLASS )
		return true;

	if ( depth > 50 || ( one.type != kind::LIST && one.type != kind::MAP ) )
		return false;

	for ( const value& each : one.ref->items )
		if ( py_has_objects ( each, depth + 1 ) )
			return true;

	for ( const value& each : one.ref->keys )
		if ( py_has_objects ( each, depth + 1 ) )
			return true;

	return false;
}

bool script::py_show ( machine& m, const value& one, base::writer& out, bool repr ) {
	if ( !py_has_objects ( one, 0 ) ) {
		if ( repr )
			py_repr ( one, out );
		else
			py_str ( one, out );

		return true;
	}

	if ( one.type == kind::INSTANCE && one.ref->role != py_role_super ) {
		value got;
		bool found = false;

		if ( !repr && !py_dunder ( m, one, "__str__", nullptr, 0, got, found ) )
			return false;

		if ( !found && !py_dunder ( m, one, "__repr__", nullptr, 0, got, found ) )
			return false;

		if ( !found ) {
			write_value_in ( one, out, true, style::PYTHON );

			return true;
		}

		if ( got.type != kind::TEXT ) {
			base::writer text;

			text.add ( repr ? "__repr__" : "__str__" ).add ( " returned non-string (type " ).add ( type_name_in ( got, style::PYTHON ) ).add ( ")" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		out.add ( got.ref->text.get ( ) ? got.ref->text.get ( ) : "", got.ref->text.size );

		return true;
	}

	if ( one.type == kind::LIST ) {
		out.add ( one.ref->frozen ? "(" : "[" );

		for ( int32_t i = 0; i < one.ref->items.count ( ); i++ ) {
			if ( i > 0 )
				out.add ( ", " );

			if ( !py_show ( m, one.ref->items [ i ], out, true ) )
				return false;
		}

		out.add ( one.ref->frozen && one.ref->items.count ( ) == 1 ? ",)" : one.ref->frozen ? ")" : "]" );

		return true;
	}

	if ( value_is_set ( one ) ) {
		write_set_open ( one, out );

		for ( int32_t i = 0; i < one.ref->keys.count ( ); i++ ) {
			if ( i > 0 )
				out.add ( ", " );

			if ( !py_show ( m, one.ref->keys [ i ], out, true ) )
				return false;
		}

		write_set_close ( one, out );

		return true;
	}

	if ( one.type == kind::MAP ) {
		out.add ( "{" );

		for ( int32_t i = 0; i < one.ref->keys.count ( ); i++ ) {
			if ( i > 0 )
				out.add ( ", " );

			if ( !py_show ( m, one.ref->keys [ i ], out, true ) )
				return false;

			out.add ( ": " );

			if ( !py_show ( m, one.ref->items [ i ], out, true ) )
				return false;
		}

		out.add ( "}" );

		return true;
	}

	write_value_in ( one, out, true, style::PYTHON );

	return true;
}