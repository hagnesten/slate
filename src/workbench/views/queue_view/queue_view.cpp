#include "workbench/views/queue_view/queue_view.h"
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

	studio::motion_aim ( filled, share, studio::motion_quick );

	if ( each.state == output::job_state::RENDERING )
		state.number ( each.done ).add ( " of " ).number ( each.total );
	else
		state.letter ( static_cast < char > ( output::job_state_names [ static_cast < int32_t > ( each.state ) ] [ 0 ] - 32 ) ).add ( output::job_state_names [ static_cast < int32_t > ( each.state ) ] + 1 );

	float state_wide = studio::label_width ( state.get ( ), draw::type_role::NUMBERS );

	studio::label ( draw::rect { words.x, words.y, words.w - state_wide - studio::px ( 12.0f ), words.h }, each.name.get ( ), draw::type_role::STRONG, studio::ink ( studio::tone::INK, born ) );
	studio::label ( words, state.get ( ), draw::type_role::NUMBERS, studio::ink ( failed ? studio::tone::WARN : each.state == output::job_state::DONE ? studio::tone::GOOD : studio::tone::INK_SOFT, born ), studio::align::RIGHT );
	studio::label ( lower, failed ? each.note.get ( ) : each.path.get ( ), draw::type_role::SMALL, studio::ink ( studio::tone::INK_FAINT, born ) );
	draw::fill_round ( target, track, studio::px ( 2.0f ), studio::ink ( studio::tone::SUNKEN, born ) );
	draw::fill_round ( target, draw::rect { track.x, track.y, base::round ( track.w * base::clamp ( studio::motion_read ( filled ), 0.0f, 1.0f ) ), track.h }, studio::px ( 2.0f ), studio::ink ( failed ? studio::tone::WARN : studio::tone::ACCENT, born ) );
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
	draw::rect go = studio::cut_right ( buttons, studio::button_width ( "Render", draw::icon::DELIVER ) );
	draw::rect kept = target.clip;
	float tall = studio::px ( 56.0f );

	studio::cut_right ( buttons, studio::px ( 8.0f ) );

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

	if ( studio::button ( studio::stage_id ( "add", id ), buttons, "Add to queue", studio::button_kind::PLAIN, draw::icon::PLUS ) )
		studio::finder_type ( "render_add path=" );

	if ( studio::button ( studio::stage_id ( "go", id ), go, "Render", studio::button_kind::PRIMARY, draw::icon::DELIVER ) ) {
		base::json_put ( none, "wait", false );
		studio::command_run ( "render_start", none );
	}
}