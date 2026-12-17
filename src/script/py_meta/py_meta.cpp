#include "script/py_meta/py_meta.h"
#include "script/py_class/py_class.h"
#include "script/py_builtin_base/py_builtin_base.h"
#include "base/strings/strings.h"

script::value script::py_meta_of ( const value& cls ) {
	if ( cls.type != kind::CLASS || !cls.ref )
		return make_none ( );

	int32_t at = map_find_text ( *cls.ref, "\x01meta" );

	return at >= 0 ? cls.ref->items [ at ] : make_none ( );
}

bool script::py_is_metaclass ( const value& cls ) {
	return cls.type == kind::CLASS && cls.ref && map_find_text ( *cls.ref, "\x01metaclass" ) >= 0;
}

bool script::py_meta_ready ( const value& one ) {
	return one.type == kind::CLASS && py_meta_of ( one ).type == kind::CLASS;
}

bool script::py_super_start ( const value& target, const value& after, value& out ) {
	if ( target.type == kind::INSTANCE ) {
		out = target.ref->held;

		return true;
	}

	if ( target.type != kind::CLASS )
		return false;

	if ( py_is_subclass ( target, after ) ) {
		out = target;

		return true;
	}

	value meta = py_meta_of ( target );

	if ( meta.type == kind::CLASS && py_is_subclass ( meta, after ) ) {
		out = meta;

		return true;
	}

	return false;
}

