#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace host {
	struct open_file_name {
		uint32_t size = 0;
		void* owner = nullptr;
		void* instance = nullptr;
		const wchar_t* filter = nullptr;
		wchar_t* custom_filter = nullptr;
		uint32_t custom_room = 0;
		uint32_t filter_index = 0;
		wchar_t* file = nullptr;
		uint32_t file_room = 0;
		wchar_t* file_title = nullptr;
		uint32_t file_title_room = 0;
		const wchar_t* initial_folder = nullptr;
		const wchar_t* title = nullptr;
		uint32_t flags = 0;
		uint16_t file_offset = 0;
		uint16_t file_extension = 0;
		const wchar_t* default_extension = nullptr;
		intptr_t custom_data = 0;
		void* hook = nullptr;
		const wchar_t* template_name = nullptr;
		void* reserved_pointer = nullptr;
		uint32_t reserved = 0;
		uint32_t flags_more = 0;
	};

	using open_file_call = int32_t ( * ) ( open_file_name* request );

	bool pick_available ( );

	bool pick_files ( void* owner, base::list < base::text >& out );
}