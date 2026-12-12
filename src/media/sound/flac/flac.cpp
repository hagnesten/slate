#include "media/sound/flac/flac.h"
#include "base/math/math.h"

uint32_t media::flac_take ( flac_source& from, int32_t count ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {
		if ( from.at >= from.size * 8 ) {
			from.broken = true;

			return 0;
		}

		value = value << 1 | ( from.data [ from.at >> 3 ] >> ( 7 - ( from.at & 7 ) ) & 1 );
		from.at++;
	}

	return value;
}

int32_t media::flac_take_signed ( flac_source& from, int32_t count ) {
	if ( count < 1 || count > 32 )
		return 0;

	uint32_t value = flac_take ( from, count );

	if ( count < 32 && value >> ( count - 1 ) & 1 )
		value |= ~0u << count;

	return static_cast < int32_t > ( value );
}

uint32_t media::flac_unary ( flac_source& from ) {
	uint32_t zeros = 0;

	while ( !from.broken && flac_take ( from, 1 ) == 0 )
		zeros++;

	return zeros;
}

uint8_t media::flac_check_small ( const uint8_t* data, int64_t size ) {
	uint8_t sum = 0;

	for ( int64_t i = 0; i < size; i++ ) {
		sum ^= data [ i ];

		for ( int32_t bit = 0; bit < 8; bit++ )
			sum = static_cast < uint8_t > ( sum & 0x80 ? sum << 1 ^ 0x07 : sum << 1 );
	}

	return sum;
}

uint16_t media::flac_check_wide ( const uint8_t* data, int64_t size ) {
	uint16_t sum = 0;

	for ( int64_t i = 0; i < size; i++ ) {
		sum = static_cast < uint16_t > ( sum ^ data [ i ] << 8 );

		for ( int32_t bit = 0; bit < 8; bit++ )
			sum = static_cast < uint16_t > ( sum & 0x8000 ? sum << 1 ^ 0x8005 : sum << 1 );
	}

	return sum;
}

bool media::flac_residual ( flac_source& from, int32_t* out, int32_t block, int32_t order ) {
	uint32_t method = flac_take ( from, 2 );
	int32_t split = static_cast < int32_t > ( flac_take ( from, 4 ) );
	int32_t size = method == 0 ? 4 : 5;
	int32_t at = order;

	if ( method > 1 || ( block >> split ) << split != block )
		return false;

	for ( int32_t part = 0; part < 1 << split; part++ ) {
		int32_t count = ( block >> split ) - ( part == 0 ? order : 0 );
		uint32_t choice = flac_take ( from, size );

		if ( count < 0 || at + count > block || from.broken )
			return false;

		if ( choice == ( 1u << size ) - 1 ) {
			int32_t raw = static_cast < int32_t > ( flac_take ( from, 5 ) );

			for ( int32_t i = 0; i < count; i++ )
				out [ at++ ] = raw > 0 ? flac_take_signed ( from, raw ) : 0;

			continue;
		}

		for ( int32_t i = 0; i < count; i++ ) {
			uint32_t folded = flac_unary ( from ) << choice | ( choice > 0 ? flac_take ( from, static_cast < int32_t > ( choice ) ) : 0 );

			out [ at++ ] = static_cast < int32_t > ( folded >> 1 ) ^ -static_cast < int32_t > ( folded & 1 );
		}

		if ( from.broken )
			return false;
	}

	return at == block;
}