bool script::py_class_finish ( machine& m, const value& cls, const value& keywords ) {
	base::list < value > keys = cls.ref->keys;
	base::list < value > items = cls.ref->items;

	for ( int32_t i = 0; i < keys.count ( ); i++ ) {
		value hook;
		const value& item = items [ i ];

		if ( item.type != kind::INSTANCE || item.ref->role == py_role_super || !py_class_find ( item.ref->held, "__set_name__", hook ) || hook.type != kind::FUNCTION )
			continue;

		value given [ 3 ] = { item, cls, keys [ i ] };
		value ignored;

		if ( !py_call_value ( m, hook, given, 3, ignored ) )
			return false;
	}

	bool named = keywords.type == kind::MAP && !keywords.ref->keys.empty ( );
	value hook;

	if ( py_class_find_after ( cls, cls, "__init_subclass__", hook ) && hook.type == kind::FUNCTION ) {
		value given [ 2 ] = { cls, keywords };
		value ignored;

		return py_call_named ( m, hook, given, named ? 2 : 1, named, ignored );
	}

	if ( named ) {
		base::writer text;

		text.add ( cls.ref->text.get ( ) ? cls.ref->text.get ( ) : "" ).add ( ".__init_subclass__() takes no keyword arguments" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	return true;
}

bool script::py_type_new_class ( machine& m, const value& meta, const value* args, int32_t count, bool named, value& out ) {
	int32_t plain = count - ( named ? 1 : 0 );

	if ( plain != 3 || args [ 0 ].type != kind::TEXT || args [ 2 ].type != kind::MAP ) {
		base::writer text;

		text.add ( "type.__new__() takes exactly 3 arguments (" ).number ( plain ).add ( " given)" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	value parts [ 3 ] = { args [ 0 ], args [ 1 ], make_map ( *m.memory ) };

	parts [ 2 ].ref->keys = args [ 2 ].ref->keys;
	parts [ 2 ].ref->items = args [ 2 ].ref->items;

	if ( !py_class_make ( m, parts, 3, out ) )
		return false;

	if ( meta.type == kind::CLASS )
		map_put ( *m.memory, *out.ref, "\x01meta", meta );

	return py_class_finish ( m, out, named ? args [ count - 1 ] : make_map ( *m.memory ) );
}

bool script::py_class_build ( machine& m, const value* args, int32_t count, value& out ) {
	if ( count == 3 ) {
		if ( !py_class_make ( m, args, 3, out ) )
			return false;

		return py_class_finish ( m, out, make_map ( *m.memory ) );
	}

	if ( count != 4 || args [ 2 ].type != kind::MAP )
		return vm_raise ( m, "TypeError", "the class could not be built" );

	value meta = make_none ( );
	value rest = make_map ( *m.memory );
	const value& keywords = args [ 2 ];
	value bases = args [ 1 ];
	value given_args [ 4 ] = { args [ 0 ], args [ 1 ], args [ 2 ], args [ 3 ] };

	if ( bases.type == kind::LIST ) {
		value resolved = make_list ( *m.memory );
		bool changed = false;

		resolved.ref->frozen = true;

		for ( const value& each : bases.ref->items ) {
			value entries;
			bool found = false;

			if ( each.type == kind::INSTANCE && !py_dunder ( m, each, "__mro_entries__", &bases, 1, entries, found ) )
				return false;

			if ( !found ) {
				resolved.ref->items.push ( each );
				continue;
			}

			changed = true;

			if ( entries.type == kind::LIST )
				for ( const value& part : entries.ref->items )
					resolved.ref->items.push ( part );
		}

		if ( changed ) {
			map_put ( *m.memory, *args [ 3 ].ref, "__orig_bases__", bases );
			given_args [ 1 ] = resolved;
		}
	}

	args = given_args;

	for ( int32_t i = 0; i < keywords.ref->keys.count ( ); i++ ) {
		if ( keywords.ref->keys [ i ].type == kind::TEXT && keywords.ref->keys [ i ].ref->text.is ( "metaclass" ) )
			meta = keywords.ref->items [ i ];
		else
			map_put ( *rest.ref, keywords.ref->keys [ i ], keywords.ref->items [ i ] );
	}

	if ( meta.type == kind::NATIVE && meta.ref->text.is ( "type" ) )
		meta = make_none ( );

	if ( args [ 1 ].type == kind::LIST ) {
		for ( const value& base_class : args [ 1 ].ref->items ) {
			value found = py_meta_of ( base_class );

			if ( found.type != kind::CLASS )
				continue;

			if ( meta.type == kind::NONE || ( meta.type == kind::CLASS && py_is_subclass ( found, meta ) ) ) {
				meta = found;
				continue;
			}

			if ( meta.type == kind::CLASS && !py_is_subclass ( meta, found ) )
				return vm_raise ( m, "TypeError", "metaclass conflict: the metaclass of a derived class must be a (non-strict) subclass of the metaclasses of all its bases" );
		}
	}

	if ( meta.type == kind::NONE ) {
		value parts [ 3 ] = { args [ 0 ], args [ 1 ], args [ 3 ] };

		if ( !py_class_make ( m, parts, 3, out ) )
			return false;

		return py_class_finish ( m, out, rest );
	}

	bool named = !rest.ref->keys.empty ( );
	value given [ 4 ] = { args [ 0 ], args [ 1 ], args [ 3 ], rest };

	return py_call_named ( m, meta, given, named ? 4 : 3, named, out );
}

bool script::py_annotate ( machine& m, bool attach, py_args& given, value& out ) {
	if ( given.count < 2 )
		return vm_raise ( m, "TypeError", "annotation needs two values" );

	if ( attach ) {
		if ( given.items [ 0 ].ref )
			map_put ( *m.memory, *given.items [ 0 ].ref, "__annotations__", given.items [ 1 ] );

		out = given.items [ 0 ];

		return true;
	}

	out = given.items [ 0 ];

	if ( out.type == kind::FUNCTION )
		map_put ( *m.memory, *out.ref, "__forward__", given.items [ 1 ] );

	return true;
}

bool script::py_own_annotations ( machine& m, const value& owner, value& out ) {
	int32_t at = map_find_text ( *owner.ref, "__annotations__" );

	if ( at < 0 ) {
		out = make_map ( *m.memory );
		map_put ( *m.memory, *owner.ref, "__annotations__", out );

		return true;
	}

	value stored = owner.ref->items [ at ];
	bool lazy = false;

	if ( stored.type != kind::MAP ) {
		out = stored;

		return true;
	}

	for ( const value& each : stored.ref->items )
		lazy = lazy || ( each.type == kind::FUNCTION && each.ref->text.is ( "__annotate__" ) );

	if ( !lazy ) {
		out = stored;

		return true;
	}

	value made = make_map ( *m.memory );

	for ( int32_t i = 0; i < stored.ref->keys.count ( ); i++ ) {
		value item = stored.ref->items [ i ];

		if ( item.type == kind::FUNCTION && item.ref->text.is ( "__annotate__" ) && !py_call_value ( m, item, nullptr, 0, item ) )
			return false;

		map_put ( *made.ref, stored.ref->keys [ i ], item );
	}

	map_put ( *m.memory, *owner.ref, "__annotations__", made );
	out = made;

	return true;
}

bool script::py_class_dunder ( machine& m, const value& cls, const char* name, const value* args, int32_t count, value& out, bool& found ) {
	value meta = py_meta_of ( cls );
	value item;

	found = false;

	if ( meta.type != kind::CLASS || !py_class_find ( meta, name, item ) || item.type != kind::FUNCTION )
		return true;

	value given [ 4 ];

	given [ 0 ] = cls;

	for ( int32_t i = 0; i < count && i < 3; i++ )
		given [ i + 1 ] = args [ i ];

	found = true;

	return py_call_value ( m, item, given, count + 1, out );
}