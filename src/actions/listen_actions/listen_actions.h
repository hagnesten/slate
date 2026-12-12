#pragma once

#include "comp/project/project.h"
#include "media/sound/listen/listen.h"

namespace actions {
	bool listen_spans ( const base::json& args, comp::composition*& in, base::list < media::span >& out, base::writer& error );

	void listen_mark ( comp::composition& in, double time, const char* text );

	bool speech_find ( const base::json& args, base::json& result, base::writer& error );

	bool caption_detect ( const base::json& args, base::json& result, base::writer& error );

	bool beat_markers ( const base::json& args, base::json& result, base::writer& error );

	bool silence_remove ( const base::json& args, base::json& result, base::writer& error );

	void listen_actions_add ( );
}