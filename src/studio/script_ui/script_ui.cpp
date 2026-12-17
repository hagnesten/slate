#include "studio/script_ui/script_ui.h"
#include "workbench/views/scripts/scripts.h"
#include "studio/workspaces/workspaces.h"
#include "studio/frame/frame.h"
#include "studio/widgets/label/label.h"
#include "studio/scale/scale.h"
#include "script/js_builtins/js_builtins.h"
#include "script/py_builtins/py_builtins.h"
#include "script/collect/collect.h"
#include "script/jit/jit_run/jit_run.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

studio::script_ui_state studio::script_ui_now;

const char* const studio::script_ui_natives [ 4 ] = { "__ui_measure__", "__ui_wait__", "__ui_dock__", "__ui_this__" };

bool studio::script_ui_native ( script::machine& m, int32_t code, script::value* args, int32_t count, script::value& out ) {
	if ( code == 0 ) {
		base::writer text;

		if ( count > 0 )
			script::js_string ( m, args [ 0 ], text );

		float wide = label_width ( text.size ( ) ? text.get ( ) : "", draw::type_role::BODY );

		out = script::js_number_value ( static_cast < double > ( wide / base::most ( scale_now, 0.25f ) ) );

		return true;
	}

	if ( code == 1 ) {
		if ( m.runs != 1 || script_ui_now.calling > 0 || script::run_keep != script_ui_keep )
			return script::vm_raise ( m, "Error", "a dialog waits for its answer only in the script's own lines, not inside onClick, timers or promises; close it from its buttons instead" );

		m.waiting = true;
		out = script::make_int ( 0 );

		return true;
	}

	if ( code == 2 ) {
		if ( script_ui_now.docking.empty ( ) ) {
			out = script::make_none ( );

			return true;
		}

		out = script::make_text ( *m.memory, script_ui_now.docking.get ( ) );
		script_ui_now.docking = base::text ( );

		return true;
	}

	if ( count > 0 )
		script::map_put ( *m.memory, *m.globals, "this", args [ 0 ] );

	out = script::make_undefined ( );

	return true;
}

bool studio::script_ui_keep ( script::tree& parsed, script::tree& prelude, script::program& code, script::heap& memory, script::machine& m, script::run_report& report, const char* file ) {
	if ( !m.waiting ) {
		int32_t at = script::map_find_text ( *m.globals, "__ui_windows" );
		script::value list;

		if ( at < 0 || !script::py_call_value ( m, m.globals->items [ at ], nullptr, 0, list ) || list.type != script::kind::LIST || list.ref->items.empty ( ) )
			return false;
	}

	int32_t slot = -1;

	for ( int32_t i = 0; i < script_ui_most && slot < 0; i++ )
		if ( !script_ui_now.runs [ i ].used )
			slot = i;

	if ( slot < 0 ) {
		report.output.add ( "too many script windows are open; close one to show more\n" );

		return false;
	}

	script_ui_run& run = script_ui_now.runs [ slot ];

	script::jit_release ( m );
	m.jit = false;
	run.parsed = static_cast < script::tree&& > ( parsed );
	run.prelude = static_cast < script::tree&& > ( prelude );
	run.code = static_cast < script::program&& > ( code );
	run.memory = static_cast < script::heap&& > ( memory );
	run.m = static_cast < script::machine&& > ( m );
	run.m.code = &run.code;
	run.m.memory = &run.memory;
	run.m.output = &run.output;
	run.used = true;
	run.serial = ++script_ui_now.serial;
	run.file = base::text ( file ? file : "" );
	run.waiting = run.m.waiting;
	run.output.clear ( );
	run.error.clear ( );
	run.forwarded = 0;
	run.collect_at = base::most ( script_ui_collect_least, run.memory.bytes * 2 );
	script_ui_reveal ( );

	return true;
}

void studio::script_ui_reveal ( ) {
	workspace_plan& plan = workspace_layouts [ static_cast < int32_t > ( frame_now.active ) ];

	if ( plan.left == view_kind::SCRIPT_PANELS || plan.right == view_kind::SCRIPT_PANELS || plan.bottom == view_kind::SCRIPT_PANELS )
		return;

	workspace_place ( frame_now.active, dock_slot::RIGHT, view_kind::SCRIPT_PANELS );
	plan.right_width = base::clamp ( plan.right_width, 440.0f, 720.0f );
}

