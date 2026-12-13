#include "media/sound/opus/opus.h"
#include "media/sound/opus_celt_tables/opus_celt_tables.h"
#include "media/sound/opus_celt_bands/opus_celt_bands.h"
#include "base/math/math.h"

bool media::opus_head_read ( const uint8_t* data, int64_t size, opus_head& out ) {
	if ( size < 19 || __builtin_memcmp ( data, "OpusHead", 8 ) != 0 || ( data [ 8 ] & 0xF0 ) != 0 )
		return false;

	out = opus_head { };
	out.channels = data [ 9 ];
	out.pre_skip = data [ 10 ] | data [ 11 ] << 8;
	out.gain = static_cast < int16_t > ( data [ 16 ] | data [ 17 ] << 8 );
	out.family = data [ 18 ];

	if ( out.channels < 1 )
		return false;

	if ( out.family == 0 ) {
		if ( out.channels > 2 )
			return false;

		out.streams = 1;
		out.coupled = out.channels == 2 ? 1 : 0;
		out.mapping [ 0 ] = 0;
		out.mapping [ 1 ] = 1;

		return true;
	}

	if ( size < 21 + out.channels )
		return false;

	out.streams = data [ 19 ];
	out.coupled = data [ 20 ];

	if ( out.streams < 1 || out.coupled > out.streams || out.streams + out.coupled > 255 )
		return false;

	for ( int32_t c = 0; c < out.channels; c++ ) {
		out.mapping [ c ] = data [ 21 + c ];

		if ( out.mapping [ c ] != 255 && out.mapping [ c ] >= out.streams + out.coupled )
			return false;
	}

	return true;
}

int32_t media::opus_frame_samples ( uint8_t toc ) {
	int32_t config = toc >> 3;

	if ( config < 12 ) {
		int32_t sizes [ 4 ] = { 480, 960, 1920, 2880 };

		return sizes [ config & 3 ];
	}

	if ( config < 16 )
		return ( config & 1 ) ? 960 : 480;

	return 120 << ( config & 3 );
}

int32_t media::opus_size_read ( const uint8_t* data, int32_t length, int32_t& size ) {
	if ( length < 1 ) {
		size = -1;

		return -1;
	}

	if ( data [ 0 ] < 252 ) {
		size = data [ 0 ];

		return 1;
	}

	if ( length < 2 ) {
		size = -1;

		return -1;
	}

	size = 4 * data [ 1 ] + data [ 0 ];

	return 2;
}

bool media::opus_frames_read ( const uint8_t* data, int32_t length, bool self_delimited, opus_frames& out ) {
	out = opus_frames { };

	if ( length < 1 )
		return false;

	const uint8_t* origin = data;
	int32_t frame_samples = opus_frame_samples ( data [ 0 ] );
	bool constant = false;
	int32_t padding = 0;
	int32_t last_size = 0;
	int32_t bytes = 0;

	out.toc = *data++;
	length--;
	last_size = length;

	switch ( out.toc & 3 ) {
		case 0:
			out.count = 1;
			break;
		case 1:
			out.count = 2;
			constant = true;

			if ( !self_delimited ) {
				if ( length & 1 )
					return false;

				last_size = length / 2;
				out.sizes [ 0 ] = last_size;
			}

			break;
		case 2:
			out.count = 2;
			bytes = opus_size_read ( data, length, out.sizes [ 0 ] );
			length -= bytes;

			if ( bytes < 0 || out.sizes [ 0 ] < 0 || out.sizes [ 0 ] > length )
				return false;

			data += bytes;
			last_size = length - out.sizes [ 0 ];
			break;
		default: {
			if ( length < 1 )
				return false;

			int32_t header = *data++;

			out.count = header & 0x3F;

			if ( out.count <= 0 || frame_samples * out.count > 5760 )
				return false;

			length--;

			if ( header & 0x40 ) {
				int32_t piece = 0;

				do {
					if ( length <= 0 )
						return false;

					piece = *data++;
					length--;

					int32_t taken = piece == 255 ? 254 : piece;

					length -= taken;
					padding += taken;
				} while ( piece == 255 );
			}

			if ( length < 0 )
				return false;

			constant = !( header & 0x80 );

			if ( !constant ) {
				last_size = length;

				for ( int32_t i = 0; i < out.count - 1; i++ ) {
					bytes = opus_size_read ( data, length, out.sizes [ i ] );
					length -= bytes;

					if ( bytes < 0 || out.sizes [ i ] < 0 || out.sizes [ i ] > length )
						return false;

					data += bytes;
					last_size -= bytes + out.sizes [ i ];
				}

				if ( last_size < 0 )
					return false;
			}
			else if ( !self_delimited ) {
				last_size = length / out.count;

				if ( last_size * out.count != length )
					return false;

				for ( int32_t i = 0; i < out.count - 1; i++ )
					out.sizes [ i ] = last_size;
			}
		}
	}

	if ( self_delimited ) {
		int32_t& last = out.sizes [ out.count - 1 ];

		bytes = opus_size_read ( data, length, last );
		length -= bytes;

		if ( bytes < 0 || last < 0 || last > length )
			return false;

		data += bytes;

		if ( constant ) {
			if ( last * out.count > length )
				return false;

			for ( int32_t i = 0; i < out.count - 1; i++ )
				out.sizes [ i ] = last;
		}
		else if ( bytes + last > last_size )
			return false;
	}
	else {
		if ( last_size > 1275 )
			return false;

		out.sizes [ out.count - 1 ] = last_size;
	}

	for ( int32_t i = 0; i < out.count; i++ ) {
		out.data [ i ] = data;
		data += out.sizes [ i ];
	}

	out.used = padding + static_cast < int32_t > ( data - origin );

	return true;
}

