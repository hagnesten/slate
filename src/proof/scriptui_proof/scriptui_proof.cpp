#include "proof/scriptui_proof/scriptui_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "studio/script_ui/script_ui.h"
#include "studio/script_folders/script_folders.h"
#include "studio/workspaces/workspaces.h"
#include "studio/stage/stage.h"
#include "workbench/views/script_panel_view/script_panel_view.h"
#include "workbench/views/scripts/scripts.h"
#include "plugins/plugin_menus/plugin_menus.h"
#include "actions/registry/registry.h"
#include "script/runner/runner.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool proof::scriptui_call ( const char* name, const char* window, const char* control, const char* value, base::json& result ) {
	base::json args;
	base::writer error;

	args.kind = base::json_kind::OBJECT;
	result = base::json ( );

	if ( window )
		base::json_put ( args, "window", window );

	if ( control )
		base::json_put ( args, "control", control );

	if ( value )
		base::json_put ( args, "value", value );

	if ( actions::registry_call ( name, args, result, error ) )
		return true;

	base::writer said;

	said.add ( name ).add ( " failed: " ).add ( error.size ( ) ? error.get ( ) : "" ).add ( "\n" );
	host::print ( said.get ( ) );

	return false;
}

const base::json* proof::scriptui_control ( const base::json& listed, const char* name ) {
	const base::json* windows = base::json_find ( listed, "windows" );

	if ( !windows || windows->items.empty ( ) )
		return nullptr;

	const base::json* controls = base::json_find ( windows->items [ 0 ], "controls" );

	for ( int32_t i = 0; controls && i < controls->items.count ( ); i++ )
		if ( base::equal ( base::json_text ( controls->items [ i ], "name", "" ), name ) || base::equal ( base::json_text ( controls->items [ i ], "text", "" ), name ) )
			return &controls->items [ i ];

	return nullptr;
}

void proof::scriptui_frame ( draw::surface& page, float x, float y, bool pressed, bool released, double time ) {
	studio::pointer mouse;

	mouse.inside = true;
	mouse.x = x;
	mouse.y = y;
	mouse.down = pressed;
	mouse.pressed = pressed;
	mouse.released = released;
	studio::stage_begin ( page, mouse, time );
	workbench::script_panel_view ( draw::rect { 0.0f, 0.0f, 900.0f, 700.0f } );
	studio::stage_end ( );
}

void proof::scriptui_reset ( ) {
	for ( int32_t i = 0; i < studio::script_ui_most; i++ )
		studio::script_ui_release ( i );

	for ( int32_t i = 0; i < studio::workspace_count; i++ )
		studio::workspace_reset ( static_cast < studio::workspace > ( i ) );

	studio::script_ui_now.picked_root = nullptr;
	studio::script_ui_now.picked_control = -1;
	studio::script_ui_now.docking = base::text ( );
	workbench::script_panel_view_now = workbench::script_panel_view_state ( );
	workbench::scripts_now.output.clear ( );
}

