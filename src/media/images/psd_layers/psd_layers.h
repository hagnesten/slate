#pragma once

#include "media/images/psd/psd.h"
#include "base/text/text.h"

namespace media {
	constexpr int32_t psd_layer_most = 1024;

	struct psd_layer {
		base::text name;
		int32_t left = 0;
		int32_t top = 0;
		int32_t right = 0;
		int32_t bottom = 0;
		uint32_t blend = 0x6E6F726Du;
		int32_t opacity = 255;
		bool hidden = false;
		bool divider = false;
		int32_t channels = 0;
		int16_t ids [ 56 ] = { };
		uint32_t lengths [ 56 ] = { };
		picture pixels;
	};

	struct psd_document {
		int32_t width = 0;
		int32_t height = 0;
		int32_t depth = 8;
		int32_t mode = 3;
		base::list < psd_layer > layers;
	};

	const char* psd_blend_name ( uint32_t key );

	bool psd_channel ( psd_reader& from, int32_t width, int32_t height, int32_t depth, uint32_t length, base::list < uint8_t >& out );

	bool psd_record ( psd_reader& from, psd_layer& into );

	bool psd_layers_read ( const uint8_t* data, int64_t size, psd_document& out, bool with_pixels );
}