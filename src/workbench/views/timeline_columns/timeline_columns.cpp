#include "workbench/views/timeline_columns/timeline_columns.h"
#include "workbench/views/timeline/timeline.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "studio/widgets/tool/tool.h"
#include "studio/tips/tips.h"
#include "studio/widgets/label/label.h"
#include "actions/registry/registry.h"
#include "draw/blend/blend.h"
#include "draw/strokes/strokes.h"
#include "draw/icons/icons.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/json/json.h"
#include "base/math/math.h"

const char* const workbench::timeline_matte_names [ timeline_matte_count ] = { "No matte", "Alpha", "Alpha inv", "Luma", "Luma inv" };

const char* const workbench::timeline_matte_modes [ timeline_matte_count ] = { "", "alpha", "alpha_inverted", "luma", "luma_inverted" };

const char* const workbench::timeline_switch_hints [ timeline_switch_count ] = { "Shy", "Collapse transformations", "Quality", "Effects", "Frame blending", "Motion blur", "Adjustment layer", "3D layer" };

bool workbench::timeline_layer_flag ( const comp::layer& each, const char* key, bool value ) {
	base::json args;
	base::json result;
	base::writer error;
	base::writer name;

	name.add ( "id:" ).number ( static_cast < int64_t > ( each.id ) );
	base::json_put ( args, "layer", name.get ( ) );
	base::json_put ( args, key, value );

	return actions::registry_call ( "layer_set", args, result, error );
}

bool workbench::timeline_layer_text ( const comp::layer& each, const char* key, const char* value ) {
	base::json args;
	base::json result;
	base::writer error;
	base::writer name;

	name.add ( "id:" ).number ( static_cast < int64_t > ( each.id ) );
	base::json_put ( args, "layer", name.get ( ) );
	base::json_put ( args, key, value );

	return actions::registry_call ( "layer_set", args, result, error );
}

bool workbench::timeline_switch_on ( const comp::composition& in, const comp::layer& each, int32_t which ) {
	switch ( which ) {
		case 0:
			return each.shy;
		case 1:
			return each.collapsed;
		case 2:
			return !each.draft;
		case 3:
			return !each.effects_off;
		case 4:
			return each.blended;
		case 5:
			return each.blurred;
		case 6:
			return each.kind == comp::layer_kind::ADJUSTMENT;
		default:
			return each.deep;
	}
}

bool workbench::timeline_switch_allowed ( const comp::layer& each, int32_t which ) {
	switch ( which ) {
		case 1:
			return each.kind == comp::layer_kind::NESTED;
		case 2:
			return each.kind != comp::layer_kind::AUDIO;
		case 3:
			return !each.effects.empty ( );
		case 4:
			return each.kind == comp::layer_kind::FOOTAGE;
		case 5:
			return each.kind != comp::layer_kind::AUDIO;
		case 6:
			return each.kind == comp::layer_kind::SOLID || each.kind == comp::layer_kind::ADJUSTMENT;
		case 7:
			return each.kind != comp::layer_kind::AUDIO && each.kind != comp::layer_kind::CAMERA && each.kind != comp::layer_kind::LIGHT;
		default:
			return true;
	}
}

void workbench::timeline_switch_flip ( const comp::composition& in, const comp::layer& each, int32_t which ) {
	bool now = timeline_switch_on ( in, each, which );

	if ( which == 7 ) {
		base::json args;
		base::json result;
		base::writer error;
		base::writer name;

		name.add ( "id:" ).number ( static_cast < int64_t > ( each.id ) );
		base::json_put ( args, "layer", name.get ( ) );
		base::json_put ( args, "on", !now );
		actions::registry_call ( "layer_3d", args, result, error );

		return;
	}

	const char* keys [ 7 ] = { "shy", "collapse", "quality", "effects", "frame_blend", "motion_blur", "adjustment" };

	if ( which == 2 )
		timeline_layer_text ( each, "quality", now ? "draft" : "best" );
	else
		timeline_layer_flag ( each, keys [ which ], !now );
}

