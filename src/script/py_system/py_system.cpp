#include "script/py_system/py_system.h"
#include "host/places/places.h"
#include "host/files/files.h"
#include "host/clock/clock.h"
#include "host/entropy/entropy.h"
#include "host/threads/threads.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool script::py_os_fail ( machine& m, const char* type, int32_t number, const char* reason, const char* path ) {
	base::writer text;

	text.add ( "[Errno " ).number ( number ).add ( "] " ).add ( reason );

	if ( path )
		text.add ( ": '" ).add ( path ).add ( "'" );

	vm_raise ( m, type, text.get ( ) );

	if ( m.thrown.ref ) {
		map_put ( *m.memory, *m.thrown.ref, "errno", make_int ( number ) );
		map_put ( *m.memory, *m.thrown.ref, "strerror", make_text ( *m.memory, reason ) );
		map_put ( *m.memory, *m.thrown.ref, "filename", path ? make_text ( *m.memory, path ) : make_none ( ) );
	}

	return false;
}

bool script::py_text_arg ( machine& m, const value& one, const char*& out ) {
	if ( one.type == kind::TEXT ) {
		out = one.ref->text.get ( );

		return true;
	}

	base::writer text;

	text.add ( "expected str, bytes or os.PathLike object, not " ).add ( type_name_in ( one, style::PYTHON ) );

	return vm_raise ( m, "TypeError", text.get ( ) );
}

