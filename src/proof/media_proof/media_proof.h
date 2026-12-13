#pragma once

#include "media/images/jpeg/jpeg.h"
#include "media/video/prores/prores.h"
#include "media/video/vc3/vc3.h"
#include "media/video/avc_encode/avc_encoder/avc_encoder.h"
#include "media/video/avi/avi.h"

namespace proof {
	bool checksums_match_published_values ( );

	bool deflate_round_trips ( );

	bool inflate_rejects_damage ( );

	bool png_round_trips ( );

	bool fonts_load_and_rasterize ( );

	bool gif_frames_parse_back ( );

	void jpeg_scene ( media::picture& out, int32_t width, int32_t height );

	int32_t jpeg_gap ( const media::picture& a, const media::picture& b );

	bool jpeg_round_trips ( );

	bool jpeg_progressive_matches_baseline ( );

	bool jpeg_turns_and_rejects ( );

	bool avi_round_trips ( );

	bool mov_round_trips ( );

	bool h264_stream_is_well_formed ( );

	bool h264_decodes_what_it_encodes ( );

	bool h264_reorders_b_frames ( );

	void avc_test_movie ( int32_t width, int32_t height, int32_t frames, media::film& out, int32_t key_interval = 120, bool steady = false );

	bool hardware_decoding_matches ( );

	bool avc_matches ( const base::list < uint8_t >& setup, const base::list < uint8_t >& sample, const media::avc_encoder& coder );

	bool avc_picture_of ( const base::list < uint8_t >& setup, const base::list < uint8_t >& sample, media::picture& out );

	bool flac_round_trips_exactly ( );

	bool mkv_round_trips ( );

	bool gif_reads_back_its_frames ( );

	bool tiff_reads_its_packings ( );

	bool exr_keeps_bright_values ( );

	bool psd_reads_flat_pictures ( );

	bool webp_reads_lossless_pictures ( );

	void prores_dump ( const media::prores_frame& from, const char* name );

	void prores_probe ( );

	bool prores_round_trips ( );

	void vc3_dump ( const media::vc3_frame& from, const char* name );

	void vc3_probe ( );

	bool vc3_round_trips ( );

	void avc_encode_probe ( );

	void avc_access_units ( const base::list < uint8_t >& file, base::list < int32_t >& units );

	void avc_probe ( );

	bool avc_decodes_streams ( );
}