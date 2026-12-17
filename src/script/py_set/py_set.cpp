#include "script/py_set/py_set.h"
#include "script/py_extras/py_extras.h"
#include "base/strings/strings.h"

script::value script::py_set_make ( heap& memory, bool frozen ) {
	value made = make_map ( memory );

	made.ref->role = value_role_set;
	made.ref->frozen = frozen;

	return made;
}

bool script::py_hashable ( machine& m, const value& item ) {
	bool loose = ( item.type == kind::LIST && !item.ref->frozen ) || ( item.type == kind::MAP && !( value_is_set ( item ) && item.ref->frozen ) );

	if ( loose ) {
		base::writer text;

		text.add ( "unhashable type: '" ).add ( type_name_in ( item, style::PYTHON ) ).add ( "'" );

		return vm_raise ( m, "TypeError", text.get ( ) );
	}

	if ( item.type == kind::LIST )
		for ( const value& each : item.ref->items )
			if ( !py_hashable ( m, each ) )
				return false;

	return true;
}

bool script::py_set_add ( machine& m, object& into, const value& item ) {
	int32_t at = -1;

	if ( !py_hashable ( m, item ) || !py_map_find ( m, into, item, at ) )
		return false;

	if ( at < 0 )
		map_put ( into, item, make_none ( ) );

	return true;
}

bool script::py_set_fill ( machine& m, object& into, const value& from ) {
	base::list < value > items;

	if ( !py_iterate ( m, from, items ) )
		return false;

	for ( const value& each : items )
		if ( !py_set_add ( m, into, each ) )
			return false;

	return true;
}

bool script::py_set_of ( machine& m, const value& from, value& out ) {
	if ( value_is_set ( from ) ) {
		out = from;

		return true;
	}

	out = py_set_make ( *m.memory, false );

	return py_set_fill ( m, *out.ref, from );
}

bool script::py_set_has ( const object& set, const value& item ) {
	return map_find ( set, item ) >= 0;
}

void script::py_set_remove ( object& set, int32_t at ) {
	set.keys.remove_at ( at );
	set.items.remove_at ( at );
}

bool script::py_set_combine ( machine& m, py which, const value& self, const value* others, int32_t count, value& out ) {
	out = py_set_make ( *m.memory, self.ref->frozen );

	if ( which == py::SET_UNION ) {
		out.ref->keys = self.ref->keys;
		out.ref->items = self.ref->items;

		for ( int32_t i = 0; i < count; i++ )
			if ( !py_set_fill ( m, *out.ref, others [ i ] ) )
				return false;

		return true;
	}

	base::list < value > sets;

	for ( int32_t i = 0; i < count; i++ ) {
		value one;

		if ( !py_set_of ( m, others [ i ], one ) )
			return false;

		sets.push ( one );
	}

	if ( which == py::SET_SYMMETRIC_DIFFERENCE ) {
		for ( const value& each : self.ref->keys )
			if ( !py_set_has ( *sets [ 0 ].ref, each ) )
				map_put ( *out.ref, each, make_none ( ) );

		for ( const value& each : sets [ 0 ].ref->keys )
			if ( !py_set_has ( *self.ref, each ) )
				map_put ( *out.ref, each, make_none ( ) );

		return true;
	}

	for ( const value& each : self.ref->keys ) {
		bool keep = true;

		for ( const value& other : sets ) {
			bool inside = py_set_has ( *other.ref, each );

			if ( which == py::SET_INTERSECTION ? !inside : inside )
				keep = false;
		}

		if ( keep )
			map_put ( *out.ref, each, make_none ( ) );
	}

	return true;
}

