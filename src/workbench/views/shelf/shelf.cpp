#include "workbench/views/shelf/shelf.h"
#include "studio/widgets/scroller/scroller.h"
#include "workbench/views/inspector/inspector.h"
#include "actions/registry/registry.h"
#include "fx/catalog/catalog.h"
#include "templates/library/library.h"
#include "templates/custom/custom.h"
#include "workbench/views/thumbs/thumbs.h"
#include "studio/finder/finder.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/field/field.h"
#include "workbench/views/info_view/info_view.h"
#include "comp/handles/handles.h"
#include "comp/project/project.h"
#include "studio/command/command.h"
#include "studio/audit/audit.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

workbench::shelf_state workbench::shelf_now;

int32_t workbench::shelf_draw ( uint64_t id, draw::rect body, const base::list < shelf_item >& items, draw::icon mark, float& scroll, bool pictures ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	float head = studio::px ( 28.0f );
	float tall = studio::px ( pictures ? 44.0f : 28.0f );
	float y = body.y - scroll;
	const char* group = "";
	int32_t picked = -1;

	target.clip = draw::overlap ( kept, body );

	for ( int32_t i = 0; i < items.count ( ); i++ ) {
		const shelf_item& each = items [ i ];

		if ( !base::equal ( each.group, group ) ) {
			group = each.group;

			if ( i > 0 ) {
				y += studio::px ( 8.0f );

				if ( y > body.y - head && y < body.y + body.h )
					studio::divider_across ( body.x, y, body.w );
			}

			if ( y >= body.y && y + head <= body.y + body.h )
				inspector_caption ( draw::rect { body.x, y, body.w, head }, group );

			y += head;
		}

		draw::rect row { body.x, y, body.w, tall };
		uint64_t row_id = studio::stage_id ( i, id );

		y += tall;

		if ( row.y + row.h <= body.y || row.y >= body.y + body.h )
			continue;

		draw::fill ( target, row, studio::ink ( studio::tone::HOVER, studio::stage_glow ( row_id, draw::overlap ( row, body ) ) * 0.6f ) );
		float inset = studio::px ( pictures ? 88.0f : 40.0f );

		draw::rect box { row.x + studio::px ( 12.0f ), row.y + studio::px ( 4.0f ), studio::px ( 64.0f ), studio::px ( 36.0f ) };

		if ( pictures && !thumb_draw ( each.name, each.mark, box ) ) {
			if ( thumbs_now.eager ) {
				thumb_make ( each.name, each.group, each.mark );
				thumb_draw ( each.name, each.mark, box );
			} else if ( shelf_now.wanted < 0 ) {
				shelf_now.wanted = i;
			}
		}

		if ( !pictures )
			draw::icon_draw ( target, mark, row.x + studio::px ( 12.0f ), row.y + ( row.h - studio::px ( 16.0f ) ) * 0.5f, studio::px ( 16.0f ), studio::ink ( studio::tone::INK_FAINT ) );

		studio::audit_now.loose = row.y < body.y || row.y + row.h > body.y + body.h;
		studio::label ( draw::rect { row.x + inset, row.y, row.w - inset - studio::px ( 12.0f ), row.h }, each.title, draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
		studio::audit_now.loose = false;

		studio::stage_mark ( row_id, draw::overlap ( row, body ) );

		if ( studio::stage_pressed ( row_id, draw::overlap ( row, body ) ) )
			picked = i;
	}

	float total = y + scroll - body.y + studio::px ( 8.0f );
	studio::scroll_bar ( studio::stage_id ( "scroll", id ), body, total, scroll, studio::scroll_way::DOWN );
	target.clip = kept;

	return picked;
}

bool workbench::shelf_matches ( const shelf_item& item, const char* search ) {
	if ( !search || !search [ 0 ] )
		return true;

	return base::find_loose ( item.title, search ) >= 0 || base::find_loose ( item.name, search ) >= 0 || base::find_loose ( item.group, search ) >= 0;
}

uint64_t workbench::shelf_drop_layer ( ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );

	if ( !open )
		return 0;

	if ( info_now.over ) {
		const comp::layer* picked = comp::handle_pick ( *open, open->time, info_now.x, info_now.y );

		return picked ? picked->id : 0;
	}

	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	uint64_t found = 0;

	target.clip = draw::rect { 0.0f, 0.0f, static_cast < float > ( target.width ), static_cast < float > ( target.height ) };

	for ( const comp::layer& each : open->layers ) {
		draw::rect row;

		if ( !found && studio::stage_find ( studio::stage_id ( static_cast < int64_t > ( each.id ), studio::stage_id ( "spot_layer" ) ), row ) && studio::stage_over ( row ) )
			found = each.id;
	}

	target.clip = kept;

	return found;
}

