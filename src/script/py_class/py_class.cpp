#include "script/py_class/py_class.h"
#include "script/py_builtins/py_builtins.h"
#include "script/py_number_methods/py_number_methods.h"
#include "script/py_builtin_base/py_builtin_base.h"
#include "script/py_meta/py_meta.h"
#include "script/py_extras/py_extras.h"
#include "base/strings/strings.h"

bool script::py_class_make ( machine& m, const value* args, int32_t count, value& out ) {
	if ( count != 3 || args [ 0 ].type != kind::TEXT || args [ 2 ].type != kind::MAP )
		return vm_raise ( m, "TypeError", "the class could not be built" );

	base::list < value > bases;
	value first = make_none ( );
	int32_t root = -1;
	int32_t builtin = -1;
	bool metaclass = false;

	if ( args [ 1 ].type == kind::LIST ) {
		for ( const value& one : args [ 1 ].ref->items )
			bases.push ( one );
	} else if ( args [ 1 ].type != kind::NONE ) {
		bases.push ( args [ 1 ] );
	}

	for ( int32_t i = 0; i < bases.count ( ); i++ ) {
		const value& parent = bases [ i ];

		for ( int32_t k = 0; k < i; k++ ) {
			if ( bases [ k ].ref == parent.ref ) {
				base::writer text;

				text.add ( "duplicate base class " ).add ( parent.ref->text.get ( ) ? parent.ref->text.get ( ) : "" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}
		}

		if ( parent.type == kind::NATIVE && parent.ref->native == py_base + static_cast < int32_t > ( py::EXCEPTION ) ) {
			int32_t found = 1;

			for ( int32_t k = 0; k < error_type_count; k++ )
				if ( parent.ref->text.is ( error_types [ k ] ) )
					found = k;

			if ( root < 0 )
				root = found;

			continue;
		}

		if ( parent.type == kind::NATIVE && parent.ref->role == value_role_type && parent.ref->text.is ( "type" ) ) {
			metaclass = true;
			continue;
		}

		metaclass = metaclass || py_is_metaclass ( parent );

		int32_t layout = parent.type == kind::NATIVE && parent.ref->role == value_role_type ? parent.ref->native - py_base : py_builtin_kind ( parent );

		if ( layout == static_cast < int32_t > ( py::BOOL ) )
			return vm_raise ( m, "TypeError", "type 'bool' is not an acceptable base type" );

		if ( layout >= 0 && !py_builtin_layout ( layout ) ) {
			base::writer text;

			text.add ( "type '" ).add ( parent.ref->text.get ( ) ? parent.ref->text.get ( ) : "" ).add ( "' is not an acceptable base type" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		if ( layout >= 0 && builtin >= 0 && layout != builtin )
			return vm_raise ( m, "TypeError", "multiple bases have instance lay-out conflict" );

		if ( layout >= 0 )
			builtin = layout;

		if ( parent.type == kind::NATIVE )
			continue;

		if ( parent.type != kind::CLASS )
			return vm_raise ( m, "TypeError", "a class can only be based on another class" );

		if ( root < 0 && parent.ref->native >= 0 )
			root = parent.ref->native;

		if ( first.type != kind::CLASS )
			first = parent;
	}

	out.type = kind::CLASS;
	out.ref = heap_new ( *m.memory, kind::CLASS );
	out.ref->text = args [ 0 ].ref->text;
	out.ref->keys = args [ 2 ].ref->keys;
	out.ref->items = args [ 2 ].ref->items;
	out.ref->held = first;
	out.ref->native = root;

	if ( builtin >= 0 )
		map_put ( *m.memory, *out.ref, "\x01" "builtin", make_int ( builtin ) );

	if ( metaclass )
		map_put ( *m.memory, *out.ref, "\x01metaclass", make_bool ( true ) );

	value declared = make_list ( *m.memory );

	declared.ref->frozen = true;
	declared.ref->items = bases;
	map_put ( *m.memory, *out.ref, "\x01" "bases", declared );

	if ( map_find_text ( *out.ref, "__module__" ) < 0 )
		map_put ( *m.memory, *out.ref, "__module__", make_text ( *m.memory, "__main__" ) );

	return py_class_linearize ( m, out.ref, bases );
}

bool script::py_class_linearize ( machine& m, object* made, const base::list < value >& bases ) {
	base::list < base::list < object* > > pending;
	base::list < object* > heads;

	for ( const value& one : bases ) {
		if ( one.type != kind::CLASS )
			continue;

		base::list < object* > order;

		if ( one.ref->ups.empty ( ) ) {
			value walk = one;

			for ( int32_t depth = 0; depth < 200 && walk.type == kind::CLASS; depth++ ) {
				order.push ( walk.ref );
				walk = walk.ref->held;
			}
		} else {
			order = one.ref->ups;
		}

		pending.push ( order );
		heads.push ( one.ref );
	}

	pending.push ( heads );
	made->ups.clear ( );
	made->ups.push ( made );

	for ( ;; ) {
		object* chosen = nullptr;
		bool left = false;

		for ( int32_t i = 0; i < pending.count ( ) && !chosen; i++ ) {
			if ( pending [ i ].empty ( ) )
				continue;

			object* head = pending [ i ] [ 0 ];
			bool blocked = false;

			left = true;

			for ( int32_t k = 0; k < pending.count ( ) && !blocked; k++ )
				for ( int32_t j = 1; j < pending [ k ].count ( ) && !blocked; j++ )
					blocked = pending [ k ] [ j ] == head;

			if ( !blocked )
				chosen = head;
		}

		if ( !left )
			return true;

		if ( !chosen ) {
			base::writer text;
			base::list < object* > named;

			text.add ( "Cannot create a consistent method resolution order (MRO) for bases " );

			for ( int32_t i = 0; i < pending.count ( ); i++ ) {
				if ( pending [ i ].empty ( ) )
					continue;

				bool seen = false;

				for ( object* one : named )
					seen = seen || one == pending [ i ] [ 0 ];

				if ( seen )
					continue;

				if ( !named.empty ( ) )
					text.add ( ", " );

				text.add ( pending [ i ] [ 0 ]->text.get ( ) ? pending [ i ] [ 0 ]->text.get ( ) : "" );
				named.push ( pending [ i ] [ 0 ] );
			}

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		made->ups.push ( chosen );

		for ( int32_t i = 0; i < pending.count ( ); i++ )
			if ( !pending [ i ].empty ( ) && pending [ i ] [ 0 ] == chosen )
				pending [ i ].remove_at ( 0 );
	}
}

bool script::py_class_find_after ( const value& cls, const value& after, const char* name, value& out ) {
	if ( cls.type != kind::CLASS || cls.ref->ups.empty ( ) )
		return after.type == kind::CLASS && py_class_find ( after.ref->held, name, out );

	bool passed = false;

	for ( object* one : cls.ref->ups ) {
		if ( passed ) {
			int32_t at = map_find_text ( *one, name );

			if ( at >= 0 ) {
				out = one->items [ at ];

				return true;
			}
		}

		passed = passed || one == after.ref;
	}

	return false;
}

bool script::py_is_exception ( const value& one ) {
	if ( one.type == kind::CLASS )
		return one.ref->native >= 0;

	return one.type == kind::INSTANCE && one.ref->role != py_role_super && one.ref->held.type == kind::CLASS && one.ref->held.ref->native >= 0;
}

bool script::py_exception_matches ( const value& error, const char* wanted ) {
	return py_exception_class_matches ( error.ref->held, wanted, 0 );
}

bool script::py_exception_class_matches ( const value& kind_value, const char* wanted, int32_t depth ) {
	if ( depth > 200 )
		return false;

	if ( kind_value.type == kind::NATIVE )
		return kind_value.ref->native == py_base + static_cast < int32_t > ( py::EXCEPTION ) && error_matches ( kind_value.ref->text.get ( ), wanted );

	if ( kind_value.type != kind::CLASS )
		return false;

	if ( kind_value.ref->text.is ( wanted ) )
		return true;

	int32_t at = map_find_text ( *kind_value.ref, "\x01" "bases" );

	if ( at >= 0 && kind_value.ref->items [ at ].type == kind::LIST ) {
		for ( const value& each : kind_value.ref->items [ at ].ref->items )
			if ( py_exception_class_matches ( each, wanted, depth + 1 ) )
				return true;

		return false;
	}

	if ( kind_value.ref->held.type != kind::CLASS )
		return kind_value.ref->native >= 0 && error_matches ( error_types [ kind_value.ref->native ], wanted );

	return py_exception_class_matches ( kind_value.ref->held, wanted, depth + 1 );
}

void script::py_exception_text ( const value& error, bool repr, base::writer& out ) {
	int32_t at = map_find_text ( *error.ref, "args" );
	value given = at >= 0 ? error.ref->items [ at ] : make_none ( );
	int32_t count = given.type == kind::LIST ? given.ref->items.count ( ) : 0;

	if ( repr ) {
		out.add ( error.ref->held.ref->text.get ( ) ).letter ( '(' );

		for ( int32_t i = 0; i < count; i++ ) {
			if ( i > 0 )
				out.add ( ", " );

			py_repr ( given.ref->items [ i ], out );
		}

		out.letter ( ')' );

		return;
	}

	if ( count == 1 )
		py_str ( given.ref->items [ 0 ], out );
	else if ( count > 1 )
		py_repr ( given, out );
}

bool script::py_super_make ( machine& m, const value* args, int32_t count, value& out ) {
	value start;
	bool subtype = count == 2 && args [ 1 ].type == kind::CLASS && args [ 0 ].type == kind::CLASS && py_super_start ( args [ 1 ], args [ 0 ], start );

	if ( count != 2 || args [ 0 ].type != kind::CLASS || ( args [ 1 ].type != kind::INSTANCE && !subtype ) )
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
	out.ref->keys = function.ref->keys;
	out.ref->items = function.ref->items;
	out.ref->role = role;

	return true;
}

bool script::py_property_with ( machine& m, const value& property, const char* part, const value& function, value& out ) {
	if ( function.type != kind::FUNCTION ) {
		base::writer text;

		text.add ( "'" ).add ( type_name_in ( function, style::PYTHON ) ).add ( "' object is not callable" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	const value& getter = base::equal ( part, "getter" ) ? function : property;

	out.type = kind::FUNCTION;
	out.ref = heap_new ( *m.memory, kind::FUNCTION );
	out.ref->proto = getter.ref->proto;
	out.ref->ups = getter.ref->ups;
	out.ref->text = getter.ref->text;
	out.ref->role = py_role_property;
	out.ref->held = base::equal ( part, "setter" ) ? function : property.ref->held;
	out.ref->keys = getter.ref->keys;
	out.ref->items = getter.ref->items;

	if ( base::equal ( part, "deleter" ) )
		map_put ( *m.memory, *out.ref, "\x01#deleter", function );

	return true;
}

bool script::py_class_find ( const value& start, const char* name, value& out ) {
	if ( start.type == kind::CLASS && !start.ref->ups.empty ( ) ) {
		for ( object* one : start.ref->ups ) {
			int32_t at = map_find_text ( *one, name );

			if ( at >= 0 ) {
				out = one->items [ at ];

				return true;
			}
		}

		return false;
	}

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
	if ( cls.type == kind::CLASS && !cls.ref->ups.empty ( ) ) {
		for ( object* one : cls.ref->ups )
			if ( one == wanted.ref )
				return true;

		return false;
	}

	value walk = cls;

	for ( int32_t depth = 0; depth < 200 && walk.type == kind::CLASS; depth++ ) {
		if ( walk.ref == wanted.ref )
			return true;

		walk = walk.ref->held;
	}

	return false;
}

bool script::py_stop_iteration ( const value& one ) {
	if ( one.type == kind::ERROR )
		return one.ref->held.type == kind::TEXT && error_matches ( one.ref->held.ref->text.get ( ) ? one.ref->held.ref->text.get ( ) : "", "StopIteration" );

	return py_is_exception ( one ) && py_exception_matches ( one, "StopIteration" );
}

bool script::py_iter_check ( machine& m, const value& iterator ) {
	value step;

	if ( iterator.type != kind::INSTANCE || iterator.ref->role == py_role_super || py_class_find ( iterator.ref->held, "__next__", step ) )
		return true;

	base::writer text;

	text.add ( "iter() returned non-iterator of type '" ).add ( type_name_in ( iterator, style::PYTHON ) ).add ( "'" );

	return vm_raise ( m, "TypeError", text.get ( ) );
}

bool script::py_iter_step ( machine& m, const value& iterator, value& item, bool& done ) {
	int32_t depth = m.frames.count ( );
	int32_t height = m.stack.count ( );
	int32_t guards = m.handlers.count ( );
	bool found = false;

	done = false;

	if ( py_dunder ( m, iterator, "__next__", nullptr, 0, item, found ) ) {
		if ( found )
			return true;

		base::writer text;

		text.add ( "'" ).add ( type_name_in ( iterator, style::PYTHON ) ).add ( "' object is not an iterator" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( m.fatal || !py_stop_iteration ( m.thrown ) )
		return false;

	py_absorb ( m, depth, height, guards );
	done = true;

	return true;
}

void script::py_absorb ( machine& m, int32_t depth, int32_t height, int32_t guards ) {
	while ( m.handlers.count ( ) > guards )
		m.handlers.pop ( );

	while ( m.frames.count ( ) > depth ) {
		vm_close ( m, m.frames.back ( ).base );
		m.frames.pop ( );
	}

	m.stack.resize ( height );
	m.failed = false;
	m.error.clear ( );
	m.thrown = make_none ( );
}

script::value script::py_bind ( machine& m, const value& function, const value& self ) {
	value made;

	made.type = kind::FUNCTION;
	made.ref = heap_new ( *m.memory, kind::FUNCTION );
	made.ref->proto = function.ref->proto;
	made.ref->ups = function.ref->ups;
	made.ref->text = function.ref->text;
	made.ref->keys = function.ref->keys;
	made.ref->items = function.ref->items;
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

	if ( owner.type == kind::INT || owner.type == kind::BIG || owner.type == kind::BOOL || owner.type == kind::REAL ) {
		py_number_attribute ( owner, name, out, found );

		if ( found )
			return true;
	}

	if ( owner.type == kind::TEXT || owner.type == kind::LIST || owner.type == kind::MAP || owner.type == kind::GENERATOR || owner.type == kind::INT || owner.type == kind::BIG || owner.type == kind::BOOL || owner.type == kind::REAL || owner.type == kind::BYTES ) {
		bool known = false;
		py which = py_method_find ( owner, name, known );

		if ( known ) {
			out = py_native ( *m.memory, which, name );
			out.ref->bound = true;
			out.ref->held = owner;
			found = true;

			return true;
		}

		py layout = owner.type == kind::TEXT ? py::STR : owner.type == kind::REAL ? py::FLOAT : owner.type == kind::BYTES ? ( owner.ref->frozen ? py::BYTES_TYPE : py::BYTEARRAY_TYPE ) : owner.type == kind::LIST ? ( owner.ref->frozen ? py::TUPLE : py::LIST ) : owner.type == kind::MAP ? ( value_is_set ( owner ) ? ( owner.ref->frozen ? py::FROZENSET : py::SET ) : py::DICT ) : owner.type == kind::GENERATOR ? py::COUNT : py::INT;

		if ( layout != py::COUNT && name [ 0 ] == '_' && name [ 1 ] == '_' && py_builtin_has ( static_cast < int32_t > ( layout ), name ) ) {
			base::writer label;

			label.add ( py_names [ static_cast < int32_t > ( layout ) ] ).letter ( '.' ).add ( name );
			out = py_native ( *m.memory, py::TYPE_DUNDER, label.get ( ) );
			out.ref->bound = true;
			out.ref->held = owner;
			found = true;
		}

		return true;
	}

	if ( owner.type == kind::NATIVE && owner.ref->native >= py_base ) {
		py kind_of = static_cast < py > ( owner.ref->native - py_base );
		value sample = make_none ( );

		if ( kind_of == py::STR )
			sample = make_text ( *m.memory, "" );
		else if ( kind_of == py::LIST || kind_of == py::TUPLE )
			sample = make_list ( *m.memory );
		else if ( kind_of == py::DICT )
			sample = make_map ( *m.memory );
		else if ( kind_of == py::INT || kind_of == py::BOOL )
			sample = make_int ( 0 );
		else if ( kind_of == py::FLOAT )
			sample = make_real ( 0.0 );
		else if ( kind_of == py::BYTES_TYPE || kind_of == py::BYTEARRAY_TYPE )
			sample = make_bytes ( *m.memory, "", 0, kind_of == py::BYTES_TYPE );

		if ( kind_of == py::TUPLE )
			sample.ref->frozen = true;

		bool known = false;
		py which = sample.type == kind::NONE ? py::COUNT : py_method_find ( sample, name, known );

		if ( known ) {
			base::writer label;

			label.add ( owner.ref->text.get ( ) ? owner.ref->text.get ( ) : "" ).letter ( '.' ).add ( name );
			out = py_native ( *m.memory, which, label.get ( ) );
			found = true;

			return true;
		}

		if ( base::equal ( name, "__new__" ) || py_builtin_has ( static_cast < int32_t > ( kind_of ), name ) ) {
			base::writer label;

			label.add ( owner.ref->text.get ( ) ? owner.ref->text.get ( ) : "" ).letter ( '.' ).add ( name );
			out = py_native ( *m.memory, base::equal ( name, "__new__" ) ? py::TYPE_NEW : py::TYPE_DUNDER, label.get ( ) );
			found = true;

			return true;
		}
	}

	if ( owner.type == kind::CLASS ) {
		value item;

		if ( base::equal ( name, "__annotations__" ) && owner.ref->role != value_role_module ) {
			found = true;

			return py_own_annotations ( m, owner, out );
		}

		if ( ( base::equal ( name, "__mro__" ) || base::equal ( name, "__bases__" ) ) && owner.ref->role != value_role_module ) {
			value root = map_get ( *m.globals, "object" );
			value listed = map_get ( *owner.ref, "\x01" "bases" );
			int32_t layout = py_builtin_kind ( owner );
			bool has_root = false;

			out = make_list ( *m.memory );
			out.ref->frozen = true;
			found = true;

			if ( name [ 2 ] == 'm' ) {
				for ( object* step : owner.ref->ups ) {
					value each;

					each.type = kind::CLASS;
					each.ref = step;
					out.ref->items.push ( each );
					has_root = has_root || step == root.ref;
				}

				if ( owner.ref->ups.empty ( ) )
					out.ref->items.push ( owner );

				if ( layout >= 0 )
					out.ref->items.push ( py_builtin_type ( m, layout ) );
			} else if ( listed.type == kind::LIST ) {
				out.ref->items = listed.ref->items;
				has_root = !out.ref->items.empty ( );
			}

			if ( !has_root && root.type == kind::CLASS && owner.ref != root.ref )
				out.ref->items.push ( root );

			return true;
		}

		if ( base::equal ( name, "__name__" ) || base::equal ( name, "__qualname__" ) ) {
			const char* full = owner.ref->text.get ( ) ? owner.ref->text.get ( ) : "";
			int32_t dot = -1;

			for ( int32_t i = 0; full [ i ] && name [ 2 ] == 'n'; i++ )
				if ( full [ i ] == '.' )
					dot = i;

			out = make_text ( *m.memory, full + dot + 1 );
			found = true;

			return true;
		}

		if ( !py_class_find ( owner, name, item ) ) {
			value meta = py_meta_of ( owner );
			value meta_item;

			if ( meta.type == kind::CLASS && py_class_find ( meta, name, meta_item ) ) {
				found = true;

				if ( meta_item.type == kind::FUNCTION && meta_item.ref->role == py_role_property )
					return py_call_value ( m, meta_item, &owner, 1, out );

				if ( meta_item.type == kind::FUNCTION && meta_item.ref->role != py_role_static )
					out = py_bind ( m, meta_item, meta_item.ref->role == py_role_class ? meta : owner );
				else
					out = meta_item;

				return true;
			}

			int32_t layout = py_builtin_kind ( owner );
			bool layout_has = layout >= 0 && py_builtin_has ( layout, name );

			if ( !base::equal ( name, "__new__" ) && !layout_has && !py_object_has ( name ) )
				return true;

			base::writer label;

			label.add ( layout_has ? py_names [ layout ] : "object" ).letter ( '.' ).add ( name );
			out = py_native ( *m.memory, base::equal ( name, "__new__" ) ? py::TYPE_NEW : py::TYPE_DUNDER, label.get ( ) );
			found = true;

			return true;
		}

		found = true;
		out = item.type == kind::FUNCTION && item.ref->role == py_role_class ? py_bind ( m, item, owner ) : item;

		return true;
	}

	if ( owner.type == kind::FUNCTION ) {
		int32_t at = name [ 0 ] != '\x01' ? map_find_text ( *owner.ref, name ) : -1;

		if ( base::equal ( name, "__annotations__" ) ) {
			found = true;

			return py_own_annotations ( m, owner, out );
		}

		if ( at >= 0 ) {
			out = owner.ref->items [ at ];
			found = true;
		} else if ( base::equal ( name, "__name__" ) || base::equal ( name, "__qualname__" ) ) {
			const char* full = owner.ref->text.get ( ) ? owner.ref->text.get ( ) : "";
			int32_t dot = -1;

			for ( int32_t i = 0; full [ i ] && base::equal ( name, "__name__" ); i++ )
				if ( full [ i ] == '.' )
					dot = i;

			out = make_text ( *m.memory, full + dot + 1 );
			found = true;
		} else if ( base::equal ( name, "__doc__" ) ) {
			out = make_none ( );
			found = true;
		} else if ( base::equal ( name, "__module__" ) ) {
			out = make_text ( *m.memory, "__main__" );
			found = true;
		} else if ( base::equal ( name, "__annotations__" ) ) {
			found = true;

			return py_own_annotations ( m, owner, out );
		}

		return true;
	}

	if ( owner.type != kind::INSTANCE )
		return true;

	bool proxy = owner.ref->role == py_role_super;
	value self = proxy ? owner.ref->items [ 0 ] : owner;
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

	value start;

	if ( !( proxy ? py_super_start ( self, owner.ref->held, start ) && py_class_find_after ( start, owner.ref->held, name, item ) : py_class_find ( owner.ref->held, name, item ) ) ) {
		value payload;

		if ( !proxy && py_payload ( owner, payload ) )
			return py_attribute ( m, payload, name, out, found );

		if ( !proxy ) {
			value hook;

			if ( py_is_exception ( owner ) && ( base::equal ( name, "__cause__" ) || base::equal ( name, "__context__" ) || base::equal ( name, "__traceback__" ) || base::equal ( name, "__suppress_context__" ) ) ) {
				out = base::equal ( name, "__suppress_context__" ) ? make_bool ( false ) : make_none ( );
				found = true;

				return true;
			}

			int32_t length = base::length ( name );
			bool dunder = length > 4 && name [ 0 ] == '_' && name [ 1 ] == '_' && name [ length - 1 ] == '_' && name [ length - 2 ] == '_';

			if ( name [ 0 ] != '\x01' && !dunder && py_class_find ( owner.ref->held, "__getattr__", hook ) && hook.type == kind::FUNCTION ) {
				value pair [ 2 ] = { owner, make_text ( *m.memory, name ) };

				found = true;

				return py_call_value ( m, hook, pair, 2, out );
			}

			return true;
		}

		bool has_payload = py_payload ( self, payload );
		int32_t layout = self.type == kind::INSTANCE ? py_builtin_kind ( self.ref->held ) : -1;
		bool calling = base::equal ( name, "__call__" ) && self.type == kind::CLASS;

		if ( base::equal ( name, "__new__" ) ) {
			out = py_native ( *m.memory, py::TYPE_NEW, "object.__new__" );
			found = true;

			return true;
		}

		if ( !calling && !( has_payload && layout >= 0 && py_builtin_has ( layout, name ) ) && !py_object_has ( name ) )
			return true;

		base::writer label;

		label.add ( calling ? "type" : has_payload && layout >= 0 && py_builtin_has ( layout, name ) ? py_names [ layout ] : "object" ).letter ( '.' ).add ( name );
		out = py_native ( *m.memory, py::TYPE_DUNDER, label.get ( ) );
		out.ref->bound = true;
		out.ref->held = self;
		found = true;

		return true;
	}

	found = true;

	if ( item.type != kind::FUNCTION ) {
		out = item;

		return true;
	}

	if ( item.ref->role == py_role_static || base::equal ( name, "__new__" ) ) {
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
	if ( owner.type == kind::CLASS || owner.type == kind::FUNCTION ) {
		map_put ( *m.memory, *owner.ref, name, item );

		return true;
	}

	if ( owner.ref->role == py_role_super )
		return vm_raise ( m, "AttributeError", "'super' object has no attribute to set" );

	value hook;

	if ( owner.type == kind::INSTANCE && py_class_find ( owner.ref->held, "__setattr__", hook ) && hook.type == kind::FUNCTION ) {
		value given [ 3 ] = { owner, make_text ( *m.memory, name ), item };
		value ignored;

		return py_call_value ( m, hook, given, 3, ignored );
	}

	return py_attribute_store ( m, owner, name, item );
}

bool script::py_attribute_store ( machine& m, const value& owner, const char* name, const value& item ) {
	value existing;

	if ( py_class_find ( owner.ref->held, name, existing ) && existing.type == kind::FUNCTION && existing.ref->role == py_role_property ) {
		if ( existing.ref->held.type == kind::FUNCTION ) {
			value given [ 2 ] = { owner, item };
			value ignored;

			return py_call_value ( m, existing.ref->held, given, 2, ignored );
		}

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
	value start;
	bool known = proxy ? py_super_start ( target, owner.ref->held, start ) && py_class_find_after ( start, owner.ref->held, name, item ) : py_class_find ( owner.type == kind::CLASS ? owner : owner.ref->held, name, item );

	if ( !known ) {
		base::writer text;
		value payload;
		value member;
		bool has = false;

		if ( !proxy && owner.type == kind::INSTANCE && py_payload ( owner, payload ) ) {
			if ( !py_attribute ( m, payload, name, member, has ) )
				return false;

			if ( has ) {
				m.stack [ self ] = member;

				return vm_call ( m, count, named );
			}
		}

		if ( owner.type == kind::CLASS ) {
			if ( !py_attribute ( m, owner, name, member, has ) )
				return false;

			if ( has ) {
				m.stack [ self ] = member;

				return vm_call ( m, count, named );
			}
		}

		if ( proxy && !( py_is_exception ( target ) && ( base::equal ( name, "__init__" ) || base::equal ( name, "__str__" ) ) ) ) {
			base::list < value > kept;
			value result;
			bool done = false;

			for ( int32_t i = 0; i < count; i++ )
				kept.push ( m.stack [ self + 1 + i ] );

			const value* given = kept.data ( );

			if ( base::equal ( name, "__new__" ) ) {
				if ( count < 1 || given [ 0 ].type != kind::CLASS )
					return vm_raise ( m, "TypeError", "object.__new__(): not enough arguments" );

				if ( py_is_metaclass ( given [ 0 ] ) ? !py_type_new_class ( m, given [ 0 ], given + 1, count - 1, named, result ) : !py_payload_new ( m, given [ 0 ], given + 1, count - 1, named, result ) )
					return false;

				done = true;
			} else if ( base::equal ( name, "__call__" ) && target.type == kind::CLASS ) {
				m.skip_meta = true;

				if ( !py_call_named ( m, target, given, count, named, result ) )
					return false;

				done = true;
			} else if ( py_payload ( target, payload ) ) {
				if ( !py_payload_dunder ( m, target, payload, name, given, count, named, result, done ) )
					return false;
			}

			if ( !done && !py_object_dunder ( m, target, name, given, count - ( named ? 1 : 0 ), result, done ) )
				return false;

			if ( done ) {
				m.stack.resize ( self );
				m.stack.push ( result );

				return true;
			}
		}

		if ( proxy && py_is_exception ( target ) && ( base::equal ( name, "__init__" ) || base::equal ( name, "__str__" ) ) ) {
			value args = py_exception_args ( m, m.stack.data ( ) + self + 1, count, named );
			base::writer shown;

			if ( base::equal ( name, "__init__" ) )
				map_put ( *m.memory, *target.ref, "args", args );
			else
				py_exception_text ( target, false, shown );

			m.stack.resize ( self );
			m.stack.push ( base::equal ( name, "__init__" ) ? make_none ( ) : make_text ( *m.memory, shown.size ( ) ? shown.get ( ) : "", shown.size ( ) ) );

			return true;
		}

		if ( owner.type == kind::CLASS )
			text.add ( "type object '" ).add ( owner.ref->text.get ( ) ).add ( "' has no attribute '" ).add ( name ).add ( "'" );
		else if ( proxy )
			text.add ( "'super' object has no attribute '" ).add ( name ).add ( "'" );
		else
			text.add ( "'" ).add ( type_name_in ( owner, style::PYTHON ) ).add ( "' object has no attribute '" ).add ( name ).add ( "'" );

		return vm_raise ( m, "AttributeError", text.get ( ) );
	}

	if ( item.type != kind::FUNCTION || item.ref->role == py_role_static || base::equal ( name, "__new__" ) ) {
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

script::value script::py_exception_args ( machine& m, const value* args, int32_t count, bool named ) {
	value made = make_list ( *m.memory );

	made.ref->frozen = true;

	for ( int32_t i = 0; i < count - ( named ? 1 : 0 ); i++ )
		made.ref->items.push ( args [ i ] );

	return made;
}

bool script::py_instantiate ( machine& m, int32_t base, int32_t count, bool named ) {
	value cls = m.stack [ base - 1 ];
	value made;
	value init;
	value maker;
	base::list < value > kept;
	bool error = py_is_exception ( cls );
	bool custom_new = py_class_find ( cls, "__new__", maker ) && maker.type == kind::FUNCTION;
	int32_t layout = py_builtin_kind ( cls );
	bool skip = m.skip_meta;
	value meta = py_meta_of ( cls );
	value caller;

	m.skip_meta = false;

	if ( !skip && meta.type == kind::CLASS && py_class_find ( meta, "__call__", caller ) && caller.type == kind::FUNCTION ) {
		m.stack [ base - 1 ] = caller;
		m.stack.insert ( base, cls );

		return vm_call ( m, count + 1, named );
	}

	for ( int32_t i = 0; i < count; i++ )
		kept.push ( m.stack [ base + i ] );

	bool makes_classes = py_is_metaclass ( cls );

	if ( makes_classes && !custom_new ) {
		if ( !py_type_new_class ( m, cls, kept.data ( ), count, named, made ) )
			return false;
	} else if ( custom_new ) {
		base::list < value > given;

		given.push ( cls );

		for ( const value& each : kept )
			given.push ( each );

		if ( !py_call_named ( m, maker, given.data ( ), count + 1, named, made ) )
			return false;

		bool fresh = made.type == kind::INSTANCE && made.ref->role != py_role_super && py_is_subclass ( made.ref->held, cls );

		if ( makes_classes )
			fresh = made.type == kind::CLASS && py_meta_of ( made ).type == kind::CLASS && py_is_subclass ( py_meta_of ( made ), cls );

		if ( !fresh ) {
			m.stack.resize ( base - 1 );
			m.stack.push ( made );

			return true;
		}
	} else if ( !py_payload_new ( m, cls, kept.data ( ), count, named, made ) ) {
		return false;
	}

	if ( error )
		map_put ( *m.memory, *made.ref, "args", py_exception_args ( m, kept.data ( ), count, named ) );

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

	if ( layout >= 0 && !py_payload_init ( m, made, kept.data ( ), count, named ) )
		return false;

	if ( count > 0 && !error && !custom_new && !makes_classes && layout < 0 ) {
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

	if ( self.type == kind::CLASS )
		return py_class_dunder ( m, self, name, args, count, out, found );

	if ( self.type != kind::INSTANCE || self.ref->role == py_role_super )
		return true;

	if ( !py_class_find ( self.ref->held, name, item ) || item.type != kind::FUNCTION ) {
		value payload;

		if ( py_payload ( self, payload ) )
			return py_payload_dunder ( m, self, payload, name, args, count, false, out, found );

		return true;
	}

	value given [ 4 ];

	given [ 0 ] = self;

	for ( int32_t i = 0; i < count && i < 3; i++ )
		given [ i + 1 ] = args [ i ];

	found = true;

	return py_call_value ( m, item, given, count + 1, out );
}

bool script::py_is_not_implemented ( const value& one ) {
	return one.type == kind::NATIVE && one.ref && one.ref->native == py_base + static_cast < int32_t > ( py::NOT_IMPLEMENTED );
}

bool script::py_binary_dunder ( machine& m, op how, const value& a, const value& b, value& out, bool& handled ) {
	const op hows [ 18 ] = { op::ADD, op::SUBTRACT, op::MULTIPLY, op::DIVIDE, op::FLOOR_DIVIDE, op::REMAINDER, op::POWER, op::EQUAL, op::NOT_EQUAL, op::LESS, op::LESS_EQUAL, op::GREATER, op::GREATER_EQUAL, op::BIT_AND, op::BIT_OR, op::BIT_XOR, op::SHIFT_LEFT, op::SHIFT_RIGHT };
	const char* lefts [ 18 ] = { "__add__", "__sub__", "__mul__", "__truediv__", "__floordiv__", "__mod__", "__pow__", "__eq__", "__ne__", "__lt__", "__le__", "__gt__", "__ge__", "__and__", "__or__", "__xor__", "__lshift__", "__rshift__" };
	const char* rights [ 18 ] = { "__radd__", "__rsub__", "__rmul__", "__rtruediv__", "__rfloordiv__", "__rmod__", "__rpow__", "__eq__", "__ne__", "__gt__", "__ge__", "__lt__", "__le__", "__rand__", "__ror__", "__rxor__", "__rlshift__", "__rrshift__" };
	bool found = false;

	handled = false;

	if ( how == op::IN || how == op::NOT_IN ) {
		if ( b.type != kind::INSTANCE && !py_meta_ready ( b ) )
			return true;

		value got;

		if ( !py_dunder ( m, b, "__contains__", &a, 1, got, found ) )
			return false;

		if ( !found ) {
			value method;
			bool iterable = b.type == kind::INSTANCE && b.ref->role != py_role_super && ( py_class_find ( b.ref->held, "__iter__", method ) || py_class_find ( b.ref->held, "__getitem__", method ) );

			if ( !iterable ) {
				base::writer text;

				text.add ( "argument of type '" ).add ( type_name_in ( b, style::PYTHON ) ).add ( "' is not iterable" );

				return vm_raise ( m, "TypeError", text.get ( ) );
			}

			base::list < value > items;
			bool present = false;

			if ( !py_iterate ( m, b, items ) )
				return false;

			for ( int32_t i = 0; i < items.count ( ) && !present; i++ ) {
				bool equal = false;

				if ( items [ i ].type == a.type && items [ i ].ref == a.ref && a.ref ) {
					present = true;
					break;
				}

				if ( !py_key_equal ( m, items [ i ], a, equal ) )
					return false;

				present = equal;
			}

			handled = true;
			out = make_bool ( present == ( how == op::IN ) );

			return true;
		}

		handled = true;
		out = make_bool ( truthy ( got ) == ( how == op::IN ) );

		return true;
	}

	for ( int32_t i = 0; i < 18; i++ ) {
		if ( hows [ i ] != how )
			continue;

		if ( !py_dunder ( m, a, lefts [ i ], &b, 1, out, found ) )
			return false;

		found = found && !py_is_not_implemented ( out );

		if ( !found && !py_dunder ( m, b, rights [ i ], &a, 1, out, found ) )
			return false;

		found = found && !py_is_not_implemented ( out );

		if ( !found && how == op::NOT_EQUAL ) {
			value equal;

			if ( !py_dunder ( m, a, "__eq__", &b, 1, equal, found ) )
				return false;

			found = found && !py_is_not_implemented ( equal );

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

	if ( depth > 50 || ( one.type != kind::LIST && one.type != kind::MAP ) || one.ref->showing )
		return false;

	bool found = false;

	one.ref->showing = true;

	for ( int32_t i = 0; i < one.ref->items.count ( ) && !found; i++ )
		found = py_has_objects ( one.ref->items [ i ], depth + 1 );

	for ( int32_t i = 0; i < one.ref->keys.count ( ) && !found; i++ )
		found = py_has_objects ( one.ref->keys [ i ], depth + 1 );

	one.ref->showing = false;

	return found;
}

bool script::py_show ( machine& m, const value& one, base::writer& out, bool repr ) {
	if ( !py_has_objects ( one, 0 ) ) {
		if ( repr )
			py_repr ( one, out );
		else
			py_str ( one, out );

		return true;
	}

	if ( ( one.type == kind::INSTANCE && one.ref->role != py_role_super ) || py_meta_ready ( one ) ) {
		value got;
		bool found = false;

		if ( !repr && !py_dunder ( m, one, "__str__", nullptr, 0, got, found ) )
			return false;

		if ( !found && !py_dunder ( m, one, "__repr__", nullptr, 0, got, found ) )
			return false;

		if ( !found && py_is_exception ( one ) ) {
			py_exception_text ( one, repr, out );

			return true;
		}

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

	if ( ( one.type == kind::LIST || one.type == kind::MAP ) && one.ref->showing ) {
		out.add ( one.type == kind::LIST ? ( one.ref->frozen ? "(...)" : "[...]" ) : value_is_set ( one ) ? "set(...)" : "{...}" );

		return true;
	}

	if ( one.type == kind::LIST ) {
		out.add ( one.ref->frozen ? "(" : "[" );
		one.ref->showing = true;

		for ( int32_t i = 0; i < one.ref->items.count ( ); i++ ) {
			if ( i > 0 )
				out.add ( ", " );

			if ( !py_show ( m, one.ref->items [ i ], out, true ) ) {
				one.ref->showing = false;

				return false;
			}
		}

		one.ref->showing = false;
		out.add ( one.ref->frozen && one.ref->items.count ( ) == 1 ? ",)" : one.ref->frozen ? ")" : "]" );

		return true;
	}

	if ( value_is_set ( one ) ) {
		write_set_open ( one, out );
		one.ref->showing = true;

		for ( int32_t i = 0; i < one.ref->keys.count ( ); i++ ) {
			if ( i > 0 )
				out.add ( ", " );

			if ( !py_show ( m, one.ref->keys [ i ], out, true ) ) {
				one.ref->showing = false;

				return false;
			}
		}

		one.ref->showing = false;
		write_set_close ( one, out );

		return true;
	}

	if ( one.type == kind::MAP ) {
		out.add ( "{" );
		one.ref->showing = true;

		for ( int32_t i = 0; i < one.ref->keys.count ( ); i++ ) {
			if ( i > 0 )
				out.add ( ", " );

			if ( !py_show ( m, one.ref->keys [ i ], out, true ) || ( out.add ( ": " ), false ) || !py_show ( m, one.ref->items [ i ], out, true ) ) {
				one.ref->showing = false;

				return false;
			}
		}

		one.ref->showing = false;
		out.add ( "}" );

		return true;
	}

	write_value_in ( one, out, true, style::PYTHON );

	return true;
}