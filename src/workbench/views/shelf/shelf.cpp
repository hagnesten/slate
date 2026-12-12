#include "workbench/views/shelf/shelf.h"
#include "workbench/views/inspector/inspector.h"
#include "actions/registry/registry.h"
#include "fx/catalog/catalog.h"
#include "templates/library/library.h"
#include "templates/custom/custom.h"
#include "workbench/views/thumbs/thumbs.h"
#include "studio/finder/finder.h"
#include "studio/widgets/button/button.h"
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

		if ( studio::stage_pressed ( row_id, draw::overlap ( row, body ) ) )
			picked = i;
	}

	float total = y + scroll - body.y + studio::px ( 8.0f );
	float most = base::most ( total - body.h, 0.0f );

	if ( studio::stage_over ( body ) && studio::stage_now.mouse.wheel != 0.0f )
		scroll -= studio::stage_now.mouse.wheel * studio::px ( 56.0f );

	scroll = base::clamp ( scroll, 0.0f, most );

	if ( most > 0.0f ) {
		float bar_tall = base::most ( body.h * body.h / total, studio::px ( 24.0f ) );
		float bar_y = body.y + ( body.h - bar_tall ) * scroll / most;

		draw::fill_round ( target, draw::rect { body.x + body.w - studio::px ( 6.0f ), bar_y, studio::px ( 4.0f ), bar_tall }, studio::px ( 2.0f ), studio::ink ( studio::tone::INK_FAINT, 0.6f ) );
	}

	target.clip = kept;

	return picked;
}

void workbench::effects_view ( draw::rect area ) {
	base::list < shelf_item > items;
	base::writer note;
	base::writer tool;
	base::json none;

	fx::catalog_fill ( );
	none.kind = base::json_kind::OBJECT;

	for ( int32_t i = 0; i < fx::catalog_now.count ( ); i++ ) {
		bool first = true;

		for ( int32_t k = 0; k < i; k++ )
			first = first && !base::equal ( fx::catalog_now [ k ].group, fx::catalog_now [ i ].group );

		for ( int32_t k = i; first && k < fx::catalog_now.count ( ); k++ ) {
			if ( !base::equal ( fx::catalog_now [ k ].group, fx::catalog_now [ i ].group ) )
				continue;

			shelf_item& made = items.emplace ( );

			made.title = fx::catalog_now [ k ].title;
			made.group = fx::catalog_now [ k ].group;
			made.name = fx::catalog_now [ k ].name;
		}
	}

	note.number ( items.count ( ) );

	draw::rect body = studio::pane ( area, "Effects", note.get ( ), draw::icon::EFFECTS );
	int32_t picked = shelf_draw ( studio::stage_id ( "effects_shelf" ), body, items, draw::icon::EFFECTS, shelf_now.effects_scroll, false );

	if ( picked >= 0 )
		studio::command_run ( tool.add ( "fx_" ).add ( items [ picked ].name ).get ( ), none );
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