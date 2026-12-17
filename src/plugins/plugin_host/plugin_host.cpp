#include "plugins/plugin_host/plugin_host.h"
#include "plugins/plugin_guard/plugin_guard.h"
#include "plugins/plugin_effect/plugin_effect.h"
#include "plugins/plugin_actions/plugin_actions.h"
#include "plugins/plugin_scripts/plugin_scripts.h"
#include "plugins/plugin_panels/plugin_panels.h"
#include "plugins/plugin_menus/plugin_menus.h"
#include "plugins/plugin_tools/plugin_tools.h"
#include "plugins/plugin_layers/plugin_layers.h"
#include "plugins/plugin_export/plugin_export.h"
#include "plugins/plugin_exports/plugin_exports.h"
#include "plugins/plugin_library/plugin_library.h"
#include "plugins/plugin_command/plugin_command.h"
#include "plugins/plugin_reload/plugin_reload.h"
#include "actions/registry/registry.h"
#include "fx/catalog/catalog.h"
#include "host/threads/threads.h"
#include "host/heap/heap.h"
#include "host/files/files.h"
#include "host/process/process.h"
#include "base/strings/strings.h"
#include "base/json/json.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

plugins::plugin_state plugins::plugins_now;

void plugins::host_piece ( void* user ) {
	plugin_piece* piece = static_cast < plugin_piece* > ( user );

	piece->rows->work ( piece->rows->user, piece->first, piece->last );
}

void plugins::host_rows ( void* context, int32_t first, int32_t last ) {
	plugin_rows* rows = static_cast < plugin_rows* > ( context );
	plugin_piece piece;
	uint32_t signal = 0;

	if ( rows->crashed )
		return;

	piece.rows = rows;
	piece.first = first;
	piece.last = last;

	if ( !guard_run ( host_piece, &piece, signal ) ) {
		rows->signal = signal;
		rows->crashed = 1;
	}
}

void plugins::host_parallel ( slate_work work, void* user, int total ) {
	plugin_rows rows;

	if ( !work || total <= 0 )
		return;

	rows.work = work;
	rows.user = user;
	host::share_rows ( host_rows, &rows, total, 1 );

	if ( rows.crashed ) {
		plugins_now.pending_crash = 1;
		plugins_now.pending_signal = rows.signal;
	}
}

void plugins::host_log ( const char* text ) {
	if ( !text )
		return;

	plugins_now.log.add ( text ).letter ( '\n' );
}

float plugins::host_loudness ( const slate_frame* frame, double from, double to ) {
	if ( !frame || !frame->host_data || to <= from )
		return 0.0f;

	const fx::context* when = static_cast < const fx::context* > ( frame->host_data );
	base::list < float > samples;

	if ( !when->fetch_sound || !when->fetch_sound ( when->from, from, to, samples ) || samples.empty ( ) )
		return 0.0f;

	double total = 0.0;

	for ( float each : samples )
		total += static_cast < double > ( each ) * static_cast < double > ( each );

	return static_cast < float > ( base::root_wide ( total / static_cast < double > ( samples.count ( ) ) ) );
}

int plugins::host_call ( const char* action, const char* arguments_json, char* result, int room ) {
	base::json given;
	base::json made;
	base::writer problem;
	base::writer text;
	const char* source = arguments_json && arguments_json [ 0 ] ? arguments_json : "{}";

	if ( !action || !base::json_parse ( source, base::length ( source ), given ) || given.kind != base::json_kind::OBJECT ) {
		text.add ( "the arguments must be a JSON object" );
	} else if ( !actions::registry_call ( action, given, made, problem ) ) {
		text.add ( problem.size ( ) ? problem.get ( ) : "the action failed" );
	} else {
		base::json_write ( made, text );
	}

	bool fine = action && problem.size ( ) == 0 && text.size ( ) > 0 && text.get ( ) [ 0 ] == '{';

	if ( result && room > 0 ) {
		int32_t used = base::least ( text.size ( ), room - 1 );

		base::copy ( result, text.size ( ) ? text.get ( ) : "", static_cast < size_t > ( used ) );
		result [ used ] = 0;
	}

	return fine ? 1 : 0;
}

void* plugins::host_memory ( unsigned long long bytes ) {
	return host::heap_take ( static_cast < size_t > ( bytes ) );
}

