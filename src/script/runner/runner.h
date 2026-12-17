#pragma once

#include "base/writer/writer.h"
#include "base/json/json.h"

namespace script {
	enum class language : int32_t {
		SSC,
		PYTHON,
		JAVASCRIPT,
		COUNT
	};

	struct run_report {
		bool ok = false;
		bool parsed = false;
		bool kept = false;
		base::writer output;
		base::writer error;
		base::writer last;
		int64_t steps = 0;
	};

	struct tree;

	struct program;

	struct heap;

	struct machine;

	using run_keeper = bool ( * ) ( tree& parsed, tree& prelude, program& code, heap& memory, machine& m, run_report& report, const char* file );

	extern run_keeper run_keep;

	constexpr int64_t default_steps = 200000000;

	bool language_find ( const char* name, language& out );

	bool language_of_file ( const char* path, language& out );

	void folder_of ( const char* path, base::writer& out );

	bool run_source ( language which, const char* source, const char* file, int64_t steps, run_report& report, const base::json* given = nullptr );

	bool run_file ( const char* path, int64_t steps, run_report& report );
}