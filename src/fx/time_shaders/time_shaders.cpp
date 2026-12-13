#include "fx/time_shaders/time_shaders.h"
#include "fx/tools/tools.h"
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

bool fx::time_echo_rounds ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table ) {
	double gap = values [ 0 ] [ 0 ];
	int32_t echoes = static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f );
	float first = values [ 2 ] [ 0 ] / 100.0f;
	float decay = values [ 3 ] [ 0 ] / 100.0f;
	draw::canvas earlier;

	if ( !when.fetch || echoes < 1 || base::absolute ( static_cast < float > ( gap ) ) < 0.0001f || round > echoes + 1 )
		return false;

	if ( round == 0 ) {
		extra [ 0 ] = 0.0f;
		extra [ 1 ] = first;
		extra [ 2 ] = first;

		return true;
	}

	extra [ 0 ] = round == echoes + 1 ? 2.0f : 3.0f;

	if ( round == echoes + 1 )
		return true;

	double at = when.time + gap * static_cast < double > ( round );
	float weight = first * base::power ( decay, static_cast < float > ( round ) );

	if ( at < 0.0 || at > when.length || !when.fetch ( when.from, at, earlier ) || earlier.rgba.count ( ) != picture.rgba.count ( ) )
		return true;

	extra [ 0 ] = 1.0f;
	extra [ 1 ] = weight;
	extra [ 2 ] += weight;
	table = earlier.rgba;

	return true;
}

bool fx::time_displacement_rounds ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table ) {
	double shift = values [ 0 ] [ 0 ];
	int32_t slices = base::clamp ( static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), 2, 64 );
	int32_t pixels = picture.width * picture.height;
	bool used = false;
	draw::canvas moment;

	if ( !when.fetch || base::absolute ( static_cast < float > ( shift ) ) < 0.0001f || round >= slices )
		return false;

	extra [ 0 ] = 0.0f;
	extra [ 1 ] = static_cast < float > ( pixels );
	extra [ 2 ] = static_cast < float > ( round );

	for ( int32_t i = 0; i < pixels && !used; i++ ) {
		float rgb [ 3 ] = { 0.5f, 0.5f, 0.5f };

		used = color_get ( picture.rgba.data ( ) + i * 4, rgb ) && base::clamp ( static_cast < int32_t > ( base::clamp ( luma_of ( rgb ), 0.0f, 1.0f ) * static_cast < float > ( slices - 1 ) + 0.5f ), 0, slices - 1 ) == round;
	}

	double at = when.time + ( static_cast < double > ( round ) / static_cast < double > ( slices - 1 ) * 2.0 - 1.0 ) * shift;

	if ( !used || !when.fetch ( when.from, base::clamp ( at, 0.0, when.length ), moment ) || moment.rgba.count ( ) != picture.rgba.count ( ) )
		return true;

	extra [ 0 ] = 1.0f;
	table = picture.rgba;

	for ( int32_t i = 0; i < moment.rgba.count ( ); i++ )
		table.push ( moment.rgba [ i ] );

	return true;
}

void fx::time_shaders_add ( ) {
	shade_named ( "time_displacement",
		"own = step(0.5, p8.x);"
		"slices = clamp(floor(p1.x + 0.5), 2, 64);"
		"index = (pos.y * size.x + pos.x) * own;"
		"first = item(index);"
		"seen = step(0.0000001, first.w);"
		"c = encode(clamp(first / max(first.w, 0.00000001), 0, 1));"
		"light = clamp(dot3(c, vec(0.2126, 0.7152, 0.0722, 0)), 0, 1);"
		"slice = clamp(floor(light * (slices - 1) + 0.5), 0, slices - 1);"
		"hit = own * seen * (1 - step(0.5, abs(slice - p8.z)));"
		"out = mix(under, item(p8.y * own + index), hit);" );
	rounds_named ( "time_displacement", time_displacement_rounds );

	shade_named ( "time_echo",
		"stage = floor(p8.x + 0.5); mode = floor(p4.x + 0.5);"
		"blending = step(0.5, stage) * (1 - step(1.5, stage));"
		"past = item((pos.y * size.x + pos.x) * blending);"
		"add = past * p8.y;"
		"clear_here = 1 - under.w; clear_past = 1 - past.w * p8.y;"
		"e1 = step(0.5, mode) * (1 - step(1.5, mode)); e2 = step(1.5, mode) * (1 - step(2.5, mode));"
		"e3 = step(2.5, mode) * (1 - step(3.5, mode)); e4 = step(3.5, mode) * (1 - step(4.5, mode));"
		"e5 = step(4.5, mode) * (1 - step(5.5, mode)); e6 = step(5.5, mode) * (1 - step(6.5, mode));"
		"blended = mix(under + add, max(under, add), e1);"
		"blended = mix(blended, min(under, add), e2);"
		"blended = mix(blended, under + add - under * add, e3);"
		"blended = mix(blended, under + add * clear_here, e4);"
		"blended = mix(blended, add + under * clear_past, e5);"
		"finished = clamp(mix(under, under / max(p8.z, 0.0001), e6 * step(0.0001, p8.z)), 0, 1);"
		"out = mix(mix(mix(under * p8.y, blended, blending), finished, step(1.5, stage) * (1 - step(2.5, stage))), under, step(2.5, stage));" );
	rounds_named ( "time_echo", time_echo_rounds );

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