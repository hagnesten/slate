#include "workbench/views/queue_view/queue_view.h"
#include "workbench/views/inspector/inspector.h"
#include "output/preset/preset.h"
#include "media/color/spaces/spaces.h"
#include "comp/project/project.h"
#include "studio/command/command.h"
#include "studio/finder/finder.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/button/button.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "base/math/math.h"

void workbench::queue_row ( const output::job& each, draw::rect row ) {
	draw::surface& target = *studio::stage_now.target;
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( each.id ), studio::stage_id ( "queue_row" ) );
	draw::rect words { row.x + studio::px ( 12.0f ), row.y + studio::px ( 4.0f ), row.w - studio::px ( 24.0f ), studio::px ( 20.0f ) };
	draw::rect lower { words.x, words.y + studio::px ( 20.0f ), words.w, studio::px ( 16.0f ) };
	draw::rect track { words.x, row.y + row.h - studio::px ( 8.0f ), words.w, studio::px ( 4.0f ) };
	float born = studio::stage_arrive ( studio::stage_id ( "born", id ) );
	float share = each.total > 0 ? static_cast < float > ( each.done ) / static_cast < float > ( each.total ) : 0.0f;
	studio::motion_value& filled = studio::stage_motion ( studio::stage_id ( "filled", id ), share );
	base::writer state;
	bool failed = each.state == output::job_state::FAILED;
	bool stopped = each.state == output::job_state::CANCELED || each.state == output::job_state::PAUSED;

	studio::motion_aim ( filled, share, studio::motion_quick );

	if ( each.state == output::job_state::RENDERING )
		state.number ( each.done ).add ( " of " ).number ( each.total );
	else if ( stopped )
		state.add ( each.state == output::job_state::PAUSED ? "Paused" : "Canceled" );
	else
		state.letter ( static_cast < char > ( output::job_state_names [ static_cast < int32_t > ( each.state ) ] [ 0 ] - 32 ) ).add ( output::job_state_names [ static_cast < int32_t > ( each.state ) ] + 1 );

	float state_wide = studio::label_width ( state.get ( ), draw::type_role::NUMBERS );

	studio::label ( draw::rect { words.x, words.y, words.w - state_wide - studio::px ( 12.0f ), words.h }, each.name.get ( ), draw::type_role::STRONG, studio::ink ( studio::tone::INK, born ) );
	studio::label ( words, state.get ( ), draw::type_role::NUMBERS, studio::ink ( failed ? studio::tone::WARN : each.state == output::job_state::DONE ? studio::tone::GOOD : stopped ? studio::tone::INK_FAINT : studio::tone::INK_SOFT, born ), studio::align::RIGHT );
	studio::label ( lower, failed ? each.note.get ( ) : each.path.get ( ), draw::type_role::SMALL, studio::ink ( studio::tone::INK_FAINT, born ) );
	draw::fill_round ( target, track, studio::px ( 2.0f ), studio::ink ( studio::tone::SUNKEN, born ) );
	draw::fill_round ( target, draw::rect { track.x, track.y, base::round ( track.w * base::clamp ( studio::motion_read ( filled ), 0.0f, 1.0f ) ), track.h }, studio::px ( 2.0f ), studio::ink ( failed ? studio::tone::WARN : studio::tone::ACCENT, born ) );
}

bool workbench::queue_setting ( uint64_t id, draw::rect row, const char* name, const char* value ) {
	draw::rect words { row.x + studio::px ( 12.0f ), row.y, row.w - studio::px ( 24.0f ), row.h };
	float wide = base::least ( studio::label_width ( value, draw::type_role::BODY ) + studio::px ( 24.0f ), words.w - studio::px ( 72.0f ) );
	draw::rect box { words.x + words.w - wide, row.y + studio::px ( 2.0f ), wide, row.h - studio::px ( 4.0f ) };

	studio::label ( draw::rect { words.x, words.y, words.w - wide - studio::px ( 8.0f ), words.h }, name, draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );

	return studio::button ( id, box, value, studio::button_kind::PLAIN );
}

int32_t workbench::queue_stepper ( uint64_t id, draw::rect row, const char* name, const char* value ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect words { row.x + studio::px ( 12.0f ), row.y, row.w - studio::px ( 24.0f ), row.h };
	float small = studio::px ( 24.0f );
	float gap = studio::px ( 4.0f );
	draw::rect more { words.x + words.w - small, row.y + studio::px ( 2.0f ), small, row.h - studio::px ( 4.0f ) };
	draw::rect cell { more.x - gap - studio::px ( 48.0f ), more.y, studio::px ( 48.0f ), more.h };
	draw::rect less { cell.x - gap - small, more.y, small, more.h };
	int32_t turn = 0;

	studio::label ( draw::rect { words.x, words.y, less.x - words.x - studio::px ( 8.0f ), words.h }, name, draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
	draw::fill_round ( target, cell, studio::px ( studio::radius_control ), studio::ink ( studio::tone::SUNKEN ) );
	draw::outline_round ( target, cell, studio::px ( studio::radius_control ), 1.0f, studio::ink ( studio::tone::LINE ) );
	studio::label ( cell, value, draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ), studio::align::CENTER );

	if ( studio::button ( studio::stage_id ( "less", id ), less, "-", studio::button_kind::PLAIN ) )
		turn = -1;

	if ( studio::button ( studio::stage_id ( "more", id ), more, "+", studio::button_kind::PLAIN ) )
		turn = 1;

	return turn;
}

