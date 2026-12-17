#include "proof/generate_proof/generate_proof.h"
#include "proof/parity_proof/parity_proof.h"
#include "proof/fx_proof/fx_proof.h"
#include "base/math/math.h"

bool proof::generate_effects_do_their_jobs ( ) {
	fx::context when;
	fx::context later;
	draw::canvas plain;
	draw::canvas work;
	draw::canvas other;
	float values [ fx::param_room ] [ 4 ];

	later.time = 1.0;
	fx_picture ( plain );
	work = plain;
	parity_run ( "beam", work, nullptr, nullptr, 0, when );

	const char* const time_name [ 1 ] = { "time" };
	const float zero [ 1 ] = { 0.0f };
	bool beamed = parity_at ( work, 32, 24, 3 ) > 0.99f && parity_at ( work, 32, 24, 0 ) > 0.9f && parity_at ( work, 5, 24, 3 ) == 0.0f && parity_at ( work, 32, 2, 3 ) == 0.0f && !parity_changed ( "beam", plain, time_name, zero, 1, when, 0.0f );

	work = plain;
	other = plain;
	parity_run ( "lightning", work, nullptr, nullptr, 0, when );
	parity_run ( "lightning", other, nullptr, nullptr, 0, later );

	bool struck = parity_at ( work, 12, 12, 3 ) > 0.99f && parity_at ( work, 12, 12, 0 ) > 0.99f && !parity_same ( work, other, 0.01f );
	const char* const conduct_name [ 1 ] = { "conductivity" };
	const float conduct_number [ 1 ] = { 37.5f };

	work = plain;
	other = plain;
	parity_run ( "advanced_lightning", work, nullptr, nullptr, 0, when );
	parity_run ( "advanced_lightning", other, conduct_name, conduct_number, 1, when );

	bool stormed = parity_at ( work, 31, 4, 3 ) > 0.99f && !parity_same ( work, other, 0.01f );

	work = plain;
	parity_run ( "fractal", work, nullptr, nullptr, 0, when );

	bool inside = parity_at ( work, 32, 24, 3 ) > 0.99f && parity_at ( work, 32, 24, 0 ) + parity_at ( work, 32, 24, 1 ) + parity_at ( work, 32, 24, 2 ) < 0.001f;
	bool escaped = parity_at ( work, 0, 0, 0 ) + parity_at ( work, 0, 0, 1 ) + parity_at ( work, 0, 0, 2 ) > 0.05f;

	work = plain;
	parity_run ( "light_burst", work, nullptr, nullptr, 0, when );

	bool burst = parity_at ( work, 10, 24, 3 ) > 0.05f && parity_at ( plain, 10, 24, 3 ) == 0.0f;
	const char* const speed_name [ 1 ] = { "velocity" };
	const float speed_number [ 1 ] = { 20.0f };

	work = plain;
	parity_run ( "radio_waves", work, speed_name, speed_number, 1, later );

	bool waved = parity_at ( work, 52, 24, 3 ) > 0.5f && parity_at ( work, 58, 24, 3 ) == 0.0f && !parity_changed ( "radio_waves", plain, speed_name, speed_number, 1, when, 0.0f );

	work = plain;
	parity_run ( "threads", work, nullptr, nullptr, 0, when );

	int32_t gaps = 0;
	int32_t solid = 0;
	int32_t leaked = 0;

	for ( int32_t y = 0; y < 48; y++ ) {
		for ( int32_t x = 0; x < 64; x++ ) {
			bool rect = x >= 16 && x < 48 && y >= 12 && y < 36;
			float alpha = parity_at ( work, x, y, 3 );

			gaps += rect && alpha < 0.5f ? 1 : 0;
			solid += rect && alpha > 0.99f ? 1 : 0;
			leaked += !rect && alpha > 0.0f ? 1 : 0;
		}
	}

	bool woven = gaps >= 12 && parity_at ( work, 31, 23, 3 ) == 0.0f && solid > 200 && leaked == 0;

	work = plain;
	parity_run ( "paint_bucket", work, nullptr, nullptr, 0, when );

	bool filled = base::absolute ( parity_at ( work, 32, 24, 0 ) - draw::to_linear ( 230.0f / 255.0f ) ) < 0.01f && parity_at ( work, 20, 24, 0 ) == parity_at ( plain, 20, 24, 0 );

	parity_defaults ( "paint_bucket", values );
	values [ 0 ] [ 0 ] = 3.125f;
	values [ 0 ] [ 1 ] = 4.2f;
	values [ 1 ] [ 0 ] = 2.0f;
	work = plain;
	parity_apply ( "paint_bucket", work, values, when );

	bool clear_filled = parity_at ( work, 2, 2, 3 ) > 0.99f && parity_at ( work, 32, 24, 0 ) == parity_at ( plain, 32, 24, 0 );
	const char* const names [ 10 ] = { "beamed", "struck", "stormed", "inside", "escaped", "burst", "waved", "woven", "filled", "clear_filled" };
	const bool results [ 10 ] = { beamed, struck, stormed, inside, escaped, burst, waved, woven, filled, clear_filled };

	parity_report ( "generate effects", names, results, 10 );

	return beamed && struck && stormed && inside && escaped && burst && waved && woven && filled && clear_filled;
}