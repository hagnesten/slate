#include "comp/look/look.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

comp::look_state comp::look_now;

const char* const comp::look_names [ look_count ] = { "active", "front", "left", "top", "back", "right", "bottom", "custom1", "custom2", "custom3" };

const char* const comp::look_titles [ look_count ] = { "Active camera", "Front", "Left", "Top", "Back", "Right", "Bottom", "Custom view 1", "Custom view 2", "Custom view 3" };

bool comp::look_find ( const char* name, look_kind& out ) {
	for ( int32_t i = 0; i < look_count; i++ ) {
		if ( base::equal ( name, look_names [ i ] ) ) {
			out = static_cast < look_kind > ( i );

			return true;
		}
	}

	return false;
}

bool comp::look_camera ( const composition& in, float* eye, float* zoom, float* pan, float* lean, float* roll ) {
	const float turns [ 7 ] [ 2 ] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 90.0f, 0.0f }, { 0.0f, -90.0f }, { 180.0f, 0.0f }, { -90.0f, 0.0f }, { 0.0f, 90.0f } };
	int32_t kind = static_cast < int32_t > ( look_now.view );

	if ( kind <= 0 || kind >= look_count )
		return false;

	float standard = static_cast < float > ( in.width ) * 1.3889f;
	float across = 0.0f;
	float down = 0.0f;
	float distance = 0.0f;
	float focal = 0.0f;

	if ( kind < static_cast < int32_t > ( look_kind::CUSTOM_1 ) ) {
		across = turns [ kind ] [ 0 ];
		down = turns [ kind ] [ 1 ];
		distance = standard * look_far;
		focal = distance * look_flat_scale;
	} else {
		int32_t custom = kind - static_cast < int32_t > ( look_kind::CUSTOM_1 );

		across = look_now.orbit_across [ custom ];
		down = look_now.orbit_down [ custom ];
		distance = standard * base::most ( look_now.distance [ custom ], 0.05f );
		focal = standard;
	}

	float pan_angle = across * base::pi / 180.0f;
	float lean_angle = down * base::pi / 180.0f;
	float facing [ 3 ] = { base::cosine ( lean_angle ) * base::sine ( pan_angle ), -base::sine ( lean_angle ), base::cosine ( lean_angle ) * base::cosine ( pan_angle ) };
	float target [ 3 ] = { static_cast < float > ( in.width ) * 0.5f, static_cast < float > ( in.height ) * 0.5f, 0.0f };

	for ( int32_t c = 0; c < 3; c++ )
		eye [ c ] = target [ c ] - facing [ c ] * distance;

	zoom [ 0 ] = focal;
	pan [ 0 ] = across;
	lean [ 0 ] = down;
	roll [ 0 ] = 0.0f;

	return true;
}

uint64_t comp::look_key ( ) {
	uint64_t key = static_cast < uint64_t > ( look_now.view ) * 0x9e3779b97f4a7c15ull;

	if ( look_now.view >= look_kind::CUSTOM_1 ) {
		int32_t custom = static_cast < int32_t > ( look_now.view ) - static_cast < int32_t > ( look_kind::CUSTOM_1 );

		key ^= static_cast < uint64_t > ( static_cast < int64_t > ( look_now.orbit_across [ custom ] * 1000.0f ) ) * 0xbf58476d1ce4e5b9ull;
		key ^= static_cast < uint64_t > ( static_cast < int64_t > ( look_now.orbit_down [ custom ] * 1000.0f ) ) * 0x94d049bb133111ebull;
		key ^= static_cast < uint64_t > ( static_cast < int64_t > ( look_now.distance [ custom ] * 1000.0f ) ) * 0x2545f4914f6cdd1dull;
	}

	return key;
}