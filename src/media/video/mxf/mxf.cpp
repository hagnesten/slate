#include "media/video/mxf/mxf.h"
#include "media/video/mxf_tables/mxf_tables.h"
#include "base/memory/memory.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void media::mxf_put ( base::list < uint8_t >& out, uint64_t value, int32_t bytes ) {
	for ( int32_t i = bytes - 1; i >= 0; i-- )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );
}

void media::mxf_bytes ( base::list < uint8_t >& out, const uint8_t* data, int32_t size ) {
	int32_t at = out.count ( );

	out.resize ( at + size );

	if ( size > 0 )
		base::copy ( out.data ( ) + at, data, static_cast < size_t > ( size ) );
}

void media::mxf_length ( base::list < uint8_t >& out, uint64_t length ) {
	if ( length < 0x1000000u ) {
		out.push ( 0x83 );
		mxf_put ( out, length, 3 );

		return;
	}

	out.push ( 0x88 );
	mxf_put ( out, length, 8 );
}

void media::mxf_tag ( base::list < uint8_t >& out, uint16_t tag, int32_t size ) {
	mxf_put ( out, tag, 2 );
	mxf_put ( out, static_cast < uint64_t > ( size ), 2 );
}

void media::mxf_uid ( mxf_writer& into, uint8_t* out ) {
	const uint8_t start [ 12 ] = { 0x53, 0x4C, 0x41, 0x54, 0x45, 0x4D, 0x40, 0x46, 0x80, 0x55, 0x49, 0x44 };

	base::copy ( out, start, 12 );
	out [ 12 ] = static_cast < uint8_t > ( into.next_uid >> 24 );
	out [ 13 ] = static_cast < uint8_t > ( into.next_uid >> 16 );
	out [ 14 ] = static_cast < uint8_t > ( into.next_uid >> 8 );
	out [ 15 ] = static_cast < uint8_t > ( into.next_uid );
	into.next_uid++;
}

void media::mxf_umid ( uint8_t* out, uint8_t which ) {
	const uint8_t material [ 16 ] = { 0x53, 0x4C, 0x41, 0x54, 0x45, 0x2E, 0x55, 0x4D, 0x49, 0x44, 0x2E, 0x4D, 0x58, 0x46, 0x00, 0x00 };

	base::fill ( out, 0, 32 );
	base::copy ( out, mxf_umid_start, 13 );
	base::copy ( out + 16, material, 16 );
	out [ 31 ] = which;
}

int64_t media::mxf_set ( base::list < uint8_t >& out, uint8_t kind, const base::list < uint8_t >& body ) {
	uint8_t key [ 16 ];

	base::copy ( key, mxf_set_key, 16 );
	key [ 13 ] = 0x01;
	key [ 14 ] = kind;
	mxf_bytes ( out, key, 16 );
	mxf_length ( out, static_cast < uint64_t > ( body.count ( ) ) );

	int64_t start = out.count ( );

	mxf_bytes ( out, body.data ( ), body.count ( ) );

	return start;
}

void media::mxf_text ( base::list < uint8_t >& body, uint16_t tag, const char* text ) {
	int32_t size = base::length ( text );

	mxf_tag ( body, tag, size * 2 );

	for ( int32_t i = 0; i < size; i++ ) {
		body.push ( 0 );
		body.push ( static_cast < uint8_t > ( text [ i ] ) );
	}
}

void media::mxf_refs ( base::list < uint8_t >& body, uint16_t tag, const uint8_t* uids, int32_t count ) {
	mxf_tag ( body, tag, 8 + 16 * count );
	mxf_put ( body, static_cast < uint64_t > ( count ), 4 );
	mxf_put ( body, 16, 4 );
	mxf_bytes ( body, uids, 16 * count );
}

void media::mxf_rate ( base::list < uint8_t >& body, uint16_t tag, int32_t top, int32_t bottom ) {
	mxf_tag ( body, tag, 8 );
	mxf_put ( body, static_cast < uint32_t > ( top ), 4 );
	mxf_put ( body, static_cast < uint32_t > ( bottom ), 4 );
}

void media::mxf_stamp ( base::list < uint8_t >& body, uint16_t tag ) {
	const uint8_t stamp [ 8 ] = { 0x07, 0xD0, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00 };

	mxf_tag ( body, tag, 8 );
	mxf_bytes ( body, stamp, 8 );
}

