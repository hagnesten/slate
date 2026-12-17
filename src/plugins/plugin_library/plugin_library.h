#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace plugins {
	struct library_state {
		base::text root;
		base::list < base::text > folders;
		int32_t copies = 0;
	};

	extern library_state libraries_now;

	bool library_ending ( const char* path );

	bool library_plain ( const char* path );

	const char* library_endings ( );

	void library_absolute ( const char* path, base::writer& out );

	void library_folder_of ( const char* path, base::writer& out );

	void library_root ( base::writer& out );

	bool library_shadow ( const char* path, base::writer& shadow );

	void library_search ( const char* folder );

	void* library_open ( const char* path, const char* shadow );

	void* library_find ( void* library, const char* name );

	void library_close ( void* library, const char* shadow );
}

#if !defined ( _WIN32 )
extern "C" {
	int dlclose ( void* library );
}
#endif