void plugins::host_release ( void* block ) {
	if ( block )
		host::heap_give ( block );
}

const char* plugins::plugin_keep ( const char* text ) {
	int32_t size = text ? base::length ( text ) : 0;
	char* made = static_cast < char* > ( host::heap_take ( static_cast < size_t > ( size + 1 ) ) );

	if ( !made )
		return "";

	base::copy ( made, text ? text : "", static_cast < size_t > ( size ) );
	made [ size ] = 0;

	return made;
}

void plugins::plugin_host_fill ( ) {
	if ( plugins_now.host_ready )
		return;

	plugins_now.host.version = SLATE_PLUGIN_VERSION;
	plugins_now.host.parallel = host_parallel;
	plugins_now.host.log = host_log;
	plugins_now.host.loudness = host_loudness;
	plugins_now.host.call = host_call;
	plugins_now.host.memory = host_memory;
	plugins_now.host.release = host_release;
	plugins_now.host.option = host_option;
	plugins_now.host_ready = true;
}

bool plugins::plugin_ending ( const char* path ) {
	return library_ending ( path );
}

int32_t plugins::plugin_find ( const char* name ) {
	for ( int32_t i = 0; i < plugins_now.loaded.count ( ); i++ )
		if ( plugins_now.loaded [ i ].name.is ( name ) )
			return i;

	return -1;
}

void plugins::plugin_start_call ( void* user ) {
	plugin_start* start = static_cast < plugin_start* > ( user );

	start->table = start->entry ( &plugins_now.host );
}

bool plugins::plugin_open ( const char* path, plugin_opened& out, base::writer& problem ) {
	library_facts facts;
	bool plain = library_plain ( path );

	out = plugin_opened { };

	if ( exports_read ( path, facts ) && ( !facts.library || !facts.fits || ( !facts.main && !facts.descriptor ) ) ) {
		exports_reason ( facts, problem );
		out.foreign = plain;

		return false;
	}

	base::writer shadow;

	if ( !library_shadow ( path, shadow ) ) {
		base::writer root;

		library_root ( root );
		problem.add ( "the plugin could not be copied into " ).add ( root.get ( ) ).add ( " before loading it" );

		return false;
	}

	void* library = library_open ( path, shadow.get ( ) );

	if ( !library ) {
		library_close ( nullptr, shadow.get ( ) );
		problem.add ( "the file could not be loaded as a plugin for this system; a library it needs may be missing" );

		return false;
	}

	slate_plugin_main_type entry = reinterpret_cast < slate_plugin_main_type > ( library_find ( library, exports_main_name ) );
	const slate_descriptor* descriptor = static_cast < const slate_descriptor* > ( library_find ( library, exports_descriptor_name ) );

	if ( !entry && !descriptor ) {
		library_close ( library, shadow.get ( ) );
		problem.add ( "not a Slate plugin: the library exports neither slate_plugin_main nor slate_plugin_descriptor" );
		out.foreign = plain;

		return false;
	}

	out.library = library;
	out.shadow = base::text ( shadow.get ( ) );

	if ( entry ) {
		plugin_start start;
		uint32_t signal = 0;

		start.entry = entry;

		if ( !guard_run ( plugin_start_call, &start, signal ) ) {
			problem.add ( "the plugin crashed while starting (" ).hex ( signal, 8 ).add ( ")" );
			plugin_shut ( out );

			return false;
		}

		if ( !start.table ) {
			problem.add ( "the plugin returned no description" );
			plugin_shut ( out );

			return false;
		}

		out.table = start.table;
		out.version = start.table->version;
	}

	if ( out.table && out.table->version >= 2 && out.table->version <= SLATE_PLUGIN_VERSION && out.table->descriptor )
		descriptor = out.table->descriptor;

	out.descriptor = descriptor;

	if ( !out.table && descriptor )
		out.version = descriptor->version;

	return true;
}

void plugins::plugin_shut ( plugin_opened& opened ) {
	library_close ( opened.library, opened.shadow.get ( ) );
	opened = plugin_opened { };
}

bool plugins::plugin_owns ( int32_t self, const char* action ) {
	if ( self < 0 || self >= plugins_now.loaded.count ( ) || !action )
		return false;

	for ( const base::text& each : plugins_now.loaded [ self ].owned )
		if ( each.is ( action ) )
			return true;

	return false;
}

