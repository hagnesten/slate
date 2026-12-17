#include "proof/parity_proof/parity_proof.h"
#include "proof/fx_proof/fx_proof.h"
#include "fx/tools/tools.h"
#include "fx/directed_blurs/directed_blurs.h"
#include "fx/shutters/shutters.h"
#include "fx/lettering/lettering.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool proof::parity_run ( const char* name, draw::canvas& picture, const char* const* names, const float* numbers, int32_t count, const fx::context& when ) {
	const fx::kind* known = fx::catalog_find ( name );
	float values [ fx::param_room ] [ 4 ] = { };

	if ( !known )
		return false;

	for ( int32_t i = 0; i < known->param_count; i++ ) {
		for ( int32_t c = 0; c < 4; c++ )
			values [ i ] [ c ] = known->params [ i ].start [ c ];

		for ( int32_t k = 0; k < count; k++ )
			if ( base::equal ( known->params [ i ].name, names [ k ] ) )
				values [ i ] [ 0 ] = numbers [ k ];
	}

	fx::tones_ready ( );
	known->apply ( picture, values, when );

	return true;
}

void proof::parity_fill ( draw::canvas& out, int32_t width, int32_t height, const float* rgba ) {
	draw::canvas_size ( out, width, height );

	for ( int32_t i = 0; i < width * height; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			out.rgba [ i * 4 + c ] = rgba [ c ];
}

float proof::parity_at ( const draw::canvas& from, int32_t x, int32_t y, int32_t channel ) {
	if ( x < 0 || y < 0 || x >= from.width || y >= from.height )
		return 0.0f;

	return from.rgba [ ( y * from.width + x ) * 4 + channel ];
}

bool proof::parity_same ( const draw::canvas& a, const draw::canvas& b, float tolerance ) {
	if ( a.rgba.count ( ) != b.rgba.count ( ) )
		return false;

	for ( int32_t i = 0; i < a.rgba.count ( ); i++ )
		if ( base::absolute ( a.rgba [ i ] - b.rgba [ i ] ) > tolerance )
			return false;

	return true;
}

void proof::parity_report ( const char* title, const char* const* names, const bool* results, int32_t count ) {
	base::writer said;
	bool all = true;

	for ( int32_t i = 0; i < count; i++ )
		all = all && results [ i ];

	if ( all )
		return;

	said.add ( title ).add ( ":" );

	for ( int32_t i = 0; i < count; i++ )
		said.add ( " " ).add ( names [ i ] ).add ( " " ).number ( results [ i ] ? 1 : 0 );

	said.add ( "\n" );
	host::print ( said.get ( ) );
}

draw::canvas proof::parity_source_picture;

bool proof::parity_source ( const void* from, double time, draw::canvas& out ) {
	out.width = parity_source_picture.width;
	out.height = parity_source_picture.height;
	out.rgba = parity_source_picture.rgba;

	return out.width > 0;
}

bool proof::parity_defaults ( const char* name, float values [ fx::param_room ] [ 4 ] ) {
	const fx::kind* known = fx::catalog_find ( name );

	for ( int32_t i = 0; i < fx::param_room; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			values [ i ] [ c ] = known && i < known->param_count ? known->params [ i ].start [ c ] : 0.0f;

	return known != nullptr;
}

bool proof::parity_apply ( const char* name, draw::canvas& picture, const float values [ fx::param_room ] [ 4 ], const fx::context& when ) {
	const fx::kind* known = fx::catalog_find ( name );

	if ( !known )
		return false;

	fx::tones_ready ( );
	known->apply ( picture, values, when );

	return true;
}

bool proof::color_tool_effects_do_their_jobs ( ) {
	const float red [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };
	const float faint [ 4 ] = { 0.5f, 0.0f, 0.0f, 0.5f };
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	float values [ fx::param_room ] [ 4 ];
	fx::context when;
	draw::canvas plain;
	draw::canvas work;

	fx_picture ( plain );
	work = plain;
	parity_run ( "levels_channels", work, nullptr, nullptr, 0, when );

	bool kept = parity_same ( work, plain, 0.003f );

	parity_fill ( work, 2, 1, clear );
	work.rgba [ 0 ] = draw::to_linear ( 0.25f );
	work.rgba [ 1 ] = draw::to_linear ( 0.5f );
	work.rgba [ 2 ] = draw::to_linear ( 0.5f );
	work.rgba [ 3 ] = 1.0f;
	parity_defaults ( "levels_channels", values );
	values [ 1 ] [ 0 ] = 50.0f;
	values [ 3 ] [ 3 ] = 50.0f;
	parity_apply ( "levels_channels", work, values, when );

	bool stretched = base::absolute ( parity_at ( work, 0, 0, 0 ) - draw::to_linear ( 0.5f ) ) < 0.003f && base::absolute ( parity_at ( work, 0, 0, 1 ) - draw::to_linear ( 0.5f ) ) < 0.003f;
	bool lifted = base::absolute ( parity_at ( work, 1, 0, 3 ) - 0.5f ) < 0.001f && parity_at ( work, 0, 0, 3 ) == 1.0f;

	parity_fill ( work, 1, 1, red );
	parity_defaults ( "levels_channels", values );
	values [ 5 ] [ 3 ] = 50.0f;
	parity_apply ( "levels_channels", work, values, when );

	bool mastered = base::absolute ( parity_at ( work, 0, 0, 0 ) - draw::to_linear ( 0.5f ) ) < 0.003f;

	parity_fill ( parity_source_picture, 4, 4, clear );

	for ( int32_t y = 1; y < 3; y++ ) {
		for ( int32_t x = 1; x < 3; x++ ) {
			parity_source_picture.rgba [ ( y * 4 + x ) * 4 + 1 ] = 1.0f;
			parity_source_picture.rgba [ ( y * 4 + x ) * 4 + 3 ] = 1.0f;
		}
	}

	when.fetch_source = parity_source;

	const char* const mode_names [ 1 ] = { "mode" };
	const float front_numbers [ 1 ] = { 0.0f };
	const float behind_numbers [ 1 ] = { 1.0f };
	const float add_numbers [ 1 ] = { 2.0f };

	parity_fill ( work, 4, 4, red );
	parity_run ( "composite_original", work, mode_names, front_numbers, 1, when );

	bool front = parity_at ( work, 1, 1, 1 ) > 0.999f && parity_at ( work, 1, 1, 0 ) < 0.001f && parity_at ( work, 0, 0, 0 ) > 0.999f;

	parity_fill ( work, 4, 4, red );
	parity_run ( "composite_original", work, mode_names, behind_numbers, 1, when );

	bool behind = parity_at ( work, 1, 1, 0 ) > 0.999f && parity_at ( work, 1, 1, 1 ) < 0.001f;

	parity_fill ( work, 4, 4, red );
	parity_run ( "composite_original", work, mode_names, add_numbers, 1, when );

	bool added = parity_at ( work, 1, 1, 0 ) > 0.999f && parity_at ( work, 1, 1, 1 ) > 0.999f;
	const char* const half_names [ 1 ] = { "opacity" };
	const float half_numbers [ 1 ] = { 50.0f };

	parity_fill ( work, 4, 4, red );
	parity_run ( "composite_original", work, half_names, half_numbers, 1, when );

	bool halved = base::absolute ( parity_at ( work, 1, 1, 0 ) - 0.5f ) < 0.001f && base::absolute ( parity_at ( work, 1, 1, 1 ) - 0.5f ) < 0.001f;
	const char* const only_names [ 1 ] = { "rgb_only" };
	const float only_numbers [ 1 ] = { 1.0f };

	parity_fill ( work, 4, 4, faint );
	parity_run ( "composite_original", work, only_names, only_numbers, 1, when );

	bool colored = base::absolute ( parity_at ( work, 1, 1, 3 ) - 0.5f ) < 0.001f && base::absolute ( parity_at ( work, 1, 1, 1 ) - 0.5f ) < 0.001f;
	const float blue [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const char* const sample_names [ 1 ] = { "sample" };
	const float brightest_numbers [ 1 ] = { 2.0f };
	const float stencil_numbers [ 1 ] = { 1.0f };
	const char* const stencil_names [ 1 ] = { "stencil" };
	fx::context plain_when;

	fx_two_colors ( work, red, blue );
	parity_run ( "color_link", work, nullptr, nullptr, 0, plain_when );

	bool averaged = base::absolute ( parity_at ( work, 3, 3, 0 ) - 0.5f ) < 0.002f && base::absolute ( parity_at ( work, 60, 3, 2 ) - 0.5f ) < 0.002f && parity_at ( work, 60, 3, 1 ) < 0.001f;

	fx_two_colors ( work, red, blue );
	parity_run ( "color_link", work, sample_names, brightest_numbers, 1, plain_when );

	bool brightest = parity_at ( work, 60, 3, 0 ) > 0.99f && parity_at ( work, 60, 3, 2 ) < 0.01f;

	fx_two_colors ( work, red, clear );
	parity_run ( "color_link", work, stencil_names, stencil_numbers, 1, plain_when );

	bool stenciled = parity_at ( work, 60, 3, 3 ) == 0.0f && parity_at ( work, 3, 3, 3 ) > 0.999f;
	const float gray [ 4 ] = { 0.5f, 0.5f, 0.5f, 1.0f };
	const float dark [ 4 ] = { 0.25f, 0.25f, 0.25f, 1.0f };
	fx::context then;

	parity_fill ( parity_source_picture, 16, 16, dark );
	then.fetch = parity_source;
	parity_fill ( work, 16, 16, gray );
	parity_run ( "color_stabilizer", work, nullptr, nullptr, 0, then );

	bool steadied = base::absolute ( parity_at ( work, 8, 8, 0 ) - 0.25f ) < 0.003f;
	const char* const method_names [ 1 ] = { "method" };
	const float curve_numbers [ 1 ] = { 2.0f };

	parity_fill ( parity_source_picture, 16, 16, gray );
	parity_fill ( work, 16, 16, gray );
	parity_run ( "color_stabilizer", work, method_names, curve_numbers, 1, then );

	bool held = base::absolute ( parity_at ( work, 8, 8, 1 ) - 0.5f ) < 0.003f;
	const char* const names [ 12 ] = { "kept", "stretched", "lifted", "mastered", "front", "behind", "added", "halved", "averaged", "brightest", "stenciled", "steadied" };
	const bool results [ 12 ] = { kept, stretched, lifted, mastered, front, behind, added, halved && colored, averaged, brightest, stenciled, steadied && held };

	parity_report ( "color tool effects", names, results, 12 );

	return kept && stretched && lifted && mastered && front && behind && added && halved && colored && averaged && brightest && stenciled && steadied && held;
}

bool proof::parity_layer ( const void* from, int32_t index, double time, draw::canvas& out ) {
	return parity_source ( from, time, out );
}

void proof::parity_pattern ( draw::canvas& out, int32_t width, int32_t height, float shift ) {
	draw::canvas_size ( out, width, height );

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float u = static_cast < float > ( x ) - shift;
			float level = 0.5f + 0.25f * base::sine ( u * 0.3f ) + 0.2f * base::sine ( static_cast < float > ( y ) * 0.21f + u * 0.07f );
			float* pixel = out.rgba.data ( ) + ( y * width + x ) * 4;

			pixel [ 0 ] = level;
			pixel [ 1 ] = level;
			pixel [ 2 ] = level;
			pixel [ 3 ] = 1.0f;
		}
	}
}

bool proof::parity_moving ( const void* from, double time, draw::canvas& out ) {
	parity_pattern ( out, 128, 64, base::round ( static_cast < float > ( ( time - 0.5 ) * 24.0 ) ) * 8.0f );

	return true;
}

bool proof::blur_tool_effects_do_their_jobs ( ) {
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	fx::context when;
	draw::canvas work;

	parity_fill ( work, 61, 61, clear );

	for ( int32_t c = 0; c < 4; c++ )
		work.rgba [ ( 30 * 61 + 30 ) * 4 + c ] = 1.0f;

	parity_run ( "cross_blur", work, nullptr, nullptr, 0, when );

	bool crossed = parity_at ( work, 34, 30, 3 ) > 0.001f && parity_at ( work, 30, 34, 3 ) > 0.001f && parity_at ( work, 34, 34, 3 ) == 0.0f && base::absolute ( fx_alpha_total ( work ) - 1.0f ) < 0.001f;

	parity_fill ( parity_source_picture, 32, 32, white );

	for ( int32_t y = 0; y < 32; y++ )
		for ( int32_t x = 0; x < 32; x++ )
			for ( int32_t c = 0; c < 3; c++ )
				parity_source_picture.rgba [ ( y * 32 + x ) * 4 + c ] = draw::to_linear ( static_cast < float > ( x ) / 31.0f );

	fx::context mapped;
	const char* const map_names [ 2 ] = { "map_layer", "map_softness" };
	const float map_numbers [ 2 ] = { 1.0f, 0.0f };
	draw::canvas rows;
	draw::canvas columns;

	mapped.fetch_layer = parity_layer;
	parity_fill ( rows, 32, 32, white );
	parity_fill ( columns, 32, 32, white );

	for ( int32_t y = 0; y < 32; y++ ) {
		for ( int32_t x = 0; x < 32; x++ ) {
			for ( int32_t c = 0; c < 3; c++ ) {
				rows.rgba [ ( y * 32 + x ) * 4 + c ] = ( y / 2 ) % 2 == 0 ? 1.0f : 0.0f;
				columns.rgba [ ( y * 32 + x ) * 4 + c ] = ( x / 2 ) % 2 == 0 ? 1.0f : 0.0f;
			}
		}
	}

	draw::canvas rows_before = rows;

	parity_run ( "vector_blur", rows, map_names, map_numbers, 2, mapped );
	parity_run ( "vector_blur", columns, map_names, map_numbers, 2, mapped );

	bool kept_rows = base::absolute ( parity_at ( rows, 16, 16, 0 ) - parity_at ( rows_before, 16, 16, 0 ) ) < 0.001f;
	bool smeared = base::absolute ( parity_at ( columns, 16, 16, 0 ) - 0.5f ) < 0.15f && base::absolute ( parity_at ( columns, 17, 16, 0 ) - 0.5f ) < 0.15f;
	fx::context moving;
	float values [ fx::param_room ] [ 4 ];
	float plan [ 5 ];
	draw::canvas frame;

	moving.fetch = parity_moving;
	moving.time = 0.5;
	moving.rate = 24.0;
	parity_pattern ( frame, 128, 64, 0.0f );
	parity_defaults ( "shake_deblur", values );
	fx::shake_plan ( frame, values, moving, plan );

	bool tracked = base::absolute ( plan [ 0 ] - 4.0f ) < 0.6f && base::absolute ( plan [ 1 ] ) < 0.6f;
	draw::canvas sharpened = frame;

	parity_run ( "shake_deblur", sharpened, nullptr, nullptr, 0, moving );

	bool changed = !parity_same ( sharpened, frame, 0.001f );

	sharpened = frame;
	parity_run ( "shake_deblur", sharpened, nullptr, nullptr, 0, when );

	bool still = parity_same ( sharpened, frame, 0.000001f );
	const char* const names [ 6 ] = { "crossed", "kept_rows", "smeared", "tracked", "changed", "still" };
	const bool results [ 6 ] = { crossed, kept_rows, smeared, tracked, changed, still };

	parity_report ( "blur tool effects", names, results, 6 );

	return crossed && kept_rows && smeared && tracked && changed && still;
}

bool proof::parity_pulse ( const void* from, int32_t setting, double time, float* out ) {
	out [ 0 ] = time >= 0.3 ? 100.0f : 0.0f;

	return true;
}

bool proof::parity_mask ( const void* from, int32_t index, double time, draw::outline& out ) {
	draw::outline_clear ( out );

	if ( index == 1 )
		draw::outline_rect ( out, 8.0f, 8.0f, 16.0f, 16.0f, 0.0f );
	else if ( index == 2 )
		draw::outline_rect ( out, 4.0f, 4.0f, 24.0f, 24.0f, 0.0f );
	else if ( index == 3 ) {
		draw::outline_point ( out, 0.0f, 24.0f );
		draw::outline_point ( out, 64.0f, 24.0f );
		draw::outline_end ( out, true );
	} else
		return false;

	return true;
}

bool proof::parity_changed ( const char* name, const draw::canvas& plain, const char* const* names, const float* numbers, int32_t count, const fx::context& when, float tolerance ) {
	draw::canvas work = plain;

	parity_run ( name, work, names, numbers, count, when );

	return !parity_same ( work, plain, tolerance );
}

bool proof::distort_tool_effects_do_their_jobs ( ) {
	fx::context when;
	draw::canvas plain;
	draw::canvas work;
	const char* const bend_name [ 1 ] = { "bend" };
	const float flat [ 1 ] = { 0.0f };
	const char* const twist_names [ 2 ] = { "style", "bend" };
	const float twist_flat [ 2 ] = { 14.0f, 0.0f };

	fx_picture ( plain );

	bool warped = parity_changed ( "warp", plain, nullptr, nullptr, 0, when, 0.01f ) && !parity_changed ( "warp", plain, bend_name, flat, 1, when, 0.0001f ) && !parity_changed ( "warp", plain, twist_names, twist_flat, 2, when, 0.0001f );
	const char* const fov_names [ 2 ] = { "field_of_view", "reverse" };
	const float add_numbers [ 2 ] = { 90.0f, 0.0f };
	const float remove_numbers [ 2 ] = { 90.0f, 1.0f };

	work = plain;
	parity_run ( "optics_compensation", work, fov_names, add_numbers, 2, when );

	bool bent = !parity_same ( work, plain, 0.01f );

	parity_run ( "optics_compensation", work, fov_names, remove_numbers, 2, when );

	bool undone = base::absolute ( parity_at ( work, 32, 24, 0 ) - parity_at ( plain, 32, 24, 0 ) ) < 0.03f && base::absolute ( parity_at ( work, 32, 24, 3 ) - 1.0f ) < 0.01f;
	const char* const pin_names [ 2 ] = { "top_right", "bottom_right" };
	const float pin_numbers [ 2 ] = { 50.0f, 50.0f };
	bool pinned_plain = !parity_changed ( "power_pin", plain, nullptr, nullptr, 0, when, 0.0001f );

	work = plain;
	parity_run ( "power_pin", work, pin_names, pin_numbers, 2, when );

	bool pinned = parity_at ( work, 40, 24, 3 ) == 0.0f && parity_at ( work, 16, 24, 3 ) > 0.99f;
	fx::context pulsing;
	const char* const bump_names [ 1 ] = { "bump_map" };
	const float bump_numbers [ 1 ] = { 1.0f };

	pulsing.fetch_setting = parity_pulse;
	pulsing.time = 0.5;
	work = plain;
	parity_run ( "ripple_pulse", work, bump_names, bump_numbers, 1, pulsing );

	bool pulsed = parity_at ( work, 38, 24, 0 ) > 0.9f && base::absolute ( parity_at ( work, 32, 24, 0 ) - draw::to_linear ( 0.5f ) ) < 0.01f && !parity_changed ( "ripple_pulse", plain, nullptr, nullptr, 0, when, 0.0001f );
	const char* const grid_names [ 3 ] = { "horizontal_scale", "vertical_scale", "tile_size" };
	const float grid_plain [ 3 ] = { 100.0f, 100.0f, 16.0f };
	const float grid_small [ 3 ] = { 50.0f, 50.0f, 16.0f };

	work = plain;
	parity_run ( "griddler", work, grid_names, grid_small, 3, when );

	bool gridded = !parity_changed ( "griddler", plain, grid_names, grid_plain, 3, when, 0.0001f ) && parity_at ( work, 16, 16, 3 ) == 0.0f && parity_at ( work, 24, 24, 3 ) > 0.99f;
	const char* const amount_name [ 1 ] = { "amount" };
	bool bends = parity_changed ( "bend_it", plain, nullptr, nullptr, 0, when, 0.01f ) && !parity_changed ( "bend_it", plain, bend_name, flat, 1, when, 0.0001f );
	bool tubes = parity_changed ( "bender", plain, nullptr, nullptr, 0, when, 0.01f ) && !parity_changed ( "bender", plain, amount_name, flat, 1, when, 0.0001f );

	work = plain;
	parity_run ( "blobbylize", work, nullptr, nullptr, 0, when );

	bool blobbed = parity_at ( work, 32, 24, 3 ) > 0.9f && parity_at ( work, 2, 2, 3 ) == 0.0f;
	const char* const up_names [ 2 ] = { "scale", "detail" };
	const float up_plain [ 2 ] = { 100.0f, 0.0f };
	const float up_double [ 2 ] = { 200.0f, 0.0f };

	work = plain;
	parity_run ( "detail_upscale", work, up_names, up_double, 2, when );

	bool grown = !parity_changed ( "detail_upscale", plain, up_names, up_plain, 2, when, 0.0001f ) && base::absolute ( parity_at ( work, 40, 24, 0 ) - parity_at ( plain, 36, 24, 0 ) ) < 0.03f && parity_at ( work, 8, 24, 3 ) > 0.99f && parity_at ( plain, 8, 24, 3 ) == 0.0f;
	fx::context masked;
	const char* const mask_name [ 1 ] = { "mask" };
	const float line_mask [ 1 ] = { 3.0f };

	masked.fetch_mask = parity_mask;
	work = plain;
	parity_run ( "liquify", work, mask_name, line_mask, 1, masked );

	bool liquid = !parity_changed ( "liquify", plain, nullptr, nullptr, 0, when, 0.0f ) && !parity_same ( work, plain, 0.01f ) && base::absolute ( parity_at ( work, 32, 2, 3 ) - parity_at ( plain, 32, 2, 3 ) ) < 0.0001f;
	const char* const percent_name [ 1 ] = { "percent" };
	bool reshaped = parity_changed ( "reshape", plain, nullptr, nullptr, 0, masked, 0.01f ) && !parity_changed ( "reshape", plain, percent_name, flat, 1, masked, 0.0001f );
	fx::context moving;
	float values [ fx::param_room ] [ 4 ];
	base::list < float > lines;
	draw::canvas frame;

	moving.fetch = parity_moving;
	moving.time = 0.5;
	moving.rate = 24.0;
	parity_pattern ( frame, 128, 64, 0.0f );
	parity_defaults ( "rolling_shutter", values );
	values [ 2 ] [ 0 ] = 0.0f;
	fx::shutter_table ( frame, values, moving, lines );

	bool repaired = lines.count ( ) == 64 * 4 && base::absolute ( lines [ 0 ] + 2.0f ) < 0.5f && base::absolute ( lines [ 63 * 4 ] - 2.0f ) < 0.5f && !parity_changed ( "rolling_shutter", plain, nullptr, nullptr, 0, when, 0.0f );
	const char* const corner_name [ 1 ] = { "top_left" };
	const float corner_number [ 1 ] = { 20.0f };
	bool beziered = !parity_changed ( "bezier_warp", plain, nullptr, nullptr, 0, when, 0.001f ) && parity_changed ( "bezier_warp", plain, corner_name, corner_number, 1, when, 0.01f );
	const char* const names [ 14 ] = { "warped", "bent", "undone", "pinned", "pulsed", "gridded", "bends", "tubes", "blobbed", "grown", "liquid", "reshaped", "repaired", "beziered" };
	const bool results [ 14 ] = { warped, bent, undone, pinned && pinned_plain, pulsed, gridded, bends, tubes, blobbed, grown, liquid, reshaped, repaired, beziered };

	parity_report ( "distort tool effects", names, results, 14 );

	return warped && bent && undone && pinned && pinned_plain && pulsed && gridded && bends && tubes && blobbed && grown && liquid && reshaped && repaired && beziered;
}

bool proof::parity_words ( const void* from, int32_t id, double time, char* out, int32_t room ) {
	const char* words = "ABC";
	int32_t at = 0;

	for ( ; words [ at ] && at + 1 < room; at++ )
		out [ at ] = words [ at ];

	out [ at ] = 0;

	return true;
}

bool proof::parity_text_is ( const char* got, const char* wanted ) {
	if ( base::equal ( got, wanted ) )
		return true;

	base::writer said;

	said.add ( "text effect wrote \"" ).add ( got ).add ( "\", wanted \"" ).add ( wanted ).add ( "\"\n" );
	host::print ( said.get ( ) );

	return false;
}

bool proof::text_effects_do_their_jobs ( ) {
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	float values [ fx::param_room ] [ 4 ];
	fx::context when;
	base::writer words;
	draw::canvas work;

	when.time = 0.5;
	when.rate = 24.0;
	parity_defaults ( "numbers", values );
	values [ 1 ] [ 0 ] = 3.14159f;
	fx::numbers_text ( values, when, words );

	bool plain = parity_text_is ( words.get ( ), "3.14" );

	values [ 0 ] [ 0 ] = 1.0f;
	values [ 1 ] [ 0 ] = 42.5f;
	values [ 2 ] [ 0 ] = 1.0f;
	fx::numbers_text ( values, when, words );
	plain = parity_text_is ( words.get ( ), "000042.5" ) && plain;
	values [ 0 ] [ 0 ] = 2.0f;
	values [ 1 ] [ 0 ] = 3725.5f;
	fx::numbers_text ( values, when, words );
	plain = parity_text_is ( words.get ( ), "01:02:05:12" ) && plain;
	values [ 0 ] [ 0 ] = 4.0f;
	values [ 1 ] [ 0 ] = 1000.0f;
	fx::numbers_text ( values, when, words );
	plain = parity_text_is ( words.get ( ), "3E8" ) && plain;
	values [ 0 ] [ 0 ] = 6.0f;
	values [ 1 ] [ 0 ] = 60.0f;
	fx::numbers_text ( values, when, words );
	plain = parity_text_is ( words.get ( ), "March 1, 2000" ) && plain;
	parity_defaults ( "timecode", values );
	when.time = 3725.5;
	fx::timecode_text ( values, when, words );

	bool timed = parity_text_is ( words.get ( ), "01:02:05:12" );

	when.time = 0.0;
	values [ 0 ] [ 0 ] = 1.0f;
	values [ 1 ] [ 0 ] = 29.97f;
	values [ 2 ] [ 0 ] = 1800.0f;
	fx::timecode_text ( values, when, words );
	timed = parity_text_is ( words.get ( ), "00:01:00;02" ) && timed;
	values [ 0 ] [ 0 ] = 3.0f;
	values [ 1 ] [ 0 ] = 0.0f;
	values [ 2 ] [ 0 ] = 37.0f;
	fx::timecode_text ( values, when, words );
	timed = parity_text_is ( words.get ( ), "0002+05" ) && timed;

	const char* const value_name [ 1 ] = { "value" };
	const float value_number [ 1 ] = { 123.0f };

	when.time = 0.5;
	parity_fill ( work, 200, 80, clear );
	parity_run ( "numbers", work, value_name, value_number, 1, when );

	bool drawn = fx_alpha_total ( work ) > 100.0f && parity_at ( work, 2, 2, 3 ) == 0.0f;

	parity_fill ( work, 200, 80, clear );
	parity_run ( "timecode", work, nullptr, nullptr, 0, when );

	bool boxed = fx_alpha_total ( work ) > 100.0f && parity_at ( work, 2, 2, 3 ) == 0.0f;
	fx::context along;
	const char* const path_names [ 3 ] = { "mask", "size", "visible_characters" };
	const float path_numbers [ 3 ] = { 3.0f, 16.0f, 100.0f };
	const float none_numbers [ 3 ] = { 3.0f, 16.0f, 0.0f };

	along.fetch_mask = parity_mask;
	along.fetch_words = parity_words;
	parity_fill ( work, 64, 48, clear );
	parity_run ( "path_text", work, path_names, path_numbers, 3, along );

	float set = fx_alpha_total ( work );
	bool pathed = set > 10.0f && parity_at ( work, 30, 44, 3 ) == 0.0f;

	parity_fill ( work, 64, 48, clear );
	parity_run ( "path_text", work, path_names, none_numbers, 3, along );
	pathed = pathed && fx_alpha_total ( work ) == 0.0f;

	const char* const names [ 5 ] = { "plain", "timed", "drawn", "boxed", "pathed" };
	const bool results [ 5 ] = { plain, timed, drawn, boxed, pathed };

	parity_report ( "text effects", names, results, 5 );

	return plain && timed && drawn && boxed && pathed;
}

bool proof::conversion_effects_do_their_jobs ( ) {
	const float mid [ 4 ] = { draw::to_linear ( 0.5f ), draw::to_linear ( 0.5f ), draw::to_linear ( 0.5f ), 1.0f };
	const float green [ 4 ] = { 0.0f, 1.0f, 0.0f, 1.0f };
	const float hot [ 4 ] = { 2.0f, 2.0f, 2.0f, 1.0f };
	const float dim [ 4 ] = { 0.1f, 0.1f, 0.1f, 1.0f };
	fx::context when;
	draw::canvas plain;
	draw::canvas work;

	fx_picture ( plain );
	work = plain;
	parity_run ( "color_profile", work, nullptr, nullptr, 0, when );

	bool kept = parity_same ( work, plain, 0.002f );
	const char* const linear_names [ 2 ] = { "input", "output" };
	const float linear_numbers [ 2 ] = { 0.0f, 1.0f };

	parity_fill ( work, 4, 4, mid );
	parity_run ( "color_profile", work, linear_names, linear_numbers, 2, when );

	bool linearized = base::absolute ( parity_at ( work, 1, 1, 0 ) - draw::to_linear ( draw::to_linear ( 0.5f ) ) ) < 0.001f;
	const char* const wide_names [ 3 ] = { "input", "output", "intent" };
	const float clipped_numbers [ 3 ] = { 3.0f, 0.0f, 0.0f };
	const float eased_numbers [ 3 ] = { 3.0f, 0.0f, 1.0f };
	draw::canvas eased;

	parity_fill ( work, 4, 4, green );
	parity_fill ( eased, 4, 4, green );
	parity_run ( "color_profile", work, wide_names, clipped_numbers, 3, when );
	parity_run ( "color_profile", eased, wide_names, eased_numbers, 3, when );

	bool clipped = parity_at ( work, 0, 0, 2 ) < 0.001f && parity_at ( work, 0, 0, 1 ) > 0.99f;
	bool softened = parity_at ( eased, 0, 0, 2 ) > 0.2f && parity_at ( eased, 0, 0, 1 ) < 0.97f;

	parity_fill ( work, 2, 1, hot );

	for ( int32_t c = 0; c < 4; c++ )
		work.rgba [ 4 + c ] = dim [ c ];

	parity_run ( "highlight_compression", work, nullptr, nullptr, 0, when );

	bool rolled = parity_at ( work, 0, 0, 0 ) > 0.9f && parity_at ( work, 0, 0, 0 ) < 1.0f && parity_at ( work, 1, 0, 0 ) == 0.1f;
	const char* const none_names [ 1 ] = { "amount" };
	const float none_numbers [ 1 ] = { 0.0f };

	parity_fill ( work, 1, 1, hot );
	parity_run ( "highlight_compression", work, none_names, none_numbers, 1, when );

	bool untouched = parity_at ( work, 0, 0, 0 ) == 2.0f;

	work = plain;
	parity_run ( "grow_bounds", work, nullptr, nullptr, 0, when );

	bool same = parity_same ( work, plain, 0.0f );
	const char* const names [ 7 ] = { "kept", "linearized", "clipped", "softened", "rolled", "untouched", "bounds" };
	const bool results [ 7 ] = { kept, linearized, clipped, softened, rolled, untouched, same };

	parity_report ( "conversion effects", names, results, 7 );

	return kept && linearized && clipped && softened && rolled && untouched && same;
}