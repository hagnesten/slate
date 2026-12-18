#include "workbench/views/inspector/inspector.h"
#include "studio/widgets/scroller/scroller.h"
#include "workbench/views/timeline/timeline.h"
#include "workbench/views/script_panel_view/script_panel_view.h"
#include "actions/registry/registry.h"
#include "anim/expressions/run/run.h"
#include "anim/expressions/language/language.h"
#include "anim/expressions/faults/faults.h"
#include "studio/widgets/popup/popup.h"
#include "comp/project/project.h"
#include "comp/scene/scene.h"
#include "fx/joins/joins.h"
#include "studio/command/command.h"
#include "studio/finder/finder.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/tool/tool.h"
#include "studio/stage/stage.h"
#include "studio/veil/veil.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

workbench::inspector_state workbench::inspector_now;

void workbench::inspector_caption ( draw::rect row, const char* text ) {
	studio::label ( draw::rect { row.x + studio::px ( 12.0f ), row.y + studio::px ( 4.0f ), row.w - studio::px ( 24.0f ), row.h - studio::px ( 4.0f ) }, text, draw::type_role::CAPTION, studio::ink ( studio::tone::INK_FAINT ) );
}

void workbench::inspector_value ( draw::rect cell, const char* text ) {
	draw::surface& target = *studio::stage_now.target;

	draw::fill_round ( target, cell, studio::px ( studio::radius_control ), studio::ink ( studio::tone::SUNKEN ) );
	draw::outline_round ( target, cell, studio::px ( studio::radius_control ), 1.0f, studio::ink ( studio::tone::LINE ) );
	studio::label ( cell, text, draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ), studio::align::CENTER );
}

void workbench::inspector_property ( comp::composition& in, comp::layer& on, comp::property& which, const char* path, draw::rect row, const char* label ) {
	draw::surface& target = *studio::stage_now.target;
	uint64_t id = studio::stage_id ( path, studio::stage_id ( static_cast < int64_t > ( on.id ), studio::stage_id ( "inspector_property" ) ) );
	draw::rect cells = row;
	draw::rect key = studio::cut_left ( cells, studio::px ( 40.0f ) );
	bool keyed_here = comp::property_key_at ( which, in.time ) >= 0;
	int32_t shown = which.size == 3 && !on.deep ? 2 : which.size;
	float wide = studio::px ( 64.0f );
	float gap = studio::px ( 4.0f );
	float now [ 4 ] = { };
	base::writer title;

	studio::stage_mark ( studio::stage_id ( path, studio::stage_id ( "spot_property" ) ), row );
	anim::property_value ( in, on, which, in.time, now );

	bool broken = !which.expression.empty ( ) && anim::fault_find ( on.id, path ) != nullptr;

	title.add ( which.expression.empty ( ) ? "" : broken ? "! " : "= " );

	if ( label )
		title.add ( label );
	else
		title.letter ( base::upper ( which.name.get ( ) [ 0 ] ) );

	for ( int32_t i = 1; !label && which.name.get ( ) [ i ]; i++ )
		title.letter ( which.name.get ( ) [ i ] == '_' ? ' ' : which.name.get ( ) [ i ] );
	key.x += studio::px ( 4.0f );
	key.w -= studio::px ( 8.0f );

	if ( studio::tool ( studio::stage_id ( "key", id ), key, draw::icon::KEY, studio::ink ( keyed_here ? studio::tone::ACCENT : which.keys.empty ( ) ? studio::tone::INK_FAINT : studio::tone::INK_SOFT ), keyed_here ? "Remove keyframe" : "Add keyframe" ) ) {
		base::json args;
		base::json result;
		base::writer error;
		base::writer layer_key;

		layer_key.add ( "id:" ).number ( static_cast < int64_t > ( on.id ) );
		base::json_put ( args, "layer", layer_key.get ( ) );
		base::json_put ( args, "property", path );
		actions::registry_call ( keyed_here ? "key_remove" : "key_add", args, result, error );

		return;
	}

	studio::cut_right ( cells, studio::px ( 12.0f ) );

	if ( which.size == 4 ) {
		draw::rect cell = studio::cut_right ( cells, wide * 2.0f + gap );
		draw::rect box { cell.x, cell.y + studio::px ( 2.0f ), cell.w, cell.h - studio::px ( 4.0f ) };
		draw::rect chip { box.x + studio::px ( 4.0f ), box.y + studio::px ( 4.0f ), studio::px ( 16.0f ), box.h - studio::px ( 8.0f ) };
		base::writer hex;

		hex.add ( "#" ).hex ( draw::pack ( draw::color { now [ 0 ], now [ 1 ], now [ 2 ], 1.0f } ) & 0xFFFFFFu, 6 );
		inspector_value ( box, "" );
		draw::fill_round ( target, chip, studio::px ( 2.0f ), draw::color { now [ 0 ], now [ 1 ], now [ 2 ], 1.0f } );
		studio::label ( draw::rect { chip.x + chip.w + studio::px ( 8.0f ), box.y, box.w - chip.w - studio::px ( 16.0f ), box.h }, hex.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ) );
		shown = 0;
	}

	for ( int32_t part = shown - 1; part >= 0; part-- ) {
		draw::rect cell = studio::cut_right ( cells, wide );
		draw::rect box { cell.x, cell.y + studio::px ( 2.0f ), cell.w, cell.h - studio::px ( 4.0f ) };
		uint64_t cell_id = studio::stage_id ( part, id );
		base::writer text;
		bool dragging = studio::stage_drag ( cell_id, box );

		studio::cut_right ( cells, gap );

		if ( dragging && inspector_now.drag != cell_id ) {
			inspector_now.drag = cell_id;
			inspector_now.start_x = studio::stage_now.mouse.x;
			inspector_now.start_value = now [ part ];
			inspector_now.marked = false;
		}

		if ( !dragging && inspector_now.drag == cell_id )
			inspector_now.drag = 0;

		float moved = base::round ( studio::stage_now.mouse.x - inspector_now.start_x );

		if ( dragging && ( inspector_now.marked || base::absolute ( moved ) >= 2.0f ) ) {
			base::writer label;

			if ( !inspector_now.marked )
				comp::history_mark ( label.add ( "Change " ).add ( which.name.get ( ) ).get ( ) );

			inspector_now.marked = true;
			now [ part ] = inspector_now.start_value + moved;

			if ( which.name.is ( "opacity" ) )
				now [ part ] = base::clamp ( now [ part ], 0.0f, 100.0f );

			if ( which.keys.empty ( ) )
				comp::property_set ( which, now );
			else
				comp::property_set_key ( which, in.time, now );

			comp::project_stamp++;
		}

		studio::number_text ( text, now [ part ] );
		inspector_value ( box, text.get ( ) );
		draw::fill_round ( target, box, studio::px ( studio::radius_control ), studio::ink ( studio::tone::HOVER, studio::stage_glow ( studio::stage_id ( "glow", cell_id ), box ) * 0.5f ) );
	}

	studio::label ( cells, title.get ( ), draw::type_role::BODY, studio::ink ( which.expression.empty ( ) ? studio::tone::INK_SOFT : broken ? studio::tone::WARN : studio::tone::ACCENT ) );

	if ( studio::stage_pressed ( studio::stage_id ( "title", id ), cells ) ) {
		inspector_now.note = base::text ( );

		if ( inspector_now.editing == id ) {
			inspector_now.editing = 0;
		} else {
			inspector_now.editing = id;
			studio::field_set ( inspector_now.draft, which.expression.get ( ) );
			inspector_now.draft.caret = inspector_now.draft.chars.count ( ) - 1;
			studio::stage_now.focus = studio::stage_id ( "expression", id );
		}
	}
}

