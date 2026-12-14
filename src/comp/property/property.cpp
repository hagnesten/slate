#include "comp/property/property.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* comp::key_mode_name ( key_mode mode ) {
	return mode == key_mode::BEZIER ? "bezier" : mode == key_mode::HOLD ? "hold" : "linear";
}

comp::key_mode comp::key_mode_from ( const char* name ) {
	if ( base::equal_loose ( name, "bezier" ) || base::equal_loose ( name, "ease" ) )
		return key_mode::BEZIER;

	if ( base::equal_loose ( name, "hold" ) )
		return key_mode::HOLD;

	return key_mode::LINEAR;
}

comp::property comp::property_make ( const char* name, int32_t size, float a, float b, float c, float d ) {
	property made;

	made.name = base::text ( name );
	made.size = base::clamp ( size, 1, 4 );
	made.value [ 0 ] = a;
	made.value [ 1 ] = b;
	made.value [ 2 ] = c;
	made.value [ 3 ] = d;

	return made;
}

bool comp::key_curved ( const keyframe& from, const keyframe& to, int32_t size ) {
	if ( size < 2 )
		return false;

	for ( int32_t i = 0; i < size && i < 3; i++ )
		if ( from.path_out [ i ] != 0.0f || to.path_in [ i ] != 0.0f )
			return true;

	return false;
}

void comp::key_path_point ( const keyframe& from, const keyframe& to, int32_t size, float u, float* out ) {
	float inv = 1.0f - u;

	for ( int32_t i = 0; i < size; i++ ) {
		float tangent_out = i < 3 ? from.path_out [ i ] : 0.0f;
		float tangent_in = i < 3 ? to.path_in [ i ] : 0.0f;
		float p1 = from.value [ i ] + tangent_out;
		float p2 = to.value [ i ] + tangent_in;

		out [ i ] = inv * inv * inv * from.value [ i ] + 3.0f * inv * inv * u * p1 + 3.0f * inv * u * u * p2 + u * u * u * to.value [ i ];
	}
}

float comp::key_path_place ( const keyframe& from, const keyframe& to, int32_t size, float share ) {
	float lengths [ key_path_steps + 1 ] = { };
	float last [ 4 ] = { };
	float now [ 4 ] = { };

	key_path_point ( from, to, size, 0.0f, last );

	for ( int32_t k = 1; k <= key_path_steps; k++ ) {
		float sum = 0.0f;

		key_path_point ( from, to, size, static_cast < float > ( k ) / static_cast < float > ( key_path_steps ), now );

		for ( int32_t i = 0; i < size; i++ ) {
			sum += ( now [ i ] - last [ i ] ) * ( now [ i ] - last [ i ] );
			last [ i ] = now [ i ];
		}

		lengths [ k ] = lengths [ k - 1 ] + base::root ( sum );
	}

	float total = lengths [ key_path_steps ];

	if ( total <= 0.0f )
		return share;

	float wanted = base::clamp ( share, 0.0f, 1.0f ) * total;
	int32_t k = 1;

	while ( k < key_path_steps && lengths [ k ] < wanted )
		k++;

	float piece = lengths [ k ] - lengths [ k - 1 ];
	float inside = piece > 0.0f ? ( wanted - lengths [ k - 1 ] ) / piece : 0.0f;

	return ( static_cast < float > ( k - 1 ) + inside ) / static_cast < float > ( key_path_steps );
}

float comp::key_distance ( const keyframe& from, const keyframe& to, int32_t size ) {
	if ( key_curved ( from, to, size ) ) {
		float last [ 4 ] = { };
		float now [ 4 ] = { };
		float total = 0.0f;

		key_path_point ( from, to, size, 0.0f, last );

		for ( int32_t k = 1; k <= key_path_steps; k++ ) {
			float sum = 0.0f;

			key_path_point ( from, to, size, static_cast < float > ( k ) / static_cast < float > ( key_path_steps ), now );

			for ( int32_t i = 0; i < size; i++ ) {
				sum += ( now [ i ] - last [ i ] ) * ( now [ i ] - last [ i ] );
				last [ i ] = now [ i ];
			}

			total += base::root ( sum );
		}

		return total;
	}

	float sum = 0.0f;

	for ( int32_t i = 0; i < size; i++ )
		sum += ( to.value [ i ] - from.value [ i ] ) * ( to.value [ i ] - from.value [ i ] );

	return base::root ( sum );
}

