#include "output/handoff/handoff.h"
#include "output/queue/queue.h"
#include "output/parts/parts.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "host/clock/clock.h"
#include "host/threads/threads.h"
#include "host/vdec/vdec.h"
#include "fx/shading/shading.h"
#include "plugins/plugin_host/plugin_host.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/json/json.h"
#include "base/math/math.h"

output::handoff_state output::handoff_now;

bool output::handoff_allowed = false;

int32_t output::handoff_most = 0;

bool output::handoff_ready ( ) {
	return handoff_allowed && host::process_available ( ) && !handoff_now.active;
}

bool output::handoff_write ( const char* path ) {
	base::json whole;
	base::writer text;

	comp::project_write ( whole );

	if ( comp::project_more_write )
		comp::project_more_write ( whole );

	base::json_write ( whole, text );

	return host::write_file ( path, text.get ( ), text.size ( ) );
}

void output::handoff_plan ( int32_t index, int32_t slots ) {
	job& which = queue_now.jobs [ index ];
	int32_t parts = parts_count ( which, slots );
	bool reuse = which.parts == parts && which.paused_stamp == comp::project_stamp && which.paused_stamp != 0;

	if ( !reuse )
		parts_clear ( which );

	which.parts = parts;
	which.paused_stamp = 0;

	if ( parts <= 1 ) {
		handoff_task& whole = handoff_now.tasks.emplace ( );

		whole.job = index;

		return;
	}

	for ( int32_t k = 0; k < parts; k++ ) {
		handoff_task& slice = handoff_now.tasks.emplace ( );
		int32_t first = 0;
		int32_t last = 0;

		slice.job = index;
		slice.part = k;
		slice.parts = parts;

		if ( reuse && parts_ready ( which, k ) ) {
			parts_range ( which, k, parts, first, last );
			slice.state = task_state::DONE;
			slice.done = last - first;
		}
	}

	handoff_task& join = handoff_now.tasks.emplace ( );

	join.job = index;
	join.parts = parts;
	join.join = true;
}

void output::handoff_settings ( base::writer& command, bool gpu ) {
	bool card = gpu && fx::shading_now.device == fx::render_device::GPU;

	if ( card )
		command.add ( "render_device device=gpu software=" ).add ( fx::shading_now.software ? "true" : "false" ).add ( "\n" );
	else
		command.add ( "render_device device=processor\n" );

	if ( !gpu || !host::vdec_now.enabled )
		command.add ( "video_hardware on=false\n" );
}

bool output::handoff_gpu_free ( ) {
	for ( const handoff_task& each : handoff_now.tasks )
		if ( each.state == task_state::RUNNING && each.gpu )
			return false;

	return true;
}

bool output::handoff_launch ( handoff_task& task ) {
	base::writer script;
	base::writer command;
	base::list < base::text > arguments;
	int32_t number = 0;

	for ( const handoff_task& each : handoff_now.tasks ) {
		if ( &each == &task )
			break;

		number++;
	}

	script.add ( handoff_now.project.get ( ) ).add ( "." ).number ( number ).add ( ".txt" );

	for ( const plugins::plugin_option& each : plugins::plugins_now.options )
		command.add ( "plugin_option name=\"" ).add ( each.name.get ( ) ).add ( "\" value=\"" ).add ( each.value.get ( ) ).add ( "\"\n" );

	for ( const plugins::plugin_record& each : plugins::plugins_now.loaded )
		if ( each.enabled && !each.name.empty ( ) )
			command.add ( "plugin_load path=\"" ).add ( each.path.get ( ) ).add ( "\"\n" );

	command.add ( "project_open path=\"" ).add ( handoff_now.project.get ( ) ).add ( "\"\n" );
	task.gpu = !task.join && handoff_gpu_free ( );
	handoff_settings ( command, task.gpu );

	if ( task.part >= 0 && task.parts > 1 )
		command.add ( "render_device threads=" ).number ( base::most ( host::share_cores ( ) / base::most ( base::least ( task.parts, handoff_now.slots ), 1 ), 1 ) ).add ( "\n" );

	if ( task.join )
		command.add ( "render_join progress=true only=" ).number ( task.job ).add ( " parts=" ).number ( task.parts ).add ( "\n" );
	else if ( task.part >= 0 )
		command.add ( "render_start progress=true only=" ).number ( task.job ).add ( " part=" ).number ( task.part ).add ( " parts=" ).number ( task.parts ).add ( "\n" );
	else
		command.add ( "render_start progress=true only=" ).number ( task.job ).add ( "\n" );

	if ( !host::write_file ( script.get ( ), command.get ( ), command.size ( ) ) )
		return false;

	arguments.push ( handoff_now.self );
	arguments.push ( base::text ( "--script" ) );
	arguments.push ( base::text ( script.get ( ) ) );
	task.script = base::text ( script.get ( ) );

	if ( !host::process_start ( arguments, task.child ) )
		return false;

	task.state = task_state::RUNNING;

	return true;
}

