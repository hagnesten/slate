#include "media/video/mkv/mkv.h"
#include "media/sound/aac/aac.h"
#include "media/sound/aac_tables/aac_tables.h"
#include "media/sound/mp3/mp3.h"
#include "media/sound/vorbis/vorbis.h"
#include "media/sound/opus/opus.h"
#include "media/video/vp9/vp9.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

void media::mkv_id ( base::list < uint8_t >& out, uint32_t id ) {
	bool started = false;

	for ( int32_t i = 3; i >= 0; i-- ) {
		uint8_t part = static_cast < uint8_t > ( id >> ( i * 8 ) );

		started = started || part != 0;

		if ( started )
			out.push ( part );
	}
}

void media::mkv_open ( mkv_writer& into, uint32_t id ) {
	mkv_id ( into.file, id );
	into.open.push ( spill_at ( into.disk, into.file ) );
	into.file.push ( 0x01 );

	for ( int32_t i = 0; i < 7; i++ )
		into.file.push ( 0 );
}

void media::mkv_close ( mkv_writer& into ) {
	int64_t at = into.open.back ( );
	uint64_t size = static_cast < uint64_t > ( spill_at ( into.disk, into.file ) - at - 8 );

	into.open.pop ( );
	spill_number ( into.disk, into.file, at + 1, size, 7 );
}

void media::mkv_seek_entry ( mkv_writer& into, uint32_t id, int32_t slot ) {
	mkv_open ( into, 0x4DBB );
	mkv_id ( into.file, 0x53AB );
	into.file.push ( 0x84 );
	mkv_id ( into.file, id );
	mkv_id ( into.file, 0x53AC );
	into.file.push ( 0x88 );
	into.seek_at [ slot ] = spill_at ( into.disk, into.file );

	for ( int32_t i = 0; i < 8; i++ )
		into.file.push ( 0 );

	mkv_close ( into );
}

void media::mkv_seek_fill ( mkv_writer& into, int32_t slot ) {
	spill_number ( into.disk, into.file, into.seek_at [ slot ], static_cast < uint64_t > ( spill_at ( into.disk, into.file ) - into.segment_at ), 8 );
}

void media::mkv_number ( mkv_writer& into, uint32_t id, uint64_t value ) {
	mkv_id ( into.file, id );
	into.file.push ( 0x88 );

	for ( int32_t i = 7; i >= 0; i-- )
		into.file.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );
}

void media::mkv_words ( mkv_writer& into, uint32_t id, const char* text ) {
	int32_t size = base::length ( text );

	mkv_id ( into.file, id );
	into.file.push ( static_cast < uint8_t > ( 0x80 | size ) );

	for ( int32_t i = 0; i < size; i++ )
		into.file.push ( static_cast < uint8_t > ( text [ i ] ) );
}

void media::mkv_real ( mkv_writer& into, uint32_t id, double value ) {
	mkv_bits bits;

	bits.real = value;
	mkv_number ( into, id, bits.whole );
}

void media::mkv_block ( mkv_writer& into, int32_t track, const uint8_t* data, int64_t size ) {
	mkv_block_at ( into, track, data, size, 0 );
}

void media::mkv_block_at ( mkv_writer& into, int32_t track, const uint8_t* data, int64_t size, int32_t relative ) {
	uint64_t whole = static_cast < uint64_t > ( size + 4 );
	uint16_t stamp = static_cast < uint16_t > ( static_cast < int16_t > ( relative ) );

	into.file.reserve ( into.file.count ( ) + static_cast < int32_t > ( size ) + 16 );
	into.file.push ( 0xA3 );
	into.file.push ( 0x01 );

	for ( int32_t i = 6; i >= 0; i-- )
		into.file.push ( static_cast < uint8_t > ( whole >> ( i * 8 ) ) );

	into.file.push ( static_cast < uint8_t > ( 0x80 | track ) );
	into.file.push ( static_cast < uint8_t > ( stamp >> 8 ) );
	into.file.push ( static_cast < uint8_t > ( stamp ) );

	if ( track == 1 )
		into.flags_at = spill_at ( into.disk, into.file );

	into.file.push ( 0x80 );

	for ( int64_t i = 0; i < size; i++ )
		into.file.push ( data [ i ] );
}

