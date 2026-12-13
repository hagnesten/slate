#pragma once

#include "comp/project/project.h"
#include "media/sound/listen/listen.h"
#include "media/speech/speech_state/speech_state.h"
#include "media/text/captions/captions.h"

namespace actions {
	bool listen_spans ( const base::json& args, comp::composition*& in, base::list < media::span >& out, base::writer& error );

	void listen_mark ( comp::composition& in, double time, const char* text );

	bool speech_find ( const base::json& args, base::json& result, base::writer& error );

	bool caption_detect ( const base::json& args, base::json& result, base::writer& error );

	bool listen_transcript ( const base::json& args, comp::composition*& in, media::speech_result& out, base::writer& error );

	void listen_cues ( const media::speech_result& said, int32_t per, double longest, base::list < media::cue >& out );

	bool transcribe_speech ( const base::json& args, base::json& result, base::writer& error );

	bool caption_transcribe ( const base::json& args, base::json& result, base::writer& error );

	bool beat_markers ( const base::json& args, base::json& result, base::writer& error );

	bool silence_remove ( const base::json& args, base::json& result, base::writer& error );

	void listen_actions_add ( );
}