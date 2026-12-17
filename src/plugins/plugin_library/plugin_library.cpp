#include "plugins/plugin_library/plugin_library.h"
#include "plugins/plugin_host/plugin_host.h"
#include "host/files/files.h"
#include "host/places/places.h"
#include "host/environment/environment.h"
#include "host/win32/win32.h"
#include "host/vulkan/vulkan.h"
#include "base/strings/strings.h"

plugins::library_state plugins::libraries_now;

bool plugins::library_ending ( const char* path ) {
#if defined ( _WIN32 )
	return base::ends_loose ( path, ".slx" ) || base::ends_loose ( path, ".dll" );
#elif defined ( __APPLE__ )
	return base::ends_loose ( path, ".slx" ) || base::ends_loose ( path, ".dylib" );
#else
	return base::ends_loose ( path, ".slx" ) || base::ends_loose ( path, ".so" );
#endif
}

bool plugins::library_plain ( const char* path ) {
	return library_ending ( path ) && !base::ends_loose ( path, ".slx" );
}

const char* plugins::library_endings ( ) {
#if defined ( _WIN32 )
	return ".slx or .dll";
#elif defined ( __APPLE__ )
	return ".slx or .dylib";
#else
	return ".slx or .so";
#endif
}

void plugins::library_absolute ( const char* path, base::writer& out ) {
	bool rooted = path && ( path [ 0 ] == '/' || path [ 0 ] == '\\' || ( path [ 0 ] && path [ 1 ] == ':' ) );

	if ( !rooted && host::current_folder ( out ) )
		out.letter ( '/' );

	out.add ( path ? path : "" );
}

void plugins::library_folder_of ( const char* path, base::writer& out ) {
	int32_t cut = -1;

	for ( int32_t i = 0; path && path [ i ]; i++ )
		if ( path [ i ] == '/' || path [ i ] == '\\' )
			cut = i;

	if ( cut > 0 )
		out.add ( path, cut );
	else
		out.add ( "." );
}

void plugins::library_root ( base::writer& out ) {
	char folder [ 512 ] = { };

	if ( !libraries_now.root.empty ( ) ) {
		out.add ( libraries_now.root.get ( ) );

		return;
	}

	if ( !host::environment_read ( "TEMP", folder, 512 ) && !host::environment_read ( "TMPDIR", folder, 512 ) )
		base::copy ( folder, "/tmp", 5 );

	out.add ( folder ).add ( "/slate_plugin_copies" );
}

bool plugins::library_shadow ( const char* path, base::writer& shadow ) {
#if defined ( _WIN32 )
	base::writer root;
	base::writer folder;
	base::writer name;
	base::list < uint8_t > bytes;
	int32_t cut = -1;

	for ( int32_t i = 0; path [ i ]; i++ )
		if ( path [ i ] == '/' || path [ i ] == '\\' )
			cut = i;

	library_root ( root );
	host::make_folder ( root.get ( ) );
	folder.add ( root.get ( ) ).letter ( '/' ).number ( host::process_id ( ) ).letter ( '_' ).number ( ++libraries_now.copies );
	host::make_folder ( folder.get ( ) );
	name.add ( folder.get ( ) ).letter ( '/' ).add ( path + cut + 1 );

	if ( !host::read_file ( path, bytes ) || !host::write_file ( name.get ( ), bytes.data ( ), bytes.count ( ) ) ) {
		host::remove_file ( name.get ( ) );
		host::remove_folder ( folder.get ( ) );

		return false;
	}

	library_absolute ( name.get ( ), shadow );

	return true;
#else
	( void ) path;
	( void ) shadow;

	return true;
#endif
}

void plugins::library_search ( const char* folder ) {
#if defined ( _WIN32 )
	wchar_t wide [ 1024 ];

	for ( const base::text& each : libraries_now.folders )
		if ( each.is ( folder ) )
			return;

	libraries_now.folders.push ( base::text ( folder ) );
	base::widen ( folder, wide, 1024 );

	for ( int32_t i = 0; wide [ i ]; i++ )
		if ( wide [ i ] == L'/' )
			wide [ i ] = L'\\';

	AddDllDirectory ( wide );
#else
	( void ) folder;
#endif
}

void* plugins::library_open ( const char* path, const char* shadow ) {
#if defined ( _WIN32 )
	base::writer absolute;
	base::writer folder;
	wchar_t wide [ 1024 ];

	library_absolute ( path, absolute );
	library_folder_of ( absolute.get ( ), folder );
	library_search ( folder.get ( ) );
	base::widen ( shadow && shadow [ 0 ] ? shadow : absolute.get ( ), wide, 1024 );

	for ( int32_t i = 0; wide [ i ]; i++ )
		if ( wide [ i ] == L'/' )
			wide [ i ] = L'\\';

	void* library = LoadLibraryExW ( wide, nullptr, 0x00001000u );

	return library ? library : LoadLibraryW ( wide );
#else
	( void ) shadow;

	return dlopen ( path, 2 );
#endif
}

void* plugins::library_find ( void* library, const char* name ) {
	if ( !library )
		return nullptr;

#if defined ( _WIN32 )
	return GetProcAddress ( library, name );
#else
	return dlsym ( library, name );
#endif
}

void plugins::library_close ( void* library, const char* shadow ) {
	if ( library ) {
#if defined ( _WIN32 )
		FreeLibrary ( library );
#else
		dlclose ( library );
#endif
	}

	if ( !shadow || !shadow [ 0 ] )
		return;

	base::writer folder;

	library_folder_of ( shadow, folder );
	host::remove_file ( shadow );
	host::remove_folder ( folder.get ( ) );
}