int64_t media::mxf_duration ( base::list < uint8_t >& body, uint16_t tag ) {
	mxf_tag ( body, tag, 8 );

	int64_t at = body.count ( );

	mxf_put ( body, 0, 8 );

	return at;
}

void media::mxf_rational ( double rate, int32_t& top, int32_t& bottom ) {
	const double dropped [ 4 ] = { 24000.0 / 1001.0, 30000.0 / 1001.0, 48000.0 / 1001.0, 60000.0 / 1001.0 };
	const int32_t tops [ 4 ] = { 24000, 30000, 48000, 60000 };

	for ( int32_t i = 0; i < 4; i++ ) {
		if ( base::absolute ( static_cast < float > ( rate - dropped [ i ] ) ) < 0.001f ) {
			top = tops [ i ];
			bottom = 1001;

			return;
		}
	}

	if ( base::absolute ( static_cast < float > ( rate - static_cast < double > ( static_cast < int64_t > ( rate + 0.5 ) ) ) ) < 0.0001f ) {
		top = static_cast < int32_t > ( rate + 0.5 );
		bottom = 1;

		return;
	}

	top = static_cast < int32_t > ( rate * 1000.0 + 0.5 );
	bottom = 1000;
}

int32_t media::mxf_depth ( int32_t cid ) {
	return cid == 1235 || cid == 1241 || cid == 1250 || cid == 1256 || cid == 1270 || cid == 1271 ? 10 : 8;
}

void media::mxf_partition ( base::list < uint8_t >& out, uint8_t kind, uint64_t self, uint64_t previous, uint64_t footer, uint64_t header_bytes, uint64_t index_bytes, uint32_t index_sid, uint32_t body_sid, bool sound ) {
	uint8_t key [ 16 ];
	uint8_t pattern [ 16 ];

	base::copy ( key, mxf_partition_key, 16 );
	base::copy ( pattern, mxf_op1a, 16 );
	key [ 13 ] = kind;
	key [ 14 ] = 0x04;
	pattern [ 14 ] = sound ? 0x09 : 0x01;
	mxf_bytes ( out, key, 16 );
	mxf_length ( out, 88 + ( sound ? 32 : 16 ) );
	mxf_put ( out, 1, 2 );
	mxf_put ( out, 3, 2 );
	mxf_put ( out, 1, 4 );
	mxf_put ( out, self, 8 );
	mxf_put ( out, previous, 8 );
	mxf_put ( out, footer, 8 );
	mxf_put ( out, header_bytes, 8 );
	mxf_put ( out, index_bytes, 8 );
	mxf_put ( out, index_sid, 4 );
	mxf_put ( out, 0, 8 );
	mxf_put ( out, body_sid, 4 );
	mxf_bytes ( out, pattern, 16 );
	mxf_put ( out, sound ? 2 : 1, 4 );
	mxf_put ( out, 16, 4 );
	mxf_bytes ( out, mxf_vc3_container, 16 );

	if ( sound )
		mxf_bytes ( out, mxf_wave_container, 16 );
}

void media::mxf_primer ( base::list < uint8_t >& out ) {
	mxf_bytes ( out, mxf_primer_key, 16 );
	mxf_length ( out, 8 + 18 * mxf_local_count );
	mxf_put ( out, mxf_local_count, 4 );
	mxf_put ( out, 18, 4 );

	for ( const mxf_local& each : mxf_locals ) {
		mxf_put ( out, each.tag, 2 );
		mxf_bytes ( out, each.ul, 16 );
	}
}

