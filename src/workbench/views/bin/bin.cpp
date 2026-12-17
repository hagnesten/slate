#include "workbench/views/bin/bin.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "media/color/spaces/spaces.h"
#include "studio/finder/finder.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/tool/tool.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "base/strings/strings.h"
#include "host/file_pick/file_pick.h"
#include "studio/finder_paths/finder_paths.h"
#include "studio/widgets/scroller/scroller.h"
#include "studio/audit/audit.h"
#include "base/math/math.h"

workbench::bin_state workbench::bin_now;

bool workbench::bin_shows ( const char* name ) {
	const char* wanted = studio::field_get ( bin_now.search );

	return !wanted [ 0 ] || base::find_loose ( name, wanted ) >= 0;
}

void workbench::bin_import ( ) {
	if ( !host::pick_available ( ) ) {
		base::writer typed;

		typed.add ( "footage_import path=" );
		studio::finder_path_home ( typed );
		studio::finder_type ( typed.get ( ) );

		return;
	}

	base::json args;
	base::json result;
	base::writer error;

	actions::registry_call ( "footage_browse", args, result, error );
}

int32_t workbench::bin_matches ( ) {
	int32_t found = 0;

	for ( const comp::composition& each : comp::project_now.comps )
		found += bin_shows ( each.name.get ( ) ) ? 1 : 0;

	for ( const comp::footage& each : comp::project_now.media )
		found += bin_shows ( each.name.get ( ) ) ? 1 : 0;

	return found;
}

void workbench::bin_row ( const comp::composition& each, draw::rect row ) {
	draw::surface& target = *studio::stage_now.target;
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( each.id ), studio::stage_id ( "bin_row" ) );
	bool open = comp::project_now.active == each.id;
	draw::rect words { row.x + studio::px ( 40.0f ), row.y, row.w - studio::px ( 52.0f ), row.h };
	base::writer size;

	float picked = studio::stage_fade ( studio::stage_id ( "picked", id ), open );
	float born = studio::stage_arrive ( studio::stage_id ( "born", id ) );

	studio::stage_mark ( id, row );
	draw::fill ( target, row, studio::ink ( studio::tone::HOVER, studio::stage_glow ( id, row ) * 0.6f * ( 1.0f - picked ) ) );
	draw::fill ( target, row, studio::ink ( studio::tone::RAISED, picked ) );
	draw::fill ( target, draw::rect { row.x, row.y, studio::px ( 2.0f ), row.h }, studio::ink ( studio::tone::ACCENT, picked ) );

	size.number ( each.width ).add ( " x " ).number ( each.height );
	draw::icon_draw ( target, draw::icon::COMP, row.x + studio::px ( 12.0f ), row.y + ( row.h - studio::px ( 16.0f ) ) * 0.5f, studio::px ( 16.0f ), studio::ink ( open ? studio::tone::ACCENT : studio::tone::INK_SOFT ) );

	float note = studio::label_width ( size.get ( ), draw::type_role::NUMBERS );

	studio::label ( draw::rect { words.x, words.y, words.w - note - studio::px ( 12.0f ), words.h }, each.name.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK, born ) );
	studio::label ( words, size.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT, born ), studio::align::RIGHT );

	if ( studio::stage_pressed ( id, row ) )
		comp::project_now.active = each.id;
}

void workbench::bin_media_row ( const comp::footage& each, draw::rect row ) {
	draw::surface& target = *studio::stage_now.target;
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( each.id ), studio::stage_id ( "bin_media" ) );
	draw::rect words { row.x + studio::px ( 40.0f ), row.y, row.w - studio::px ( 52.0f ), row.h };
	bool heard = !each.audio.samples.empty ( ) && each.pixels.width < 1;
	float born = studio::stage_arrive ( studio::stage_id ( "born", id ) );
	base::writer size;

	if ( each.missing )
		size.add ( "Missing" );
	else if ( media::lut_ready ( each.look ) )
		size.add ( "LUT " ).number ( each.look.size >= 2 ? each.look.size : each.look.line );
	else if ( heard )
		size.fixed ( media::sound_length ( each.audio ), 2 ).add ( " s" );
	else if ( !each.model.points.empty ( ) )
		size.number ( each.model.points.count ( ) / 9 ).add ( " triangles" );
	else
		size.number ( each.pixels.width ).add ( " x " ).number ( each.pixels.height );

	if ( each.space >= 0 && !heard )
		size.add ( "  " ).add ( media::spaces [ each.space ].title );

	draw::fill ( target, row, studio::ink ( studio::tone::HOVER, studio::stage_glow ( id, row ) * 0.6f ) );
	draw::icon_draw ( target, heard ? draw::icon::AUDIO : draw::icon::VIEWER, row.x + studio::px ( 12.0f ), row.y + ( row.h - studio::px ( 16.0f ) ) * 0.5f, studio::px ( 16.0f ), studio::ink ( studio::tone::INK_SOFT ) );

	float note = studio::label_width ( size.get ( ), draw::type_role::NUMBERS );

	studio::label ( draw::rect { words.x, words.y, words.w - note - studio::px ( 12.0f ), words.h }, each.name.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK, born ) );
	studio::label ( words, size.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT, born ), studio::align::RIGHT );

	if ( heard || each.missing || media::lut_ready ( each.look ) || !studio::stage_pressed ( id, row ) )
		return;

	base::writer command;

	command.add ( "footage_interpret footage=\"" ).add ( each.name.get ( ) ).add ( "\" space=" );
	studio::finder_type ( command.get ( ) );
}