void studio::script_ui_start ( ) {
	script::js_ui_now.names = script_ui_natives;
	script::js_ui_now.count = 4;
	script::js_ui_now.call = script_ui_native;
	script::run_keep = script_ui_keep;
}

bool studio::script_ui_global ( script_ui_run& run, const char* name, script::value& out ) {
	int32_t at = run.used && run.m.globals ? script::map_find_text ( *run.m.globals, name ) : -1;

	if ( at < 0 )
		return false;

	out = run.m.globals->items [ at ];

	return true;
}

bool studio::script_ui_call ( int32_t index, const char* name, const script::value* args, int32_t count, script::value& out ) {
	script_ui_run& run = script_ui_now.runs [ index ];
	script::value function;

	out = script::make_undefined ( );

	if ( !script_ui_global ( run, name, function ) )
		return false;

	script::machine& m = run.m;
	int32_t frames = m.frames.count ( );
	int32_t stack = m.stack.count ( );
	int32_t handlers = m.handlers.count ( );
	bool waited = m.waiting;

	m.waiting = false;
	m.step_limit = m.steps + script::default_steps;
	script_ui_now.calling++;

	bool fine = script::py_call_value ( m, function, args, count, out );

	script_ui_now.calling--;

	if ( !fine ) {
		run.error.clear ( );
		run.error.add ( m.error.size ( ) ? m.error.get ( ) : "the script failed" );
		script::vm_close ( m, stack );
		m.frames.resize ( frames );
		m.stack.resize ( stack );
		m.handlers.resize ( handlers );
		m.failed = false;
		m.fatal = false;
		m.error.clear ( );
		m.thrown = script::value ( );
		out = script::make_undefined ( );
	}

	m.waiting = waited;

	return fine;
}

int32_t studio::script_ui_open_count ( int32_t index ) {
	script::value list;

	if ( !script_ui_call ( index, "__ui_windows", nullptr, 0, list ) || list.type != script::kind::LIST )
		return 0;

	return list.ref->items.count ( );
}

bool studio::script_ui_continue ( script_ui_run& run ) {
	script::machine& m = run.m;
	bool fine = true;

	m.runs++;

	while ( !m.frames.empty ( ) ) {
		if ( script::vm_step ( m ) ) {
			if ( m.waiting )
				break;

			continue;
		}

		if ( !m.failed )
			continue;

		if ( !m.handlers.empty ( ) && script::vm_recover ( m ) )
			continue;

		fine = false;

		break;
	}

	m.runs--;

	return fine && !m.failed;
}

void studio::script_ui_drain ( int32_t index ) {
	script_ui_run& run = script_ui_now.runs [ index ];
	script::value drained;

	if ( !run.used || run.waiting || !script_ui_call ( index, "__drain", nullptr, 0, drained ) || drained.type != script::kind::MAP )
		return;

	int32_t at = script::map_find_text ( *drained.ref, "__unhandled" );

	if ( at < 0 || script::js_unhandled ( run.m, drained.ref->items [ at ] ) )
		return;

	run.error.clear ( );
	run.error.add ( run.m.error.size ( ) ? run.m.error.get ( ) : "a promise was rejected" );
	run.m.failed = false;
	run.m.fatal = false;
	run.m.error.clear ( );
}

void studio::script_ui_forward ( script_ui_run& run ) {
	if ( run.output.size ( ) > run.forwarded ) {
		workbench::scripts_now.output.add ( run.output.get ( ) + run.forwarded, run.output.size ( ) - run.forwarded );
		run.forwarded = run.output.size ( );
	}

	if ( run.error.size ( ) ) {
		base::writer& shown = workbench::scripts_now.output;

		shown.add ( shown.size ( ) && shown.get ( ) [ shown.size ( ) - 1 ] != '\n' ? "\n" : "" ).add ( run.error.get ( ) ).add ( "\n" );
		workbench::scripts_now.failed = true;
	}
}

