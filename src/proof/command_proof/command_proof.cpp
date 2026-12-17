#include "proof/command_proof/command_proof.h"
#include "proof/plugin_proof/plugin_proof.h"
#include "proof/studio_proof/studio_proof.h"
#include "plugins/plugin_command/plugin_command.h"
#include "plugins/plugin_reload/plugin_reload.h"
#include "plugins/plugin_menus/plugin_menus.h"
#include "studio/keymap/keymap.h"
#include "studio/stage/stage.h"
#include "studio/frame/frame.h"
#include "studio/motion/motion.h"
#include "draw/surface/surface.h"
#include "actions/registry/registry.h"
#include "actions/script/script.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "host/places/places.h"
#include "host/clock/clock.h"
#include "base/strings/strings.h"

const char* proof::command_ending ( ) {
#if defined ( _WIN32 )
	return ".dll";
#elif defined ( __APPLE__ )
	return ".dylib";
#else
	return ".so";
#endif
}

void proof::command_library ( const char* folder, const char* name, base::writer& out ) {
	out.add ( folder ).letter ( '/' ).add ( name ).add ( command_ending ( ) );
}

bool proof::command_call ( const char* action, const char* arguments, base::json& result, base::writer& error ) {
	base::json given;

	error.clear ( );

	if ( !base::json_parse ( arguments, base::length ( arguments ), given ) )
		return false;

	return actions::registry_call ( action, given, result, error );
}

const plugins::plugin_record* proof::command_skipped ( const char* name ) {
	base::writer file;

	file.add ( name ).add ( command_ending ( ) );

	for ( const plugins::plugin_record& each : plugins::plugins_now.skipped )
		if ( each.name.is ( file.get ( ) ) )
			return &each;

	return nullptr;
}

bool proof::command_said ( const base::json& result, const char* words ) {
	return base::find ( base::json_text ( result, "output", "" ), words ) >= 0;
}