void workbench::queue_output ( draw::rect area ) {
	uint64_t id = studio::stage_id ( "queue_output" );
	const output::preset_kind& kind = output::preset_kinds [ output::preset_now.kind ];
	float tall = studio::px ( 28.0f );
	base::json change;
	base::writer quality;
	base::writer scale;
	base::writer folder;
	const char* place = output::preset_now.folder.get ( );
	int32_t from = 0;
	bool changed = false;

	change.kind = base::json_kind::OBJECT;
	quality.number ( output::preset_now.quality );
	scale.number ( output::preset_now.scale ).add ( "%" );

	for ( int32_t i = 0; place [ i ] && place [ i + 1 ]; i++ )
		if ( place [ i ] == '/' || place [ i ] == '\\' )
			from = i + 1;

	for ( int32_t i = from; place [ i ] && i < from + 18; i++ )
		if ( place [ i ] != '/' && place [ i ] != '\\' )
			folder.letter ( place [ i ] );

	inspector_caption ( studio::cut_top ( area, tall ), "Output" );
	studio::stage_mark ( studio::stage_id ( "spot_output" ), area );

	if ( queue_setting ( studio::stage_id ( "format", id ), studio::cut_top ( area, tall ), "Format", kind.title ) ) {
		base::json_put ( change, "format", output::preset_kinds [ ( output::preset_now.kind + 1 ) % output::preset_count ].key );
		changed = true;
	}

	if ( kind.grade [ 0 ] ) {
		draw::rect row = studio::cut_top ( area, tall );

		studio::label ( draw::rect { row.x + studio::px ( 12.0f ), row.y, row.w - studio::px ( 24.0f ), row.h }, "Quality", draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
		studio::label ( draw::rect { row.x + studio::px ( 12.0f ), row.y, row.w - studio::px ( 24.0f ), row.h }, kind.grade, draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );
	} else {
		int32_t turn = queue_stepper ( studio::stage_id ( "quality", id ), studio::cut_top ( area, tall ), "Quality", quality.get ( ) );

		if ( turn != 0 ) {
			base::json_put ( change, "quality", static_cast < double > ( base::clamp ( output::preset_now.quality + turn * 5, 5, 100 ) ) );
			changed = true;
		}
	}

	int32_t shape = output::resolution_index ( output::preset_now.width, output::preset_now.height );
	base::writer custom;

	custom.number ( output::preset_now.width ).add ( " x " ).number ( output::preset_now.height );

	if ( queue_setting ( studio::stage_id ( "resolution", id ), studio::cut_top ( area, tall ), "Resolution", shape >= 0 ? output::resolution_choices [ shape ].title : custom.get ( ) ) ) {
		base::json_put ( change, "resolution", output::resolution_choices [ ( base::most ( shape, 0 ) + 1 ) % output::resolution_count ].key );
		changed = true;
	}

	if ( output::preset_now.width > 0 && queue_setting ( studio::stage_id ( "fit", id ), studio::cut_top ( area, tall ), "Fit", output::preset_now.fit == 0 ? "Letterbox" : output::preset_now.fit == 1 ? "Fill and crop" : "Stretch" ) ) {
		base::json_put ( change, "fit", output::fit_names [ ( output::preset_now.fit + 1 ) % 3 ] );
		changed = true;
	}

	if ( output::preset_now.width <= 0 && queue_setting ( studio::stage_id ( "scale", id ), studio::cut_top ( area, tall ), "Size", scale.get ( ) ) ) {
		base::json_put ( change, "scale", output::preset_now.scale > 50 ? 50.0 : output::preset_now.scale > 25 ? 25.0 : 100.0 );
		changed = true;
	}

	int32_t paced = output::rate_index ( output::preset_now.rate );
	base::writer pace;

	if ( output::preset_now.rate <= 0.0 )
		pace.add ( "Composition" );
	else
		pace.fixed ( output::preset_now.rate, output::preset_now.rate == static_cast < double > ( static_cast < int32_t > ( output::preset_now.rate ) ) ? 0 : 3 ).add ( " fps" );

	if ( queue_setting ( studio::stage_id ( "rate", id ), studio::cut_top ( area, tall ), "Frame rate", pace.get ( ) ) ) {
		base::json_put ( change, "rate", output::rate_choices [ ( base::most ( paced, 0 ) + 1 ) % output::rate_count ] );
		changed = true;
	}

	if ( queue_setting ( studio::stage_id ( "space", id ), studio::cut_top ( area, tall ), "Color", media::spaces [ output::preset_now.space ].title ) ) {
		const char* const outputs [ 5 ] = { "srgb", "rec709", "rec2020", "rec2020_pq", "p3" };
		int32_t next = 0;

		for ( int32_t i = 0; i < 5; i++ )
			if ( media::space_find ( outputs [ i ] ) == output::preset_now.space )
				next = ( i + 1 ) % 5;

		base::json_put ( change, "space", outputs [ next ] );
		changed = true;
	}

	if ( queue_setting ( studio::stage_id ( "folder", id ), studio::cut_top ( area, tall ), "Folder", folder.get ( ) [ 0 ] ? folder.get ( ) : comp::project_now.path.get ( ) [ 0 ] ? "Beside project" : "Choose" ) )
		studio::finder_type ( "render_preset folder=" );

	if ( changed )
		studio::command_run ( "render_preset", change );
}

void workbench::queue_view ( draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	int32_t count = output::queue_now.jobs.count ( );
	base::writer note;
	base::json none;
	uint64_t id = studio::stage_id ( "queue_view" );

	note.number ( count ).add ( count == 1 ? " job" : " jobs" );
	none.kind = base::json_kind::OBJECT;

	draw::rect body = studio::pane ( area, "Render queue", note.get ( ), draw::icon::QUEUE );
	draw::rect foot = studio::cut_bottom ( body, studio::px ( 44.0f ) );
	draw::rect buttons = draw::inset ( foot, studio::px ( 8.0f ) );
	bool busy = false;
	bool held = false;

	for ( const output::job& each : output::queue_now.jobs ) {
		busy = busy || each.state == output::job_state::RENDERING;
		held = held || each.state == output::job_state::PAUSED;
	}

	const char* main = busy ? "Pause" : held ? "Resume" : "Render";
	draw::rect go = studio::cut_right ( buttons, studio::button_width ( main, draw::icon::DELIVER ) );
	draw::rect stop { };

	if ( busy || held ) {
		studio::cut_right ( buttons, studio::px ( 8.0f ) );
		stop = studio::cut_right ( buttons, studio::button_width ( "Cancel", draw::icon::DELIVER ) );
	}
	draw::rect kept = target.clip;
	float tall = studio::px ( 56.0f );
	bool roomy = body.h >= studio::px ( 28.0f * 8.0f + 8.0f + 56.0f );
	draw::rect settings = roomy ? studio::cut_bottom ( body, studio::px ( 28.0f * 8.0f + 8.0f ) ) : draw::rect { };

	studio::cut_right ( buttons, studio::px ( 8.0f ) );

	if ( roomy ) {
		studio::divider_across ( settings.x, settings.y, settings.w );
		queue_output ( settings );
	}

	if ( count == 0 )
		studio::pane_hint ( body, "Nothing queued", "Add a composition to export it" );

	target.clip = draw::overlap ( kept, body );

	for ( int32_t i = 0; i < count; i++ ) {
		draw::rect row { body.x, body.y + tall * static_cast < float > ( i ), body.w, tall };

		queue_row ( output::queue_now.jobs [ i ], row );
		studio::divider_across ( row.x, row.y + row.h - 1.0f, row.w );
	}

	target.clip = kept;
	studio::divider_across ( foot.x, foot.y, foot.w );

	studio::stage_mark ( studio::stage_id ( "spot_queue_add" ), buttons );

	if ( studio::button ( studio::stage_id ( "add", id ), buttons, "Add to queue", studio::button_kind::PLAIN, draw::icon::PLUS ) ) {
		if ( !comp::project_comp ( comp::project_now.active ) )
			studio::finder_type ( "render_add path=" );
		else if ( !output::preset_now.folder.get ( ) [ 0 ] && !comp::project_now.path.get ( ) [ 0 ] )
			studio::finder_type ( "render_preset folder=" );
		else
			studio::command_run ( "render_add", none );
	}

	if ( ( busy || held ) && studio::button ( studio::stage_id ( "stop", id ), stop, "Cancel", studio::button_kind::PLAIN ) )
		studio::command_run ( "render_cancel", none );

	if ( studio::button ( studio::stage_id ( "go", id ), go, main, studio::button_kind::PRIMARY, draw::icon::DELIVER ) ) {
		if ( !busy )
			base::json_put ( none, "wait", false );

		studio::command_run ( busy ? "render_pause" : held ? "render_resume" : "render_start", none );
	}
}