#include "studio/script_ui_actions/script_ui_actions.h"
#include "studio/script_folders/script_folders.h"
#include "studio/workspaces/workspaces.h"
#include "studio/frame/frame.h"
#include "workbench/views/scripts/scripts.h"
#include "actions/registry/registry.h"
#include "script/js_builtins/js_builtins.h"
#include "comp/project/project.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool studio::script_ui_window_arg ( const base::json& args, script_ui_window& out, base::writer& error ) {
	const char* key = base::json_text ( args, "window", "" );
	const base::json* given = base::json_find ( args, "window" );
	base::writer number;

	if ( given && given->kind == base::json_kind::NUMBER ) {
		number.number ( static_cast < int64_t > ( given->number ) );
		key = number.get ( );
	}

	if ( script_ui_window_find ( key, out ) )
		return true;

	error.add ( key [ 0 ] ? "no script window is called '" : "no script window is open" ).add ( key ).add ( key [ 0 ] ? "'" : "" );

	return false;
}

bool studio::script_ui_control_arg ( const base::json& args, const script_ui_window& window, int32_t& out, base::writer& error ) {
	const char* key = base::json_text ( args, "control", "" );

	out = script_ui_control_find ( window, key );

	if ( out >= 0 ) {
		script_ui_now.picked_root = window.root.ref;
		script_ui_now.picked_control = out;
		script_ui_now.picked_selected = comp::project_now.selected;

		return true;
	}

	error.add ( "the window '" ).add ( window.title.get ( ) ).add ( "' has no control '" ).add ( key ).add ( "'; give its name, its text or #id from scriptui_list" );

	return false;
}

void studio::script_ui_report ( base::json& result ) {
	script_ui_describe ( result );

	int32_t open = 0;

	for ( const script_ui_run& each : script_ui_now.runs )
		open += each.used ? 1 : 0;

	base::json_put ( result, "runs", static_cast < double > ( open ) );
}

bool studio::scriptui_list_action ( const base::json& args, base::json& result, base::writer& error ) {
	script_ui_report ( result );

	return true;
}

bool studio::scriptui_press_action ( const base::json& args, base::json& result, base::writer& error ) {
	script_ui_window window;
	int32_t control = -1;

	if ( !script_ui_window_arg ( args, window, error ) || !script_ui_control_arg ( args, window, control, error ) )
		return false;

	int32_t before = workbench::scripts_now.output.size ( );
	bool accepted = script_ui_event ( window, control, "press", script::make_undefined ( ) );
	base::writer printed;

	base::json_put ( result, "accepted", accepted );

	if ( workbench::scripts_now.output.size ( ) > before )
		printed.add ( workbench::scripts_now.output.get ( ) + before, workbench::scripts_now.output.size ( ) - before );

	base::json_put ( result, "output", printed.size ( ) ? printed.get ( ) : "" );
	script_ui_report ( result );

	return true;
}

bool studio::scriptui_set_action ( const base::json& args, base::json& result, base::writer& error ) {
	script_ui_window window;
	int32_t control = -1;
	const base::json* given = base::json_find ( args, "value" );

	if ( !script_ui_window_arg ( args, window, error ) || !script_ui_control_arg ( args, window, control, error ) )
		return false;

	if ( !given ) {
		error.add ( "give a value: text for text fields, true or false for checkboxes, a number for sliders, an item's index or text for lists" );

		return false;
	}

	script_ui_run& run = script_ui_now.runs [ window.run ];
	script::value data = script::make_undefined ( );

	if ( given->kind == base::json_kind::NUMBER )
		data = script::js_number_value ( given->number );
	else if ( given->kind == base::json_kind::FLAG )
		data = script::make_bool ( given->flag );
	else
		data = script::make_text ( run.memory, given->string.get ( ) ? given->string.get ( ) : "" );

	int32_t before = workbench::scripts_now.output.size ( );
	bool accepted = script_ui_event ( window, control, "set", data );
	base::writer printed;

	base::json_put ( result, "accepted", accepted );

	if ( workbench::scripts_now.output.size ( ) > before )
		printed.add ( workbench::scripts_now.output.get ( ) + before, workbench::scripts_now.output.size ( ) - before );

	base::json_put ( result, "output", printed.size ( ) ? printed.get ( ) : "" );
	script_ui_report ( result );

	return true;
}

bool studio::scriptui_close_action ( const base::json& args, base::json& result, base::writer& error ) {
	script_ui_window window;
	const base::json* given = base::json_find ( args, "result" );

	if ( !script_ui_window_arg ( args, window, error ) )
		return false;

	int32_t before = workbench::scripts_now.output.size ( );
	script::value answer = given && given->kind == base::json_kind::NUMBER ? script::js_number_value ( given->number ) : script::make_undefined ( );

	if ( !script_ui_close ( window, answer ) ) {
		error.add ( "the window '" ).add ( window.title.get ( ) ).add ( "' would not close; its onClose returned false" );

		return false;
	}

	base::writer printed;

	if ( workbench::scripts_now.output.size ( ) > before )
		printed.add ( workbench::scripts_now.output.get ( ) + before, workbench::scripts_now.output.size ( ) - before );

	base::json_put ( result, "output", printed.size ( ) ? printed.get ( ) : "" );
	script_ui_report ( result );

	return true;
}

