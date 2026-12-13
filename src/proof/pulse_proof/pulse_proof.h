#pragma once

#include "base/list/list.h"

namespace proof {
	void pulse_answer ( base::list < uint8_t >& out, uint32_t tag, const uint32_t* values, int32_t count );

	bool pulse_packets_are_framed ( );

	bool pulse_talks_to_a_server ( );

	bool pulse_reaches_the_sound_server ( );

	bool speaker_speaks_pulse ( );
}