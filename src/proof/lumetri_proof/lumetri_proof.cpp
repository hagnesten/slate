#include "proof/lumetri_proof/lumetri_proof.h"
#include "proof/parity_proof/parity_proof.h"
#include "proof/fx_proof/fx_proof.h"
#include "base/math/math.h"

bool proof::lumetri_grades_in_order ( ) {
	fx::context when;
	draw::canvas plain;
	draw::canvas work;
	float values [ fx::param_room ] [ 4 ];

	fx_picture ( plain );

	bool kept = !parity_changed ( "lumetri_color", plain, nullptr, nullptr, 0, when, 0.003f );
	const float gray [ 4 ] = { draw::to_linear ( 0.4f ), draw::to_linear ( 0.4f ), draw::to_linear ( 0.4f ), 1.0f };

	parity_defaults ( "lumetri_color", values );
	values [ 0 ] [ 2 ] = 1.0f;
	parity_fill ( work, 16, 16, gray );
	parity_apply ( "lumetri_color", work, values, when );

	bool exposed = base::absolute ( parity_at ( work, 8, 8, 0 ) - gray [ 0 ] * 2.0f ) < 0.003f;

	parity_defaults ( "lumetri_color", values );
	values [ 2 ] [ 0 ] = 0.0f;
	work = plain;
	parity_apply ( "lumetri_color", work, values, when );

	bool grayed = base::absolute ( parity_at ( work, 40, 20, 0 ) - parity_at ( work, 40, 20, 1 ) ) < 0.001f && base::absolute ( parity_at ( work, 40, 20, 1 ) - parity_at ( work, 40, 20, 2 ) ) < 0.001f;
	const float red [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };

	parity_defaults ( "lumetri_color", values );
	values [ 6 ] [ 0 ] = 0.0f;
	values [ 6 ] [ 2 ] = 120.0f;
	parity_fill ( work, 16, 16, red );
	parity_apply ( "lumetri_color", work, values, when );

	bool shifted = parity_at ( work, 8, 8, 1 ) > 0.99f && parity_at ( work, 8, 8, 0 ) < 0.01f;
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	parity_defaults ( "lumetri_color", values );
	values [ 7 ] [ 0 ] = -100.0f;
	values [ 7 ] [ 3 ] = 10.0f;
	parity_fill ( work, 64, 32, white );
	parity_apply ( "lumetri_color", work, values, when );

	bool vignetted = parity_at ( work, 0, 0, 0 ) < 0.001f && parity_at ( work, 32, 16, 0 ) > 0.999f;
	const float dark [ 4 ] = { draw::to_linear ( 0.1f ), draw::to_linear ( 0.1f ), draw::to_linear ( 0.1f ), 1.0f };

	parity_defaults ( "lumetri_color", values );
	values [ 3 ] [ 2 ] = 100.0f;
	parity_fill ( work, 16, 16, dark );
	parity_apply ( "lumetri_color", work, values, when );

	bool tinted = parity_at ( work, 8, 8, 2 ) > parity_at ( work, 8, 8, 0 ) + 0.02f && base::absolute ( parity_at ( work, 8, 8, 0 ) - dark [ 0 ] ) < 0.002f;
	const char* const names [ 6 ] = { "kept", "exposed", "grayed", "shifted", "vignetted", "tinted" };
	const bool results [ 6 ] = { kept, exposed, grayed, shifted, vignetted, tinted };

	parity_report ( "lumetri", names, results, 6 );

	return kept && exposed && grayed && shifted && vignetted && tinted;
}