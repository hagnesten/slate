#pragma once

#include "base/list/list.h"
#include "media/spill/spill.h"

namespace media {
	constexpr int32_t gif_hash_room = 8192;

	struct gif_writer {
		base::list < uint8_t > file;
		spill disk;
		base::list < uint32_t > last;
		int32_t width = 0;
		int32_t height = 0;
		int32_t frames = 0;
	};

	struct gif_palette {
		uint32_t colors [ 256 ] = { };
		int32_t count = 1;
		uint32_t keys [ gif_hash_room ] = { };
		uint32_t counts [ gif_hash_room ] = { };
		int16_t slots [ gif_hash_room ] = { };
		int32_t filled = 0;
	};

	struct gif_packer {
		base::list < uint8_t >* out = nullptr;
		uint8_t block [ 256 ] = { };
		int32_t filled = 0;
		uint32_t held = 0;
		int32_t bits = 0;
	};

	void gif_begin ( gif_writer& into, int32_t width, int32_t height );

	int32_t gif_slot ( const gif_palette& in, uint32_t color );

	int32_t gif_nearest ( const gif_palette& in, uint32_t color );

	void gif_count ( gif_palette& out, uint32_t color );

	void gif_choose ( gif_palette& out );

	int32_t gif_index ( gif_palette& in, uint32_t color );

	void gif_code ( gif_packer& into, uint32_t code, int32_t size );

	void gif_flush ( gif_packer& into );

	void gif_pack ( const uint8_t* indexes, int32_t count, base::list < uint8_t >& out );

	void gif_frame ( gif_writer& into, const uint32_t* pixels, int32_t hundredths );

	void gif_end ( gif_writer& into );
}