void output::handoff_fill ( ) {
	int32_t running = 0;

	for ( const handoff_task& each : handoff_now.tasks )
		running += each.state == task_state::RUNNING ? 1 : 0;

	for ( handoff_task& each : handoff_now.tasks ) {
		if ( running >= handoff_now.slots )
			return;

		if ( each.state != task_state::WAITING )
			continue;

		if ( each.join ) {
			bool ready = true;

			for ( const handoff_task& other : handoff_now.tasks )
				if ( other.job == each.job && !other.join && other.state != task_state::DONE )
					ready = false;

			if ( !ready )
				continue;
		}

		if ( handoff_launch ( each ) ) {
			running++;

			continue;
		}

		handoff_drop ( each.job, "Could not start the background render process" );
	}
}

int32_t output::handoff_start ( base::writer& error ) {
	char folder [ 512 ] = { };
	base::writer project;
	base::writer self;
	int32_t waiting = 0;

	for ( const job& each : queue_now.jobs )
		waiting += each.state == job_state::WAITING ? 1 : 0;

	if ( waiting == 0 )
		return 0;

	if ( !host::environment_read ( "TEMP", folder, 512 ) && !host::environment_read ( "TMPDIR", folder, 512 ) )
		base::copy ( folder, "/tmp", 5 );

	project.add ( folder ).add ( "/slate_render_" ).number ( static_cast < int64_t > ( host::seconds_now ( ) * 1000.0 ) ).add ( ".slate" );

	if ( !handoff_write ( project.get ( ) ) || !host::process_self ( self ) ) {
		error.add ( "could not hand the render to a background process" );

		return -1;
	}

	handoff_now = handoff_state { };
	handoff_now.project = base::text ( project.get ( ) );
	handoff_now.self = base::text ( self.get ( ) );
	handoff_now.cores = base::clamp ( host::share_cores ( ), 1, parts_most );
	handoff_now.slots = handoff_most > 0 ? handoff_most : handoff_now.cores;

	int32_t started = 0;

	for ( int32_t i = 0; i < queue_now.jobs.count ( ); i++ ) {
		if ( queue_now.jobs [ i ].state != job_state::WAITING )
			continue;

		handoff_plan ( i, handoff_now.cores );
		queue_now.jobs [ i ].state = job_state::RENDERING;
		queue_now.jobs [ i ].done = 0;
		started++;
	}

	handoff_now.active = true;
	handoff_fill ( );

	bool any = false;

	for ( const handoff_task& each : handoff_now.tasks )
		any = any || each.state == task_state::RUNNING;

	if ( !any ) {
		handoff_stop ( );
		error.add ( "could not start the background render process" );

		return -1;
	}

	return started;
}