void studio::script_ui_settle ( int32_t index ) {
	script_ui_run& run = script_ui_now.runs [ index ];

	for ( int32_t guard = 0; run.used && run.waiting && guard < 64; guard++ ) {
		script::value answer;

		if ( !script_ui_call ( index, "__ui_settle", nullptr, 0, answer ) || answer.type != script::kind::LIST || answer.ref->items.empty ( ) )
			break;

		script::vm_top ( run.m, 0 ) = answer.ref->items [ 0 ];
		run.m.waiting = false;
		run.waiting = false;
		run.m.step_limit = run.m.steps + script::default_steps;

		if ( !script_ui_continue ( run ) ) {
			run.error.clear ( );
			run.error.add ( run.m.error.size ( ) ? run.m.error.get ( ) : "the script failed" );
			script_ui_forward ( run );
			script_ui_release ( index );

			return;
		}

		run.waiting = run.m.waiting;
		script_ui_drain ( index );
	}

	if ( !run.used )
		return;

	script_ui_forward ( run );
	run.error.clear ( );

	if ( !run.waiting && script_ui_open_count ( index ) == 0 )
		script_ui_release ( index );
}

void studio::script_ui_release ( int32_t index ) {
	script_ui_run& run = script_ui_now.runs [ index ];

	if ( !run.used )
		return;

	script::jit_release ( run.m );
	script::heap_clear ( run.memory );
	script::heap_clear ( run.code.constants );
	run = script_ui_run ( );
}

void studio::script_ui_tidy ( ) {
	base::list < script::value > none;

	for ( script_ui_run& run : script_ui_now.runs ) {
		if ( !run.used || run.memory.bytes < run.collect_at )
			continue;

		script::collect_garbage ( run.m, none );
		run.collect_at = base::most ( script_ui_collect_least, run.memory.bytes * 2 );
	}
}

void studio::script_ui_text ( script_ui_run& run, const script::value& one, base::writer& out ) {
	if ( one.type == script::kind::TEXT && one.ref ) {
		out.add ( one.ref->text.get ( ) ? one.ref->text.get ( ) : "" );

		return;
	}

	script::js_string ( run.m, one, out );
}

void studio::script_ui_windows ( base::list < script_ui_window >& out ) {
	out.clear ( );

	for ( int32_t i = 0; i < script_ui_most; i++ ) {
		script_ui_run& run = script_ui_now.runs [ i ];
		script::value list;
		script::value state;
		script::object* waiting = nullptr;

		if ( !run.used || !script_ui_call ( i, "__ui_windows", nullptr, 0, list ) || list.type != script::kind::LIST )
			continue;

		if ( script_ui_global ( run, "__ui", state ) && state.ref ) {
			int32_t at = script::map_find_text ( *state.ref, "waiting" );

			if ( at >= 0 )
				waiting = state.ref->items [ at ].ref;
		}

		for ( const script::value& each : list.ref->items ) {
			script_ui_window& made = out.emplace ( );
			base::writer title;
			int32_t at = each.ref ? script::map_find_text ( *each.ref, "text" ) : -1;

			if ( at >= 0 )
				script_ui_text ( run, each.ref->items [ at ], title );

			made.run = i;
			made.root = each;
			made.title = base::text ( title.size ( ) ? title.get ( ) : "Script window" );
			made.waiting = run.waiting && waiting && waiting == each.ref;
		}
	}
}

bool studio::script_ui_window_find ( const char* key, script_ui_window& out ) {
	base::list < script_ui_window > all;
	int64_t number = 0;

	script_ui_windows ( all );

	if ( key && key [ 0 ] && base::parse_whole ( key, number ) && number >= 1 && number <= all.count ( ) ) {
		out = all [ static_cast < int32_t > ( number - 1 ) ];

		return true;
	}

	for ( const script_ui_window& each : all ) {
		if ( key && key [ 0 ] && !each.title.is ( key ) )
			continue;

		out = each;

		return true;
	}

	return false;
}

int32_t studio::script_ui_control_find ( const script_ui_window& window, const char* key ) {
	script_ui_run& run = script_ui_now.runs [ window.run ];
	script::value args [ 2 ] = { window.root, script::make_text ( run.memory, key ? key : "" ) };
	script::value found;

	if ( !script_ui_call ( window.run, "__ui_find", args, 2, found ) || !script::numeric ( found ) )
		return -1;

	return static_cast < int32_t > ( script::as_real ( found ) );
}

