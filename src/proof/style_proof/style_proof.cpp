#include "proof/style_proof/style_proof.h"
#include "proof/parity_proof/parity_proof.h"
#include "proof/fx_proof/fx_proof.h"
#include "base/math/math.h"

bool proof::style_effects_do_their_jobs ( ) {
	const float gray [ 4 ] = { draw::to_linear ( 0.5f ), draw::to_linear ( 0.5f ), draw::to_linear ( 0.5f ), 1.0f };
	fx::context when;
	draw::canvas plain;
	draw::canvas work;
	draw::canvas flat;

	fx_picture ( plain );

	const char* const radius_name [ 1 ] = { "radius" };
	const float radius_small [ 1 ] = { 6.0f };
	const char* const smear_names [ 2 ] = { "radius", "smearing" };
	const float smear_full [ 2 ] = { 6.0f, 100.0f };

	work = plain;
	parity_run ( "hex_tile", work, radius_name, radius_small, 1, when );

	bool tiled = parity_at ( work, 2, 2, 3 ) > 0.99f && parity_at ( work, 62, 46, 3 ) > 0.99f && !parity_changed ( "hex_tile", plain, smear_names, smear_full, 2, when, 0.0001f );

	work = plain;
	parity_run ( "mr_smoothie", work, nullptr, nullptr, 0, when );

	bool kept_alpha = true;

	for ( int32_t i = 0; i < 64 * 48; i++ )
		kept_alpha = kept_alpha && base::absolute ( work.rgba [ i * 4 + 3 ] - plain.rgba [ i * 4 + 3 ] ) < 0.0001f;

	bool smoothed = kept_alpha && !parity_same ( work, plain, 0.01f );

	parity_fill ( flat, 32, 32, gray );
	work = flat;
	parity_run ( "plastic", work, nullptr, nullptr, 0, when );

	bool even = true;

	for ( int32_t i = 0; i < 32 * 32 * 4; i++ )
		even = even && base::absolute ( work.rgba [ i ] - work.rgba [ i % 4 ] ) < 0.0001f;

	bool molded = even && parity_changed ( "plastic", plain, nullptr, nullptr, 0, when, 0.01f );
	const char* const done_name [ 1 ] = { "completion" };
	const float none [ 1 ] = { 0.0f };
	const float full [ 1 ] = { 100.0f };
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	int32_t gone = 0;

	parity_fill ( work, 64, 48, white );
	parity_run ( "grid_wipe", work, nullptr, nullptr, 0, when );

	for ( int32_t i = 0; i < 64 * 48; i++ )
		gone += work.rgba [ i * 4 + 3 ] < 0.01f ? 1 : 0;

	bool gridded = gone > 100 && parity_at ( work, 0, 0, 3 ) > 0.99f && parity_at ( work, 32, 24, 3 ) < 0.01f && !parity_changed ( "grid_wipe", plain, done_name, none, 1, when, 0.0f );

	work = plain;
	parity_run ( "grid_wipe", work, done_name, full, 1, when );

	for ( int32_t i = 0; i < 64 * 48; i++ )
		gridded = gridded && work.rgba [ i * 4 + 3 ] == 0.0f;

	bool twisted = !parity_changed ( "twister", plain, done_name, none, 1, when, 0.0001f ) && parity_changed ( "twister", plain, nullptr, nullptr, 0, when, 0.01f ) && !parity_changed ( "twister", plain, done_name, full, 1, when, 0.0001f );

	bool warped = !parity_changed ( "warpomatic", plain, done_name, none, 1, when, 0.0001f ) && parity_changed ( "warpomatic", plain, nullptr, nullptr, 0, when, 0.01f );

	work = plain;
	parity_run ( "warpomatic", work, done_name, full, 1, when );

	for ( int32_t i = 0; i < 64 * 48; i++ )
		warped = warped && work.rgba [ i * 4 + 3 ] < 0.0001f;

	const char* const invert_names [ 2 ] = { "scale", "invert" };
	const float invert_off [ 2 ] = { 20.0f, 0.0f };
	const float invert_on [ 2 ] = { 20.0f, 1.0f };
	draw::canvas inverted = plain;

	work = plain;
	parity_run ( "turbulent_noise", work, invert_names, invert_off, 2, when );
	parity_run ( "turbulent_noise", inverted, invert_names, invert_on, 2, when );

	bool noisy = !parity_same ( work, plain, 0.01f );
	float lowest = 1.0f;
	float highest = 0.0f;

	for ( int32_t i = 0; i < 64 * 48; i++ ) {
		float level = draw::to_encoded ( work.rgba [ i * 4 ] );

		noisy = noisy && work.rgba [ i * 4 + 3 ] == 1.0f && base::absolute ( level + draw::to_encoded ( inverted.rgba [ i * 4 ] ) - 1.0f ) < 0.002f;
		lowest = base::least ( lowest, level );
		highest = base::most ( highest, level );
	}

	noisy = noisy && highest - lowest > 0.05f;

	const char* const names [ 7 ] = { "tiled", "smoothed", "molded", "gridded", "twisted", "warped", "noisy" };
	const bool results [ 7 ] = { tiled, smoothed, molded, gridded, twisted, warped, noisy };

	parity_report ( "style effects", names, results, 7 );

	return tiled && smoothed && molded && gridded && twisted && warped && noisy;
}