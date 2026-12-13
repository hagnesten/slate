#include "comp/mask/mask.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const comp::mask_modes [ mask_mode_count ] = { "add", "subtract", "intersect", "difference", "lighten", "darken", "none" };

bool comp::mask_mode_known ( const char* name ) {
	for ( int32_t i = 0; i < mask_mode_count; i++ )
		if ( base::equal ( name, mask_modes [ i ] ) )
			return true;

	return false;
}

comp::mask comp::mask_make ( const char* name, const char* form, float x, float y, float width, float height ) {
	mask made;

	made.name = base::text ( name );
	made.form = base::text ( form );
	made.mode = base::text ( "add" );
	made.properties.push ( property_make ( "position", 2, x, y ) );
	made.properties.push ( property_make ( "size", 2, width, height ) );
	made.properties.push ( property_make ( "roundness", 1, 0.0f ) );
	made.properties.push ( property_make ( "feather", 1, 0.0f ) );
	made.properties.push ( property_make ( "opacity", 1, 100.0f ) );
	made.properties.push ( property_make ( "expansion", 1, 0.0f ) );

	return made;
}

comp::property* comp::mask_property ( mask& in, const char* name ) {
	for ( property& each : in.properties )
		if ( base::equal_loose ( each.name.get ( ), name ) )
			return &each;

	return nullptr;
}

const comp::property* comp::mask_property ( const mask& in, const char* name ) {
	for ( const property& each : in.properties )
		if ( base::equal_loose ( each.name.get ( ), name ) )
			return &each;

	return nullptr;
}

float comp::mask_value ( const mask& in, const char* name, double time, int32_t part ) {
	const property* found = mask_property ( in, name );
	float value [ 4 ] = { };

	if ( found )
		property_at ( *found, time, value );

	return value [ part ];
}

void comp::mask_path_at ( const mask& from, double time, bezier& out ) {
	int32_t count = from.shapes.count ( );

	if ( count == 0 ) {
		out = from.path;

		return;
	}

	if ( time <= from.shapes [ 0 ].time ) {
		out = from.shapes [ 0 ].path;

		return;
	}

	if ( time >= from.shapes [ count - 1 ].time ) {
		out = from.shapes [ count - 1 ].path;

		return;
	}

	int32_t at = 0;

	while ( at + 1 < count && from.shapes [ at + 1 ].time <= time )
		at++;

	const bezier& early = from.shapes [ at ].path;
	const bezier& late = from.shapes [ at + 1 ].path;
	float t = static_cast < float > ( ( time - from.shapes [ at ].time ) / ( from.shapes [ at + 1 ].time - from.shapes [ at ].time ) );

	out = early;

	if ( early.values.count ( ) != late.values.count ( ) )
		return;

	for ( int32_t i = 0; i < out.values.count ( ); i++ )
		out.values [ i ] = base::mix ( early.values [ i ], late.values [ i ], t );
}

void comp::mask_set_shape ( mask& into, double time, const bezier& path ) {
	for ( mask_shape& each : into.shapes ) {
		if ( base::absolute ( static_cast < float > ( each.time - time ) ) < 0.0001f ) {
			each.path = path;

			return;
		}
	}

	mask_shape& made = into.shapes.emplace ( );

	made.time = time;
	made.path = path;

	for ( int32_t i = into.shapes.count ( ) - 1; i > 0 && into.shapes [ i - 1 ].time > into.shapes [ i ].time; i-- ) {
		mask_shape held = into.shapes [ i ];

		into.shapes [ i ] = into.shapes [ i - 1 ];
		into.shapes [ i - 1 ] = held;
	}
}

