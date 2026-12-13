#include "media/images/psd_layers/psd_layers.h"
#include "media/images/tiff/tiff.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const char* media::psd_blend_name ( uint32_t key ) {
	const uint32_t keys [ 27 ] = { 0x6E6F726Du, 0x64697373u, 0x6461726Bu, 0x6D756C20u, 0x69646976u, 0x6C62726Eu, 0x646B436Cu, 0x6C697465u, 0x7363726Eu, 0x64697620u, 0x6C646467u, 0x6C67436Cu, 0x6F766572u, 0x734C6974u, 0x684C6974u, 0x764C6974u, 0x6C4C6974u, 0x704C6974u, 0x684D6978u, 0x64696666u, 0x736D7564u, 0x66737562u, 0x66646976u, 0x68756520u, 0x73617420u, 0x636F6C72u, 0x6C756D20u };
	const char* const names [ 27 ] = { "normal", "dissolve", "darken", "multiply", "color_burn", "linear_burn", "darker_color", "lighten", "screen", "color_dodge", "linear_dodge", "lighter_color", "overlay", "soft_light", "hard_light", "vivid_light", "linear_light", "pin_light", "hard_mix", "difference", "exclusion", "subtract", "divide", "hue", "saturation", "color", "luminosity" };

	for ( int32_t i = 0; i < 27; i++ )
		if ( keys [ i ] == key )
			return names [ i ];

	return "normal";
}

bool media::psd_channel ( psd_reader& from, int32_t width, int32_t height, int32_t depth, uint32_t length, base::list < uint8_t >& out ) {
	int64_t start = from.at;
	int64_t end = start + length;
	int32_t wide = depth / 8;
	int32_t row = width * wide;
	base::list < uint8_t > line;

	out.clear ( );

	if ( length < 2 || end > from.size || width < 1 || height < 1 ) {
		from.at = end;

		return false;
	}

	int32_t packing = static_cast < int32_t > ( psd_number ( from, 2 ) );

	out.resize ( width * height );

	if ( packing == 0 ) {
		if ( from.at + static_cast < int64_t > ( row ) * height > end ) {
			from.at = end;

			return false;
		}

		for ( int32_t i = 0; i < width * height; i++ )
			out [ i ] = from.data [ from.at + static_cast < int64_t > ( i ) * wide ];
	} else if ( packing == 1 ) {
		int64_t body = from.at + static_cast < int64_t > ( height ) * 2;

		for ( int32_t y = 0; y < height; y++ ) {
			int32_t bytes = static_cast < int32_t > ( psd_number ( from, 2 ) );

			if ( from.failed || body + bytes > end ) {
				from.at = end;

				return false;
			}

			line.clear ( );
			tiff_unpack_bits ( from.data + body, bytes, line, row );

			for ( int32_t x = 0; x < width && x * wide < line.count ( ); x++ )
				out [ y * width + x ] = line [ x * wide ];

			body += bytes;
		}
	} else {
		from.at = end;

		return false;
	}

	from.at = end;

	return true;
}

bool media::psd_record ( psd_reader& from, psd_layer& into ) {
	into.top = static_cast < int32_t > ( psd_number ( from, 4 ) );
	into.left = static_cast < int32_t > ( psd_number ( from, 4 ) );
	into.bottom = static_cast < int32_t > ( psd_number ( from, 4 ) );
	into.right = static_cast < int32_t > ( psd_number ( from, 4 ) );
	into.channels = static_cast < int32_t > ( psd_number ( from, 2 ) );

	if ( from.failed || into.channels < 0 || into.channels > 56 )
		return false;

	for ( int32_t i = 0; i < into.channels; i++ ) {
		into.ids [ i ] = static_cast < int16_t > ( psd_number ( from, 2 ) );
		into.lengths [ i ] = psd_number ( from, 4 );
	}

	if ( psd_number ( from, 4 ) != 0x3842494Du )
		return false;

	into.blend = psd_number ( from, 4 );
	into.opacity = static_cast < int32_t > ( psd_number ( from, 1 ) );
	psd_number ( from, 1 );
	into.hidden = ( psd_number ( from, 1 ) & 2u ) != 0;
	psd_number ( from, 1 );

	uint32_t extra = psd_number ( from, 4 );
	int64_t end = from.at + extra;

	if ( from.failed || end > from.size )
		return false;

	from.at += psd_number ( from, 4 );
	from.at += psd_number ( from, 4 );

	int32_t length = static_cast < int32_t > ( psd_number ( from, 1 ) );
	base::writer name;

	for ( int32_t i = 0; i < length && from.at < end; i++ )
		name.letter ( static_cast < char > ( from.data [ from.at++ ] ) );

	from.at += ( 4 - ( ( length + 1 ) % 4 ) ) % 4;
	into.name = base::text ( name.get ( ) );

	while ( from.at + 12 <= end ) {
		uint32_t signature = psd_number ( from, 4 );
		uint32_t key = psd_number ( from, 4 );
		uint32_t size = psd_number ( from, 4 );
		int64_t next = from.at + size;

		if ( signature != 0x3842494Du && signature != 0x38423634u )
			break;

		if ( key == 0x6C756E69u && size >= 4 ) {
			uint32_t letters = psd_number ( from, 4 );
			base::writer wide;

			for ( uint32_t i = 0; i < letters && from.at + 2 <= next; i++ ) {
				uint32_t code = psd_number ( from, 2 );

				if ( code < 0x80 ) {
					wide.letter ( static_cast < char > ( code ) );
				} else if ( code < 0x800 ) {
					wide.letter ( static_cast < char > ( 0xC0 | ( code >> 6 ) ) );
					wide.letter ( static_cast < char > ( 0x80 | ( code & 0x3F ) ) );
				} else {
					wide.letter ( static_cast < char > ( 0xE0 | ( code >> 12 ) ) );
					wide.letter ( static_cast < char > ( 0x80 | ( ( code >> 6 ) & 0x3F ) ) );
					wide.letter ( static_cast < char > ( 0x80 | ( code & 0x3F ) ) );
				}
			}

			if ( wide.size ( ) > 0 )
				into.name = base::text ( wide.get ( ) );
		}

		if ( key == 0x6C736374u || key == 0x6C736466u )
			into.divider = true;

		from.at = next + ( size & 1u );
	}

	from.at = end;

	return !from.failed;
}