bool studio::scriptui_panel_action ( const base::json& args, base::json& result, base::writer& error ) {
	const char* name = base::json_text ( args, "name", "" );
	const char* folder = base::json_text ( args, "folder", "" );
	bool known = false;
	base::writer path;
	base::writer title;

	if ( folder [ 0 ] || !script_folders_now.open )
		script_folders_open ( folder );

	for ( const base::text& each : script_folders_now.panels )
		known = known || each.is ( name );

	if ( !known ) {
		error.add ( "the ScriptUI Panels folder has no script '" ).add ( name ).add ( "'" );

		return false;
	}

	path.add ( script_folders_now.root.get ( ) ).add ( "/ScriptUI Panels/" ).add ( name );

	for ( int32_t i = 0; name [ i ] && !( name [ i ] == '.' && base::find ( name + i + 1, "." ) < 0 ); i++ )
		title.letter ( name [ i ] );

	script_ui_now.docking = base::text ( title.get ( ) );

	script::run_report report;
	bool ran = script::run_file ( path.get ( ), 0, report );

	script_ui_now.docking = base::text ( );
	workbench::scripts_start ( );
	workbench::scripts_now.output.clear ( );
	workbench::scripts_now.output.add ( report.output.size ( ) ? report.output.get ( ) : "" );

	if ( !ran )
		workbench::scripts_now.output.add ( report.error.size ( ) ? report.error.get ( ) : "the script failed" );

	workbench::scripts_now.ran = true;
	workbench::scripts_now.failed = !ran;

	base::json_put ( result, "ran", ran );
	base::json_put ( result, "open", report.kept );
	base::json_put ( result, "output", report.output.size ( ) ? report.output.get ( ) : "" );

	if ( !ran )
		base::json_put ( result, "error", report.error.size ( ) ? report.error.get ( ) : "the script failed" );

	script_ui_report ( result );

	return true;
}

bool studio::scriptui_view_action ( const base::json& args, base::json& result, base::writer& error ) {
	dock_slot slot = dock_slot::RIGHT;

	if ( base::json_find ( args, "slot" ) && !dock_slot_named ( base::json_text ( args, "slot", "" ), slot ) ) {
		error.add ( "slot must be left, right or bottom" );

		return false;
	}

	workspace_place ( frame_now.active, slot, view_kind::SCRIPT_PANELS );
	script_ui_report ( result );

	return true;
}

void studio::script_ui_actions_add ( ) {
	script_ui_start ( );

	actions::action& list = actions::registry_add ( "scriptui_list", "Script windows", "Window", "Lists the windows, dialogs and panels JavaScript scripts opened with ScriptUI, with every control's kind, name, text, value and place.", scriptui_list_action, false );

	list.group = "Script panels";

	actions::action& press = actions::registry_add ( "scriptui_press", "Press a script control", "Window", "Clicks a button, checkbox or radio button in a script window, the same as clicking it in the Script panels view, and runs its onClick. Pressing a dialog's OK or Cancel closes it and lets the script go on.", scriptui_press_action, false );

	press.group = "Script panels";
	actions::with_text ( press, "window", false, "The window's title or its number in scriptui_list, from 1; the first window when left out" );
	actions::with_text ( press, "control", true, "The control's name, its text, or #id from scriptui_list" );

	actions::action& set = actions::registry_add ( "scriptui_set", "Set a script control", "Window", "Types into a text field, moves a slider, ticks a checkbox or picks a list item in a script window, and runs its onChanging and onChange, the same as doing it by hand.", scriptui_set_action, false );

	set.group = "Script panels";
	actions::with_text ( set, "window", false, "The window's title or its number in scriptui_list, from 1; the first window when left out" );
	actions::with_text ( set, "control", true, "The control's name, its text, or #id from scriptui_list" );
	actions::with_text ( set, "value", true, "Text for text fields, true or false for checkboxes and radio buttons, a number for sliders and progress bars, an item's index from 0 or its text for lists" );

	actions::action& close = actions::registry_add ( "scriptui_close", "Close a script window", "Window", "Closes a script window, dialog or panel and runs its onClose. A dialog's show() gives the result, 2 when left out, and the script goes on.", scriptui_close_action, false );

	close.group = "Script panels";
	actions::with_text ( close, "window", false, "The window's title or its number in scriptui_list, from 1; the first window when left out" );
	actions::with_number ( close, "result", false, "What a dialog's show() returns; 2 (cancel) when left out" );

	actions::action& panel = actions::registry_add ( "scriptui_panel", "Open a script panel", "Window", "Runs a script from the ScriptUI Panels folder inside the Scripts folder as a dockable panel: the script's this is a Panel it builds into, shown as a tab in the Script panels view.", scriptui_panel_action, false );

	panel.group = "Script panels";
	actions::with_text ( panel, "name", true, "The script's file name, such as Renamer.jsx" );
	actions::with_text ( panel, "folder", false, "A Scripts folder to use instead of the one in Slate's user folder" );

	actions::action& view = actions::registry_add ( "scriptui_view", "Script panels", "Window", "Shows the Script panels view, where ScriptUI windows, dialogs and panels from JavaScript scripts open as tabs.", scriptui_view_action, false );

	view.group = "Script panels";
	actions::with_text ( view, "slot", false, "left, right or bottom; right when left out" );
}