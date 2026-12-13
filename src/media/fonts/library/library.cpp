#include "media/fonts/library/library.h"
#include "media/fonts/names/names.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

media::library_state media::library_now;

bool media::library_describe ( const char* path, int32_t index, int32_t& faces, font_entry& out ) {
	base::list < uint8_t > head;
	base::list < uint8_t > names;
	base::list < uint8_t > os2;
	base::writer family;
	base::writer style;
	uint32_t start = 0;

	faces = 1;

	if ( !host::read_part ( path, 0, 12, head ) )
		return false;

	if ( names_u16 ( head.data ( ), 12, 0 ) == 0x7474 && names_u16 ( head.data ( ), 12, 2 ) == 0x6366 ) {
		base::list < uint8_t > offsets;

		faces = static_cast < int32_t > ( names_u16 ( head.data ( ), 12, 10 ) );

		if ( faces < 1 || faces > 256 || index >= faces || !host::read_part ( path, 12 + index * 4, 4, offsets ) )
			return false;

		start = ( names_u16 ( offsets.data ( ), 4, 0 ) << 16 ) | names_u16 ( offsets.data ( ), 4, 2 );

		if ( !host::read_part ( path, start, 12, head ) )
			return false;
	}

	uint32_t tables = names_u16 ( head.data ( ), 12, 4 );
	base::list < uint8_t > directory;
	uint32_t name_at = 0;
	uint32_t name_size = 0;
	uint32_t os2_at = 0;
	bool outlines = false;

	if ( tables == 0 || tables > 200 || !host::read_part ( path, start + 12, static_cast < int32_t > ( tables * 16 ), directory ) )
		return false;

	for ( uint32_t i = 0; i < tables; i++ ) {
		const uint8_t* record = directory.data ( ) + i * 16;
		uint32_t at = ( names_u16 ( record, 16, 8 ) << 16 ) | names_u16 ( record, 16, 10 );
		uint32_t size = ( names_u16 ( record, 16, 12 ) << 16 ) | names_u16 ( record, 16, 14 );

		if ( record [ 0 ] == 'n' && record [ 1 ] == 'a' && record [ 2 ] == 'm' && record [ 3 ] == 'e' ) {
			name_at = at;
			name_size = size;
		}

		if ( record [ 0 ] == 'O' && record [ 1 ] == 'S' && record [ 2 ] == '/' && record [ 3 ] == '2' )
			os2_at = at;

		outlines = outlines || ( record [ 0 ] == 'g' && record [ 1 ] == 'l' && record [ 2 ] == 'y' && record [ 3 ] == 'f' ) || ( record [ 0 ] == 'C' && record [ 1 ] == 'F' && record [ 2 ] == 'F' && record [ 3 ] == ' ' );
	}

	if ( !outlines || !name_at || name_size > 1 << 20 || !host::read_part ( path, name_at, static_cast < int32_t > ( name_size ), names ) )
		return false;

	if ( !names_family ( names.data ( ), name_size, family, style ) )
		return false;

	out.family = base::text ( family.get ( ) );
	out.style = base::text ( style.get ( ) );
	out.path = base::text ( path );
	out.index = index;

	if ( os2_at && host::read_part ( path, os2_at, 64, os2 ) ) {
		out.weight = static_cast < int32_t > ( names_u16 ( os2.data ( ), 64, 4 ) );
		out.italic = ( names_u16 ( os2.data ( ), 64, 62 ) & 1 ) != 0;
	}

	return true;
}

void media::library_add_file ( const char* path ) {
	int32_t faces = 1;

	for ( int32_t index = 0; index < faces && index < 64 && library_now.entries.count ( ) < library_most; index++ ) {
		font_entry made;
		bool known = false;

		if ( !library_describe ( path, index, faces, made ) )
			continue;

		for ( const font_entry& each : library_now.entries )
			known = known || ( base::equal_loose ( each.family.get ( ), made.family.get ( ) ) && base::equal_loose ( each.style.get ( ), made.style.get ( ) ) );

		if ( known )
			continue;

		int32_t at = library_now.entries.count ( );

		library_now.entries.push ( made );

		while ( at > 0 ) {
			font_entry& before = library_now.entries [ at - 1 ];
			font_entry& here = library_now.entries [ at ];
			int32_t order = 0;

			for ( int32_t i = 0; order == 0 && ( before.family.get ( ) [ i ] || here.family.get ( ) [ i ] ); i++ )
				order = static_cast < int32_t > ( base::lower ( before.family.get ( ) [ i ] ) ) - static_cast < int32_t > ( base::lower ( here.family.get ( ) [ i ] ) );

			if ( order < 0 || ( order == 0 && before.weight + ( before.italic ? 1 : 0 ) <= here.weight + ( here.italic ? 1 : 0 ) ) )
				break;

			font_entry swap = before;

			before = here;
			here = swap;
			at--;
		}
	}
}