uint64_t workbench::inspector_property_id ( const comp::layer& on, const char* path ) {
	return studio::stage_id ( path, studio::stage_id ( static_cast < int64_t > ( on.id ), studio::stage_id ( "inspector_property" ) ) );
}

void workbench::inspector_expression ( comp::layer& on, const char* path, draw::rect& column, float tall ) {
	uint64_t id = inspector_property_id ( on, path );
	uint64_t field_id = studio::stage_id ( "expression", id );

	if ( inspector_now.editing != id )
		return;

	draw::rect row = studio::cut_top ( column, tall );
	draw::rect box { row.x + studio::px ( 40.0f ), row.y + studio::px ( 2.0f ), row.w - studio::px ( 52.0f ), row.h - studio::px ( 4.0f ) };

	inspector_language ( field_id, draw::rect { row.x + studio::px ( 12.0f ), box.y, studio::px ( 24.0f ), box.h } );
	studio::stage_mark ( field_id, box );
	studio::field ( field_id, box, inspector_now.draft, "Expression, such as wiggle(2, 30)", draw::icon::NONE );

	if ( !inspector_now.note.empty ( ) ) {
		draw::rect line = studio::cut_top ( column, tall );

		studio::label ( draw::rect { line.x + studio::px ( 40.0f ), line.y, line.w - studio::px ( 52.0f ), line.h }, inspector_now.note.get ( ), draw::type_role::SMALL, studio::ink ( studio::tone::ACCENT ) );
	}

	if ( studio::stage_now.focus != field_id )
		return;

	if ( studio::stage_key ( host::key::ESCAPE ) ) {
		inspector_now.editing = 0;
		inspector_now.note = base::text ( );

		return;
	}

	if ( !studio::stage_key ( host::key::ENTER ) )
		return;

	base::json args;
	base::json result;
	base::writer error;
	base::writer key;
	const char* source = studio::field_get ( inspector_now.draft );

	key.add ( "id:" ).number ( static_cast < int64_t > ( on.id ) );
	base::json_put ( args, "layer", key.get ( ) );
	base::json_put ( args, "property", path );

	if ( source [ 0 ] )
		base::json_put ( args, "expression", source );

	if ( actions::registry_call ( source [ 0 ] ? "expression_set" : "expression_clear", args, result, error ) ) {
		inspector_now.editing = 0;
		inspector_now.note = base::text ( );
	} else {
		inspector_now.note = base::text ( error.get ( ) );
	}
}

void workbench::inspector_insert ( const char* text ) {
	studio::field_text& draft = inspector_now.draft;

	studio::field_get ( draft );

	int32_t at = base::clamp ( draft.caret, 0, draft.chars.count ( ) - 1 );
	int32_t size = 0;

	for ( ; text && text [ size ]; size++ )
		draft.chars.insert ( at + size, text [ size ] );

	draft.caret = at + size;
}

