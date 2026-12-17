#include "studio/finder/finder.h"
#include "studio/finder_paths/finder_paths.h"
#include "studio/command/command.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/pane/pane.h"
#include "studio/stage/stage.h"
#include "studio/veil/veil.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

studio::finder_state studio::finder_now;

void studio::finder_open ( ) {
	finder_now.open = true;
	finder_now.chosen = 0;
	finder_now.first = 0;
	field_set ( finder_now.text, "" );
	stage_now.focus = stage_id ( "finder_field" );
	motion_snap ( stage_motion ( stage_id ( "finder_mark" ), 0.0f ), 0.0f );
}

void studio::finder_close ( ) {
	finder_now.open = false;

	if ( stage_now.focus == stage_id ( "finder_field" ) )
		stage_now.focus = 0;
}

void studio::finder_ask ( const actions::action& which ) {
	base::writer text;

	finder_open ( );
	field_set ( finder_now.text, text.add ( which.name ).add ( " " ).get ( ) );
}

void studio::finder_type ( const char* text ) {
	finder_open ( );
	field_set ( finder_now.text, text );
}

bool studio::finder_has ( const char* text, const char* part ) {
	for ( int32_t at = 0; text [ at ]; at++ ) {
		int32_t i = 0;

		while ( part [ i ] && text [ at + i ] && base::lower ( text [ at + i ] ) == base::lower ( part [ i ] ) )
			i++;

		if ( !part [ i ] )
			return true;
	}

	return !part [ 0 ];
}

const actions::action* studio::finder_typed ( ) {
	const char* text = field_get ( finder_now.text );
	char word [ 64 ] = { };
	int32_t n = 0;

	while ( text [ n ] && text [ n ] != ' ' && n < 63 ) {
		word [ n ] = text [ n ];
		n++;
	}

	return text [ n ] == ' ' ? actions::registry_find ( word ) : nullptr;
}

bool studio::finder_fits ( const actions::action& which, const char* query ) {
	return finder_has ( which.title, query ) || finder_has ( which.name, query ) || finder_has ( which.menu, query );
}

void studio::finder_accept ( const actions::action* chosen ) {
	const actions::action* typed = finder_typed ( );
	base::json none;

	none.kind = base::json_kind::OBJECT;

	if ( typed ) {
		if ( command_line ( field_get ( finder_now.text ) ) )
			finder_close ( );

		return;
	}

	if ( !chosen )
		return;

	if ( command_needs_input ( *chosen ) ) {
		finder_ask ( *chosen );

		return;
	}

	finder_close ( );
	command_run ( chosen->name, none );
}

void studio::finder_mark ( draw::rect rows, float tall, int32_t chosen ) {
	float goal = tall * static_cast < float > ( chosen );
	motion_value& slide = stage_motion ( stage_id ( "finder_mark" ), goal );

	motion_aim ( slide, goal, motion_quick );
	draw::fill_round ( *stage_now.target, draw::rect { rows.x, rows.y + base::round ( motion_read ( slide ) ), rows.w, tall }, px ( radius_control ), ink ( tone::RAISED ) );
}

void studio::finder_draw ( draw::rect window ) {
	if ( !stage_now.target )
		return;

	bool live = finder_now.open;
	motion_value& rise = stage_motion ( stage_id ( "finder_rise" ), 0.0f );

	motion_aim ( rise, live ? 1.0f : 0.0f, live ? motion_normal : motion_quick );

	float seen = motion_read ( rise );

	if ( !live && seen <= 0.0f )
		return;

	pointer real = stage_now.mouse;
	base::list < host::window_key > keys;

	if ( !live ) {
		stage_now.mouse.inside = false;
		stage_now.mouse.pressed = false;
		stage_now.mouse.released = false;
		keys.swap ( stage_now.keys );
	}

	finder_list ( window, seen, live );

	if ( !live ) {
		stage_now.mouse = real;
		keys.swap ( stage_now.keys );
	}
}