void workbench::shelf_drop ( const shelf_item& item, uint64_t layer ) {
	base::json args;
	base::writer target;
	base::writer tool;

	args.kind = base::json_kind::OBJECT;

	if ( layer ) {
		target.add ( "id:" ).number ( static_cast < int64_t > ( layer ) );
		base::json_put ( args, "layer", target.get ( ) );
	}

	if ( item.mark == 1 ) {
		base::json_put ( args, "name", item.name );
		studio::command_run ( "preset_apply", args );

		return;
	}

	studio::command_run ( tool.add ( "fx_" ).add ( item.name ).get ( ), args );
}

void workbench::shelf_drag ( uint64_t id, const base::list < shelf_item >& items ) {
	const studio::pointer& mouse = studio::stage_now.mouse;
	int32_t held = -1;

	for ( int32_t i = 0; i < items.count ( ); i++ )
		if ( studio::stage_now.held == studio::stage_id ( i, id ) )
			held = i;

	if ( held < 0 ) {
		shelf_now.drag_row = 0;
		shelf_now.dragging = false;

		return;
	}

	if ( shelf_now.drag_row != studio::stage_now.held ) {
		shelf_now.drag_row = studio::stage_now.held;
		shelf_now.drag_x = mouse.x;
		shelf_now.drag_y = mouse.y;
		shelf_now.dragging = false;
	}

	if ( !shelf_now.dragging && base::absolute ( mouse.x - shelf_now.drag_x ) + base::absolute ( mouse.y - shelf_now.drag_y ) > studio::px ( 6.0f ) )
		shelf_now.dragging = true;

	if ( !shelf_now.dragging )
		return;

	if ( mouse.released ) {
		uint64_t layer = shelf_drop_layer ( );

		shelf_now.dragging = false;
		shelf_now.drag_row = 0;

		if ( layer )
			shelf_drop ( items [ held ], layer );

		return;
	}

	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	const char* title = items [ held ].title;
	float wide = studio::label_width ( title, draw::type_role::BODY ) + studio::px ( 24.0f );
	draw::rect ghost { base::round ( mouse.x + studio::px ( 12.0f ) ), base::round ( mouse.y + studio::px ( 8.0f ) ), wide, studio::px ( 26.0f ) };

	target.clip = draw::rect { 0.0f, 0.0f, static_cast < float > ( target.width ), static_cast < float > ( target.height ) };
	draw::fill_round ( target, ghost, studio::px ( studio::radius_control ), studio::ink ( shelf_drop_layer ( ) ? studio::tone::ACCENT : studio::tone::RAISED ) );
	studio::label ( ghost, title, draw::type_role::BODY, studio::ink ( shelf_drop_layer ( ) ? studio::tone::ACCENT_INK : studio::tone::INK ), studio::align::CENTER );
	target.clip = kept;
}