void workbench::inspector_language_open ( uint64_t field_id, draw::rect anchor ) {
	const char* group = nullptr;

	studio::popup_open ( field_id, anchor );

	for ( int32_t i = 0; i < anim::language_item_count; i++ ) {
		const anim::language_item& each = anim::language_items [ i ];

		if ( !group || !base::equal ( group, each.group ) ) {
			group = each.group;
			studio::popup_group ( group );
		}

		studio::popup_item ( each.insert );
	}
}

void workbench::inspector_language ( uint64_t field_id, draw::rect area ) {
	int32_t picked = -1;
	bool open = studio::popup_now.open && studio::popup_now.owner == field_id;

	inspector_now.language_anchor = area;
	inspector_now.language_field = field_id;

	if ( open ) {
		studio::popup_now.anchor = area;
		draw::fill_round ( *studio::stage_now.target, area, studio::px ( studio::radius_control ), studio::ink ( studio::tone::RAISED ) );
	}

	if ( studio::button ( studio::stage_id ( "language", field_id ), area, "fx", studio::button_kind::QUIET ) && !open )
		inspector_language_open ( field_id, area );

	if ( !studio::popup_take ( field_id, picked ) || picked < 0 || picked >= anim::language_item_count )
		return;

	inspector_insert ( anim::language_items [ picked ].insert );
	studio::stage_now.focus = field_id;
}

void workbench::inspector_fact ( draw::rect row, const char* name, const char* value ) {
	draw::rect words { row.x + studio::px ( 40.0f ), row.y, row.w - studio::px ( 52.0f ), row.h };

	studio::label ( words, name, draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
	studio::label ( words, value, draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ), studio::align::RIGHT );
}

void workbench::inspector_fact_flush ( draw::rect row, const char* name, const char* value ) {
	float pad = studio::px ( 12.0f );

	inspector_fact ( draw::rect { row.x + pad - studio::px ( 40.0f ), row.y, row.w - pad + studio::px ( 40.0f ), row.h }, name, value );
}

