#pragma once

#include "host/process/process.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace output {
	struct handoff_state {
		host::child_process child;
		bool active = false;
		base::text project;
		base::text script;
	};

	extern handoff_state handoff_now;

	extern bool handoff_allowed;

	bool handoff_ready ( );

	bool handoff_write ( const char* path );

	int32_t handoff_start ( base::writer& error );

	void handoff_read ( const char* line );

	bool handoff_step ( );

	void handoff_stop ( );
}