bool plugins::plugin_check ( const plugin_opened& opened, int32_t self, base::writer& problem ) {
	const slate_plugin* table = opened.table;

	if ( opened.version < SLATE_PLUGIN_OLDEST || opened.version > SLATE_PLUGIN_VERSION ) {
		problem.add ( "the plugin was built for version " ).number ( opened.version ).add ( " of the plugin interface; Slate reads versions " ).number ( SLATE_PLUGIN_OLDEST ).add ( " to " ).number ( SLATE_PLUGIN_VERSION );

		return false;
	}

	const char* name = table ? table->name : opened.descriptor ? opened.descriptor->name : nullptr;

	if ( !name || !name [ 0 ] ) {
		problem.add ( "the plugin returned no description" );

		return false;
	}

	int32_t other = plugin_find ( name );

	if ( other >= 0 && other != self ) {
		problem.add ( "a plugin named " ).add ( name ).add ( " is already loaded" );

		return false;
	}

	if ( opened.descriptor && !command_check ( opened.descriptor, name, self, problem ) )
		return false;

	if ( !table )
		return true;

	if ( table->effect_count < 0 || table->effect_count > 64 || table->action_count < 0 || table->action_count > 64 || ( table->effect_count > 0 && !table->effects ) || ( table->action_count > 0 && !table->actions ) ) {
		problem.add ( "the plugin's lists are not valid" );

		return false;
	}

	for ( int32_t i = 0; i < table->effect_count; i++ ) {
		const slate_effect& one = table->effects [ i ];

		if ( !one.name || !one.render || one.param_count < 0 || one.param_count > fx::param_room || ( one.param_count > 0 && !one.params ) ) {
			problem.add ( "effect " ).number ( i + 1 ).add ( " is missing its name or render function, or has more than 8 settings" );

			return false;
		}

		const fx::kind* known = fx::catalog_find ( one.name );

		if ( known && ( self < 0 || known->plugin != self ) ) {
			problem.add ( "an effect named " ).add ( one.name ).add ( " already exists" );

			return false;
		}

		base::writer shade_error;

		if ( one.shade && one.shade [ 0 ] && !plugin_shade_check ( one.shade, shade_error ) ) {
			problem.add ( "the GPU shader of effect " ).add ( one.name ).add ( " does not compile: " ).add ( shade_error.get ( ) );

			return false;
		}
	}

	if ( table->importer_count < 0 || table->importer_count > 16 || ( table->importer_count > 0 && !table->importers ) ) {
		problem.add ( "the plugin's list of importers is not valid" );

		return false;
	}

	for ( int32_t i = 0; i < table->importer_count; i++ ) {
		const slate_importer& one = table->importers [ i ];

		if ( !one.name || !one.probe || !one.measure || !one.decode ) {
			problem.add ( "importer " ).number ( i + 1 ).add ( " is missing its name or one of probe, measure and decode" );

			return false;
		}
	}

	if ( table->panel_count < 0 || table->panel_count > 16 || ( table->panel_count > 0 && !table->panels ) ) {
		problem.add ( "the plugin's list of panels is not valid" );

		return false;
	}

	for ( int32_t i = 0; i < table->panel_count; i++ ) {
		const slate_panel& one = table->panels [ i ];

		if ( !one.name || !one.name [ 0 ] || !one.draw ) {
			problem.add ( "panel " ).number ( i + 1 ).add ( " is missing its name or draw function" );

			return false;
		}

		int32_t at = panel_find ( one.name );

		if ( at >= 0 && ( self < 0 || panels_now.entries [ at ].plugin != self ) ) {
			problem.add ( "a panel named " ).add ( one.name ).add ( " already exists" );

			return false;
		}
	}

	if ( table->movie_importer_count < 0 || table->movie_importer_count > 16 || ( table->movie_importer_count > 0 && !table->movie_importers ) ) {
		problem.add ( "the plugin's list of movie importers is not valid" );

		return false;
	}

	for ( int32_t i = 0; i < table->movie_importer_count; i++ ) {
		const slate_movie_importer& one = table->movie_importers [ i ];

		if ( !one.name || !one.probe || !one.measure || !one.decode ) {
			problem.add ( "movie importer " ).number ( i + 1 ).add ( " is missing its name or one of probe, measure and decode" );

			return false;
		}
	}

	if ( table->exporter_count < 0 || table->exporter_count > 16 || ( table->exporter_count > 0 && !table->exporters ) ) {
		problem.add ( "the plugin's list of exporters is not valid" );

		return false;
	}

	for ( int32_t i = 0; i < table->exporter_count; i++ ) {
		const slate_exporter& one = table->exporters [ i ];
		int32_t other_plugin = -1;
		int32_t other_part = -1;

		if ( !one.name || !one.name [ 0 ] || !one.frame || !one.ending || one.ending [ 0 ] != '.' || !one.ending [ 1 ] ) {
			problem.add ( "exporter " ).number ( i + 1 ).add ( " is missing its name, its frame function or a file ending such as .ppm" );

			return false;
		}

		if ( exporter_find ( one.name, other_plugin, other_part ) && ( self < 0 || other_plugin != self ) ) {
			problem.add ( "an exporter named " ).add ( one.name ).add ( " already exists" );

			return false;
		}
	}

	if ( table->layer_type_count < 0 || table->layer_type_count > 16 || ( table->layer_type_count > 0 && !table->layer_types ) ) {
		problem.add ( "the plugin's list of layer types is not valid" );

		return false;
	}

	for ( int32_t i = 0; i < table->layer_type_count; i++ ) {
		const slate_layer_type& one = table->layer_types [ i ];

		if ( !one.name || !one.name [ 0 ] || !one.effect || !one.effect [ 0 ] ) {
			problem.add ( "layer type " ).number ( i + 1 ).add ( " is missing its name or effect" );

			return false;
		}
	}

	if ( table->tool_count < 0 || table->tool_count > 16 || ( table->tool_count > 0 && !table->tools ) ) {
		problem.add ( "the plugin's list of tools is not valid" );

		return false;
	}

	for ( int32_t i = 0; i < table->tool_count; i++ ) {
		const slate_tool& one = table->tools [ i ];

		if ( !one.name || !one.name [ 0 ] || !one.use ) {
			problem.add ( "tool " ).number ( i + 1 ).add ( " is missing its name or use function" );

			return false;
		}

		int32_t at = tool_find ( one.name );

		if ( at >= 0 && ( self < 0 || tools_now.entries [ at ].plugin != self ) ) {
			problem.add ( "a tool named " ).add ( one.name ).add ( " already exists" );

			return false;
		}
	}

	if ( table->menu_item_count < 0 || table->menu_item_count > 32 || ( table->menu_item_count > 0 && !table->menu_items ) ) {
		problem.add ( "the plugin's list of menu items is not valid" );

		return false;
	}

	for ( int32_t i = 0; i < table->menu_item_count; i++ ) {
		const slate_menu_item& one = table->menu_items [ i ];

		if ( !one.name || !one.name [ 0 ] || !one.action || !one.action [ 0 ] || !menu_place ( one.menu ) ) {
			problem.add ( "menu item " ).number ( i + 1 ).add ( " needs a name, an action and one of Slate's menus" );

			return false;
		}

		if ( menu_action ( one.name ) && !plugin_owns ( self, one.name ) ) {
			problem.add ( "an action named " ).add ( one.name ).add ( " already exists" );

			return false;
		}
	}

	for ( int32_t i = 0; i < table->action_count; i++ ) {
		const slate_action& one = table->actions [ i ];

		if ( !one.name || !one.run || one.argument_count < 0 || one.argument_count > 12 || ( one.argument_count > 0 && !one.arguments ) ) {
			problem.add ( "action " ).number ( i + 1 ).add ( " is missing its name or run function" );

			return false;
		}

		if ( actions::registry_find ( one.name ) && !plugin_owns ( self, one.name ) ) {
			problem.add ( "an action named " ).add ( one.name ).add ( " already exists" );

			return false;
		}
	}

	return true;
}

