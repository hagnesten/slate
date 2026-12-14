#pragma once

#include "base/json/json.h"

namespace actions {
	enum class arg_kind : int32_t {
		TEXT,
		NUMBER,
		FLAG
	};

	constexpr int32_t arg_room = 32;

	using run_type = bool ( * ) ( const base::json& args, base::json& result, base::writer& error );

	struct arg {
		const char* name = nullptr;
		arg_kind kind = arg_kind::TEXT;
		bool required = false;
		const char* about = nullptr;
	};

	struct action {
		const char* name = nullptr;
		const char* title = nullptr;
		const char* menu = nullptr;
		const char* about = nullptr;
		const char* keys = nullptr;
		const char* group = nullptr;
		run_type run = nullptr;
		bool changes = false;
		bool open = false;
		bool from_plugin = false;
		arg args [ arg_room ];
		int32_t arg_count = 0;
	};

	extern base::list < action > registry_now;

	extern void ( *registry_more ) ( );

	extern const action* registry_running;

	action& registry_add ( const char* name, const char* title, const char* menu, const char* about, run_type run, bool changes );

	action& with_text ( action& on, const char* name, bool required, const char* about );

	action& with_number ( action& on, const char* name, bool required, const char* about );

	action& with_flag ( action& on, const char* name, bool required, const char* about );

	action& with_keys ( action& on, const char* keys );

	void registry_fill ( );

	const action* registry_find ( const char* name );

	bool registry_fit ( const action& on, base::json& args, base::writer& error );

	bool registry_call ( const char* name, const base::json& args, base::json& result, base::writer& error );
}