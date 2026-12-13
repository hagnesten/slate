#pragma once

#include "media/video/avi/avi.h"
#include "media/spill/spill.h"

namespace media {
	constexpr uint32_t mxf_picture_number = 0x15010C01u;

	constexpr uint32_t mxf_sound_number = 0x16010101u;

	constexpr int32_t mxf_index_room = 5000;

	struct mxf_writer {
		base::list < uint8_t > file;
		spill disk;
		int32_t width = 0;
		int32_t height = 0;
		int32_t rate_top = 0;
		int32_t rate_bottom = 1;
		int32_t sound_rate = 0;
		int32_t cid = 0;
		int32_t depth = 8;
		int32_t frames = 0;
		int64_t sound_frames = 0;
		uint32_t next_uid = 1;
		int64_t body_at = 0;
		int64_t essence_at = 0;
		int64_t picture_bytes = 0;
		base::list < uint64_t > units;
		base::list < int64_t > frame_counts;
		base::list < int64_t > sample_counts;
		base::list < int64_t > footer_fields;
	};

	struct mxf_reading {
		int32_t width = 0;
		int32_t height = 0;
		int32_t rate_top = 0;
		int32_t rate_bottom = 0;
		int32_t sound_rate = 0;
		int32_t channels = 2;
		int32_t bits = 16;
		bool vc3 = false;
		uint32_t picture_number = 0;
	};

	void mxf_put ( base::list < uint8_t >& out, uint64_t value, int32_t bytes );

	void mxf_bytes ( base::list < uint8_t >& out, const uint8_t* data, int32_t size );

	void mxf_length ( base::list < uint8_t >& out, uint64_t length );

	void mxf_tag ( base::list < uint8_t >& out, uint16_t tag, int32_t size );

	void mxf_uid ( mxf_writer& into, uint8_t* out );

	void mxf_umid ( uint8_t* out, uint8_t which );

	int64_t mxf_set ( base::list < uint8_t >& out, uint8_t kind, const base::list < uint8_t >& body );

	void mxf_text ( base::list < uint8_t >& body, uint16_t tag, const char* text );

	void mxf_refs ( base::list < uint8_t >& body, uint16_t tag, const uint8_t* uids, int32_t count );

	void mxf_rate ( base::list < uint8_t >& body, uint16_t tag, int32_t top, int32_t bottom );

	void mxf_stamp ( base::list < uint8_t >& body, uint16_t tag );

	int64_t mxf_duration ( base::list < uint8_t >& body, uint16_t tag );

	void mxf_partition ( base::list < uint8_t >& out, uint8_t kind, uint64_t self, uint64_t previous, uint64_t footer, uint64_t header_bytes, uint64_t index_bytes, uint32_t index_sid, uint32_t body_sid, bool sound );

	void mxf_rational ( double rate, int32_t& top, int32_t& bottom );

	int32_t mxf_depth ( int32_t cid );

	void mxf_primer ( base::list < uint8_t >& out );

	void mxf_track ( mxf_writer& into, base::list < uint8_t >& meta, base::list < int64_t >& counts, const uint8_t* track_uid, uint32_t id, uint32_t number, bool picture, const uint8_t* source_umid, uint32_t source_track );

	void mxf_header ( mxf_writer& into, base::list < uint8_t >& meta );

	void mxf_begin ( mxf_writer& into, int32_t width, int32_t height, double rate, int32_t sound_rate, int32_t cid );

	void mxf_frame ( mxf_writer& into, const uint8_t* picture, int32_t size, const float* stereo, int32_t sound_frames );

	void mxf_index ( mxf_writer& into, base::list < uint8_t >& out );

	void mxf_end ( mxf_writer& into );

	uint64_t mxf_get_number ( const uint8_t* data, int32_t bytes );

	bool mxf_is ( const uint8_t* data, int64_t size );

	bool mxf_klv ( const uint8_t* data, int64_t size, int64_t at, int64_t& value_at, int64_t& length );

	void mxf_descriptor ( const uint8_t* data, int64_t size, uint8_t kind, mxf_reading& into );

	bool mxf_read ( film& into );
}