void output::handoff_read ( handoff_task& task, const char* line ) {
	if ( !base::starts ( line, "progress " ) )
		return;

	int64_t numbers [ 3 ] = { -1, 0, 0 };
	const char* at = line + 9;

	for ( int32_t k = 0; k < 3; k++ ) {
		char word [ 32 ] = { };
		int32_t n = 0;

		while ( *at == ' ' )
			at++;

		while ( *at && *at != ' ' && n < 31 )
			word [ n++ ] = *at++;

		base::parse_whole ( word, numbers [ k ] );
	}

	while ( *at == ' ' )
		at++;

	if ( numbers [ 0 ] != task.job )
		return;

	if ( base::equal ( at, "failed" ) ) {
		handoff_drop ( task.job, "The render failed" );

		return;
	}

	if ( task.join )
		return;

	task.done = static_cast < int32_t > ( numbers [ 1 ] );
	handoff_tally ( task.job );
}

void output::handoff_tally ( int32_t job ) {
	int32_t done = 0;

	for ( const handoff_task& each : handoff_now.tasks )
		if ( each.job == job && !each.join )
			done += each.done;

	queue_now.jobs [ job ].done = base::least ( done, queue_now.jobs [ job ].total );
}

void output::handoff_halt ( int32_t job, bool keep_parts ) {
	for ( handoff_task& each : handoff_now.tasks ) {
		if ( each.job != job )
			continue;

		bool finished = each.state == task_state::DONE;

		if ( each.state == task_state::RUNNING )
			host::process_stop ( each.child );

		if ( each.state == task_state::WAITING || each.state == task_state::RUNNING )
			each.state = task_state::FAILED;

		if ( each.part >= 0 && !( keep_parts && finished ) ) {
			base::writer path;

			parts_path ( queue_now.jobs [ job ], each.part, path );
			host::remove_file ( path.get ( ) );
		}
	}
}

void output::handoff_drop ( int32_t job, const char* note ) {
	handoff_halt ( job, false );

	if ( queue_now.jobs [ job ].state != job_state::FAILED )
		queue_fail ( queue_now.jobs [ job ], note );
}

bool output::handoff_cancel ( int32_t job ) {
	if ( job < 0 || job >= queue_now.jobs.count ( ) )
		return false;

	output::job& which = queue_now.jobs [ job ];

	if ( which.state != job_state::RENDERING && which.state != job_state::WAITING && which.state != job_state::PAUSED )
		return false;

	if ( handoff_now.active )
		handoff_halt ( job, false );

	parts_clear ( which );
	queue_halt ( which, job_state::CANCELED, "Canceled" );

	return true;
}

bool output::handoff_pause ( int32_t job ) {
	if ( job < 0 || job >= queue_now.jobs.count ( ) )
		return false;

	output::job& which = queue_now.jobs [ job ];

	if ( which.state != job_state::RENDERING && which.state != job_state::WAITING )
		return false;

	bool sliced = false;

	for ( const handoff_task& each : handoff_now.tasks )
		sliced = sliced || ( each.job == job && each.part >= 0 );

	if ( handoff_now.active )
		handoff_halt ( job, true );

	int32_t parts = which.parts;

	queue_halt ( which, job_state::PAUSED, "Paused" );
	which.parts = sliced ? parts : 0;
	which.paused_stamp = comp::project_stamp == 0 ? 1 : comp::project_stamp;

	if ( comp::project_stamp == 0 )
		comp::project_stamp = 1;

	return true;
}

bool output::handoff_resume ( int32_t job, base::writer& error ) {
	if ( job < 0 || job >= queue_now.jobs.count ( ) || queue_now.jobs [ job ].state != job_state::PAUSED ) {
		error.add ( "that job is not paused" );

		return false;
	}

	output::job& which = queue_now.jobs [ job ];

	which.state = job_state::WAITING;
	which.note = base::text ( "" );

	if ( !handoff_now.active )
		return true;

	if ( !handoff_write ( handoff_now.project.get ( ) ) ) {
		error.add ( "could not hand the render to a background process" );

		return false;
	}

	handoff_plan ( job, handoff_now.cores );
	which.state = job_state::RENDERING;
	which.done = 0;
	handoff_tally ( job );
	handoff_fill ( );

	return true;
}