bool media::flac_channel ( flac_source& from, int32_t* out, int32_t block, int32_t bits ) {
	uint32_t head = flac_take ( from, 8 );
	int32_t kind = static_cast < int32_t > ( head >> 1 & 63 );
	int32_t wasted = 0;
	int32_t factors [ 32 ];

	if ( head & 0x80 )
		return false;

	if ( head & 1 )
		wasted = static_cast < int32_t > ( flac_unary ( from ) ) + 1;

	bits -= wasted;

	if ( bits < 1 || bits > 32 || from.broken )
		return false;

	if ( kind == 0 ) {
		int32_t value = flac_take_signed ( from, bits );

		for ( int32_t i = 0; i < block; i++ )
			out [ i ] = value;
	} else if ( kind == 1 ) {
		for ( int32_t i = 0; i < block; i++ )
			out [ i ] = flac_take_signed ( from, bits );
	} else if ( kind >= 8 && kind <= 12 ) {
		int32_t order = kind - 8;

		if ( order > block )
			return false;

		for ( int32_t i = 0; i < order; i++ )
			out [ i ] = flac_take_signed ( from, bits );

		if ( !flac_residual ( from, out, block, order ) )
			return false;

		for ( int32_t i = order; i < block; i++ ) {
			int64_t guess = 0;

			if ( order == 1 )
				guess = out [ i - 1 ];
			else if ( order == 2 )
				guess = 2 * static_cast < int64_t > ( out [ i - 1 ] ) - out [ i - 2 ];
			else if ( order == 3 )
				guess = 3 * static_cast < int64_t > ( out [ i - 1 ] ) - 3 * static_cast < int64_t > ( out [ i - 2 ] ) + out [ i - 3 ];
			else if ( order == 4 )
				guess = 4 * static_cast < int64_t > ( out [ i - 1 ] ) - 6 * static_cast < int64_t > ( out [ i - 2 ] ) + 4 * static_cast < int64_t > ( out [ i - 3 ] ) - out [ i - 4 ];

			out [ i ] = static_cast < int32_t > ( out [ i ] + guess );
		}
	} else if ( kind >= 32 ) {
		int32_t order = kind - 31;

		if ( order > block )
			return false;

		for ( int32_t i = 0; i < order; i++ )
			out [ i ] = flac_take_signed ( from, bits );

		int32_t fine = static_cast < int32_t > ( flac_take ( from, 4 ) ) + 1;
		int32_t shift = flac_take_signed ( from, 5 );

		if ( fine == 16 || shift < 0 )
			return false;

		for ( int32_t i = 0; i < order; i++ )
			factors [ i ] = flac_take_signed ( from, fine );

		if ( !flac_residual ( from, out, block, order ) )
			return false;

		for ( int32_t i = order; i < block; i++ ) {
			int64_t guess = 0;

			for ( int32_t k = 0; k < order; k++ )
				guess += static_cast < int64_t > ( factors [ k ] ) * out [ i - 1 - k ];

			out [ i ] = static_cast < int32_t > ( out [ i ] + ( guess >> shift ) );
		}
	} else {
		return false;
	}

	for ( int32_t i = 0; wasted > 0 && i < block; i++ )
		out [ i ] = static_cast < int32_t > ( static_cast < uint32_t > ( out [ i ] ) << wasted );

	return !from.broken;
}

