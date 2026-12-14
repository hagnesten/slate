#include "workbench/views/marker_view/marker_view.h"
#include "workbench/timecode/timecode.h"
#include "studio/command/command.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/icons/icons.h"
#include "base/json/json.h"
#include "base/math/math.h"

workbench::marker_view_state workbench::marker_view_now;

void workbench::marker_view_run ( const char* action, double time, const char* text ) {
	base::json args;

	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "time", time );

	if ( text )
		base::json_put ( args, "text", text );

	studio::command_run ( action, args );
}

void workbench::marker_view_row ( draw::rect row, int32_t index, const comp::composition& open, const comp::marker& which ) {
	draw::surface& target = *studio::stage_now.target;
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( index ), studio::stage_id ( "marker_rows" ) );
	bool here = base::absolute ( static_cast < float > ( which.time - open.time ) ) < 0.5f / static_cast < float > ( base::most ( open.rate, 1.0 ) );
	float pad = studio::px ( 12.0f );
	float remove_wide = studio::button_width ( "Remove" );
	draw::rect remove { row.x + row.w - pad - remove_wide, row.y + ( row.h - studio::px ( 24.0f ) ) * 0.5f, remove_wide, studio::px ( 24.0f ) };
	base::writer stamp;

	timecode_write ( stamp, static_cast < int64_t > ( which.time * open.rate + 0.5 ), static_cast < int32_t > ( open.rate + 0.5 ) );
	draw::fill ( target, row, studio::ink ( here ? studio::tone::RAISED : studio::tone::HOVER, here ? 1.0f : studio::stage_glow ( id, row ) * 0.6f ) );
	draw::fill ( target, draw::rect { row.x, row.y + studio::px ( 6.0f ), studio::px ( 3.0f ), row.h - studio::px ( 12.0f ) }, studio::ink ( here ? studio::tone::ACCENT : studio::tone::INK_FAINT ) );
	studio::label ( draw::rect { row.x + pad, row.y, studio::px ( 110.0f ), row.h }, stamp.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ) );
	studio::label ( draw::rect { row.x + pad + studio::px ( 118.0f ), row.y, remove.x - row.x - pad - studio::px ( 126.0f ), row.h }, which.words.empty ( ) ? "No note" : which.words.get ( ), draw::type_role::BODY, studio::ink ( which.words.empty ( ) ? studio::tone::INK_FAINT : studio::tone::INK ) );

	studio::stage_mark ( id, draw::rect { row.x, row.y, remove.x - row.x - studio::px ( 4.0f ), row.h } );
	studio::stage_mark ( studio::stage_id ( "remove", id ), remove );

	if ( studio::button ( studio::stage_id ( "remove", id ), remove, "Remove", studio::button_kind::QUIET ) ) {
		marker_view_run ( "marker_remove", which.time, nullptr );

		return;
	}

	if ( studio::stage_pressed ( id, draw::rect { row.x, row.y, remove.x - row.x - studio::px ( 4.0f ), row.h } ) ) {
		base::json args;

		args.kind = base::json_kind::OBJECT;
		base::json_put ( args, "time", which.time );
		studio::command_run ( "comp_time", args );
		studio::field_set ( marker_view_now.note, which.words.empty ( ) ? "" : which.words.get ( ) );
	}
}

void workbench::marker_view ( draw::rect area ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	base::writer count;

	if ( open )
		count.number ( open->markers.count ( ) ).add ( open->markers.count ( ) == 1 ? " marker" : " markers" );

	draw::rect body = studio::pane ( area, "Markers", open ? count.get ( ) : nullptr, draw::icon::TIMELINE );

	if ( !open ) {
		studio::pane_hint ( body, "No composition open", "Open a composition to see and add its markers" );

		return;
	}

	float tall = studio::px ( studio::row_default );
	float gap = studio::px ( studio::gap );
	draw::rect bar = studio::cut_top ( body, tall + gap * 2.0f );
	const char* add_label = "Mark playhead";
	float add_wide = studio::button_width ( add_label, draw::icon::PLUS );
	draw::rect add { bar.x + bar.w - gap - add_wide, bar.y + gap, add_wide, tall };

	draw::rect note { bar.x + gap, bar.y + gap, add.x - bar.x - gap * 2.0f, tall };

	studio::stage_mark ( studio::stage_id ( "marker_note" ), note );
	studio::stage_mark ( studio::stage_id ( "marker_add_button" ), add );
	studio::field ( studio::stage_id ( "marker_note" ), note, marker_view_now.note, "Note for the marker" );

	if ( studio::button ( studio::stage_id ( "marker_add_button" ), add, add_label, studio::button_kind::PLAIN, draw::icon::PLUS ) )
		marker_view_run ( "marker_add", open->time, studio::field_get ( marker_view_now.note ) );

	studio::divider_across ( body.x, body.y, body.w );

	if ( open->markers.empty ( ) ) {
		studio::pane_hint ( body, "No markers", "Type a note and press Mark playhead to put one at the playhead" );

		return;
	}

	float row_tall = studio::px ( 32.0f );
	float whole = row_tall * static_cast < float > ( open->markers.count ( ) );
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;

	if ( studio::stage_over ( body ) && studio::stage_now.mouse.wheel != 0.0f )
		marker_view_now.scroll -= studio::stage_now.mouse.wheel * row_tall;

	marker_view_now.scroll = base::round ( base::clamp ( marker_view_now.scroll, 0.0f, base::most ( whole - body.h, 0.0f ) ) );
	target.clip = draw::overlap ( kept, body );

	draw::rect list { body.x, body.y - marker_view_now.scroll, body.w, whole };
	int32_t count_now = open->markers.count ( );

	for ( int32_t i = 0; i < count_now && i < open->markers.count ( ); i++ ) {
		comp::marker shown = open->markers [ i ];

		marker_view_row ( studio::cut_top ( list, row_tall ), i, *open, shown );
	}

	target.clip = kept;
}