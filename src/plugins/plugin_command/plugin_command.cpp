#include "plugins/plugin_command/plugin_command.h"
#include "plugins/plugin_guard/plugin_guard.h"
#include "plugins/plugin_effect/plugin_effect.h"
#include "plugins/plugin_menus/plugin_menus.h"
#include "plugins/plugin_reload/plugin_reload.h"
#include "studio/keymap/keymap.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"

const char* plugins::host_option ( const char* name ) {
	for ( const plugin_option& each : plugins_now.options )
		if ( name && base::equal_loose ( each.name.get ( ), name ) )
			return each.value.get ( );

	return nullptr;
}

void plugins::option_set ( const char* name, const char* value ) {
	for ( plugin_option& each : plugins_now.options ) {
		if ( base::equal_loose ( each.name.get ( ), name ) ) {
			each.value = base::text ( value ? value : "" );

			return;
		}
	}

	plugin_option& made = plugins_now.options.emplace ( );

	made.name = base::text ( name );
	made.value = base::text ( value ? value : "" );
}

bool plugins::option_parse ( const char* given ) {
	int32_t cut = given ? base::find ( given, ":" ) : -1;
	base::writer name;

	if ( !given || !given [ 0 ] || cut == 0 )
		return false;

	if ( cut < 0 ) {
		option_set ( given, "" );

		return true;
	}

	name.add ( given, cut );
	option_set ( name.get ( ), given + cut + 1 );

	return true;
}

void plugins::command_slug ( const char* name, base::writer& out ) {
	bool gap = false;

	for ( int32_t i = 0; name && name [ i ]; i++ ) {
		char each = base::lower ( name [ i ] );
		bool kept = ( each >= 'a' && each <= 'z' ) || ( each >= '0' && each <= '9' );

		if ( !kept ) {
			gap = out.size ( ) > 0;

			continue;
		}

		if ( gap )
			out.letter ( '_' );

		out.letter ( each );
		gap = false;
	}
}

void plugins::command_flags ( int32_t flags, base::writer& out ) {
	for ( int32_t i = 0; i < command_flag_count; i++ )
		if ( flags & command_flag_bits [ i ] )
			out.add ( out.size ( ) ? ", " : "" ).add ( command_flag_words [ i ] );
}

bool plugins::command_check ( const slate_descriptor* descriptor, const char* plugin, int32_t self, base::writer& problem ) {
	base::writer slug;
	base::writer action;

	if ( descriptor->version < 2 || descriptor->version > SLATE_PLUGIN_VERSION ) {
		problem.add ( "the plugin's descriptor is for version " ).number ( descriptor->version ).add ( " of the plugin interface; Slate reads descriptors of versions 2 to " ).number ( SLATE_PLUGIN_VERSION );

		return false;
	}

	if ( !descriptor->name || !descriptor->name [ 0 ] || !descriptor->run ) {
		problem.add ( "the descriptor of " ).add ( plugin ).add ( " needs a name and a run function" );

		return false;
	}

	command_slug ( descriptor->name, slug );

	if ( slug.size ( ) == 0 ) {
		problem.add ( "the descriptor's name " ).add ( descriptor->name ).add ( " needs at least one letter or digit" );

		return false;
	}

	action.add ( command_prefix ).add ( slug.get ( ) );

	if ( actions::registry_find ( action.get ( ) ) && !plugin_owns ( self, action.get ( ) ) ) {
		problem.add ( "an action named " ).add ( action.get ( ) ).add ( " already exists, so the command " ).add ( descriptor->name ).add ( " clashes with another plugin" );

		return false;
	}

	return true;
}

void plugins::command_keep ( int32_t plugin ) {
	plugin_record& record = plugins_now.loaded [ plugin ];
	const slate_descriptor* descriptor = record.descriptor;
	base::writer slug;
	base::writer action;

	record.has_command = descriptor != nullptr;

	if ( !descriptor )
		return;

	command_slug ( descriptor->name, slug );
	action.add ( command_prefix ).add ( slug.get ( ) );
	record.command = base::text ( descriptor->name );
	record.comment = base::text ( descriptor->comment ? descriptor->comment : "" );
	record.help = base::text ( descriptor->help ? descriptor->help : "" );
	record.hotkey = base::text ( descriptor->hotkey ? descriptor->hotkey : "" );
	record.action = base::text ( action.get ( ) );
	record.flags = descriptor->flags;
}

