#include "plugins/plugin_panels/plugin_panels.h"
#include "plugins/plugin_guard/plugin_guard.h"
#include "plugins/plugin_effect/plugin_effect.h"
#include "actions/registry/registry.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

plugins::panel_state plugins::panels_now;

void plugins::panel_calls_fill ( ) {
	if ( panels_now.calls_ready )
		return;

	panels_now.calls.heading = ui_heading;
	panels_now.calls.text = ui_text;
	panels_now.calls.button = ui_button;
	panels_now.calls.toggle = ui_toggle;
	panels_now.calls.slider = ui_slider;
	panels_now.calls.columns = ui_columns;
	panels_now.calls_ready = true;
}

draw::rect plugins::panel_cell ( slate_ui* ui, float tall ) {
	float gap = studio::px ( 6.0f );
	float wide = ( ui->area.w - gap * static_cast < float > ( ui->columns - 1 ) ) / static_cast < float > ( ui->columns );

	if ( ui->column == 0 )
		ui->row = 0.0f;

	draw::rect made { base::round ( ui->area.x + static_cast < float > ( ui->column ) * ( wide + gap ) ), ui->y, base::round ( wide ), tall };

	ui->row = base::most ( ui->row, tall );
	ui->column++;
	ui->index++;

	if ( ui->column >= ui->columns ) {
		ui->column = 0;
		ui->y += ui->row + gap;
	}

	return made;
}

void plugins::ui_heading ( slate_ui* ui, const char* text ) {
	if ( ui->column > 0 ) {
		ui->column = 0;
		ui->y += ui->row + studio::px ( 6.0f );
	}

	int32_t kept = ui->columns;

	ui->columns = 1;

	draw::rect cell = panel_cell ( ui, studio::px ( 28.0f ) );

	ui->columns = kept;

	if ( ui->drawing && text )
		studio::label ( draw::rect { cell.x, cell.y + studio::px ( 6.0f ), cell.w, cell.h - studio::px ( 6.0f ) }, text, draw::type_role::CAPTION, studio::ink ( studio::tone::INK_SOFT ) );
}

void plugins::ui_text ( slate_ui* ui, const char* text ) {
	draw::rect cell = panel_cell ( ui, studio::px ( 22.0f ) );

	if ( ui->drawing && text )
		studio::label ( cell, text, draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
}

int plugins::ui_button ( slate_ui* ui, const char* label ) {
	draw::rect cell = panel_cell ( ui, studio::px ( 28.0f ) );
	const char* shown = label ? label : "";

	if ( ui->pressed ) {
		bool match = base::equal ( ui->pressed, shown );

		ui->hit = ui->hit || match;

		return match ? 1 : 0;
	}

	if ( !ui->drawing )
		return 0;

	return studio::button ( studio::stage_id ( static_cast < int64_t > ( ui->index ), ui->id ), cell, shown ) ? 1 : 0;
}

int plugins::ui_toggle ( slate_ui* ui, const char* label, int on ) {
	draw::rect cell = panel_cell ( ui, studio::px ( 28.0f ) );
	const char* shown = label ? label : "";

	if ( ui->pressed ) {
		bool match = base::equal ( ui->pressed, shown );

		ui->hit = ui->hit || match;

		return match ? !on : on;
	}

	if ( !ui->drawing )
		return on;

	draw::surface& target = *studio::stage_now.target;
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( ui->index ), ui->id );
	float box = studio::px ( 16.0f );
	draw::rect mark { cell.x, cell.y + ( cell.h - box ) * 0.5f, box, box };

	draw::fill ( target, cell, studio::ink ( studio::tone::HOVER, studio::stage_glow ( id, cell ) * 0.6f ) );
	draw::fill_round ( target, mark, studio::px ( 3.0f ), studio::ink ( on ? studio::tone::ACCENT : studio::tone::SUNKEN ) );
	draw::outline_round ( target, mark, studio::px ( 3.0f ), 1.0f, studio::ink ( on ? studio::tone::ACCENT : studio::tone::LINE ) );
	studio::label ( draw::rect { cell.x + box + studio::px ( 8.0f ), cell.y, cell.w - box - studio::px ( 8.0f ), cell.h }, shown, draw::type_role::BODY, studio::ink ( studio::tone::INK ) );

	return studio::stage_pressed ( id, cell ) ? !on : on;
}

