#include "mcp/server/server.h"
#include "actions/registry/registry.h"
#include "studio/app/app.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

void mcp::server_tools ( base::json& result ) {
	base::json& tools = base::json_set ( result, "tools" );

	actions::registry_fill ( );
	tools.kind = base::json_kind::ARRAY;

	for ( const actions::action& each : actions::registry_now ) {
		base::json& tool = base::json_add ( tools );
		base::writer name;

		name.add ( "slate_" ).add ( each.name );
		base::json_put ( tool, "name", name.get ( ) );
		base::json_put ( tool, "title", each.title );
		base::json_put ( tool, "description", each.about );

		base::json& schema = base::json_set ( tool, "inputSchema" );

		base::json_put ( schema, "type", "object" );
		base::json_set ( schema, "properties" ).kind = base::json_kind::OBJECT;
		base::json_set ( schema, "required" ).kind = base::json_kind::ARRAY;

		for ( int32_t i = 0; i < each.arg_count; i++ ) {
			const actions::arg& wanted = each.args [ i ];
			base::json& made = base::json_set ( base::json_set ( schema, "properties" ), wanted.name );

			base::json_put ( made, "type", wanted.kind == actions::arg_kind::NUMBER ? "number" : wanted.kind == actions::arg_kind::FLAG ? "boolean" : "string" );
			base::json_put ( made, "description", wanted.about );

			if ( wanted.required ) {
				base::json& entry = base::json_add ( base::json_set ( schema, "required" ) );

				entry.kind = base::json_kind::STRING;
				entry.string = base::text ( wanted.name );
			}
		}
	}
}

void mcp::server_call ( const base::json& params, base::json& result ) {
	const base::json* given = base::json_find ( params, "arguments" );
	base::json args;
	base::json made;
	base::writer error;
	base::writer text;

	if ( given )
		args = *given;

	bool fine = actions::registry_call ( base::json_text ( params, "name", "" ), args, made, error );
	base::text picture ( base::json_text ( made, "image_png", "" ) );

	if ( !picture.empty ( ) )
		base::json_put ( made, "image_png", "attached as the next content block" );

	if ( fine )
		base::json_write ( made, text );
	else
		text.add ( error.get ( ) );

	base::json_put ( result, "isError", !fine );

	base::json& content = base::json_set ( result, "content" );
	base::json& part = base::json_add ( content );

	base::json_put ( part, "type", "text" );
	base::json_put ( part, "text", text.get ( ) );

	if ( !picture.empty ( ) ) {
		base::json& image = base::json_add ( content );

		base::json_put ( image, "type", "image" );
		base::json_put ( image, "data", picture.get ( ) );
		base::json_put ( image, "mimeType", "image/png" );
	}
}

bool mcp::server_refuse ( const char* line, int32_t size, const char* why, base::writer& reply ) {
	base::json request;
	base::json answer;

	if ( !base::json_parse ( line, size, request ) || !base::json_find ( request, "id" ) )
		return false;

	base::json_put ( answer, "jsonrpc", "2.0" );
	base::json_set ( answer, "id" ) = *base::json_find ( request, "id" );
	base::json_put ( base::json_set ( answer, "result" ), "isError", true );

	base::json& part = base::json_add ( base::json_set ( base::json_set ( answer, "result" ), "content" ) );

	base::json_put ( part, "type", "text" );
	base::json_put ( part, "text", why );
	base::json_write ( answer, reply );

	return true;
}

bool mcp::server_handle ( const char* line, int32_t size, base::writer& reply ) {
	base::json request;
	base::json answer;
	const base::json* id = nullptr;
	const base::json* params = nullptr;
	base::json none;

	none.kind = base::json_kind::OBJECT;
	base::json_put ( answer, "jsonrpc", "2.0" );

	if ( size >= 3 && static_cast < uint8_t > ( line [ 0 ] ) == 0xEF && static_cast < uint8_t > ( line [ 1 ] ) == 0xBB && static_cast < uint8_t > ( line [ 2 ] ) == 0xBF ) {
		line += 3;
		size -= 3;
	}

	if ( !base::json_parse ( line, size, request ) || request.kind != base::json_kind::OBJECT ) {
		base::json& error = base::json_set ( answer, "error" );

		base::json_set ( answer, "id" );
		base::json_put ( error, "code", -32700.0 );
		base::json_put ( error, "message", "Parse error" );
		base::json_write ( answer, reply );

		return true;
	}

	id = base::json_find ( request, "id" );
	params = base::json_find ( request, "params" );

	if ( !id )
		return false;

	base::json_set ( answer, "id" ) = *id;

	const char* method = base::json_text ( request, "method", "" );

	if ( base::equal ( method, "initialize" ) ) {
		base::json& result = base::json_set ( answer, "result" );

		base::json_put ( result, "protocolVersion", base::json_text ( params ? *params : none, "protocolVersion", "2025-06-18" ) );
		base::json_set ( base::json_set ( result, "capabilities" ), "tools" ).kind = base::json_kind::OBJECT;
		base::json_put ( base::json_set ( result, "serverInfo" ), "name", "slate" );
		base::json_put ( base::json_set ( result, "serverInfo" ), "version", studio::version );
	} else if ( base::equal ( method, "ping" ) ) {
		base::json_set ( answer, "result" ).kind = base::json_kind::OBJECT;
	} else if ( base::equal ( method, "tools/list" ) ) {
		server_tools ( base::json_set ( answer, "result" ) );
	} else if ( base::equal ( method, "tools/call" ) ) {
		server_call ( params ? *params : none, base::json_set ( answer, "result" ) );
	} else {
		base::json& error = base::json_set ( answer, "error" );
		base::writer message;

		base::json_put ( error, "code", -32601.0 );
		base::json_put ( error, "message", message.add ( "Method not found: " ).add ( method ).get ( ) );
	}

	base::json_write ( answer, reply );

	return true;
}

int32_t mcp::server_run ( ) {
	base::list < char > line;
	char block [ 4096 ];

	host::print_to_errors = true;

	for ( ;; ) {
		int64_t got = host::read_input ( block, 4096 );

		if ( got <= 0 )
			return 0;

		for ( int64_t i = 0; i < got; i++ ) {
			if ( block [ i ] != '\n' ) {
				line.push ( block [ i ] );

				continue;
			}

			base::writer reply;

			if ( line.count ( ) > 0 && line.back ( ) == '\r' )
				line.pop ( );

			if ( line.count ( ) > 0 && server_handle ( line.data ( ), line.count ( ), reply ) ) {
				reply.add ( "\n" );
				host::print_reply ( reply.get ( ), reply.size ( ) );
			}

			line.clear ( );
		}
	}
}