float comp::key_progress ( const keyframe& from, const keyframe& to, int32_t size, float t ) {
	if ( from.mode_out == key_mode::HOLD )
		return 0.0f;

	if ( from.mode_out == key_mode::LINEAR && to.mode_in == key_mode::LINEAR )
		return t;

	float span = static_cast < float > ( to.time - from.time );
	float far = key_distance ( from, to, size );

	if ( span <= 0.0f || far <= 0.0f )
		return t;

	float even = far / span;
	float out_reach = from.mode_out == key_mode::BEZIER ? base::clamp ( from.influence_out, 0.1f, 100.0f ) / 100.0f : 1.0f / 3.0f;
	float in_reach = to.mode_in == key_mode::BEZIER ? base::clamp ( to.influence_in, 0.1f, 100.0f ) / 100.0f : 1.0f / 3.0f;
	float out_speed = from.mode_out == key_mode::BEZIER ? from.speed_out : even;
	float in_speed = to.mode_in == key_mode::BEZIER ? to.speed_in : even;
	float x1 = out_reach;
	float y1 = out_speed * out_reach * span / far;
	float x2 = 1.0f - in_reach;
	float y2 = 1.0f - in_speed * in_reach * span / far;
	float low = 0.0f;
	float high = 1.0f;
	float s = t;

	if ( x1 > x2 ) {
		float middle = ( x1 + x2 ) * 0.5f;

		x1 = middle;
		x2 = middle;
	}

	for ( int32_t i = 0; i < 24; i++ ) {
		float inv = 1.0f - s;
		float x = 3.0f * inv * inv * s * x1 + 3.0f * inv * s * s * x2 + s * s * s;

		if ( x < t )
			low = s;
		else
			high = s;

		s = ( low + high ) * 0.5f;
	}

	float inv = 1.0f - s;

	return 3.0f * inv * inv * s * y1 + 3.0f * inv * s * s * y2 + s * s * s;
}

void comp::property_at ( const property& from, double time, float* out ) {
	int32_t count = from.keys.count ( );

	for ( int32_t i = 0; i < from.size; i++ )
		out [ i ] = from.value [ i ];

	if ( count == 0 )
		return;

	int32_t after = 0;

	while ( after < count && from.keys [ after ].time <= time )
		after++;

	const keyframe& first = from.keys [ after == 0 ? 0 : after - 1 ];

	if ( after == 0 || after == count ) {
		for ( int32_t i = 0; i < from.size; i++ )
			out [ i ] = first.value [ i ];

		return;
	}

	const keyframe& second = from.keys [ after ];
	float t = static_cast < float > ( ( time - first.time ) / ( second.time - first.time ) );
	float p = key_progress ( first, second, from.size, t );

	if ( key_curved ( first, second, from.size ) && first.mode_out != key_mode::HOLD ) {
		key_path_point ( first, second, from.size, key_path_place ( first, second, from.size, p ), out );

		return;
	}

	for ( int32_t i = 0; i < from.size; i++ )
		out [ i ] = first.value [ i ] + ( second.value [ i ] - first.value [ i ] ) * p;
}

int32_t comp::property_key_at ( const property& from, double time ) {
	for ( int32_t i = 0; i < from.keys.count ( ); i++ )
		if ( base::absolute ( static_cast < float > ( from.keys [ i ].time - time ) ) < 0.00001f )
			return i;

	return -1;
}

comp::keyframe& comp::property_set_key ( property& into, double time, const float* value ) {
	int32_t found = property_key_at ( into, time );

	if ( found < 0 ) {
		int32_t at = 0;

		while ( at < into.keys.count ( ) && into.keys [ at ].time < time )
			at++;

		into.keys.emplace ( );

		for ( int32_t i = into.keys.count ( ) - 1; i > at; i-- )
			into.keys [ i ] = into.keys [ i - 1 ];

		into.keys [ at ] = keyframe { };
		into.keys [ at ].time = time;
		found = at;
	}

	for ( int32_t i = 0; i < into.size; i++ )
		into.keys [ found ].value [ i ] = value [ i ];

	return into.keys [ found ];
}

bool comp::property_remove_key ( property& into, double time ) {
	int32_t found = property_key_at ( into, time );

	if ( found < 0 )
		return false;

	if ( into.keys.count ( ) == 1 )
		for ( int32_t i = 0; i < into.size; i++ )
			into.value [ i ] = into.keys [ 0 ].value [ i ];

	into.keys.remove_at ( found );

	return true;
}

void comp::property_set ( property& into, const float* value ) {
	for ( int32_t i = 0; i < into.size; i++ )
		into.value [ i ] = value [ i ];
}

