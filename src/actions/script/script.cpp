#include "actions/script/script.h"
#include "actions/registry/registry.h"
#include "base/strings/strings.h"

bool actions::script_parse ( const char* line, int32_t size, base::text& name, base::json& args, base::writer& error ) {
	int32_t at = 0;

	args = base::json { };
	args.kind = base::json_kind::OBJECT;

	while ( at < size && ( line [ at ] == ' ' || line [ at ] == '\t' ) )
		at++;

	int32_t begin = at;

	while ( at < size && line [ at ] != ' ' && line [ at ] != '\t' )
		at++;

	name.set ( line + begin, at - begin );

	while ( at < size ) {
		while ( at < size && ( line [ at ] == ' ' || line [ at ] == '\t' ) )
			at++;

		if ( at >= size )
			break;

		int32_t key_begin = at;

		while ( at < size && line [ at ] != '=' && line [ at ] != ' ' )
			at++;

		if ( at >= size || line [ at ] != '=' ) {
			error.add ( "expected key=value after '" ).add ( name.get ( ) ).add ( "'" );

			return false;
		}

		base::text key ( line + key_begin, at - key_begin );
		base::list < char > value;
		bool quoted = false;

		at++;

		while ( at < size && ( quoted || ( line [ at ] != ' ' && line [ at ] != '\t' ) ) ) {
			if ( line [ at ] == '"' )
				quoted = !quoted;
			else
				value.push ( line [ at ] );

			at++;
		}

		if ( quoted ) {
			error.add ( "missing closing quote" );

			return false;
		}

		value.push ( 0 );

		double number = 0.0;
		bool numeric = value.count ( ) > 1;

		for ( int32_t i = 0; i + 1 < value.count ( ); i++ )
			if ( !( value [ i ] >= '0' && value [ i ] <= '9' ) && value [ i ] != '-' && value [ i ] != '+' && value [ i ] != '.' && value [ i ] != 'e' && value [ i ] != 'E' )
				numeric = false;

		if ( base::equal ( value.data ( ), "true" ) || base::equal ( value.data ( ), "false" ) )
			base::json_put ( args, key.get ( ), base::equal ( value.data ( ), "true" ) );
		else if ( numeric && base::parse_number ( value.data ( ), number ) )
			base::json_put ( args, key.get ( ), number );
		else
			base::json_put ( args, key.get ( ), value.data ( ) );
	}

	return !name.empty ( );
}

bool actions::script_line ( const char* line, int32_t size, base::writer& out ) {
	base::text name;
	base::json args;
	base::json result;
	base::writer error;

	if ( !script_parse ( line, size, name, args, error ) || !registry_call ( name.get ( ), args, result, error ) ) {
		out.add ( "error: " ).add ( error.get ( ) ).add ( "\n" );

		return false;
	}

	out.add ( name.get ( ) ).add ( ": " );
	base::json_write ( result, out );
	out.add ( "\n" );

	return true;
}

bool actions::script_sets_context ( const char* line, int32_t size ) {
	const char* const setters [ 6 ] = { "comp_create", "comp_open", "comp_duplicate", "project_open", "project_new", "multicam_create" };
	int32_t at = 0;

	while ( at < size && ( line [ at ] == ' ' || line [ at ] == '\t' ) )
		at++;

	for ( const char* each : setters ) {
		int32_t length = base::length ( each );

		if ( size - at >= length && base::same ( line + at, each, length ) && ( size - at == length || line [ at + length ] == ' ' ) )
			return true;
	}

	return false;
}

int32_t actions::script_run ( const char* text, base::writer& out ) {
	int32_t stopped = 0;

	return script_run_with ( text, out, false, stopped );
}

int32_t actions::script_run_with ( const char* text, base::writer& out, bool stop_any, int32_t& stopped ) {
	int32_t failed = 0;
	int32_t begin = 0;
	int32_t size = base::length ( text );
	int32_t number = 0;
	bool quoted = false;

	stopped = 0;

	for ( int32_t at = 0; at <= size; at++ ) {
		char c = at < size ? text [ at ] : '\n';

		if ( c == '"' )
			quoted = !quoted;

		if ( ( c != '\n' && c != ';' ) || ( quoted && at < size ) )
			continue;

		int32_t from = begin;
		int32_t to = at;

		while ( from < to && ( text [ from ] == ' ' || text [ from ] == '\t' || text [ from ] == '\r' ) )
			from++;

		while ( to > from && ( text [ to - 1 ] == ' ' || text [ to - 1 ] == '\t' || text [ to - 1 ] == '\r' ) )
			to--;

		number++;

		if ( to > from && text [ from ] != '#' && !script_line ( text + from, to - from, out ) ) {
			failed++;

			if ( stop_any || script_sets_context ( text + from, to - from ) ) {
				stopped = number;
				out.add ( "stopped at line " ).number ( number ).add ( stop_any ? ": the lines after it were not run\n" : ": it sets which composition or project the next lines work on, so they were not run\n" );

				return failed;
			}
		}

		begin = at + 1;
	}

	return failed;
}