bool proof::scriptui_runs_dialogs ( ) {
	comp::project_reset ( );
	scriptui_reset ( );

	const char* source =
		"const log = [];\n"
		"const dlg = new Window('dialog', 'Rename layers');\n"
		"dlg.alignChildren = ['fill', 'top'];\n"
		"const top = dlg.add('group');\n"
		"top.alignChildren = ['left', 'center'];\n"
		"top.add('statictext', undefined, 'Name:');\n"
		"const name = top.add('edittext', undefined, 'Layer');\n"
		"name.characters = 12;\n"
		"name.onChanging = () => log.push('changing ' + name.text);\n"
		"name.onChange = () => log.push('change ' + name.text);\n"
		"const opts = dlg.add('panel', undefined, 'Options');\n"
		"opts.alignChildren = 'left';\n"
		"const keep = opts.add('checkbox', undefined, 'Keep numbers');\n"
		"const a = opts.add('radiobutton', undefined, 'Prefix');\n"
		"const b = opts.add('radiobutton', undefined, 'Suffix');\n"
		"a.value = true;\n"
		"const amount = opts.add('slider', undefined, 10, 0, 50, { name: 'amount' });\n"
		"amount.onChange = () => log.push('amount ' + amount.value);\n"
		"const pick = opts.add('dropdownlist', undefined, ['Upper', 'Lower', 'Title'], { name: 'pick' });\n"
		"pick.selection = 0;\n"
		"pick.onChange = () => log.push('pick ' + pick.selection.text);\n"
		"const list = opts.add('listbox', undefined, ['One', 'Two', 'Three'], { name: 'list' });\n"
		"opts.add('progressbar', undefined, 25, 100);\n"
		"const row = dlg.add('group');\n"
		"row.alignment = 'right';\n"
		"row.add('button', undefined, 'OK', { name: 'ok' });\n"
		"row.add('button', undefined, 'Cancel', { name: 'cancel' });\n"
		"console.log('before', top.orientation, a.value, b.value);\n"
		"const answer = dlg.show();\n"
		"console.log('answer', answer, name.text, keep.value, b.value, a.value, amount.value, pick.selection.text, list.selection.text, log.join('|'));";
	script::run_report report;
	bool started = script::run_source ( script::language::JAVASCRIPT, source, "dialog.js", 0, report ) && report.kept && base::equal ( report.output.size ( ) ? report.output.get ( ) : "", "before row true false\n" );

	if ( !started ) {
		base::writer said;

		said.add ( "the dialog script did not wait: " ).add ( report.output.size ( ) ? report.output.get ( ) : "" ).add ( report.error.size ( ) ? report.error.get ( ) : "" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	base::json listed;

	scriptui_call ( "scriptui_list", nullptr, nullptr, nullptr, listed );

	const base::json* windows = base::json_find ( listed, "windows" );
	bool shown = windows && windows->items.count ( ) == 1 && base::equal ( base::json_text ( windows->items [ 0 ], "title", "" ), "Rename layers" ) && base::json_flag ( windows->items [ 0 ], "waiting", false );
	const base::json* ok = scriptui_control ( listed, "OK" );
	const base::json* cancel = scriptui_control ( listed, "Cancel" );
	const base::json* label = scriptui_control ( listed, "Name:" );
	const base::json* field = scriptui_control ( listed, "Layer" );
	const base::json* size = windows && !windows->items.empty ( ) ? base::json_find ( windows->items [ 0 ], "size" ) : nullptr;
	const base::json* ok_box = ok ? base::json_find ( *ok, "box" ) : nullptr;
	const base::json* cancel_box = cancel ? base::json_find ( *cancel, "box" ) : nullptr;
	const base::json* label_box = label ? base::json_find ( *label, "box" ) : nullptr;
	const base::json* field_box = field ? base::json_find ( *field, "box" ) : nullptr;
	bool laid = ok_box && cancel_box && label_box && field_box && size && size->items.count ( ) == 2;

	laid = laid && cancel_box->items [ 0 ].number == ok_box->items [ 0 ].number + ok_box->items [ 2 ].number + 10.0;
	laid = laid && cancel_box->items [ 0 ].number + cancel_box->items [ 2 ].number == size->items [ 0 ].number - 15.0;
	laid = laid && field_box->items [ 0 ].number == label_box->items [ 0 ].number + label_box->items [ 2 ].number + 10.0;
	laid = laid && field_box->items [ 2 ].number == 12.0 * 8.0 + 16.0 && label_box->items [ 0 ].number == 15.0;

	if ( !laid ) {
		base::writer text;

		base::json_write ( listed, text );
		host::print ( "the dialog's layout is off:\n" );
		host::print ( text.get ( ) );
		host::print ( "\n" );
	}

	bool driven = scriptui_call ( "scriptui_set", "Rename layers", "Layer", "Ann", listed );

	driven = scriptui_call ( "scriptui_press", "1", "Keep numbers", nullptr, listed ) && driven;
	driven = scriptui_call ( "scriptui_press", nullptr, "Suffix", nullptr, listed ) && driven;
	driven = scriptui_call ( "scriptui_set", nullptr, "amount", "30", listed ) && driven;
	driven = scriptui_call ( "scriptui_set", nullptr, "pick", "Title", listed ) && driven;
	driven = scriptui_call ( "scriptui_set", nullptr, "list", "1", listed ) && driven;

	const base::json* suffix = scriptui_control ( listed, "Suffix" );
	const base::json* prefix = scriptui_control ( listed, "Prefix" );
	bool radios = suffix && prefix && base::json_flag ( *suffix, "value", false ) && !base::json_flag ( *prefix, "value", true );

	driven = scriptui_call ( "scriptui_press", nullptr, "OK", nullptr, listed ) && driven;

	const char* printed = base::json_text ( listed, "output", "" );
	bool answered = base::equal ( printed, "answer 1 Ann true true false 30 Title Two changing Ann|change Ann|amount 30|pick Title\n" ) && base::json_number ( listed, "runs", 1.0 ) == 0.0;

	if ( !answered ) {
		base::writer said;

		said.add ( "the dialog answered: " ).add ( printed ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	script::run_report asked;
	bool confirmed = script::run_source ( script::language::JAVASCRIPT, "const sure = Window.confirm('Delete the take?', false, 'Check');\nconsole.log('confirmed', sure);", "confirm.js", 0, asked ) && asked.kept;

	confirmed = confirmed && scriptui_call ( "scriptui_press", "Check", "Yes", nullptr, listed ) && base::equal ( base::json_text ( listed, "output", "" ), "confirmed true\n" );

	script::run_report prompted;
	bool typed = script::run_source ( script::language::JAVASCRIPT, "const answer = Window.prompt('New name', 'Clip', 'Rename');\nconsole.log('prompted', answer);", "prompt.js", 0, prompted ) && prompted.kept;

	typed = typed && scriptui_call ( "scriptui_set", "Rename", "Clip", "Shot", listed ) && scriptui_call ( "scriptui_press", "Rename", "OK", nullptr, listed ) && base::equal ( base::json_text ( listed, "output", "" ), "prompted Shot\n" );

	script::run_report escaped;
	bool cancelled = script::run_source ( script::language::JAVASCRIPT, "const d = new Window('dialog', 'Escape');\nd.add('button', undefined, 'OK');\nd.add('button', undefined, 'Cancel');\nconsole.log('closed with', d.show());", "escape.js", 0, escaped ) && escaped.kept;

	cancelled = cancelled && scriptui_call ( "scriptui_close", "Escape", nullptr, nullptr, listed ) && base::equal ( base::json_text ( listed, "output", "" ), "closed with 2\n" );

	script::run_report clicked;
	bool drawn = script::run_source ( script::language::JAVASCRIPT, "const d = new Window('dialog { text: \"Click\", note: StaticText { text: \"Press OK\" }, ok: Button { text: \"OK\" } }');\nconsole.log('clicked', d.show(), d.ok.text);", "click.js", 0, clicked ) && clicked.kept;
	draw::surface page;
	float x = -1.0f;
	float y = -1.0f;

	draw::surface_size ( page, 900, 700 );
	studio::stage_forget ( );
	scriptui_frame ( page, -1.0f, -1.0f, false, false, 0.0 );
	scriptui_call ( "scriptui_list", nullptr, nullptr, nullptr, listed );

	const base::json* button = scriptui_control ( listed, "OK" );
	int32_t wanted = button ? static_cast < int32_t > ( base::json_number ( *button, "id", -1.0 ) ) : -1;

	for ( const workbench::script_panel_spot& each : workbench::script_panel_view_now.spots ) {
		if ( each.control != wanted )
			continue;

		x = each.area.x + each.area.w * 0.5f;
		y = each.area.y + each.area.h * 0.5f;
	}

	workbench::scripts_now.output.clear ( );
	scriptui_frame ( page, x, y, false, false, 0.1 );
	scriptui_frame ( page, x, y, true, false, 0.2 );
	scriptui_frame ( page, x, y, false, true, 0.3 );
	scriptui_frame ( page, x, y, false, false, 0.4 );
	drawn = drawn && x >= 0.0f && base::equal ( workbench::scripts_now.output.size ( ) ? workbench::scripts_now.output.get ( ) : "", "clicked 1 OK\n" );

	if ( !drawn )
		host::print ( "clicking OK in the Script panels view did not answer the dialog\n" );

	scriptui_reset ( );
	comp::project_reset ( );

	return started && shown && laid && driven && radios && answered && confirmed && typed && cancelled && drawn;
}

bool proof::scriptui_runs_palettes_and_panels ( ) {
	comp::project_reset ( );
	scriptui_reset ( );

	const char* source =
		"const pal = new Window(\"palette { text: 'Counter', label: StaticText { text: 'Clicks: 0', characters: 12 }, more: Button { text: 'More' }, row: Group { left: Button { text: 'Left' }, right: Button { text: 'Right' } } }\");\n"
		"let clicks = 0;\n"
		"pal.more.onClick = function () { clicks++; pal.label.text = 'Clicks: ' + clicks; slate.comp_create({ name: 'Made ' + clicks, width: 64, height: 64, duration: 1 }); };\n"
		"pal.row.left.onClick = () => new Window('dialog', 'Inner').show();\n"
		"pal.onClose = () => console.log('closed after', clicks);\n"
		"pal.show();\n"
		"console.log('palette open', pal instanceof Window, pal.row.orientation, pal.row.right.bounds.left > pal.row.left.bounds.left);";
	script::run_report report;
	bool opened = script::run_source ( script::language::JAVASCRIPT, source, "palette.js", 0, report ) && report.kept && base::equal ( report.output.size ( ) ? report.output.get ( ) : "", "palette open true row true\n" );

	if ( !opened ) {
		base::writer said;

		said.add ( "the palette did not stay open: " ).add ( report.output.size ( ) ? report.output.get ( ) : "" ).add ( report.error.size ( ) ? report.error.get ( ) : "" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	int32_t steps = comp::history_now.past.count ( );
	base::json listed;
	bool pressed = scriptui_call ( "scriptui_press", "Counter", "More", nullptr, listed ) && scriptui_call ( "scriptui_press", "Counter", "More", nullptr, listed );
	const base::json* label = scriptui_control ( listed, "Clicks: 2" );
	bool counted = pressed && label && comp::project_find ( "Made 2" ) && comp::history_now.past.count ( ) == steps + 2;
	bool undone = comp::history_undo ( ) && !comp::project_find ( "Made 2" ) && comp::project_find ( "Made 1" );

	workbench::scripts_now.output.clear ( );
	scriptui_call ( "scriptui_press", "Counter", "Left", nullptr, listed );

	bool refused = base::find ( workbench::scripts_now.output.size ( ) ? workbench::scripts_now.output.get ( ) : "", "waits for its answer only in the script's own lines" ) >= 0 && base::json_number ( listed, "runs", 0.0 ) == 1.0;
	bool closed = scriptui_call ( "scriptui_close", "Counter", nullptr, nullptr, listed ) && base::equal ( base::json_text ( listed, "output", "" ), "closed after 2\n" ) && base::json_number ( listed, "runs", 1.0 ) == 0.0;
	base::writer folder;
	base::writer panels;
	base::writer tool;

	temp_path ( "slate_scriptui", folder );
	panels.add ( folder.get ( ) ).add ( "/ScriptUI Panels" );
	tool.add ( panels.get ( ) ).add ( "/Tool.jsx" );
	host::make_folder ( folder.get ( ) );
	host::make_folder ( panels.get ( ) );

	const char* tool_source = "const panel = this instanceof Panel ? this : new Window('palette', 'Tool');\npanel.alignChildren = ['fill', 'top'];\npanel.add('statictext', undefined, 'Docked');\nconst go = panel.add('button', undefined, 'Go');\ngo.onClick = () => console.log('went', panel.text, go.size.width);\npanel.layout.layout(true);\nconsole.log('docked', this instanceof Panel, panel.text);";

	host::write_file ( tool.get ( ), tool_source, base::length ( tool_source ) );

	base::json args;
	base::json result;
	base::writer error;

	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "name", "Tool.jsx" );
	base::json_put ( args, "folder", folder.get ( ) );

	bool docked = actions::registry_call ( "scriptui_panel", args, result, error ) && base::json_flag ( result, "open", false ) && base::equal ( base::json_text ( result, "output", "" ), "docked true Tool\n" );
	studio::script_ui_window window;
	bool found = studio::script_ui_window_find ( "Tool", window );

	if ( found )
		studio::script_ui_fit ( window, 300.0f, 200.0f );

	bool went = found && scriptui_call ( "scriptui_press", "Tool", "Go", nullptr, listed ) && base::equal ( base::json_text ( listed, "output", "" ), "went Tool 280\n" );
	bool shut = scriptui_call ( "scriptui_close", "Tool", nullptr, nullptr, listed ) && base::json_number ( listed, "runs", 1.0 ) == 0.0;

	if ( !docked || !went ) {
		base::writer said;

		said.add ( "the docked panel printed: " ).add ( base::json_text ( result, "output", "" ) ).add ( " / " ).add ( base::json_text ( listed, "output", "" ) ).add ( error.size ( ) ? error.get ( ) : "" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	host::remove_file ( tool.get ( ) );
	plugins::menu_forget_script ( -2 );
	studio::script_folders_now = studio::script_folders_state ( );
	scriptui_reset ( );
	comp::project_reset ( );

	return opened && counted && undone && refused && closed && docked && went && shut;
}