void media::mkv_begin ( mkv_writer& into, int32_t width, int32_t height, double rate, int32_t sound_rate, const uint8_t* setup, int32_t setup_size, bool webm ) {
	into = mkv_writer { };
	into.width = width;
	into.height = height;
	into.rate = rate > 0.0 ? rate : 24.0;
	into.sound_rate = webm ? 0 : sound_rate;
	sound_rate = into.sound_rate;
	mkv_open ( into, 0x1A45DFA3 );
	mkv_number ( into, 0x4286, 1 );
	mkv_number ( into, 0x42F7, 1 );
	mkv_number ( into, 0x42F2, 4 );
	mkv_number ( into, 0x42F3, 8 );
	mkv_words ( into, 0x4282, webm ? "webm" : "matroska" );
	mkv_number ( into, 0x4287, 4 );
	mkv_number ( into, 0x4285, 2 );
	mkv_close ( into );
	mkv_open ( into, 0x18538067 );
	into.segment_at = spill_at ( into.disk, into.file );
	mkv_open ( into, 0x114D9B74 );
	mkv_seek_entry ( into, 0x1549A966, 0 );
	mkv_seek_entry ( into, 0x1654AE6B, 1 );
	mkv_seek_entry ( into, 0x1C53BB6B, 2 );
	mkv_close ( into );
	mkv_seek_fill ( into, 0 );
	mkv_open ( into, 0x1549A966 );
	mkv_number ( into, 0x2AD7B1, 1000000 );
	mkv_words ( into, 0x4D80, "Slate" );
	mkv_words ( into, 0x5741, "Slate" );
	into.length_at = spill_at ( into.disk, into.file ) + 3;
	mkv_real ( into, 0x4489, 0.0 );
	mkv_close ( into );
	mkv_seek_fill ( into, 1 );
	mkv_open ( into, 0x1654AE6B );
	mkv_open ( into, 0xAE );
	mkv_number ( into, 0xD7, 1 );
	mkv_number ( into, 0x73C5, 1 );
	mkv_number ( into, 0x83, 1 );
	mkv_number ( into, 0x9C, 0 );
	mkv_words ( into, 0x86, webm ? "V_VP8" : setup_size > 0 ? "V_MPEG4/ISO/AVC" : "V_MJPEG" );

	if ( setup_size > 0 ) {
		mkv_id ( into.file, 0x63A2 );
		into.file.push ( 0x40 | static_cast < uint8_t > ( setup_size >> 8 ) );
		into.file.push ( static_cast < uint8_t > ( setup_size ) );

		for ( int32_t i = 0; i < setup_size; i++ )
			into.file.push ( setup [ i ] );
	}

	mkv_number ( into, 0x23E383, static_cast < uint64_t > ( 1000000000.0 / into.rate + 0.5 ) );
	mkv_open ( into, 0xE0 );
	mkv_number ( into, 0xB0, static_cast < uint64_t > ( width ) );
	mkv_number ( into, 0xBA, static_cast < uint64_t > ( height ) );
	mkv_close ( into );
	mkv_close ( into );

	if ( sound_rate > 0 ) {
		mkv_open ( into, 0xAE );
		mkv_number ( into, 0xD7, 2 );
		mkv_number ( into, 0x73C5, 2 );
		mkv_number ( into, 0x83, 2 );
		mkv_number ( into, 0x9C, 0 );
		mkv_words ( into, 0x86, "A_PCM/INT/LIT" );
		mkv_open ( into, 0xE1 );
		mkv_real ( into, 0xB5, static_cast < double > ( sound_rate ) );
		mkv_number ( into, 0x9F, 2 );
		mkv_number ( into, 0x6264, 16 );
		mkv_close ( into );
		mkv_close ( into );
	}

	mkv_close ( into );
}

