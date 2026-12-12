#pragma once

#include "comp/project/project.h"
#include "media/text/captions/captions.h"

namespace actions {
	comp::layer& caption_place ( comp::composition& in, const media::cue& from, float size, const float* fill );

	bool caption_import ( const base::json& args, base::json& result, base::writer& error );

	bool caption_add ( const base::json& args, base::json& result, base::writer& error );

	bool caption_export ( const base::json& args, base::json& result, base::writer& error );

	bool marker_add ( const base::json& args, base::json& result, base::writer& error );

	bool marker_remove ( const base::json& args, base::json& result, base::writer& error );

	bool marker_list ( const base::json& args, base::json& result, base::writer& error );

	bool marker_go ( const base::json& args, base::json& result, base::writer& error );

	void caption_actions_add ( );
}