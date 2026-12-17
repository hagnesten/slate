#include "studio/veil/veil.h"
#include "studio/stage/stage.h"
#include "base/math/math.h"

studio::veil_state studio::veil_now;

uint32_t studio::veil_mix ( uint32_t under, uint32_t over, int32_t share ) {
	uint32_t made = 0;

	for ( int32_t shift = 0; shift < 24; shift += 8 ) {
		int32_t from = static_cast < int32_t > ( ( under >> shift ) & 255 );
		int32_t to = static_cast < int32_t > ( ( over >> shift ) & 255 );

		made |= static_cast < uint32_t > ( from + ( ( to - from ) * share + 128 ) / 256 ) << shift;
	}

	return made | ( over & 0xFF000000u );
}

void studio::veil_begin ( draw::rect area, float alpha ) {
	if ( !stage_now.target || veil_now.depth >= veil_room )
		return;

	draw::surface& target = *stage_now.target;
	veil_layer& layer = veil_now.layers [ veil_now.depth++ ];
	int32_t left = base::clamp ( static_cast < int32_t > ( base::floor ( area.x ) ), 0, target.width );
	int32_t top = base::clamp ( static_cast < int32_t > ( base::floor ( area.y ) ), 0, target.height );
	int32_t right = base::clamp ( static_cast < int32_t > ( base::ceil ( area.x + area.w ) ), left, target.width );
	int32_t bottom = base::clamp ( static_cast < int32_t > ( base::ceil ( area.y + area.h ) ), top, target.height );

	layer.x = left;
	layer.y = top;
	layer.w = alpha >= 1.0f ? 0 : right - left;
	layer.h = alpha >= 1.0f ? 0 : bottom - top;
	layer.under.resize ( layer.w * layer.h );

	for ( int32_t row = 0; row < layer.h; row++ )
		for ( int32_t i = 0; i < layer.w; i++ )
			layer.under [ row * layer.w + i ] = target.pixels [ ( layer.y + row ) * target.width + layer.x + i ];
}

float studio::veil_enter ( uint64_t id, uint64_t showing, draw::rect area, float seconds ) {
	motion_value& fade = stage_motion ( stage_id ( "veil_enter", id ), 1.0f );
	bool known = false;

	for ( veil_seen& each : veil_now.seen ) {
		if ( each.id != id )
			continue;

		known = true;

		if ( each.showing != showing )
			motion_snap ( fade, 0.0f );

		each.showing = showing;
	}

	if ( !known ) {
		veil_seen made;

		made.id = id;
		made.showing = showing;
		veil_now.seen.push ( made );
	}

	motion_aim ( fade, 1.0f, seconds );

	float alpha = motion_read ( fade );

	veil_begin ( area, alpha );

	return alpha;
}

void studio::veil_end ( float alpha ) {
	if ( !stage_now.target || veil_now.depth <= 0 )
		return;

	draw::surface& target = *stage_now.target;
	veil_layer& layer = veil_now.layers [ --veil_now.depth ];
	int32_t share = base::clamp ( static_cast < int32_t > ( alpha * 256.0f + 0.5f ), 0, 256 );

	if ( share >= 256 || layer.x + layer.w > target.width || layer.y + layer.h > target.height )
		return;

	for ( int32_t row = 0; row < layer.h; row++ ) {
		for ( int32_t i = 0; i < layer.w; i++ ) {
			uint32_t& pixel = target.pixels [ ( layer.y + row ) * target.width + layer.x + i ];

			pixel = veil_mix ( layer.under [ row * layer.w + i ], pixel, share );
		}
	}
}