void studio::finder_list ( draw::rect window, float fade, bool live ) {
	draw::surface& target = *stage_now.target;
	const actions::action* typed = finder_typed ( );
	const actions::action* shown [ finder_rows ] = { };
	const char* query = field_get ( finder_now.text );
	finder_path_query asked;
	base::list < host::folder_entry > places;
	bool browsing = typed && finder_path_read ( query, asked );
	int32_t total = 0;
	int32_t count = 0;
	float tall = px ( 28.0f );
	float pad = px ( 8.0f );
	float lift = live ? base::round ( ( 1.0f - fade ) * px ( 8.0f ) ) : 0.0f;

	actions::registry_fill ( );

	for ( const actions::action& each : actions::registry_now )
		if ( !typed && finder_fits ( each, query ) )
			total++;

	if ( browsing ) {
		finder_path_list ( asked, places, finder_rows );
		total = places.count ( );
	}

	finder_now.chosen = base::clamp ( finder_now.chosen, 0, base::most ( total - 1, 0 ) );

	if ( stage_key ( host::key::DOWN ) )
		finder_now.chosen = base::least ( finder_now.chosen + 1, base::most ( total - 1, 0 ) );

	if ( stage_key ( host::key::UP ) )
		finder_now.chosen = base::most ( finder_now.chosen - 1, 0 );

	finder_now.first = base::clamp ( finder_now.first, base::most ( finder_now.chosen - finder_rows + 1, 0 ), finder_now.chosen );

	int32_t seen = 0;

	for ( const actions::action& each : actions::registry_now ) {
		if ( typed || !finder_fits ( each, query ) )
			continue;

		if ( seen >= finder_now.first && count < finder_rows )
			shown [ count++ ] = &each;

		seen++;
	}

	int32_t rows = browsing ? base::most ( places.count ( ), 1 ) + 1 : typed ? typed->arg_count + 1 : base::most ( count, 1 );
	float wide = base::least ( px ( 560.0f ), window.w - px ( 32.0f ) );
	draw::rect panel = snap ( draw::rect { window.x + ( window.w - wide ) * 0.5f, window.y + px ( 72.0f ) - lift, wide, px ( 36.0f ) + pad * 3.0f + tall * static_cast < float > ( rows ) } );
	draw::rect inner = draw::inset ( panel, pad );
	draw::rect entry = cut_top ( inner, px ( 36.0f ) );
	bool escaped = stage_key ( host::key::ESCAPE );
	bool entered = stage_key ( host::key::ENTER );
	const actions::action* picked = nullptr;

	draw::fill ( target, window, draw::color { 0.0f, 0.0f, 0.0f, 0.35f * fade } );
	veil_begin ( panel, fade );
	draw::fill_round ( target, panel, px ( radius_panel ), ink ( tone::PANEL ) );
	draw::outline_round ( target, panel, px ( radius_panel ), 1.0f, ink ( tone::LINE ) );

	if ( field ( stage_id ( "finder_field" ), entry, finder_now.text, "Find an action or type a command", draw::icon::SEARCH ) ) {
		finder_now.chosen = 0;
		finder_now.first = 0;
	}

	cut_top ( inner, pad );

	if ( browsing ) {
		draw::rect head = cut_top ( inner, tall );
		int32_t filled = -1;

		label ( draw::rect { head.x + px ( 8.0f ), head.y, head.w - px ( 16.0f ), head.h }, asked.folder.get ( ), draw::type_role::STRONG, ink ( tone::INK ) );
		label ( draw::rect { head.x + px ( 8.0f ), head.y, head.w - px ( 16.0f ), head.h }, "Tab fills in, Enter runs", draw::type_role::BODY, ink ( tone::INK_FAINT ), align::RIGHT );

		if ( places.empty ( ) )
			label ( draw::rect { inner.x + px ( 8.0f ), inner.y, inner.w - px ( 16.0f ), tall }, "No matching files", draw::type_role::BODY, ink ( tone::INK_FAINT ) );

		if ( !places.empty ( ) )
			finder_mark ( inner, tall, finder_now.chosen );

		for ( int32_t i = 0; i < places.count ( ); i++ ) {
			draw::rect row = cut_top ( inner, tall );
			uint64_t id = stage_id ( i, stage_id ( "finder_place" ) );
			bool active = i == finder_now.chosen;

			draw::fill_round ( target, row, px ( radius_control ), ink ( tone::HOVER, active ? 0.0f : stage_glow ( id, row ) ) );
			draw::icon_draw ( target, places [ i ].folder ? draw::icon::BIN : draw::icon::VIEWER, row.x + px ( 8.0f ), row.y + ( row.h - px ( 16.0f ) ) * 0.5f, px ( 16.0f ), ink ( places [ i ].folder ? tone::ACCENT : tone::INK_SOFT ) );
			label ( draw::rect { row.x + px ( 32.0f ), row.y, row.w - px ( 40.0f ), row.h }, places [ i ].name.get ( ), draw::type_role::BODY, ink ( tone::INK ) );

			if ( stage_pressed ( id, row ) )
				filled = i;
		}

		if ( stage_key ( host::key::TAB ) && !places.empty ( ) )
			filled = finder_now.chosen;

		finder_path_query fresh;
		base::writer current;

		current.add ( field_get ( finder_now.text ) );

		if ( filled >= 0 && finder_path_read ( current.get ( ), fresh ) && base::equal ( fresh.folder.get ( ), asked.folder.get ( ) ) ) {
			base::writer written;

			finder_path_complete ( current.get ( ), fresh, places [ filled ], written );
			field_set ( finder_now.text, written.get ( ) );
			finder_now.chosen = 0;
			finder_now.first = 0;
		}
	} else if ( typed ) {
		draw::rect head = cut_top ( inner, tall );

		label ( draw::rect { head.x + px ( 8.0f ), head.y, head.w - px ( 16.0f ), head.h }, typed->title, draw::type_role::STRONG, ink ( tone::INK ) );
		label ( draw::rect { head.x + px ( 8.0f ), head.y, head.w - px ( 16.0f ), head.h }, "Enter to run", draw::type_role::BODY, ink ( tone::INK_FAINT ), align::RIGHT );

		for ( int32_t i = 0; i < typed->arg_count; i++ ) {
			draw::rect row = cut_top ( inner, tall );
			draw::rect words { row.x + px ( 8.0f ), row.y, row.w - px ( 16.0f ), row.h };
			base::writer name;

			name.add ( typed->args [ i ].name ).add ( "=" );

			float name_wide = px ( 96.0f );

			label ( draw::rect { words.x, words.y, name_wide, words.h }, name.get ( ), draw::type_role::NUMBERS, ink ( typed->args [ i ].required ? tone::ACCENT : tone::INK_SOFT ) );
			label ( draw::rect { words.x + name_wide + px ( 8.0f ), words.y, words.w - name_wide - px ( 8.0f ), words.h }, typed->args [ i ].about, draw::type_role::BODY, ink ( tone::INK_FAINT ) );
		}
	} else if ( count == 0 ) {
		label ( draw::rect { inner.x + px ( 8.0f ), inner.y, inner.w - px ( 16.0f ), tall }, "Nothing matches", draw::type_role::BODY, ink ( tone::INK_FAINT ) );
	}

	if ( count > 0 && !typed )
		finder_mark ( inner, tall, finder_now.chosen - finder_now.first );

	for ( int32_t i = 0; i < count && !typed; i++ ) {
		draw::rect row = cut_top ( inner, tall );
		draw::rect words { row.x + px ( 8.0f ), row.y, row.w - px ( 16.0f ), row.h };
		uint64_t id = stage_id ( i, stage_id ( "finder_row" ) );
		bool active = finder_now.first + i == finder_now.chosen;
		float glow = stage_glow ( id, row );
		const char* keys = shown [ i ]->keys ? shown [ i ]->keys : shown [ i ]->menu;
		float keys_wide = label_width ( keys, draw::type_role::BODY );

		draw::fill_round ( target, row, px ( radius_control ), ink ( tone::HOVER, active ? 0.0f : glow ) );
		label ( draw::rect { words.x, words.y, words.w - keys_wide - px ( 12.0f ), words.h }, shown [ i ]->title, draw::type_role::BODY, ink ( tone::INK ) );
		label ( words, keys, draw::type_role::BODY, ink ( tone::INK_FAINT ), align::RIGHT );

		if ( stage_pressed ( id, row ) )
			picked = shown [ i ];
	}

	veil_end ( fade );

	if ( entered && !typed && count > 0 )
		picked = shown [ finder_now.chosen - finder_now.first ];

	if ( picked || ( entered && typed ) )
		finder_accept ( picked );
	else if ( escaped || ( stage_now.mouse.pressed && !stage_over ( panel ) ) )
		finder_close ( );
}