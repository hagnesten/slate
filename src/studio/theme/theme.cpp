#include "studio/theme/theme.h"
#include "base/math/math.h"

studio::theme studio::theme_now;

void studio::theme_fill ( bool dark, draw::color* out ) {
	const uint32_t dark_tones [ tone_count ] = { 0x121416, 0x1A1D20, 0x24282C, 0x0E1012, 0x2C3136, 0xE4E7EA, 0xA3AAB2, 0x6B737C, 0xE6C34A, 0x1A1606, 0x2A2E33, 0xE5484D, 0x4CB782, 0xE2A336 };
	const uint32_t light_tones [ tone_count ] = { 0xF4F5F6, 0xFFFFFF, 0xECEEF0, 0xE6E8EB, 0xD5D9DD, 0x1B1F23, 0x4F5862, 0x8A929B, 0xB8901A, 0xFFFFFF, 0xE3E6E9, 0xD13438, 0x2E8B5F, 0xB9770E };

	for ( int32_t i = 0; i < tone_count; i++ )
		out [ i ] = draw::from_hex ( dark ? dark_tones [ i ] : light_tones [ i ] );
}

void studio::theme_set ( bool dark ) {
	theme_now.dark = dark;
	theme_now.fading = false;
	theme_fill ( dark, theme_now.tones );
}

void studio::theme_fade ( bool dark ) {
	for ( int32_t i = 0; i < tone_count; i++ )
		theme_now.from [ i ] = theme_now.tones [ i ];

	theme_now.dark = dark;
	theme_fill ( dark, theme_now.to );
	motion_snap ( theme_now.blend, 0.0f );
	motion_aim ( theme_now.blend, 1.0f, motion_normal );
	theme_now.fading = theme_now.blend.moving;

	if ( !theme_now.fading )
		theme_set ( dark );
}

void studio::theme_step ( ) {
	if ( !theme_now.fading )
		return;

	float mixed = motion_read ( theme_now.blend );

	if ( !theme_now.blend.moving ) {
		theme_set ( theme_now.dark );

		return;
	}

	for ( int32_t i = 0; i < tone_count; i++ ) {
		theme_now.tones [ i ].r = base::mix ( theme_now.from [ i ].r, theme_now.to [ i ].r, mixed );
		theme_now.tones [ i ].g = base::mix ( theme_now.from [ i ].g, theme_now.to [ i ].g, mixed );
		theme_now.tones [ i ].b = base::mix ( theme_now.from [ i ].b, theme_now.to [ i ].b, mixed );
	}
}

draw::color studio::ink ( tone which, float alpha ) {
	draw::color made = theme_now.tones [ static_cast < int32_t > ( which ) ];

	made.a = alpha;

	return made;
}

draw::color studio::label_color ( int32_t index ) {
	const uint32_t labels [ 16 ] = { 0xB5645E, 0xB98A4E, 0xA9A85A, 0x6FA36E, 0x5E9FA6, 0x6688B8, 0x8C78B0, 0xA86F98, 0xC4877A, 0x8E9A58, 0x4F8E80, 0x7F92C4, 0xB07AA0, 0x9C7F5E, 0x6B7682, 0xC9A96B };

	return draw::from_hex ( labels [ ( ( index % 16 ) + 16 ) % 16 ] );
}