bool output::handoff_detach ( base::writer& error ) {
	char folder [ 512 ] = { };
	base::writer project;
	base::writer script;
	base::writer command;
	base::list < base::text > arguments;

	if ( !handoff_now.active )
		return false;

	base::text self = handoff_now.self;

	for ( int32_t i = 0; i < queue_now.jobs.count ( ); i++ ) {
		job& which = queue_now.jobs [ i ];

		if ( which.state != job_state::RENDERING )
			continue;

		handoff_halt ( i, false );
		parts_clear ( which );
		queue_halt ( which, job_state::WAITING, "" );
	}

	handoff_stop ( );

	if ( !host::environment_read ( "TEMP", folder, 512 ) && !host::environment_read ( "TMPDIR", folder, 512 ) )
		base::copy ( folder, "/tmp", 5 );

	project.add ( folder ).add ( "/slate_finish_" ).number ( static_cast < int64_t > ( host::seconds_now ( ) * 1000.0 ) ).add ( ".slate" );
	script.add ( project.get ( ) ).add ( ".txt" );

	for ( const plugins::plugin_option& each : plugins::plugins_now.options )
		command.add ( "plugin_option name=\"" ).add ( each.name.get ( ) ).add ( "\" value=\"" ).add ( each.value.get ( ) ).add ( "\"\n" );

	for ( const plugins::plugin_record& each : plugins::plugins_now.loaded )
		if ( each.enabled && !each.name.empty ( ) )
			command.add ( "plugin_load path=\"" ).add ( each.path.get ( ) ).add ( "\"\n" );

	command.add ( "project_open path=\"" ).add ( project.get ( ) ).add ( "\"\n" );
	handoff_settings ( command, true );
	command.add ( "render_start processes=true remove_after=\"" ).add ( project.get ( ) ).add ( ";" ).add ( script.get ( ) ).add ( "\"\n" );

	if ( !handoff_write ( project.get ( ) ) || !host::write_file ( script.get ( ), command.get ( ), command.size ( ) ) ) {
		error.add ( "could not write the render for the background process" );

		return false;
	}

	arguments.push ( self );
	arguments.push ( base::text ( "--script" ) );
	arguments.push ( base::text ( script.get ( ) ) );

	if ( !host::process_detach ( arguments ) ) {
		error.add ( "could not start the background render process" );

		return false;
	}

	return true;
}

bool output::handoff_step ( ) {
	if ( !handoff_now.active )
		return false;

	for ( handoff_task& each : handoff_now.tasks ) {
		if ( each.state != task_state::RUNNING )
			continue;

		base::list < base::text > lines;
		bool running = host::process_running ( each.child );

		host::process_lines ( each.child, lines );

		for ( const base::text& line : lines )
			handoff_read ( each, line.get ( ) );

		if ( running || each.state != task_state::RUNNING )
			continue;

		if ( each.child.code != 0 ) {
			handoff_drop ( each.job, "The background render process stopped" );

			continue;
		}

		each.state = task_state::DONE;

		job& which = queue_now.jobs [ each.job ];

		if ( each.join || each.part < 0 ) {
			which.done = which.total;
			which.state = job_state::DONE;
		}
	}

	handoff_fill ( );

	for ( const handoff_task& each : handoff_now.tasks )
		if ( each.state == task_state::WAITING || each.state == task_state::RUNNING )
			return true;

	handoff_stop ( );

	return false;
}

void output::handoff_stop ( ) {
	for ( handoff_task& each : handoff_now.tasks ) {
		if ( each.state == task_state::RUNNING )
			host::process_stop ( each.child );

		if ( !each.script.empty ( ) )
			host::remove_file ( each.script.get ( ) );
	}

	if ( !handoff_now.project.empty ( ) )
		host::remove_file ( handoff_now.project.get ( ) );

	handoff_now = handoff_state { };
}