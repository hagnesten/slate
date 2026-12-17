#pragma once

#include "base/types/types.h"

namespace proof {
	bool expression_value ( const char* layer, const char* property, const char* source, double time, float* out );

	bool expressions_parse_and_reject ( );

	bool auto_orient_follows_the_path ( );

	bool expression_controls_feed_expressions ( );

	bool expressions_define_functions_and_objects ( );

	bool expressions_do_arithmetic ( );

	bool expressions_know_the_vocabulary ( );

	bool expressions_format_text ( );

	bool expression_errors_are_listed ( );

	bool expression_pick_whip_links ( );

	bool expressions_link_layers ( );

	bool expressions_loop_and_wiggle ( );

	bool expressions_drive_the_frame ( );

	bool expression_actions_check_first ( );
}