#pragma once

#define SLATE_HOST
#include "../sdk/slate_plugin.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace plugins {
	struct plugin_record {
		base::text path;
		base::text name;
		base::text about;
		base::text problem;
		void* library = nullptr;
		const slate_plugin* table = nullptr;
		bool enabled = true;
		bool crashed = false;
		bool script = false;
		int64_t stamp = 0;
		int32_t effects = 0;
		int32_t actions = 0;
		int32_t importers = 0;
		int32_t panels = 0;
		int32_t menu_items = 0;
		int32_t tools = 0;
		int32_t layer_types = 0;
		int32_t exporters = 0;
		int32_t movie_importers = 0;
		int64_t calls = 0;
	};

	struct plugin_state {
		base::list < plugin_record > loaded;
		base::list < plugin_record > failed;
		base::writer log;
		slate_host host;
		bool host_ready = false;
		bool scanned = false;
		volatile int32_t pending_crash = 0;
		volatile uint32_t pending_signal = 0;
	};

	struct plugin_start {
		slate_plugin_main_type entry = nullptr;
		const slate_plugin* table = nullptr;
	};

	struct plugin_rows {
		slate_work work = nullptr;
		void* user = nullptr;
		volatile int32_t crashed = 0;
		volatile uint32_t signal = 0;
	};

	struct plugin_piece {
		plugin_rows* rows = nullptr;
		int32_t first = 0;
		int32_t last = 0;
	};

	extern plugin_state plugins_now;

	void host_piece ( void* user );

	void host_rows ( void* context, int32_t first, int32_t last );

	void host_parallel ( slate_work work, void* user, int total );

	void host_log ( const char* text );

	float host_loudness ( const slate_frame* frame, double from, double to );

	int host_call ( const char* action, const char* arguments_json, char* result, int room );

	void* host_memory ( unsigned long long bytes );

	void host_release ( void* block );

	const char* plugin_keep ( const char* text );

	void plugin_host_fill ( );

	void* plugin_library_open ( const char* path );

	void* plugin_library_find ( void* library, const char* name );

	bool plugin_ending ( const char* path );

	int32_t plugin_find ( const char* name );

	void plugin_start_call ( void* user );

	bool plugin_load ( const char* path, base::writer& problem );

	void plugin_scan ( const char* folder );

	void plugin_scan_defaults ( );

	void plugin_scan_beside ( const char* file );
}

#if defined ( __APPLE__ )
extern "C" {
	void* dlopen ( const char* name, int32_t flags );
	void* dlsym ( void* library, const char* name );
}
#endif