#include "script/js_files/js_files.h"
#include "host/files/files.h"

void script::js_file_path ( machine& m, const value* args, int32_t count, base::writer& out ) {
	if ( count > 0 && args [ 0 ].type != kind::UNDEFINED )
		js_string ( m, args [ 0 ], out );
}

bool script::js_file_call ( machine& m, js which, value* args, int32_t count, value& out ) {
	base::writer path;

	js_file_path ( m, args, count, path );

	if ( !path.size ( ) )
		return vm_raise ( m, "TypeError", "a file path is needed" );

	if ( which == js::FILE_READ ) {
		base::list < uint8_t > bytes;

		if ( !host::read_file ( path.get ( ), bytes ) ) {
			out = make_none ( );

			return true;
		}

		out = make_text ( *m.memory, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

		return true;
	}

	if ( which == js::FILE_WRITE ) {
		base::writer text;
		base::list < uint8_t > kept;

		if ( count > 2 && js_truthy ( args [ 2 ] ) && host::read_file ( path.get ( ), kept ) )
			text.add ( reinterpret_cast < const char* > ( kept.data ( ) ), kept.count ( ) );

		if ( count > 1 )
			js_string ( m, args [ 1 ], text );

		out = make_bool ( host::write_file ( path.get ( ), text.size ( ) ? text.get ( ) : "", text.size ( ) ) );

		return true;
	}

	if ( which == js::FILE_INFO ) {
		base::list < host::folder_entry > entries;

		out = make_int ( host::list_folder ( path.get ( ), entries ) ? 2 : host::file_exists ( path.get ( ) ) ? 1 : 0 );

		return true;
	}

	if ( which == js::FILE_LIST ) {
		base::list < host::folder_entry > entries;

		out = make_list ( *m.memory );

		if ( !host::list_folder ( path.get ( ), entries ) )
			return true;

		for ( const host::folder_entry& each : entries ) {
			base::writer name;

			name.add ( each.name.get ( ) ? each.name.get ( ) : "" ).add ( each.folder ? "/" : "" );
			out.ref->items.push ( make_text ( *m.memory, name.get ( ) ) );
		}

		return true;
	}

	if ( which == js::FILE_REMOVE ) {
		out = make_bool ( host::remove_file ( path.get ( ) ) );

		return true;
	}

	out = make_bool ( host::make_folder ( path.get ( ) ) );

	return true;
}