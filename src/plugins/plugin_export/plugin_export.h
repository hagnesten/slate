#pragma once

#include "plugins/plugin_host/plugin_host.h"
#include "host/files/files.h"
#include "draw/canvas/canvas.h"

namespace plugins {
	struct export_session {
		uint64_t job = 0;
		int32_t plugin = -1;
		int32_t part = -1;
		host::file_stream disk;
		slate_export out;
		bool wrote_fail = false;
	};

	struct export_state {
		base::list < export_session > sessions;
	};

	struct export_job {
		const slate_exporter* exporter = nullptr;
		slate_export* out = nullptr;
		const slate_image* picture = nullptr;
		int32_t step = 0;
		int32_t index = 0;
		int answer = 0;
	};

	extern export_state exports_now;

	bool exporter_find ( const char* name, int32_t& plugin, int32_t& part );

	bool exporter_for_path ( const char* path, int32_t& plugin, int32_t& part );

	int export_write ( void* sink, const void* bytes, long long size );

	void export_job_call ( void* user );

	export_session* export_session_find ( uint64_t job );

	bool export_call ( export_session& session, int32_t step, const slate_image* picture, int32_t index, base::writer& note );

	bool export_frame ( uint64_t job, const char* format, const char* path, int32_t index, int32_t frames, double rate, const draw::canvas& frame, int32_t space, base::writer& note );

	bool export_finish ( uint64_t job, base::writer& note );

	void export_drop ( uint64_t job );
}