#pragma once

#include "comp/project/project.h"

namespace actions {
	struct tidy_state {
		base::list < comp::keyframe > keys;
		int32_t size = 0;
	};

	extern tidy_state tidy_now;

	float tidy_chance ( uint32_t seed, uint32_t index );

	bool layer_rename ( const base::json& args, base::json& result, base::writer& error );

	bool layer_align ( const base::json& args, base::json& result, base::writer& error );

	bool layer_distribute ( const base::json& args, base::json& result, base::writer& error );

	bool layer_solo_only ( const base::json& args, base::json& result, base::writer& error );

	bool layer_guide ( const base::json& args, base::json& result, base::writer& error );

	bool layer_unlock_all ( const base::json& args, base::json& result, base::writer& error );

	bool layer_show_all ( const base::json& args, base::json& result, base::writer& error );

	bool layer_flip ( const base::json& args, base::json& result, base::writer& error );

	bool layer_reset ( const base::json& args, base::json& result, base::writer& error );

	bool layer_fill_time ( const base::json& args, base::json& result, base::writer& error );

	bool layer_select_step ( const base::json& args, base::json& result, base::writer& error );

	bool layer_reverse_order ( const base::json& args, base::json& result, base::writer& error );

	bool comp_fit ( const base::json& args, base::json& result, base::writer& error );

	bool comp_trim ( const base::json& args, base::json& result, base::writer& error );

	bool comp_resize ( const base::json& args, base::json& result, base::writer& error );

	bool key_copy ( const base::json& args, base::json& result, base::writer& error );

	bool key_paste ( const base::json& args, base::json& result, base::writer& error );

	bool key_snap ( const base::json& args, base::json& result, base::writer& error );

	bool key_wiggle ( const base::json& args, base::json& result, base::writer& error );

	bool key_repeat ( const base::json& args, base::json& result, base::writer& error );

	bool expression_bake ( const base::json& args, base::json& result, base::writer& error );

	bool marker_move ( const base::json& args, base::json& result, base::writer& error );

	bool comp_work_area ( const base::json& args, base::json& result, base::writer& error );

	void tidy_actions_add ( );
}