#pragma once

#include "fx/catalog/catalog.h"
#include "base/writer/writer.h"

namespace fx {
	extern const char* const month_names [ 12 ];

	void date_from_days ( int64_t days, int32_t& year, int32_t& month, int32_t& day );

	void numbers_text ( const float values [ param_room ] [ 4 ], const context& when, base::writer& out );

	void lettering_outline ( const char* words, float size, float x, float y, draw::outline& out );

	void lettering_fill ( draw::canvas& picture, const draw::outline& shape, const float* color, uint32_t seed );

	void numbers ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void numbers_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void timecode_text ( const float values [ param_room ] [ 4 ], const context& when, base::writer& out );

	void timecode_box ( const draw::outline& shape, float size, float* box );

	void timecode ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void timecode_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void path_text_shape ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::outline& out );

	void path_text ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void path_text_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table );

	void lettering_add ( );
}