void media::mxf_track ( mxf_writer& into, base::list < uint8_t >& meta, base::list < int64_t >& counts, const uint8_t* track_uid, uint32_t id, uint32_t number, bool picture, const uint8_t* source_umid, uint32_t source_track ) {
	uint8_t sequence_uid [ 16 ];
	uint8_t clip_uid [ 16 ];
	base::list < uint8_t > body;
	const uint8_t* kind = picture ? mxf_picture_kind : mxf_sound_kind;

	mxf_uid ( into, sequence_uid );
	mxf_uid ( into, clip_uid );
	mxf_tag ( body, 0x3C0A, 16 );
	mxf_bytes ( body, track_uid, 16 );
	mxf_tag ( body, 0x4801, 4 );
	mxf_put ( body, id, 4 );
	mxf_tag ( body, 0x4804, 4 );
	mxf_put ( body, number, 4 );
	mxf_rate ( body, 0x4B01, into.rate_top, into.rate_bottom );
	mxf_tag ( body, 0x4B02, 8 );
	mxf_put ( body, 0, 8 );
	mxf_tag ( body, 0x4803, 16 );
	mxf_bytes ( body, sequence_uid, 16 );
	mxf_set ( meta, mxf_kind_track, body );

	body.clear ( );
	mxf_tag ( body, 0x3C0A, 16 );
	mxf_bytes ( body, sequence_uid, 16 );
	mxf_tag ( body, 0x0201, 16 );
	mxf_bytes ( body, kind, 16 );

	int64_t sequence_length = mxf_duration ( body, 0x0202 );

	mxf_refs ( body, 0x1001, clip_uid, 1 );
	counts.push ( mxf_set ( meta, mxf_kind_sequence, body ) + sequence_length );

	body.clear ( );
	mxf_tag ( body, 0x3C0A, 16 );
	mxf_bytes ( body, clip_uid, 16 );
	mxf_tag ( body, 0x0201, 16 );
	mxf_bytes ( body, kind, 16 );

	int64_t clip_length = mxf_duration ( body, 0x0202 );

	mxf_tag ( body, 0x1201, 8 );
	mxf_put ( body, 0, 8 );
	mxf_tag ( body, 0x1101, 32 );
	mxf_bytes ( body, source_umid, 32 );
	mxf_tag ( body, 0x1102, 4 );
	mxf_put ( body, source_track, 4 );
	counts.push ( mxf_set ( meta, mxf_kind_clip, body ) + clip_length );
}

