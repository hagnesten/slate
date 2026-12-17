#include "proof/depth_proof/depth_proof.h"
#include "proof/parity_proof/parity_proof.h"
#include "base/math/math.h"

void proof::depth_ramp ( draw::canvas& out ) {
	draw::canvas_size ( out, 32, 16 );

	for ( int32_t y = 0; y < 16; y++ ) {
		for ( int32_t x = 0; x < 32; x++ ) {
			float* pixel = out.rgba.data ( ) + ( y * 32 + x ) * 4;
			float level = draw::to_linear ( static_cast < float > ( x ) / 31.0f );

			pixel [ 0 ] = level;
			pixel [ 1 ] = level;
			pixel [ 2 ] = level;
			pixel [ 3 ] = 1.0f;
		}
	}
}

bool proof::depth_effects_do_their_jobs ( ) {
	fx::context when;
	fx::context passes;
	draw::canvas ramp;
	draw::canvas work;
	draw::canvas checks;

	depth_ramp ( ramp );
	work = ramp;
	parity_run ( "channel_extract", work, nullptr, nullptr, 0, when );

	bool extracted = parity_same ( work, ramp, 0.002f );

	work = ramp;
	parity_run ( "depth_matte", work, nullptr, nullptr, 0, when );

	bool matted = parity_at ( work, 4, 8, 3 ) > 0.999f && parity_at ( work, 28, 8, 3 ) < 0.001f;

	parity_source_picture = ramp;
	passes.fetch_layer = parity_layer;
	draw::canvas_size ( checks, 32, 16 );

	for ( int32_t y = 0; y < 16; y++ ) {
		for ( int32_t x = 0; x < 32; x++ ) {
			float level = ( x + y ) % 2 == 0 ? 1.0f : 0.0f;

			for ( int32_t c = 0; c < 3; c++ )
				checks.rgba [ ( y * 32 + x ) * 4 + c ] = level;

			checks.rgba [ ( y * 32 + x ) * 4 + 3 ] = 1.0f;
		}
	}

	const char* const layer_name [ 1 ] = { "depth_layer" };
	const float layer_one [ 1 ] = { 1.0f };

	work = checks;
	parity_run ( "depth_of_field", work, layer_name, layer_one, 1, passes );

	bool focused = base::absolute ( parity_at ( work, 16, 8, 0 ) - parity_at ( checks, 16, 8, 0 ) ) < 0.001f && base::absolute ( parity_at ( work, 1, 8, 0 ) - 0.5f ) < 0.2f;

	work = ramp;
	parity_run ( "fog_3d", work, nullptr, nullptr, 0, when );

	bool fogged = parity_at ( work, 2, 8, 0 ) == parity_at ( ramp, 2, 8, 0 ) && base::absolute ( parity_at ( work, 31, 8, 2 ) - draw::to_linear ( 208.0f / 255.0f ) ) < 0.01f;
	draw::canvas ids;
	const float one = draw::to_linear ( 1.0f / 255.0f );
	const float two = draw::to_linear ( 2.0f / 255.0f );

	draw::canvas_size ( ids, 32, 16 );

	for ( int32_t i = 0; i < 32 * 16; i++ ) {
		float level = i % 32 < 16 ? one : two;

		ids.rgba [ i * 4 ] = level;
		ids.rgba [ i * 4 + 1 ] = level;
		ids.rgba [ i * 4 + 2 ] = level;
		ids.rgba [ i * 4 + 3 ] = 1.0f;
	}

	work = ids;
	parity_run ( "id_matte", work, nullptr, nullptr, 0, when );

	bool picked = parity_at ( work, 4, 8, 3 ) > 0.999f && parity_at ( work, 28, 8, 3 ) < 0.001f;

	work = ids;
	parity_run ( "identifier", work, nullptr, nullptr, 0, when );

	bool named = false;

	for ( int32_t c = 0; c < 3; c++ )
		named = named || base::absolute ( parity_at ( work, 4, 8, c ) - parity_at ( work, 28, 8, c ) ) > 0.05f;

	const char* const names [ 6 ] = { "extracted", "matted", "focused", "fogged", "picked", "named" };
	const bool results [ 6 ] = { extracted, matted, focused, fogged, picked, named };

	parity_report ( "depth effects", names, results, 6 );

	return extracted && matted && focused && fogged && picked && named;
}