#include "proof/world_proof/world_proof.h"
#include "proof/parity_proof/parity_proof.h"
#include "proof/fx_proof/fx_proof.h"
#include "base/math/math.h"

int32_t proof::world_alpha_outside ( const draw::canvas& from ) {
	int32_t found = 0;

	for ( int32_t y = 0; y < from.height; y++ )
		for ( int32_t x = 0; x < from.width; x++ )
			found += ( x < 16 || x >= 48 || y < 12 || y >= 36 ) && parity_at ( from, x, y, 3 ) > 0.05f ? 1 : 0;

	return found;
}

bool proof::world_effects_do_their_jobs ( ) {
	fx::context when;
	fx::context later;
	draw::canvas plain;
	draw::canvas work;
	draw::canvas other;

	later.time = 1.0;
	later.rate = 24.0;
	fx_picture ( plain );

	const char* const swing_name [ 1 ] = { "y_rotation" };
	const float swing_none [ 1 ] = { 0.0f };
	bool danced = parity_changed ( "card_dance", plain, nullptr, nullptr, 0, when, 0.05f ) && !parity_changed ( "card_dance", plain, swing_name, swing_none, 1, when, 0.02f );
	const char* const start_name [ 1 ] = { "start_time" };
	const float start_late [ 1 ] = { 5.0f };
	bool shattered = parity_changed ( "pixel_polly", plain, nullptr, nullptr, 0, later, 0.05f ) && !parity_changed ( "pixel_polly", plain, start_name, start_late, 1, later, 0.02f );

	work = plain;
	other = plain;
	parity_run ( "wave_world", work, nullptr, nullptr, 0, when );
	parity_run ( "wave_world", other, nullptr, nullptr, 0, later );

	bool rippled = !parity_same ( work, other, 0.01f );

	for ( int32_t i = 0; i < 64 * 48; i++ )
		rippled = rippled && other.rgba [ i * 4 + 3 ] == 1.0f && work.rgba [ i * 4 + 3 ] == 1.0f;

	const char* const density_name [ 1 ] = { "density" };
	const float density_none [ 1 ] = { 0.0f };

	work = plain;
	parity_run ( "hair", work, nullptr, nullptr, 0, when );

	bool grown = world_alpha_outside ( work ) > 0 && !parity_changed ( "hair", plain, density_name, density_none, 1, when, 0.0f );
	const char* const birth_name [ 1 ] = { "birth_rate" };
	const float birth_none [ 1 ] = { 0.0f };
	bool poured = parity_changed ( "mr_mercury", plain, nullptr, nullptr, 0, later, 0.05f ) && !parity_changed ( "mr_mercury", plain, birth_name, birth_none, 1, later, 0.0f );
	bool foamed = parity_changed ( "foam", plain, nullptr, nullptr, 0, later, 0.05f ) && !parity_changed ( "foam", plain, birth_name, birth_none, 1, later, 0.0f );
	const char* const rate_name [ 1 ] = { "rate" };
	const float rate_none [ 1 ] = { 0.0f };

	work = plain;
	other = plain;
	parity_run ( "particle_playground", work, nullptr, nullptr, 0, later );
	parity_run ( "particle_playground", other, rate_name, rate_none, 1, later );

	int32_t lit = 0;
	int32_t dark = 0;

	for ( int32_t i = 0; i < 64 * 48; i++ ) {
		lit += work.rgba [ i * 4 + 3 ] > 0.05f ? 1 : 0;
		dark += other.rgba [ i * 4 + 3 ] > 0.0f ? 1 : 0;
	}

	bool fired = lit > 0 && dark == 0;

	work = plain;
	other = plain;
	parity_run ( "particle_world_3d", work, nullptr, nullptr, 0, later );
	parity_run ( "particle_world_3d", other, birth_name, birth_none, 1, later );

	bool sprayed = !parity_same ( work, other, 0.01f );
	const char* const names [ 8 ] = { "danced", "shattered", "rippled", "grown", "poured", "foamed", "fired", "sprayed" };
	const bool results [ 8 ] = { danced, shattered, rippled, grown, poured, foamed, fired, sprayed };

	parity_report ( "world effects", names, results, 8 );

	return danced && shattered && rippled && grown && poured && foamed && fired && sprayed;
}