bool script::py_system_call ( machine& m, py_args& given, value& out ) {
	if ( given.count < 1 || given.items [ 0 ].type != kind::INT )
		return vm_raise ( m, "TypeError", "system call needs an operation" );

	int64_t operation = given.items [ 0 ].whole;
	const char* path = nullptr;
	const char* other = nullptr;

	if ( ( operation >= 1 && operation <= 7 ) && ( given.count < 2 || !py_text_arg ( m, given.items [ 1 ], path ) ) )
		return given.count < 2 ? vm_raise ( m, "TypeError", "a path is needed" ) : false;

	out = make_none ( );

	switch ( operation ) {
		case 0: {
			base::writer folder;

			if ( !host::current_folder ( folder ) )
				return py_os_fail ( m, "FileNotFoundError", 2, "No such file or directory", nullptr );

			out = make_text ( *m.memory, folder.get ( ), folder.size ( ) );

			return true;
		}
		case 1:
			if ( !host::change_folder ( path ) )
				return host::file_exists ( path ) ? py_os_fail ( m, "NotADirectoryError", 20, "Not a directory", path ) : py_os_fail ( m, "FileNotFoundError", 2, "No such file or directory", path );

			return true;
		case 2: {
			base::list < host::folder_entry > entries;
			host::path_facts facts;

			if ( !host::path_facts_of ( path, true, facts ) )
				return py_os_fail ( m, "FileNotFoundError", 2, "No such file or directory", path );

			if ( !facts.folder )
				return py_os_fail ( m, "NotADirectoryError", 20, "Not a directory", path );

			host::list_folder ( path, entries );
			out = make_list ( *m.memory );

			for ( const host::folder_entry& each : entries ) {
				const char* name = each.name.get ( );

				if ( base::equal ( name, "." ) || base::equal ( name, ".." ) )
					continue;

				out.ref->items.push ( make_text ( *m.memory, name ) );
			}

			return true;
		}
		case 3: {
			host::path_facts facts;
			bool follow = given.count < 3 || truthy ( given.items [ 2 ] );

			if ( !host::path_facts_of ( path, follow, facts ) )
				return py_os_fail ( m, "FileNotFoundError", 2, "No such file or directory", path );

			out = make_list ( *m.memory );
			out.ref->frozen = true;
			out.ref->items.push ( make_int ( facts.mode ) );
			out.ref->items.push ( make_int ( facts.node ) );
			out.ref->items.push ( make_int ( facts.device ) );
			out.ref->items.push ( make_int ( facts.links ) );
			out.ref->items.push ( make_int ( facts.size ) );
			out.ref->items.push ( make_int ( facts.accessed ) );
			out.ref->items.push ( make_int ( facts.modified ) );
			out.ref->items.push ( make_int ( facts.changed ) );

			return true;
		}
		case 4: {
			if ( host::file_exists ( path ) )
				return py_os_fail ( m, "FileExistsError", 17, "File exists", path );

			if ( !host::make_folder ( path ) )
				return py_os_fail ( m, "FileNotFoundError", 2, "No such file or directory", path );

			return true;
		}
		case 5: {
			host::path_facts facts;
			base::list < host::folder_entry > entries;

			if ( !host::path_facts_of ( path, false, facts ) )
				return py_os_fail ( m, "FileNotFoundError", 2, "No such file or directory", path );

			if ( !facts.folder )
				return py_os_fail ( m, "NotADirectoryError", 20, "Not a directory", path );

			host::list_folder ( path, entries );

			for ( const host::folder_entry& each : entries )
				if ( !base::equal ( each.name.get ( ), "." ) && !base::equal ( each.name.get ( ), ".." ) )
					return py_os_fail ( m, "OSError", 39, "Directory not empty", path );

			if ( !host::remove_folder ( path ) )
				return py_os_fail ( m, "PermissionError", 13, "Permission denied", path );

			return true;
		}
		case 6: {
			host::path_facts facts;

			if ( !host::path_facts_of ( path, false, facts ) )
				return py_os_fail ( m, "FileNotFoundError", 2, "No such file or directory", path );

			if ( facts.folder )
				return py_os_fail ( m, "IsADirectoryError", 21, "Is a directory", path );

			if ( !host::remove_file ( path ) )
				return py_os_fail ( m, "PermissionError", 13, "Permission denied", path );

			return true;
		}
		case 7: {
			if ( given.count < 3 || !py_text_arg ( m, given.items [ 2 ], other ) )
				return given.count < 3 ? vm_raise ( m, "TypeError", "a destination is needed" ) : false;

			bool replace = given.count > 3 && truthy ( given.items [ 3 ] );

			if ( !host::file_exists ( path ) )
				return py_os_fail ( m, "FileNotFoundError", 2, "No such file or directory", path );

			if ( !host::rename_path ( path, other, replace ) )
				return host::file_exists ( other ) ? py_os_fail ( m, "FileExistsError", 17, "File exists", other ) : py_os_fail ( m, "PermissionError", 13, "Permission denied", path );

			return true;
		}
		case 8:
			out = make_int ( host::process_id ( ) );
			return true;
		case 9: {
			base::list < base::text > entries;

			host::environment_all ( entries );
			out = make_map ( *m.memory );

			for ( const base::text& each : entries ) {
				const char* text = each.get ( );
				int32_t cut = base::find ( text + 1, "=" );

				if ( cut < 0 )
					continue;

				map_put ( *out.ref, make_text ( *m.memory, text, cut + 1 ), make_text ( *m.memory, text + cut + 2 ) );
			}

			return true;
		}
		case 10:
			out = make_int ( host::epoch_nanoseconds ( ) );
			return true;
		case 11:
			out = make_real ( host::seconds_now ( ) );
			return true;
		case 12: {
			int32_t offset = 0;
			bool daylight = false;
			base::writer name;
			int64_t seconds = given.count > 1 && given.items [ 1 ].type == kind::INT ? given.items [ 1 ].whole : host::epoch_nanoseconds ( ) / 1000000000ll;

			host::zone_at ( seconds, offset, daylight, name );
			out = make_list ( *m.memory );
			out.ref->frozen = true;
			out.ref->items.push ( make_int ( offset ) );
			out.ref->items.push ( make_bool ( daylight ) );
			out.ref->items.push ( make_text ( *m.memory, name.size ( ) ? name.get ( ) : "UTC" ) );

			return true;
		}
		case 13: {
			double seconds = given.count > 1 ? as_real ( given.items [ 1 ] ) : 0.0;

			if ( seconds < 0.0 )
				return vm_raise ( m, "ValueError", "sleep length must be non-negative" );

			host::sleep_for ( seconds );

			return true;
		}
		case 14: {
			int64_t wanted = given.count > 1 && given.items [ 1 ].type == kind::INT ? given.items [ 1 ].whole : 0;
			base::list < char > data;

			if ( wanted < 0 )
				return vm_raise ( m, "ValueError", "negative argument not allowed" );

			data.resize ( static_cast < int32_t > ( wanted ) );

			if ( wanted > 0 && !host::random_bytes ( reinterpret_cast < uint8_t* > ( data.data ( ) ), static_cast < int32_t > ( wanted ) ) )
				return py_os_fail ( m, "OSError", 5, "Input/output error", nullptr );

			out = make_bytes ( *m.memory, data.data ( ), data.count ( ), true );

			return true;
		}
		case 15:
			out = make_int ( host::share_cores ( ) );
			return true;
		case 16:
			out = make_text ( *m.memory, host::platform_name ( ) );
			return true;
		default:
			return vm_raise ( m, "ValueError", "unknown system operation" );
	}
}