void studio::script_ui_snapshot ( base::writer& out ) {
	base::json whole;

	comp::project_write ( whole );
	base::json_write ( whole, out );
}

void studio::script_ui_remember ( base::writer& before, const char* label ) {
	base::writer after;

	script_ui_snapshot ( after );

	if ( after.size ( ) == before.size ( ) && base::same ( after.get ( ), before.get ( ), static_cast < size_t > ( before.size ( ) ) ) )
		return;

	comp::history_now.past.push ( base::text ( before.get ( ), before.size ( ) ) );
	comp::history_now.labels.push ( base::text ( label ) );
	comp::history_now.future.clear ( );
	comp::history_now.future_labels.clear ( );
	comp::project_now.changes++;
	comp::project_stamp++;
}

bool studio::script_ui_wrap ( int32_t index, const char* name, const script::value* args, int32_t count, script::value& out ) {
	base::writer before;
	bool outer = comp::history_now.holding == 0;

	if ( outer )
		script_ui_snapshot ( before );

	comp::history_now.holding++;

	bool fine = script_ui_call ( index, name, args, count, out );

	script_ui_drain ( index );
	script_ui_settle ( index );
	comp::history_now.holding--;

	if ( outer )
		script_ui_remember ( before, "Script window" );

	return fine;
}

bool studio::script_ui_event ( const script_ui_window& window, int32_t control, const char* kind, const script::value& data ) {
	script_ui_run& run = script_ui_now.runs [ window.run ];

	if ( !run.used )
		return false;

	script::value args [ 4 ] = { window.root, script::make_int ( control ), script::make_text ( run.memory, kind ), data };
	script::value result;

	return script_ui_wrap ( window.run, "__ui_event", args, 4, result ) && script::truthy ( result );
}

bool studio::script_ui_key ( const script_ui_window& window, const char* key ) {
	script_ui_run& run = script_ui_now.runs [ window.run ];

	if ( !run.used )
		return false;

	script::value args [ 2 ] = { window.root, script::make_text ( run.memory, key ) };
	script::value result;

	return script_ui_wrap ( window.run, "__ui_key", args, 2, result ) && script::truthy ( result );
}

bool studio::script_ui_close ( const script_ui_window& window, const script::value& result ) {
	script::value args [ 2 ] = { window.root, result };
	script::value closed;

	if ( !script_ui_now.runs [ window.run ].used )
		return false;

	return script_ui_wrap ( window.run, "__ui_close", args, 2, closed ) && script::truthy ( closed );
}

bool studio::script_ui_draw_list ( const script_ui_window& window, script::value& out ) {
	return script_ui_call ( window.run, "__ui_draw", &window.root, 1, out ) && out.type == script::kind::LIST;
}

void studio::script_ui_fit ( const script_ui_window& window, float wide, float tall ) {
	script::value args [ 3 ] = { window.root, script::js_number_value ( static_cast < double > ( base::round ( wide ) ) ), script::js_number_value ( static_cast < double > ( base::round ( tall ) ) ) };
	script::value changed;

	script_ui_call ( window.run, "__ui_fit", args, 3, changed );
}

bool studio::script_ui_describe ( base::json& out ) {
	base::json& list = base::json_set ( out, "windows" );

	list.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < script_ui_most; i++ ) {
		script_ui_run& run = script_ui_now.runs [ i ];
		script::value text;
		base::json parsed;

		if ( !run.used || !script_ui_call ( i, "__ui_describe", nullptr, 0, text ) || text.type != script::kind::TEXT )
			continue;

		const char* words = text.ref->text.get ( ) ? text.ref->text.get ( ) : "[]";

		if ( !base::json_parse ( words, base::length ( words ), parsed ) || parsed.kind != base::json_kind::ARRAY )
			continue;

		for ( base::json& each : parsed.items ) {
			base::json_put ( each, "file", run.file.get ( ) ? run.file.get ( ) : "" );
			base::json_add ( list ) = each;
		}
	}

	return true;
}