void media::mxf_header ( mxf_writer& into, base::list < uint8_t >& meta ) {
	bool sound = into.sound_rate > 0;
	uint8_t preface [ 16 ];
	uint8_t ident [ 16 ];
	uint8_t storage [ 16 ];
	uint8_t holder [ 16 ];
	uint8_t packages [ 32 ];
	uint8_t material_tracks [ 32 ];
	uint8_t source_tracks [ 32 ];
	uint8_t descriptors [ 32 ];
	uint8_t many [ 16 ];
	uint8_t generation [ 16 ];
	uint8_t material_umid [ 32 ];
	uint8_t source_umid [ 32 ];
	uint8_t nothing [ 32 ] = { };
	uint8_t containers [ 32 ];
	base::list < uint8_t > body;

	mxf_uid ( into, preface );
	mxf_uid ( into, ident );
	mxf_uid ( into, storage );
	mxf_uid ( into, holder );
	mxf_uid ( into, packages );
	mxf_uid ( into, packages + 16 );
	mxf_uid ( into, material_tracks );
	mxf_uid ( into, material_tracks + 16 );
	mxf_uid ( into, source_tracks );
	mxf_uid ( into, source_tracks + 16 );
	mxf_uid ( into, descriptors );
	mxf_uid ( into, descriptors + 16 );
	mxf_uid ( into, many );
	mxf_uid ( into, generation );
	mxf_umid ( material_umid, 1 );
	mxf_umid ( source_umid, 2 );
	base::copy ( containers, mxf_vc3_container, 16 );
	base::copy ( containers + 16, mxf_wave_container, 16 );

	mxf_tag ( body, 0x3C0A, 16 );
	mxf_bytes ( body, preface, 16 );
	mxf_stamp ( body, 0x3B02 );
	mxf_tag ( body, 0x3B05, 2 );
	mxf_put ( body, 0x0103, 2 );
	mxf_refs ( body, 0x3B06, ident, 1 );
	mxf_tag ( body, 0x3B03, 16 );
	mxf_bytes ( body, storage, 16 );
	mxf_tag ( body, 0x3B09, 16 );
	mxf_bytes ( body, mxf_op1a, 15 );
	body.back ( ) = sound ? 0x09 : 0x01;
	body.push ( 0x00 );
	mxf_refs ( body, 0x3B0A, containers, sound ? 2 : 1 );
	mxf_refs ( body, 0x3B0B, nothing, 0 );
	mxf_set ( meta, mxf_kind_preface, body );

	body.clear ( );
	mxf_tag ( body, 0x3C0A, 16 );
	mxf_bytes ( body, ident, 16 );
	mxf_tag ( body, 0x3C09, 16 );
	mxf_bytes ( body, generation, 16 );
	mxf_text ( body, 0x3C01, "Slate" );
	mxf_text ( body, 0x3C02, "Slate" );
	mxf_text ( body, 0x3C04, "0.1" );
	mxf_tag ( body, 0x3C05, 16 );
	mxf_bytes ( body, mxf_product, 16 );
	mxf_stamp ( body, 0x3C06 );
	mxf_set ( meta, mxf_kind_identification, body );

	body.clear ( );
	mxf_tag ( body, 0x3C0A, 16 );
	mxf_bytes ( body, storage, 16 );
	mxf_refs ( body, 0x1901, packages, 2 );
	mxf_refs ( body, 0x1902, holder, 1 );
	mxf_set ( meta, mxf_kind_storage, body );

	body.clear ( );
	mxf_tag ( body, 0x3C0A, 16 );
	mxf_bytes ( body, holder, 16 );
	mxf_tag ( body, 0x2701, 32 );
	mxf_bytes ( body, source_umid, 32 );
	mxf_tag ( body, 0x3F06, 4 );
	mxf_put ( body, 2, 4 );
	mxf_tag ( body, 0x3F07, 4 );
	mxf_put ( body, 1, 4 );
	mxf_set ( meta, mxf_kind_container_data, body );

	body.clear ( );
	mxf_tag ( body, 0x3C0A, 16 );
	mxf_bytes ( body, packages, 16 );
	mxf_tag ( body, 0x4401, 32 );
	mxf_bytes ( body, material_umid, 32 );
	mxf_stamp ( body, 0x4405 );
	mxf_stamp ( body, 0x4404 );
	mxf_refs ( body, 0x4403, material_tracks, sound ? 2 : 1 );
	mxf_set ( meta, mxf_kind_material, body );
	mxf_track ( into, meta, into.frame_counts, material_tracks, 1, 0, true, source_umid, 1 );

	if ( sound )
		mxf_track ( into, meta, into.frame_counts, material_tracks + 16, 2, 0, false, source_umid, 2 );

	body.clear ( );
	mxf_tag ( body, 0x3C0A, 16 );
	mxf_bytes ( body, packages + 16, 16 );
	mxf_tag ( body, 0x4401, 32 );
	mxf_bytes ( body, source_umid, 32 );
	mxf_stamp ( body, 0x4405 );
	mxf_stamp ( body, 0x4404 );
	mxf_refs ( body, 0x4403, source_tracks, sound ? 2 : 1 );
	mxf_tag ( body, 0x4701, 16 );
	mxf_bytes ( body, sound ? many : descriptors, 16 );
	mxf_set ( meta, mxf_kind_source, body );
	mxf_track ( into, meta, into.frame_counts, source_tracks, 1, mxf_picture_number, true, nothing, 0 );

	if ( sound )
		mxf_track ( into, meta, into.frame_counts, source_tracks + 16, 2, mxf_sound_number, false, nothing, 0 );

	if ( sound ) {
		body.clear ( );
		mxf_tag ( body, 0x3C0A, 16 );
		mxf_bytes ( body, many, 16 );
		mxf_rate ( body, 0x3001, into.rate_top, into.rate_bottom );

		int64_t length = mxf_duration ( body, 0x3002 );

		mxf_tag ( body, 0x3004, 16 );
		mxf_bytes ( body, mxf_many_container, 16 );
		mxf_refs ( body, 0x3F01, descriptors, 2 );
		into.frame_counts.push ( mxf_set ( meta, mxf_kind_many, body ) + length );
	}

	body.clear ( );
	mxf_tag ( body, 0x3C0A, 16 );
	mxf_bytes ( body, descriptors, 16 );
	mxf_tag ( body, 0x3006, 4 );
	mxf_put ( body, 1, 4 );
	mxf_rate ( body, 0x3001, into.rate_top, into.rate_bottom );

	int64_t picture_length = mxf_duration ( body, 0x3002 );

	mxf_tag ( body, 0x3004, 16 );
	mxf_bytes ( body, mxf_vc3_container, 16 );
	mxf_tag ( body, 0x320C, 1 );
	body.push ( 0 );
	mxf_tag ( body, 0x3203, 4 );
	mxf_put ( body, static_cast < uint32_t > ( into.width ), 4 );
	mxf_tag ( body, 0x3202, 4 );
	mxf_put ( body, static_cast < uint32_t > ( into.height ), 4 );
	mxf_tag ( body, 0x3209, 4 );
	mxf_put ( body, static_cast < uint32_t > ( into.width ), 4 );
	mxf_tag ( body, 0x3208, 4 );
	mxf_put ( body, static_cast < uint32_t > ( into.height ), 4 );
	mxf_rate ( body, 0x320E, into.width, into.height );
	mxf_tag ( body, 0x320D, 16 );
	mxf_put ( body, 2, 4 );
	mxf_put ( body, 4, 4 );
	mxf_put ( body, 0, 4 );
	mxf_put ( body, 0, 4 );
	mxf_tag ( body, 0x3201, 16 );
	mxf_bytes ( body, mxf_vc3_coding, 16 );
	mxf_tag ( body, 0x3301, 4 );
	mxf_put ( body, static_cast < uint32_t > ( into.depth ), 4 );
	mxf_tag ( body, 0x3302, 4 );
	mxf_put ( body, into.cid == 1256 || into.cid == 1270 ? 1 : 2, 4 );
	mxf_tag ( body, 0x3308, 4 );
	mxf_put ( body, 1, 4 );
	mxf_tag ( body, 0x3303, 1 );
	body.push ( 0 );
	into.frame_counts.push ( mxf_set ( meta, mxf_kind_cdci, body ) + picture_length );

	if ( !sound )
		return;

	body.clear ( );
	mxf_tag ( body, 0x3C0A, 16 );
	mxf_bytes ( body, descriptors + 16, 16 );
	mxf_tag ( body, 0x3006, 4 );
	mxf_put ( body, 2, 4 );
	mxf_rate ( body, 0x3001, into.sound_rate, 1 );

	int64_t sound_length = mxf_duration ( body, 0x3002 );

	mxf_tag ( body, 0x3004, 16 );
	mxf_bytes ( body, mxf_wave_container, 16 );
	mxf_rate ( body, 0x3D03, into.sound_rate, 1 );
	mxf_tag ( body, 0x3D02, 1 );
	body.push ( 1 );
	mxf_tag ( body, 0x3D07, 4 );
	mxf_put ( body, 2, 4 );
	mxf_tag ( body, 0x3D01, 4 );
	mxf_put ( body, 16, 4 );
	mxf_tag ( body, 0x3D0A, 2 );
	mxf_put ( body, 4, 2 );
	mxf_tag ( body, 0x3D09, 4 );
	mxf_put ( body, static_cast < uint32_t > ( into.sound_rate * 4 ), 4 );
	into.sample_counts.push ( mxf_set ( meta, mxf_kind_wave, body ) + sound_length );
}