void workbench::timeline_columns_header ( comp::composition& in, draw::rect area ) {
	const draw::icon marks [ timeline_switch_count ] = { draw::icon::SHY, draw::icon::COLLAPSE, draw::icon::QUALITY_BEST, draw::icon::FX, draw::icon::FRAME_BLEND, draw::icon::MOTION_BLUR, draw::icon::ADJUST, draw::icon::CUBE };
	draw::rect cells = area;
	draw::rect parent = studio::cut_right ( cells, studio::px ( timeline_parent_width ) );

	if ( !timeline_now.modes ) {
		for ( int32_t i = 0; i < timeline_switch_count; i++ ) {
			draw::rect cell = studio::cut_left ( cells, studio::px ( timeline_switch_width ) );
			bool master = ( i == 0 && in.hide_shy ) || ( i == 4 && !in.blend_on ) || ( i == 5 && !in.blur_on );

			if ( i == 0 || i == 4 || i == 5 ) {
				if ( studio::tool ( studio::stage_id ( static_cast < int64_t > ( i ), studio::stage_id ( "timeline_master" ) ), cell, marks [ i ], studio::ink ( master ? studio::tone::ACCENT : studio::tone::INK_FAINT ), i == 0 ? "Hide shy layers" : i == 4 ? "Frame blending for the composition" : "Motion blur for the composition" ) ) {
					base::json args;
					base::json result;
					base::writer error;

					base::json_put ( args, i == 0 ? "hide_shy" : i == 4 ? "frame_blend" : "motion_blur", i == 0 ? !in.hide_shy : i == 4 ? !in.blend_on : !in.blur_on );
					actions::registry_call ( "comp_set", args, result, error );

					return;
				}

				continue;
			}

			studio::tip ( studio::stage_id ( static_cast < int64_t > ( i ), studio::stage_id ( "timeline_master" ) ), cell, timeline_switch_hints [ i ] );
			draw::icon_draw ( *studio::stage_now.target, marks [ i ], cell.x + base::floor ( ( cell.w - studio::px ( 14.0f ) ) * 0.5f ), cell.y + base::floor ( ( cell.h - studio::px ( 14.0f ) ) * 0.5f ), studio::px ( 14.0f ), studio::ink ( studio::tone::INK_FAINT ) );
		}
	} else {
		draw::rect blend = studio::cut_left ( cells, studio::px ( timeline_blend_width ) );
		draw::rect keep = studio::cut_left ( cells, studio::px ( timeline_preserve_width ) );

		studio::label ( draw::rect { blend.x + studio::px ( 6.0f ), blend.y, blend.w - studio::px ( 6.0f ), blend.h }, "Mode", draw::type_role::CAPTION, studio::ink ( studio::tone::INK_FAINT ) );
		draw::icon_draw ( *studio::stage_now.target, draw::icon::PRESERVE, keep.x + base::floor ( ( keep.w - studio::px ( 14.0f ) ) * 0.5f ), keep.y + base::floor ( ( keep.h - studio::px ( 14.0f ) ) * 0.5f ), studio::px ( 14.0f ), studio::ink ( studio::tone::INK_FAINT ) );
		studio::label ( draw::rect { cells.x + studio::px ( 6.0f ), cells.y, cells.w - studio::px ( 6.0f ), cells.h }, "Matte", draw::type_role::CAPTION, studio::ink ( studio::tone::INK_FAINT ) );
	}

	studio::label ( draw::rect { parent.x + studio::px ( 8.0f ), parent.y, parent.w - studio::px ( 8.0f ), parent.h }, "Parent", draw::type_role::CAPTION, studio::ink ( studio::tone::INK_FAINT ) );
}

void workbench::timeline_switches ( comp::composition& in, comp::layer& each, draw::rect area ) {
	const draw::icon marks [ timeline_switch_count ] = { draw::icon::SHY, draw::icon::COLLAPSE, draw::icon::QUALITY_BEST, draw::icon::FX, draw::icon::FRAME_BLEND, draw::icon::MOTION_BLUR, draw::icon::ADJUST, draw::icon::CUBE };
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( each.id ), studio::stage_id ( "timeline_switch" ) );
	draw::rect cells = area;

	for ( int32_t i = 0; i < timeline_switch_count; i++ ) {
		draw::rect cell = studio::cut_left ( cells, studio::px ( timeline_switch_width ) );

		if ( !timeline_switch_allowed ( each, i ) )
			continue;

		bool on = timeline_switch_on ( in, each, i );
		draw::icon mark = i == 2 ? ( on ? draw::icon::QUALITY_BEST : draw::icon::QUALITY_DRAFT ) : marks [ i ];
		bool lit = i == 2 ? true : on;

		if ( studio::tool ( studio::stage_id ( static_cast < int64_t > ( i ), id ), cell, mark, studio::ink ( lit ? studio::tone::INK_SOFT : studio::tone::INK_FAINT, lit ? 1.0f : 0.35f ), timeline_switch_hints [ i ] ) ) {
			timeline_switch_flip ( in, each, i );

			return;
		}
	}
}

