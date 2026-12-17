#include "proof/time_proof/time_proof.h"
#include "proof/parity_proof/parity_proof.h"
#include "base/math/math.h"

bool proof::time_effects_do_their_jobs ( ) {
	fx::context moving;
	draw::canvas plain;
	draw::canvas work;
	draw::canvas wanted;
	float values [ fx::param_room ] [ 4 ];

	moving.fetch = parity_moving;
	moving.time = 0.5;
	moving.rate = 24.0;
	parity_pattern ( plain, 128, 64, 0.0f );

	const char* const shutter_names [ 2 ] = { "shutter_angle", "shutter_phase" };
	const float shut [ 2 ] = { 0.0f, -90.0f };
	const float wide_open [ 2 ] = { 720.0f, -360.0f };
	bool forced = !parity_changed ( "force_motion_blur", plain, shutter_names, shut, 2, moving, 0.0001f ) && parity_changed ( "force_motion_blur", plain, shutter_names, wide_open, 2, moving, 0.01f );
	const char* const step_names [ 2 ] = { "forward_steps", "backward_steps" };
	const float no_steps [ 2 ] = { 0.0f, 0.0f };

	work = plain;
	parity_run ( "wide_time", work, nullptr, nullptr, 0, moving );
	parity_pattern ( wanted, 128, 64, 0.0f );

	for ( int32_t i = 0; i < wanted.rgba.count ( ); i++ )
		wanted.rgba [ i ] = 0.0f;

	for ( int32_t k = -2; k <= 2; k++ ) {
		draw::canvas frame;

		parity_pattern ( frame, 128, 64, static_cast < float > ( k ) * 8.0f );

		for ( int32_t i = 0; i < wanted.rgba.count ( ); i++ )
			wanted.rgba [ i ] += frame.rgba [ i ] * 0.2f;
	}

	bool widened = parity_same ( work, wanted, 0.0001f ) && !parity_changed ( "wide_time", plain, step_names, no_steps, 2, moving, 0.0001f );
	const char* const angle_name [ 1 ] = { "shutter_angle" };
	const float angle_zero [ 1 ] = { 0.0f };
	bool smeared = parity_changed ( "pixel_motion_blur", plain, nullptr, nullptr, 0, moving, 0.01f ) && !parity_changed ( "pixel_motion_blur", plain, angle_name, angle_zero, 1, moving, 0.0001f );

	work = plain;
	parity_run ( "timewarp", work, nullptr, nullptr, 0, moving );
	parity_pattern ( wanted, 128, 64, -48.0f );

	bool retimed = parity_same ( work, wanted, 0.0001f );

	parity_defaults ( "timewarp", values );
	values [ 1 ] [ 0 ] = 1.0f;
	values [ 2 ] [ 0 ] = 3.0f;
	values [ 4 ] [ 0 ] = 10.0f;
	work = plain;
	parity_apply ( "timewarp", work, values, moving );
	parity_pattern ( wanted, 128, 64, -72.0f );

	for ( int32_t y = 0; y < 64; y++ )
		for ( int32_t x = 0; x < 128; x++ )
			for ( int32_t c = 0; c < 4; c++ )
				retimed = retimed && base::absolute ( parity_at ( work, x, y, c ) - parity_at ( wanted, base::most ( x, 10 ), y, c ) ) < 0.0001f;

	const char* const names [ 4 ] = { "forced", "widened", "smeared", "retimed" };
	const bool results [ 4 ] = { forced, widened, smeared, retimed };

	parity_report ( "time effects", names, results, 4 );

	return forced && widened && smeared && retimed;
}