void plugins::plugin_adopt ( int32_t index, plugin_opened& opened ) {
	plugin_record& record = plugins_now.loaded [ index ];
	const char* name = opened.table ? opened.table->name : opened.descriptor->name;
	const char* about = opened.table ? opened.table->about : opened.descriptor->comment;

	record.name = base::text ( name );
	record.about = base::text ( about ? about : "" );
	record.library = opened.library;
	record.table = opened.table;
	record.descriptor = opened.descriptor;
	record.shadow = opened.shadow;
	record.version = opened.version;
	record.built = host::file_stamp ( record.path.get ( ) );
	record.sleeping = false;
	record.problem = base::text ( "" );
	opened = plugin_opened { };
	command_keep ( index );
}

void plugins::plugin_own ( int32_t index, const char* action ) {
	if ( plugin_owns ( index, action ) )
		return;

	plugins_now.loaded [ index ].owned.push ( base::text ( action ) );
}

void plugins::plugin_attach ( int32_t index ) {
	const slate_plugin* table = plugins_now.loaded [ index ].table;

	if ( table ) {
		plugin_record& record = plugins_now.loaded [ index ];

		record.effects = table->effect_count;
		record.actions = table->action_count;
		record.importers = table->importer_count;
		record.panels = table->panel_count;
		record.exporters = table->exporter_count;
		record.movie_importers = table->movie_importer_count;
		record.tools = table->tool_count;
		record.menu_items = 0;
		record.layer_types = 0;

		for ( int32_t i = 0; i < table->effect_count; i++ )
			plugin_effect_add ( index, i );

		for ( int32_t i = 0; i < table->action_count; i++ )
			plugin_action_add ( index, i );

		for ( int32_t i = 0; i < table->panel_count; i++ )
			panel_add_native ( index, i );

		for ( int32_t i = 0; i < table->tool_count; i++ )
			tool_add_native ( index, i );

		for ( int32_t i = 0; i < table->layer_type_count; i++ ) {
			base::writer wrong;
			base::writer action;
			const slate_layer_type& one = table->layer_types [ i ];
			const char* text = one.settings && one.settings [ 0 ] ? one.settings : "{}";
			base::json settings;

			base::json_parse ( text, base::length ( text ), settings );
			action.add ( "layer_add_" ).add ( one.name );

			if ( layer_type_add ( index, one.name, one.title, one.about, one.effect, settings, wrong ) ) {
				plugins_now.loaded [ index ].layer_types++;
				plugin_own ( index, action.get ( ) );
			} else {
				plugins_now.loaded [ index ].problem = base::text ( wrong.get ( ) );
			}
		}

		for ( int32_t i = 0; i < table->menu_item_count; i++ ) {
			base::writer wrong;

			if ( menu_add_native ( index, i, wrong ) ) {
				plugins_now.loaded [ index ].menu_items++;
				plugin_own ( index, table->menu_items [ i ].name );
			} else {
				plugins_now.loaded [ index ].problem = base::text ( wrong.get ( ) );
			}
		}
	}

	command_attach ( index );
}

