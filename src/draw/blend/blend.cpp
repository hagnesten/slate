#include "draw/blend/blend.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const draw::blend_names [ blend_count ] = { "normal", "dissolve", "dancing_dissolve", "darken", "multiply", "color_burn", "classic_color_burn", "linear_burn", "darker_color", "add", "lighten", "screen", "color_dodge", "classic_color_dodge", "linear_dodge", "lighter_color", "overlay", "soft_light", "hard_light", "linear_light", "vivid_light", "pin_light", "hard_mix", "difference", "classic_difference", "exclusion", "subtract", "divide", "hue", "saturation", "color", "luminosity", "stencil_alpha", "stencil_luma", "silhouette_alpha", "silhouette_luma", "alpha_add", "luminescent_premul" };

int32_t draw::blend_from ( const char* name ) {
	for ( int32_t i = 0; i < blend_count; i++ )
		if ( base::equal_loose ( name, blend_names [ i ] ) )
			return i;

	return -1;
}

float draw::blend_luma ( const float* rgb ) {
	return rgb [ 0 ] * 0.2126f + rgb [ 1 ] * 0.7152f + rgb [ 2 ] * 0.0722f;
}

float draw::blend_spread ( const float* rgb ) {
	return base::most ( rgb [ 0 ], base::most ( rgb [ 1 ], rgb [ 2 ] ) ) - base::least ( rgb [ 0 ], base::least ( rgb [ 1 ], rgb [ 2 ] ) );
}

void draw::blend_set_luma ( float* rgb, float luma ) {
	float shift = luma - blend_luma ( rgb );

	rgb [ 0 ] += shift;
	rgb [ 1 ] += shift;
	rgb [ 2 ] += shift;

	float now = blend_luma ( rgb );
	float low = base::least ( rgb [ 0 ], base::least ( rgb [ 1 ], rgb [ 2 ] ) );
	float high = base::most ( rgb [ 0 ], base::most ( rgb [ 1 ], rgb [ 2 ] ) );

	for ( int32_t i = 0; i < 3 && low < 0.0f; i++ )
		rgb [ i ] = now + ( rgb [ i ] - now ) * now / ( now - low );

	for ( int32_t i = 0; i < 3 && high > 1.0f; i++ )
		rgb [ i ] = now + ( rgb [ i ] - now ) * ( 1.0f - now ) / ( high - now );
}

void draw::blend_set_spread ( float* rgb, float spread ) {
	float low = base::least ( rgb [ 0 ], base::least ( rgb [ 1 ], rgb [ 2 ] ) );
	float high = base::most ( rgb [ 0 ], base::most ( rgb [ 1 ], rgb [ 2 ] ) );

	for ( int32_t i = 0; i < 3; i++ )
		rgb [ i ] = high > low ? ( rgb [ i ] - low ) * spread / ( high - low ) : 0.0f;
}

float draw::blend_channel ( blend_mode mode, float under, float over ) {
	if ( mode == blend_mode::DARKEN )
		return base::least ( under, over );

	if ( mode == blend_mode::MULTIPLY )
		return under * over;

	if ( mode == blend_mode::COLOR_BURN || mode == blend_mode::CLASSIC_COLOR_BURN )
		return over <= 0.0f ? 0.0f : 1.0f - base::least ( 1.0f, ( 1.0f - under ) / over );

	if ( mode == blend_mode::LINEAR_BURN )
		return base::most ( under + over - 1.0f, 0.0f );

	if ( mode == blend_mode::ADD || mode == blend_mode::LINEAR_DODGE || mode == blend_mode::LUMINESCENT_PREMUL )
		return base::least ( under + over, 1.0f );

	if ( mode == blend_mode::LIGHTEN )
		return base::most ( under, over );

	if ( mode == blend_mode::SCREEN )
		return under + over - under * over;

	if ( mode == blend_mode::COLOR_DODGE || mode == blend_mode::CLASSIC_COLOR_DODGE )
		return over >= 1.0f ? 1.0f : base::least ( 1.0f, under / ( 1.0f - over ) );

	if ( mode == blend_mode::OVERLAY )
		return under <= 0.5f ? 2.0f * under * over : 1.0f - 2.0f * ( 1.0f - under ) * ( 1.0f - over );

	if ( mode == blend_mode::HARD_LIGHT )
		return over <= 0.5f ? 2.0f * under * over : 1.0f - 2.0f * ( 1.0f - under ) * ( 1.0f - over );

	if ( mode == blend_mode::SOFT_LIGHT ) {
		float curve = under <= 0.25f ? ( ( 16.0f * under - 12.0f ) * under + 4.0f ) * under : base::root ( under );

		return over <= 0.5f ? under - ( 1.0f - 2.0f * over ) * under * ( 1.0f - under ) : under + ( 2.0f * over - 1.0f ) * ( curve - under );
	}

	if ( mode == blend_mode::LINEAR_LIGHT )
		return base::clamp ( under + 2.0f * over - 1.0f, 0.0f, 1.0f );

	if ( mode == blend_mode::VIVID_LIGHT ) {
		if ( over <= 0.5f )
			return over <= 0.0f ? 0.0f : 1.0f - base::least ( 1.0f, ( 1.0f - under ) / ( 2.0f * over ) );

		return over >= 1.0f ? 1.0f : base::least ( 1.0f, under / ( 2.0f * ( 1.0f - over ) ) );
	}

	if ( mode == blend_mode::PIN_LIGHT )
		return over <= 0.5f ? base::least ( under, 2.0f * over ) : base::most ( under, 2.0f * over - 1.0f );

	if ( mode == blend_mode::HARD_MIX )
		return under + over >= 1.0f ? 1.0f : 0.0f;

	if ( mode == blend_mode::DIFFERENCE || mode == blend_mode::CLASSIC_DIFFERENCE )
		return base::absolute ( under - over );

	if ( mode == blend_mode::EXCLUSION )
		return under + over - 2.0f * under * over;

	if ( mode == blend_mode::SUBTRACT )
		return base::most ( under - over, 0.0f );

	if ( mode == blend_mode::DIVIDE )
		return over <= 0.0f ? 1.0f : base::least ( under / over, 1.0f );

	return over;
}