void workbench::inspector_layer ( comp::composition& in, comp::layer& on, draw::rect body ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect head = studio::cut_top ( body, studio::px ( 40.0f ) );
	float tall = studio::px ( 28.0f );
	base::writer kind;
	base::writer span_in;
	base::writer span_out;
	const comp::layer* parent = nullptr;

	for ( const comp::layer& each : in.layers )
		if ( each.id == on.parent )
			parent = &each;

	kind.letter ( static_cast < char > ( comp::layer_kind_names [ static_cast < int32_t > ( on.kind ) ] [ 0 ] - 32 ) ).add ( comp::layer_kind_names [ static_cast < int32_t > ( on.kind ) ] + 1 );
	draw::icon_draw ( target, timeline_icon ( on.kind ), head.x + studio::px ( 12.0f ), head.y + studio::px ( 12.0f ), studio::px ( 16.0f ), studio::label_color ( on.label ? on.label : ( static_cast < int32_t > ( on.kind ) + 5 ) % 8 ) );
	studio::label ( draw::rect { head.x + studio::px ( 40.0f ), head.y, head.w - studio::px ( 52.0f ), head.h }, on.name.get ( ), draw::type_role::STRONG, studio::ink ( studio::tone::INK ) );
	studio::label ( draw::rect { head.x + studio::px ( 40.0f ), head.y, head.w - studio::px ( 52.0f ), head.h }, kind.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );
	studio::divider_across ( head.x, head.y + head.h - 1.0f, head.w );

	draw::rect kept = target.clip;
	draw::rect column { body.x, body.y - inspector_now.scroll, body.w, 1.0e6f };
	const comp::layer* matte = nullptr;
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( on.id ), studio::stage_id ( "inspector_layer" ) );

	for ( const comp::layer& each : in.layers )
		if ( each.id == on.matte )
			matte = &each;

	target.clip = draw::overlap ( kept, body );
	bool heard = on.kind == comp::layer_kind::AUDIO;

	inspector_caption ( studio::cut_top ( column, tall ), heard ? "Audio" : "Transform" );

	for ( comp::property& each : on.properties ) {
		if ( heard && !each.name.is ( "volume" ) && !each.name.is ( "pan" ) )
			continue;

		if ( !comp::layer_shows ( on, each.name.get ( ) ) )
			continue;

		inspector_property ( in, on, each, each.name.get ( ), studio::cut_top ( column, tall ) );
		inspector_expression ( on, each.name.get ( ), column, tall );
	}

	if ( heard ) {
		studio::cut_top ( column, studio::px ( 8.0f ) );
		studio::divider_across ( column.x, column.y, column.w );
		inspector_caption ( studio::cut_top ( column, tall ), "Speech" );
		inspector_choice ( studio::stage_id ( "speech_captions", id ), studio::cut_top ( column, tall ), "Word-timed captions", "Transcribe", "caption_transcribe " );
		inspector_choice ( studio::stage_id ( "speech_text", id ), studio::cut_top ( column, tall ), "Transcript with word times", "Transcribe", "speech_transcribe " );
		inspector_choice ( studio::stage_id ( "speech_quiet", id ), studio::cut_top ( column, tall ), "Quiet stretches", "Remove", "silence_remove " );
		inspector_choice ( studio::stage_id ( "speech_beats", id ), studio::cut_top ( column, tall ), "Beats", "Mark", "beat_markers " );
	}

	for ( int32_t i = 0; i < on.masks.count ( ); i++ ) {
		base::writer title;

		title.add ( on.masks [ i ].name.get ( ) ).add ( "   " ).add ( on.masks [ i ].mode.get ( ) ).add ( on.masks [ i ].inverted ? ", inverted" : "" );
		studio::cut_top ( column, studio::px ( 8.0f ) );
		studio::divider_across ( column.x, column.y, column.w );
		inspector_caption ( studio::cut_top ( column, tall ), title.get ( ) );

		int32_t mode_at = 0;
		const char* flips [ 2 ] = { "no", "yes" };
		base::writer number;

		for ( int32_t m = 0; m < comp::mask_mode_count; m++ )
			if ( on.masks [ i ].mode.is ( comp::mask_modes [ m ] ) )
				mode_at = m;

		number.number ( i + 1 );

		int32_t mode_picked = inspector_pick ( studio::stage_id ( i, studio::stage_id ( "mask_mode", id ) ), column, tall, "Mode", comp::mask_modes [ mode_at ], comp::mask_modes, comp::mask_mode_count, mode_at );
		int32_t flip_picked = inspector_pick ( studio::stage_id ( i, studio::stage_id ( "mask_invert", id ) ), column, tall, "Inverted", flips [ on.masks [ i ].inverted ? 1 : 0 ], flips, 2, on.masks [ i ].inverted ? 1 : 0 );

		if ( mode_picked >= 0 || flip_picked >= 0 ) {
			base::json args;
			base::json result;
			base::writer error;
			base::writer key;

			key.add ( "id:" ).number ( static_cast < int64_t > ( on.id ) );
			base::json_put ( args, "layer", key.get ( ) );
			base::json_put ( args, "mask", number.get ( ) );

			if ( mode_picked >= 0 )
				base::json_put ( args, "mode", comp::mask_modes [ mode_picked ] );

			if ( flip_picked >= 0 )
				base::json_put ( args, "inverted", flip_picked == 1 );

			actions::registry_call ( "mask_set", args, result, error );
			target.clip = kept;

			return;
		}

		for ( comp::property& each : on.masks [ i ].properties ) {
			base::writer path;

			path.add ( "mask" ).number ( i + 1 ).add ( "." ).add ( each.name.get ( ) );
			inspector_property ( in, on, each, path.get ( ), studio::cut_top ( column, tall ) );
			inspector_expression ( on, path.get ( ), column, tall );
		}
	}

	for ( int32_t i = 0; i < on.effects.count ( ); i++ ) {
		const fx::kind* known = fx::catalog_find ( on.effects [ i ].kind.get ( ) );
		draw::rect row;
		draw::rect eye;
		base::json args;
		base::writer number;

		studio::cut_top ( column, studio::px ( 8.0f ) );
		studio::divider_across ( column.x, column.y, column.w );
		row = studio::cut_top ( column, tall );
		eye = studio::cut_right ( row, studio::px ( 40.0f ) );
		inspector_caption ( row, known ? known->title : on.effects [ i ].kind.get ( ) );
		number.number ( i + 1 );

		if ( studio::tool ( studio::stage_id ( i, studio::stage_id ( "fx_eye", id ) ), draw::rect { eye.x, eye.y, studio::px ( 28.0f ), eye.h }, on.effects [ i ].on ? draw::icon::EYE : draw::icon::EYE_OFF, studio::ink ( on.effects [ i ].on ? studio::tone::INK_SOFT : studio::tone::INK_FAINT ), on.effects [ i ].on ? "Turn the effect off" : "Turn the effect on" ) ) {
			base::json_put ( args, "effect", number.get ( ) );
			base::json_put ( args, "on", !on.effects [ i ].on );
			studio::command_run ( "effect_set", args );
			target.clip = kept;

			return;
		}

		if ( on.effects [ i ].kind.is ( "join" ) ) {
			float kind [ 4 ] = { };
			float partner [ 4 ] = { };
			base::writer command;
			base::writer shown;
			const char* name = fx::join_names [ 0 ];

			comp::property_at ( *comp::effect_property ( on.effects [ i ], "kind" ), in.time, kind );
			comp::property_at ( *comp::effect_property ( on.effects [ i ], "partner" ), in.time, partner );
			name = fx::join_names [ base::clamp ( static_cast < int32_t > ( kind [ 0 ] + 0.5f ), 0, fx::join_count - 1 ) ];
			command.add ( "transition_join to=id:" ).number ( static_cast < int64_t > ( on.id ) ).add ( " from=id:" ).number ( static_cast < int64_t > ( partner [ 0 ] + 0.5f ) ).add ( " kind=" );

			for ( int32_t c = 0; name [ c ]; c++ )
				shown.letter ( c == 0 ? base::upper ( name [ c ] ) : name [ c ] == '_' ? ' ' : name [ c ] );

			inspector_choice ( studio::stage_id ( i, studio::stage_id ( "fx_join", id ) ), studio::cut_top ( column, tall ), "Kind", shown.get ( ), command.get ( ) );

			for ( comp::property& each : on.effects [ i ].properties ) {
				base::writer path;

				if ( !each.name.is ( "length" ) && !each.name.is ( "softness" ) )
					continue;

				path.add ( "fx" ).number ( i + 1 ).add ( "." ).add ( each.name.get ( ) );
				inspector_property ( in, on, each, path.get ( ), studio::cut_top ( column, tall ) );
			}

			continue;
		}

		if ( on.effects [ i ].kind.is ( "point_curves" ) ) {
			inspector_choice ( studio::stage_id ( i, studio::stage_id ( "fx_curves", id ) ), studio::cut_top ( column, tall ), "Points", "Edit", "curves_set channel=master points=" );

			continue;
		}

		for ( comp::property& each : on.effects [ i ].properties ) {
			base::writer path;

			path.add ( "fx" ).number ( i + 1 ).add ( "." ).add ( each.name.get ( ) );
			inspector_property ( in, on, each, path.get ( ), studio::cut_top ( column, tall ) );
			inspector_expression ( on, path.get ( ), column, tall );
		}
	}

	if ( on.deep && inspector_scene ( in, on, column, tall, id ) ) {
		target.clip = kept;

		return;
	}

	studio::cut_top ( column, studio::px ( 8.0f ) );
	studio::divider_across ( column.x, column.y, column.w );
	inspector_caption ( studio::cut_top ( column, tall ), "Layer" );
	span_in.fixed ( on.in_point, 2 ).add ( " s" );
	span_out.fixed ( on.out_point, 2 ).add ( " s" );
	inspector_fact ( studio::cut_top ( column, tall ), "In", span_in.get ( ) );
	inspector_fact ( studio::cut_top ( column, tall ), "Out", span_out.get ( ) );
	inspector_fact ( studio::cut_top ( column, tall ), "Parent", parent ? parent->name.get ( ) : "None" );
	const char* mattes [ 32 ];
	int32_t matte_count = 0;
	int32_t matte_at = 0;
	const char* modes [ 4 ] = { "alpha", "alpha_inverted", "luma", "luma_inverted" };
	int32_t mode_at = 0;
	base::json args;
	base::json result;
	base::writer error;
	base::writer key;

	key.add ( "id:" ).number ( static_cast < int64_t > ( on.id ) );
	base::json_put ( args, "layer", key.get ( ) );
	mattes [ matte_count++ ] = "None";

	for ( const comp::layer& each : in.layers ) {
		if ( each.id == on.id || matte_count >= 32 )
			continue;

		if ( each.id == on.matte )
			matte_at = matte_count;

		mattes [ matte_count++ ] = each.name.get ( );
	}

	for ( int32_t i = 0; i < 4; i++ )
		if ( on.matte_mode.is ( modes [ i ] ) )
			mode_at = i;

	int32_t blend_picked = inspector_pick ( studio::stage_id ( "blend", id ), column, tall, "Blend", draw::blend_names [ base::clamp ( on.blend, 0, draw::blend_count - 1 ) ], draw::blend_names, draw::blend_count, on.blend );
	int32_t matte_picked = inspector_pick ( studio::stage_id ( "matte", id ), column, tall, "Matte", matte ? matte->name.get ( ) : "None", mattes, matte_count, matte_at );
	int32_t mode_picked = on.matte ? inspector_pick ( studio::stage_id ( "matte_mode", id ), column, tall, "Matte uses", modes [ mode_at ], modes, 4, mode_at ) : -1;

	if ( blend_picked >= 0 || matte_picked >= 0 || mode_picked >= 0 ) {
		if ( blend_picked >= 0 )
			base::json_put ( args, "blend", draw::blend_names [ blend_picked ] );

		if ( matte_picked >= 0 )
			base::json_put ( args, "matte", matte_picked == 0 ? "" : mattes [ matte_picked ] );

		if ( mode_picked >= 0 )
			base::json_put ( args, "matte_mode", modes [ mode_picked ] );

		actions::registry_call ( "layer_set", args, result, error );
		target.clip = kept;

		return;
	}

	inspector_choice ( studio::stage_id ( "add_mask", id ), studio::cut_top ( column, tall ), "Masks", "Add", "mask_add shape=ellipse " );
	inspector_choice ( studio::stage_id ( "add_fx", id ), studio::cut_top ( column, tall ), "Effects", "Add", "fx_" );
	inspector_choice ( studio::stage_id ( "smooth_keys", id ), studio::cut_top ( column, tall ), "Keyframes", "Smooth", "key_smooth property=" );
	inspector_choice ( studio::stage_id ( "rove_keys", id ), studio::cut_top ( column, tall ), "Roving", "Even the speed", "key_rove property=" );
	inspector_choice ( studio::stage_id ( "join_clips", id ), studio::cut_top ( column, tall ), "Transition in", "Join", "transition_join kind=dissolve from=" );
	inspector_choice ( studio::stage_id ( "sketch_path", id ), studio::cut_top ( column, tall ), "Motion", "Sketch", "motion_sketch points=" );

	const char* const orients [ 2 ] = { "off", "along path" };
	int32_t orient_picked = inspector_pick ( studio::stage_id ( "auto_orient", id ), column, tall, "Auto-orient", orients [ on.oriented ? 1 : 0 ], orients, 2, on.oriented ? 1 : 0 );

	if ( orient_picked >= 0 ) {
		base::json_put ( args, "auto_orient", orient_picked == 1 );
		actions::registry_call ( "layer_set", args, result, error );
		target.clip = kept;

		return;
	}

	inspector_choice ( studio::stage_id ( "solve_camera", id ), studio::cut_top ( column, tall ), "Camera", "Track", "camera_track points=" );
	inspector_choice ( studio::stage_id ( "fill_object", id ), studio::cut_top ( column, tall ), "Remove object", on.fills.empty ( ) ? "Fill area" : "Fill another", "fill_remove box=" );
	inspector_choice ( studio::stage_id ( "roto_cut", id ), studio::cut_top ( column, tall ), "Roto", on.cutout.keep.empty ( ) ? "Brush" : "Refine edge", on.cutout.keep.empty ( ) ? "roto_brush keep=" : "roto_refine feather=" );
	inspector_choice ( studio::stage_id ( "puppet_pins", id ), studio::cut_top ( column, tall ), "Puppet", on.pins.empty ( ) ? "Add pin" : "Move pin", on.pins.empty ( ) ? "puppet_pin at=" : "puppet_move to=" );
	inspector_choice ( studio::stage_id ( "paint_layer", id ), studio::cut_top ( column, tall ), "Paint", on.strokes.empty ( ) ? "Add" : "Add stroke", "paint_stroke tool=brush points=" );
	studio::cut_top ( column, studio::px ( 8.0f ) );

	float total = column.y + inspector_now.scroll - body.y;
	studio::scroll_bar ( studio::stage_id ( "inspector_scroll" ), body, total, inspector_now.scroll, studio::scroll_way::DOWN );
	target.clip = kept;
}

