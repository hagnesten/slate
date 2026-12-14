#pragma once

#include "host/files/files.h"
#include "base/writer/writer.h"

namespace studio {
	struct finder_path_query {
		bool active = false;
		bool quoted = false;
		int32_t value_at = 0;
		base::text folder;
		base::text prefix;
	};

	void finder_path_home ( base::writer& out );

	bool finder_path_names_file ( const char* name, int32_t length );

	bool finder_path_read ( const char* text, finder_path_query& out );

	void finder_path_list ( const finder_path_query& query, base::list < host::folder_entry >& out, int32_t most );

	void finder_path_complete ( const char* text, const finder_path_query& query, const host::folder_entry& pick, base::writer& out );
}