#include "fx/blend_picks/blend_picks.h"
#include "draw/canvas/canvas.h"
#include "base/math/math.h"

const char* const fx::blend_pick_shade =
	"bp_u = clamp(base / max(base.w, 0.000000000000000000000000000001), 0, 1);"
	"bp_t = clamp(top, 0, 1);"
	"bp_m = bp_t;"
	"bp_m = mix(bp_m, min(bp_u + bp_t, 1), step(0.5, pick));"
	"bp_m = mix(bp_m, bp_u * bp_t, step(1.5, pick));"
	"bp_m = mix(bp_m, bp_u + bp_t - bp_u * bp_t, step(2.5, pick));"
	"bp_m = mix(bp_m, mix(1 - 2 * (1 - bp_u) * (1 - bp_t), 2 * bp_u * bp_t, step(bp_u, 0.5)), step(3.5, pick));"
	"bp_c = mix(sqrt(bp_u), ((16 * bp_u - 12) * bp_u + 4) * bp_u, step(bp_u, 0.25));"
	"bp_m = mix(bp_m, mix(bp_u + (2 * bp_t - 1) * (bp_c - bp_u), bp_u - (1 - 2 * bp_t) * bp_u * (1 - bp_u), step(bp_t, 0.5)), step(4.5, pick));"
	"bp_m = mix(bp_m, mix(1 - 2 * (1 - bp_u) * (1 - bp_t), 2 * bp_u * bp_t, step(bp_t, 0.5)), step(5.5, pick));"
	"bp_m = mix(bp_m, min(bp_u, bp_t), step(6.5, pick));"
	"bp_m = mix(bp_m, max(bp_u, bp_t), step(7.5, pick));"
	"bp_m = mix(bp_m, abs(bp_u - bp_t), step(8.5, pick));"
	"bp_m = mix(bp_m, mix(min(1, bp_u / max(1 - bp_t, 0.000000000001)), 1, step(1, bp_t)), step(9.5, pick));"
	"bp_m = mix(bp_m, mix(1 - min(1, (1 - bp_u) / max(bp_t, 0.000000000001)), 0, step(bp_t, 0)), step(10.5, pick));"
	"bp_m = mix(bp_m, bp_u + bp_t - 2 * bp_u * bp_t, step(11.5, pick));"
	"bp_s = bp_t * (1 - base.w) + bp_m * base.w;"
	"bp_rich = bp_s * alpha + base * (1 - alpha);"
	"bp_flat = top * alpha + base * (1 - alpha);"
	"bp_rgb = mix(bp_rich, bp_flat, max(1 - step(0.5, pick), step(base.w, 0)));"
	"blended = vec(bp_rgb.x, bp_rgb.y, bp_rgb.z, alpha + base.w * (1 - alpha));"
	"blended = mix(base, blended, 1 - step(alpha, 0));";

base::writer fx::shade_joined [ shade_joined_room ];

int32_t fx::shade_joined_count = 0;

const char* fx::shade_join ( const char* first, const char* second, const char* third ) {
	if ( shade_joined_count >= shade_joined_room )
		return nullptr;

	base::writer& made = shade_joined [ shade_joined_count++ ];

	made.clear ( );
	made.add ( first ? first : "" ).add ( second ? second : "" ).add ( third ? third : "" );

	return made.get ( );
}

draw::blend_mode fx::blend_pick_mode ( int32_t pick ) {
	const draw::blend_mode modes [ blend_pick_count ] = { draw::blend_mode::NORMAL, draw::blend_mode::ADD, draw::blend_mode::MULTIPLY, draw::blend_mode::SCREEN, draw::blend_mode::OVERLAY, draw::blend_mode::SOFT_LIGHT, draw::blend_mode::HARD_LIGHT, draw::blend_mode::DARKEN, draw::blend_mode::LIGHTEN, draw::blend_mode::DIFFERENCE, draw::blend_mode::COLOR_DODGE, draw::blend_mode::COLOR_BURN, draw::blend_mode::EXCLUSION };

	return modes [ base::clamp ( pick, 0, blend_pick_count - 1 ) ];
}

int32_t fx::blend_pick_index ( float value ) {
	return base::clamp ( static_cast < int32_t > ( base::floor ( value + 0.5f ) ), 0, blend_pick_count - 1 );
}

void fx::blend_pick_over ( float* pixel, const float* top, float alpha, int32_t pick ) {
	draw::blend_over ( pixel, top, alpha, blend_pick_mode ( pick ), 0, 0, 0 );
}

void fx::plain_color ( const float* encoded, float* out ) {
	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = draw::to_linear ( encoded [ c ] );
}