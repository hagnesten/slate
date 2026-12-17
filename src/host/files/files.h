#pragma once

#include "base/list/list.h"
#include "base/text/text.h"

namespace host {
	struct folder_entry {
		base::text name;
		bool folder = false;
	};

	struct file_stream {
		intptr_t handle = -1;
		int64_t written = 0;
		bool failed = false;
	};

	bool stream_open ( file_stream& into, const char* path );

	bool stream_write ( file_stream& into, const void* data, int64_t size );

	bool stream_patch ( file_stream& into, int64_t at, const void* data, int32_t size );

	bool stream_close ( file_stream& into );

	bool list_folder ( const char* path, base::list < folder_entry >& out );

	bool read_file ( const char* path, base::list < uint8_t >& out );

	bool read_part ( const char* path, int64_t offset, int32_t size, base::list < uint8_t >& out );

	bool write_file ( const char* path, const void* data, int64_t size );

	bool file_exists ( const char* path );

	int64_t file_stamp ( const char* path );

	bool remove_file ( const char* path );

	bool make_folder ( const char* path );

	extern bool print_to_errors;

	void print ( const char* text );

	void print_reply ( const char* text, int64_t bytes );

	int64_t read_input ( void* out, int64_t room );

	int64_t read_input_ready ( void* out, int64_t room );
}