void comp::property_write ( const property& from, base::json& out ) {
	base::json_put ( out, "name", from.name.get ( ) );

	if ( !from.expression.empty ( ) )
		base::json_put ( out, "expression", from.expression.get ( ) );

	for ( int32_t i = 0; i < from.size; i++ ) {
		base::json& part = base::json_add ( base::json_set ( out, "value" ) );

		part.kind = base::json_kind::NUMBER;
		part.number = from.value [ i ];
	}

	if ( from.keys.empty ( ) )
		return;

	base::json& keys = base::json_set ( out, "keys" );

	for ( const keyframe& key : from.keys ) {
		base::json& made = base::json_add ( keys );

		base::json_put ( made, "time", key.time );

		for ( int32_t i = 0; i < from.size; i++ ) {
			base::json& part = base::json_add ( base::json_set ( made, "value" ) );

			part.kind = base::json_kind::NUMBER;
			part.number = key.value [ i ];
		}

		base::json_put ( made, "in", key_mode_name ( key.mode_in ) );
		base::json_put ( made, "out", key_mode_name ( key.mode_out ) );

		if ( key.mode_in == key_mode::BEZIER ) {
			base::json_put ( made, "influence_in", static_cast < double > ( key.influence_in ) );
			base::json_put ( made, "speed_in", static_cast < double > ( key.speed_in ) );
		}

		if ( key.mode_out == key_mode::BEZIER ) {
			base::json_put ( made, "influence_out", static_cast < double > ( key.influence_out ) );
			base::json_put ( made, "speed_out", static_cast < double > ( key.speed_out ) );
		}

		if ( key.roving )
			base::json_put ( made, "roving", true );

		bool path = false;

		for ( int32_t i = 0; i < 3; i++ )
			path = path || key.path_in [ i ] != 0.0f || key.path_out [ i ] != 0.0f;

		for ( int32_t i = 0; path && i < from.size && i < 3; i++ ) {
			base::json& in_part = base::json_add ( base::json_set ( made, "path_in" ) );
			base::json& out_part = base::json_add ( base::json_set ( made, "path_out" ) );

			in_part.kind = base::json_kind::NUMBER;
			in_part.number = key.path_in [ i ];
			out_part.kind = base::json_kind::NUMBER;
			out_part.number = key.path_out [ i ];
		}
	}
}

int32_t comp::property_rove ( property& into ) {
	int32_t count = into.keys.count ( );
	int32_t moved = 0;
	int32_t start = 0;

	for ( int32_t i = 1; i < count; i++ ) {
		if ( into.keys [ i ].roving && i + 1 < count )
			continue;

		float total = 0.0f;

		for ( int32_t k = start; k < i; k++ )
			total += key_distance ( into.keys [ k ], into.keys [ k + 1 ], into.size );

		double from = into.keys [ start ].time;
		double span = into.keys [ i ].time - from;
		float along = 0.0f;

		for ( int32_t k = start + 1; k < i && total > 0.0f; k++ ) {
			along += key_distance ( into.keys [ k - 1 ], into.keys [ k ], into.size );
			into.keys [ k ].time = from + span * static_cast < double > ( along / total );
			moved++;
		}

		start = i;
	}

	return moved;
}

bool comp::property_read ( const base::json& from, property& out ) {
	const base::json* value = base::json_find ( from, "value" );
	const base::json* keys = base::json_find ( from, "keys" );

	if ( !value || value->kind != base::json_kind::ARRAY || value->items.count ( ) < 1 || value->items.count ( ) > 4 )
		return false;

	out = property { };
	out.name = base::text ( base::json_text ( from, "name", "" ) );
	out.size = value->items.count ( );
	out.expression = base::text ( base::json_text ( from, "expression", "" ) );

	for ( int32_t i = 0; i < out.size; i++ )
		out.value [ i ] = static_cast < float > ( value->items [ i ].number );

	for ( int32_t k = 0; keys && k < keys->items.count ( ); k++ ) {
		const base::json& made = keys->items [ k ];
		const base::json* at = base::json_find ( made, "value" );
		float parts [ 4 ] = { };

		if ( !at || at->items.count ( ) != out.size )
			return false;

		for ( int32_t i = 0; i < out.size; i++ )
			parts [ i ] = static_cast < float > ( at->items [ i ].number );

		keyframe& key = property_set_key ( out, base::json_number ( made, "time", 0.0 ), parts );

		key.mode_in = key_mode_from ( base::json_text ( made, "in", "linear" ) );
		key.mode_out = key_mode_from ( base::json_text ( made, "out", "linear" ) );
		key.influence_in = static_cast < float > ( base::json_number ( made, "influence_in", 33.333 ) );
		key.influence_out = static_cast < float > ( base::json_number ( made, "influence_out", 33.333 ) );
		key.speed_in = static_cast < float > ( base::json_number ( made, "speed_in", 0.0 ) );
		key.speed_out = static_cast < float > ( base::json_number ( made, "speed_out", 0.0 ) );
		key.roving = base::json_flag ( made, "roving", false );

		const base::json* path_in = base::json_find ( made, "path_in" );
		const base::json* path_out = base::json_find ( made, "path_out" );

		for ( int32_t i = 0; path_in && path_out && i < path_in->items.count ( ) && i < path_out->items.count ( ) && i < 3; i++ ) {
			key.path_in [ i ] = static_cast < float > ( path_in->items [ i ].number );
			key.path_out [ i ] = static_cast < float > ( path_out->items [ i ].number );
		}
	}

	return true;
}