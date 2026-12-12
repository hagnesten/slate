#pragma once

#include "media/sound/clip/clip.h"

namespace media {
	struct flac_source {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool broken = false;
	};

	struct flac_sink {
		base::list < uint8_t > bytes;
		uint32_t hold = 0;
		int32_t held = 0;
	};

	uint32_t flac_take ( flac_source& from, int32_t count );

	int32_t flac_take_signed ( flac_source& from, int32_t count );

	uint32_t flac_unary ( flac_source& from );

	uint8_t flac_check_small ( const uint8_t* data, int64_t size );

	uint16_t flac_check_wide ( const uint8_t* data, int64_t size );

	bool flac_residual ( flac_source& from, int32_t* out, int32_t block, int32_t order );

	bool flac_channel ( flac_source& from, int32_t* out, int32_t block, int32_t bits );

	bool flac_frame ( flac_source& from, int32_t channels, int32_t bits, base::list < int32_t >& work, sound& out );

	bool flac_is ( const uint8_t* data, int64_t size );

	bool flac_read ( const uint8_t* data, int64_t size, sound& out );

	void flac_put ( flac_sink& into, uint32_t value, int32_t count );

	int64_t flac_cost ( const int32_t* values, int32_t count, int32_t& best_order );

	int64_t flac_rice ( const int32_t* rest, int32_t block, int32_t order, int32_t most, int32_t& parts, int32_t* choices );

	void flac_put_channel ( flac_sink& into, const int32_t* values, int32_t block, int32_t bits );

	bool flac_write ( const sound& from, int32_t bits, base::list < uint8_t >& out );
}