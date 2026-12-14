#include "studio/command/command.h"
#include "studio/finder/finder.h"
#include "studio/stage/stage.h"
#include "studio/motion/motion.h"
#include "actions/script/script.h"
#include "base/strings/strings.h"

studio::command_state studio::command_now;

bool studio::shortcuts_paused = false;

void studio::command_say ( const char* text, bool failed ) {
	command_now.message = base::text ( text );
	command_now.failed = failed;
	command_now.count++;
}

bool studio::command_needs_input ( const actions::action& which ) {
	for ( int32_t i = 0; i < which.arg_count; i++ )
		if ( which.args [ i ].required )
			return true;

	return false;
}

bool studio::command_run ( const char* name, const base::json& args ) {
	const actions::action* found = actions::registry_find ( name );
	base::json result;
	base::writer error;
	base::writer said;

	if ( !actions::registry_call ( name, args, result, error ) ) {
		if ( error.size ( ) > 0 )
			said.letter ( base::upper ( error.get ( ) [ 0 ] ) ).add ( error.get ( ) + 1 );

		command_say ( said.get ( ), true );

		return false;
	}

	command_say ( found ? found->title : name, false );

	return true;
}

bool studio::command_line ( const char* text ) {
	base::text name;
	base::json args;
	base::writer error;

	if ( !actions::script_parse ( text, base::length ( text ), name, args, error ) ) {
		command_say ( error.get ( ), true );

		return false;
	}

	return command_run ( name.get ( ), args );
}

studio::shortcut studio::shortcut_parse ( const char* keys ) {
	shortcut made;

	if ( !keys )
		return made;

	while ( *keys ) {
		if ( base::starts ( keys, "Ctrl+" ) ) {
			made.ctrl = true;
			keys += 5;
		} else if ( base::starts ( keys, "Shift+" ) ) {
			made.shift = true;
			keys += 6;
		} else {
			break;
		}
	}

	if ( base::equal ( keys, "Delete" ) )
		made.code = host::key::REMOVE;
	else if ( base::equal ( keys, "Left" ) )
		made.code = host::key::LEFT;
	else if ( base::equal ( keys, "Right" ) )
		made.code = host::key::RIGHT;
	else if ( base::equal ( keys, "Home" ) )
		made.code = host::key::HOME;
	else if ( base::equal ( keys, "End" ) )
		made.code = host::key::END;
	else if ( base::equal ( keys, "Enter" ) )
		made.code = host::key::ENTER;
	else if ( base::equal ( keys, "Space" ) )
		made.code = host::key::SPACE;
	else if ( base::equal ( keys, "Up" ) )
		made.code = host::key::UP;
	else if ( base::equal ( keys, "Down" ) )
		made.code = host::key::DOWN;
	else if ( base::equal ( keys, "PageUp" ) )
		made.code = host::key::PAGE_UP;
	else if ( base::equal ( keys, "PageDown" ) )
		made.code = host::key::PAGE_DOWN;
	else if ( base::equal ( keys, "Tab" ) )
		made.code = host::key::TAB;
	else if ( base::equal ( keys, "Backspace" ) )
		made.code = host::key::BACKSPACE;
	else if ( keys [ 0 ] == 'F' && keys [ 1 ] >= '1' && keys [ 1 ] <= '9' && keys [ 2 ] == 0 )
		made.code = static_cast < host::key > ( 112 + keys [ 1 ] - '1' );
	else if ( keys [ 0 ] == 'F' && keys [ 1 ] == '1' && keys [ 2 ] >= '0' && keys [ 2 ] <= '2' && keys [ 3 ] == 0 )
		made.code = static_cast < host::key > ( 121 + keys [ 2 ] - '0' );
	else if ( keys [ 0 ] && keys [ 1 ] == 0 && ( ( keys [ 0 ] >= 'A' && keys [ 0 ] <= 'Z' ) || ( keys [ 0 ] >= '0' && keys [ 0 ] <= '9' ) ) )
		made.code = static_cast < host::key > ( keys [ 0 ] );

	made.known = made.code != host::key::NONE;

	return made;
}

void studio::shortcuts_run ( ) {
	actions::registry_fill ( );

	if ( shortcuts_paused ) {
		shortcuts_paused = false;

		return;
	}

	for ( const actions::action& each : actions::registry_now ) {
		shortcut keys = shortcut_parse ( each.keys );
		base::json none;

		if ( !keys.known || !stage_key ( keys.code, keys.ctrl, keys.shift ) )
			continue;

		none.kind = base::json_kind::OBJECT;

		if ( command_needs_input ( each ) )
			finder_ask ( each );
		else
			command_run ( each.name, none );

		return;
	}
}