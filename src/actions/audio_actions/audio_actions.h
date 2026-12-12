#pragma once

#include "comp/project/project.h"
#include "media/sound/clip/clip.h"

namespace actions {
	bool audio_range ( const base::json& args, comp::composition*& in, double& from, double& to, base::writer& error );

	bool audio_export ( const base::json& args, base::json& result, base::writer& error );

	bool audio_level ( const base::json& args, base::json& result, base::writer& error );

	void audio_actions_add ( );
}