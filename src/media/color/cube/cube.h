#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"

namespace media {
	struct lut {
		int32_t size = 0;
		float low [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float high [ 3 ] = { 1.0f, 1.0f, 1.0f };
		base::list < float > rgb;
		int32_t line = 0;
		float line_low [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float line_high [ 3 ] = { 1.0f, 1.0f, 1.0f };
		base::list < float > curve;
	};

	constexpr int32_t lut_bake_size = 33;

	bool cube_is ( const uint8_t* data, int64_t size );

	bool cube_number ( const char* text, int32_t& at, int32_t size, float& out );

	bool cube_read ( const uint8_t* data, int64_t size, lut& out );

	void cube_write ( const lut& from, const char* title, base::writer& out );

	void lut_identity ( lut& out, int32_t size );

	bool lut_ready ( const lut& from );

	void lut_sample ( const lut& from, const float* rgb, float* out );

	void lut_bake ( const lut& from, int32_t size, lut& out );
}