void plugins::command_attach ( int32_t plugin ) {
	plugin_record& record = plugins_now.loaded [ plugin ];

	if ( !record.has_command )
		return;

	const char* name = record.action.get ( );
	actions::action* made = menu_action ( name );
	bool hidden = ( record.flags & SLATE_PLUGIN_HIDE ) != 0;
	base::writer about;

	if ( !made ) {
		made = &actions::registry_add ( plugin_keep ( name ), "", command_menu, "", command_action_run, true );
		made->from_plugin = true;
	}

	if ( !record.comment.empty ( ) )
		about.add ( record.comment.get ( ) );
	else
		about.add ( "Runs the plugin " ).add ( record.command.get ( ) ).add ( "." );

	made->title = plugin_keep ( record.command.get ( ) );
	made->menu = hidden ? "Plugin" : command_menu;
	made->group = hidden ? nullptr : command_group;
	made->about = plugin_keep ( about.get ( ) );
	made->run = command_action_run;
	made->changes = true;
	made->arg_count = 0;
	made->keys = nullptr;
	actions::with_text ( *made, "arg", false, "Text handed to the plugin's run function; empty when left out" );

	if ( !record.hotkey.empty ( ) ) {
		base::writer normal;
		bool known = studio::keymap_normal ( record.hotkey.get ( ), normal );
		const actions::action* holder = known ? studio::keymap_holder ( normal.get ( ), name ) : nullptr;

		if ( !known )
			plugins_now.log.add ( record.command.get ( ) ).add ( ": the hotkey " ).add ( record.hotkey.get ( ) ).add ( " is not one Slate knows, so the command has none\n" );
		else if ( holder )
			plugins_now.log.add ( record.command.get ( ) ).add ( ": " ).add ( normal.get ( ) ).add ( " already runs " ).add ( holder->name ).add ( ", so the command has no hotkey\n" );
		else
			made->keys = studio::keymap_keep ( normal.get ( ) );
	}

	studio::keymap_adopt ( *made );
	plugin_own ( plugin, name );
}

void plugins::command_init_call ( void* user ) {
	command_job* job = static_cast < command_job* > ( user );

	job->answer = job->descriptor->init ( &plugins_now.host );
}

void plugins::command_run_call ( void* user ) {
	command_job* job = static_cast < command_job* > ( user );

	job->answer = job->descriptor->run ( &plugins_now.host, job->argument ? job->argument : "" );
}

void plugins::command_term_call ( void* user ) {
	command_job* job = static_cast < command_job* > ( user );

	job->descriptor->term ( &plugins_now.host );
}

bool plugins::command_init ( int32_t plugin, int32_t& answer, base::writer& problem ) {
	const slate_descriptor* descriptor = plugins_now.loaded [ plugin ].descriptor;
	command_job job;
	uint32_t signal = 0;

	answer = SLATE_PLUGIN_KEEP;

	if ( !descriptor || !descriptor->init )
		return true;

	job.descriptor = descriptor;
	plugins_now.pending_crash = 0;

	bool finished = guard_run ( command_init_call, &job, signal );

	if ( !finished || plugins_now.pending_crash ) {
		problem.add ( "the plugin crashed in init (" ).hex ( finished ? plugins_now.pending_signal : signal, 8 ).add ( ")" );
		plugins_now.pending_crash = 0;

		return false;
	}

	answer = job.answer == SLATE_PLUGIN_SKIP ? SLATE_PLUGIN_SKIP : job.answer == SLATE_PLUGIN_OK ? SLATE_PLUGIN_OK : SLATE_PLUGIN_KEEP;

	return true;
}

void plugins::command_term ( int32_t plugin ) {
	plugin_record& record = plugins_now.loaded [ plugin ];
	command_job job;
	uint32_t signal = 0;

	if ( !record.library || !record.descriptor || !record.descriptor->term || record.answer < 0 || record.crashed )
		return;

	job.descriptor = record.descriptor;
	plugins_now.pending_crash = 0;

	if ( !guard_run ( command_term_call, &job, signal ) || plugins_now.pending_crash ) {
		plugin_fail ( plugin, "term of", record.command.get ( ), plugins_now.pending_crash ? plugins_now.pending_signal : signal );
		plugins_now.pending_crash = 0;
	}
}

