#include "fx/time_shaders/time_shaders.h"
#include "base/math/math.h"

void fx::posterize_time_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	double rate = values [ 0 ] [ 0 ];
	draw::canvas held;

	extra [ 0 ] = 0.0f;

	if ( !when.fetch || rate <= 0.0 )
		return;

	double at = base::floor ( static_cast < float > ( when.time * rate + 0.0001 ) ) / rate;

	if ( base::absolute ( static_cast < float > ( at - when.time ) ) < 0.00001f || !when.fetch ( when.from, at, held ) || held.rgba.count ( ) != picture.rgba.count ( ) )
		return;

	extra [ 0 ] = 1.0f;
	table = held.rgba;
}

void fx::time_difference_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	draw::canvas other;

	extra [ 0 ] = 0.0f;

	if ( !when.fetch || !when.fetch ( when.from, base::clamp ( when.time + values [ 0 ] [ 0 ], 0.0, when.length ), other ) || other.rgba.count ( ) != picture.rgba.count ( ) )
		return;

	extra [ 0 ] = 1.0f;
	table = other.rgba;
}

void fx::time_shaders_add ( ) {
	shade_named ( "posterize_time",
		"own = step(0.5, p8.x);"
		"out = mix(under, item((pos.y * size.x + pos.x) * own), own);" );
	prepare_named ( "posterize_time", posterize_time_prepare );

	shade_named ( "time_difference",
		"own = step(0.5, p8.x);"
		"then = item((pos.y * size.x + pos.x) * own);"
		"change = (under - then) * (p1.x / 100);"
		"signed = 1 - step(0.5, p2.x);"
		"rgb = clamp(mix(abs(change), change + 0.5, signed), 0, 1);"
		"alpha = mix(max(under.w, then.w), 1, signed);"
		"out = mix(under, vec(rgb.x, rgb.y, rgb.z, alpha), own);" );
	prepare_named ( "time_difference", time_difference_prepare );
}