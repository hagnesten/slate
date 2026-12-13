#include "media/images/jpeg/jpeg.h"
#include "base/math/math.h"
#include "host/threads/threads.h"

const uint8_t media::jpeg_zigzag [ 64 ] = {
	0, 1, 8, 16, 9, 2, 3, 10,
	17, 24, 32, 25, 18, 11, 4, 5,
	12, 19, 26, 33, 40, 48, 41, 34,
	27, 20, 13, 6, 7, 14, 21, 28,
	35, 42, 49, 56, 57, 50, 43, 36,
	29, 22, 15, 23, 30, 37, 44, 51,
	58, 59, 52, 45, 38, 31, 39, 46,
	53, 60, 61, 54, 47, 55, 62, 63
};

const uint8_t media::jpeg_quant_light [ 64 ] = {
	16, 11, 10, 16, 24, 40, 51, 61,
	12, 12, 14, 19, 26, 58, 60, 55,
	14, 13, 16, 24, 40, 57, 69, 56,
	14, 17, 22, 29, 51, 87, 80, 62,
	18, 22, 37, 56, 68, 109, 103, 77,
	24, 35, 55, 64, 81, 104, 113, 92,
	49, 64, 78, 87, 103, 121, 120, 101,
	72, 92, 95, 98, 112, 100, 103, 99
};

const uint8_t media::jpeg_quant_color [ 64 ] = {
	17, 18, 24, 47, 99, 99, 99, 99,
	18, 21, 26, 66, 99, 99, 99, 99,
	24, 26, 56, 99, 99, 99, 99, 99,
	47, 66, 99, 99, 99, 99, 99, 99,
	99, 99, 99, 99, 99, 99, 99, 99,
	99, 99, 99, 99, 99, 99, 99, 99,
	99, 99, 99, 99, 99, 99, 99, 99,
	99, 99, 99, 99, 99, 99, 99, 99
};

const media::jpeg_scan media::jpeg_script [ 10 ] = {
	{ 3, { 0, 1, 2, 0 }, 0, 0, 0, 1 },
	{ 1, { 0, 0, 0, 0 }, 1, 5, 0, 2 },
	{ 1, { 2, 0, 0, 0 }, 1, 63, 0, 1 },
	{ 1, { 1, 0, 0, 0 }, 1, 63, 0, 1 },
	{ 1, { 0, 0, 0, 0 }, 6, 63, 0, 2 },
	{ 1, { 0, 0, 0, 0 }, 1, 63, 2, 1 },
	{ 3, { 0, 1, 2, 0 }, 0, 0, 1, 0 },
	{ 1, { 2, 0, 0, 0 }, 1, 63, 1, 0 },
	{ 1, { 1, 0, 0, 0 }, 1, 63, 1, 0 },
	{ 1, { 0, 0, 0, 0 }, 1, 63, 1, 0 }
};

void media::jpeg_basis ( float basis [ 8 ] [ 8 ] ) {
	for ( int32_t u = 0; u < 8; u++ )
		for ( int32_t x = 0; x < 8; x++ )
			basis [ u ] [ x ] = ( u == 0 ? 0.35355339f : 0.5f ) * base::cosine ( static_cast < float > ( ( 2 * x + 1 ) * u ) * base::pi / 16.0f );
}

bool media::jpeg_huffman_build ( jpeg_huffman& table ) {
	int32_t code = 0;
	int32_t index = 0;

	for ( int32_t i = 0; i < 512; i++ )
		table.quick [ i ] = 0;

	for ( int32_t length = 1; length <= 16; length++ ) {
		table.low [ length ] = code;
		table.start [ length ] = index;

		for ( int32_t i = 0; i < table.sizes [ length ]; i++ ) {
			if ( length <= 9 ) {
				int32_t from = ( code + i ) << ( 9 - length );

				for ( int32_t fill = 0; fill < ( 1 << ( 9 - length ) ); fill++ )
					table.quick [ from + fill ] = static_cast < uint16_t > ( ( length << 8 ) | table.symbols [ index + i ] );
			}
		}

		index += table.sizes [ length ];
		code += table.sizes [ length ];
		table.high [ length ] = table.sizes [ length ] ? code - 1 : -1;

		if ( code > ( 1 << length ) || index > 256 )
			return false;

		code <<= 1;
	}

	table.set = true;

	return true;
}

void media::jpeg_fill ( jpeg_reader& from ) {
	while ( from.held <= 24 ) {
		uint32_t byte = 0;

		if ( !from.ended && from.at < from.size ) {
			byte = from.data [ from.at ];

			if ( byte == 0xFF ) {
				if ( from.at + 1 < from.size && from.data [ from.at + 1 ] == 0 ) {
					from.at += 2;
				} else {
					from.ended = true;
					byte = 0;
				}
			} else {
				from.at++;
			}
		} else {
			from.ended = true;
		}

		from.bits |= byte << ( 24 - from.held );
		from.held += 8;
	}
}

int32_t media::jpeg_bits ( jpeg_reader& from, int32_t count ) {
	if ( count < 1 )
		return 0;

	if ( from.held < count )
		jpeg_fill ( from );

	int32_t value = static_cast < int32_t > ( from.bits >> ( 32 - count ) );

	from.bits <<= count;
	from.held -= count;

	return value;
}

int32_t media::jpeg_symbol ( jpeg_reader& from, const jpeg_huffman& table ) {
	if ( !table.set ) {
		from.failed = true;

		return 0;
	}

	if ( from.held < 16 )
		jpeg_fill ( from );

	uint16_t found = table.quick [ from.bits >> 23 ];

	if ( found ) {
		from.bits <<= found >> 8;
		from.held -= found >> 8;

		return found & 255;
	}

	for ( int32_t length = 10; length <= 16; length++ ) {
		int32_t code = static_cast < int32_t > ( from.bits >> ( 32 - length ) );

		if ( table.high [ length ] >= 0 && code <= table.high [ length ] && code >= table.low [ length ] ) {
			from.bits <<= length;
			from.held -= length;

			return table.symbols [ table.start [ length ] + code - table.low [ length ] ];
		}
	}

	from.failed = true;

	return 0;
}

int32_t media::jpeg_extend ( int32_t value, int32_t count ) {
	if ( count < 1 )
		return 0;

	return value < ( 1 << ( count - 1 ) ) ? value - ( 1 << count ) + 1 : value;
}