void media::mxf_begin ( mxf_writer& into, int32_t width, int32_t height, double rate, int32_t sound_rate, int32_t cid ) {
	base::list < uint8_t > meta;
	base::list < uint8_t > primer;
	bool sound = sound_rate > 0;

	into.file.clear ( );
	into.width = width;
	into.height = height;
	into.sound_rate = sound_rate;
	into.cid = cid;
	into.depth = mxf_depth ( cid );
	into.frames = 0;
	into.sound_frames = 0;
	into.next_uid = 1;
	into.units.clear ( );
	into.frame_counts.clear ( );
	into.sample_counts.clear ( );
	into.footer_fields.clear ( );
	into.picture_bytes = 0;
	mxf_rational ( rate, into.rate_top, into.rate_bottom );
	mxf_header ( into, meta );
	mxf_primer ( primer );
	mxf_partition ( into.file, 0x02, 0, 0, 0, static_cast < uint64_t > ( primer.count ( ) + meta.count ( ) ), 0, 0, 0, sound );

	int64_t meta_at = into.file.count ( ) + primer.count ( );

	into.footer_fields.push ( 20 + 24 );
	mxf_bytes ( into.file, primer.data ( ), primer.count ( ) );
	mxf_bytes ( into.file, meta.data ( ), meta.count ( ) );

	for ( int64_t& each : into.frame_counts )
		each += meta_at;

	for ( int64_t& each : into.sample_counts )
		each += meta_at;

	into.body_at = spill_at ( into.disk, into.file );
	mxf_partition ( into.file, 0x03, static_cast < uint64_t > ( into.body_at ), 0, 0, 0, 0, 0, 1, sound );
	into.footer_fields.push ( into.body_at + 20 + 24 );
	into.essence_at = spill_at ( into.disk, into.file );
}