bool proof::plugin_commands_run_unload_and_reload ( ) {
	base::writer compiler;
	base::writer folder;
	base::writer log;
	base::writer out;
	base::writer error;
	base::json result;

	if ( !plugin_compiler ( compiler ) ) {
		host::print ( "no clang was found, so the plugin command samples were not built; set SLATE_CLANG to test them\n" );

		return true;
	}

	plugin_folder ( folder );
	host::make_folder ( "build" );
	host::make_folder ( "build/plugin_samples" );
	host::make_folder ( folder.get ( ) );
	folder.add ( "/commands" );
	host::make_folder ( folder.get ( ) );

	base::list < host::folder_entry > old;

	host::list_folder ( folder.get ( ), old );

	for ( const host::folder_entry& each : old ) {
		base::writer stale;

		stale.add ( folder.get ( ) ).letter ( '/' ).add ( each.name.get ( ) );
		host::remove_file ( stale.get ( ) );
	}

	const char* sources [ 4 ] = { "sdk/samples/hello/hello.c", "sdk/samples/decline/decline.c", "sdk/samples/run_once/run_once.c", "sdk/tests/plain/plain.c" };
	const char* names [ 4 ] = { "hello", "decline", "run_once", "plain" };

	for ( int32_t i = 0; i < 4; i++ ) {
		base::writer target;

		command_library ( folder.get ( ), names [ i ], target );

		if ( !plugin_build ( compiler.get ( ), sources [ i ], target.get ( ), log ) ) {
			host::print ( log.size ( ) ? log.get ( ) : "a plugin command sample did not build\n" );

			return false;
		}
	}

	base::writer notes;
	base::writer plain_path;
	base::writer decline_path;

	command_library ( folder.get ( ), "notes", notes );
	command_library ( folder.get ( ), "plain", plain_path );
	command_library ( folder.get ( ), "decline", decline_path );
	host::write_file ( notes.get ( ), "these are notes, not a library", 30 );
	comp::project_reset ( );
	plugins::plugin_scan ( folder.get ( ) );

	int32_t hello = plugins::command_find ( "Hello Slate" );
	int32_t once = plugins::command_find ( "Run Once" );
	const actions::action* hello_action = plugins::menu_action ( "plugin_run_hello_slate" );
	const plugins::plugin_record* plain = command_skipped ( "plain" );
	const plugins::plugin_record* junk = command_skipped ( "notes" );
	const plugins::plugin_record* declined = command_skipped ( "decline" );
	bool loaded = hello >= 0 && once >= 0 && !plugins::plugins_now.loaded [ hello ].library && plugins::plugins_now.loaded [ hello ].sleeping && plugins::plugins_now.loaded [ once ].library;
	bool skipped = plain && junk && declined && base::find ( plain->problem.get ( ), "not a Slate plugin" ) >= 0 && base::find ( junk->problem.get ( ), "not a shared library" ) >= 0 && base::find ( declined->problem.get ( ), "declined" ) >= 0 && !plugins::menu_action ( "plugin_run_sample_decline" );

	for ( const plugins::plugin_record& each : plugins::plugins_now.failed )
		skipped = skipped && base::find ( each.path.get ( ), "/commands/" ) < 0;

	bool in_menu = hello_action && base::equal ( hello_action->menu, "Edit" ) && base::equal ( hello_action->group, "Plugins" ) && base::equal ( hello_action->title, "Hello Slate" );
	bool hotkey = in_menu && base::equal ( hello_action->keys, "Ctrl+Shift+H" ) && studio::keymap_holder ( "Ctrl+Shift+H", "" ) == hello_action && base::equal ( studio::keymap_default ( "plugin_run_hello_slate" ), "Ctrl+Shift+H" );

	if ( hotkey && command_call ( "shortcut_list", "{}", result, error ) ) {
		const base::json* list = base::json_find ( result, "shortcuts" );
		bool found = false;

		for ( int32_t i = 0; list && i < list->items.count ( ); i++ )
			found = found || ( base::equal ( base::json_text ( list->items [ i ], "action", "" ), "plugin_run_hello_slate" ) && base::equal ( base::json_text ( list->items [ i ], "keys", "" ), "Ctrl+Shift+H" ) );

		hotkey = found;
	}

	bool refused = !command_call ( "plugin_run", "{\"name\": \"Hello Slate\", \"arg\": \"nobody\"}", result, error ) && base::find ( error.get ( ), "needs an open composition" ) >= 0;

	actions::script_run ( "comp_create name=Greet width=320 height=180 duration=1", out );

	int32_t steps = comp::history_now.past.count ( );
	bool ran = command_call ( "plugin_run", "{\"name\": \"Hello Slate\", \"arg\": \"world\"}", result, error ) && command_said ( result, "Hello, world" ) && base::json_flag ( result, "woke", false );
	comp::composition* greet = comp::project_find ( "Greet" );

	ran = ran && greet && greet->layers.count ( ) == 1 && greet->layers [ 0 ].name.is ( "Hello, world" ) && comp::history_now.past.count ( ) == steps + 1 && plugins::plugins_now.loaded [ hello ].library;
	comp::history_undo ( );
	greet = comp::project_find ( "Greet" );
	ran = ran && greet && greet->layers.count ( ) == 0;

	bool optioned = actions::script_run ( "plugin_option name=hello value=Howdy\nplugin_run_hello_slate arg=again", out ) == 0;

	greet = comp::project_find ( "Greet" );
	optioned = optioned && greet && greet->layers.count ( ) == 1 && greet->layers [ 0 ].name.is ( "Howdy, again" ) && base::equal ( plugins::host_option ( "hello" ), "Howdy" );
	plugins::option_set ( "hello", "" );

	studio::frame_state kept = studio::frame_now;
	studio::motion_state motion = studio::motion_shared;
	draw::surface page;

	studio::stage_forget ( );
	studio::motion_shared.level = studio::motion_level::OFF;
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1280, 720 );
	key_frame ( page, static_cast < host::key > ( 'H' ), 0, true, true, 1.0 );
	greet = comp::project_find ( "Greet" );
	hotkey = hotkey && greet && greet->layers.count ( ) == 2 && greet->layers [ 0 ].name.is ( "Hello, world" );
	studio::stage_forget ( );
	studio::motion_shared = motion;
	studio::frame_now = kept;

	const char* saved_keys = "{\"slate_shortcuts\": 1, \"shortcuts\": {\"plugin_run_not_loaded\": \"Ctrl+Shift+9\"}}";
	base::list < uint8_t > keys_file;

	host::make_folder ( "build/plugin_keymap" );
	host::write_file ( "build/plugin_keymap/shortcuts.json", saved_keys, base::length ( saved_keys ) );
	studio::keymap_open ( "build/plugin_keymap" );

	bool rekeyed = actions::script_run ( "shortcut_set action=plugin_run_hello_slate keys=Ctrl+Shift+J", out ) == 0 && host::read_file ( "build/plugin_keymap/shortcuts.json", keys_file );

	keys_file.push ( 0 );
	rekeyed = rekeyed && base::find ( reinterpret_cast < const char* > ( keys_file.data ( ) ), "plugin_run_not_loaded" ) >= 0 && base::find ( reinterpret_cast < const char* > ( keys_file.data ( ) ), "Ctrl+Shift+J" ) >= 0;
	studio::keymap_open ( "build/plugin_keymap" );
	hello_action = plugins::menu_action ( "plugin_run_hello_slate" );
	rekeyed = rekeyed && hello_action && base::equal ( hello_action->keys, "Ctrl+Shift+J" ) && actions::script_run ( "shortcut_reset action=plugin_run_hello_slate", out ) == 0 && base::equal ( hello_action->keys, "Ctrl+Shift+H" );
	hotkey = hotkey && rekeyed;
	host::remove_file ( "build/plugin_keymap/shortcuts.json" );
	host::remove_folder ( "build/plugin_keymap" );
	studio::keymap_now.open = false;

	steps = comp::history_now.past.count ( );

	bool once_first = command_call ( "plugin_run", "{\"name\": \"Run Once\"}", result, error ) && command_said ( result, "run 1 since loading" ) && base::json_flag ( result, "unloaded", false ) && !base::json_flag ( result, "woke", true );
	bool once_gone = !plugins::plugins_now.loaded [ once ].library && plugins::plugins_now.loaded [ once ].sleeping && base::find ( plugins::plugins_now.log.get ( ), "Run Once: term, unloading" ) >= 0;
	bool once_again = command_call ( "plugin_run", "{\"name\": \"Run Once\"}", result, error ) && command_said ( result, "Run Once: init" ) && command_said ( result, "run 1 since loading" ) && base::json_flag ( result, "woke", false ) && base::json_flag ( result, "unloaded", false );
	bool unloads = once_first && once_gone && once_again && comp::history_now.past.count ( ) == steps;

	base::writer accept;

	accept.add ( "plugin_option name=decline value=load\nplugin_load path=\"" ).add ( decline_path.get ( ) ).add ( "\"" );

	bool accepted = actions::script_run ( accept.get ( ), out ) == 0 && plugins::command_find ( "Sample Decline" ) >= 0 && !command_skipped ( "decline" ) && plugins::menu_action ( "plugin_run_sample_decline" );

	plugins::option_set ( "decline", "" );

	int32_t crash = plugins::plugin_find ( "Test Crash" );

	if ( crash < 0 ) {
		base::writer target;
		base::writer problem;

		command_library ( folder.get ( ), "crash_test", target );

		if ( plugin_build ( compiler.get ( ), "sdk/tests/crash/crash.c", target.get ( ), log ) )
			plugins::plugin_load ( target.get ( ), problem );

		crash = plugins::plugin_find ( "Test Crash" );
	}

	actions::script_run ( "plugin_enable plugin=\"Test Crash\" on=true", out );

	const actions::action* hidden = plugins::menu_action ( "plugin_run_crash_on_run" );
	bool crash_caught = crash >= 0 && hidden && !hidden->group && !command_call ( "plugin_run", "{\"name\": \"Crash on run\", \"arg\": \"now\"}", result, error ) && base::find ( error.get ( ), "crashed" ) >= 0 && !plugins::plugins_now.loaded [ crash ].enabled && plugins::plugins_now.loaded [ crash ].crashed && comp::history_now.holding == 0;

	actions::script_run ( "plugin_enable plugin=\"Test Crash\" on=true", out );

	base::writer rebuild_path;
	base::writer second;
	base::writer here;
	base::writer wrapper;
	base::writer problem;

	command_library ( folder.get ( ), "rebuild", rebuild_path );
	host::current_folder ( here );
	second.add ( folder.get ( ) ).add ( "/rebuild_second.c" );
	wrapper.add ( "#define REBUILD_WORD \"second\"\n#include \"" );

	for ( int32_t i = 0; i < here.size ( ); i++ )
		wrapper.letter ( here.get ( ) [ i ] == '\\' ? '/' : here.get ( ) [ i ] );

	wrapper.add ( "/sdk/tests/rebuild/rebuild.c\"\n" );

	bool rebuilt = plugin_build ( compiler.get ( ), "sdk/tests/rebuild/rebuild.c", rebuild_path.get ( ), log ) && plugins::plugin_load ( rebuild_path.get ( ), problem );
	int32_t rebuild = plugins::plugin_find ( "Rebuild Test" );

	rebuilt = rebuilt && rebuild >= 0 && command_call ( "plugin_run", "{\"name\": \"Rebuild Test\"}", result, error ) && command_said ( result, "first" ) && command_call ( "rebuild_word", "{}", result, error ) && base::equal ( base::json_text ( result, "word", "" ), "first" );
	host::sleep_for ( 0.05 );
	rebuilt = rebuilt && host::write_file ( second.get ( ), wrapper.get ( ), wrapper.size ( ) ) && plugin_build ( compiler.get ( ), second.get ( ), rebuild_path.get ( ), log ) && plugins::reload_changed ( rebuild );

	bool reloaded = rebuilt && command_call ( "plugin_reload", "{}", result, error );
	const base::json* names_back = base::json_find ( result, "reloaded" );
	bool named = false;

	for ( int32_t i = 0; names_back && i < names_back->items.count ( ); i++ )
		named = named || names_back->items [ i ].string.is ( "Rebuild Test" );

	reloaded = reloaded && named && plugins::plugins_now.loaded [ rebuild ].reloads == 1 && command_call ( "plugin_run", "{\"name\": \"Rebuild Test\"}", result, error ) && command_said ( result, "second" ) && command_call ( "rebuild_word", "{}", result, error ) && base::equal ( base::json_text ( result, "word", "" ), "second" ) && !plugins::reload_changed ( rebuild );
	reloaded = reloaded && command_call ( "plugin_reload", "{\"plugin\": \"Hello Slate\"}", result, error ) && plugins::plugins_now.loaded [ hello ].sleeping && actions::script_run ( "plugin_run_hello_slate arg=later", out ) == 0;

	base::writer plain_load;

	plain_load.add ( "{\"path\": \"" ).add ( plain_path.get ( ) ).add ( "\"}" );

	bool plain_refused = !command_call ( "plugin_load", plain_load.get ( ), result, error ) && base::find ( error.get ( ), "not a Slate plugin" ) >= 0;

	if ( !loaded || !skipped || !in_menu || !hotkey || !refused || !ran || !optioned || !unloads || !accepted || !crash_caught || !reloaded || !plain_refused ) {
		base::writer said;

		said.add ( "plugin commands: loaded " ).add ( loaded ? "ok" : "no" ).add ( ", skipped " ).add ( skipped ? "ok" : "no" ).add ( ", menu " ).add ( in_menu ? "ok" : "no" ).add ( ", hotkey " ).add ( hotkey ? "ok" : "no" ).add ( ", refused " ).add ( refused ? "ok" : "no" ).add ( ", ran " ).add ( ran ? "ok" : "no" ).add ( ", option " ).add ( optioned ? "ok" : "no" ).add ( ", unload " ).add ( once_first ? "1" : "-" ).add ( once_gone ? "2" : "-" ).add ( once_again ? "3" : "-" ).add ( unloads ? " ok" : " no" ).add ( ", accepted " ).add ( accepted ? "ok" : "no" ).add ( ", crash " ).add ( crash_caught ? "ok" : "no" ).add ( ", rebuilt " ).add ( rebuilt ? "ok" : "no" ).add ( ", reloaded " ).add ( reloaded ? "ok" : "no" ).add ( ", plain " ).add ( plain_refused ? "ok" : "no" ).add ( "\n" ).add ( error.size ( ) ? error.get ( ) : "" ).add ( "\n" ).add ( problem.size ( ) ? problem.get ( ) : "" ).add ( "\n" ).add ( log.size ( ) ? log.get ( ) : "" ).add ( "\n" ).add ( plugins::plugins_now.log.size ( ) ? plugins::plugins_now.log.get ( ) : "" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	host::remove_file ( second.get ( ) );
	comp::project_reset ( );

	return loaded && skipped && in_menu && hotkey && refused && ran && optioned && unloads && accepted && crash_caught && reloaded && plain_refused;
}