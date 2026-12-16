#pragma once

#include "base/json/json.h"

namespace actions {
	bool render_device ( const base::json& args, base::json& result, base::writer& error );

	bool render_frame ( const base::json& args, base::json& result, base::writer& error );

	bool render_pixel ( const base::json& args, base::json& result, base::writer& error );

	bool render_add ( const base::json& args, base::json& result, base::writer& error );

	bool render_shape_args ( const base::json& args, int32_t& width, int32_t& height, double& rate, int32_t& fit, base::writer& error );

	void render_shape_put ( base::json& result, int32_t width, int32_t height, double rate, int32_t fit );

	bool render_preset ( const base::json& args, base::json& result, base::writer& error );

	bool render_list ( const base::json& args, base::json& result, base::writer& error );

	bool render_remove ( const base::json& args, base::json& result, base::writer& error );

	void render_progress ( base::list < int32_t >& states );

	bool render_start ( const base::json& args, base::json& result, base::writer& error );

	void render_timing_put ( base::json& result, int32_t frames );

	void render_remove_after ( const char* paths );

	int32_t render_job_index ( const base::json& args, base::writer& error );

	bool render_cancel ( const base::json& args, base::json& result, base::writer& error );

	bool render_pause ( const base::json& args, base::json& result, base::writer& error );

	bool render_resume ( const base::json& args, base::json& result, base::writer& error );

	bool render_join ( const base::json& args, base::json& result, base::writer& error );

	void render_actions_add ( );
}