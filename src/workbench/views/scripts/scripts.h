#pragma once

#include "studio/widgets/code_edit/code_edit.h"
#include "script/runner/runner.h"
#include "base/text/text.h"

namespace workbench {
	struct scripts_state {
		studio::code_text texts [ 3 ];
		base::text paths [ 3 ];
		int32_t language = 0;
		base::writer output;
		bool failed = false;
		bool ran = false;
		int64_t steps = 0;
		double seconds = 0.0;
		float output_scroll = 0.0f;
		bool started = false;
	};

	extern scripts_state scripts_now;

	extern const char* const scripts_language_names [ 3 ];

	extern const char* const scripts_starters [ 3 ];

	void scripts_start ( );

	int32_t scripts_error_line ( const char* error, const char* file );

	bool scripts_run ( );

	bool scripts_open ( );

	bool scripts_save ( );

	void scripts_output ( draw::rect area );

	void scripts_view ( draw::rect area );
}