bool plugins::command_lazy ( int32_t plugin ) {
	const plugin_record& record = plugins_now.loaded [ plugin ];

	if ( !record.has_command || ( record.flags & ( SLATE_PLUGIN_FIX | SLATE_PLUGIN_STARTUP ) ) )
		return false;

	return !reload_parts ( plugin );
}

int32_t plugins::command_find ( const char* name ) {
	for ( int32_t i = 0; name && name [ 0 ] && i < plugins_now.loaded.count ( ); i++ ) {
		const plugin_record& record = plugins_now.loaded [ i ];

		if ( record.has_command && ( base::equal_loose ( record.name.get ( ), name ) || base::equal_loose ( record.command.get ( ), name ) || record.action.is ( name ) ) )
			return i;
	}

	return -1;
}

bool plugins::command_unchanged ( ) {
	base::json whole;
	base::writer text;

	if ( comp::history_now.past.empty ( ) )
		return false;

	comp::project_write ( whole );
	base::json_write ( whole, text );

	return comp::history_now.past.back ( ).is ( text.get ( ) );
}

void plugins::command_unmark ( bool marked ) {
	if ( !marked || !command_unchanged ( ) )
		return;

	comp::history_now.past.pop ( );
	comp::history_now.labels.pop ( );

	if ( comp::project_now.changes > 0 )
		comp::project_now.changes--;
}

bool plugins::command_run ( int32_t plugin, const char* argument, base::json& result, base::writer& error ) {
	if ( plugin < 0 || plugin >= plugins_now.loaded.count ( ) || !plugins_now.loaded [ plugin ].has_command ) {
		error.add ( "that plugin has no command to run" );

		return false;
	}

	plugin_record* record = &plugins_now.loaded [ plugin ];

	if ( !record->enabled ) {
		error.add ( "the plugin " ).add ( record->name.get ( ) ).add ( " is turned off" );

		if ( !record->problem.empty ( ) )
			error.add ( ": " ).add ( record->problem.get ( ) );

		return false;
	}

	if ( ( record->flags & SLATE_PLUGIN_NEEDS_COMP ) && !comp::project_find ( "" ) ) {
		error.add ( record->command.get ( ) ).add ( " needs an open composition" );

		return false;
	}

	bool woke = false;
	int32_t mark = plugins_now.log.size ( );

	if ( !record->library ) {
		if ( !reload_wake ( plugin, error ) )
			return false;

		woke = true;
		record = &plugins_now.loaded [ plugin ];
	}

	if ( !record->descriptor || !record->descriptor->run ) {
		error.add ( "the plugin " ).add ( record->name.get ( ) ).add ( " has no run function" );

		return false;
	}

	command_job job;
	uint32_t signal = 0;

	job.descriptor = record->descriptor;
	job.argument = argument;
	plugins_now.pending_crash = 0;
	record->calls++;
	record->runs++;
	comp::history_now.holding++;

	bool finished = guard_run ( command_run_call, &job, signal );

	comp::history_now.holding--;
	record = &plugins_now.loaded [ plugin ];

	base::writer output;

	if ( plugins_now.log.size ( ) > mark )
		output.add ( plugins_now.log.get ( ) + mark );

	base::json_put ( result, "plugin", record->name.get ( ) );
	base::json_put ( result, "command", record->command.get ( ) );
	base::json_put ( result, "argument", argument ? argument : "" );
	base::json_put ( result, "output", output.size ( ) ? output.get ( ) : "" );
	base::json_put ( result, "woke", woke );
	base::json_put ( result, "runs", static_cast < double > ( record->runs ) );

	if ( !finished || plugins_now.pending_crash ) {
		plugin_fail ( plugin, "command", record->command.get ( ), finished ? plugins_now.pending_signal : signal );
		plugins_now.pending_crash = 0;
		error.add ( plugins_now.loaded [ plugin ].problem.get ( ) );

		return false;
	}

	bool unload = ( record->flags & SLATE_PLUGIN_UNLOAD ) && !( record->flags & SLATE_PLUGIN_FIX ) && !reload_parts ( plugin );

	if ( unload )
		reload_sleep ( plugin );

	base::json_put ( result, "unloaded", unload );

	if ( job.answer == 0 ) {
		error.add ( plugins_now.loaded [ plugin ].command.get ( ) ).add ( " failed" );

		if ( output.size ( ) )
			error.add ( ": " ).add ( output.get ( ) );

		return false;
	}

	return true;
}

