#pragma once

#include "media/sound/clip/clip.h"
#include "media/sound/aac_filter/aac_filter.h"

namespace media {
	constexpr int32_t vorbis_max_channels = 8;

	struct vorbis_bits {
		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
	};

	struct vorbis_book {
		int32_t dimensions = 0;
		int32_t entries = 0;
		base::list < uint8_t > lengths;
		base::list < int32_t > tree;
		int32_t lookup = 0;
		base::list < float > values;
	};

	struct vorbis_floor {
		int32_t kind = 1;
		int32_t partitions = 0;
		int32_t classes [ 32 ] = { };
		int32_t class_dimensions [ 16 ] = { };
		int32_t class_subclasses [ 16 ] = { };
		int32_t class_books [ 16 ] = { };
		int32_t subclass_books [ 16 ] [ 8 ] = { };
		int32_t multiplier = 1;
		int32_t lsp_order = 0;
		int32_t lsp_rate = 0;
		int32_t bark_size = 0;
		int32_t amplitude_bits = 0;
		int32_t amplitude_offset = 0;
		int32_t book_count = 0;
		int32_t book_list [ 16 ] = { };
		base::list < int32_t > xs;
		base::list < int32_t > order;
		base::list < int32_t > low;
		base::list < int32_t > high;
	};

	struct vorbis_residue {
		int32_t kind = 0;
		int32_t begin = 0;
		int32_t end = 0;
		int32_t partition_size = 0;
		int32_t classifications = 0;
		int32_t classbook = 0;
		int32_t books [ 64 ] [ 8 ] = { };
	};

	struct vorbis_mapping {
		int32_t submaps = 1;
		int32_t steps = 0;
		int32_t magnitudes [ 256 ] = { };
		int32_t angles [ 256 ] = { };
		int32_t mux [ vorbis_max_channels ] = { };
		int32_t submap_floor [ 16 ] = { };
		int32_t submap_residue [ 16 ] = { };
	};

	struct vorbis_mode {
		bool long_block = false;
		int32_t mapping = 0;
	};

	struct vorbis_decoder {
		int32_t channels = 0;
		int32_t rate = 0;
		int32_t sizes [ 2 ] = { };
		base::list < vorbis_book > books;
		base::list < vorbis_floor > floors;
		base::list < vorbis_residue > residues;
		base::list < vorbis_mapping > mappings;
		base::list < vorbis_mode > modes;
		aac_transform transforms [ 2 ];
		base::list < float > spectra [ vorbis_max_channels ];
		base::list < float > blocks [ vorbis_max_channels ];
		base::list < float > previous [ vorbis_max_channels ];
		base::list < int32_t > floor_ys [ vorbis_max_channels ];
		base::list < float > floor_lsp [ vorbis_max_channels ];
		base::list < float > window;
		int32_t previous_size = 0;
		bool started = false;
		int32_t headers = 0;
	};

	uint32_t vorbis_take ( vorbis_bits& from, int32_t count );

	float vorbis_float ( uint32_t raw );

	int32_t vorbis_log ( uint32_t value );

	int32_t vorbis_lookup_count ( int32_t entries, int32_t dimensions );

	bool vorbis_book_read ( vorbis_bits& from, vorbis_book& book );

	int32_t vorbis_entry ( const vorbis_book& book, vorbis_bits& from );

	bool vorbis_floor_read ( vorbis_bits& from, int32_t books, vorbis_floor& floor );

	bool vorbis_lsp_floor_read ( vorbis_bits& from, int32_t books, vorbis_floor& floor );

	bool vorbis_lsp_floor_decode ( const vorbis_decoder& decoder, const vorbis_floor& floor, vorbis_bits& from, base::list < float >& lsp );

	double vorbis_bark ( float frequency );

	void vorbis_lsp_floor_render ( const vorbis_floor& floor, base::list < float >& lsp, float* out, int32_t half );

	bool vorbis_residue_read ( vorbis_bits& from, int32_t books, vorbis_residue& residue );

	bool vorbis_mapping_read ( vorbis_bits& from, const vorbis_decoder& decoder, vorbis_mapping& mapping );

	bool vorbis_header ( vorbis_decoder& decoder, const uint8_t* data, int64_t size );

	bool vorbis_floor_decode ( const vorbis_decoder& decoder, const vorbis_floor& floor, vorbis_bits& from, base::list < int32_t >& ys );

	void vorbis_floor_render ( const vorbis_floor& floor, base::list < int32_t >& ys, float* out, int32_t half );

	bool vorbis_residue_fill ( const vorbis_decoder& decoder, const vorbis_residue& residue, vorbis_bits& from, float** targets, const bool* quiet, int32_t vectors, int32_t length );

	void vorbis_residue_decode ( vorbis_decoder& decoder, const vorbis_residue& residue, vorbis_bits& from, int32_t* members, int32_t count, const bool* skipped, int32_t half );

	void vorbis_window ( vorbis_decoder& decoder, int32_t size, bool previous_long, bool next_long );

	int32_t vorbis_packet ( vorbis_decoder& decoder, const uint8_t* data, int64_t size, base::list < float >& out );

	void vorbis_mix ( const vorbis_decoder& decoder, const base::list < float >& planar, int32_t frames, int32_t channels, base::list < float >& samples );

	bool vorbis_setup_lacing ( const uint8_t* data, int64_t size, vorbis_decoder& decoder );

	bool vorbis_packets ( const uint8_t* setup, int64_t setup_size, const base::list < const uint8_t* >& packets, const base::list < int32_t >& sizes, sound& out );
}