bool workbench::inspector_scene ( comp::composition& in, comp::layer& on, draw::rect& column, float tall, uint64_t id ) {
	const char* const flips [ 2 ] = { "no", "yes" };
	base::json args;
	base::json result;
	base::writer error;
	base::writer key;
	const char* command = nullptr;

	studio::cut_top ( column, studio::px ( 8.0f ) );
	studio::divider_across ( column.x, column.y, column.w );
	inspector_caption ( studio::cut_top ( column, tall ), on.kind == comp::layer_kind::LIGHT ? "Light options" : on.kind == comp::layer_kind::CAMERA ? "Camera options" : "3D material" );
	key.add ( "id:" ).number ( static_cast < int64_t > ( on.id ) );
	base::json_put ( args, "layer", key.get ( ) );

	if ( on.kind == comp::layer_kind::LIGHT ) {
		int32_t kind = base::clamp ( on.light_kind, 0, comp::light_kind_count - 1 );
		int32_t kind_picked = inspector_pick ( studio::stage_id ( "light_kind", id ), column, tall, "Kind", comp::light_kind_names [ kind ], comp::light_kind_names, comp::light_kind_count, kind );
		int32_t shadow_picked = inspector_pick ( studio::stage_id ( "light_shadows", id ), column, tall, "Casts shadows", flips [ on.light_shadows ? 1 : 0 ], flips, 2, on.light_shadows ? 1 : 0 );

		if ( kind_picked >= 0 )
			base::json_put ( args, "kind", comp::light_kind_names [ kind_picked ] );

		if ( shadow_picked >= 0 )
			base::json_put ( args, "shadows", shadow_picked == 1 );

		command = kind_picked >= 0 || shadow_picked >= 0 ? "light_set" : nullptr;
	} else if ( on.kind == comp::layer_kind::CAMERA ) {
		int32_t focus_picked = inspector_pick ( studio::stage_id ( "camera_focus", id ), column, tall, "Depth of field", flips [ on.focus_blur ? 1 : 0 ], flips, 2, on.focus_blur ? 1 : 0 );

		if ( focus_picked >= 0 )
			base::json_put ( args, "on", focus_picked == 1 );

		command = focus_picked >= 0 ? "camera_focus" : nullptr;
	} else {
		int32_t casts = inspector_pick ( studio::stage_id ( "casts_shadows", id ), column, tall, "Casts shadows", flips [ on.casts_shadows ? 1 : 0 ], flips, 2, on.casts_shadows ? 1 : 0 );
		int32_t accepts = inspector_pick ( studio::stage_id ( "accepts_shadows", id ), column, tall, "Accepts shadows", flips [ on.accepts_shadows ? 1 : 0 ], flips, 2, on.accepts_shadows ? 1 : 0 );
		int32_t lights = inspector_pick ( studio::stage_id ( "accepts_lights", id ), column, tall, "Accepts lights", flips [ on.accepts_lights ? 1 : 0 ], flips, 2, on.accepts_lights ? 1 : 0 );

		if ( !comp::layer_property ( on, "extrusion" ) )
			inspector_choice ( studio::stage_id ( "extrude", id ), studio::cut_top ( column, tall ), "Extrusion", "Add", "layer_material extrusion=" );

		if ( casts >= 0 )
			base::json_put ( args, "casts_shadows", casts == 1 );

		if ( accepts >= 0 )
			base::json_put ( args, "accepts_shadows", accepts == 1 );

		if ( lights >= 0 )
			base::json_put ( args, "accepts_lights", lights == 1 );

		command = casts >= 0 || accepts >= 0 || lights >= 0 ? "layer_material" : nullptr;
	}

	if ( !command )
		return false;

	actions::registry_call ( command, args, result, error );

	return true;
}