void media::mkv_frame ( mkv_writer& into, const uint8_t* data, int32_t size ) {
	if ( into.grouped ) {
		mkv_close ( into );
		spill_flush ( into.disk, into.file );
	}

	uint64_t time = static_cast < uint64_t > ( static_cast < double > ( into.frames ) * 1000.0 / into.rate + 0.5 );

	into.clusters.push ( spill_at ( into.disk, into.file ) - into.segment_at );
	into.cluster_times.push ( time );
	mkv_open ( into, 0x1F43B675 );
	mkv_number ( into, 0xE7, time );
	mkv_block ( into, 1, data, size );
	into.grouped = true;
	into.frames++;
}

void media::mkv_frame_shown ( mkv_writer& into, const uint8_t* data, int32_t size, int32_t display ) {
	if ( into.grouped ) {
		mkv_close ( into );
		spill_flush ( into.disk, into.file );
	}

	uint64_t time = static_cast < uint64_t > ( static_cast < double > ( into.frames ) * 1000.0 / into.rate + 0.5 );
	int64_t shown = static_cast < int64_t > ( static_cast < double > ( display ) * 1000.0 / into.rate + 0.5 );

	into.clusters.push ( spill_at ( into.disk, into.file ) - into.segment_at );
	into.cluster_times.push ( time );
	mkv_open ( into, 0x1F43B675 );
	mkv_number ( into, 0xE7, time );
	mkv_block_at ( into, 1, data, size, static_cast < int32_t > ( shown - static_cast < int64_t > ( time ) ) );
	into.grouped = true;
	into.frames++;
}

void media::mkv_not_key ( mkv_writer& into ) {
	const uint8_t plain = 0;

	if ( into.flags_at >= 0 && into.flags_at < spill_at ( into.disk, into.file ) )
		spill_patch ( into.disk, into.file, into.flags_at, &plain, 1 );
}

void media::mkv_sound ( mkv_writer& into, const float* stereo, int32_t frames ) {
	base::list < uint8_t > packed;

	if ( into.sound_rate < 1 || frames < 1 || !into.grouped )
		return;

	packed.reserve ( frames * 4 );

	for ( int32_t i = 0; i < frames * 2; i++ ) {
		float scaled = base::clamp ( stereo [ i ], -1.0f, 1.0f ) * 32767.0f;
		int32_t whole = static_cast < int32_t > ( scaled < 0.0f ? scaled - 0.5f : scaled + 0.5f );

		packed.push ( static_cast < uint8_t > ( whole ) );
		packed.push ( static_cast < uint8_t > ( whole >> 8 ) );
	}

	int64_t heard = static_cast < int64_t > ( static_cast < double > ( into.sound_frames ) * 1000.0 / into.sound_rate + 0.5 );
	int64_t cluster = into.cluster_times.empty ( ) ? 0 : static_cast < int64_t > ( into.cluster_times.back ( ) );

	mkv_block_at ( into, 2, packed.data ( ), packed.count ( ), static_cast < int32_t > ( heard - cluster ) );
	into.sound_frames += frames;
}

void media::mkv_end ( mkv_writer& into ) {
	mkv_bits bits;

	if ( into.grouped )
		mkv_close ( into );

	into.grouped = false;
	mkv_seek_fill ( into, 2 );
	mkv_open ( into, 0x1C53BB6B );

	for ( int32_t i = 0; i < into.clusters.count ( ); i++ ) {
		mkv_open ( into, 0xBB );
		mkv_number ( into, 0xB3, into.cluster_times [ i ] );
		mkv_open ( into, 0xB7 );
		mkv_number ( into, 0xF7, 1 );
		mkv_number ( into, 0xF1, static_cast < uint64_t > ( into.clusters [ i ] ) );
		mkv_close ( into );
		mkv_close ( into );
	}

	mkv_close ( into );
	mkv_close ( into );
	bits.real = static_cast < double > ( into.frames ) * 1000.0 / into.rate;
	spill_number ( into.disk, into.file, into.length_at, bits.whole, 8 );
}