float plugins::ui_slider ( slate_ui* ui, const char* label, float value, float least, float most ) {
	draw::rect cell = panel_cell ( ui, studio::px ( 40.0f ) );
	float low = base::least ( least, most );
	float high = base::most ( least, most );
	float kept = base::clamp ( value, low, high );

	if ( !ui->drawing || ui->pressed )
		return kept;

	draw::surface& target = *studio::stage_now.target;
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( ui->index ), ui->id );
	draw::rect track { cell.x, cell.y + studio::px ( 26.0f ), cell.w, studio::px ( 4.0f ) };
	draw::rect grab { cell.x - studio::px ( 2.0f ), cell.y + studio::px ( 18.0f ), cell.w + studio::px ( 4.0f ), studio::px ( 20.0f ) };
	float share = high > low ? ( kept - low ) / ( high - low ) : 0.0f;

	if ( studio::stage_drag ( id, grab ) && high > low ) {
		share = base::clamp ( ( studio::stage_now.mouse.x - track.x ) / base::most ( track.w, 1.0f ), 0.0f, 1.0f );
		kept = low + share * ( high - low );
	}

	base::writer number;

	number.fixed ( kept, base::absolute ( high - low ) >= 100.0f ? 0 : 2 );
	studio::label ( draw::rect { cell.x, cell.y, cell.w, studio::px ( 18.0f ) }, label ? label : "", draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
	studio::label ( draw::rect { cell.x, cell.y, cell.w, studio::px ( 18.0f ) }, number.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ), studio::align::RIGHT );
	draw::fill_round ( target, track, studio::px ( 2.0f ), studio::ink ( studio::tone::SUNKEN ) );
	draw::fill_round ( target, draw::rect { track.x, track.y, base::round ( track.w * share ), track.h }, studio::px ( 2.0f ), studio::ink ( studio::tone::ACCENT ) );
	draw::fill_round ( target, draw::rect { base::round ( track.x + track.w * share - studio::px ( 6.0f ) ), track.y - studio::px ( 4.0f ), studio::px ( 12.0f ), studio::px ( 12.0f ) }, studio::px ( 6.0f ), studio::ink ( studio::tone::INK ) );

	return kept;
}

void plugins::ui_columns ( slate_ui* ui, int count ) {
	if ( ui->column > 0 ) {
		ui->column = 0;
		ui->y += ui->row + studio::px ( 6.0f );
	}

	ui->columns = base::clamp ( count, 1, 6 );
}

void plugins::panel_add_native ( int32_t plugin, int32_t part ) {
	const slate_panel& one = plugins_now.loaded [ plugin ].table->panels [ part ];
	panel_entry* found = nullptr;

	for ( panel_entry& each : panels_now.entries )
		if ( each.plugin == plugin && !each.script && base::equal ( each.name, one.name ) )
			found = &each;

	panel_entry& made = found ? *found : panels_now.entries.emplace ( );

	made.plugin = plugin;
	made.part = part;
	made.name = plugin_keep ( one.name );
	made.title = plugin_keep ( one.title ? one.title : one.name );
	made.about = plugin_keep ( one.about ? one.about : "" );
	made.missing = false;
}

void plugins::panel_add_script ( int32_t plugin, const base::json& entry ) {
	const char* name = base::json_text ( entry, "name", "" );

	if ( !name [ 0 ] )
		return;

	panel_entry* found = nullptr;

	for ( panel_entry& each : panels_now.entries )
		if ( each.plugin == plugin && base::equal ( each.name, name ) )
			found = &each;

	if ( !found ) {
		found = &panels_now.entries.emplace ( );
		found->plugin = plugin;
		found->script = true;
		found->name = plugin_keep ( name );
	}

	found->missing = false;
	found->title = plugin_keep ( base::json_text ( entry, "title", name ) );
	found->about = plugin_keep ( base::json_text ( entry, "about", "" ) );

	const base::json* items = base::json_find ( entry, "items" );

	found->items = items ? *items : base::json ( );
}