int32_t workbench::inspector_pick ( uint64_t id, draw::rect& column, float tall, const char* name, const char* value, const char* const* options, int32_t count, int32_t chosen ) {
	draw::rect row = studio::cut_top ( column, tall );
	draw::rect words { row.x + studio::px ( 40.0f ), row.y, row.w - studio::px ( 52.0f ), row.h };
	base::writer face;

	for ( int32_t c = 0; value [ c ]; c++ )
		face.letter ( c == 0 ? base::upper ( value [ c ] ) : value [ c ] == '_' ? ' ' : value [ c ] );

	value = face.get ( );

	float wide = studio::label_width ( value, draw::type_role::BODY ) + studio::px ( 24.0f );
	draw::rect box { words.x + words.w - wide, row.y + studio::px ( 2.0f ), wide, row.h - studio::px ( 4.0f ) };
	int32_t picked = -1;

	studio::label ( draw::rect { words.x, words.y, words.w - wide - studio::px ( 8.0f ), words.h }, name, draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );

	studio::stage_mark ( id, box );

	if ( studio::button ( id, box, value, inspector_now.picking == id ? studio::button_kind::CHOSEN : studio::button_kind::PLAIN ) )
		inspector_now.picking = inspector_now.picking == id ? 0 : id;

	bool open = inspector_now.picking == id;
	float share = studio::stage_fade ( studio::stage_id ( "open", id ), open, studio::motion_normal );

	if ( !open && share <= 0.0f )
		return -1;

	int32_t across = 3;
	float gap = studio::px ( 4.0f );
	float longest = 0.0f;

	for ( int32_t i = 0; i < count; i++ )
		longest = base::most ( longest, studio::label_width ( options [ i ], draw::type_role::BODY ) + studio::px ( 12.0f ) );

	while ( across > 1 && longest > base::floor ( ( words.w - gap * static_cast < float > ( across - 1 ) ) / static_cast < float > ( across ) ) )
		across--;

	float cell_wide = base::floor ( ( words.w - gap * static_cast < float > ( across - 1 ) ) / static_cast < float > ( across ) );
	float cell_tall = tall - studio::px ( 4.0f );
	float whole = ( cell_tall + gap ) * static_cast < float > ( ( count + across - 1 ) / across ) + gap;
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	draw::rect room = studio::cut_top ( column, base::round ( whole * share ) );
	draw::rect grid { room.x, room.y, room.w, whole };

	target.clip = draw::overlap ( kept, room );

	for ( int32_t i = 0; i < count; i += across ) {
		draw::rect line = studio::cut_top ( grid, cell_tall + gap );

		for ( int32_t k = 0; k < across && i + k < count; k++ ) {
			draw::rect cell { words.x + ( cell_wide + gap ) * static_cast < float > ( k ), line.y, cell_wide, cell_tall };

			base::writer shown;

			studio::stage_mark ( studio::stage_id ( i + k, id ), cell );

			for ( int32_t c = 0; options [ i + k ] [ c ]; c++ )
				shown.letter ( c == 0 ? base::upper ( options [ i + k ] [ c ] ) : options [ i + k ] [ c ] == '_' ? ' ' : options [ i + k ] [ c ] );

			if ( studio::button ( studio::stage_id ( i + k, id ), cell, shown.get ( ), i + k == chosen ? studio::button_kind::CHOSEN : studio::button_kind::PLAIN ) )
				picked = i + k;
		}
	}

	target.clip = kept;

	if ( !open )
		return -1;

	if ( picked >= 0 )
		inspector_now.picking = 0;

	return picked;
}

