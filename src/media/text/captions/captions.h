#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace media {
	struct cue {
		double from = 0.0;
		double to = 0.0;
		base::text words;
	};

	bool captions_time ( const char* text, int32_t& at, int32_t end, double& out );

	bool captions_read ( const uint8_t* data, int64_t size, base::list < cue >& out );

	void captions_stamp ( double seconds, bool web, base::writer& out );

	void captions_write ( const base::list < cue >& from, bool web, base::writer& out );
}