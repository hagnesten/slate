#pragma once

#include "comp/project/project.h"
#include "media/sound/beat_grid/beat_grid.h"

namespace actions {
	bool beat_listen ( comp::composition& in, media::sound& mixed, base::writer& error );

	bool beat_ready ( const comp::composition& in, base::writer& error );

	double beat_length ( const comp::composition& in );

	double beat_at ( const comp::composition& in, int32_t index );

	bool beat_grid ( const base::json& args, base::json& result, base::writer& error );

	bool beat_snap ( const base::json& args, base::json& result, base::writer& error );

	bool beat_cut ( const base::json& args, base::json& result, base::writer& error );

	bool beat_accents ( const base::json& args, base::json& result, base::writer& error );

	void beat_actions_add ( );
}