bool media::flac_frame ( flac_source& from, int32_t channels, int32_t bits, base::list < int32_t >& work, sound& out ) {
	int64_t start = from.at >> 3;

	if ( flac_take ( from, 15 ) != 0x7FFC )
		return false;

	flac_take ( from, 1 );

	int32_t size_code = static_cast < int32_t > ( flac_take ( from, 4 ) );
	int32_t rate_code = static_cast < int32_t > ( flac_take ( from, 4 ) );
	int32_t layout = static_cast < int32_t > ( flac_take ( from, 4 ) );
	int32_t depth_code = static_cast < int32_t > ( flac_take ( from, 3 ) );
	const int32_t depths [ 8 ] = { bits, 8, 12, 0, 16, 20, 24, 32 };
	int32_t block = 0;

	flac_take ( from, 1 );

	uint32_t first = flac_take ( from, 8 );

	for ( int32_t more = 0; first & 0x80 && first & 0x40 >> more && more < 6; more++ )
		flac_take ( from, 8 );

	if ( size_code == 1 )
		block = 192;
	else if ( size_code >= 2 && size_code <= 5 )
		block = 576 << ( size_code - 2 );
	else if ( size_code == 6 )
		block = static_cast < int32_t > ( flac_take ( from, 8 ) ) + 1;
	else if ( size_code == 7 )
		block = static_cast < int32_t > ( flac_take ( from, 16 ) ) + 1;
	else if ( size_code >= 8 )
		block = 256 << ( size_code - 8 );

	if ( rate_code == 12 )
		flac_take ( from, 8 );
	else if ( rate_code == 13 || rate_code == 14 )
		flac_take ( from, 16 );

	int64_t head_size = ( from.at >> 3 ) - start;
	uint32_t small = flac_take ( from, 8 );
	int32_t depth = depths [ depth_code ];
	int32_t count = layout < 8 ? layout + 1 : 2;

	if ( from.broken || block < 1 || rate_code == 15 || depth < 4 || depth > 24 || layout > 10 || count != channels || small != flac_check_small ( from.data + start, head_size ) )
		return false;

	work.resize ( block * count );

	for ( int32_t channel = 0; channel < count; channel++ ) {
		bool side = ( layout == 8 && channel == 1 ) || ( layout == 9 && channel == 0 ) || ( layout == 10 && channel == 1 );

		if ( !flac_channel ( from, work.data ( ) + channel * block, block, depth + ( side ? 1 : 0 ) ) )
			return false;
	}

	while ( from.at & 7 )
		flac_take ( from, 1 );

	int64_t body_size = ( from.at >> 3 ) - start;
	uint32_t wide = flac_take ( from, 16 );

	if ( from.broken || wide != flac_check_wide ( from.data + start, body_size ) )
		return false;

	float scale = 1.0f / static_cast < float > ( 1 << ( depth - 1 ) );

	for ( int32_t i = 0; i < block; i++ ) {
		int32_t a = work [ i ];
		int32_t b = count > 1 ? work [ block + i ] : 0;

		if ( layout == 8 ) {
			b = a - b;
		} else if ( layout == 9 ) {
			a = a + b;
		} else if ( layout == 10 ) {
			int32_t middle = static_cast < int32_t > ( static_cast < uint32_t > ( a ) << 1 ) | ( b & 1 );

			a = ( middle + b ) >> 1;
			b = ( middle - b ) >> 1;
		}

		for ( int32_t channel = 0; channel < count; channel++ ) {
			int32_t value = layout >= 8 ? ( channel == 0 ? a : b ) : work [ channel * block + i ];

			out.samples.push ( static_cast < float > ( value ) * scale );
		}
	}

	return true;
}

bool media::flac_is ( const uint8_t* data, int64_t size ) {
	return size > 42 && data [ 0 ] == 'f' && data [ 1 ] == 'L' && data [ 2 ] == 'a' && data [ 3 ] == 'C';
}

bool media::flac_read ( const uint8_t* data, int64_t size, sound& out ) {
	flac_source from;
	base::list < int32_t > work;
	int32_t bits = 0;
	bool last = false;

	out = sound ( );
	out.samples.clear ( );
	out.channels = 0;

	if ( !flac_is ( data, size ) )
		return false;

	from.data = data;
	from.size = size;
	from.at = 32;

	while ( !last && !from.broken ) {
		last = flac_take ( from, 1 ) != 0;

		uint32_t kind = flac_take ( from, 7 );
		int64_t length = flac_take ( from, 24 );
		int64_t next = ( from.at >> 3 ) + length;

		if ( kind == 0 && length >= 34 ) {
			flac_take ( from, 32 );
			flac_take ( from, 32 );
			flac_take ( from, 16 );
			out.rate = static_cast < int32_t > ( flac_take ( from, 20 ) );
			out.channels = static_cast < int32_t > ( flac_take ( from, 3 ) ) + 1;
			bits = static_cast < int32_t > ( flac_take ( from, 5 ) ) + 1;
		}

		if ( next > size )
			return false;

		from.at = next * 8;
	}

	if ( from.broken || out.channels < 1 || out.rate < 1 || bits < 4 || bits > 24 )
		return false;

	while ( ( from.at >> 3 ) + 6 < size ) {
		if ( !flac_frame ( from, out.channels, bits, work, out ) )
			break;
	}

	return !out.samples.empty ( );
}

void media::flac_put ( flac_sink& into, uint32_t value, int32_t count ) {
	for ( int32_t i = count - 1; i >= 0; i-- ) {
		into.hold = into.hold << 1 | ( value >> i & 1 );
		into.held++;

		if ( into.held == 8 ) {
			into.bytes.push ( static_cast < uint8_t > ( into.hold ) );
			into.hold = 0;
			into.held = 0;
		}
	}
}