void plugins::panel_forget_script ( int32_t plugin ) {
	for ( panel_entry& each : panels_now.entries )
		if ( each.plugin == plugin && each.script )
			each.missing = true;
}

int32_t plugins::panel_count ( int32_t plugin ) {
	int32_t count = 0;

	for ( const panel_entry& each : panels_now.entries )
		if ( each.plugin == plugin && !each.missing )
			count++;

	return count;
}

int32_t plugins::panel_find ( const char* name ) {
	for ( int32_t i = 0; i < panels_now.entries.count ( ); i++ )
		if ( !panels_now.entries [ i ].missing && ( base::equal ( panels_now.entries [ i ].name, name ) || base::equal ( panels_now.entries [ i ].title, name ) ) )
			return i;

	return -1;
}

void plugins::panel_job_call ( void* user ) {
	panel_job* job = static_cast < panel_job* > ( user );

	job->panel->draw ( &plugins_now.host, &panels_now.calls, job->ui );
}

bool plugins::panel_script_item ( slate_ui& ui, const base::json& item, base::writer& answer ) {
	if ( base::json_find ( item, "heading" ) ) {
		ui_heading ( &ui, base::json_text ( item, "heading", "" ) );

		return true;
	}

	if ( base::json_find ( item, "text" ) ) {
		ui_text ( &ui, base::json_text ( item, "text", "" ) );

		return true;
	}

	if ( base::json_find ( item, "columns" ) ) {
		ui_columns ( &ui, static_cast < int > ( base::json_number ( item, "columns", 1.0 ) ) );

		return true;
	}

	if ( !base::json_find ( item, "button" ) )
		return true;

	if ( !ui_button ( &ui, base::json_text ( item, "button", "" ) ) )
		return true;

	const char* action = base::json_text ( item, "action", "" );
	const base::json* given = base::json_find ( item, "arguments" );
	base::json args;
	base::json result;
	base::writer error;

	args.kind = base::json_kind::OBJECT;

	if ( given && given->kind == base::json_kind::OBJECT )
		args = *given;

	if ( !actions::registry_call ( action, args, result, error ) ) {
		answer.add ( error.size ( ) ? error.get ( ) : "the action failed" );

		return false;
	}

	base::json_write ( result, answer );

	return true;
}

bool plugins::panel_run ( int32_t index, slate_ui& ui, base::writer& answer ) {
	if ( index < 0 || index >= panels_now.entries.count ( ) )
		return false;

	panel_entry& entry = panels_now.entries [ index ];

	if ( entry.missing || entry.plugin < 0 || entry.plugin >= plugins_now.loaded.count ( ) || !plugins_now.loaded [ entry.plugin ].enabled ) {
		answer.add ( "the plugin is turned off" );

		return false;
	}

	panel_calls_fill ( );

	if ( entry.script ) {
		bool fine = true;

		for ( int32_t i = 0; entry.items.kind == base::json_kind::ARRAY && i < entry.items.items.count ( ); i++ )
			fine = panel_script_item ( ui, entry.items.items [ i ], answer ) && fine;

		return fine;
	}

	plugin_record& record = plugins_now.loaded [ entry.plugin ];
	panel_job job;
	uint32_t signal = 0;

	job.panel = &record.table->panels [ entry.part ];
	job.ui = &ui;
	plugins_now.pending_crash = 0;

	bool finished = guard_run ( panel_job_call, &job, signal );

	if ( !finished || plugins_now.pending_crash ) {
		plugin_fail ( entry.plugin, "panel", entry.name, finished ? plugins_now.pending_signal : signal );
		plugins_now.pending_crash = 0;
		answer.add ( plugins_now.loaded [ entry.plugin ].problem.get ( ) );

		return false;
	}

	return true;
}