void workbench::inspector_choice ( uint64_t id, draw::rect row, const char* name, const char* value, const char* command ) {
	draw::rect words { row.x + studio::px ( 40.0f ), row.y, row.w - studio::px ( 52.0f ), row.h };
	float wide = studio::label_width ( value, draw::type_role::BODY ) + studio::px ( 24.0f );
	draw::rect box { words.x + words.w - wide, row.y + studio::px ( 2.0f ), wide, row.h - studio::px ( 4.0f ) };

	studio::label ( draw::rect { words.x, words.y, words.w - wide - studio::px ( 8.0f ), words.h }, name, draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );

	if ( studio::button ( id, box, value, studio::button_kind::PLAIN ) )
		studio::finder_type ( command );
}

void workbench::inspector_controls ( comp::composition& in, draw::rect body ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	draw::rect column = body;
	float tall = studio::px ( 32.0f );
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( in.id ), studio::stage_id ( "inspector_controls" ) );

	target.clip = draw::overlap ( kept, body );
	inspector_caption ( studio::cut_top ( column, tall ), "Controls" );

	for ( int32_t i = 0; i < in.controls.count ( ) && column.h >= tall; i++ ) {
		comp::exposed& each = in.controls [ i ];
		comp::layer* on = comp::composition_layer ( in, each.layer );
		comp::property* found = on ? comp::layer_property ( *on, each.property.get ( ) ) : nullptr;
		draw::rect row = studio::cut_top ( column, tall );
		base::writer command;
		base::writer value;

		studio::stage_mark ( studio::stage_id ( i, id ), row );
		command.add ( "comp_control_set label=\"" ).add ( each.label.get ( ) ).add ( "\" value=" );

		if ( found ) {
			inspector_property ( in, *on, *found, each.property.get ( ), row, each.label.get ( ) );

			continue;
		}

		if ( each.property.is ( "text" ) ) {
			for ( int32_t c = 0; on && on->words.get ( ) [ c ] && c < 24; c++ )
				value.letter ( on->words.get ( ) [ c ] == '\n' ? ' ' : on->words.get ( ) [ c ] );
		} else {
			const float* color = each.property.is ( "color" ) && on ? on->color : in.background;

			value.add ( "#" ).hex ( draw::pack ( draw::color { color [ 0 ], color [ 1 ], color [ 2 ], 1.0f } ) & 0xFFFFFFu, 6 );
		}

		inspector_choice ( studio::stage_id ( i, studio::stage_id ( "control", id ) ), row, each.label.get ( ), value.size ( ) == 0 ? "Edit" : value.get ( ), command.get ( ) );
	}

	studio::cut_top ( column, studio::px ( 8.0f ) );
	studio::divider_across ( column.x, column.y, column.w );
	inspector_choice ( studio::stage_id ( "expose", id ), studio::cut_top ( column, tall ), "Add a control", "Expose", "comp_expose property=" );
	target.clip = kept;
}