bool media::mkv_is ( const uint8_t* data, int64_t size ) {
	return size > 32 && data [ 0 ] == 0x1A && data [ 1 ] == 0x45 && data [ 2 ] == 0xDF && data [ 3 ] == 0xA3;
}

uint64_t media::mkv_whole ( const uint8_t* at, int64_t size ) {
	uint64_t value = 0;

	for ( int64_t i = 0; i < size && i < 8; i++ )
		value = value << 8 | at [ i ];

	return value;
}

bool media::mkv_head ( const uint8_t* data, int64_t to, int64_t& at, uint32_t& id, int64_t& size ) {
	int32_t id_size = 1;
	int32_t size_size = 1;

	if ( at >= to || data [ at ] == 0 )
		return false;

	while ( id_size < 4 && !( data [ at ] & 0x80 >> ( id_size - 1 ) ) )
		id_size++;

	if ( !( data [ at ] & 0x80 >> ( id_size - 1 ) ) || at + id_size >= to )
		return false;

	id = static_cast < uint32_t > ( mkv_whole ( data + at, id_size ) );
	at += id_size;

	if ( data [ at ] == 0 )
		return false;

	while ( size_size < 8 && !( data [ at ] & 0x80 >> ( size_size - 1 ) ) )
		size_size++;

	if ( at + size_size > to )
		return false;

	uint64_t raw = mkv_whole ( data + at, size_size ) & ( ( 1ull << ( size_size * 7 ) ) - 1 );

	at += size_size;
	size = raw == ( 1ull << ( size_size * 7 ) ) - 1 ? to - at : static_cast < int64_t > ( raw );

	return size >= 0 && at + size <= to;
}

void media::mkv_laced ( mkv_reader& state, const uint8_t* data, int64_t at, int64_t size ) {
	int32_t kind = ( data [ at + 3 ] >> 1 ) & 3;
	int32_t count = data [ at + 4 ] + 1;
	int64_t read = at + 5;
	int64_t end = at + size;
	base::list < int64_t > sizes;
	int64_t total = 0;

	if ( kind == 2 ) {
		for ( int32_t i = 0; i < count; i++ )
			sizes.push ( ( end - read ) / count );
	} else if ( kind == 1 ) {
		for ( int32_t i = 0; i + 1 < count; i++ ) {
			int64_t length = 0;

			while ( read < end && data [ read ] == 255 )
				length += data [ read++ ];

			if ( read >= end )
				return;

			length += data [ read++ ];
			sizes.push ( length );
			total += length;
		}

		sizes.push ( end - read - total );
	} else {
		int64_t previous = 0;

		for ( int32_t i = 0; i + 1 < count; i++ ) {
			if ( read >= end )
				return;

			int32_t width = 1;

			while ( width < 8 && !( data [ read ] & ( 0x80 >> ( width - 1 ) ) ) )
				width++;

			if ( read + width > end )
				return;

			int64_t raw = static_cast < int64_t > ( mkv_whole ( data + read, width ) & ( ( 1ull << ( width * 7 ) ) - 1 ) );

			read += width;

			int64_t length = i == 0 ? raw : previous + raw - ( ( 1ll << ( width * 7 - 1 ) ) - 1 );

			sizes.push ( length );
			total += length;
			previous = length;
		}

		sizes.push ( end - read - total );
	}

	for ( int64_t each : sizes ) {
		if ( each < 0 || read + each > end )
			return;

		state.packets.push ( data + read );
		state.packet_sizes.push ( static_cast < int32_t > ( each ) );
		read += each;
	}
}

