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
		const slate_descriptor* descriptor = nullptr;
		base::text shadow;
		base::text command;
		base::text comment;
		base::text help;
		base::text hotkey;
		base::text action;
		base::list < base::text > owned;
		int32_t version = 0;
		int32_t flags = 0;
		int32_t answer = -1;
		int64_t built = 0;
		int64_t runs = 0;
		int32_t reloads = 0;
		bool has_command = false;
		bool sleeping = false;
	};

	struct plugin_option {
		base::text name;
		base::text value;
	};

	struct plugin_state {
		base::list < plugin_record > loaded;
		base::list < plugin_record > failed;
		base::list < plugin_record > skipped;
		base::list < plugin_option > options;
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

	struct plugin_opened {
		void* library = nullptr;
		const slate_plugin* table = nullptr;
		const slate_descriptor* descriptor = nullptr;
		base::text shadow;
		int32_t version = 0;
		bool foreign = false;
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

	bool plugin_ending ( const char* path );

	int32_t plugin_find ( const char* name );

	void plugin_start_call ( void* user );

	bool plugin_open ( const char* path, plugin_opened& out, base::writer& problem );

	void plugin_shut ( plugin_opened& opened );

	bool plugin_owns ( int32_t self, const char* action );

	bool plugin_check ( const plugin_opened& opened, int32_t self, base::writer& problem );

	void plugin_adopt ( int32_t index, plugin_opened& opened );

	void plugin_own ( int32_t index, const char* action );

	void plugin_attach ( int32_t index );

	void plugin_skip ( const char* path, const char* reason );

	void plugin_unskip ( const char* path );

	bool plugin_load ( const char* path, base::writer& problem );

	bool plugin_known ( const char* path );

	void plugin_scan ( const char* folder );

	void plugin_scan_defaults ( );

	void plugin_scan_user ( const char* folder );

	void plugin_scan_beside ( const char* file );
}

#if defined ( __APPLE__ )
extern "C" {
	void* dlopen ( const char* name, int32_t flags );
	void* dlsym ( void* library, const char* name );
}
#endif