void plugins::plugin_skip ( const char* path, const char* reason ) {
	int32_t cut = -1;

	for ( int32_t i = 0; path [ i ]; i++ )
		if ( path [ i ] == '/' || path [ i ] == '\\' )
			cut = i;

	plugin_record* found = nullptr;

	for ( plugin_record& each : plugins_now.skipped )
		if ( each.path.is ( path ) )
			found = &each;

	if ( !found ) {
		found = &plugins_now.skipped.emplace ( );
		found->path = base::text ( path );
		found->name = base::text ( path + cut + 1 );
	}

	found->problem = base::text ( reason );
	found->enabled = false;
	plugins_now.log.add ( path + cut + 1 ).add ( ": skipped, " ).add ( reason ).letter ( '\n' );
}

void plugins::plugin_unskip ( const char* path ) {
	for ( int32_t i = 0; i < plugins_now.skipped.count ( ); i++ ) {
		if ( plugins_now.skipped [ i ].path.is ( path ) ) {
			plugins_now.skipped.remove_at ( i );

			return;
		}
	}
}

bool plugins::plugin_load ( const char* path, base::writer& problem ) {
	plugin_host_fill ( );
	fx::catalog_fill ( );
	actions::registry_fill ( );

	for ( const plugin_record& each : plugins_now.loaded )
		if ( each.path.is ( path ) )
			return true;

	if ( script_folder ( path ) )
		return script_plugin_load ( path, problem );

	if ( !plugin_ending ( path ) ) {
		problem.add ( "plugins are " ).add ( library_endings ( ) ).add ( " files, or folders with a plugin.json" );

		return false;
	}

	if ( !host::file_exists ( path ) ) {
		problem.add ( "no file at " ).add ( path );

		return false;
	}

	plugin_opened opened;

	if ( !plugin_open ( path, opened, problem ) ) {
		if ( opened.foreign )
			plugin_skip ( path, problem.get ( ) );

		return false;
	}

	if ( !plugin_check ( opened, -1, problem ) ) {
		plugin_shut ( opened );

		return false;
	}

	plugins_now.loaded.emplace ( ).path = base::text ( path );

	int32_t index = plugins_now.loaded.count ( ) - 1;
	int32_t answer = SLATE_PLUGIN_KEEP;

	plugin_adopt ( index, opened );

	if ( !command_init ( index, answer, problem ) || answer == SLATE_PLUGIN_SKIP ) {
		bool declined = problem.size ( ) == 0;
		plugin_record& record = plugins_now.loaded [ index ];

		if ( declined )
			problem.add ( "the plugin declined to load: its init returned SLATE_PLUGIN_SKIP" );

		library_close ( record.library, record.shadow.get ( ) );

		if ( index == plugins_now.loaded.count ( ) - 1 ) {
			plugins_now.loaded.pop ( );
		} else {
			record = plugin_record { };
			record.enabled = false;
		}

		if ( declined )
			plugin_skip ( path, problem.get ( ) );

		return false;
	}

	plugins_now.loaded [ index ].answer = answer;
	plugin_attach ( index );
	plugin_unskip ( path );

	if ( answer == SLATE_PLUGIN_OK && command_lazy ( index ) )
		reload_sleep ( index );

	return true;
}

