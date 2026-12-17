#include "plugins/plugin_tools/plugin_tools.h"
#include "plugins/plugin_guard/plugin_guard.h"
#include "plugins/plugin_effect/plugin_effect.h"
#include "script/runner/runner.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

plugins::tool_state plugins::tools_now;

void plugins::tool_add_native ( int32_t plugin, int32_t part ) {
	const slate_tool& one = plugins_now.loaded [ plugin ].table->tools [ part ];
	tool_entry* found = nullptr;

	for ( tool_entry& each : tools_now.entries )
		if ( each.plugin == plugin && each.part >= 0 && base::equal ( each.name, one.name ) )
			found = &each;

	tool_entry& made = found ? *found : tools_now.entries.emplace ( );

	made.plugin = plugin;
	made.part = part;
	made.name = plugin_keep ( one.name );
	made.title = plugin_keep ( one.title && one.title [ 0 ] ? one.title : one.name );
	made.about = plugin_keep ( one.about ? one.about : "" );
	made.missing = false;
}

void plugins::tool_add_script ( int32_t plugin, const base::json& entry ) {
	const char* name = base::json_text ( entry, "name", "" );
	const char* file = base::json_text ( entry, "script", "" );
	script::language which = script::language::SSC;

	if ( !name [ 0 ] || !file [ 0 ] || !script::language_of_file ( file, which ) )
		return;

	tool_entry* found = nullptr;

	for ( tool_entry& each : tools_now.entries )
		if ( base::equal ( each.name, name ) )
			found = &each;

	if ( found && found->plugin != plugin )
		return;

	if ( !found ) {
		found = &tools_now.entries.emplace ( );
		found->plugin = plugin;
		found->name = plugin_keep ( name );
	}

	found->title = plugin_keep ( base::json_text ( entry, "title", name ) );
	found->about = plugin_keep ( base::json_text ( entry, "about", "" ) );
	found->script = base::text ( file );
	found->missing = false;
}

void plugins::tool_forget_script ( int32_t plugin ) {
	for ( tool_entry& each : tools_now.entries )
		if ( each.plugin == plugin && each.part < 0 )
			each.missing = true;
}

int32_t plugins::tool_count ( int32_t plugin ) {
	int32_t count = 0;

	for ( const tool_entry& each : tools_now.entries )
		if ( each.plugin == plugin && !each.missing )
			count++;

	return count;
}

int32_t plugins::tool_find ( const char* name ) {
	for ( int32_t i = 0; i < tools_now.entries.count ( ); i++ )
		if ( !tools_now.entries [ i ].missing && ( base::equal ( tools_now.entries [ i ].name, name ) || base::equal_loose ( tools_now.entries [ i ].title, name ) ) )
			return i;

	return -1;
}

bool plugins::tool_usable ( int32_t index ) {
	if ( index < 0 || index >= tools_now.entries.count ( ) )
		return false;

	const tool_entry& entry = tools_now.entries [ index ];

	return !entry.missing && entry.plugin >= 0 && entry.plugin < plugins_now.loaded.count ( ) && plugins_now.loaded [ entry.plugin ].enabled;
}

void plugins::tool_job_call ( void* user ) {
	tool_job* job = static_cast < tool_job* > ( user );

	job->answer = job->tool->use ( &plugins_now.host, job->event );
}

bool plugins::tool_script_run ( const tool_entry& entry, const slate_tool_event& event, base::writer& answer ) {
	plugin_record& record = plugins_now.loaded [ entry.plugin ];
	base::writer path;
	base::list < uint8_t > bytes;
	script::language which = script::language::SSC;
	base::json args;

	path.add ( record.path.get ( ) ).letter ( '/' ).add ( entry.script.get ( ) );

	if ( !script::language_of_file ( path.get ( ), which ) || !host::read_file ( path.get ( ), bytes ) ) {
		answer.add ( "cannot read " ).add ( path.get ( ) );

		return false;
	}

	bytes.push ( 0 );
	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "x", static_cast < double > ( event.x ) );
	base::json_put ( args, "y", static_cast < double > ( event.y ) );
	base::json_put ( args, "start_x", static_cast < double > ( event.start_x ) );
	base::json_put ( args, "start_y", static_cast < double > ( event.start_y ) );
	base::json_put ( args, "time", event.time );
	base::json_put ( args, "shift", event.shift != 0 );
	base::json_put ( args, "width", static_cast < double > ( event.width ) );
	base::json_put ( args, "height", static_cast < double > ( event.height ) );
	record.calls++;

	script::run_report report;

	if ( !script::run_source ( which, reinterpret_cast < const char* > ( bytes.data ( ) ), path.get ( ), 0, report, &args ) ) {
		answer.add ( report.output.size ( ) ? report.output.get ( ) : "" ).add ( report.error.size ( ) ? report.error.get ( ) : "the tool's script failed" );

		return false;
	}

	answer.add ( report.output.size ( ) ? report.output.get ( ) : "" );

	return true;
}

bool plugins::tool_step ( int32_t index, const slate_tool_event& event, base::writer& answer ) {
	if ( !tool_usable ( index ) ) {
		answer.add ( "the tool or its plugin is turned off" );

		return false;
	}

	tool_entry& entry = tools_now.entries [ index ];

	if ( event.step == SLATE_TOOL_PRESS && !tools_now.holding ) {
		if ( comp::history_now.holding == 0 )
			comp::history_mark ( entry.title );

		comp::history_now.holding++;
		tools_now.holding = true;
	}

	tools_now.last = event;

	bool fine = true;

	if ( entry.part < 0 ) {
		if ( event.step == SLATE_TOOL_RELEASE )
			fine = tool_script_run ( entry, event, answer );
	} else {
		plugin_record& record = plugins_now.loaded [ entry.plugin ];
		tool_job job;
		uint32_t signal = 0;

		job.tool = &record.table->tools [ entry.part ];
		job.event = &event;
		plugins_now.pending_crash = 0;
		record.calls++;

		bool finished = guard_run ( tool_job_call, &job, signal );

		if ( !finished || plugins_now.pending_crash ) {
			plugin_fail ( entry.plugin, "tool", entry.name, finished ? plugins_now.pending_signal : signal );
			plugins_now.pending_crash = 0;
			answer.add ( plugins_now.loaded [ entry.plugin ].problem.get ( ) );
			fine = false;
		}
	}

	if ( ( event.step == SLATE_TOOL_RELEASE || !fine ) && tools_now.holding ) {
		comp::history_now.holding--;
		tools_now.holding = false;
		comp::project_now.changes++;
		comp::project_stamp++;
	}

	return fine;
}