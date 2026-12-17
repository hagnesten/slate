#pragma once

#include "base/types/types.h"

namespace proof {
	bool expression_near ( const char* layer, const char* property, const char* source, double time, float wanted );

	bool expression_fails_with ( const char* layer, const char* property, const char* source, const char* words );

	bool expressions_run_full_javascript ( );

	bool expressions_collect_their_memory ( );

	bool expression_menu_fixture ( );

	bool expression_language_menu_works ( );

	bool expressions_know_every_method ( );

	bool expression_error_bar_steps ( );

	bool expressions_style_text ( );
}