void media::jpeg_block_whole ( jpeg_reader& from, jpeg_part& part, int16_t* block ) {
	int32_t size = jpeg_symbol ( from, from.dc [ part.dc_table ] ) & 15;

	part.last_dc += jpeg_extend ( jpeg_bits ( from, size ), size );
	block [ 0 ] = static_cast < int16_t > ( part.last_dc );

	for ( int32_t k = 1; k < 64 && !from.failed; ) {
		int32_t both = jpeg_symbol ( from, from.ac [ part.ac_table ] );
		int32_t zeros = both >> 4;
		int32_t bits = both & 15;

		if ( bits == 0 ) {
			if ( zeros != 15 )
				break;

			k += 16;

			continue;
		}

		k += zeros;

		if ( k > 63 ) {
			from.failed = true;

			break;
		}

		block [ jpeg_zigzag [ k ] ] = static_cast < int16_t > ( jpeg_extend ( jpeg_bits ( from, bits ), bits ) );
		k++;
	}
}

void media::jpeg_block_first ( jpeg_reader& from, jpeg_part& part, const jpeg_scan& scan, int16_t* block ) {
	if ( scan.first == 0 ) {
		int32_t size = jpeg_symbol ( from, from.dc [ part.dc_table ] ) & 15;

		part.last_dc += jpeg_extend ( jpeg_bits ( from, size ), size );
		block [ 0 ] = static_cast < int16_t > ( part.last_dc * ( 1 << scan.low ) );

		return;
	}

	if ( from.run > 0 ) {
		from.run--;

		return;
	}

	for ( int32_t k = scan.first; k <= scan.last && !from.failed; ) {
		int32_t both = jpeg_symbol ( from, from.ac [ part.ac_table ] );
		int32_t zeros = both >> 4;
		int32_t bits = both & 15;

		if ( bits == 0 ) {
			if ( zeros < 15 ) {
				from.run = ( 1 << zeros ) - 1 + jpeg_bits ( from, zeros );

				break;
			}

			k += 16;

			continue;
		}

		k += zeros;

		if ( k > 63 ) {
			from.failed = true;

			break;
		}

		block [ jpeg_zigzag [ k ] ] = static_cast < int16_t > ( jpeg_extend ( jpeg_bits ( from, bits ), bits ) * ( 1 << scan.low ) );
		k++;
	}
}

void media::jpeg_block_refine ( jpeg_reader& from, jpeg_part& part, const jpeg_scan& scan, int16_t* block ) {
	int32_t plus = 1 << scan.low;
	int32_t minus = -plus;
	int32_t k = scan.first;

	if ( scan.first == 0 ) {
		if ( jpeg_bits ( from, 1 ) )
			block [ 0 ] = static_cast < int16_t > ( block [ 0 ] | plus );

		return;
	}

	if ( from.run == 0 ) {
		while ( k <= scan.last && !from.failed ) {
			int32_t both = jpeg_symbol ( from, from.ac [ part.ac_table ] );
			int32_t zeros = both >> 4;
			int32_t value = 0;

			if ( ( both & 15 ) == 0 ) {
				if ( zeros < 15 ) {
					from.run = ( 1 << zeros ) + jpeg_bits ( from, zeros );

					break;
				}
			} else {
				value = jpeg_bits ( from, 1 ) ? plus : minus;
			}

			while ( k <= scan.last ) {
				int16_t& here = block [ jpeg_zigzag [ k ] ];

				if ( here != 0 ) {
					if ( jpeg_bits ( from, 1 ) && ( here & plus ) == 0 )
						here = static_cast < int16_t > ( here + ( here >= 0 ? plus : minus ) );
				} else {
					if ( zeros == 0 )
						break;

					zeros--;
				}

				k++;
			}

			if ( value && k <= scan.last )
				block [ jpeg_zigzag [ k ] ] = static_cast < int16_t > ( value );

			k++;
		}
	}

	if ( from.run > 0 ) {
		for ( ; k <= scan.last; k++ ) {
			int16_t& here = block [ jpeg_zigzag [ k ] ];

			if ( here != 0 && jpeg_bits ( from, 1 ) && ( here & plus ) == 0 )
				here = static_cast < int16_t > ( here + ( here >= 0 ? plus : minus ) );
		}

		from.run--;
	}
}

void media::jpeg_block_read ( jpeg_reader& from, jpeg_part& part, const jpeg_scan& scan, int16_t* block ) {
	if ( !from.progressive )
		jpeg_block_whole ( from, part, block );
	else if ( scan.high == 0 )
		jpeg_block_first ( from, part, scan, block );
	else
		jpeg_block_refine ( from, part, scan, block );
}

void media::jpeg_restart_read ( jpeg_reader& from ) {
	from.bits = 0;
	from.held = 0;
	from.ended = false;
	from.run = 0;

	for ( int32_t i = 0; i < from.part_count; i++ )
		from.parts [ i ].last_dc = 0;

	while ( from.at + 1 < from.size ) {
		if ( from.data [ from.at ] == 0xFF && from.data [ from.at + 1 ] >= 0xD0 && from.data [ from.at + 1 ] <= 0xD7 ) {
			from.at += 2;

			return;
		}

		if ( from.data [ from.at ] == 0xFF && from.data [ from.at + 1 ] != 0 && from.data [ from.at + 1 ] != 0xFF ) {
			from.failed = true;

			return;
		}

		from.at++;
	}

	from.failed = true;
}

bool media::jpeg_frame_read ( jpeg_reader& from, int32_t length ) {
	const uint8_t* head = from.data + from.at;

	if ( from.framed || length < 6 || head [ 0 ] != 8 )
		return false;

	from.height = head [ 1 ] << 8 | head [ 2 ];
	from.width = head [ 3 ] << 8 | head [ 4 ];
	from.part_count = head [ 5 ];

	if ( from.width < 1 || from.height < 1 || ( from.part_count != 1 && from.part_count != 3 && from.part_count != 4 ) || length < 6 + from.part_count * 3 )
		return false;

	if ( static_cast < int64_t > ( from.width ) * from.height > 268435456 )
		return false;

	for ( int32_t i = 0; i < from.part_count; i++ ) {
		jpeg_part& part = from.parts [ i ];

		part.id = head [ 6 + i * 3 ];
		part.across = head [ 7 + i * 3 ] >> 4;
		part.down = head [ 7 + i * 3 ] & 15;
		part.quant = head [ 8 + i * 3 ];

		if ( part.across < 1 || part.across > 4 || part.down < 1 || part.down > 4 || part.quant > 3 )
			return false;

		from.most_across = base::most ( from.most_across, part.across );
		from.most_down = base::most ( from.most_down, part.down );
	}

	int32_t units_wide = ( from.width + from.most_across * 8 - 1 ) / ( from.most_across * 8 );
	int32_t units_tall = ( from.height + from.most_down * 8 - 1 ) / ( from.most_down * 8 );

	for ( int32_t i = 0; i < from.part_count; i++ ) {
		jpeg_part& part = from.parts [ i ];

		part.wide = units_wide * part.across;
		part.tall = units_tall * part.down;
		part.pixels_wide = ( from.width * part.across + from.most_across - 1 ) / from.most_across;
		part.pixels_tall = ( from.height * part.down + from.most_down - 1 ) / from.most_down;
		part.real_wide = ( part.pixels_wide + 7 ) / 8;
		part.real_tall = ( part.pixels_tall + 7 ) / 8;
		part.blocks.resize ( part.wide * part.tall * 64 );
	}

	from.framed = true;

	return true;
}

