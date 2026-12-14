#pragma once

#include "comp/composition/composition.h"
#include "comp/footage/footage.h"
#include "comp/preset/preset.h"
#include "draw/working/working.h"

namespace comp {
	struct project {
		base::list < composition > comps;
		base::list < footage > media;
		base::list < effect_preset > presets;
		uint64_t next_id = 1;
		uint64_t active = 0;
		uint64_t selected = 0;
		int32_t working = draw::working_default;
		base::text path;
		int64_t changes = 0;
	};

	struct history {
		base::list < base::text > past;
		base::list < base::text > labels;
		base::list < base::text > future;
		base::list < base::text > future_labels;
		int32_t holding = 0;
	};

	extern project project_now;

	extern history history_now;

	extern uint64_t project_stamp;

	extern void ( *project_more_write ) ( base::json& out );

	extern void ( *project_more_read ) ( const base::json& from );

	void project_reset ( );

	uint64_t project_id ( );

	composition& project_add ( const char* name, int32_t width, int32_t height, double rate, double duration );

	composition* project_comp ( uint64_t id );

	composition* project_find ( const char* key );

	bool project_remove ( uint64_t id );

	footage* project_footage ( uint64_t id );

	const media::lut* project_look ( uint64_t id );

	footage* project_find_footage ( const char* key );

	void project_write ( base::json& out );

	bool project_read ( const base::json& from );

	void history_write ( const base::list < base::text >& states, const base::list < base::text >& labels, base::json& out );

	void history_read ( const base::json* from, base::list < base::text >& states, base::list < base::text >& labels );

	bool project_save ( const char* path );

	bool project_load ( const char* path );

	void history_mark ( const char* label );

	bool history_undo ( );

	bool history_redo ( );
}