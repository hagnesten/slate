#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace media {
	struct cue {
		double from = 0.0;
		double to = 0.0;
		base::text words;
		bool bold = false;
		bool italic = false;
		bool underline = false;
		bool colored = false;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		base::text voice;
		base::text align;
		float line = -1.0f;
	};

	struct caption_color {
		const char* name;
		uint32_t rgb;
	};

	extern const caption_color caption_colors [ 8 ];

	bool captions_time ( const char* text, int32_t& at, int32_t end, double& out );

	bool captions_color ( const char* text, int32_t size, float* out );

	void captions_settings ( const char* text, int32_t at, int32_t end, cue& into );

	void captions_style ( const char* raw, cue& into );

	bool captions_read ( const uint8_t* data, int64_t size, base::list < cue >& out );

	void captions_stamp ( double seconds, bool web, base::writer& out );

	void captions_write ( const base::list < cue >& from, bool web, base::writer& out );
}