bool media::jpeg_scan_read ( jpeg_reader& from, int32_t length ) {
	const uint8_t* head = from.data + from.at;
	jpeg_scan scan;

	if ( !from.framed || length < 1 )
		return false;

	scan.count = head [ 0 ];

	if ( scan.count < 1 || scan.count > from.part_count || length < 4 + scan.count * 2 )
		return false;

	for ( int32_t i = 0; i < scan.count; i++ ) {
		int32_t found = -1;

		for ( int32_t k = 0; k < from.part_count; k++ )
			if ( from.parts [ k ].id == head [ 1 + i * 2 ] )
				found = k;

		if ( found < 0 )
			return false;

		scan.which [ i ] = found;
		from.parts [ found ].dc_table = ( head [ 2 + i * 2 ] >> 4 ) & 3;
		from.parts [ found ].ac_table = head [ 2 + i * 2 ] & 3;
	}

	scan.first = head [ 1 + scan.count * 2 ];
	scan.last = head [ 2 + scan.count * 2 ];
	scan.high = head [ 3 + scan.count * 2 ] >> 4;
	scan.low = head [ 3 + scan.count * 2 ] & 15;

	if ( from.progressive && ( scan.first > scan.last || scan.last > 63 || scan.low > 13 || ( scan.first > 0 && scan.count != 1 ) || ( scan.first == 0 && scan.last != 0 ) ) )
		return false;

	from.at += length;
	from.bits = 0;
	from.held = 0;
	from.ended = false;
	from.run = 0;

	for ( int32_t i = 0; i < from.part_count; i++ )
		from.parts [ i ].last_dc = 0;

	int32_t unit = 0;

	if ( scan.count == 1 ) {
		jpeg_part& part = from.parts [ scan.which [ 0 ] ];

		for ( int32_t y = 0; y < part.real_tall; y++ )
			for ( int32_t x = 0; x < part.real_wide; x++ ) {
				if ( from.restart > 0 && unit > 0 && unit % from.restart == 0 )
					jpeg_restart_read ( from );

				if ( from.failed )
					return true;

				jpeg_block_read ( from, part, scan, part.blocks.data ( ) + ( y * part.wide + x ) * 64 );
				unit++;
			}

		return true;
	}

	int32_t units_wide = from.parts [ 0 ].wide / from.parts [ 0 ].across;
	int32_t units_tall = from.parts [ 0 ].tall / from.parts [ 0 ].down;

	for ( int32_t y = 0; y < units_tall; y++ )
		for ( int32_t x = 0; x < units_wide; x++ ) {
			if ( from.restart > 0 && unit > 0 && unit % from.restart == 0 )
				jpeg_restart_read ( from );

			for ( int32_t i = 0; i < scan.count; i++ ) {
				jpeg_part& part = from.parts [ scan.which [ i ] ];

				for ( int32_t v = 0; v < part.down; v++ )
					for ( int32_t h = 0; h < part.across; h++ ) {
						if ( from.failed )
							return true;

						jpeg_block_read ( from, part, scan, part.blocks.data ( ) + ( ( y * part.down + v ) * part.wide + x * part.across + h ) * 64 );
					}
			}

			unit++;
		}

	return true;
}

void media::jpeg_orientation ( jpeg_reader& from, int32_t length ) {
	const uint8_t* head = from.data + from.at;

	if ( length < 20 || head [ 0 ] != 'E' || head [ 1 ] != 'x' || head [ 2 ] != 'i' || head [ 3 ] != 'f' || head [ 4 ] != 0 )
		return;

	const uint8_t* tiff = head + 6;
	int32_t room = length - 6;
	bool little = tiff [ 0 ] == 'I';
	int32_t at = little ? tiff [ 4 ] | tiff [ 5 ] << 8 | tiff [ 6 ] << 16 : tiff [ 7 ] | tiff [ 6 ] << 8 | tiff [ 5 ] << 16;

	if ( ( tiff [ 0 ] != 'I' && tiff [ 0 ] != 'M' ) || tiff [ 0 ] != tiff [ 1 ] || at < 8 || at + 2 > room )
		return;

	int32_t entries = little ? tiff [ at ] | tiff [ at + 1 ] << 8 : tiff [ at + 1 ] | tiff [ at ] << 8;

	for ( int32_t i = 0; i < entries && at + 2 + ( i + 1 ) * 12 <= room; i++ ) {
		const uint8_t* entry = tiff + at + 2 + i * 12;
		int32_t tag = little ? entry [ 0 ] | entry [ 1 ] << 8 : entry [ 1 ] | entry [ 0 ] << 8;
		int32_t value = little ? entry [ 8 ] | entry [ 9 ] << 8 : entry [ 9 ] | entry [ 8 ] << 8;

		if ( tag == 0x0112 && value >= 1 && value <= 8 )
			from.turn = value;
	}
}

void media::jpeg_inverse ( const jpeg_reader& from, const int16_t* block, const uint16_t* quant, uint8_t* out, int32_t stride ) {
	float scaled [ 64 ];
	float rows [ 64 ];
	bool flat = true;

	for ( int32_t i = 0; i < 64; i++ ) {
		scaled [ i ] = static_cast < float > ( block [ i ] ) * static_cast < float > ( quant [ i ] );

		if ( i > 0 && block [ i ] != 0 )
			flat = false;
	}

	if ( flat ) {
		uint8_t level = static_cast < uint8_t > ( base::clamp ( scaled [ 0 ] * 0.125f + 128.5f, 0.0f, 255.0f ) );

		for ( int32_t y = 0; y < 8; y++ )
			for ( int32_t x = 0; x < 8; x++ )
				out [ y * stride + x ] = level;

		return;
	}

	for ( int32_t v = 0; v < 8; v++ )
		for ( int32_t x = 0; x < 8; x++ ) {
			float sum = 0.0f;

			for ( int32_t u = 0; u < 8; u++ )
				sum += from.basis [ u ] [ x ] * scaled [ v * 8 + u ];

			rows [ v * 8 + x ] = sum;
		}

	for ( int32_t y = 0; y < 8; y++ )
		for ( int32_t x = 0; x < 8; x++ ) {
			float sum = 0.0f;

			for ( int32_t v = 0; v < 8; v++ )
				sum += from.basis [ v ] [ y ] * rows [ v * 8 + x ];

			out [ y * stride + x ] = static_cast < uint8_t > ( base::clamp ( sum + 128.5f, 0.0f, 255.0f ) );
		}
}