void comp::mask_feather_cover ( const mask& from, double time, const draw::affine& place, int32_t width, int32_t height, base::list < float >& one ) {
	bezier path;
	base::list < float > points;
	base::list < float > feathers;
	base::list < float > nearest;
	base::list < float > reach;

	mask_path_at ( from, time, path );

	int32_t count = bezier_count ( path );
	const float* v = path.values.data ( );
	float widest = 0.0f;

	if ( count < 2 )
		return;

	for ( int32_t i = 0; i < count; i++ ) {
		const float* a = v + i * 6;
		const float* b = v + ( ( i + 1 ) % count ) * 6;
		float fa = i < from.point_feather.count ( ) ? from.point_feather [ i ] : 0.0f;
		float fb = ( i + 1 ) % count < from.point_feather.count ( ) ? from.point_feather [ ( i + 1 ) % count ] : 0.0f;

		if ( i == count - 1 && !path.closed )
			break;

		for ( int32_t s = 0; s < 16; s++ ) {
			float t = static_cast < float > ( s ) / 16.0f;
			float u = 1.0f - t;
			float px = u * u * u * a [ 0 ] + 3.0f * u * u * t * ( a [ 0 ] + a [ 4 ] ) + 3.0f * u * t * t * ( b [ 0 ] + b [ 2 ] ) + t * t * t * b [ 0 ];
			float py = u * u * u * a [ 1 ] + 3.0f * u * u * t * ( a [ 1 ] + a [ 5 ] ) + 3.0f * u * t * t * ( b [ 1 ] + b [ 3 ] ) + t * t * t * b [ 1 ];
			float x = 0.0f;
			float y = 0.0f;

			draw::affine_apply ( place, px + mask_value ( from, "position", time, 0 ), py + mask_value ( from, "position", time, 1 ), x, y );
			points.push ( x );
			points.push ( y );
			feathers.push ( base::mix ( fa, fb, t ) );
			widest = base::most ( widest, base::mix ( fa, fb, t ) );
		}
	}

	if ( path.closed && points.count ( ) >= 2 ) {
		points.push ( points [ 0 ] );
		points.push ( points [ 1 ] );
		feathers.push ( feathers [ 0 ] );
	}

	if ( widest <= 0.0f )
		return;

	nearest.resize ( width * height );
	reach.resize ( width * height );

	for ( int32_t i = 0; i < width * height; i++ ) {
		nearest [ i ] = 1.0e30f;
		reach [ i ] = 0.0f;
	}

	for ( int32_t s = 0; s + 1 < feathers.count ( ); s++ ) {
		float ax = points [ s * 2 ];
		float ay = points [ s * 2 + 1 ];
		float bx = points [ s * 2 + 2 ];
		float by = points [ s * 2 + 3 ];
		float vx = bx - ax;
		float vy = by - ay;
		float span = vx * vx + vy * vy;
		float band = base::most ( feathers [ s ], feathers [ s + 1 ] ) + 1.0f;
		int32_t left = base::most ( static_cast < int32_t > ( base::least ( ax, bx ) - band ), 0 );
		int32_t right = base::least ( static_cast < int32_t > ( base::most ( ax, bx ) + band ) + 1, width - 1 );
		int32_t top = base::most ( static_cast < int32_t > ( base::least ( ay, by ) - band ), 0 );
		int32_t bottom = base::least ( static_cast < int32_t > ( base::most ( ay, by ) + band ) + 1, height - 1 );

		for ( int32_t y = top; y <= bottom; y++ ) {
			for ( int32_t x = left; x <= right; x++ ) {
				float dx = static_cast < float > ( x ) + 0.5f - ax;
				float dy = static_cast < float > ( y ) + 0.5f - ay;
				float along = span > 0.0001f ? base::clamp ( ( dx * vx + dy * vy ) / span, 0.0f, 1.0f ) : 0.0f;
				float ex = dx - vx * along;
				float ey = dy - vy * along;
				float far = base::root ( ex * ex + ey * ey );
				int32_t at = y * width + x;

				if ( far < nearest [ at ] ) {
					nearest [ at ] = far;
					reach [ at ] = base::mix ( feathers [ s ], feathers [ s + 1 ], along );
				}
			}
		}
	}

	for ( int32_t i = 0; i < width * height; i++ ) {
		if ( reach [ i ] <= 0.0f || nearest [ i ] > reach [ i ] )
			continue;

		float inside = one [ i ] >= 0.5f ? 1.0f : -1.0f;

		one [ i ] = base::clamp ( 0.5f + inside * nearest [ i ] / reach [ i ] * 0.5f, 0.0f, 1.0f );
	}
}