void workbench::bin_view ( draw::rect area ) {
	int32_t comps = comp::project_now.comps.count ( );
	int32_t count = comps + comp::project_now.media.count ( );
	int32_t shown = bin_matches ( );
	base::writer note;

	if ( shown < count )
		note.number ( shown ).add ( " of " );

	note.number ( count ).add ( count == 1 ? " item" : " items" );

	draw::rect body = studio::pane ( area, "Bin", note.get ( ), draw::icon::BIN );
	draw::rect tools = studio::cut_top ( body, studio::px ( 44.0f ) );
	draw::rect foot = studio::cut_bottom ( body, studio::px ( 44.0f ) );
	draw::rect row = draw::inset ( tools, studio::px ( 8.0f ) );
	draw::rect add = studio::cut_right ( row, studio::button_width ( "Import", draw::icon::IMPORT ) );
	uint64_t id = studio::stage_id ( "bin" );
	float tall = studio::px ( 28.0f );

	studio::cut_right ( row, studio::px ( 8.0f ) );
	studio::field ( studio::stage_id ( "search", id ), row, bin_now.search, "Search", draw::icon::SEARCH );

	if ( studio::button ( studio::stage_id ( "import", id ), add, "Import", studio::button_kind::PLAIN, draw::icon::IMPORT ) )
		bin_import ( );
	studio::divider_across ( tools.x, tools.y + tools.h - 1.0f, tools.w );

	if ( count == 0 )
		studio::pane_hint ( body, "No media yet", "Import files or make a composition" );
	else if ( shown == 0 )
		studio::pane_hint ( body, "Nothing matches", "Try fewer letters" );

	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	float content = tall * static_cast < float > ( shown );
	bool spill = content > body.h;
	int32_t placed = 0;

	target.clip = draw::overlap ( kept, draw::rect { body.x, body.y, body.w - ( spill ? studio::px ( studio::scroll_thick ) : 0.0f ), body.h } );

	for ( int32_t i = 0; i < count; i++ ) {
		const char* name = i < comps ? comp::project_now.comps [ i ].name.get ( ) : comp::project_now.media [ i - comps ].name.get ( );

		if ( !bin_shows ( name ) )
			continue;

		draw::rect line { body.x, base::round ( body.y + tall * static_cast < float > ( placed ) - bin_now.scroll ), body.w, tall };

		placed++;

		if ( line.y + line.h <= body.y )
			continue;

		if ( line.y >= body.y + body.h )
			break;

		studio::audit_now.loose = line.y < body.y || line.y + line.h > body.y + body.h;

		if ( i < comps )
			bin_row ( comp::project_now.comps [ i ], line );
		else
			bin_media_row ( comp::project_now.media [ i - comps ], line );

		studio::audit_now.loose = false;
	}

	target.clip = kept;
	studio::scroll_bar ( studio::stage_id ( "bin_scroll" ), body, content, bin_now.scroll, studio::scroll_way::DOWN );
	studio::divider_across ( foot.x, foot.y, foot.w );

	draw::rect buttons = draw::inset ( foot, studio::px ( 8.0f ) );
	const char* working = media::spaces [ comp::project_now.working ].title;
	bool roomy = buttons.w >= studio::button_width ( working, draw::icon::COLOR ) + studio::button_width ( "New composition", draw::icon::PLUS ) + studio::px ( 8.0f );
	draw::rect space = studio::cut_right ( buttons, roomy ? studio::button_width ( working, draw::icon::COLOR ) : buttons.h );
	bool pressed = roomy ? studio::button ( studio::stage_id ( "working", id ), space, working, studio::button_kind::PLAIN, draw::icon::COLOR ) : studio::tool ( studio::stage_id ( "working", id ), space, draw::icon::COLOR, studio::ink ( studio::tone::INK_SOFT ), working );

	studio::cut_right ( buttons, studio::px ( 8.0f ) );

	if ( pressed )
		studio::finder_type ( "color_working space=" );

	if ( studio::button ( studio::stage_id ( "new_comp", id ), buttons, "New composition", studio::button_kind::PLAIN, draw::icon::PLUS ) ) {
		base::json args;
		base::json result;
		base::writer error;

		actions::registry_call ( "comp_create", args, result, error );
	}
}