float media::jpeg_sample ( const jpeg_reader& from, const jpeg_part& part, int32_t x, int32_t y ) {
	int32_t stride = part.wide * 8;

	if ( part.across == from.most_across && part.down == from.most_down )
		return static_cast < float > ( part.samples [ y * stride + x ] );

	float at_x = base::clamp ( ( static_cast < float > ( x ) + 0.5f ) * static_cast < float > ( part.across ) / static_cast < float > ( from.most_across ) - 0.5f, 0.0f, static_cast < float > ( part.pixels_wide - 1 ) );
	float at_y = base::clamp ( ( static_cast < float > ( y ) + 0.5f ) * static_cast < float > ( part.down ) / static_cast < float > ( from.most_down ) - 0.5f, 0.0f, static_cast < float > ( part.pixels_tall - 1 ) );
	int32_t left = static_cast < int32_t > ( at_x );
	int32_t top = static_cast < int32_t > ( at_y );
	int32_t right = base::least ( left + 1, part.pixels_wide - 1 );
	int32_t bottom = base::least ( top + 1, part.pixels_tall - 1 );
	float along = at_x - static_cast < float > ( left );
	float below = at_y - static_cast < float > ( top );
	float upper = base::mix ( static_cast < float > ( part.samples [ top * stride + left ] ), static_cast < float > ( part.samples [ top * stride + right ] ), along );
	float lower = base::mix ( static_cast < float > ( part.samples [ bottom * stride + left ] ), static_cast < float > ( part.samples [ bottom * stride + right ] ), along );

	return base::mix ( upper, lower, below );
}

void media::jpeg_turn ( picture& image, int32_t turn ) {
	if ( turn < 2 || turn > 8 )
		return;

	picture made;
	int32_t wide = image.width;
	int32_t tall = image.height;

	made.width = turn >= 5 ? tall : wide;
	made.height = turn >= 5 ? wide : tall;
	made.rgba.resize ( made.width * made.height * 4 );

	for ( int32_t y = 0; y < made.height; y++ )
		for ( int32_t x = 0; x < made.width; x++ ) {
			int32_t from_x = x;
			int32_t from_y = y;

			if ( turn == 2 || turn == 3 )
				from_x = wide - 1 - x;

			if ( turn == 3 || turn == 4 )
				from_y = tall - 1 - y;

			if ( turn == 5 || turn == 6 )
				from_x = y;

			if ( turn == 7 || turn == 8 )
				from_x = wide - 1 - y;

			if ( turn == 5 || turn == 8 )
				from_y = x;

			if ( turn == 6 || turn == 7 )
				from_y = tall - 1 - x;

			for ( int32_t k = 0; k < 4; k++ )
				made.rgba [ ( y * made.width + x ) * 4 + k ] = image.rgba [ ( from_y * wide + from_x ) * 4 + k ];
		}

	image = static_cast < picture&& > ( made );
}

bool media::jpeg_is ( const uint8_t* data, int64_t size ) {
	return size > 3 && data [ 0 ] == 0xFF && data [ 1 ] == 0xD8 && data [ 2 ] == 0xFF;
}

bool media::jpeg_read ( const uint8_t* data, int64_t size, picture& out ) {
	jpeg_reader* made = new ( base::allocate ( sizeof ( jpeg_reader ) ) ) jpeg_reader ( );
	jpeg_reader& from = *made;
	bool fine = jpeg_is ( data, size );

	out = picture ( );
	from.data = data;
	from.size = size;
	from.at = 2;
	jpeg_basis ( from.basis );

	while ( fine && !from.failed && from.at + 1 < from.size ) {
		if ( data [ from.at ] != 0xFF || data [ from.at + 1 ] == 0 || data [ from.at + 1 ] == 0xFF ) {
			from.at++;

			continue;
		}

		int32_t marker = data [ from.at + 1 ];

		from.at += 2;

		if ( marker == 0xD9 )
			break;

		if ( ( marker >= 0xD0 && marker <= 0xD8 ) || marker == 0x01 )
			continue;

		if ( from.at + 2 > from.size )
			break;

		int32_t length = data [ from.at ] << 8 | data [ from.at + 1 ];
		int64_t next = from.at + length;

		if ( length < 2 || next > from.size ) {
			fine = from.scans > 0;

			break;
		}

		from.at += 2;
		length -= 2;

		if ( marker == 0xC0 || marker == 0xC1 || marker == 0xC2 ) {
			from.progressive = marker == 0xC2;
			fine = jpeg_frame_read ( from, length );
		} else if ( marker == 0xC3 || ( marker >= 0xC5 && marker <= 0xCF && marker != 0xC8 && marker != 0xCC ) ) {
			fine = false;
		} else if ( marker == 0xC4 ) {
			int64_t at = from.at;

			while ( fine && at + 17 <= next ) {
				int32_t kind = data [ at ] >> 4;
				int32_t slot = data [ at ] & 15;
				int32_t total = 0;

				if ( kind > 1 || slot > 3 ) {
					fine = false;

					break;
				}

				jpeg_huffman& table = kind ? from.ac [ slot ] : from.dc [ slot ];

				for ( int32_t i = 1; i <= 16; i++ ) {
					table.sizes [ i ] = data [ at + i ];
					total += data [ at + i ];
				}

				at += 17;

				if ( total > 256 || at + total > next ) {
					fine = false;

					break;
				}

				for ( int32_t i = 0; i < total; i++ )
					table.symbols [ i ] = data [ at + i ];

				at += total;
				fine = jpeg_huffman_build ( table );
			}
		} else if ( marker == 0xDB ) {
			int64_t at = from.at;

			while ( fine && at < next ) {
				int32_t wide = data [ at ] >> 4;
				int32_t slot = data [ at ] & 15;

				at++;

				if ( slot > 3 || wide > 1 || at + 64 * ( wide + 1 ) > next ) {
					fine = false;

					break;
				}

				for ( int32_t i = 0; i < 64; i++ ) {
					from.quant [ slot ] [ jpeg_zigzag [ i ] ] = static_cast < uint16_t > ( wide ? data [ at ] << 8 | data [ at + 1 ] : data [ at ] );
					at += wide + 1;
				}
			}
		} else if ( marker == 0xDD && length >= 2 ) {
			from.restart = data [ from.at ] << 8 | data [ from.at + 1 ];
		} else if ( marker == 0xEE && length >= 12 && data [ from.at ] == 'A' && data [ from.at + 1 ] == 'd' && data [ from.at + 2 ] == 'o' ) {
			from.transform = data [ from.at + 11 ];
		} else if ( marker == 0xE1 ) {
			jpeg_orientation ( from, length );
		} else if ( marker == 0xDA ) {
			fine = jpeg_scan_read ( from, length );
			from.scans++;

			continue;
		}

		from.at = next;
	}

	fine = fine && from.framed && from.scans > 0;

	if ( fine ) {
		for ( int32_t i = 0; i < from.part_count; i++ ) {
			jpeg_part& part = from.parts [ i ];

			jpeg_job job;

			part.samples.resize ( part.wide * part.tall * 64 );
			job.from = &from;
			job.part = &part;
			host::share_rows ( jpeg_inverse_rows, &job, part.tall, 2 );
			part.blocks = base::list < int16_t > ( );
		}

		jpeg_job job;

		job.from = &from;
		job.out = &out;
		job.plain = from.part_count == 3 && ( from.transform == 0 || ( from.transform < 0 && from.parts [ 0 ].id == 'R' && from.parts [ 1 ].id == 'G' && from.parts [ 2 ].id == 'B' ) );
		out.width = from.width;
		out.height = from.height;
		out.rgba.resize ( from.width * from.height * 4 );
		host::share_rows ( jpeg_color_rows, &job, from.height );
		jpeg_turn ( out, from.turn );
	}

	from.~jpeg_reader ( );
	base::release ( made );

	return fine;
}

