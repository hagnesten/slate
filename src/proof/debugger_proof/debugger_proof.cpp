#include "proof/debugger_proof/debugger_proof.h"
#include "workbench/views/scripts/scripts.h"
#include "studio/script_folders/script_folders.h"
#include "plugins/plugin_menus/plugin_menus.h"
#include "proof/matte_proof/matte_proof.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

bool proof::debug_call ( const char* name, const char* arguments, base::json& result ) {
	base::json args;
	base::writer error;

	result = base::json ( );

	if ( !base::json_parse ( arguments, static_cast < int32_t > ( base::length ( arguments ) ), args ) )
		return false;

	if ( actions::registry_call ( name, args, result, error ) )
		return true;

	error.add ( "\n" );
	host::print ( error.get ( ) );

	return false;
}

const char* proof::debug_variable ( const base::json& result, const char* name ) {
	const base::json* names = base::json_find ( result, "variables" );

	return names ? base::json_text ( *names, name, "" ) : "";
}

bool proof::scripts_debug_and_step ( ) {
	base::json r;
	int32_t held = comp::history_now.holding;

	comp::project_reset ( );

	bool first = debug_call ( "scripts_debug", "{\"language\": \"javascript\", \"breakpoints\": \"8\", \"text\": \"function square(n) {\\n  const out = n * n;\\n  return out;\\n}\\nlet total = 0;\\nlet i = 1;\\nwhile (i <= 3) {\\n  total += square(i);\\n  i++;\\n}\\nconsole.log('total', total);\"}", r ) && base::json_flag ( r, "paused", false ) && base::json_number ( r, "line", 0.0 ) == 8.0 && base::equal ( debug_variable ( r, "i" ), "1" ) && base::equal ( debug_variable ( r, "total" ), "0" );
	bool into = debug_call ( "scripts_step", "{\"mode\": \"into\"}", r ) && base::json_number ( r, "line", 0.0 ) == 2.0 && base::equal ( debug_variable ( r, "n" ), "1" );
	const base::json* calls = base::json_find ( r, "calls" );
	bool stacked = calls && calls->items.count ( ) == 2 && base::equal ( base::json_text ( calls->items [ 0 ], "function", "" ), "square" ) && base::json_number ( calls->items [ 1 ], "line", 0.0 ) == 8.0;
	bool changed = debug_call ( "scripts_console", "{\"text\": \"n = 5\"}", r ) && base::equal ( debug_variable ( r, "n" ), "5" );
	bool over = debug_call ( "scripts_step", "{\"mode\": \"over\"}", r ) && base::json_number ( r, "line", 0.0 ) == 3.0 && base::equal ( debug_variable ( r, "out" ), "25" );
	bool out = debug_call ( "scripts_step", "{\"mode\": \"out\"}", r ) && base::json_number ( r, "line", 0.0 ) == 8.0;
	bool again = debug_call ( "scripts_step", "{\"mode\": \"continue\"}", r ) && base::json_number ( r, "line", 0.0 ) == 8.0 && base::equal ( debug_variable ( r, "total" ), "25" ) && base::equal ( debug_variable ( r, "i" ), "2" );
	bool evaluated = debug_call ( "scripts_console", "{\"text\": \"total * 10\"}", r ) && base::find ( base::json_text ( r, "console", "" ), "250" ) >= 0;
	bool jumped = debug_call ( "scripts_console", "{\"text\": \"i = 3\"}", r ) && debug_call ( "scripts_break", "{\"line\": 11}", r );
	bool last = debug_call ( "scripts_step", "{\"mode\": \"continue\"}", r ) && base::json_number ( r, "line", 0.0 ) == 11.0 && base::equal ( debug_variable ( r, "total" ), "34" );
	bool done = debug_call ( "scripts_step", "{\"mode\": \"continue\"}", r ) && base::json_flag ( r, "finished", false ) && !base::json_flag ( r, "failed", true ) && base::find ( base::json_text ( r, "output", "" ), "total 34" ) >= 0;
	bool released = comp::history_now.holding == held;

	script::debug_stop ( );
	workbench::scripts_now.texts [ 2 ].breaks.clear ( );
	comp::project_reset ( );

	return first && into && stacked && changed && over && out && again && evaluated && jumped && last && done && released;
}

