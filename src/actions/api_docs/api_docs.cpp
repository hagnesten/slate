#include "actions/api_docs/api_docs.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

void actions::api_docs_cell ( base::writer& out, const char* text ) {
	char one [ 2 ] = { 0, 0 };

	for ( const char* at = text ? text : ""; *at; at++ ) {
		if ( *at == '|' ) {
			out.add ( "\\|" );
		} else if ( *at == '\n' ) {
			out.add ( " " );
		} else {
			one [ 0 ] = *at;
			out.add ( one );
		}
	}
}

const char* actions::api_docs_kind ( arg_kind kind ) {
	if ( kind == arg_kind::NUMBER )
		return "number";

	if ( kind == arg_kind::FLAG )
		return "true or false";

	return "text";
}

void actions::api_docs_action ( base::writer& out, const action& one ) {
	out.add ( "### `" ).add ( one.name ).add ( "`\n\n" );
	out.add ( "**" ).add ( one.title ? one.title : one.name ).add ( "**. " ).add ( one.about ? one.about : "" ).add ( "\n\n" );
	out.add ( "- MCP tool: `slate_" ).add ( one.name ).add ( "`\n" );
	out.add ( "- " ).add ( one.changes ? "Undo: one step, named after the action" : "Undo: not recorded" ).add ( "\n" );

	if ( one.keys )
		out.add ( "- Shortcut: " ).add ( one.keys ).add ( "\n" );

	out.add ( "\n" );

	if ( one.arg_count == 0 ) {
		out.add ( "Takes no arguments.\n\n" );

		return;
	}

	out.add ( "| Argument | Type | Required | Meaning |\n| --- | --- | --- | --- |\n" );

	for ( int32_t i = 0; i < one.arg_count; i++ ) {
		const arg& each = one.args [ i ];

		out.add ( "| `" ).add ( each.name ).add ( "` | " ).add ( api_docs_kind ( each.kind ) ).add ( " | " ).add ( each.required ? "yes" : "no" ).add ( " | " );
		api_docs_cell ( out, each.about );
		out.add ( " |\n" );
	}

	out.add ( "\n" );
}

void actions::api_docs_actions ( base::writer& out ) {
	base::list < const char* > menus;

	registry_fill ( );

	int32_t own = 0;

	for ( const action& each : registry_now ) {
		bool known = false;

		if ( each.from_plugin )
			continue;

		own++;

		for ( const char* menu : menus )
			known = known || base::equal ( menu, each.menu ? each.menu : "Other" );

		if ( !known )
			menus.push ( each.menu ? each.menu : "Other" );
	}

	out.add ( "# Slate actions\n\n" );
	out.add ( "Every operation in Slate is an action. The interface, Slate's command scripts, the MCP server and the scripting languages all call the same actions with the same arguments, so this list is the whole API. Generated from the program by `Slate --docs docs`; do not edit by hand.\n\n" );
	out.add ( "There are " ).number ( own ).add ( " actions.\n\n## Contents\n\n" );

	for ( const char* menu : menus ) {
		int32_t count = 0;

		for ( const action& each : registry_now )
			count += !each.from_plugin && base::equal ( each.menu ? each.menu : "Other", menu ) ? 1 : 0;

		base::writer anchor;

		for ( const char* at = menu; *at; at++ ) {
			char one [ 2 ] = { *at >= 'A' && *at <= 'Z' ? static_cast < char > ( *at + 32 ) : *at == ' ' ? '-' : *at, 0 };

			anchor.add ( one );
		}

		out.add ( "- [" ).add ( menu ).add ( "](#" ).add ( anchor.get ( ) ).add ( ") (" ).number ( count ).add ( ")\n" );
	}

	out.add ( "\n" );

	for ( const char* menu : menus ) {
		out.add ( "## " ).add ( menu ).add ( "\n\n" );

		for ( const action& each : registry_now )
			if ( !each.from_plugin && base::equal ( each.menu ? each.menu : "Other", menu ) )
				api_docs_action ( out, each );
	}
}

void actions::api_docs_shortcuts ( base::writer& out ) {
	registry_fill ( );
	out.add ( "# Keyboard shortcuts\n\n" );
	out.add ( "Every shortcut runs an action, listed with the action's name so it can also be called from a script or MCP. Generated from the program by `Slate --docs docs`; do not edit by hand.\n\n" );
	out.add ( "| Keys | Does | Action |\n| --- | --- | --- |\n" );

	for ( const action& each : registry_now ) {
		if ( !each.keys || each.from_plugin )
			continue;

		out.add ( "| " ).add ( each.keys ).add ( " | " );
		api_docs_cell ( out, each.title );
		out.add ( " | `" ).add ( each.name ).add ( "` |\n" );
	}
}

bool actions::api_docs_write ( const char* folder ) {
	base::writer api_folder;
	base::writer actions_path;
	base::writer keys_path;
	base::writer actions_text;
	base::writer keys_text;

	api_folder.add ( folder ).add ( "/api" );
	actions_path.add ( api_folder.get ( ) ).add ( "/actions.md" );
	keys_path.add ( folder ).add ( "/shortcuts.md" );
	api_docs_actions ( actions_text );
	api_docs_shortcuts ( keys_text );
	host::make_folder ( api_folder.get ( ) );

	return host::write_file ( actions_path.get ( ), actions_text.get ( ), actions_text.size ( ) ) && host::write_file ( keys_path.get ( ), keys_text.get ( ), keys_text.size ( ) );
}

bool actions::api_docs_same ( const char* path, const char* expected ) {
	base::list < uint8_t > bytes;
	int32_t at = 0;

	if ( !host::read_file ( path, bytes ) )
		return false;

	for ( uint8_t byte : bytes ) {
		if ( byte == '\r' )
			continue;

		if ( expected [ at ] != static_cast < char > ( byte ) )
			return false;

		at++;
	}

	return expected [ at ] == 0;
}