void media::mkv_take_block ( mkv_reader& state, const uint8_t* data, int64_t at, int64_t size ) {
	if ( size < 5 || !( data [ at ] & 0x80 ) )
		return;

	uint64_t number = data [ at ] & 0x7F;
	int32_t offset = static_cast < int16_t > ( data [ at + 1 ] << 8 | data [ at + 2 ] );
	bool laced = ( data [ at + 3 ] & 0x06 ) != 0;
	uint64_t time = state.group_time + static_cast < uint64_t > ( offset );

	if ( laced ) {
		if ( number == state.sound_track && state.sound_kind )
			mkv_laced ( state, data, at, size );

		return;
	}

	if ( number == state.picture_track && at + 4 < 0x7FFFFFF0 ) {
		if ( state.picture_vp8 ) {
			film_frame& packet = state.into->packets.emplace ( );

			packet.at = static_cast < int32_t > ( at + 4 );
			packet.size = static_cast < int32_t > ( size - 4 );

			if ( !( data [ at + 4 ] & 0x10 ) )
				return;
		}

		if ( state.picture_vp9 ) {
			film_frame& packet = state.into->packets.emplace ( );
			bool key = false;
			bool shown = false;

			packet.at = static_cast < int32_t > ( at + 4 );
			packet.size = static_cast < int32_t > ( size - 4 );

			if ( !vp9_packet_info ( data + at + 4, size - 4, key, shown ) || !shown )
				return;
		}

		film_frame& made = state.into->frames.emplace ( );

		made.at = static_cast < int32_t > ( at + 4 );
		made.size = static_cast < int32_t > ( size - 4 );

		if ( state.into->frames.count ( ) == 1 )
			state.first_time = time;

		state.last_time = time;
	}

	state.sound_last = number == state.sound_track;

	if ( number != state.sound_track )
		return;

	if ( state.sound_kind ) {
		state.packets.push ( data + at + 4 );
		state.packet_sizes.push ( static_cast < int32_t > ( size - 4 ) );

		return;
	}

	for ( const mkv_track& each : state.tracks ) {
		if ( each.number != number )
			continue;

		int32_t bytes = each.bits / 8;

		for ( int64_t i = 4; i + bytes <= size; i += bytes ) {
			const uint8_t* part = data + at + i;
			int32_t value = bytes == 2 ? static_cast < int16_t > ( part [ 0 ] | part [ 1 ] << 8 ) : static_cast < int32_t > ( static_cast < uint32_t > ( part [ 0 ] | part [ 1 ] << 8 | part [ 2 ] << 16 ) << 8 ) >> 8;

			state.into->audio.samples.push ( static_cast < float > ( value ) / ( bytes == 2 ? 32768.0f : 8388608.0f ) );
		}
	}
}

