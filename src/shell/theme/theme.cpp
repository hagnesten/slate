#include "shell/theme/theme.h"

shell::theme shell::theme_now;

void shell::theme_set ( bool dark ) {
	const uint32_t dark_tones [ static_cast < int32_t > ( tone::COUNT ) ] = { 0x121416, 0x1A1D20, 0x24282C, 0x0E1012, 0x2C3136, 0xE4E7EA, 0xA3AAB2, 0x6B737C, 0xE6C34A, 0x1A1606, 0x2A2E33, 0xE5484D, 0x4CB782, 0xE2A336 };
	const uint32_t light_tones [ static_cast < int32_t > ( tone::COUNT ) ] = { 0xF4F5F6, 0xFFFFFF, 0xECEEF0, 0xE6E8EB, 0xD5D9DD, 0x1B1F23, 0x4F5862, 0x8A929B, 0xB8901A, 0xFFFFFF, 0xE3E6E9, 0xD13438, 0x2E8B5F, 0xB9770E };

	theme_now.dark = dark;

	for ( int32_t i = 0; i < static_cast < int32_t > ( tone::COUNT ); i++ )
		theme_now.tones [ i ] = render::from_hex ( dark ? dark_tones [ i ] : light_tones [ i ] );
}

render::color shell::ink ( tone which, float alpha ) {
	render::color made = theme_now.tones [ static_cast < int32_t > ( which ) ];

	made.a = alpha;

	return made;
}

render::color shell::label_color ( int32_t index ) {
	const uint32_t labels [ 8 ] = { 0xB5645E, 0xB98A4E, 0xA9A85A, 0x6FA36E, 0x5E9FA6, 0x6688B8, 0x8C78B0, 0xA86F98 };

	return render::from_hex ( labels [ ( ( index % 8 ) + 8 ) % 8 ] );
}