int64_t media::flac_cost ( const int32_t* values, int32_t count, int32_t& best_order ) {
	int64_t sums [ 5 ] = { 0, 0, 0, 0, 0 };
	int64_t best = 0;

	for ( int32_t i = 4; i < count; i++ ) {
		int64_t a = values [ i ];
		int64_t b = a - values [ i - 1 ];
		int64_t c = b - ( static_cast < int64_t > ( values [ i - 1 ] ) - values [ i - 2 ] );
		int64_t d = c - ( static_cast < int64_t > ( values [ i - 1 ] ) - 2 * static_cast < int64_t > ( values [ i - 2 ] ) + values [ i - 3 ] );
		int64_t e = d - ( static_cast < int64_t > ( values [ i - 1 ] ) - 3 * static_cast < int64_t > ( values [ i - 2 ] ) + 3 * static_cast < int64_t > ( values [ i - 3 ] ) - values [ i - 4 ] );

		sums [ 0 ] += a < 0 ? -a : a;
		sums [ 1 ] += b < 0 ? -b : b;
		sums [ 2 ] += c < 0 ? -c : c;
		sums [ 3 ] += d < 0 ? -d : d;
		sums [ 4 ] += e < 0 ? -e : e;
	}

	best_order = 0;
	best = sums [ 0 ];

	for ( int32_t order = 1; order < 5 && order < count; order++ ) {
		if ( sums [ order ] < best ) {
			best = sums [ order ];
			best_order = order;
		}
	}

	return best;
}

int64_t media::flac_rice ( const int32_t* rest, int32_t block, int32_t order, int32_t most, int32_t& parts, int32_t* choices ) {
	int64_t best = -1;

	for ( int32_t split = 0; split <= 4; split++ ) {
		int32_t each = block >> split;
		int32_t picked [ 16 ];
		int64_t total = 0;
		int32_t at = order;

		if ( each << split != block || each <= order )
			break;

		for ( int32_t part = 0; part < 1 << split; part++ ) {
			int32_t count = each - ( part == 0 ? order : 0 );
			int64_t sum = 0;
			int64_t least = -1;

			for ( int32_t i = 0; i < count; i++ ) {
				int64_t value = rest [ at + i ];

				sum += value < 0 ? -value * 2 - 1 : value * 2;
			}

			for ( int32_t k = 0; k <= most; k++ ) {
				int64_t bits = static_cast < int64_t > ( count ) * ( k + 1 ) + ( sum >> k );

				if ( least < 0 || bits < least ) {
					least = bits;
					picked [ part ] = k;
				}
			}

			total += least + ( most > 14 ? 5 : 4 );
			at += count;
		}

		if ( best < 0 || total < best ) {
			best = total;
			parts = split;

			for ( int32_t part = 0; part < 1 << split; part++ )
				choices [ part ] = picked [ part ];
		}
	}

	return best;
}

