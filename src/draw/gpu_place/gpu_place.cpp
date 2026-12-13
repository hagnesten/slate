#include "draw/gpu_place/gpu_place.h"
#include "draw/gpu_compose/gpu_compose.h"
#include "draw/shader_tree/shader_tree.h"
#include "draw/gpu_program/gpu_program.h"
#include "host/gpu/gpu.h"
#include "base/math/math.h"

draw::gpu_place_state draw::gpu_place_now;

const char* const draw::place_shade =
	"spot = pos;"
	"box = step(p2.z, spot.x) * step(p2.w, spot.y) * (1 - step(p3.x, spot.x)) * (1 - step(p3.y, spot.y));"
	"taps = p1.z;"
	"sum = 0;"
	"repeat ty from 0 to taps - 1 { repeat tx from 0 to taps - 1 {"
	"  px = spot.x + (tx + 0.5) / taps; py = spot.y + (ty + 0.5) / taps;"
	"  lx = p0.x * px + p0.z * py + p1.x; ly = p0.y * px + p0.w * py + p1.y;"
	"  sum = sum + sample_in(vec(lx, ly, p2.x, p2.y));"
	"} }"
	"got = sum / (taps * taps);"
	"use = box * (1 - step(got.w, 0));"
	"out = mix(under, got + under * (1 - got.w), use);";

void draw::gpu_place_forget ( ) {
	host::gpu_release ( gpu_place_now.kernel );
	gpu_place_now = gpu_place_state { };
}

bool draw::gpu_place ( canvas& target, const canvas& from, const affine& place ) {
	affine inverse;
	float params [ 60 ] = { };
	float low_x = 1.0e30f;
	float low_y = 1.0e30f;
	float high_x = -1.0e30f;
	float high_y = -1.0e30f;
	const canvas* inputs [ 1 ] = { &from };

	if ( !host::gpu_now.ready || gpu_place_now.failed )
		return false;

	if ( from.width < 1 || from.height < 1 || !affine_invert ( place, inverse ) )
		return true;

	if ( !gpu_place_now.kernel ) {
		base::list < uint8_t > code;
		base::writer error;

		if ( shader_compile ( place_shade, code, error ) )
			gpu_place_now.kernel = gpu_program ( code.data ( ), code.count ( ) );

		gpu_place_now.failed = !gpu_place_now.kernel;

		if ( gpu_place_now.failed )
			return false;
	}

	for ( int32_t corner = 0; corner < 4; corner++ ) {
		float x = 0.0f;
		float y = 0.0f;

		affine_apply ( place, corner & 1 ? static_cast < float > ( from.width ) : 0.0f, corner >> 1 ? static_cast < float > ( from.height ) : 0.0f, x, y );
		low_x = base::least ( low_x, x );
		low_y = base::least ( low_y, y );
		high_x = base::most ( high_x, x );
		high_y = base::most ( high_y, y );
	}

	float shrink = base::root ( base::absolute ( inverse.a * inverse.d - inverse.b * inverse.c ) );

	params [ 0 ] = inverse.a;
	params [ 1 ] = inverse.b;
	params [ 2 ] = inverse.c;
	params [ 3 ] = inverse.d;
	params [ 4 ] = inverse.x;
	params [ 5 ] = inverse.y;
	params [ 6 ] = static_cast < float > ( base::clamp ( static_cast < int32_t > ( base::ceil ( shrink ) ), 1, 4 ) );
	params [ 8 ] = static_cast < float > ( from.width );
	params [ 9 ] = static_cast < float > ( from.height );
	params [ 10 ] = static_cast < float > ( base::most ( static_cast < int32_t > ( base::floor ( low_x ) ) - 1, 0 ) );
	params [ 11 ] = static_cast < float > ( base::most ( static_cast < int32_t > ( base::floor ( low_y ) ) - 1, 0 ) );
	params [ 12 ] = static_cast < float > ( base::least ( static_cast < int32_t > ( base::ceil ( high_x ) ) + 1, target.width ) );
	params [ 13 ] = static_cast < float > ( base::least ( static_cast < int32_t > ( base::ceil ( high_y ) ) + 1, target.height ) );

	return gpu_shade ( gpu_place_now.kernel, target, inputs, 1, params, 60 );
}