void media::opus_stream_prepare ( opus_stream& stream, int32_t channels ) {
	stream.channels = channels;
	stream.stream_channels = channels;
	stream.mode = 0;
	stream.previous_mode = 0;
	stream.bandwidth = 0;
	stream.frame_size = 120;
	stream.previous_redundancy = false;
	celt_prepare ( stream.celt, channels );
}

int32_t media::opus_stream_frame ( opus_stream& stream, const uint8_t* data, int32_t length, float* pcm, int32_t frame_size ) {
	int32_t audio_size = stream.frame_size;
	int32_t mode = stream.mode;
	int32_t channels = stream.channels;

	if ( length <= 1 || data == nullptr ) {
		for ( int32_t i = 0; i < frame_size * channels; i++ )
			pcm [ i ] = 0.0f;

		return frame_size;
	}

	if ( audio_size > frame_size )
		return -1;

	opus_range from;

	opus_range_start ( from, data, static_cast < uint32_t > ( length ) );

	if ( mode != opus_mode_celt ) {
		for ( int32_t i = 0; i < audio_size * channels; i++ )
			pcm [ i ] = 0.0f;

		stream.previous_mode = mode;
		stream.previous_redundancy = false;

		return audio_size;
	}

	int32_t end_band = 21;

	switch ( stream.bandwidth ) {
		case opus_narrowband:
			end_band = 13;
			break;
		case opus_mediumband:
		case opus_wideband:
			end_band = 17;
			break;
		case opus_superwideband:
			end_band = 19;
			break;
		default:
			end_band = 21;
	}

	stream.celt.end = end_band;
	stream.celt.stream_channels = stream.stream_channels;
	stream.celt.start = 0;

	if ( mode != stream.previous_mode && stream.previous_mode > 0 && !stream.previous_redundancy )
		celt_reset ( stream.celt );

	int32_t result = celt_decode ( stream.celt, from, length, pcm, base::least ( 960, audio_size ) );

	stream.previous_mode = mode;
	stream.previous_redundancy = false;

	return result < 0 ? result : audio_size;
}

int32_t media::opus_stream_packet ( opus_stream& stream, const uint8_t* data, int32_t length, bool self_delimited, int32_t& used ) {
	opus_frames frames;

	if ( !opus_frames_read ( data, length, self_delimited, frames ) )
		return -1;

	uint8_t toc = frames.toc;
	int32_t config = toc >> 3;

	stream.mode = ( toc & 0x80 ) ? opus_mode_celt : ( toc & 0x60 ) == 0x60 ? opus_mode_hybrid : opus_mode_silk;

	if ( stream.mode == opus_mode_silk )
		stream.bandwidth = opus_narrowband + ( config >> 2 );
	else if ( stream.mode == opus_mode_hybrid )
		stream.bandwidth = opus_superwideband + ( ( config >> 1 ) & 1 );
	else {
		int32_t bands [ 4 ] = { opus_narrowband, opus_wideband, opus_superwideband, opus_fullband };

		stream.bandwidth = bands [ ( config - 16 ) >> 2 ];
	}

	stream.frame_size = opus_frame_samples ( toc );
	stream.stream_channels = ( toc & 4 ) ? 2 : 1;
	used = frames.used;

	int32_t produced = 0;

	for ( int32_t i = 0; i < frames.count; i++ ) {
		int32_t result = opus_stream_frame ( stream, frames.data [ i ], frames.sizes [ i ], stream.pcm + produced * stream.channels, 5760 - produced );

		if ( result < 0 )
			return result;

		produced += result;
	}

	return produced;
}