void media::mxf_frame ( mxf_writer& into, const uint8_t* picture, int32_t size, const float* stereo, int32_t sound_frames ) {
	uint8_t key [ 16 ];
	int64_t start = spill_at ( into.disk, into.file );

	into.units.push ( static_cast < uint64_t > ( start - into.essence_at ) );
	base::copy ( key, mxf_element_key, 16 );
	key [ 12 ] = static_cast < uint8_t > ( mxf_picture_number >> 24 );
	key [ 13 ] = static_cast < uint8_t > ( mxf_picture_number >> 16 );
	key [ 14 ] = static_cast < uint8_t > ( mxf_picture_number >> 8 );
	key [ 15 ] = static_cast < uint8_t > ( mxf_picture_number );
	mxf_bytes ( into.file, key, 16 );
	mxf_length ( into.file, static_cast < uint64_t > ( size ) );
	mxf_bytes ( into.file, picture, size );

	if ( into.frames == 0 )
		into.picture_bytes = spill_at ( into.disk, into.file ) - start;

	if ( into.sound_rate > 0 ) {
		key [ 12 ] = static_cast < uint8_t > ( mxf_sound_number >> 24 );
		key [ 13 ] = static_cast < uint8_t > ( mxf_sound_number >> 16 );
		key [ 14 ] = static_cast < uint8_t > ( mxf_sound_number >> 8 );
		key [ 15 ] = static_cast < uint8_t > ( mxf_sound_number );
		mxf_bytes ( into.file, key, 16 );
		mxf_length ( into.file, static_cast < uint64_t > ( sound_frames ) * 4 );

		int32_t at = into.file.count ( );

		into.file.resize ( at + sound_frames * 4 );

		for ( int32_t i = 0; i < sound_frames * 2; i++ ) {
			int16_t value = static_cast < int16_t > ( base::clamp ( stereo ? stereo [ i ] : 0.0f, -1.0f, 1.0f ) * 32767.0f );

			into.file [ at + i * 2 ] = static_cast < uint8_t > ( value );
			into.file [ at + i * 2 + 1 ] = static_cast < uint8_t > ( static_cast < uint16_t > ( value ) >> 8 );
		}

		into.sound_frames += sound_frames;
	}

	into.frames++;
	spill_flush ( into.disk, into.file );
}

void media::mxf_index ( mxf_writer& into, base::list < uint8_t >& out ) {
	bool sound = into.sound_rate > 0;

	for ( int32_t first = 0; first < into.frames || ( first == 0 && into.frames == 0 ); first += mxf_index_room ) {
		int32_t count = base::least ( mxf_index_room, into.frames - first );
		base::list < uint8_t > body;
		uint8_t uid [ 16 ];

		mxf_uid ( into, uid );
		mxf_tag ( body, 0x3C0A, 16 );
		mxf_bytes ( body, uid, 16 );
		mxf_rate ( body, 0x3F0B, into.rate_top, into.rate_bottom );
		mxf_tag ( body, 0x3F0C, 8 );
		mxf_put ( body, static_cast < uint64_t > ( first ), 8 );
		mxf_tag ( body, 0x3F0D, 8 );
		mxf_put ( body, static_cast < uint64_t > ( count ), 8 );
		mxf_tag ( body, 0x3F05, 4 );
		mxf_put ( body, 0, 4 );
		mxf_tag ( body, 0x3F06, 4 );
		mxf_put ( body, 2, 4 );
		mxf_tag ( body, 0x3F07, 4 );
		mxf_put ( body, 1, 4 );
		mxf_tag ( body, 0x3F08, 1 );
		body.push ( 0 );
		mxf_tag ( body, 0x3F09, 8 + ( sound ? 12 : 6 ) );
		mxf_put ( body, sound ? 2 : 1, 4 );
		mxf_put ( body, 6, 4 );
		mxf_put ( body, 0, 2 );
		mxf_put ( body, 0, 4 );

		if ( sound ) {
			mxf_put ( body, 0, 2 );
			mxf_put ( body, static_cast < uint64_t > ( into.picture_bytes ), 4 );
		}

		mxf_tag ( body, 0x3F0A, 8 + 11 * count );
		mxf_put ( body, static_cast < uint64_t > ( count ), 4 );
		mxf_put ( body, 11, 4 );

		for ( int32_t i = 0; i < count; i++ ) {
			mxf_put ( body, 0, 2 );
			body.push ( 0x80 );
			mxf_put ( body, into.units [ first + i ], 8 );
		}

		mxf_bytes ( out, mxf_index_key, 16 );
		mxf_length ( out, static_cast < uint64_t > ( body.count ( ) ) );
		mxf_bytes ( out, body.data ( ), body.count ( ) );

		if ( into.frames == 0 )
			break;
	}
}