void media::mkv_walk ( mkv_reader& state, const uint8_t* data, int64_t from, int64_t to, int32_t depth ) {
	for ( int64_t at = from; at < to; ) {
		uint32_t id = 0;
		int64_t size = 0;
		mkv_bits bits;

		if ( !mkv_head ( data, to, at, id, size ) )
			return;

		const uint8_t* in = data + at;
		bool inside = id == 0x18538067 || id == 0x1654AE6B || id == 0xAE || id == 0xE0 || id == 0xE1 || id == 0x1F43B675 || id == 0xA0 || id == 0x1549A966;

		if ( id == 0xAE )
			state.tracks.emplace ( );

		if ( id == 0x1F43B675 && state.picture_track == 0 && state.sound_track == 0 ) {
			for ( const mkv_track& each : state.tracks ) {
				bool pictures = each.kind == 1 && ( each.codec.is ( "V_MJPEG" ) || each.codec.is ( "V_VP8" ) || each.codec.is ( "V_VP9" ) || each.codec.is ( "V_AV1" ) || ( ( each.codec.is ( "V_MPEG4/ISO/AVC" ) || each.codec.is ( "V_MPEGH/ISO/HEVC" ) ) && !each.setup.empty ( ) ) );
				bool sounds = each.kind == 2 && each.codec.is ( "A_PCM/INT/LIT" ) && ( each.bits == 16 || each.bits == 24 ) && each.channels >= 1;
				bool advanced = each.kind == 2 && base::starts ( each.codec.get ( ), "A_AAC" );
				bool layered = each.kind == 2 && each.codec.is ( "A_MPEG/L3" );
				bool spoken = each.kind == 2 && each.codec.is ( "A_VORBIS" ) && !each.setup.empty ( );
				bool voiced = each.kind == 2 && each.codec.is ( "A_OPUS" ) && !each.setup.empty ( );

				if ( pictures && state.picture_track == 0 ) {
					state.picture_track = each.number;
					state.picture_vp8 = each.codec.is ( "V_VP8" );
					state.picture_vp9 = each.codec.is ( "V_VP9" );
				}

				if ( ( sounds || advanced || layered || spoken || voiced ) && state.sound_track == 0 ) {
					state.sound_track = each.number;
					state.sound_kind = advanced ? 1 : layered ? 2 : spoken ? 3 : voiced ? 4 : 0;
				}
			}
		}

		if ( inside && depth < 8 )
			mkv_walk ( state, data, at, at + size, depth + 1 );

		if ( id == 0x2AD7B1 )
			state.scale = mkv_whole ( in, size );

		if ( id == 0xE7 )
			state.group_time = mkv_whole ( in, size );

		if ( ( id == 0xA3 || id == 0xA1 ) && ( state.picture_track != 0 || state.sound_track != 0 ) )
			mkv_take_block ( state, data, at, size );

		if ( id == 0x75A2 && state.sound_last && size >= 1 && size <= 8 ) {
			uint64_t raw = mkv_whole ( in, size );
			int32_t shift = 64 - static_cast < int32_t > ( size ) * 8;

			state.padding = shift > 0 ? static_cast < int64_t > ( raw << shift ) >> shift : static_cast < int64_t > ( raw );
		}

		if ( !state.tracks.empty ( ) && depth >= 2 ) {
			mkv_track& track = state.tracks.back ( );

			if ( id == 0xD7 )
				track.number = mkv_whole ( in, size );

			if ( id == 0x83 )
				track.kind = mkv_whole ( in, size );

			if ( id == 0x86 )
				track.codec = base::text ( reinterpret_cast < const char* > ( in ), static_cast < int32_t > ( base::least ( size, static_cast < int64_t > ( 60 ) ) ) );

			for ( int64_t i = 0; id == 0x63A2 && track.setup.count ( ) < size && i < size; i++ )
				track.setup.push ( in [ i ] );

			if ( id == 0x23E383 )
				track.each = mkv_whole ( in, size );

			if ( id == 0x56AA )
				track.codec_delay = mkv_whole ( in, size );

			if ( id == 0xB0 )
				track.width = static_cast < int32_t > ( mkv_whole ( in, size ) );

			if ( id == 0xBA )
				track.height = static_cast < int32_t > ( mkv_whole ( in, size ) );

			if ( id == 0x9F )
				track.channels = static_cast < int32_t > ( mkv_whole ( in, size ) );

			if ( id == 0x6264 )
				track.bits = static_cast < int32_t > ( mkv_whole ( in, size ) );

			if ( id == 0xB5 && size == 8 ) {
				bits.whole = mkv_whole ( in, 8 );
				track.sound_rate = bits.real;
			}

			if ( id == 0xB5 && size == 4 ) {
				bits.small_whole = static_cast < uint32_t > ( mkv_whole ( in, 4 ) );
				track.sound_rate = static_cast < double > ( bits.small_real );
			}
		}

		at += size;
	}
}

