#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"

namespace plugins {
	struct library_facts {
		bool known = false;
		bool library = false;
		bool fits = false;
		bool main = false;
		bool descriptor = false;
		uint32_t machine = 0;
	};

	constexpr int32_t exports_head_bytes = 4096;

	constexpr int32_t exports_most_bytes = 1 << 25;

	const char* const exports_main_name = "slate_plugin_main";

	const char* const exports_descriptor_name = "slate_plugin_descriptor";

	bool exports_read ( const char* path, library_facts& out );

	bool exports_part ( const char* path, int64_t at, int64_t size, base::list < uint8_t >& out );

	int64_t exports_pe_place ( const base::list < uint8_t >& head, uint32_t sections, uint32_t count, uint32_t address );

	bool exports_pe ( const char* path, const base::list < uint8_t >& head, library_facts& out );

	bool exports_elf ( const char* path, const base::list < uint8_t >& head, library_facts& out );

	bool exports_name_at ( const base::list < uint8_t >& names, int64_t at, const char* wanted );

	void exports_reason ( const library_facts& facts, base::writer& out );
}