void media::mxf_end ( mxf_writer& into ) {
	base::list < uint8_t > index;
	bool sound = into.sound_rate > 0;
	int64_t footer_at = spill_at ( into.disk, into.file );

	mxf_index ( into, index );
	mxf_partition ( into.file, 0x04, static_cast < uint64_t > ( footer_at ), static_cast < uint64_t > ( into.body_at ), static_cast < uint64_t > ( footer_at ), 0, static_cast < uint64_t > ( index.count ( ) ), 2, 0, sound );
	mxf_bytes ( into.file, index.data ( ), index.count ( ) );
	mxf_bytes ( into.file, mxf_rip_key, 16 );
	mxf_length ( into.file, 3 * 12 + 4 );
	mxf_put ( into.file, 0, 4 );
	mxf_put ( into.file, 0, 8 );
	mxf_put ( into.file, 1, 4 );
	mxf_put ( into.file, static_cast < uint64_t > ( into.body_at ), 8 );
	mxf_put ( into.file, 0, 4 );
	mxf_put ( into.file, static_cast < uint64_t > ( footer_at ), 8 );
	mxf_put ( into.file, 16 + 4 + 3 * 12 + 4, 4 );

	for ( int64_t each : into.footer_fields )
		spill_number ( into.disk, into.file, each, static_cast < uint64_t > ( footer_at ), 8 );

	for ( int64_t each : into.frame_counts )
		spill_number ( into.disk, into.file, each, static_cast < uint64_t > ( into.frames ), 8 );

	for ( int64_t each : into.sample_counts )
		spill_number ( into.disk, into.file, each, static_cast < uint64_t > ( into.sound_frames ), 8 );
}

uint64_t media::mxf_get_number ( const uint8_t* data, int32_t bytes ) {
	uint64_t value = 0;

	for ( int32_t i = 0; i < bytes; i++ )
		value = ( value << 8 ) | data [ i ];

	return value;
}

bool media::mxf_is ( const uint8_t* data, int64_t size ) {
	return size >= 16 && base::same ( data, mxf_partition_key, 13 );
}

bool media::mxf_klv ( const uint8_t* data, int64_t size, int64_t at, int64_t& value_at, int64_t& length ) {
	if ( at + 17 > size )
		return false;

	uint8_t first = data [ at + 16 ];

	if ( first < 0x80 ) {
		length = first;
		value_at = at + 17;
	} else {
		int32_t bytes = first & 0x7F;

		if ( bytes < 1 || bytes > 8 || at + 17 + bytes > size )
			return false;

		length = 0;

		for ( int32_t i = 0; i < bytes; i++ )
			length = ( length << 8 ) | data [ at + 17 + i ];

		value_at = at + 17 + bytes;
	}

	return length >= 0 && value_at + length <= size;
}