void media::jpeg_inverse_rows ( void* context, int32_t first, int32_t last ) {
	jpeg_job& job = *static_cast < jpeg_job* > ( context );
	const jpeg_reader& from = *job.from;
	jpeg_part& part = *job.part;

	for ( int32_t y = first; y < last; y++ )
		for ( int32_t x = 0; x < part.wide; x++ )
			jpeg_inverse ( from, part.blocks.data ( ) + ( y * part.wide + x ) * 64, from.quant [ part.quant ], part.samples.data ( ) + y * 8 * part.wide * 8 + x * 8, part.wide * 8 );
}

void media::jpeg_color_rows ( void* context, int32_t top, int32_t bottom ) {
	jpeg_job& job = *static_cast < jpeg_job* > ( context );
	const jpeg_reader& from = *job.from;
	picture& out = *job.out;
	bool plain = job.plain;

	for ( int32_t y = top; y < bottom; y++ ) {
		for ( int32_t x = 0; x < from.width; x++ ) {
			uint8_t* pixel = out.rgba.data ( ) + ( y * from.width + x ) * 4;
			float first = jpeg_sample ( from, from.parts [ 0 ], x, y );
			float red = first;
			float green = first;
			float blue = first;

			if ( from.part_count >= 3 ) {
				float second = jpeg_sample ( from, from.parts [ 1 ], x, y );
				float third = jpeg_sample ( from, from.parts [ 2 ], x, y );

				if ( plain || ( from.part_count == 4 && from.transform != 2 ) ) {
					green = second;
					blue = third;
				} else {
					red = first + 1.402f * ( third - 128.0f );
					green = first - 0.344136f * ( second - 128.0f ) - 0.714136f * ( third - 128.0f );
					blue = first + 1.772f * ( second - 128.0f );
				}
			}

			if ( from.part_count == 4 ) {
				float black = jpeg_sample ( from, from.parts [ 3 ], x, y ) / 255.0f;

				red = base::clamp ( red, 0.0f, 255.0f ) * black;
				green = base::clamp ( green, 0.0f, 255.0f ) * black;
				blue = base::clamp ( blue, 0.0f, 255.0f ) * black;
			}

			pixel [ 0 ] = static_cast < uint8_t > ( base::clamp ( red + 0.5f, 0.0f, 255.0f ) );
			pixel [ 1 ] = static_cast < uint8_t > ( base::clamp ( green + 0.5f, 0.0f, 255.0f ) );
			pixel [ 2 ] = static_cast < uint8_t > ( base::clamp ( blue + 0.5f, 0.0f, 255.0f ) );
			pixel [ 3 ] = 255;
		}
	}
}

void media::jpeg_code_build ( jpeg_code& code ) {
	int32_t uses [ 257 ];
	int32_t lengths [ 257 ] = { };
	int32_t others [ 257 ];
	int32_t counts [ 34 ] = { };
	bool any = false;

	for ( int32_t i = 0; i < 256; i++ ) {
		uses [ i ] = code.uses [ i ];
		others [ i ] = -1;
		any = any || uses [ i ] > 0;
	}

	if ( !any )
		uses [ 0 ] = 1;

	uses [ 256 ] = 1;
	others [ 256 ] = -1;

	for ( ; ; ) {
		int32_t one = -1;
		int32_t two = -1;
		int32_t least = 0x7FFFFFFF;

		for ( int32_t i = 0; i <= 256; i++ )
			if ( uses [ i ] && uses [ i ] <= least ) {
				least = uses [ i ];
				one = i;
			}

		least = 0x7FFFFFFF;

		for ( int32_t i = 0; i <= 256; i++ )
			if ( uses [ i ] && uses [ i ] <= least && i != one ) {
				least = uses [ i ];
				two = i;
			}

		if ( two < 0 )
			break;

		uses [ one ] += uses [ two ];
		uses [ two ] = 0;
		lengths [ one ]++;

		while ( others [ one ] >= 0 ) {
			one = others [ one ];
			lengths [ one ]++;
		}

		others [ one ] = two;
		lengths [ two ]++;

		while ( others [ two ] >= 0 ) {
			two = others [ two ];
			lengths [ two ]++;
		}
	}

	for ( int32_t i = 0; i <= 256; i++ )
		if ( lengths [ i ] )
			counts [ base::least ( lengths [ i ], 32 ) ]++;

	for ( int32_t i = 32; i > 16; i-- )
		while ( counts [ i ] > 0 ) {
			int32_t shorter = i - 2;

			while ( counts [ shorter ] == 0 )
				shorter--;

			counts [ i ] -= 2;
			counts [ i - 1 ]++;
			counts [ shorter + 1 ] += 2;
			counts [ shorter ]--;
		}

	int32_t longest = 16;

	while ( longest > 1 && counts [ longest ] == 0 )
		longest--;

	counts [ longest ]--;
	code.total = 0;

	for ( int32_t i = 1; i <= 16; i++ )
		code.sizes [ i ] = static_cast < uint8_t > ( counts [ i ] );

	for ( int32_t length = 1; length <= 32; length++ )
		for ( int32_t i = 0; i < 256; i++ )
			if ( lengths [ i ] == length )
				code.symbols [ code.total++ ] = static_cast < uint8_t > ( i );

	int32_t next = 0;
	int32_t index = 0;

	for ( int32_t length = 1; length <= 16; length++ ) {
		for ( int32_t i = 0; i < code.sizes [ length ]; i++ ) {
			code.codes [ code.symbols [ index ] ] = static_cast < uint16_t > ( next++ );
			code.lengths [ code.symbols [ index ] ] = static_cast < uint8_t > ( length );
			index++;
		}

		next <<= 1;
	}
}