void media::flac_put_channel ( flac_sink& into, const int32_t* values, int32_t block, int32_t bits ) {
	base::list < int32_t > rest;
	int32_t order = 0;
	int32_t split = 0;
	int32_t choices [ 16 ];
	int32_t most = bits > 17 ? 30 : 14;
	bool flat = true;

	for ( int32_t i = 1; i < block && flat; i++ )
		flat = values [ i ] == values [ 0 ];

	if ( flat ) {
		flac_put ( into, 0, 8 );
		flac_put ( into, static_cast < uint32_t > ( values [ 0 ] ), bits );

		return;
	}

	flac_cost ( values, block, order );
	rest.resize ( block );

	for ( int32_t i = 0; i < block; i++ ) {
		int64_t guess = 0;

		if ( i >= order && order == 1 )
			guess = values [ i - 1 ];
		else if ( i >= order && order == 2 )
			guess = 2 * static_cast < int64_t > ( values [ i - 1 ] ) - values [ i - 2 ];
		else if ( i >= order && order == 3 )
			guess = 3 * static_cast < int64_t > ( values [ i - 1 ] ) - 3 * static_cast < int64_t > ( values [ i - 2 ] ) + values [ i - 3 ];
		else if ( i >= order && order == 4 )
			guess = 4 * static_cast < int64_t > ( values [ i - 1 ] ) - 6 * static_cast < int64_t > ( values [ i - 2 ] ) + 4 * static_cast < int64_t > ( values [ i - 3 ] ) - values [ i - 4 ];

		rest [ i ] = static_cast < int32_t > ( values [ i ] - guess );
	}

	int64_t packed = flac_rice ( rest.data ( ), block, order, most, split, choices );

	if ( packed < 0 || packed + order * bits + 6 >= static_cast < int64_t > ( block ) * bits ) {
		flac_put ( into, 2, 8 );

		for ( int32_t i = 0; i < block; i++ )
			flac_put ( into, static_cast < uint32_t > ( values [ i ] ), bits );

		return;
	}

	flac_put ( into, static_cast < uint32_t > ( ( 8 + order ) << 1 ), 8 );

	for ( int32_t i = 0; i < order; i++ )
		flac_put ( into, static_cast < uint32_t > ( values [ i ] ), bits );

	flac_put ( into, most > 14 ? 1 : 0, 2 );
	flac_put ( into, static_cast < uint32_t > ( split ), 4 );

	int32_t at = order;

	for ( int32_t part = 0; part < 1 << split; part++ ) {
		int32_t count = ( block >> split ) - ( part == 0 ? order : 0 );
		int32_t k = choices [ part ];

		flac_put ( into, static_cast < uint32_t > ( k ), most > 14 ? 5 : 4 );

		for ( int32_t i = 0; i < count; i++ ) {
			int64_t value = rest [ at++ ];
			uint64_t folded = static_cast < uint64_t > ( value < 0 ? -value * 2 - 1 : value * 2 );
			uint64_t zeros = folded >> k;

			for ( ; zeros >= 32; zeros -= 32 )
				flac_put ( into, 0, 32 );

			flac_put ( into, 1, static_cast < int32_t > ( zeros ) + 1 );

			if ( k > 0 )
				flac_put ( into, static_cast < uint32_t > ( folded & ( ( 1ull << k ) - 1 ) ), k );
		}
	}
}

