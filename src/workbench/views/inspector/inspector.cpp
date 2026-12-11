#include "workbench/views/inspector/inspector.h"
#include "workbench/views/timeline/timeline.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/tool/tool.h"
#include "studio/stage/stage.h"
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

void workbench::inspector_property ( comp::composition& in, comp::layer& on, comp::property& which, draw::rect row ) {
	draw::surface& target = *studio::stage_now.target;
	uint64_t id = studio::stage_id ( which.name.get ( ), studio::stage_id ( static_cast < int64_t > ( on.id ), studio::stage_id ( "inspector_property" ) ) );
	draw::rect cells = row;
	draw::rect key = studio::cut_left ( cells, studio::px ( 36.0f ) );
	bool keyed_here = comp::property_key_at ( which, in.time ) >= 0;
	int32_t shown = which.size == 3 && !on.deep ? 2 : which.size;
	float wide = studio::px ( 64.0f );
	float gap = studio::px ( 4.0f );
	float now [ 4 ] = { };
	base::writer title;

	comp::property_at ( which, in.time, now );
	title.letter ( base::upper ( which.name.get ( ) [ 0 ] ) );

	for ( int32_t i = 1; which.name.get ( ) [ i ]; i++ )
		title.letter ( which.name.get ( ) [ i ] == '_' ? ' ' : which.name.get ( ) [ i ] );
	key.x += studio::px ( 4.0f );
	key.w -= studio::px ( 4.0f );

	if ( studio::tool ( studio::stage_id ( "key", id ), key, draw::icon::KEY, studio::ink ( keyed_here ? studio::tone::ACCENT : which.keys.empty ( ) ? studio::tone::INK_FAINT : studio::tone::INK_SOFT ) ) ) {
		base::json args;
		base::json result;
		base::writer error;
		base::writer layer_key;

		layer_key.add ( "id:" ).number ( static_cast < int64_t > ( on.id ) );
		base::json_put ( args, "layer", layer_key.get ( ) );
		base::json_put ( args, "property", which.name.get ( ) );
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

	studio::label ( cells, title.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
}

void workbench::inspector_fact ( draw::rect row, const char* name, const char* value ) {
	draw::rect words { row.x + studio::px ( 40.0f ), row.y, row.w - studio::px ( 52.0f ), row.h };

	studio::label ( words, name, draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
	studio::label ( words, value, draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ), studio::align::RIGHT );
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
	draw::icon_draw ( target, timeline_icon ( on.kind ), head.x + studio::px ( 12.0f ), head.y + studio::px ( 12.0f ), studio::px ( 16.0f ), studio::label_color ( on.label ? on.label : static_cast < int32_t > ( on.kind ) + 5 ) );
	studio::label ( draw::rect { head.x + studio::px ( 40.0f ), head.y, head.w - studio::px ( 52.0f ), head.h }, on.name.get ( ), draw::type_role::STRONG, studio::ink ( studio::tone::INK ) );
	studio::label ( draw::rect { head.x + studio::px ( 40.0f ), head.y, head.w - studio::px ( 52.0f ), head.h }, kind.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );
	studio::divider_across ( head.x, head.y + head.h - 1.0f, head.w );
	inspector_caption ( studio::cut_top ( body, tall ), "Transform" );

	for ( comp::property& each : on.properties ) {
		if ( body.h < tall )
			return;

		inspector_property ( in, on, each, studio::cut_top ( body, tall ) );
	}

	if ( body.h < tall * 4.0f )
		return;

	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );
	inspector_caption ( studio::cut_top ( body, tall ), "Layer" );
	span_in.fixed ( on.in_point, 2 ).add ( " s" );
	span_out.fixed ( on.out_point, 2 ).add ( " s" );
	inspector_fact ( studio::cut_top ( body, tall ), "In", span_in.get ( ) );
	inspector_fact ( studio::cut_top ( body, tall ), "Out", span_out.get ( ) );
	inspector_fact ( studio::cut_top ( body, tall ), "Parent", parent ? parent->name.get ( ) : "None" );
}

void workbench::inspector_view ( draw::rect area ) {
	draw::rect body = studio::pane ( area, "Inspector", nullptr, draw::icon::INSPECTOR );
	draw::rect foot = studio::cut_bottom ( body, studio::px ( 44.0f ) );
	draw::rect ask = draw::inset ( foot, studio::px ( 8.0f ) );
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	comp::layer* chosen = open ? comp::composition_layer ( *open, comp::project_now.selected ) : nullptr;

	if ( chosen )
		inspector_layer ( *open, *chosen, body );
	else
		studio::pane_hint ( body, "Nothing selected", "Select a clip, layer or keyframe" );

	studio::divider_across ( foot.x, foot.y, foot.w );
	studio::button ( studio::stage_id ( "inspector_ask" ), ask, "What can I do here?", studio::button_kind::PLAIN, draw::icon::INFO );
}