void workbench::effects_view ( draw::rect area ) {
	base::list < shelf_item > items;
	base::list < shelf_item > every;
	base::writer note;
	const char* search = studio::field_get ( shelf_now.effects_search );

	fx::catalog_fill ( );

	for ( const comp::effect_preset& each : comp::project_now.presets ) {
		shelf_item& made = every.emplace ( );

		made.title = each.name.get ( );
		made.group = "Presets";
		made.name = each.name.get ( );
		made.mark = 1;
	}

	for ( shelf_item& each : every )
		if ( shelf_matches ( each, search ) )
			items.push ( each );

	for ( int32_t i = 0; i < fx::catalog_now.count ( ); i++ ) {
		bool first = true;

		for ( int32_t k = 0; k < i; k++ )
			first = first && !base::equal ( fx::catalog_now [ k ].group, fx::catalog_now [ i ].group );

		for ( int32_t k = i; first && k < fx::catalog_now.count ( ); k++ ) {
			if ( !base::equal ( fx::catalog_now [ k ].group, fx::catalog_now [ i ].group ) )
				continue;

			shelf_item made;

			made.title = fx::catalog_now [ k ].title;
			made.group = fx::catalog_now [ k ].group;
			made.name = fx::catalog_now [ k ].name;

			if ( shelf_matches ( made, search ) )
				items.push ( made );
		}
	}

	note.number ( items.count ( ) );

	const char* title = studio::label_width ( "Effects and presets", draw::type_role::CAPTION ) + studio::label_width ( note.get ( ), draw::type_role::SMALL ) + studio::px ( 96.0f ) < area.w ? "Effects and presets" : "Effects";
	draw::rect body = studio::pane ( area, title, note.get ( ), draw::icon::EFFECTS );
	float tall = studio::px ( studio::row_default );
	float gap = studio::px ( studio::gap );
	draw::rect bar = studio::cut_top ( body, tall + gap * 2.0f );
	draw::rect foot = studio::cut_bottom ( body, studio::px ( 44.0f ) );
	draw::rect field_box { bar.x + gap, bar.y + gap, bar.w - gap * 2.0f, tall };
	uint64_t id = studio::stage_id ( "effects_shelf" );

	studio::stage_mark ( studio::stage_id ( "effects_search" ), field_box );
	studio::field ( studio::stage_id ( "effects_search" ), field_box, shelf_now.effects_search, "Search", draw::icon::SEARCH );
	studio::divider_across ( body.x, body.y, body.w );
	studio::divider_across ( foot.x, foot.y, foot.w );
	studio::stage_mark ( studio::stage_id ( "preset_save_button" ), draw::inset ( foot, studio::px ( 8.0f ) ) );

	if ( studio::button ( studio::stage_id ( "preset_save_button" ), draw::inset ( foot, studio::px ( 8.0f ) ), "Save effects as preset", studio::button_kind::PLAIN, draw::icon::PLUS ) )
		studio::finder_type ( "preset_save name=" );

	if ( items.empty ( ) ) {
		studio::pane_hint ( body, "Nothing found", "No effect or preset matches the search" );

		return;
	}

	int32_t picked = shelf_draw ( id, body, items, draw::icon::EFFECTS, shelf_now.effects_scroll, false );

	shelf_drag ( id, items );

	if ( picked >= 0 )
		shelf_drop ( items [ picked ], 0 );
}

void workbench::templates_view ( draw::rect area ) {
	base::list < shelf_item > every;
	base::list < shelf_item > items;
	base::writer note;
	base::json args;

	for ( int32_t i = 0; i < templates::design_count; i++ ) {
		shelf_item& made = every.emplace ( );

		made.title = templates::designs [ i ].title;
		made.group = templates::designs [ i ].group;
		made.name = templates::designs [ i ].name;
	}

	for ( const templates::custom& each : templates::custom_now.items ) {
		shelf_item& made = every.emplace ( );

		made.title = each.title.get ( );
		made.group = each.group.get ( );
		made.name = each.name.get ( );
		made.mark = base::length ( each.body.get ( ) );
	}

	for ( int32_t i = 0; i < every.count ( ); i++ ) {
		bool first = true;

		for ( int32_t k = 0; k < i; k++ )
			first = first && !base::equal_loose ( every [ k ].group, every [ i ].group );

		for ( int32_t k = i; first && k < every.count ( ); k++ ) {
			if ( !base::equal_loose ( every [ k ].group, every [ i ].group ) )
				continue;

			shelf_item& made = items.emplace ( );

			made = every [ k ];
			made.group = every [ i ].group;
		}
	}

	note.number ( items.count ( ) );

	draw::rect body = studio::pane ( area, "Templates", note.get ( ), draw::icon::TEMPLATES );
	draw::rect foot = studio::cut_bottom ( body, studio::px ( 44.0f ) );

	studio::divider_across ( foot.x, foot.y, foot.w );
	studio::stage_mark ( studio::stage_id ( "spot_template_save" ), foot );

	if ( studio::button ( studio::stage_id ( "template_save" ), draw::inset ( foot, studio::px ( 8.0f ) ), "Save as template", studio::button_kind::PLAIN, draw::icon::PLUS ) )
		studio::finder_type ( comp::project_comp ( comp::project_now.active ) ? "template_save group=Mine title=" : "comp_create name=" );

	shelf_now.wanted = -1;

	int32_t picked = shelf_draw ( studio::stage_id ( "templates_shelf" ), body, items, draw::icon::TEMPLATES, shelf_now.templates_scroll, true );

	if ( shelf_now.wanted >= 0 && picked < 0 )
		thumb_make ( items [ shelf_now.wanted ].name, items [ shelf_now.wanted ].group, items [ shelf_now.wanted ].mark );

	if ( picked < 0 )
		return;

	base::json_put ( args, "name", items [ picked ].name );
	studio::command_run ( "template_apply", args );
}