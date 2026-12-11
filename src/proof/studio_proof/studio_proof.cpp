#include "proof/studio_proof/studio_proof.h"
#include "studio/motion/motion.h"
#include "studio/theme/theme.h"
#include "studio/audit/audit.h"
#include "draw/surface/surface.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

bool proof::motion_lands_exactly ( ) {
	studio::motion_state kept = studio::motion_shared;
	studio::motion_value slide;
	draw::surface moved;
	draw::surface rest;
	float last = 0.0f;
	bool rising = true;

	studio::motion_shared.level = studio::motion_level::FULL;
	studio::motion_begin ( 10.0 );
	studio::motion_snap ( slide, 12.0f );
	studio::motion_aim ( slide, 187.0f, studio::motion_normal );
	last = slide.now;

	for ( int32_t frame = 1; frame <= 40; frame++ ) {
		studio::motion_begin ( 10.0 + frame / 120.0 );

		float now = studio::motion_read ( slide );

		if ( now < last )
			rising = false;

		last = now;
	}

	bool settled = !slide.moving && !studio::motion_busy ( ) && last == 187.0f;

	draw::surface_size ( moved, 240, 32 );
	draw::surface_size ( rest, 240, 32 );
	draw::clear ( moved, draw::from_hex ( 0x101010 ) );
	draw::clear ( rest, draw::from_hex ( 0x101010 ) );
	draw::fill_round ( moved, draw::rect { last, 4.0f, 40.0f, 24.0f }, 4.0f, draw::from_hex ( 0xE6C34A ) );
	draw::fill_round ( rest, draw::rect { 187.0f, 4.0f, 40.0f, 24.0f }, 4.0f, draw::from_hex ( 0xE6C34A ) );

	bool same = base::same ( moved.pixels.data ( ), rest.pixels.data ( ), 240 * 32 * 4 );

	studio::motion_shared = kept;

	return settled && rising && same;
}

bool proof::motion_can_be_interrupted ( ) {
	studio::motion_state kept = studio::motion_shared;
	studio::motion_value fade;

	studio::motion_shared.level = studio::motion_level::FULL;
	studio::motion_begin ( 0.0 );
	studio::motion_aim ( fade, 1.0f, studio::motion_slow );
	studio::motion_begin ( 0.1 );

	float middle = studio::motion_read ( fade );

	studio::motion_aim ( fade, 0.0f, studio::motion_slow );

	bool from_here = fade.from == middle && middle > 0.0f && middle < 1.0f;

	studio::motion_begin ( 0.11 );

	float after = studio::motion_read ( fade );
	bool no_jump = base::absolute ( after - middle ) < 0.2f && after <= middle;

	studio::motion_begin ( 1.0 );

	bool landed = studio::motion_read ( fade ) == 0.0f && !fade.moving;

	studio::motion_shared = kept;

	return from_here && no_jump && landed;
}

bool proof::motion_levels_shorten_or_skip ( ) {
	studio::motion_state kept = studio::motion_shared;
	studio::motion_value value;

	studio::motion_shared.level = studio::motion_level::OFF;
	studio::motion_begin ( 0.0 );
	studio::motion_aim ( value, 50.0f );

	bool skipped = !value.moving && value.now == 50.0f;

	studio::motion_shared.level = studio::motion_level::REDUCED;
	studio::motion_aim ( value, 0.0f, studio::motion_slow );

	bool shortened = value.moving && value.seconds == studio::motion_quick;

	studio::motion_shared.level = studio::motion_level::FULL;

	bool bounded = studio::motion_length ( 5.0f ) == studio::motion_slow && studio::motion_length ( 0.001f ) == studio::motion_quick;
	bool eased = studio::ease_at ( studio::motion_ease::OUT, 0.0f ) == 0.0f && studio::ease_at ( studio::motion_ease::OUT, 1.0f ) == 1.0f && studio::ease_at ( studio::motion_ease::IN_OUT, 0.5f ) == 0.5f && studio::ease_at ( studio::motion_ease::IN_OUT, 1.0f ) == 1.0f;

	studio::motion_shared = kept;

	return skipped && shortened && bounded && eased;
}

bool proof::theme_tones_keep_contrast ( ) {
	bool kept = studio::theme_now.dark;
	bool good = true;

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		studio::theme_set ( pass == 0 );

		draw::color ink = studio::ink ( studio::tone::INK );
		draw::color panel = studio::ink ( studio::tone::PANEL );
		draw::color soft = studio::ink ( studio::tone::INK_SOFT );
		float ink_light = ink.r * 0.2126f + ink.g * 0.7152f + ink.b * 0.0722f;
		float panel_light = panel.r * 0.2126f + panel.g * 0.7152f + panel.b * 0.0722f;
		float soft_light = soft.r * 0.2126f + soft.g * 0.7152f + soft.b * 0.0722f;

		if ( base::absolute ( ink_light - panel_light ) < 0.6f || base::absolute ( soft_light - panel_light ) < 0.25f )
			good = false;

		if ( studio::ink ( studio::tone::LINE, 0.5f ).a != 0.5f )
			good = false;
	}

	studio::theme_set ( kept );

	return good;
}

bool proof::spacing_audit_finds_nothing ( ) {
	base::writer report;

	return studio::audit_all ( report ) == 0;
}

bool proof::round_shapes_cover_whole_pixels ( ) {
	draw::surface page;

	draw::surface_size ( page, 64, 64 );
	draw::clear ( page, draw::from_hex ( 0x000000 ) );
	draw::fill_round ( page, draw::rect { 8.0f, 8.0f, 48.0f, 48.0f }, 6.0f, draw::from_hex ( 0xFFFFFF ) );

	uint32_t corner = page.pixels [ 8 * 64 + 8 ] & 0xFF;
	uint32_t edge = page.pixels [ 8 * 64 + 32 ] & 0xFF;
	uint32_t middle = page.pixels [ 32 * 64 + 32 ] & 0xFF;
	uint32_t outside = page.pixels [ 7 * 64 + 32 ] & 0xFF;
	uint32_t mirrored = page.pixels [ 55 * 64 + 55 ] & 0xFF;

	return corner < 128 && edge == 255 && middle == 255 && outside == 0 && mirrored == corner;
}