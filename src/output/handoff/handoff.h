#pragma once

#include "host/process/process.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace output {
	enum class task_state : int32_t {
		WAITING,
		RUNNING,
		DONE,
		FAILED
	};

	struct handoff_task {
		int32_t job = 0;
		int32_t part = -1;
		int32_t parts = 0;
		bool join = false;
		bool gpu = false;
		int32_t done = 0;
		task_state state = task_state::WAITING;
		host::child_process child;
		base::text script;
	};

	struct handoff_state {
		base::list < handoff_task > tasks;
		bool active = false;
		int32_t slots = 1;
		int32_t cores = 1;
		base::text project;
		base::text self;
	};

	extern handoff_state handoff_now;

	extern bool handoff_allowed;

	extern int32_t handoff_most;

	bool handoff_ready ( );

	bool handoff_write ( const char* path );

	void handoff_settings ( base::writer& command, bool gpu );
	bool handoff_gpu_free ( );

	void handoff_plan ( int32_t index, int32_t slots );

	bool handoff_launch ( handoff_task& task );

	void handoff_fill ( );

	int32_t handoff_start ( base::writer& error );

	void handoff_read ( handoff_task& task, const char* line );

	void handoff_tally ( int32_t job );

	void handoff_halt ( int32_t job, bool keep_parts );

	void handoff_drop ( int32_t job, const char* note );

	bool handoff_cancel ( int32_t job );

	bool handoff_pause ( int32_t job );

	bool handoff_resume ( int32_t job, base::writer& error );

	bool handoff_detach ( base::writer& error );

	bool handoff_step ( );

	void handoff_stop ( );
}