bool script::py_set_call ( machine& m, py which, py_args& given, value& out ) {
	const char* name = py_names [ static_cast < int32_t > ( which ) ];

	if ( which == py::SET || which == py::FROZENSET ) {
		if ( !py_need ( m, name, given, 0, 1 ) )
			return false;

		out = py_set_make ( *m.memory, which == py::FROZENSET );

		return given.count == 0 || py_set_fill ( m, *out.ref, given.items [ 0 ] );
	}

	value self = given.items [ 0 ];
	value* others = given.items + 1;
	int32_t count = given.count - 1;

	switch ( which ) {
		case py::SET_ADD:
			return py_need ( m, name, given, 2, 2 ) && py_set_add ( m, *self.ref, given.items [ 1 ] );
		case py::SET_REMOVE:
		case py::SET_DISCARD: {
			if ( !py_need ( m, name, given, 2, 2 ) || !py_hashable ( m, given.items [ 1 ] ) )
				return false;

			int32_t at = map_find ( *self.ref, given.items [ 1 ] );

			if ( at >= 0 ) {
				py_set_remove ( *self.ref, at );

				return true;
			}

			if ( which == py::SET_DISCARD )
				return true;

			base::writer text;

			py_repr ( given.items [ 1 ], text );

			return vm_raise ( m, "KeyError", text.get ( ) );
		}
		case py::SET_POP:
			if ( !py_need ( m, name, given, 1, 1 ) )
				return false;

			if ( self.ref->keys.empty ( ) )
				return vm_raise ( m, "KeyError", "'pop from an empty set'" );

			out = self.ref->keys [ 0 ];
			py_set_remove ( *self.ref, 0 );

			return true;
		case py::SET_CLEAR:
			self.ref->keys.clear ( );
			self.ref->items.clear ( );

			return true;
		case py::SET_COPY:
			out = py_set_make ( *m.memory, self.ref->frozen );
			out.ref->keys = self.ref->keys;
			out.ref->items = self.ref->items;

			return true;
		case py::SET_UNION:
		case py::SET_INTERSECTION:
		case py::SET_DIFFERENCE:
			return py_set_combine ( m, which, self, others, count, out );
		case py::SET_SYMMETRIC_DIFFERENCE:
			return py_need ( m, name, given, 2, 2 ) && py_set_combine ( m, which, self, others, count, out );
		case py::SET_UPDATE:
		case py::SET_INTERSECTION_UPDATE:
		case py::SET_DIFFERENCE_UPDATE:
		case py::SET_SYMMETRIC_DIFFERENCE_UPDATE: {
			py plain = which == py::SET_UPDATE ? py::SET_UNION : which == py::SET_INTERSECTION_UPDATE ? py::SET_INTERSECTION : which == py::SET_DIFFERENCE_UPDATE ? py::SET_DIFFERENCE : py::SET_SYMMETRIC_DIFFERENCE;
			value made;

			if ( plain == py::SET_SYMMETRIC_DIFFERENCE && !py_need ( m, name, given, 2, 2 ) )
				return false;

			if ( !py_set_combine ( m, plain, self, others, count, made ) )
				return false;

			self.ref->keys = made.ref->keys;
			self.ref->items = made.ref->items;

			return true;
		}
		case py::SET_ISSUBSET:
		case py::SET_ISSUPERSET:
		case py::SET_ISDISJOINT: {
			value other;

			if ( !py_need ( m, name, given, 2, 2 ) || !py_set_of ( m, given.items [ 1 ], other ) )
				return false;

			const value& small = which == py::SET_ISSUPERSET ? other : self;
			const value& large = which == py::SET_ISSUPERSET ? self : other;
			bool result = true;

			for ( const value& each : small.ref->keys ) {
				bool inside = py_set_has ( *large.ref, each );

				if ( which == py::SET_ISDISJOINT ? inside : !inside )
					result = false;
			}

			out = make_bool ( result );

			return true;
		}
		default:
			return vm_fail ( m, "unknown set method" );
	}
}

bool script::py_set_binary ( machine& m, op how, const value& a, const value& b, value& out, bool& handled ) {
	handled = false;

	if ( !value_is_set ( a ) || !value_is_set ( b ) )
		return true;

	py which = how == op::BIT_OR ? py::SET_UNION : how == op::BIT_AND ? py::SET_INTERSECTION : how == op::SUBTRACT ? py::SET_DIFFERENCE : how == op::BIT_XOR ? py::SET_SYMMETRIC_DIFFERENCE : py::COUNT;

	if ( which != py::COUNT ) {
		handled = true;

		return py_set_combine ( m, which, a, &b, 1, out );
	}

	if ( how != op::LESS && how != op::LESS_EQUAL && how != op::GREATER && how != op::GREATER_EQUAL )
		return true;

	const value& small = how == op::LESS || how == op::LESS_EQUAL ? a : b;
	const value& large = how == op::LESS || how == op::LESS_EQUAL ? b : a;
	bool inside = true;

	for ( const value& each : small.ref->keys )
		if ( !py_set_has ( *large.ref, each ) )
			inside = false;

	if ( how == op::LESS || how == op::GREATER )
		inside = inside && small.ref->keys.count ( ) < large.ref->keys.count ( );

	handled = true;
	out = make_bool ( inside );

	return true;
}