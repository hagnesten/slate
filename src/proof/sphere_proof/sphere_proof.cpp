#include "proof/sphere_proof/sphere_proof.h"
#include "proof/parity_proof/parity_proof.h"
#include "fx/spheres/spheres.h"
#include "base/math/math.h"

void proof::sphere_globe ( draw::canvas& out ) {
	draw::canvas_size ( out, 64, 32 );

	for ( int32_t y = 0; y < 32; y++ ) {
		for ( int32_t x = 0; x < 64; x++ ) {
			float d [ 3 ];
			float* pixel = out.rgba.data ( ) + ( y * 64 + x ) * 4;

			fx::sphere_direction ( static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, 64.0f, 32.0f, d );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = draw::to_linear ( 0.5f + 0.4f * d [ c ] );

			pixel [ 3 ] = 1.0f;
		}
	}
}

bool proof::sphere_near ( const draw::canvas& a, int32_t ax, int32_t ay, const draw::canvas& b, int32_t bx, int32_t by, float tolerance ) {
	for ( int32_t c = 0; c < 4; c++ )
		if ( base::absolute ( parity_at ( a, ax, ay, c ) - parity_at ( b, bx, by, c ) ) > tolerance )
			return false;

	return true;
}

bool proof::vr_effects_do_their_jobs ( ) {
	fx::context when;
	fx::context later;
	draw::canvas globe;
	draw::canvas work;
	draw::canvas other;
	float values [ fx::param_room ] [ 4 ];

	later.time = 1.0;
	sphere_globe ( globe );

	const char* const pan_name [ 1 ] = { "pan" };
	const float full_turn [ 1 ] = { 360.0f };
	const float half_turn [ 1 ] = { 180.0f };
	bool turned = !parity_changed ( "rotate_sphere", globe, pan_name, full_turn, 1, when, 0.003f );

	work = globe;
	parity_run ( "rotate_sphere", work, pan_name, half_turn, 1, when );

	for ( int32_t y = 0; y < 32; y++ )
		for ( int32_t x = 0; x < 64; x++ )
			turned = turned && sphere_near ( work, x, y, globe, ( x + 32 ) % 64, y, 0.003f );

	const float quarter [ 1 ] = { 90.0f };

	work = globe;
	parity_run ( "sphere_to_plane", work, pan_name, quarter, 1, when );

	bool flattened = draw::to_encoded ( parity_at ( work, 32, 16, 0 ) ) > 0.85f && base::absolute ( draw::to_encoded ( parity_at ( work, 32, 16, 2 ) ) - 0.5f ) < 0.05f;

	work = globe;
	parity_run ( "plane_to_sphere", work, nullptr, nullptr, 0, when );

	bool placed = parity_at ( work, 32, 16, 3 ) > 0.99f && parity_at ( work, 0, 16, 3 ) == 0.0f && parity_at ( work, 16, 16, 3 ) == 0.0f;
	const char* const lens_name [ 1 ] = { "projection" };
	const float mirror_ball [ 1 ] = { 3.0f };

	work = globe;
	parity_run ( "vr_projection", work, nullptr, nullptr, 0, when );

	bool projected = draw::to_encoded ( parity_at ( work, 32, 16, 1 ) ) < 0.15f;

	work = globe;
	parity_run ( "vr_projection", work, lens_name, mirror_ball, 1, when );
	projected = projected && parity_at ( work, 0, 0, 3 ) == 0.0f && parity_at ( work, 32, 16, 3 ) > 0.99f;

	parity_defaults ( "vr_converter", values );
	values [ 0 ] [ 0 ] = 0.0f;
	values [ 1 ] [ 0 ] = 1.0f;
	work = globe;
	parity_apply ( "vr_converter", work, values, when );
	values [ 0 ] [ 0 ] = 1.0f;
	values [ 1 ] [ 0 ] = 0.0f;
	parity_apply ( "vr_converter", work, values, when );

	bool converted = sphere_near ( work, 32, 16, globe, 32, 16, 0.03f ) && sphere_near ( work, 16, 16, globe, 16, 16, 0.03f ) && sphere_near ( work, 48, 16, globe, 48, 16, 0.03f ) && sphere_near ( work, 32, 2, globe, 32, 2, 0.03f );
	const float black [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	const char* const blur_name [ 1 ] = { "blur_amount" };
	const float blur_small [ 1 ] = { 4.0f };

	parity_fill ( work, 64, 32, black );

	for ( int32_t y = 0; y < 32; y++ )
		for ( int32_t c = 0; c < 3; c++ )
			work.rgba [ ( y * 64 ) * 4 + c ] = 1.0f;

	other = work;
	parity_run ( "vr_blur", work, blur_name, blur_small, 1, when );

	bool blurred = parity_at ( work, 63, 16, 0 ) > 0.01f && parity_at ( work, 32, 16, 0 ) < 0.0001f && parity_at ( work, 32, 0, 0 ) > 0.005f;
	const char* const sharpen_name [ 1 ] = { "sharpen_amount" };
	const float sharpen_none [ 1 ] = { 0.0f };
	const float soft_gray [ 4 ] = { 0.3f, 0.3f, 0.3f, 1.0f };

	parity_fill ( other, 64, 32, soft_gray );

	for ( int32_t y = 0; y < 32; y++ )
		for ( int32_t c = 0; c < 3; c++ )
			other.rgba [ ( y * 64 ) * 4 + c ] = 0.6f;

	bool sharpened = !parity_changed ( "vr_sharpen", other, sharpen_name, sharpen_none, 1, when, 0.0f ) && parity_changed ( "vr_sharpen", other, nullptr, nullptr, 0, when, 0.01f );
	const float dim [ 4 ] = { draw::to_linear ( 0.1f ), draw::to_linear ( 0.1f ), draw::to_linear ( 0.1f ), 1.0f };

	parity_fill ( other, 64, 32, dim );

	bool glowed = !parity_changed ( "vr_glow", other, nullptr, nullptr, 0, when, 0.0f );

	for ( int32_t y = 15; y < 18; y++ )
		for ( int32_t x = 31; x < 34; x++ )
			for ( int32_t c = 0; c < 3; c++ )
				other.rgba [ ( y * 64 + x ) * 4 + c ] = 1.0f;

	const char* const glow_name [ 1 ] = { "glow_radius" };
	const float glow_small [ 1 ] = { 4.0f };

	work = other;
	parity_run ( "vr_glow", work, glow_name, glow_small, 1, when );
	glowed = glowed && parity_at ( work, 37, 16, 0 ) > parity_at ( other, 37, 16, 0 ) + 0.005f;

	const float mid [ 4 ] = { draw::to_linear ( 0.5f ), draw::to_linear ( 0.5f ), draw::to_linear ( 0.5f ), 1.0f };
	float before = 0.0f;
	float after = 0.0f;

	parity_fill ( other, 64, 32, mid );

	bool quieted = !parity_changed ( "vr_denoise", other, nullptr, nullptr, 0, when, 0.0001f );

	for ( int32_t i = 0; i < 64 * 32; i++ ) {
		float shake = ( ( i * 7919 ) % 13 - 6 ) * 0.004f;

		for ( int32_t c = 0; c < 3; c++ )
			other.rgba [ i * 4 + c ] = mid [ 0 ] + shake;
	}

	work = other;
	parity_run ( "vr_denoise", work, nullptr, nullptr, 0, when );

	for ( int32_t i = 0; i < 64 * 32; i++ ) {
		before += ( other.rgba [ i * 4 ] - mid [ 0 ] ) * ( other.rgba [ i * 4 ] - mid [ 0 ] );
		after += ( work.rgba [ i * 4 ] - mid [ 0 ] ) * ( work.rgba [ i * 4 ] - mid [ 0 ] );
	}

	quieted = quieted && after < before * 0.5f;

	const char* const fringe_names [ 3 ] = { "aberration_red", "aberration_green", "aberration_blue" };
	const float fringe_none [ 3 ] = { 0.0f, 0.0f, 0.0f };
	const float fringe_wide [ 3 ] = { 20.0f, 0.0f, -20.0f };
	bool fringed = !parity_changed ( "vr_chromatic", globe, fringe_names, fringe_none, 3, when, 0.01f ) && parity_changed ( "vr_chromatic", globe, fringe_names, fringe_wide, 3, when, 0.01f );
	const char* const opacity_name [ 1 ] = { "opacity" };
	const float opacity_none [ 1 ] = { 0.0f };

	work = globe;
	parity_run ( "vr_color_gradients", work, nullptr, nullptr, 0, when );

	bool blended = !parity_changed ( "vr_color_gradients", globe, opacity_name, opacity_none, 1, when, 0.0f ) && base::absolute ( draw::to_encoded ( parity_at ( work, 16, 11, 0 ) ) - 230.0f / 255.0f ) < 0.05f && base::absolute ( draw::to_encoded ( parity_at ( work, 16, 11, 2 ) ) - 74.0f / 255.0f ) < 0.05f;
	const char* const amp_name [ 1 ] = { "master_amplitude" };
	const float amp_none [ 1 ] = { 0.0f };
	bool glitched = !parity_changed ( "vr_digital_glitch", globe, amp_name, amp_none, 1, later, 0.0001f ) && parity_changed ( "vr_digital_glitch", globe, nullptr, nullptr, 0, later, 0.01f );
	const char* const scale_name [ 1 ] = { "scale" };
	const float scale_fine [ 1 ] = { 10.0f };

	work = globe;
	parity_run ( "vr_fractal_noise", work, scale_name, scale_fine, 1, when );

	float seam = 0.0f;
	float inside = 0.0f;
	float lowest = 1.0f;
	float highest = 0.0f;
	bool solid = true;

	for ( int32_t y = 0; y < 32; y++ ) {
		seam = base::most ( seam, base::absolute ( parity_at ( work, 0, y, 0 ) - parity_at ( work, 63, y, 0 ) ) );

		for ( int32_t x = 0; x + 1 < 64; x++ ) {
			inside = base::most ( inside, base::absolute ( parity_at ( work, x, y, 0 ) - parity_at ( work, x + 1, y, 0 ) ) );
			lowest = base::least ( lowest, parity_at ( work, x, y, 0 ) );
			highest = base::most ( highest, parity_at ( work, x, y, 0 ) );
			solid = solid && parity_at ( work, x, y, 3 ) == 1.0f;
		}
	}

	bool clouded = solid && highest - lowest > 0.05f && seam <= inside * 1.5f + 0.001f;
	const char* const names [ 13 ] = { "turned", "flattened", "placed", "projected", "converted", "blurred", "sharpened", "glowed", "quieted", "fringed", "blended", "glitched", "clouded" };
	const bool results [ 13 ] = { turned, flattened, placed, projected, converted, blurred, sharpened, glowed, quieted, fringed, blended, glitched, clouded };
	bool all = true;

	for ( bool each : results )
		all = all && each;

	parity_report ( "vr effects", names, results, 13 );

	return all;
}