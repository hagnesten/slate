#include "studio/finder_paths/finder_paths.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"

void studio::finder_path_home ( base::writer& out ) {
	char home [ 1024 ] = { };

	if ( !host::environment_read ( "HOME", home, 1024 ) || !home [ 0 ] )
		host::environment_read ( "USERPROFILE", home, 1024 );

	for ( int32_t i = 0; home [ i ]; i++ )
		out.letter ( home [ i ] == '\\' ? '/' : home [ i ] );

	if ( !base::ends ( home, "/" ) && !base::ends ( home, "\\" ) )
		out.letter ( '/' );
}

bool studio::finder_path_names_file ( const char* name, int32_t length ) {
	char word [ 64 ] = { };

	for ( int32_t i = 0; i < length && i < 63; i++ )
		word [ i ] = name [ i ];

	return base::find_loose ( word, "path" ) >= 0 || base::find_loose ( word, "folder" ) >= 0 || base::find_loose ( word, "file" ) >= 0;
}

bool studio::finder_path_read ( const char* text, finder_path_query& out ) {
	int32_t size = base::length ( text );
	int32_t equals = -1;
	int32_t quotes = 0;

	out = finder_path_query { };

	for ( int32_t i = 0; i < size; i++ ) {
		if ( text [ i ] == '"' )
			quotes++;

		if ( text [ i ] == '=' && ( quotes & 1 ) == 0 )
			equals = i;
	}

	if ( equals < 1 )
		return false;

	int32_t start = equals;

	while ( start > 0 && text [ start - 1 ] != ' ' )
		start--;

	if ( start == 0 || !finder_path_names_file ( text + start, equals - start ) )
		return false;

	const char* value = text + equals + 1;

	out.quoted = value [ 0 ] == '"';

	const char* raw = out.quoted ? value + 1 : value;

	for ( int32_t i = 0; raw [ i ]; i++ )
		if ( raw [ i ] == '"' || ( !out.quoted && raw [ i ] == ' ' ) )
			return false;

	int32_t cut = -1;

	for ( int32_t i = 0; raw [ i ]; i++ )
		if ( raw [ i ] == '/' || raw [ i ] == '\\' )
			cut = i;

	base::writer folder;

	if ( cut < 0 ) {
		finder_path_home ( folder );
		out.prefix = base::text ( raw );
	} else {
		folder.add ( raw, cut + 1 );
		out.prefix = base::text ( raw + cut + 1 );
	}

	out.folder = base::text ( folder.get ( ) );
	out.value_at = equals + 1;
	out.active = true;

	return true;
}

void studio::finder_path_list ( const finder_path_query& query, base::list < host::folder_entry >& out, int32_t most ) {
	base::list < host::folder_entry > all;

	out.clear ( );

	if ( !query.active || !host::list_folder ( query.folder.get ( ), all ) )
		return;

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		for ( const host::folder_entry& each : all ) {
			const char* name = each.name.get ( );

			if ( out.count ( ) >= most || name [ 0 ] == '.' || each.folder != ( pass == 0 ) )
				continue;

			if ( base::find_loose ( name, query.prefix.get ( ) ) != 0 && query.prefix.get ( ) [ 0 ] )
				continue;

			out.push ( each );
		}
	}
}

void studio::finder_path_complete ( const char* text, const finder_path_query& query, const host::folder_entry& pick, base::writer& out ) {
	base::writer path;

	path.add ( query.folder.get ( ) ).add ( pick.name.get ( ) );

	if ( pick.folder )
		path.letter ( '/' );

	bool quote = query.quoted || base::find ( path.get ( ), " " ) >= 0;

	out.add ( text, query.value_at );

	if ( quote )
		out.letter ( '"' );

	out.add ( path.get ( ) );

	if ( quote && !pick.folder )
		out.letter ( '"' );
}