bool media::opus_prepare ( opus_decoder& decoder, const opus_head& head ) {
	opus_release ( decoder );
	decoder.head = head;

	for ( int32_t s = 0; s < head.streams; s++ ) {
		opus_stream* stream = new ( base::allocate ( sizeof ( opus_stream ) ) ) opus_stream ( );

		opus_stream_prepare ( *stream, s < head.coupled ? 2 : 1 );
		decoder.streams.push ( stream );
	}

	return true;
}

void media::opus_release ( opus_decoder& decoder ) {
	for ( int32_t s = 0; s < decoder.streams.count ( ); s++ ) {
		decoder.streams [ s ]->~opus_stream ( );
		base::release ( decoder.streams [ s ] );
	}

	decoder.streams.clear ( );
}

int32_t media::opus_packet ( opus_decoder& decoder, const uint8_t* data, int32_t length, base::list < float >& interleaved ) {
	int32_t frames = -1;
	int32_t streams = decoder.streams.count ( );

	for ( int32_t s = 0; s < streams; s++ ) {
		int32_t used = 0;
		int32_t produced = opus_stream_packet ( *decoder.streams [ s ], data, length, s != streams - 1, used );

		if ( produced < 0 || ( frames >= 0 && produced != frames ) )
			return -1;

		frames = produced;
		data += used;
		length -= used;
	}

	const opus_head& head = decoder.head;
	float gain = head.gain != 0 ? celt_exp2 ( 6.48814081e-4f * static_cast < float > ( head.gain ) ) : 1.0f;

	for ( int32_t i = 0; i < frames; i++ )
		for ( int32_t c = 0; c < head.channels; c++ ) {
			int32_t index = head.mapping [ c ];
			float value = 0.0f;

			if ( index != 255 ) {
				if ( index < 2 * head.coupled )
					value = decoder.streams [ index >> 1 ]->pcm [ i * 2 + ( index & 1 ) ];
				else {
					opus_stream& stream = *decoder.streams [ index - head.coupled ];

					value = stream.pcm [ i * stream.channels ];
				}
			}

			interleaved.push ( value * gain );
		}

	return frames;
}

bool media::opus_packets ( const uint8_t* head, int64_t head_size, const base::list < const uint8_t* >& packets, const base::list < int32_t >& sizes, int64_t skip, int64_t total, sound& out ) {
	opus_head info;

	if ( !opus_head_read ( head, head_size, info ) )
		return false;

	opus_decoder* decoder = new ( base::allocate ( sizeof ( opus_decoder ) ) ) opus_decoder ( );
	base::list < float > interleaved;
	int64_t produced = 0;
	bool fine = opus_prepare ( *decoder, info );

	for ( int32_t i = 0; fine && i < packets.count ( ); i++ ) {
		int32_t frames = opus_packet ( *decoder, packets [ i ], sizes [ i ], interleaved );

		if ( frames < 0 )
			fine = false;
		else
			produced += frames;
	}

	if ( fine ) {
		int64_t begin = base::clamp < int64_t > ( skip, 0, produced );
		int64_t finish = total >= 0 ? base::clamp < int64_t > ( begin + total, begin, produced ) : produced;

		out.rate = 48000;
		out.channels = info.channels == 1 ? 1 : 2;
		out.samples.clear ( );
		sound_fold ( interleaved.data ( ) + begin * info.channels, static_cast < int32_t > ( finish - begin ), info.channels, out.channels, out.samples );
		fine = !out.samples.empty ( );
	}

	opus_release ( *decoder );
	decoder->~opus_decoder ( );
	base::release ( decoder );

	return fine;
}