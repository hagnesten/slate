#include "comp/parts/parts.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const comp::merge_modes [ merge_count ] = { "add", "subtract", "intersect", "exclude" };

int32_t comp::merge_find ( const char* name ) {
	for ( int32_t i = 0; i < merge_count; i++ )
		if ( base::equal_loose ( merge_modes [ i ], name ) )
			return i;

	return -1;
}

void comp::part_outline ( const shape_part& from, draw::outline& out ) {
	draw::outline_clear ( out );

	if ( from.form.is ( "path" ) )
		bezier_outline ( from.path, out );
	else if ( from.form.is ( "ellipse" ) )
		draw::outline_ellipse ( out, from.x, from.y, from.width * 0.5f, from.height * 0.5f );
	else if ( from.form.is ( "star" ) || from.form.is ( "polygon" ) )
		draw::outline_star ( out, from.x, from.y, base::most ( from.points, 3 ), from.width * 0.5f, from.form.is ( "star" ) ? from.width * 0.5f * base::clamp ( from.inner, 1.0f, 100.0f ) / 100.0f : 0.0f );
	else
		draw::outline_rect ( out, from.x - from.width * 0.5f, from.y - from.height * 0.5f, from.width, from.height, from.roundness );
}

void comp::part_write ( const shape_part& from, base::json& out ) {
	base::json_put ( out, "form", from.form.get ( ) );
	base::json_put ( out, "merge", from.merge.get ( ) );
	base::json_put ( out, "x", static_cast < double > ( from.x ) );
	base::json_put ( out, "y", static_cast < double > ( from.y ) );
	base::json_put ( out, "width", static_cast < double > ( from.width ) );
	base::json_put ( out, "height", static_cast < double > ( from.height ) );
	base::json_put ( out, "roundness", static_cast < double > ( from.roundness ) );
	base::json_put ( out, "inner", static_cast < double > ( from.inner ) );
	base::json_put ( out, "points", static_cast < double > ( from.points ) );

	if ( from.form.is ( "path" ) )
		bezier_write ( from.path, base::json_set ( out, "path" ) );
}

void comp::part_read ( const base::json& from, shape_part& out ) {
	const base::json* path = base::json_find ( from, "path" );

	out = shape_part { };
	out.form = base::text ( base::json_text ( from, "form", "rectangle" ) );
	out.merge = base::text ( base::json_text ( from, "merge", "add" ) );
	out.x = static_cast < float > ( base::json_number ( from, "x", 0.0 ) );
	out.y = static_cast < float > ( base::json_number ( from, "y", 0.0 ) );
	out.width = static_cast < float > ( base::json_number ( from, "width", 100.0 ) );
	out.height = static_cast < float > ( base::json_number ( from, "height", 100.0 ) );
	out.roundness = static_cast < float > ( base::json_number ( from, "roundness", 0.0 ) );
	out.inner = static_cast < float > ( base::json_number ( from, "inner", 50.0 ) );
	out.points = static_cast < int32_t > ( base::json_number ( from, "points", 5.0 ) );

	if ( path )
		bezier_read ( *path, out.path );
}

void comp::path_at ( const bezier& rest, const base::list < path_key >& keys, double time, bezier& out ) {
	if ( keys.empty ( ) ) {
		out = rest;

		return;
	}

	if ( time <= keys [ 0 ].time || keys.count ( ) == 1 ) {
		out = keys [ 0 ].shape;

		return;
	}

	if ( time >= keys.back ( ).time ) {
		out = keys.back ( ).shape;

		return;
	}

	int32_t at = 0;

	while ( at + 2 < keys.count ( ) && time > keys [ at + 1 ].time )
		at++;

	const bezier& from = keys [ at ].shape;
	const bezier& to = keys [ at + 1 ].shape;
	float t = static_cast < float > ( ( time - keys [ at ].time ) / base::most ( keys [ at + 1 ].time - keys [ at ].time, 0.000001 ) );

	out = from;

	if ( from.values.count ( ) != to.values.count ( ) )
		return;

	for ( int32_t i = 0; i < out.values.count ( ); i++ )
		out.values [ i ] = base::mix ( from.values [ i ], to.values [ i ], t );
}

void comp::path_keys_write ( const base::list < path_key >& from, base::json& out ) {
	out.kind = base::json_kind::ARRAY;

	for ( const path_key& each : from ) {
		base::json& made = base::json_add ( out );

		base::json_put ( made, "time", each.time );
		bezier_write ( each.shape, base::json_set ( made, "shape" ) );
	}
}

void comp::path_keys_read ( const base::json* from, base::list < path_key >& out ) {
	out.clear ( );

	for ( int32_t i = 0; from && i < from->items.count ( ); i++ ) {
		const base::json* shape = base::json_find ( from->items [ i ], "shape" );
		path_key& made = out.emplace ( );

		made.time = base::json_number ( from->items [ i ], "time", 0.0 );

		if ( shape )
			bezier_read ( *shape, made.shape );
	}
}

void comp::cover_merge ( draw::cover& into, const draw::cover& with, int32_t mode ) {
	bool grows = mode == 0 || mode == 3;
	int32_t x0 = grows ? base::least ( into.x, with.x ) : into.x;
	int32_t y0 = grows ? base::least ( into.y, with.y ) : into.y;
	int32_t x1 = grows ? base::most ( into.x + into.width, with.x + with.width ) : into.x + into.width;
	int32_t y1 = grows ? base::most ( into.y + into.height, with.y + with.height ) : into.y + into.height;
	draw::cover made;

	if ( into.width <= 0 || into.height <= 0 ) {
		if ( grows )
			into = with;

		return;
	}

	made.x = x0;
	made.y = y0;
	made.width = base::most ( x1 - x0, 0 );
	made.height = base::most ( y1 - y0, 0 );
	made.alpha.resize ( made.width * made.height );

	for ( int32_t y = y0; y < y1; y++ ) {
		for ( int32_t x = x0; x < x1; x++ ) {
			bool in_a = x >= into.x && y >= into.y && x < into.x + into.width && y < into.y + into.height;
			bool in_b = x >= with.x && y >= with.y && x < with.x + with.width && y < with.y + with.height;
			float a = in_a ? into.alpha [ ( y - into.y ) * into.width + x - into.x ] : 0.0f;
			float b = in_b ? with.alpha [ ( y - with.y ) * with.width + x - with.x ] : 0.0f;
			float value = mode == 0 ? base::most ( a, b ) : mode == 1 ? a * ( 1.0f - b ) : mode == 2 ? base::least ( a, b ) : base::absolute ( a - b );

			made.alpha [ ( y - y0 ) * made.width + x - x0 ] = value;
		}
	}

	into = static_cast < draw::cover&& > ( made );
}