void media::mxf_descriptor ( const uint8_t* data, int64_t size, uint8_t kind, mxf_reading& into ) {
	for ( int64_t at = 0; at + 4 <= size; ) {
		uint32_t tag = static_cast < uint32_t > ( data [ at ] << 8 | data [ at + 1 ] );
		int32_t length = data [ at + 2 ] << 8 | data [ at + 3 ];
		const uint8_t* value = data + at + 4;

		if ( at + 4 + length > size )
			return;

		if ( kind == mxf_kind_cdci && tag == 0x3203 && length == 4 )
			into.width = value [ 0 ] << 24 | value [ 1 ] << 16 | value [ 2 ] << 8 | value [ 3 ];

		if ( kind == mxf_kind_cdci && tag == 0x3202 && length == 4 )
			into.height = value [ 0 ] << 24 | value [ 1 ] << 16 | value [ 2 ] << 8 | value [ 3 ];

		if ( kind == mxf_kind_cdci && tag == 0x3201 && length == 16 && value [ 8 ] == 0x04 && value [ 12 ] == 0x71 )
			into.vc3 = true;

		if ( ( kind == mxf_kind_cdci || kind == mxf_kind_track ) && ( tag == 0x3001 || tag == 0x4B01 ) && length == 8 && into.rate_top == 0 ) {
			into.rate_top = value [ 0 ] << 24 | value [ 1 ] << 16 | value [ 2 ] << 8 | value [ 3 ];
			into.rate_bottom = value [ 4 ] << 24 | value [ 5 ] << 16 | value [ 6 ] << 8 | value [ 7 ];
		}

		if ( ( kind == mxf_kind_wave || kind == mxf_kind_sound ) && tag == 0x3D03 && length == 8 )
			into.sound_rate = static_cast < int32_t > ( ( value [ 0 ] << 24 | value [ 1 ] << 16 | value [ 2 ] << 8 | value [ 3 ] ) / base::most ( value [ 4 ] << 24 | value [ 5 ] << 16 | value [ 6 ] << 8 | value [ 7 ], 1 ) );

		if ( ( kind == mxf_kind_wave || kind == mxf_kind_sound ) && tag == 0x3D07 && length == 4 )
			into.channels = value [ 0 ] << 24 | value [ 1 ] << 16 | value [ 2 ] << 8 | value [ 3 ];

		if ( ( kind == mxf_kind_wave || kind == mxf_kind_sound ) && tag == 0x3D01 && length == 4 )
			into.bits = value [ 0 ] << 24 | value [ 1 ] << 16 | value [ 2 ] << 8 | value [ 3 ];

		at += 4 + length;
	}
}

bool media::mxf_read ( film& into ) {
	const uint8_t* data = into.file.data ( );
	int64_t size = into.file.count ( );
	mxf_reading found;
	int64_t at = 0;

	into.frames.clear ( );
	into.setup.clear ( );
	into.audio = sound ( );
	into.audio.samples.clear ( );
	into.width = 0;
	into.height = 0;
	into.raw = false;
	into.prores = false;
	into.vc3 = false;

	if ( !mxf_is ( data, size ) )
		return false;

	while ( at + 17 <= size ) {
		int64_t value_at = 0;
		int64_t length = 0;

		if ( !mxf_klv ( data, size, at, value_at, length ) )
			break;

		const uint8_t* key = data + at;

		if ( base::same ( key, mxf_set_key, 13 ) && key [ 13 ] == 0x01 )
			mxf_descriptor ( data + value_at, length, key [ 14 ], found );

		if ( base::same ( key, mxf_element_key, 12 ) && key [ 12 ] == 0x15 && value_at <= 0x7FFFFFF0 ) {
			uint32_t number = static_cast < uint32_t > ( key [ 12 ] << 24 | key [ 13 ] << 16 | key [ 14 ] << 8 | key [ 15 ] );

			if ( found.picture_number == 0 )
				found.picture_number = number;

			if ( number == found.picture_number && length > 0 ) {
				film_frame& made = into.frames.emplace ( );

				made.at = static_cast < int32_t > ( value_at );
				made.size = static_cast < int32_t > ( length );
			}
		}

		if ( base::same ( key, mxf_element_key, 12 ) && key [ 12 ] == 0x16 && found.bits == 16 && found.channels >= 1 && found.channels <= 16 ) {
			for ( int64_t i = 0; i + 1 < length; i += 2 )
				into.audio.samples.push ( static_cast < float > ( static_cast < int16_t > ( data [ value_at + i ] | data [ value_at + i + 1 ] << 8 ) ) / 32768.0f );
		}

		at = value_at + length;
	}

	if ( into.frames.empty ( ) || found.rate_top <= 0 || found.rate_bottom <= 0 )
		return false;

	into.vc3 = found.vc3 || ( into.frames [ 0 ].size > 5 && data [ into.frames [ 0 ].at ] == 0x00 && data [ into.frames [ 0 ].at + 1 ] == 0x00 && data [ into.frames [ 0 ].at + 2 ] == 0x02 && data [ into.frames [ 0 ].at + 3 ] == 0x80 );
	into.width = found.width;
	into.height = found.height;
	into.rate = static_cast < double > ( found.rate_top ) / static_cast < double > ( found.rate_bottom );
	into.audio.channels = found.channels;
	into.audio.rate = found.sound_rate > 0 ? found.sound_rate : 48000;

	return into.vc3 && into.width > 0 && into.height > 0;
}