bool media::mkv_read ( film& into ) {
	const uint8_t* data = into.file.data ( );
	int64_t size = into.file.count ( );
	mkv_reader state;

	into.frames.clear ( );
	into.packets.clear ( );
	into.setup.clear ( );
	into.audio = sound ( );
	into.audio.samples.clear ( );
	into.width = 0;
	into.height = 0;
	into.raw = false;
	into.vp8 = false;
	into.vp9 = false;
	into.hevc = false;
	into.av1 = false;

	if ( !mkv_is ( data, size ) )
		return false;

	state.into = &into;
	mkv_walk ( state, data, 0, size, 0 );

	for ( const mkv_track& each : state.tracks ) {
		if ( each.number == state.picture_track && each.number != 0 ) {
			double span = static_cast < double > ( state.last_time - state.first_time ) * static_cast < double > ( state.scale ) / 1000000000.0;

			into.width = each.width;
			into.height = each.height;
			into.vp8 = each.codec.is ( "V_VP8" );
			into.vp9 = each.codec.is ( "V_VP9" );
			into.hevc = each.codec.is ( "V_MPEGH/ISO/HEVC" );
			into.av1 = each.codec.is ( "V_AV1" );
			into.setup = into.vp8 || into.vp9 ? base::list < uint8_t > ( ) : each.setup;
			into.rate = each.each > 0 ? 1000000000.0 / static_cast < double > ( each.each ) : span > 0.0 ? static_cast < double > ( into.frames.count ( ) - 1 ) / span : 24.0;
		}

		if ( each.number == state.sound_track && each.number != 0 ) {
			into.audio.channels = each.channels;
			into.audio.rate = static_cast < int32_t > ( each.sound_rate + 0.5 );

			if ( state.sound_kind ) {
				base::list < uint8_t > setup = each.setup;
				base::list < uint8_t > joined;
				bool read = false;

				if ( state.sound_kind == 1 && setup.empty ( ) ) {
					int32_t index = 0;

					while ( index < 12 && aac_rates [ index ] > into.audio.rate )
						index++;

					setup.push ( static_cast < uint8_t > ( 2 << 3 | index >> 1 ) );
					setup.push ( static_cast < uint8_t > ( ( index & 1 ) << 7 | each.channels << 3 ) );
				}

				if ( state.sound_kind == 1 ) {
					read = aac_packets ( setup.data ( ), setup.count ( ), state.packets, state.packet_sizes, into.audio );
				} else if ( state.sound_kind == 3 ) {
					read = vorbis_packets ( setup.data ( ), setup.count ( ), state.packets, state.packet_sizes, into.audio );
				} else if ( state.sound_kind == 4 ) {
					opus_head head;
					int64_t skip = 0;

					if ( each.codec_delay == 0 && opus_head_read ( setup.data ( ), setup.count ( ), head ) )
						skip = head.pre_skip;

					read = opus_packets ( setup.data ( ), setup.count ( ), state.packets, state.packet_sizes, skip, -1, into.audio );
				} else {
					for ( int32_t p = 0; p < state.packets.count ( ); p++ )
						for ( int32_t b = 0; b < state.packet_sizes [ p ]; b++ )
							joined.push ( state.packets [ p ] [ b ] );

					read = mp3_read ( joined.data ( ), joined.count ( ), into.audio );
				}

				if ( !read ) {
					into.audio = sound ( );
				} else {
					int32_t channels = into.audio.channels;
					int64_t total = into.audio.samples.count ( ) / channels;
					int64_t skip = base::clamp < int64_t > ( static_cast < int64_t > ( static_cast < double > ( each.codec_delay ) * into.audio.rate / 1.0e9 + 0.5 ), 0, total );
					int64_t cut = base::clamp < int64_t > ( static_cast < int64_t > ( static_cast < double > ( state.padding ) * into.audio.rate / 1.0e9 + 0.5 ), 0, total - skip );
					int64_t kept = total - skip - cut;

					if ( skip )
						base::copy ( into.audio.samples.data ( ), into.audio.samples.data ( ) + skip * channels, static_cast < size_t > ( kept * channels ) * sizeof ( float ) );

					into.audio.samples.resize ( static_cast < int32_t > ( kept * channels ) );
				}
			}
		}
	}

	return into.width > 0 && into.height > 0 && !into.frames.empty ( );
}