bool proof::scripts_folders_run_at_startup ( ) {
	base::writer root;
	base::writer startup;
	base::writer first;
	base::writer second;
	base::writer menu;
	base::writer loose;
	base::json r;
	base::writer call;

	comp::project_reset ( );
	temp_path ( "slate_proof_scripts", root );
	startup.add ( root.get ( ) ).add ( "/Startup" );
	first.add ( startup.get ( ) ).add ( "/a_first.js" );
	second.add ( startup.get ( ) ).add ( "/b_second.py" );
	menu.add ( root.get ( ) ).add ( "/titles.jsx" );
	loose.add ( root.get ( ) ).add ( "/loose.ssc" );
	host::make_folder ( root.get ( ) );
	host::make_folder ( startup.get ( ) );

	const char* js = "app.project.items.addComp('Booted', 320, 180, 1, 2, 24);\nconsole.log('first ran');";
	const char* py = "import slate\nprint('second sees', len(slate.comp_list()['compositions']))";
	const char* jsx = "console.log('titles ran', app.project.numItems);";
	const char* ssc = "print(\"loose ran\")";

	host::write_file ( first.get ( ), js, base::length ( js ) );
	host::write_file ( second.get ( ), py, base::length ( py ) );
	host::write_file ( menu.get ( ), jsx, base::length ( jsx ) );
	host::write_file ( loose.get ( ), ssc, base::length ( ssc ) );
	call.add ( "{\"folder\": \"" );

	for ( int32_t i = 0; root.get ( ) [ i ]; i++ )
		call.letter ( root.get ( ) [ i ] == '\\' ? '/' : root.get ( ) [ i ] );

	call.add ( "\"}" );

	bool started = debug_call ( "scripts_startup", call.get ( ), r ) && base::json_number ( r, "ran", 0.0 ) == 2.0 && base::json_number ( r, "failed", 1.0 ) == 0.0 && base::find ( base::json_text ( r, "output", "" ), "first ran" ) >= 0 && base::find ( base::json_text ( r, "output", "" ), "second sees 1" ) >= 0 && comp::project_find ( "Booted" ) != nullptr;
	const base::json* listed = base::json_find ( r, "scripts" );
	bool menued = listed && listed->items.count ( ) == 2 && listed->items [ 0 ].string.is ( "loose.ssc" ) && listed->items [ 1 ].string.is ( "titles.jsx" );
	const actions::action* item = actions::registry_find ( "scripts_folder_item_2" );
	bool placed = item && base::equal ( item->menu, "File" ) && base::equal ( item->group, "Scripts" ) && base::equal ( item->title, "titles.jsx" );
	bool picked = debug_call ( "scripts_menu_run", "{\"name\": \"titles.jsx\"}", r ) && base::json_flag ( r, "ran", false ) && base::find ( base::json_text ( r, "output", "" ), "titles ran 1" ) >= 0;
	base::writer direct;

	direct.add ( "{\"path\": \"" );

	for ( int32_t i = 0; loose.get ( ) [ i ]; i++ )
		direct.letter ( loose.get ( ) [ i ] == '\\' ? '/' : loose.get ( ) [ i ] );

	direct.add ( "\"}" );

	bool loosed = debug_call ( "scripts_run_file", direct.get ( ), r ) && base::find ( base::json_text ( r, "output", "" ), "loose ran" ) >= 0 && base::find ( workbench::scripts_now.output.get ( ), "loose ran" ) >= 0;
	bool refused = !debug_call ( "scripts_menu_run", "{\"name\": \"nothing.js\"}", r );

	host::remove_file ( first.get ( ) );
	host::remove_file ( second.get ( ) );
	host::remove_file ( menu.get ( ) );
	host::remove_file ( loose.get ( ) );
	plugins::menu_forget_script ( -2 );
	studio::script_folders_now = studio::script_folders_state ( );
	comp::project_reset ( );

	return started && menued && placed && picked && loosed && refused;
}

bool proof::scripts_debug_python_and_stop ( ) {
	base::json r;
	int32_t held = comp::history_now.holding;

	comp::project_reset ( );

	bool first = debug_call ( "scripts_debug", "{\"language\": \"python\", \"breakpoints\": \"2\", \"text\": \"def twice(x):\\n    y = x * 2\\n    return y\\ntotal = 0\\nfor k in range(3):\\n    total = total + twice(k)\\nprint('total', total)\"}", r ) && base::json_number ( r, "line", 0.0 ) == 2.0 && base::equal ( debug_variable ( r, "x" ), "0" );
	bool evaluated = debug_call ( "scripts_console", "{\"text\": \"x + 100\"}", r ) && base::find ( base::json_text ( r, "console", "" ), "100" ) >= 0;
	bool again = debug_call ( "scripts_step", "{\"mode\": \"continue\"}", r ) && base::json_number ( r, "line", 0.0 ) == 2.0 && base::equal ( debug_variable ( r, "x" ), "1" ) && base::equal ( debug_variable ( r, "total" ), "0" );
	bool stopped = debug_call ( "scripts_debug_stop", "{}", r ) && !base::json_flag ( r, "debugging", true ) && comp::history_now.holding == held;
	bool refused = !debug_call ( "scripts_step", "{\"mode\": \"over\"}", r );
	bool ssc = debug_call ( "scripts_debug", "{\"language\": \"ssc\", \"breakpoints\": \"\", \"text\": \"let a = 2\\nlet b = a * 3\\nprint(b)\"}", r ) && base::json_number ( r, "line", 0.0 ) == 1.0 && debug_call ( "scripts_step", "{\"mode\": \"over\"}", r ) && base::json_number ( r, "line", 0.0 ) == 2.0 && debug_call ( "scripts_step", "{\"mode\": \"continue\"}", r ) && base::json_flag ( r, "finished", false ) && base::find ( base::json_text ( r, "output", "" ), "6" ) >= 0;

	script::debug_stop ( );
	workbench::scripts_now.texts [ 0 ].breaks.clear ( );
	workbench::scripts_now.texts [ 1 ].breaks.clear ( );
	comp::project_reset ( );

	return first && evaluated && again && stopped && refused && ssc;
}