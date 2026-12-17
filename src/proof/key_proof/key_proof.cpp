#include "proof/key_proof/key_proof.h"
#include "proof/parity_proof/parity_proof.h"
#include "base/math/math.h"

void proof::key_screen ( draw::canvas& out, const float* subject ) {
	draw::canvas_size ( out, 32, 32 );

	for ( int32_t y = 0; y < 32; y++ ) {
		for ( int32_t x = 0; x < 32; x++ ) {
			float* pixel = out.rgba.data ( ) + ( y * 32 + x ) * 4;

			pixel [ 0 ] = x < 16 ? 0.0f : draw::to_linear ( subject [ 0 ] );
			pixel [ 1 ] = x < 16 ? 1.0f : draw::to_linear ( subject [ 1 ] );
			pixel [ 2 ] = x < 16 ? 0.0f : draw::to_linear ( subject [ 2 ] );
			pixel [ 3 ] = 1.0f;
		}
	}
}

float proof::key_encoded ( const draw::canvas& from, int32_t x, int32_t y, int32_t channel ) {
	float alpha = parity_at ( from, x, y, 3 );

	return alpha > 0.0f ? draw::to_encoded ( parity_at ( from, x, y, channel ) / alpha ) : 0.0f;
}

bool proof::key_effects_do_their_jobs ( ) {
	const float skin [ 3 ] = { 0.8f, 0.5f, 0.4f };
	const float spilled [ 3 ] = { 0.6f, 0.8f, 0.5f };
	const float gray [ 4 ] = { draw::to_linear ( 0.5f ), draw::to_linear ( 0.5f ), draw::to_linear ( 0.5f ), 1.0f };
	const float black [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	fx::context when;
	draw::canvas plain;
	draw::canvas work;
	float values [ fx::param_room ] [ 4 ];

	key_screen ( plain, skin );
	work = plain;
	parity_run ( "linear_color_key", work, nullptr, nullptr, 0, when );

	const char* const keep_name [ 1 ] = { "key_operation" };
	const float keep_number [ 1 ] = { 1.0f };
	bool keyed = parity_at ( work, 4, 16, 3 ) < 0.001f && parity_at ( work, 28, 16, 3 ) > 0.999f;

	work = plain;
	parity_run ( "linear_color_key", work, keep_name, keep_number, 1, when );
	keyed = keyed && parity_at ( work, 4, 16, 3 ) > 0.999f && parity_at ( work, 28, 16, 3 ) < 0.001f;

	const float skin_linear [ 4 ] = { draw::to_linear ( skin [ 0 ] ), draw::to_linear ( skin [ 1 ] ), draw::to_linear ( skin [ 2 ] ), 1.0f };
	draw::canvas bare;

	parity_fill ( bare, 16, 16, skin_linear );

	bool clean_skin = !parity_changed ( "spill_suppressor", bare, nullptr, nullptr, 0, when, 0.002f );

	key_screen ( work, spilled );
	parity_run ( "spill_suppressor", work, nullptr, nullptr, 0, when );

	bool despilled = clean_skin && key_encoded ( work, 28, 16, 1 ) < 0.75f && parity_at ( work, 28, 16, 3 ) == 1.0f;

	parity_fill ( work, 32, 32, gray );

	for ( int32_t y = 0; y < 32; y++ )
		for ( int32_t c = 0; c < 3; c++ )
			work.rgba [ ( y * 32 + 16 ) * 4 + c ] = 0.0f;

	parity_defaults ( "wire_removal", values );
	values [ 0 ] [ 0 ] = 51.5625f;
	values [ 0 ] [ 1 ] = 0.0f;
	values [ 1 ] [ 0 ] = 51.5625f;
	values [ 1 ] [ 1 ] = 100.0f;
	parity_apply ( "wire_removal", work, values, when );

	bool unwired = base::absolute ( key_encoded ( work, 16, 10, 0 ) - 0.5f ) < 0.02f && parity_at ( work, 5, 10, 0 ) == gray [ 0 ];
	fx::context plate;
	const char* const plate_names [ 2 ] = { "difference_layer", "blur_before_difference" };
	const float plate_numbers [ 2 ] = { 1.0f, 0.0f };

	parity_fill ( parity_source_picture, 32, 32, gray );
	parity_fill ( work, 32, 32, gray );

	for ( int32_t y = 12; y < 20; y++ ) {
		for ( int32_t x = 12; x < 20; x++ ) {
			work.rgba [ ( y * 32 + x ) * 4 ] = 1.0f;
			work.rgba [ ( y * 32 + x ) * 4 + 1 ] = 0.0f;
			work.rgba [ ( y * 32 + x ) * 4 + 2 ] = 0.0f;
		}
	}

	plate.fetch_layer = parity_layer;
	parity_run ( "difference_matte", work, plate_names, plate_numbers, 2, plate );

	bool differed = parity_at ( work, 2, 2, 3 ) < 0.001f && parity_at ( work, 16, 16, 3 ) > 0.999f;
	fx::context masked;
	const char* const mask_names [ 2 ] = { "foreground", "background" };
	const float two_masks [ 2 ] = { 1.0f, 2.0f };
	const char* const single_names [ 2 ] = { "background", "single_mask_highlight_radius" };
	const float single_numbers [ 2 ] = { 0.0f, 3.0f };
	draw::canvas square;

	parity_fill ( square, 32, 32, black );

	for ( int32_t y = 8; y < 24; y++ )
		for ( int32_t x = 8; x < 24; x++ )
			for ( int32_t c = 0; c < 3; c++ )
				square.rgba [ ( y * 32 + x ) * 4 + c ] = 1.0f;

	masked.fetch_mask = parity_mask;
	work = square;
	parity_run ( "inner_outer_key", work, mask_names, two_masks, 2, masked );

	bool pulled = parity_at ( work, 16, 16, 3 ) > 0.99f && parity_at ( work, 2, 2, 3 ) < 0.01f && parity_at ( work, 6, 16, 3 ) < 0.05f;

	work = square;
	parity_run ( "inner_outer_key", work, single_names, single_numbers, 2, masked );
	pulled = pulled && parity_at ( work, 16, 16, 3 ) > 0.99f && parity_at ( work, 1, 1, 3 ) < 0.01f;

	const char* const strength_name [ 1 ] = { "strength" };
	const float strength_zero [ 1 ] = { 0.0f };

	parity_fill ( work, 32, 32, gray );

	for ( int32_t c = 0; c < 4; c++ )
		work.rgba [ ( 16 * 32 + 16 ) * 4 + c ] *= 0.2f;

	draw::canvas speck = work;
	bool cleaned = !parity_changed ( "key_cleaner", speck, strength_name, strength_zero, 1, when, 0.0f );

	parity_run ( "key_cleaner", work, nullptr, nullptr, 0, when );
	cleaned = cleaned && parity_at ( work, 16, 16, 3 ) > 0.8f && base::absolute ( key_encoded ( work, 16, 16, 0 ) - 0.5f ) < 0.01f;

	const float screen_spill [ 3 ] = { 0.6f, 0.8f, 0.5f };
	const char* const view_name [ 1 ] = { "view" };
	const float view_matte [ 1 ] = { 1.0f };

	work = plain;
	parity_run ( "keylight", work, nullptr, nullptr, 0, when );

	bool lit = parity_at ( work, 4, 16, 3 ) < 0.001f && parity_at ( work, 28, 16, 3 ) > 0.999f;

	work = plain;
	parity_run ( "keylight", work, view_name, view_matte, 1, when );
	lit = lit && parity_at ( work, 4, 16, 0 ) < 0.001f && parity_at ( work, 28, 16, 0 ) > 0.999f && parity_at ( work, 4, 16, 3 ) == 1.0f;
	key_screen ( work, screen_spill );
	parity_run ( "keylight", work, nullptr, nullptr, 0, when );
	lit = lit && key_encoded ( work, 28, 16, 1 ) < 0.6f && parity_at ( work, 28, 16, 3 ) > 0.3f && parity_at ( work, 28, 16, 3 ) < 0.9f;

	const char* const names [ 8 ] = { "keyed", "despilled", "unwired", "differed", "pulled", "cleaned", "lit", "clean_skin" };
	const bool results [ 8 ] = { keyed, despilled, unwired, differed, pulled, cleaned, lit, clean_skin };

	parity_report ( "key effects", names, results, 8 );

	return keyed && despilled && unwired && differed && pulled && cleaned && lit;
}