bool plugins::plugin_known ( const char* path ) {
	for ( const plugin_record& each : plugins_now.failed )
		if ( each.path.is ( path ) )
			return true;

	for ( const plugin_record& each : plugins_now.skipped )
		if ( each.path.is ( path ) )
			return true;

	return false;
}

void plugins::plugin_scan ( const char* folder ) {
	base::list < host::folder_entry > entries;

	if ( !folder || !folder [ 0 ] || !host::list_folder ( folder, entries ) )
		return;

	for ( const host::folder_entry& each : entries ) {
		base::writer path;
		base::writer problem;

		path.add ( folder ).letter ( '/' ).add ( each.name.get ( ) );

		if ( each.folder ? !script_folder ( path.get ( ) ) : !plugin_ending ( each.name.get ( ) ) )
			continue;

		if ( plugin_known ( path.get ( ) ) || plugin_load ( path.get ( ), problem ) || plugin_known ( path.get ( ) ) )
			continue;

		plugin_record& failed = plugins_now.failed.emplace ( );

		failed.path = base::text ( path.get ( ) );
		failed.name = base::text ( each.name.get ( ) );
		failed.problem = base::text ( problem.get ( ) );
		failed.enabled = false;
	}
}

void plugins::plugin_scan_defaults ( ) {
	if ( plugins_now.scanned )
		return;

	plugins_now.scanned = true;

	base::writer self;
	base::writer folder;

	if ( !host::process_self ( self ) )
		return;

	const char* path = self.get ( );
	int32_t cut = -1;

	for ( int32_t i = 0; path [ i ]; i++ )
		if ( path [ i ] == '/' || path [ i ] == '\\' )
			cut = i;

	if ( cut < 0 )
		return;

	folder.add ( path, cut ).add ( "/plugins" );
	plugin_scan ( folder.get ( ) );
}

void plugins::plugin_scan_user ( const char* folder ) {
	base::writer place;

	if ( !folder || !folder [ 0 ] )
		return;

	place.add ( folder ).add ( "/plugins" );
	plugin_scan ( place.get ( ) );
}

void plugins::plugin_scan_beside ( const char* file ) {
	base::writer folder;
	int32_t cut = -1;

	for ( int32_t i = 0; file && file [ i ]; i++ )
		if ( file [ i ] == '/' || file [ i ] == '\\' )
			cut = i;

	if ( cut > 0 )
		folder.add ( file, cut ).add ( "/plugins" );
	else
		folder.add ( "plugins" );

	plugin_scan ( folder.get ( ) );
}