bool media::flac_write ( const sound& from, int32_t bits, base::list < uint8_t >& out ) {
	int32_t frames = sound_frames ( from );
	int32_t channels = from.channels;
	float scale = static_cast < float > ( ( 1 << ( bits - 1 ) ) - 1 );
	base::list < int32_t > planes [ 4 ];
	flac_sink head;

	out.clear ( );

	if ( ( bits != 16 && bits != 24 ) || channels < 1 || channels > 2 || from.rate < 1 || from.rate > 655350 )
		return false;

	flac_put ( head, 0x664C6143, 32 );
	flac_put ( head, 0x80, 8 );
	flac_put ( head, 34, 24 );
	flac_put ( head, 4096, 16 );
	flac_put ( head, 4096, 16 );
	flac_put ( head, 0, 24 );
	flac_put ( head, 0, 24 );
	flac_put ( head, static_cast < uint32_t > ( from.rate ), 20 );
	flac_put ( head, static_cast < uint32_t > ( channels - 1 ), 3 );
	flac_put ( head, static_cast < uint32_t > ( bits - 1 ), 5 );
	flac_put ( head, 0, 4 );
	flac_put ( head, static_cast < uint32_t > ( frames ), 32 );

	for ( int32_t i = 0; i < 4; i++ )
		flac_put ( head, 0, 32 );

	out = head.bytes;

	for ( int32_t first = 0, number = 0; first < frames; first += 4096, number++ ) {
		int32_t block = base::least ( frames - first, 4096 );
		int32_t layout = channels - 1;
		int32_t orders [ 4 ];
		int64_t costs [ 4 ] = { 0, 0, 0, 0 };
		flac_sink made;

		for ( int32_t plane = 0; plane < 4; plane++ )
			planes [ plane ].resize ( block );

		for ( int32_t i = 0; i < block; i++ ) {
			for ( int32_t channel = 0; channel < channels; channel++ ) {
				float value = base::clamp ( from.samples [ ( first + i ) * channels + channel ], -1.0f, 1.0f ) * scale;

				planes [ channel ] [ i ] = static_cast < int32_t > ( value < 0.0f ? value - 0.5f : value + 0.5f );
			}

			if ( channels == 2 ) {
				planes [ 2 ] [ i ] = ( planes [ 0 ] [ i ] + planes [ 1 ] [ i ] ) >> 1;
				planes [ 3 ] [ i ] = planes [ 0 ] [ i ] - planes [ 1 ] [ i ];
			}
		}

		for ( int32_t plane = 0; channels == 2 && plane < 4; plane++ )
			costs [ plane ] = flac_cost ( planes [ plane ].data ( ), block, orders [ plane ] );

		if ( channels == 2 ) {
			int64_t least = costs [ 0 ] + costs [ 1 ];

			if ( costs [ 0 ] + costs [ 3 ] < least ) {
				least = costs [ 0 ] + costs [ 3 ];
				layout = 8;
			}

			if ( costs [ 3 ] + costs [ 1 ] < least ) {
				least = costs [ 3 ] + costs [ 1 ];
				layout = 9;
			}

			if ( costs [ 2 ] + costs [ 3 ] < least )
				layout = 10;
		}

		flac_put ( made, 0xFFF8, 16 );
		flac_put ( made, 0x70, 8 );
		flac_put ( made, static_cast < uint32_t > ( layout << 4 | ( bits == 16 ? 4 : 6 ) << 1 ), 8 );

		if ( number < 0x80 ) {
			flac_put ( made, static_cast < uint32_t > ( number ), 8 );
		} else if ( number < 0x800 ) {
			flac_put ( made, static_cast < uint32_t > ( 0xC0 | number >> 6 ), 8 );
			flac_put ( made, static_cast < uint32_t > ( 0x80 | ( number & 63 ) ), 8 );
		} else if ( number < 0x10000 ) {
			flac_put ( made, static_cast < uint32_t > ( 0xE0 | number >> 12 ), 8 );
			flac_put ( made, static_cast < uint32_t > ( 0x80 | ( number >> 6 & 63 ) ), 8 );
			flac_put ( made, static_cast < uint32_t > ( 0x80 | ( number & 63 ) ), 8 );
		} else {
			flac_put ( made, static_cast < uint32_t > ( 0xF0 | number >> 18 ), 8 );
			flac_put ( made, static_cast < uint32_t > ( 0x80 | ( number >> 12 & 63 ) ), 8 );
			flac_put ( made, static_cast < uint32_t > ( 0x80 | ( number >> 6 & 63 ) ), 8 );
			flac_put ( made, static_cast < uint32_t > ( 0x80 | ( number & 63 ) ), 8 );
		}

		flac_put ( made, static_cast < uint32_t > ( block - 1 ), 16 );
		flac_put ( made, flac_check_small ( made.bytes.data ( ), made.bytes.count ( ) ), 8 );

		if ( layout == 0 ) {
			flac_put_channel ( made, planes [ 0 ].data ( ), block, bits );
		} else if ( layout == 1 ) {
			flac_put_channel ( made, planes [ 0 ].data ( ), block, bits );
			flac_put_channel ( made, planes [ 1 ].data ( ), block, bits );
		} else if ( layout == 8 ) {
			flac_put_channel ( made, planes [ 0 ].data ( ), block, bits );
			flac_put_channel ( made, planes [ 3 ].data ( ), block, bits + 1 );
		} else if ( layout == 9 ) {
			flac_put_channel ( made, planes [ 3 ].data ( ), block, bits + 1 );
			flac_put_channel ( made, planes [ 1 ].data ( ), block, bits );
		} else {
			flac_put_channel ( made, planes [ 2 ].data ( ), block, bits );
			flac_put_channel ( made, planes [ 3 ].data ( ), block, bits + 1 );
		}

		while ( made.held != 0 )
			flac_put ( made, 0, 1 );

		flac_put ( made, flac_check_wide ( made.bytes.data ( ), made.bytes.count ( ) ), 16 );

		for ( uint8_t each : made.bytes )
			out.push ( each );
	}

	return true;
}