bool media::psd_layers_read ( const uint8_t* data, int64_t size, psd_document& out, bool with_pixels ) {
	psd_reader from;

	out = psd_document ( );

	if ( !psd_is ( data, size ) )
		return false;

	from.data = data;
	from.size = size;
	from.at = 12;
	psd_number ( from, 2 );
	out.height = static_cast < int32_t > ( psd_number ( from, 4 ) );
	out.width = static_cast < int32_t > ( psd_number ( from, 4 ) );
	out.depth = static_cast < int32_t > ( psd_number ( from, 2 ) );
	out.mode = static_cast < int32_t > ( psd_number ( from, 2 ) );

	for ( int32_t i = 0; i < 2; i++ )
		from.at += psd_number ( from, 4 );

	uint32_t section = psd_number ( from, 4 );

	if ( from.failed || from.at + section > size )
		return false;

	if ( section == 0 )
		return true;

	uint32_t info = psd_number ( from, 4 );

	if ( info == 0 || from.failed )
		return true;

	int32_t count = static_cast < int32_t > ( static_cast < int16_t > ( psd_number ( from, 2 ) ) );

	count = count < 0 ? -count : count;

	if ( count > psd_layer_most || ( out.depth != 8 && out.depth != 16 ) )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		if ( !psd_record ( from, out.layers.emplace ( ) ) )
			return false;

	base::list < uint8_t > plane;

	for ( psd_layer& layer : out.layers ) {
		int32_t width = layer.right - layer.left;
		int32_t height = layer.bottom - layer.top;
		bool kept = with_pixels && !layer.divider && width > 0 && height > 0 && width <= psd_side_limit && height <= psd_side_limit && static_cast < int64_t > ( width ) * height < 0x10000000 && ( out.mode == 1 || out.mode == 3 );

		if ( kept ) {
			layer.pixels.width = width;
			layer.pixels.height = height;
			layer.pixels.rgba.resize ( width * height * 4 );

			for ( int32_t p = 0; p < width * height; p++ )
				layer.pixels.rgba [ p * 4 + 3 ] = 255;
		}

		for ( int32_t c = 0; c < layer.channels; c++ ) {
			int16_t id = layer.ids [ c ];
			bool used = kept && ( id == -1 || ( id >= 0 && id < ( out.mode == 1 ? 1 : 3 ) ) );

			if ( !used ) {
				from.at += layer.lengths [ c ];

				continue;
			}

			if ( !psd_channel ( from, width, height, out.depth, layer.lengths [ c ], plane ) )
				continue;

			for ( int32_t p = 0; p < width * height; p++ ) {
				uint8_t* pixel = layer.pixels.rgba.data ( ) + p * 4;

				if ( id == -1 )
					pixel [ 3 ] = plane [ p ];
				else if ( out.mode == 1 )
					pixel [ 0 ] = pixel [ 1 ] = pixel [ 2 ] = plane [ p ];
				else
					pixel [ id ] = plane [ p ];
			}
		}

		if ( from.at > size )
			return false;
	}

	return true;
}