int32_t workbench::timeline_matte_index ( const comp::composition& in, const comp::layer& each ) {
	if ( !each.matte )
		return 0;

	for ( int32_t i = 1; i < timeline_matte_count; i++ )
		if ( each.matte_mode.is ( timeline_matte_modes [ i ] ) )
			return i;

	return 1;
}

void workbench::timeline_matte_pick ( comp::composition& in, comp::layer& each, int32_t which ) {
	base::json args;
	base::json result;
	base::writer error;
	base::writer name;
	const comp::layer* above = nullptr;

	for ( int32_t i = 1; i < in.layers.count ( ); i++ )
		if ( in.layers [ i ].id == each.id )
			above = &in.layers [ i - 1 ];

	name.add ( "id:" ).number ( static_cast < int64_t > ( each.id ) );
	base::json_put ( args, "layer", name.get ( ) );

	if ( which == 0 || !above ) {
		base::json_put ( args, "matte", "" );
	} else {
		base::writer source;

		source.add ( "id:" ).number ( static_cast < int64_t > ( above->id ) );
		base::json_put ( args, "matte", source.get ( ) );
		base::json_put ( args, "matte_mode", timeline_matte_modes [ which ] );
	}

	actions::registry_call ( "layer_set", args, result, error );
}

void workbench::timeline_modes ( comp::composition& in, comp::layer& each, int32_t index, draw::rect area ) {
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( each.id ), studio::stage_id ( "timeline_mode" ) );
	draw::surface& target = *studio::stage_now.target;
	draw::rect cells = area;
	draw::rect blend = studio::cut_left ( cells, studio::px ( timeline_blend_width ) );
	draw::rect keep = studio::cut_left ( cells, studio::px ( timeline_preserve_width ) );
	draw::rect matte = cells;
	int32_t mode = base::clamp ( each.blend, 0, draw::blend_count - 1 );
	float glow = studio::stage_glow ( studio::stage_id ( "blend", id ), blend );

	draw::fill_round ( target, draw::inset ( blend, studio::px ( 3.0f ) ), studio::px ( studio::radius_control ), studio::ink ( studio::tone::RAISED, 0.5f + 0.5f * glow ) );
	studio::label ( draw::rect { blend.x + studio::px ( 8.0f ), blend.y, blend.w - studio::px ( 12.0f ), blend.h }, draw::blend_names [ mode ], draw::type_role::BODY, studio::ink ( mode == 0 ? studio::tone::INK_FAINT : studio::tone::INK ) );

	if ( studio::stage_pressed ( studio::stage_id ( "blend", id ), blend ) || ( studio::stage_over ( blend ) && studio::stage_now.mouse.wheel != 0.0f ) ) {
		int32_t way = studio::stage_now.mouse.wheel > 0.0f ? -1 : 1;

		timeline_layer_text ( each, "blend", draw::blend_names [ ( mode + way + draw::blend_count ) % draw::blend_count ] );

		return;
	}

	if ( studio::tool ( studio::stage_id ( "preserve", id ), keep, draw::icon::PRESERVE, studio::ink ( each.preserve ? studio::tone::ACCENT : studio::tone::INK_FAINT, each.preserve ? 1.0f : 0.5f ) ) ) {
		timeline_layer_flag ( each, "preserve_transparency", !each.preserve );

		return;
	}

	if ( index == 0 )
		return;

	int32_t chosen = timeline_matte_index ( in, each );
	float lit = studio::stage_glow ( studio::stage_id ( "matte", id ), matte );

	draw::fill_round ( target, draw::inset ( matte, studio::px ( 3.0f ) ), studio::px ( studio::radius_control ), studio::ink ( studio::tone::RAISED, 0.5f + 0.5f * lit ) );
	studio::label ( draw::rect { matte.x + studio::px ( 8.0f ), matte.y, matte.w - studio::px ( 12.0f ), matte.h }, timeline_matte_names [ chosen ], draw::type_role::BODY, studio::ink ( chosen == 0 ? studio::tone::INK_FAINT : studio::tone::INK ) );

	if ( studio::stage_pressed ( studio::stage_id ( "matte", id ), matte ) || ( studio::stage_over ( matte ) && studio::stage_now.mouse.wheel != 0.0f ) ) {
		int32_t way = studio::stage_now.mouse.wheel > 0.0f ? -1 : 1;

		timeline_matte_pick ( in, each, ( chosen + way + timeline_matte_count ) % timeline_matte_count );
	}
}