void media::jpeg_put_bits ( jpeg_writer& into, int32_t value, int32_t count ) {
	if ( into.counting || count < 1 )
		return;

	into.bits = ( into.bits << count ) | ( static_cast < uint32_t > ( value ) & ( ( 1u << count ) - 1u ) );
	into.held += count;

	while ( into.held >= 8 ) {
		uint8_t byte = static_cast < uint8_t > ( into.bits >> ( into.held - 8 ) );

		into.out->push ( byte );

		if ( byte == 0xFF )
			into.out->push ( 0 );

		into.held -= 8;
	}
}

void media::jpeg_put_symbol ( jpeg_writer& into, jpeg_code& code, int32_t symbol ) {
	if ( into.counting )
		code.uses [ symbol ]++;
	else
		jpeg_put_bits ( into, code.codes [ symbol ], code.lengths [ symbol ] );
}

void media::jpeg_put_flush ( jpeg_writer& into ) {
	if ( into.held > 0 )
		jpeg_put_bits ( into, ( 1 << ( 8 - into.held ) ) - 1, 8 - into.held );
}

void media::jpeg_put_marker ( jpeg_writer& into, int32_t marker, int32_t length ) {
	into.out->push ( 0xFF );
	into.out->push ( static_cast < uint8_t > ( marker ) );
	into.out->push ( static_cast < uint8_t > ( length >> 8 ) );
	into.out->push ( static_cast < uint8_t > ( length ) );
}

void media::jpeg_put_code ( jpeg_writer& into, int32_t kind, int32_t slot, const jpeg_code& code ) {
	jpeg_put_marker ( into, 0xC4, 19 + code.total );
	into.out->push ( static_cast < uint8_t > ( kind << 4 | slot ) );

	for ( int32_t i = 1; i <= 16; i++ )
		into.out->push ( code.sizes [ i ] );

	for ( int32_t i = 0; i < code.total; i++ )
		into.out->push ( code.symbols [ i ] );
}

int32_t media::jpeg_category ( int32_t value ) {
	int32_t size = 0;

	if ( value < 0 )
		value = -value;

	while ( value ) {
		size++;
		value >>= 1;
	}

	return size;
}

void media::jpeg_forward ( const jpeg_writer& into, const float* pixels, const uint16_t* quant, int16_t* block ) {
	float rows [ 64 ];
	float waves [ 64 ];

	for ( int32_t y = 0; y < 8; y++ )
		for ( int32_t u = 0; u < 8; u++ ) {
			float sum = 0.0f;

			for ( int32_t x = 0; x < 8; x++ )
				sum += into.basis [ u ] [ x ] * pixels [ y * 8 + x ];

			rows [ y * 8 + u ] = sum;
		}

	for ( int32_t v = 0; v < 8; v++ )
		for ( int32_t u = 0; u < 8; u++ ) {
			float sum = 0.0f;

			for ( int32_t y = 0; y < 8; y++ )
				sum += into.basis [ v ] [ y ] * rows [ y * 8 + u ];

			waves [ v * 8 + u ] = sum;
		}

	for ( int32_t k = 0; k < 64; k++ ) {
		float value = waves [ jpeg_zigzag [ k ] ] / static_cast < float > ( quant [ jpeg_zigzag [ k ] ] );

		block [ k ] = static_cast < int16_t > ( value < 0.0f ? value - 0.5f : value + 0.5f );
	}
}

void media::jpeg_plane_fill ( jpeg_writer& into, jpeg_plane& plane, const base::list < float >& values, int32_t wide, int32_t tall, const uint16_t* quant ) {
	float pixels [ 64 ];

	plane.wide = into.across_count * plane.across;
	plane.tall = into.down_count * plane.down;
	plane.real_wide = ( wide + 7 ) / 8;
	plane.real_tall = ( tall + 7 ) / 8;
	plane.blocks.resize ( plane.wide * plane.tall * 64 );

	for ( int32_t by = 0; by < plane.tall; by++ )
		for ( int32_t bx = 0; bx < plane.wide; bx++ ) {
			for ( int32_t y = 0; y < 8; y++ )
				for ( int32_t x = 0; x < 8; x++ )
					pixels [ y * 8 + x ] = values [ base::least ( by * 8 + y, tall - 1 ) * wide + base::least ( bx * 8 + x, wide - 1 ) ] - 128.0f;

			jpeg_forward ( into, pixels, quant, plane.blocks.data ( ) + ( by * plane.wide + bx ) * 64 );
		}
}

void media::jpeg_run_end ( jpeg_writer& into, jpeg_code& code ) {
	if ( into.run > 0 ) {
		int32_t size = jpeg_category ( into.run ) - 1;

		jpeg_put_symbol ( into, code, size << 4 );
		jpeg_put_bits ( into, into.run, size );
		into.run = 0;
	}

	for ( uint8_t bit : into.carried )
		jpeg_put_bits ( into, bit, 1 );

	into.carried.clear ( );
}

