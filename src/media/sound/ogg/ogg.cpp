#include "media/sound/ogg/ogg.h"
#include "media/sound/vorbis/vorbis.h"
#include "media/sound/opus/opus.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

bool media::ogg_is ( const uint8_t* data, int64_t size ) {
	return size > 27 && data [ 0 ] == 'O' && data [ 1 ] == 'g' && data [ 2 ] == 'g' && data [ 3 ] == 'S';
}

bool media::ogg_packets ( const uint8_t* data, int64_t size, base::list < uint8_t >& joined, base::list < ogg_packet >& packets ) {
	int64_t at = 0;
	bool have_serial = false;
	uint32_t serial = 0;
	bool open = false;
	int64_t start = 0;

	joined.clear ( );
	packets.clear ( );

	while ( at + 27 <= size ) {
		if ( data [ at ] != 'O' || data [ at + 1 ] != 'g' || data [ at + 2 ] != 'g' || data [ at + 3 ] != 'S' ) {
			at++;

			continue;
		}

		uint8_t flags = data [ at + 5 ];
		int64_t granule = 0;
		uint32_t page_serial = 0;
		int32_t segments = data [ at + 26 ];

		for ( int32_t i = 7; i >= 0; i-- )
			granule = ( granule << 8 ) | data [ at + 6 + i ];

		for ( int32_t i = 3; i >= 0; i-- )
			page_serial = ( page_serial << 8 ) | data [ at + 14 + i ];

		if ( at + 27 + segments > size )
			break;

		const uint8_t* lacing = data + at + 27;
		int64_t body = at + 27 + segments;
		int64_t body_size = 0;

		for ( int32_t i = 0; i < segments; i++ )
			body_size += lacing [ i ];

		if ( body + body_size > size )
			break;

		if ( !have_serial ) {
			serial = page_serial;
			have_serial = true;
		}

		if ( page_serial == serial ) {
			int64_t read = body;
			bool skipping = ( flags & 1 ) && !open;
			int32_t finished = 0;

			for ( int32_t i = 0; i < segments; i++ ) {
				int32_t length = lacing [ i ];

				if ( skipping ) {
					read += length;

					if ( length < 255 )
						skipping = false;

					continue;
				}

				if ( !open ) {
					start = joined.count ( );
					open = true;
				}

				for ( int32_t b = 0; b < length; b++ )
					joined.push ( data [ read + b ] );

				read += length;

				if ( length < 255 ) {
					ogg_packet& made = packets.emplace ( );

					made.at = start;
					made.size = joined.count ( ) - start;
					open = false;
					finished++;
				}
			}

			if ( finished ) {
				packets.back ( ).granule = granule;
				packets.back ( ).page_end = true;
				packets.back ( ).stream_end = ( flags & 4 ) != 0;
			}
		}

		at = body + body_size;
	}

	return !packets.empty ( );
}

bool media::ogg_read_opus ( const base::list < uint8_t >& joined, const base::list < ogg_packet >& packets, sound& out ) {
	opus_head head;

	if ( packets.count ( ) < 3 || !opus_head_read ( joined.data ( ) + packets [ 0 ].at, packets [ 0 ].size, head ) )
		return false;

	base::list < const uint8_t* > pieces;
	base::list < int32_t > sizes;
	int64_t produced = 0;
	int64_t offset = 0;
	int64_t last = -1;
	bool first_page = true;

	for ( int32_t i = 2; i < packets.count ( ); i++ ) {
		const uint8_t* piece = joined.data ( ) + packets [ i ].at;
		int32_t size = static_cast < int32_t > ( packets [ i ].size );
		opus_frames frames;

		pieces.push ( piece );
		sizes.push ( size );

		if ( size > 0 && opus_frames_read ( piece, size, false, frames ) )
			produced += static_cast < int64_t > ( frames.count ) * opus_frame_samples ( frames.toc );

		if ( packets [ i ].page_end && packets [ i ].granule >= 0 ) {
			if ( first_page && !packets [ i ].stream_end && packets [ i ].granule < produced )
				offset = produced - packets [ i ].granule;

			first_page = false;
			last = packets [ i ].granule;
		}
	}

	int64_t total = last >= 0 ? base::most < int64_t > ( 0, last - head.pre_skip ) : -1;

	return opus_packets ( joined.data ( ) + packets [ 0 ].at, packets [ 0 ].size, pieces, sizes, offset + head.pre_skip, total, out );
}

bool media::ogg_read ( const uint8_t* data, int64_t size, sound& out ) {
	base::list < uint8_t > joined;
	base::list < ogg_packet > packets;

	if ( !ogg_packets ( data, size, joined, packets ) )
		return false;

	if ( packets [ 0 ].size >= 8 && __builtin_memcmp ( joined.data ( ) + packets [ 0 ].at, "OpusHead", 8 ) == 0 )
		return ogg_read_opus ( joined, packets, out );

	vorbis_decoder* decoder = new ( base::allocate ( sizeof ( vorbis_decoder ) ) ) vorbis_decoder ( );
	base::list < float > planar;
	bool fine = packets.count ( ) >= 3;

	for ( int32_t i = 0; fine && i < 3; i++ )
		fine = vorbis_header ( *decoder, joined.data ( ) + packets [ i ].at, packets [ i ].size );

	int64_t produced = 0;
	int64_t skip = 0;
	int64_t last = -1;
	bool first_page = true;

	for ( int32_t i = 3; fine && i < packets.count ( ); i++ ) {
		produced += vorbis_packet ( *decoder, joined.data ( ) + packets [ i ].at, packets [ i ].size, planar );

		if ( packets [ i ].page_end && packets [ i ].granule >= 0 ) {
			if ( first_page && !packets [ i ].stream_end && packets [ i ].granule < produced )
				skip = produced - packets [ i ].granule;

			first_page = false;
			last = packets [ i ].granule;
		}
	}

	if ( fine ) {
		int64_t begin = base::least ( skip, produced );
		int64_t finish = last >= 0 ? base::clamp ( skip + last, begin, produced ) : produced;
		base::list < float > kept;

		out.rate = decoder->rate;
		out.channels = decoder->channels == 1 ? 1 : 2;
		out.samples.clear ( );

		for ( int64_t f = begin; f < finish; f++ )
			for ( int32_t c = 0; c < decoder->channels; c++ )
				kept.push ( planar [ static_cast < int32_t > ( f * decoder->channels + c ) ] );

		vorbis_mix ( *decoder, kept, static_cast < int32_t > ( finish - begin ), out.channels, out.samples );
		fine = !out.samples.empty ( );
	}

	decoder->~vorbis_decoder ( );
	base::release ( decoder );

	return fine;
}