#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace host {
	struct path_facts {
		bool exists = false;
		bool folder = false;
		bool link = false;
		bool read_only = false;
		int64_t size = 0;
		int64_t modified = 0;
		int64_t accessed = 0;
		int64_t changed = 0;
		uint32_t mode = 0;
		int64_t node = 0;
		int64_t device = 0;
		int64_t links = 0;
	};

	int64_t file_time_nanoseconds ( uint64_t stamp );

	bool path_facts_of ( const char* path, bool follow, path_facts& out );

	bool current_folder ( base::writer& out );

	bool change_folder ( const char* path );

	bool rename_path ( const char* from, const char* to, bool replace );

	bool remove_folder ( const char* path );

	int64_t process_id ( );

	const char* platform_name ( );

	void environment_all ( base::list < base::text >& out );

	int64_t epoch_nanoseconds ( );

	int64_t civil_days ( int64_t year, int64_t month, int64_t day );

	int64_t civil_year ( int64_t days );

	int32_t zone_read_offset ( const char*& at, int32_t sign );

	int64_t zone_rule_time ( const char*& at, int64_t year );

	bool zone_rule ( const char* rule, int64_t seconds, int32_t& offset, bool& daylight, base::writer& name );

	uint64_t zone_number ( const uint8_t* data, int32_t size );

	bool zone_at ( int64_t seconds, int32_t& offset, bool& daylight, base::writer& name );
}