void media::jpeg_block_write ( jpeg_writer& into, jpeg_plane& plane, int32_t slot, const jpeg_scan& scan, bool whole, const int16_t* block ) {
	jpeg_code& code = into.ac [ slot ];

	if ( scan.first == 0 && scan.high > 0 ) {
		jpeg_put_bits ( into, ( block [ 0 ] >> scan.low ) & 1, 1 );

		return;
	}

	if ( scan.first == 0 ) {
		int32_t level = block [ 0 ] >> scan.low;
		int32_t change = level - plane.last_dc;
		int32_t size = jpeg_category ( change );

		plane.last_dc = level;
		jpeg_put_symbol ( into, into.dc [ slot ], size );
		jpeg_put_bits ( into, change < 0 ? change - 1 : change, size );

		if ( !whole )
			return;
	}

	if ( whole ) {
		int32_t zeros = 0;

		for ( int32_t k = 1; k < 64; k++ ) {
			int32_t value = block [ k ];

			if ( value == 0 ) {
				zeros++;

				continue;
			}

			for ( ; zeros > 15; zeros -= 16 )
				jpeg_put_symbol ( into, code, 0xF0 );

			int32_t size = jpeg_category ( value );

			jpeg_put_symbol ( into, code, zeros << 4 | size );
			jpeg_put_bits ( into, value < 0 ? value - 1 : value, size );
			zeros = 0;
		}

		if ( zeros > 0 )
			jpeg_put_symbol ( into, code, 0 );

		return;
	}

	if ( scan.high == 0 ) {
		int32_t zeros = 0;

		for ( int32_t k = scan.first; k <= scan.last; k++ ) {
			int32_t value = block [ k ];
			int32_t size_of = ( value < 0 ? -value : value ) >> scan.low;

			if ( size_of == 0 ) {
				zeros++;

				continue;
			}

			if ( into.run > 0 )
				jpeg_run_end ( into, code );

			for ( ; zeros > 15; zeros -= 16 )
				jpeg_put_symbol ( into, code, 0xF0 );

			int32_t size = jpeg_category ( size_of );

			jpeg_put_symbol ( into, code, zeros << 4 | size );
			jpeg_put_bits ( into, value < 0 ? ~size_of : size_of, size );
			zeros = 0;
		}

		if ( zeros > 0 && ++into.run == 0x7FFF )
			jpeg_run_end ( into, code );

		return;
	}

	int32_t sizes [ 64 ];
	int32_t end = 0;
	int32_t zeros = 0;

	for ( int32_t k = scan.first; k <= scan.last; k++ ) {
		sizes [ k ] = ( block [ k ] < 0 ? -block [ k ] : block [ k ] ) >> scan.low;

		if ( sizes [ k ] == 1 )
			end = k;
	}

	into.fresh.clear ( );

	for ( int32_t k = scan.first; k <= scan.last; k++ ) {
		if ( sizes [ k ] == 0 ) {
			zeros++;

			continue;
		}

		while ( zeros > 15 && k <= end ) {
			jpeg_run_end ( into, code );
			jpeg_put_symbol ( into, code, 0xF0 );
			zeros -= 16;

			for ( uint8_t bit : into.fresh )
				jpeg_put_bits ( into, bit, 1 );

			into.fresh.clear ( );
		}

		if ( sizes [ k ] > 1 ) {
			into.fresh.push ( static_cast < uint8_t > ( sizes [ k ] & 1 ) );

			continue;
		}

		jpeg_run_end ( into, code );
		jpeg_put_symbol ( into, code, zeros << 4 | 1 );
		jpeg_put_bits ( into, block [ k ] < 0 ? 0 : 1, 1 );

		for ( uint8_t bit : into.fresh )
			jpeg_put_bits ( into, bit, 1 );

		into.fresh.clear ( );
		zeros = 0;
	}

	if ( zeros > 0 || !into.fresh.empty ( ) ) {
		into.run++;

		for ( uint8_t bit : into.fresh )
			into.carried.push ( bit );

		if ( into.run == 0x7FFF || into.carried.count ( ) > 900 )
			jpeg_run_end ( into, code );
	}
}

void media::jpeg_scan_blocks ( jpeg_writer& into, const jpeg_scan& scan, bool whole ) {
	int32_t unit = 0;

	into.run = 0;
	into.carried.clear ( );

	for ( jpeg_plane& plane : into.planes )
		plane.last_dc = 0;

	if ( scan.count == 1 ) {
		jpeg_plane& plane = into.planes [ scan.which [ 0 ] ];
		int32_t slot = scan.which [ 0 ] ? 1 : 0;

		for ( int32_t y = 0; y < plane.real_tall; y++ )
			for ( int32_t x = 0; x < plane.real_wide; x++ )
				jpeg_block_write ( into, plane, slot, scan, whole, plane.blocks.data ( ) + ( y * plane.wide + x ) * 64 );

		jpeg_run_end ( into, into.ac [ slot ] );
		jpeg_put_flush ( into );

		return;
	}

	for ( int32_t y = 0; y < into.down_count; y++ )
		for ( int32_t x = 0; x < into.across_count; x++ ) {
			if ( whole && into.restart > 0 && unit > 0 && unit % into.restart == 0 ) {
				jpeg_put_flush ( into );

				if ( !into.counting ) {
					into.out->push ( 0xFF );
					into.out->push ( static_cast < uint8_t > ( 0xD0 + ( ( unit / into.restart - 1 ) & 7 ) ) );
				}

				for ( jpeg_plane& plane : into.planes )
					plane.last_dc = 0;
			}

			for ( int32_t i = 0; i < scan.count; i++ ) {
				jpeg_plane& plane = into.planes [ scan.which [ i ] ];

				for ( int32_t v = 0; v < plane.down; v++ )
					for ( int32_t h = 0; h < plane.across; h++ )
						jpeg_block_write ( into, plane, scan.which [ i ] ? 1 : 0, scan, whole, plane.blocks.data ( ) + ( ( y * plane.down + v ) * plane.wide + x * plane.across + h ) * 64 );
			}

			unit++;
		}

	jpeg_put_flush ( into );
}

void media::jpeg_scan_write ( jpeg_writer& into, const jpeg_scan& scan, bool whole ) {
	bool with_dc = scan.first == 0 && scan.high == 0;
	bool with_ac = whole || scan.first > 0;

	for ( int32_t slot = 0; slot < 2; slot++ ) {
		for ( int32_t i = 0; i < 257; i++ ) {
			into.dc [ slot ].uses [ i ] = 0;
			into.ac [ slot ].uses [ i ] = 0;
		}
	}

	into.counting = true;
	jpeg_scan_blocks ( into, scan, whole );
	into.counting = false;

	for ( int32_t slot = 0; slot < 2; slot++ ) {
		bool used = false;

		for ( int32_t i = 0; i < scan.count; i++ )
			used = used || ( scan.which [ i ] ? 1 : 0 ) == slot;

		if ( !used )
			continue;

		if ( with_dc ) {
			jpeg_code_build ( into.dc [ slot ] );
			jpeg_put_code ( into, 0, slot, into.dc [ slot ] );
		}

		if ( with_ac ) {
			jpeg_code_build ( into.ac [ slot ] );
			jpeg_put_code ( into, 1, slot, into.ac [ slot ] );
		}
	}

	jpeg_put_marker ( into, 0xDA, 6 + scan.count * 2 );
	into.out->push ( static_cast < uint8_t > ( scan.count ) );

	for ( int32_t i = 0; i < scan.count; i++ ) {
		into.out->push ( static_cast < uint8_t > ( scan.which [ i ] + 1 ) );
		into.out->push ( scan.which [ i ] ? 0x11 : 0x00 );
	}

	into.out->push ( static_cast < uint8_t > ( scan.first ) );
	into.out->push ( static_cast < uint8_t > ( scan.last ) );
	into.out->push ( static_cast < uint8_t > ( scan.high << 4 | scan.low ) );
	jpeg_scan_blocks ( into, scan, whole );
}