void comp::mask_outline ( const mask& from, double time, draw::outline& out ) {
	float x = mask_value ( from, "position", time, 0 );
	float y = mask_value ( from, "position", time, 1 );
	float wide = mask_value ( from, "size", time, 0 );
	float tall = mask_value ( from, "size", time, 1 );

	if ( from.form.is ( "path" ) ) {
		draw::outline local;
		bezier path;

		mask_path_at ( from, time, path );
		bezier_outline ( path, local );

		if ( !local.open.empty ( ) )
			local.open [ 0 ] = false;

		draw::outline_place ( local, draw::affine_move ( x, y ) );
		draw::outline_join ( out, local );

		return;
	}

	if ( wide <= 0.0f || tall <= 0.0f )
		return;

	if ( from.form.is ( "ellipse" ) )
		draw::outline_ellipse ( out, x, y, wide * 0.5f, tall * 0.5f );
	else
		draw::outline_rect ( out, x - wide * 0.5f, y - tall * 0.5f, wide, tall, mask_value ( from, "roundness", time ) );
}

float comp::mask_combine ( const char* mode, float before, float now ) {
	if ( base::equal ( mode, "subtract" ) )
		return before * ( 1.0f - now );

	if ( base::equal ( mode, "intersect" ) )
		return before * now;

	if ( base::equal ( mode, "difference" ) )
		return base::absolute ( before - now );

	if ( base::equal ( mode, "lighten" ) )
		return base::most ( before, now );

	if ( base::equal ( mode, "darken" ) )
		return base::least ( before, now );

	if ( base::equal ( mode, "none" ) )
		return before;

	return before + now - before * now;
}

void comp::mask_write ( const mask& from, base::json& out ) {
	base::json_put ( out, "name", from.name.get ( ) );
	base::json_put ( out, "form", from.form.get ( ) );
	base::json_put ( out, "mode", from.mode.get ( ) );
	base::json_put ( out, "inverted", from.inverted );

	if ( from.form.is ( "path" ) )
		bezier_write ( from.path, base::json_set ( out, "path" ) );

	for ( const mask_shape& each : from.shapes ) {
		base::json& made = base::json_add ( base::json_set ( out, "shapes" ) );

		base::json_put ( made, "time", each.time );
		bezier_write ( each.path, base::json_set ( made, "path" ) );
	}

	for ( float each : from.point_feather ) {
		base::json& part = base::json_add ( base::json_set ( out, "point_feather" ) );

		part.kind = base::json_kind::NUMBER;
		part.number = each;
	}

	base::json& properties = base::json_set ( out, "properties" );

	properties.kind = base::json_kind::ARRAY;

	for ( const property& each : from.properties )
		property_write ( each, base::json_add ( properties ) );
}

bool comp::mask_read ( const base::json& from, mask& out ) {
	const base::json* properties = base::json_find ( from, "properties" );
	const base::json* path = base::json_find ( from, "path" );

	if ( !properties || properties->kind != base::json_kind::ARRAY )
		return false;

	out = mask { };
	out.name = base::text ( base::json_text ( from, "name", "" ) );
	out.form = base::text ( base::json_text ( from, "form", "rectangle" ) );
	out.mode = base::text ( base::json_text ( from, "mode", "add" ) );
	out.inverted = base::json_flag ( from, "inverted", false );

	if ( path )
		bezier_read ( *path, out.path );

	const base::json* shapes = base::json_find ( from, "shapes" );
	const base::json* feathers = base::json_find ( from, "point_feather" );

	for ( int32_t i = 0; shapes && i < shapes->items.count ( ); i++ ) {
		const base::json* each = base::json_find ( shapes->items [ i ], "path" );
		mask_shape& made = out.shapes.emplace ( );

		made.time = base::json_number ( shapes->items [ i ], "time", 0.0 );

		if ( each )
			bezier_read ( *each, made.path );
	}

	for ( int32_t i = 0; feathers && i < feathers->items.count ( ); i++ )
		out.point_feather.push ( static_cast < float > ( feathers->items [ i ].number ) );

	for ( const base::json& each : properties->items ) {
		property made;

		if ( !property_read ( each, made ) )
			return false;

		out.properties.push ( made );
	}

	return mask_mode_known ( out.mode.get ( ) );
}