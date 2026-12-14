#include "output/handoff/handoff.h"
#include "output/queue/queue.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "host/clock/clock.h"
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

int32_t output::handoff_start ( base::writer& error ) {
	char folder [ 512 ] = { };
	base::writer project;
	base::writer self;
	base::writer command;
	base::list < base::text > arguments;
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

	base::writer script;

	script.add ( project.get ( ) ).add ( ".txt" );
	command.add ( "project_open path=\"" ).add ( project.get ( ) ).add ( "\"\nrender_start progress=true\n" );

	if ( !host::write_file ( script.get ( ), command.get ( ), command.size ( ) ) ) {
		host::remove_file ( project.get ( ) );
		error.add ( "could not hand the render to a background process" );

		return -1;
	}

	arguments.push ( base::text ( self.get ( ) ) );
	arguments.push ( base::text ( "--script" ) );
	arguments.push ( base::text ( script.get ( ) ) );

	if ( !host::process_start ( arguments, handoff_now.child ) ) {
		host::remove_file ( project.get ( ) );
		host::remove_file ( script.get ( ) );
		error.add ( "could not start the background render process" );

		return -1;
	}

	handoff_now.active = true;
	handoff_now.project = base::text ( project.get ( ) );
	handoff_now.script = base::text ( script.get ( ) );

	return queue_start ( );
}

void output::handoff_read ( const char* line ) {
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

	if ( numbers [ 0 ] < 0 || numbers [ 0 ] >= queue_now.jobs.count ( ) )
		return;

	job& which = queue_now.jobs [ static_cast < int32_t > ( numbers [ 0 ] ) ];

	which.done = static_cast < int32_t > ( numbers [ 1 ] );
	which.total = base::most ( which.total, static_cast < int32_t > ( numbers [ 2 ] ) );

	if ( base::equal ( at, "done" ) )
		which.state = job_state::DONE;
	else if ( base::equal ( at, "failed" ) )
		queue_fail ( which, "The render failed" );
}

bool output::handoff_step ( ) {
	base::list < base::text > lines;

	if ( !handoff_now.active )
		return false;

	bool running = host::process_running ( handoff_now.child );

	host::process_lines ( handoff_now.child, lines );

	for ( const base::text& each : lines )
		handoff_read ( each.get ( ) );

	if ( running )
		return true;

	for ( job& each : queue_now.jobs ) {
		if ( each.state != job_state::RENDERING )
			continue;

		if ( handoff_now.child.code == 0 )
			each.state = job_state::DONE;
		else
			queue_fail ( each, "The background render process stopped" );
	}

	handoff_stop ( );

	return false;
}

void output::handoff_stop ( ) {
	host::process_stop ( handoff_now.child );

	if ( !handoff_now.project.empty ( ) )
		host::remove_file ( handoff_now.project.get ( ) );

	if ( !handoff_now.script.empty ( ) )
		host::remove_file ( handoff_now.script.get ( ) );

	handoff_now = handoff_state { };
}