void workbench::timeline_parent_pick ( comp::composition& in, comp::layer& each, uint64_t parent ) {
	base::writer key;

	if ( parent ) {
		key.add ( "id:" ).number ( static_cast < int64_t > ( parent ) );
		timeline_layer_text ( each, "parent", key.get ( ) );
	} else {
		timeline_layer_text ( each, "parent", "" );
	}
}

void workbench::timeline_parent ( comp::composition& in, comp::layer& each, draw::rect area ) {
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( each.id ), studio::stage_id ( "timeline_parent" ) );
	draw::surface& target = *studio::stage_now.target;
	draw::rect cells = area;
	draw::rect whip = studio::cut_left ( cells, studio::px ( 22.0f ) );
	const comp::layer* parent = each.parent ? comp::composition_layer ( in, each.parent ) : nullptr;
	float glow = studio::stage_glow ( studio::stage_id ( "pick", id ), cells );
	uint64_t whip_id = studio::stage_id ( "whip", id );

	draw::icon_draw ( target, draw::icon::WHIP, whip.x + base::floor ( ( whip.w - studio::px ( 14.0f ) ) * 0.5f ), whip.y + base::floor ( ( whip.h - studio::px ( 14.0f ) ) * 0.5f ), studio::px ( 14.0f ), studio::ink ( studio::stage_now.held == whip_id ? studio::tone::ACCENT : studio::tone::INK_FAINT ) );

	if ( studio::stage_drag ( whip_id, whip ) ) {
		timeline_now.whip_from = each.id;
		draw::line ( target, whip.x + whip.w * 0.5f, whip.y + whip.h * 0.5f, studio::stage_now.mouse.x, studio::stage_now.mouse.y, studio::px ( 1.5f ), studio::ink ( studio::tone::ACCENT ) );
	}

	draw::fill_round ( target, draw::inset ( cells, studio::px ( 3.0f ) ), studio::px ( studio::radius_control ), studio::ink ( studio::tone::RAISED, 0.5f + 0.5f * glow ) );
	studio::label ( draw::rect { cells.x + studio::px ( 8.0f ), cells.y, cells.w - studio::px ( 12.0f ), cells.h }, parent ? parent->name.get ( ) : "None", draw::type_role::BODY, studio::ink ( parent ? studio::tone::INK : studio::tone::INK_FAINT ) );

	if ( studio::stage_pressed ( studio::stage_id ( "pick", id ), cells ) || ( studio::stage_over ( cells ) && studio::stage_now.mouse.wheel != 0.0f ) ) {
		int32_t way = studio::stage_now.mouse.wheel > 0.0f ? -1 : 1;
		int32_t at = 0;
		int32_t count = in.layers.count ( ) + 1;

		for ( int32_t i = 0; i < in.layers.count ( ); i++ )
			if ( parent && in.layers [ i ].id == parent->id )
				at = i + 1;

		for ( int32_t step = 0; step < count; step++ ) {
			at = ( at + way + count ) % count;

			if ( at == 0 || in.layers [ at - 1 ].id != each.id ) {
				timeline_parent_pick ( in, each, at == 0 ? 0 : in.layers [ at - 1 ].id );

				return;
			}
		}
	}
}

void workbench::timeline_whip_finish ( comp::composition& in ) {
	if ( !timeline_now.whip_from || !studio::stage_now.mouse.released )
		return;

	comp::layer* from = comp::composition_layer ( in, timeline_now.whip_from );

	timeline_now.whip_from = 0;

	for ( const timeline_spot& spot : timeline_now.rows_before ) {
		if ( !from || spot.layer == from->id || !draw::inside ( spot.area, studio::stage_now.mouse.x, studio::stage_now.mouse.y ) )
			continue;

		timeline_parent_pick ( in, *from, spot.layer );

		return;
	}
}