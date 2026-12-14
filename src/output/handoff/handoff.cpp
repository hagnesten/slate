#include "output/handoff/handoff.h"
#include "output/queue/queue.h"
#include "output/parts/parts.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "host/clock/clock.h"
#include "host/threads/threads.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/json/json.h"
#include "base/math/math.h"

output::handoff_state output::handoff_now;

bool output::handoff_allowed = false;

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
	int32_t parts = parts_count ( queue_now.jobs [ index ], slots );

	if ( parts <= 1 ) {
		handoff_task& whole = handoff_now.tasks.emplace ( );

		whole.job = index;

		return;
	}

	for ( int32_t k = 0; k < parts; k++ ) {
		handoff_task& slice = handoff_now.tasks.emplace ( );

		slice.job = index;
		slice.part = k;
		slice.parts = parts;
	}

	handoff_task& join = handoff_now.tasks.emplace ( );

	join.job = index;
	join.parts = parts;
	join.join = true;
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
	command.add ( "project_open path=\"" ).add ( handoff_now.project.get ( ) ).add ( "\"\n" );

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
	handoff_now.slots = base::clamp ( host::share_cores ( ), 1, parts_most );

	int32_t started = 0;

	for ( int32_t i = 0; i < queue_now.jobs.count ( ); i++ ) {
		if ( queue_now.jobs [ i ].state != job_state::WAITING )
			continue;

		handoff_plan ( i, handoff_now.slots );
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

void output::handoff_drop ( int32_t job, const char* note ) {
	for ( handoff_task& each : handoff_now.tasks ) {
		if ( each.job != job )
			continue;

		if ( each.state == task_state::RUNNING )
			host::process_stop ( each.child );

		if ( each.state == task_state::WAITING || each.state == task_state::RUNNING )
			each.state = task_state::FAILED;

		if ( each.part >= 0 ) {
			base::writer path;

			parts_path ( queue_now.jobs [ job ], each.part, path );
			host::remove_file ( path.get ( ) );
		}
	}

	if ( queue_now.jobs [ job ].state != job_state::FAILED )
		queue_fail ( queue_now.jobs [ job ], note );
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