bool plugins::command_action_run ( const base::json& args, base::json& result, base::writer& error ) {
	const actions::action* kept = actions::registry_running;
	const char* name = kept ? kept->name : "";
	bool marked = kept && kept->changes && comp::history_now.holding == 0;

	for ( int32_t i = 0; i < plugins_now.loaded.count ( ); i++ ) {
		if ( !plugins_now.loaded [ i ].has_command || !plugins_now.loaded [ i ].action.is ( name ) )
			continue;

		bool fine = command_run ( i, base::json_text ( args, "arg", "" ), result, error );

		actions::registry_running = kept;
		command_unmark ( fine && marked );

		return fine;
	}

	error.add ( "no loaded plugin has the command " ).add ( name );

	return false;
}

bool plugins::command_run_named ( const base::json& args, base::json& result, base::writer& error ) {
	const actions::action* kept = actions::registry_running;
	const char* name = base::json_text ( args, "name", "" );
	bool marked = kept && kept->changes && comp::history_now.holding == 0;
	int32_t at = command_find ( name );

	if ( at < 0 ) {
		error.add ( "no loaded plugin has a command named " ).add ( name ).add ( "; plugin_list shows them" );

		return false;
	}

	bool fine = command_run ( at, base::json_text ( args, "arg", "" ), result, error );

	actions::registry_running = kept;
	command_unmark ( fine && marked );

	return fine;
}

bool plugins::command_option ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "name", "" );

	if ( !name [ 0 ] ) {
		error.add ( "give the option's name, the part before the colon in --plugin-option name:value" );

		return false;
	}

	if ( base::json_find ( args, "value" ) )
		option_set ( name, base::json_text ( args, "value", "" ) );

	const char* value = host_option ( name );
	base::json& all = base::json_set ( result, "options" );

	all.kind = base::json_kind::OBJECT;
	base::json_put ( result, "name", name );
	base::json_put ( result, "value", value ? value : "" );
	base::json_put ( result, "set", value != nullptr );

	for ( const plugin_option& each : plugins_now.options )
		base::json_put ( all, each.name.get ( ), each.value.get ( ) );

	return true;
}

void plugins::command_describe ( const plugin_record& from, base::json& out ) {
	if ( !from.has_command )
		return;

	base::json& made = base::json_set ( out, "command" );
	const actions::action* action = actions::registry_find ( from.action.get ( ) );
	const char* answers [ 3 ] = { "skip", "ok", "keep" };

	made.kind = base::json_kind::OBJECT;
	base::json_put ( made, "name", from.command.get ( ) );
	base::json_put ( made, "action", from.action.get ( ) );
	base::json_put ( made, "comment", from.comment.get ( ) );
	base::json_put ( made, "help", from.help.get ( ) );
	base::json_put ( made, "hotkey", from.hotkey.get ( ) );
	base::json_put ( made, "keys", action && action->keys ? action->keys : "" );
	base::json_put ( made, "menu", action && action->group ? "Edit > Plugins" : "" );
	base::json_put ( made, "init", from.answer >= 0 && from.answer <= 2 ? answers [ from.answer ] : "" );
	base::json_put ( made, "runs", static_cast < double > ( from.runs ) );

	base::json& words = base::json_set ( made, "flags" );

	words.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < command_flag_count; i++ ) {
		if ( !( from.flags & command_flag_bits [ i ] ) )
			continue;

		base::json_add ( words ) = base::json ( );
		words.items.back ( ).kind = base::json_kind::STRING;
		words.items.back ( ).string = base::text ( command_flag_words [ i ] );
	}
}