void draw::blend_color ( blend_mode mode, const float* under, const float* over, float* out ) {
	if ( mode == blend_mode::DARKER_COLOR || mode == blend_mode::LIGHTER_COLOR ) {
		bool pick_over = ( blend_luma ( over ) < blend_luma ( under ) ) == ( mode == blend_mode::DARKER_COLOR );

		for ( int32_t i = 0; i < 3; i++ )
			out [ i ] = pick_over ? over [ i ] : under [ i ];

		return;
	}

	if ( mode == blend_mode::HUE || mode == blend_mode::SATURATION || mode == blend_mode::COLOR || mode == blend_mode::LUMINOSITY ) {
		const float* shape = mode == blend_mode::SATURATION || mode == blend_mode::LUMINOSITY ? under : over;

		for ( int32_t i = 0; i < 3; i++ )
			out [ i ] = shape [ i ];

		if ( mode == blend_mode::HUE )
			blend_set_spread ( out, blend_spread ( under ) );

		if ( mode == blend_mode::SATURATION )
			blend_set_spread ( out, blend_spread ( over ) );

		blend_set_luma ( out, blend_luma ( mode == blend_mode::LUMINOSITY ? over : under ) );

		return;
	}

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = blend_channel ( mode, under [ i ], over [ i ] );
}

float draw::blend_noise ( uint32_t x, uint32_t y, uint32_t seed ) {
	uint32_t mixed = x * 374761393u + y * 668265263u + seed * 2246822519u;

	mixed = ( mixed ^ ( mixed >> 13 ) ) * 1274126177u;
	mixed ^= mixed >> 16;

	return static_cast < float > ( mixed & 0xFFFFFF ) / 16777216.0f;
}

void draw::blend_over ( float* pixel, const float* over, float alpha, blend_mode mode, uint32_t x, uint32_t y, uint32_t seed ) {
	float under_alpha = pixel [ 3 ];

	if ( alpha <= 0.0f )
		return;

	if ( mode == blend_mode::STENCIL_ALPHA || mode == blend_mode::STENCIL_LUMA || mode == blend_mode::SILHOUETTE_ALPHA || mode == blend_mode::SILHOUETTE_LUMA ) {
		float amount = mode == blend_mode::STENCIL_ALPHA || mode == blend_mode::SILHOUETTE_ALPHA ? alpha : alpha * blend_luma ( over );
		float keep = mode == blend_mode::STENCIL_ALPHA || mode == blend_mode::STENCIL_LUMA ? amount : 1.0f - amount;

		for ( int32_t i = 0; i < 4; i++ )
			pixel [ i ] *= keep;

		return;
	}

	if ( mode == blend_mode::DISSOLVE || mode == blend_mode::DANCING_DISSOLVE ) {
		if ( blend_noise ( x, y, mode == blend_mode::DANCING_DISSOLVE ? seed : 0 ) >= alpha )
			return;

		alpha = 1.0f;
		mode = blend_mode::NORMAL;
	}

	if ( mode == blend_mode::NORMAL || mode == blend_mode::ALPHA_ADD || under_alpha <= 0.0f ) {
		float keep = 1.0f - alpha;

		pixel [ 0 ] = over [ 0 ] * alpha + pixel [ 0 ] * keep;
		pixel [ 1 ] = over [ 1 ] * alpha + pixel [ 1 ] * keep;
		pixel [ 2 ] = over [ 2 ] * alpha + pixel [ 2 ] * keep;
		pixel [ 3 ] = mode == blend_mode::ALPHA_ADD ? base::least ( alpha + under_alpha, 1.0f ) : alpha + under_alpha * keep;

		return;
	}

	float under [ 3 ] = { base::clamp ( pixel [ 0 ] / under_alpha, 0.0f, 1.0f ), base::clamp ( pixel [ 1 ] / under_alpha, 0.0f, 1.0f ), base::clamp ( pixel [ 2 ] / under_alpha, 0.0f, 1.0f ) };
	float top [ 3 ] = { base::clamp ( over [ 0 ], 0.0f, 1.0f ), base::clamp ( over [ 1 ], 0.0f, 1.0f ), base::clamp ( over [ 2 ], 0.0f, 1.0f ) };
	float mixed [ 3 ] = { };

	blend_color ( mode, under, top, mixed );

	for ( int32_t i = 0; i < 3; i++ ) {
		float source = ( 1.0f - under_alpha ) * top [ i ] + under_alpha * mixed [ i ];

		pixel [ i ] = source * alpha + pixel [ i ] * ( 1.0f - alpha );
	}

	pixel [ 3 ] = alpha + under_alpha * ( 1.0f - alpha );
}