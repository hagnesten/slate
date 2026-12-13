#pragma once

#include "media/speech/speech_state/speech_state.h"

namespace proof {
	bool speech_parts_behave ( );

	bool speech_report ( const media::speech_result& result );

	bool speech_transcribes_like_whisper ( );
}