void workbench::inspector_view ( draw::rect area ) {
	draw::rect body = studio::pane ( area, "Inspector", nullptr, draw::icon::INSPECTOR );
	draw::rect foot = studio::cut_bottom ( body, studio::px ( 44.0f ) );
	draw::rect ask = draw::inset ( foot, studio::px ( 8.0f ) );
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	comp::layer* chosen = open ? comp::composition_layer ( *open, comp::project_now.selected ) : nullptr;

	float seen = studio::veil_enter ( studio::stage_id ( "inspector_enter" ), ( chosen ? chosen->id * 2 + 2 : open ? 1 : 0 ) ^ ( inspector_now.helping ? 0x8000000000000000ull : 0 ), body, studio::motion_quick );

	bool scripted = !inspector_now.helping && script_panel_inspector ( body );

	if ( inspector_now.helping )
		inspector_help ( open, chosen, body );
	else if ( chosen && !scripted )
		inspector_layer ( *open, *chosen, body );
	else if ( open && !open->controls.empty ( ) && !scripted )
		inspector_controls ( *open, body );
	else if ( !scripted )
		studio::pane_hint ( body, "Nothing selected", "Select a clip, layer or keyframe" );

	studio::veil_end ( seen );
	studio::divider_across ( foot.x, foot.y, foot.w );

	if ( studio::button ( studio::stage_id ( "inspector_ask" ), ask, inspector_now.helping ? "Back to properties" : "What can I do here?", studio::button_kind::PLAIN, draw::icon::INFO ) )
		inspector_now.helping = !inspector_now.helping;
}

void workbench::inspector_help ( comp::composition* open, comp::layer* chosen, draw::rect body ) {
	const char* const starting [ 4 ] = { "comp_create", "footage_import", "project_open", "view_finder" };
	const char* const composing [ 10 ] = { "layer_add_solid", "layer_add_shape", "layer_add_text", "layer_add_path", "comp_work_area", "view_finder", "reframe_auto", "layer_add_null", "comp_set", "render_add" };
	const char* const layering [ 10 ] = { "key_add", "mask_add", "effect_add", "layer_set", "layer_duplicate", "view_finder", "layer_move", "layer_remove", "effect_kinds", "render_add" };
	const char* const* names = chosen ? layering : open ? composing : starting;
	int32_t count = chosen || open ? 10 : 4;
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	draw::rect head = studio::cut_top ( body, studio::px ( 40.0f ) );
	float tall = studio::px ( 44.0f );
	float arrived = studio::stage_arrive ( studio::stage_id ( chosen ? "help_layer" : open ? "help_comp" : "help_start" ) );
	base::writer title;
	base::json none;

	none.kind = base::json_kind::OBJECT;

	if ( chosen )
		title.add ( "With " ).add ( chosen->name.get ( ) ).add ( " selected" );
	else
		title.add ( open ? "In this composition" : "To get started" );

	studio::label ( draw::rect { head.x + studio::px ( 12.0f ), head.y, head.w - studio::px ( 24.0f ), head.h }, title.get ( ), draw::type_role::STRONG, studio::ink ( studio::tone::INK, arrived ) );
	studio::divider_across ( head.x, head.y + head.h - 1.0f, head.w );
	target.clip = draw::overlap ( kept, body );

	for ( int32_t i = 0; i < count; i++ ) {
		const actions::action* each = actions::registry_find ( names [ i ] );
		draw::rect row { body.x + studio::px ( 4.0f ), body.y + studio::px ( 4.0f ) + tall * static_cast < float > ( i ), body.w - studio::px ( 8.0f ), tall };
		draw::rect words { row.x + studio::px ( 8.0f ), row.y + studio::px ( 4.0f ), row.w - studio::px ( 16.0f ), studio::px ( 20.0f ) };
		uint64_t id = studio::stage_id ( i, studio::stage_id ( "inspector_help" ) );

		if ( !each || row.y + row.h > body.y + body.h )
			continue;

		float keys_wide = each->keys ? studio::label_width ( each->keys, draw::type_role::BODY ) + studio::px ( 12.0f ) : 0.0f;

		draw::fill_round ( target, row, studio::px ( studio::radius_control ), studio::ink ( studio::tone::HOVER, studio::stage_glow ( id, row ) ) );
		studio::label ( draw::rect { words.x, words.y, words.w - keys_wide, words.h }, each->title, draw::type_role::BODY, studio::ink ( studio::tone::INK, arrived ) );

		if ( each->keys )
			studio::label ( words, each->keys, draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT, arrived ), studio::align::RIGHT );

		studio::label ( draw::rect { words.x, words.y + studio::px ( 18.0f ), words.w, studio::px ( 16.0f ) }, each->about, draw::type_role::SMALL, studio::ink ( studio::tone::INK_FAINT, arrived ) );

		if ( !studio::stage_pressed ( id, row ) )
			continue;

		if ( studio::command_needs_input ( *each ) || each->open )
			studio::finder_ask ( *each );
		else
			studio::command_run ( each->name, none );
	}

	target.clip = kept;
}