void media::library_scan_folder ( const char* path, int32_t depth ) {
	base::list < host::folder_entry > found;

	if ( depth > library_depth || !host::list_folder ( path, found ) )
		return;

	for ( const host::folder_entry& each : found ) {
		base::writer full;

#if defined ( _WIN32 )
		full.add ( path ).add ( "\\" ).add ( each.name.get ( ) );
#else
		full.add ( path ).add ( "/" ).add ( each.name.get ( ) );
#endif

		if ( each.folder )
			library_scan_folder ( full.get ( ), depth + 1 );
		else if ( base::ends_loose ( each.name.get ( ), ".ttf" ) || base::ends_loose ( each.name.get ( ), ".otf" ) || base::ends_loose ( each.name.get ( ), ".ttc" ) || base::ends_loose ( each.name.get ( ), ".otc" ) )
			library_add_file ( full.get ( ) );
	}
}

void media::library_scan ( ) {
	char home [ 512 ] = { };
	base::writer folder;

	if ( library_now.scanned )
		return;

	library_now.scanned = true;

#if defined ( _WIN32 )
	if ( host::environment_read ( "WINDIR", home, 512 ) )
		library_scan_folder ( folder.add ( home ).add ( "\\Fonts" ).get ( ), 0 );

	folder.clear ( );

	if ( host::environment_read ( "LOCALAPPDATA", home, 512 ) )
		library_scan_folder ( folder.add ( home ).add ( "\\Microsoft\\Windows\\Fonts" ).get ( ), 0 );
#elif defined ( __APPLE__ )
	library_scan_folder ( "/System/Library/Fonts", 0 );
	library_scan_folder ( "/Library/Fonts", 0 );

	if ( host::environment_read ( "HOME", home, 512 ) )
		library_scan_folder ( folder.add ( home ).add ( "/Library/Fonts" ).get ( ), 0 );
#else
	library_scan_folder ( "/usr/share/fonts", 0 );
	library_scan_folder ( "/usr/local/share/fonts", 0 );

	if ( host::environment_read ( "HOME", home, 512 ) ) {
		library_scan_folder ( folder.add ( home ).add ( "/.local/share/fonts" ).get ( ), 0 );
		folder.clear ( );
		library_scan_folder ( folder.add ( home ).add ( "/.fonts" ).get ( ), 0 );
	}
#endif
}

const media::font_entry* media::library_find ( const char* family, const char* style ) {
	const font_entry* fallback = nullptr;

	library_scan ( );

	for ( const font_entry& each : library_now.entries ) {
		if ( !base::equal_loose ( each.family.get ( ), family ) )
			continue;

		if ( style && base::equal_loose ( each.style.get ( ), style ) )
			return &each;

		if ( !fallback || ( !each.italic && fallback->italic ) || ( each.italic == fallback->italic && base::absolute ( static_cast < float > ( each.weight - 400 ) ) < base::absolute ( static_cast < float > ( fallback->weight - 400 ) ) ) )
			fallback = &each;
	}

	return fallback;
}

const media::font_face* media::library_face ( const char* family, const char* style ) {
	const font_entry* found = library_find ( family, style );
	font_slot* oldest = &library_now.slots [ 0 ];

	if ( !found )
		return nullptr;

	library_now.clock++;

	for ( font_slot& slot : library_now.slots ) {
		if ( slot.index == found->index && slot.path.is ( found->path.get ( ) ) ) {
			slot.used = library_now.clock;

			return slot.face.ready ? &slot.face : nullptr;
		}

		if ( slot.used < oldest->used )
			oldest = &slot;
	}

	oldest->face = font_face { };
	oldest->path = found->path;
	oldest->index = found->index;
	oldest->used = library_now.clock;

	if ( host::read_file ( found->path.get ( ), oldest->face.file ) )
		font_read ( oldest->face, found->index );

	return oldest->face.ready ? &oldest->face : nullptr;
}