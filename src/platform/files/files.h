#pragma once

#include "base/list/list.h"

namespace platform {
	bool read_file ( const char* path, base::list < uint8_t >& out );

	bool write_file ( const char* path, const void* data, int64_t size );

	bool file_exists ( const char* path );

	bool remove_file ( const char* path );

	bool make_folder ( const char* path );

	void print ( const char* text );
}