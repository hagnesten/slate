#pragma once

#include "script/vm/vm.h"
#include "script/ast/ast.h"
#include "script/runner/runner.h"
#include "base/json/json.h"
#include "base/writer/writer.h"

namespace studio {
	struct script_ui_run {
		bool used = false;
		int32_t serial = 0;
		base::text file;
		script::tree parsed;
		script::tree prelude;
		script::program code;
		script::heap memory;
		script::machine m;
		base::writer output;
		base::writer error;
		int32_t forwarded = 0;
		bool waiting = false;
		int64_t collect_at = 0;
	};

	struct script_ui_window {
		int32_t run = -1;
		script::value root;
		base::text title;
		bool waiting = false;
	};

	constexpr int32_t script_ui_most = 8;

	constexpr int64_t script_ui_collect_least = 16ll * 1024ll * 1024ll;

	struct script_ui_state {
		script_ui_run runs [ script_ui_most ];
		int32_t serial = 0;
		int32_t calling = 0;
		base::text docking;
		script::object* picked_root = nullptr;
		int32_t picked_control = -1;
		uint64_t picked_selected = 0;
	};

	extern script_ui_state script_ui_now;

	extern const char* const script_ui_natives [ 4 ];

	bool script_ui_native ( script::machine& m, int32_t code, script::value* args, int32_t count, script::value& out );

	bool script_ui_keep ( script::tree& parsed, script::tree& prelude, script::program& code, script::heap& memory, script::machine& m, script::run_report& report, const char* file );

	void script_ui_reveal ( );

	void script_ui_start ( );

	bool script_ui_global ( script_ui_run& run, const char* name, script::value& out );

	bool script_ui_call ( int32_t index, const char* name, const script::value* args, int32_t count, script::value& out );

	int32_t script_ui_open_count ( int32_t index );

	bool script_ui_continue ( script_ui_run& run );

	void script_ui_drain ( int32_t index );

	void script_ui_forward ( script_ui_run& run );

	void script_ui_settle ( int32_t index );

	void script_ui_release ( int32_t index );

	void script_ui_tidy ( );

	void script_ui_windows ( base::list < script_ui_window >& out );

	bool script_ui_window_find ( const char* key, script_ui_window& out );

	int32_t script_ui_control_find ( const script_ui_window& window, const char* key );

	void script_ui_snapshot ( base::writer& out );

	void script_ui_remember ( base::writer& before, const char* label );

	bool script_ui_wrap ( int32_t index, const char* name, const script::value* args, int32_t count, script::value& out );

	bool script_ui_event ( const script_ui_window& window, int32_t control, const char* kind, const script::value& data );

	bool script_ui_key ( const script_ui_window& window, const char* key );

	bool script_ui_close ( const script_ui_window& window, const script::value& result );

	bool script_ui_draw_list ( const script_ui_window& window, script::value& out );

	void script_ui_fit ( const script_ui_window& window, float wide, float tall );

	bool script_ui_describe ( base::json& out );

	void script_ui_text ( script_ui_run& run, const script::value& one, base::writer& out );
}