bool media::jpeg_write ( const picture& from, const jpeg_choice& choice, base::list < uint8_t >& out ) {
	out.clear ( );

	if ( from.width < 1 || from.height < 1 || from.width > 65535 || from.height > 65535 || from.rgba.count ( ) < from.width * from.height * 4 )
		return false;

	jpeg_writer* made = new ( base::allocate ( sizeof ( jpeg_writer ) ) ) jpeg_writer ( );
	jpeg_writer& into = *made;
	int32_t quality = base::clamp ( choice.quality, 1, 100 );
	int32_t factor = quality < 50 ? 5000 / quality : 200 - quality * 2;
	int32_t step = choice.half_color ? 2 : 1;
	int32_t small_wide = ( from.width + step - 1 ) / step;
	int32_t small_tall = ( from.height + step - 1 ) / step;
	base::list < float > light;
	base::list < float > blue;
	base::list < float > red;
	base::list < float > small_blue;
	base::list < float > small_red;

	into.out = &out;
	into.restart = choice.progressive ? 0 : base::clamp ( choice.restart, 0, 65535 );
	into.most_across = step;
	into.most_down = step;
	into.across_count = ( from.width + step * 8 - 1 ) / ( step * 8 );
	into.down_count = ( from.height + step * 8 - 1 ) / ( step * 8 );
	into.planes [ 0 ].across = step;
	into.planes [ 0 ].down = step;
	jpeg_basis ( into.basis );

	for ( int32_t i = 0; i < 64; i++ ) {
		into.quant [ 0 ] [ i ] = static_cast < uint16_t > ( base::clamp ( ( jpeg_quant_light [ i ] * factor + 50 ) / 100, 1, 255 ) );
		into.quant [ 1 ] [ i ] = static_cast < uint16_t > ( base::clamp ( ( jpeg_quant_color [ i ] * factor + 50 ) / 100, 1, 255 ) );
	}

	light.resize ( from.width * from.height );
	blue.resize ( from.width * from.height );
	red.resize ( from.width * from.height );

	for ( int32_t i = 0; i < from.width * from.height; i++ ) {
		float cover = static_cast < float > ( from.rgba [ i * 4 + 3 ] ) / 255.0f;
		float r = static_cast < float > ( from.rgba [ i * 4 ] ) * cover;
		float g = static_cast < float > ( from.rgba [ i * 4 + 1 ] ) * cover;
		float b = static_cast < float > ( from.rgba [ i * 4 + 2 ] ) * cover;

		light [ i ] = 0.299f * r + 0.587f * g + 0.114f * b;
		blue [ i ] = 128.0f - 0.168736f * r - 0.331264f * g + 0.5f * b;
		red [ i ] = 128.0f + 0.5f * r - 0.418688f * g - 0.081312f * b;
	}

	small_blue.resize ( small_wide * small_tall );
	small_red.resize ( small_wide * small_tall );

	for ( int32_t y = 0; y < small_tall; y++ )
		for ( int32_t x = 0; x < small_wide; x++ ) {
			float sum_blue = 0.0f;
			float sum_red = 0.0f;

			for ( int32_t v = 0; v < step; v++ )
				for ( int32_t h = 0; h < step; h++ ) {
					int32_t at = base::least ( y * step + v, from.height - 1 ) * from.width + base::least ( x * step + h, from.width - 1 );

					sum_blue += blue [ at ];
					sum_red += red [ at ];
				}

			small_blue [ y * small_wide + x ] = sum_blue / static_cast < float > ( step * step );
			small_red [ y * small_wide + x ] = sum_red / static_cast < float > ( step * step );
		}

	jpeg_plane_fill ( into, into.planes [ 0 ], light, from.width, from.height, into.quant [ 0 ] );
	jpeg_plane_fill ( into, into.planes [ 1 ], small_blue, small_wide, small_tall, into.quant [ 1 ] );
	jpeg_plane_fill ( into, into.planes [ 2 ], small_red, small_wide, small_tall, into.quant [ 1 ] );
	out.push ( 0xFF );
	out.push ( 0xD8 );
	jpeg_put_marker ( into, 0xE0, 16 );

	const uint8_t note [ 14 ] = { 'J', 'F', 'I', 'F', 0, 1, 1, 0, 0, 1, 0, 1, 0, 0 };

	for ( uint8_t byte : note )
		out.push ( byte );

	for ( int32_t slot = 0; slot < 2; slot++ ) {
		jpeg_put_marker ( into, 0xDB, 67 );
		out.push ( static_cast < uint8_t > ( slot ) );

		for ( int32_t k = 0; k < 64; k++ )
			out.push ( static_cast < uint8_t > ( into.quant [ slot ] [ jpeg_zigzag [ k ] ] ) );
	}

	jpeg_put_marker ( into, choice.progressive ? 0xC2 : 0xC0, 17 );
	out.push ( 8 );
	out.push ( static_cast < uint8_t > ( from.height >> 8 ) );
	out.push ( static_cast < uint8_t > ( from.height ) );
	out.push ( static_cast < uint8_t > ( from.width >> 8 ) );
	out.push ( static_cast < uint8_t > ( from.width ) );
	out.push ( 3 );

	for ( int32_t i = 0; i < 3; i++ ) {
		out.push ( static_cast < uint8_t > ( i + 1 ) );
		out.push ( static_cast < uint8_t > ( into.planes [ i ].across << 4 | into.planes [ i ].down ) );
		out.push ( i ? 1 : 0 );
	}

	if ( into.restart > 0 ) {
		jpeg_put_marker ( into, 0xDD, 4 );
		out.push ( static_cast < uint8_t > ( into.restart >> 8 ) );
		out.push ( static_cast < uint8_t > ( into.restart ) );
	}

	if ( choice.progressive ) {
		for ( const jpeg_scan& scan : jpeg_script )
			jpeg_scan_write ( into, scan, false );
	} else {
		jpeg_scan whole;

		whole.count = 3;
		whole.which [ 1 ] = 1;
		whole.which [ 2 ] = 2;
		jpeg_scan_write ( into, whole, true );
	}

	out.push ( 0xFF );
	out.push ( 0xD9 );
	into.~jpeg_writer ( );
	base::release ( made );

	return true;
}