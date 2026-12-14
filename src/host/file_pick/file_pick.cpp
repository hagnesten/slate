#include "host/file_pick/file_pick.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"

#if defined ( _WIN32 )

#include "host/win32/win32.h"

bool host::pick_available ( ) {
	return true;
}

bool host::pick_files ( void* owner, base::list < base::text >& out ) {
	const int32_t room = 32768;
	void* library = LoadLibraryW ( L"comdlg32.dll" );

	out.clear ( );

	if ( !library )
		return false;

	open_file_call ask = reinterpret_cast < open_file_call > ( GetProcAddress ( library, "GetOpenFileNameW" ) );

	if ( !ask )
		return false;

	wchar_t* names = static_cast < wchar_t* > ( base::allocate ( room * sizeof ( wchar_t ) ) );
	open_file_name request;

	base::fill ( names, 0, room * sizeof ( wchar_t ) );
	request.size = sizeof ( open_file_name );
	request.owner = owner;
	request.filter = L"Media\0*.mp4;*.mov;*.mkv;*.webm;*.avi;*.mxf;*.png;*.jpg;*.jpeg;*.tif;*.tiff;*.exr;*.psd;*.webp;*.svg;*.gif;*.wav;*.flac;*.mp3;*.aac;*.m4a;*.opus;*.ogg;*.cube;*.obj;*.slatemodel\0Movies\0*.mp4;*.mov;*.mkv;*.webm;*.avi;*.mxf\0Pictures\0*.png;*.jpg;*.jpeg;*.tif;*.tiff;*.exr;*.psd;*.webp;*.svg;*.gif\0Sound\0*.wav;*.flac;*.mp3;*.aac;*.m4a;*.opus;*.ogg\0All files\0*.*\0\0";
	request.filter_index = 1;
	request.file = names;
	request.file_room = room;
	request.title = L"Import";
	request.flags = 0x00001000u | 0x00000800u | 0x00080000u | 0x00000200u | 0x00000008u;

	if ( ask ( &request ) == 0 ) {
		base::release ( names );

		return false;
	}

	char narrow [ 4096 ];
	const wchar_t* folder = names;
	const wchar_t* next = names;

	while ( *next )
		next++;

	next++;

	if ( *next == 0 ) {
		base::narrow ( folder, narrow, 4096 );
		out.push ( base::text ( narrow ) );
	}

	while ( *next ) {
		base::writer joined;
		char file [ 4096 ];

		base::narrow ( folder, narrow, 4096 );
		base::narrow ( next, file, 4096 );
		joined.add ( narrow ).add ( "\\" ).add ( file );
		out.push ( base::text ( joined.get ( ) ) );

		while ( *next )
			next++;

		next++;
	}

	base::release ( names );

	return !out.empty ( );
}

#else

bool host::pick_available ( ) {
	return false;
}

bool host::pick_files ( void* owner, base::list < base::text >& out ) {
	out.clear ( );

	return false;
}

#endif