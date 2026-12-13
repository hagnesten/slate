#include "media/sound/vorbis/vorbis.h"
#include "media/sound/vorbis_tables/vorbis_tables.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

uint32_t media::vorbis_take ( vorbis_bits& from, int32_t count ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {
		int64_t byte = from.at >> 3;
		uint32_t bit = byte < from.size ? ( from.data [ byte ] >> ( from.at & 7 ) ) & 1u : 0u;

		value |= bit << i;
		from.at++;
	}

	return value;
}

float media::vorbis_float ( uint32_t raw ) {
	double mantissa = static_cast < double > ( raw & 0x1FFFFFu );
	int32_t power = static_cast < int32_t > ( ( raw & 0x7FE00000u ) >> 21 ) - 788;
	double scale = 1.0;

	while ( power > 0 ) {
		scale *= 2.0;
		power--;
	}

	while ( power < 0 ) {
		scale *= 0.5;
		power++;
	}

	double value = mantissa * scale;

	return static_cast < float > ( ( raw & 0x80000000u ) ? -value : value );
}

int32_t media::vorbis_log ( uint32_t value ) {
	int32_t bits = 0;

	while ( value ) {
		bits++;
		value >>= 1;
	}

	return bits;
}

int32_t media::vorbis_lookup_count ( int32_t entries, int32_t dimensions ) {
	int32_t r = 1;

	for ( ; ; r++ ) {
		int64_t power = 1;

		for ( int32_t d = 0; d < dimensions && power <= entries; d++ )
			power *= r + 1;

		if ( power > entries )
			return r;
	}
}

bool media::vorbis_book_read ( vorbis_bits& from, vorbis_book& book ) {
	if ( vorbis_take ( from, 24 ) != 0x564342u )
		return false;

	book.dimensions = static_cast < int32_t > ( vorbis_take ( from, 16 ) );
	book.entries = static_cast < int32_t > ( vorbis_take ( from, 24 ) );

	if ( book.dimensions < 1 || book.entries < 1 || book.entries > ( 1 << 20 ) )
		return false;

	book.lengths.resize ( book.entries );

	if ( !vorbis_take ( from, 1 ) ) {
		bool sparse = vorbis_take ( from, 1 ) != 0;

		for ( int32_t i = 0; i < book.entries; i++ )
			book.lengths [ i ] = static_cast < uint8_t > ( !sparse || vorbis_take ( from, 1 ) ? vorbis_take ( from, 5 ) + 1 : 0 );
	} else {
		int32_t entry = 0;
		int32_t length = static_cast < int32_t > ( vorbis_take ( from, 5 ) ) + 1;

		while ( entry < book.entries ) {
			int32_t number = static_cast < int32_t > ( vorbis_take ( from, vorbis_log ( static_cast < uint32_t > ( book.entries - entry ) ) ) );

			if ( entry + number > book.entries || length > 32 )
				return false;

			for ( int32_t i = 0; i < number; i++ )
				book.lengths [ entry + i ] = static_cast < uint8_t > ( length );

			entry += number;
			length++;
		}
	}

	book.lookup = static_cast < int32_t > ( vorbis_take ( from, 4 ) );

	if ( book.lookup > 2 )
		return false;

	if ( book.lookup ) {
		float minimum = vorbis_float ( vorbis_take ( from, 32 ) );
		float delta = vorbis_float ( vorbis_take ( from, 32 ) );
		int32_t value_bits = static_cast < int32_t > ( vorbis_take ( from, 4 ) ) + 1;
		bool sequence = vorbis_take ( from, 1 ) != 0;
		int32_t count = book.lookup == 1 ? vorbis_lookup_count ( book.entries, book.dimensions ) : book.entries * book.dimensions;
		base::list < uint32_t > multiplicands;

		multiplicands.resize ( count );

		for ( int32_t i = 0; i < count; i++ )
			multiplicands [ i ] = vorbis_take ( from, value_bits );

		book.values.resize ( book.entries * book.dimensions );

		for ( int32_t e = 0; e < book.entries; e++ ) {
			float last = 0.0f;
			int32_t divisor = 1;

			for ( int32_t d = 0; d < book.dimensions; d++ ) {
				int32_t index = book.lookup == 1 ? ( e / divisor ) % count : e * book.dimensions + d;
				float value = static_cast < float > ( multiplicands [ index ] ) * delta + minimum + last;

				if ( sequence )
					last = value;

				book.values [ e * book.dimensions + d ] = value;
				divisor *= count;
			}
		}
	}

	uint32_t available [ 33 ] = { };
	bool first = true;

	book.tree.clear ( );
	book.tree.push ( 0 );
	book.tree.push ( 0 );

	for ( int32_t e = 0; e < book.entries; e++ ) {
		int32_t length = book.lengths [ e ];
		uint32_t code = 0;

		if ( !length )
			continue;

		if ( first ) {
			for ( int32_t z = 1; z <= length; z++ )
				available [ z ] = 1u << ( 32 - z );

			first = false;
		} else {
			int32_t z = length;

			while ( z > 0 && !available [ z ] )
				z--;

			if ( z == 0 )
				return false;

			uint32_t taken = available [ z ];

			available [ z ] = 0;

			for ( int32_t y = length; y > z; y-- )
				available [ y ] = taken + ( 1u << ( 32 - y ) );

			code = taken >> ( 32 - length );
		}

		int32_t node = 0;

		for ( int32_t b = length - 1; b >= 0; b-- ) {
			int32_t slot = node * 2 + static_cast < int32_t > ( ( code >> b ) & 1u );

			if ( b == 0 ) {
				book.tree [ slot ] = -1 - e;
			} else {
				if ( book.tree [ slot ] <= 0 ) {
					book.tree [ slot ] = book.tree.count ( ) / 2;
					book.tree.push ( 0 );
					book.tree.push ( 0 );
				}

				node = book.tree [ slot ];
			}
		}
	}

	return true;
}

int32_t media::vorbis_entry ( const vorbis_book& book, vorbis_bits& from ) {
	int32_t node = 0;

	for ( int32_t step = 0; step < 33 && from.at < from.size * 8; step++ ) {
		int32_t next = book.tree [ node * 2 + static_cast < int32_t > ( vorbis_take ( from, 1 ) ) ];

		if ( next < 0 )
			return -1 - next;

		if ( next == 0 )
			return -1;

		node = next;
	}

	return -1;
}

bool media::vorbis_floor_read ( vorbis_bits& from, int32_t books, vorbis_floor& floor ) {
	int32_t largest = -1;

	floor.partitions = static_cast < int32_t > ( vorbis_take ( from, 5 ) );

	for ( int32_t i = 0; i < floor.partitions; i++ ) {
		floor.classes [ i ] = static_cast < int32_t > ( vorbis_take ( from, 4 ) );
		largest = base::most ( largest, floor.classes [ i ] );
	}

	for ( int32_t c = 0; c <= largest; c++ ) {
		floor.class_dimensions [ c ] = static_cast < int32_t > ( vorbis_take ( from, 3 ) ) + 1;
		floor.class_subclasses [ c ] = static_cast < int32_t > ( vorbis_take ( from, 2 ) );

		if ( floor.class_subclasses [ c ] ) {
			floor.class_books [ c ] = static_cast < int32_t > ( vorbis_take ( from, 8 ) );

			if ( floor.class_books [ c ] >= books )
				return false;
		}

		for ( int32_t j = 0; j < ( 1 << floor.class_subclasses [ c ] ); j++ ) {
			floor.subclass_books [ c ] [ j ] = static_cast < int32_t > ( vorbis_take ( from, 8 ) ) - 1;

			if ( floor.subclass_books [ c ] [ j ] >= books )
				return false;
		}
	}

	floor.multiplier = static_cast < int32_t > ( vorbis_take ( from, 2 ) ) + 1;

	int32_t range_bits = static_cast < int32_t > ( vorbis_take ( from, 4 ) );

	floor.xs.clear ( );
	floor.xs.push ( 0 );
	floor.xs.push ( 1 << range_bits );

	for ( int32_t i = 0; i < floor.partitions; i++ )
		for ( int32_t j = 0; j < floor.class_dimensions [ floor.classes [ i ] ]; j++ )
			floor.xs.push ( static_cast < int32_t > ( vorbis_take ( from, range_bits ) ) );

	int32_t count = floor.xs.count ( );

	if ( count > 65 )
		return false;

	floor.order.resize ( count );
	floor.low.resize ( count );
	floor.high.resize ( count );

	for ( int32_t i = 0; i < count; i++ )
		floor.order [ i ] = i;

	for ( int32_t i = 1; i < count; i++ ) {
		for ( int32_t j = i; j > 0 && floor.xs [ floor.order [ j - 1 ] ] > floor.xs [ floor.order [ j ] ]; j-- ) {
			int32_t held = floor.order [ j ];

			floor.order [ j ] = floor.order [ j - 1 ];
			floor.order [ j - 1 ] = held;
		}
	}

	for ( int32_t i = 1; i < count; i++ )
		if ( floor.xs [ floor.order [ i ] ] == floor.xs [ floor.order [ i - 1 ] ] )
			return false;

	for ( int32_t i = 2; i < count; i++ ) {
		int32_t low = 0;
		int32_t high = 1;

		for ( int32_t j = 0; j < i; j++ ) {
			if ( floor.xs [ j ] < floor.xs [ i ] && floor.xs [ j ] > floor.xs [ low ] )
				low = j;

			if ( floor.xs [ j ] > floor.xs [ i ] && floor.xs [ j ] < floor.xs [ high ] )
				high = j;
		}

		floor.low [ i ] = low;
		floor.high [ i ] = high;
	}

	return true;
}

bool media::vorbis_lsp_floor_read ( vorbis_bits& from, int32_t books, vorbis_floor& floor ) {
	floor.lsp_order = static_cast < int32_t > ( vorbis_take ( from, 8 ) );
	floor.lsp_rate = static_cast < int32_t > ( vorbis_take ( from, 16 ) );
	floor.bark_size = static_cast < int32_t > ( vorbis_take ( from, 16 ) );
	floor.amplitude_bits = static_cast < int32_t > ( vorbis_take ( from, 6 ) );
	floor.amplitude_offset = static_cast < int32_t > ( vorbis_take ( from, 8 ) );
	floor.book_count = static_cast < int32_t > ( vorbis_take ( from, 4 ) ) + 1;

	for ( int32_t i = 0; i < floor.book_count; i++ ) {
		floor.book_list [ i ] = static_cast < int32_t > ( vorbis_take ( from, 8 ) );

		if ( floor.book_list [ i ] >= books )
			return false;
	}

	return floor.lsp_order > 0 && floor.lsp_rate > 0 && floor.bark_size > 0 && from.at <= from.size * 8;
}

bool media::vorbis_lsp_floor_decode ( const vorbis_decoder& decoder, const vorbis_floor& floor, vorbis_bits& from, base::list < float >& lsp ) {
	int32_t raw = static_cast < int32_t > ( vorbis_take ( from, floor.amplitude_bits ) );

	if ( raw <= 0 || from.at > from.size * 8 )
		return false;

	int32_t most = ( 1 << floor.amplitude_bits ) - 1;
	float amplitude = static_cast < float > ( raw ) / static_cast < float > ( most ) * static_cast < float > ( floor.amplitude_offset );
	int32_t number = static_cast < int32_t > ( vorbis_take ( from, vorbis_log ( static_cast < uint32_t > ( floor.book_count ) ) ) );

	if ( number >= floor.book_count || from.at > from.size * 8 )
		return false;

	const vorbis_book& book = decoder.books [ floor.book_list [ number ] ];

	if ( book.dimensions <= 0 || book.values.empty ( ) )
		return false;

	lsp.resize ( floor.lsp_order + book.dimensions + 1 );

	for ( int32_t count = 0; count < floor.lsp_order; count += book.dimensions ) {
		int32_t entry = vorbis_entry ( book, from );

		if ( entry < 0 )
			return false;

		for ( int32_t d = 0; d < book.dimensions; d++ )
			lsp [ count + d ] = book.values [ entry * book.dimensions + d ];
	}

	float last = 0.0f;

	for ( int32_t j = 0; j < floor.lsp_order; ) {
		for ( int32_t k = 0; j < floor.lsp_order && k < book.dimensions; k++, j++ )
			lsp [ j ] += last;

		last = lsp [ j - 1 ];
	}

	lsp [ floor.lsp_order ] = amplitude;

	return true;
}

double media::vorbis_bark ( float frequency ) {
	return static_cast < double > ( 13.1f ) * base::arc_tangent_wide ( static_cast < double > ( 0.00074f * frequency ) ) + static_cast < double > ( 2.24f ) * base::arc_tangent_wide ( static_cast < double > ( frequency * frequency * 1.85e-8f ) ) + static_cast < double > ( 1e-4f * frequency );
}

void media::vorbis_lsp_floor_render ( const vorbis_floor& floor, base::list < float >& lsp, float* out, int32_t half ) {
	int32_t order = floor.lsp_order;
	int32_t size = floor.bark_size;
	float nyquist = static_cast < float > ( floor.lsp_rate ) / 2.0f;
	float scale = static_cast < float > ( static_cast < double > ( size ) / vorbis_bark ( nyquist ) );
	float amplitude = lsp [ order ];
	float step = static_cast < float > ( 3.14159265358979323846 / static_cast < double > ( size ) );
	float twice [ 256 ] = { };
	int32_t i = 0;

	for ( int32_t j = 0; j < order && j < 256; j++ )
		twice [ j ] = 2.0f * static_cast < float > ( base::cosine_wide ( static_cast < double > ( lsp [ j ] ) ) );

	while ( i < half ) {
		int32_t k = static_cast < int32_t > ( base::floor_wide ( vorbis_bark ( nyquist / static_cast < float > ( half ) * static_cast < float > ( i ) ) * static_cast < double > ( scale ) ) );

		k = k < size ? k : size - 1;

		float p = 0.5f;
		float q = 0.5f;
		float w = 2.0f * static_cast < float > ( base::cosine_wide ( static_cast < double > ( step * static_cast < float > ( k ) ) ) );
		int32_t j = 1;

		for ( ; j < order; j += 2 ) {
			q *= w - twice [ j - 1 ];
			p *= w - twice [ j ];
		}

		if ( j == order ) {
			q *= w - twice [ j - 1 ];
			p *= p * ( 4.0f - w * w );
			q *= q;
		}
		else {
			p *= p * ( 2.0f - w );
			q *= q * ( 2.0f + w );
		}

		float level = static_cast < float > ( base::exponent_wide ( ( static_cast < double > ( amplitude ) / base::root_wide ( static_cast < double > ( p + q ) ) - static_cast < double > ( floor.amplitude_offset ) ) * static_cast < double > ( 0.11512925f ) ) );

		out [ i ] = level;

		while ( ++i < half ) {
			int32_t next = static_cast < int32_t > ( base::floor_wide ( vorbis_bark ( nyquist / static_cast < float > ( half ) * static_cast < float > ( i ) ) * static_cast < double > ( scale ) ) );

			next = next < size ? next : size - 1;

			if ( next != k )
				break;

			out [ i ] = level;
		}
	}
}

bool media::vorbis_residue_read ( vorbis_bits& from, int32_t books, vorbis_residue& residue ) {
	residue.begin = static_cast < int32_t > ( vorbis_take ( from, 24 ) );
	residue.end = static_cast < int32_t > ( vorbis_take ( from, 24 ) );
	residue.partition_size = static_cast < int32_t > ( vorbis_take ( from, 24 ) ) + 1;
	residue.classifications = static_cast < int32_t > ( vorbis_take ( from, 6 ) ) + 1;
	residue.classbook = static_cast < int32_t > ( vorbis_take ( from, 8 ) );

	if ( residue.classbook >= books )
		return false;

	int32_t cascade [ 64 ] = { };

	for ( int32_t i = 0; i < residue.classifications; i++ ) {
		cascade [ i ] = static_cast < int32_t > ( vorbis_take ( from, 3 ) );

		if ( vorbis_take ( from, 1 ) )
			cascade [ i ] |= static_cast < int32_t > ( vorbis_take ( from, 5 ) ) << 3;
	}

	for ( int32_t i = 0; i < residue.classifications; i++ ) {
		for ( int32_t j = 0; j < 8; j++ ) {
			residue.books [ i ] [ j ] = ( cascade [ i ] >> j ) & 1 ? static_cast < int32_t > ( vorbis_take ( from, 8 ) ) : -1;

			if ( residue.books [ i ] [ j ] >= books )
				return false;
		}
	}

	return true;
}

bool media::vorbis_mapping_read ( vorbis_bits& from, const vorbis_decoder& decoder, vorbis_mapping& mapping ) {
	if ( vorbis_take ( from, 16 ) != 0 )
		return false;

	mapping.submaps = vorbis_take ( from, 1 ) ? static_cast < int32_t > ( vorbis_take ( from, 4 ) ) + 1 : 1;
	mapping.steps = 0;

	int32_t width = vorbis_log ( static_cast < uint32_t > ( decoder.channels - 1 ) );

	if ( vorbis_take ( from, 1 ) ) {
		mapping.steps = static_cast < int32_t > ( vorbis_take ( from, 8 ) ) + 1;

		for ( int32_t i = 0; i < mapping.steps; i++ ) {
			mapping.magnitudes [ i ] = static_cast < int32_t > ( vorbis_take ( from, width ) );
			mapping.angles [ i ] = static_cast < int32_t > ( vorbis_take ( from, width ) );

			if ( mapping.magnitudes [ i ] == mapping.angles [ i ] || mapping.magnitudes [ i ] >= decoder.channels || mapping.angles [ i ] >= decoder.channels )
				return false;
		}
	}

	if ( vorbis_take ( from, 2 ) != 0 )
		return false;

	for ( int32_t c = 0; c < decoder.channels; c++ ) {
		mapping.mux [ c ] = mapping.submaps > 1 ? static_cast < int32_t > ( vorbis_take ( from, 4 ) ) : 0;

		if ( mapping.mux [ c ] >= mapping.submaps )
			return false;
	}

	for ( int32_t i = 0; i < mapping.submaps; i++ ) {
		vorbis_take ( from, 8 );
		mapping.submap_floor [ i ] = static_cast < int32_t > ( vorbis_take ( from, 8 ) );
		mapping.submap_residue [ i ] = static_cast < int32_t > ( vorbis_take ( from, 8 ) );

		if ( mapping.submap_floor [ i ] >= decoder.floors.count ( ) || mapping.submap_residue [ i ] >= decoder.residues.count ( ) )
			return false;
	}

	return true;
}

bool media::vorbis_header ( vorbis_decoder& decoder, const uint8_t* data, int64_t size ) {
	if ( size < 7 || data [ 1 ] != 'v' || data [ 2 ] != 'o' || data [ 3 ] != 'r' || data [ 4 ] != 'b' || data [ 5 ] != 'i' || data [ 6 ] != 's' )
		return false;

	vorbis_bits from;

	from.data = data + 7;
	from.size = size - 7;

	if ( data [ 0 ] == 1 ) {
		if ( vorbis_take ( from, 32 ) != 0 )
			return false;

		decoder.channels = static_cast < int32_t > ( vorbis_take ( from, 8 ) );
		decoder.rate = static_cast < int32_t > ( vorbis_take ( from, 32 ) );
		vorbis_take ( from, 32 );
		vorbis_take ( from, 32 );
		vorbis_take ( from, 32 );
		decoder.sizes [ 0 ] = 1 << vorbis_take ( from, 4 );
		decoder.sizes [ 1 ] = 1 << vorbis_take ( from, 4 );

		if ( decoder.channels < 1 || decoder.channels > vorbis_max_channels || decoder.rate < 1 || decoder.sizes [ 0 ] < 64 || decoder.sizes [ 1 ] > 8192 || decoder.sizes [ 0 ] > decoder.sizes [ 1 ] )
			return false;

		decoder.headers = 1;

		return true;
	}

	if ( data [ 0 ] == 3 ) {
		decoder.headers = base::most ( decoder.headers, 2 );

		return decoder.channels > 0;
	}

	if ( data [ 0 ] != 5 || decoder.channels < 1 )
		return false;

	int32_t books = static_cast < int32_t > ( vorbis_take ( from, 8 ) ) + 1;

	decoder.books.clear ( );

	for ( int32_t i = 0; i < books; i++ )
		if ( !vorbis_book_read ( from, decoder.books.emplace ( ) ) )
			return false;

	int32_t times = static_cast < int32_t > ( vorbis_take ( from, 6 ) ) + 1;

	for ( int32_t i = 0; i < times; i++ )
		if ( vorbis_take ( from, 16 ) != 0 )
			return false;

	int32_t floors = static_cast < int32_t > ( vorbis_take ( from, 6 ) ) + 1;

	decoder.floors.clear ( );

	for ( int32_t i = 0; i < floors; i++ ) {
		vorbis_floor& floor = decoder.floors.emplace ( );

		floor.kind = static_cast < int32_t > ( vorbis_take ( from, 16 ) );

		if ( floor.kind == 0 ) {
			if ( !vorbis_lsp_floor_read ( from, books, floor ) )
				return false;
		}
		else if ( floor.kind != 1 || !vorbis_floor_read ( from, books, floor ) )
			return false;
	}

	int32_t residues = static_cast < int32_t > ( vorbis_take ( from, 6 ) ) + 1;

	decoder.residues.clear ( );

	for ( int32_t i = 0; i < residues; i++ ) {
		vorbis_residue& residue = decoder.residues.emplace ( );

		residue.kind = static_cast < int32_t > ( vorbis_take ( from, 16 ) );

		if ( residue.kind > 2 || !vorbis_residue_read ( from, books, residue ) )
			return false;
	}

	int32_t mappings = static_cast < int32_t > ( vorbis_take ( from, 6 ) ) + 1;

	decoder.mappings.clear ( );

	for ( int32_t i = 0; i < mappings; i++ )
		if ( !vorbis_mapping_read ( from, decoder, decoder.mappings.emplace ( ) ) )
			return false;

	int32_t modes = static_cast < int32_t > ( vorbis_take ( from, 6 ) ) + 1;

	decoder.modes.clear ( );

	for ( int32_t i = 0; i < modes; i++ ) {
		vorbis_mode& mode = decoder.modes.emplace ( );

		mode.long_block = vorbis_take ( from, 1 ) != 0;

		if ( vorbis_take ( from, 16 ) != 0 || vorbis_take ( from, 16 ) != 0 )
			return false;

		mode.mapping = static_cast < int32_t > ( vorbis_take ( from, 8 ) );

		if ( mode.mapping >= mappings )
			return false;
	}

	if ( !vorbis_take ( from, 1 ) || from.at > from.size * 8 )
		return false;

	aac_transform_prepare ( decoder.transforms [ 0 ], decoder.sizes [ 0 ] / 2 );
	aac_transform_prepare ( decoder.transforms [ 1 ], decoder.sizes [ 1 ] / 2 );

	for ( int32_t c = 0; c < decoder.channels; c++ ) {
		decoder.spectra [ c ].resize ( decoder.sizes [ 1 ] );
		decoder.blocks [ c ].resize ( decoder.sizes [ 1 ] );
		decoder.previous [ c ].resize ( decoder.sizes [ 1 ] / 2 );
	}

	decoder.window.resize ( decoder.sizes [ 1 ] );
	decoder.started = false;
	decoder.headers = 3;

	return true;
}

bool media::vorbis_floor_decode ( const vorbis_decoder& decoder, const vorbis_floor& floor, vorbis_bits& from, base::list < int32_t >& ys ) {
	if ( !vorbis_take ( from, 1 ) )
		return false;

	const int32_t ranges [ 4 ] = { 256, 128, 86, 64 };
	int32_t width = vorbis_log ( static_cast < uint32_t > ( ranges [ floor.multiplier - 1 ] - 1 ) );
	int32_t offset = 2;

	ys.resize ( floor.xs.count ( ) );
	ys [ 0 ] = static_cast < int32_t > ( vorbis_take ( from, width ) );
	ys [ 1 ] = static_cast < int32_t > ( vorbis_take ( from, width ) );

	for ( int32_t i = 0; i < floor.partitions; i++ ) {
		int32_t kind = floor.classes [ i ];
		int32_t dimensions = floor.class_dimensions [ kind ];
		int32_t bits = floor.class_subclasses [ kind ];
		int32_t mask = ( 1 << bits ) - 1;
		int32_t value = 0;

		if ( bits ) {
			value = vorbis_entry ( decoder.books [ floor.class_books [ kind ] ], from );

			if ( value < 0 )
				return false;
		}

		for ( int32_t j = 0; j < dimensions; j++ ) {
			int32_t book = floor.subclass_books [ kind ] [ value & mask ];

			value >>= bits;
			ys [ offset + j ] = book >= 0 ? vorbis_entry ( decoder.books [ book ], from ) : 0;

			if ( ys [ offset + j ] < 0 )
				return false;
		}

		offset += dimensions;
	}

	return true;
}

void media::vorbis_floor_render ( const vorbis_floor& floor, base::list < int32_t >& ys, float* out, int32_t half ) {
	const int32_t ranges [ 4 ] = { 256, 128, 86, 64 };
	int32_t range = ranges [ floor.multiplier - 1 ];
	int32_t count = floor.xs.count ( );
	bool step [ 65 ] = { };
	int32_t final_y [ 65 ] = { };

	step [ 0 ] = true;
	step [ 1 ] = true;
	final_y [ 0 ] = ys [ 0 ];
	final_y [ 1 ] = ys [ 1 ];

	for ( int32_t i = 2; i < count; i++ ) {
		int32_t low = floor.low [ i ];
		int32_t high = floor.high [ i ];
		int32_t dy = final_y [ high ] - final_y [ low ];
		int32_t adx = floor.xs [ high ] - floor.xs [ low ];
		int32_t ady = dy < 0 ? -dy : dy;
		int32_t off = ady * ( floor.xs [ i ] - floor.xs [ low ] ) / adx;
		int32_t predicted = dy < 0 ? final_y [ low ] - off : final_y [ low ] + off;
		int32_t value = ys [ i ];
		int32_t high_room = range - predicted;
		int32_t low_room = predicted;
		int32_t room = ( high_room < low_room ? high_room : low_room ) * 2;

		if ( value ) {
			step [ low ] = true;
			step [ high ] = true;
			step [ i ] = true;

			if ( value >= room )
				final_y [ i ] = high_room > low_room ? value - low_room + predicted : predicted - value + high_room - 1;
			else
				final_y [ i ] = ( value & 1 ) ? predicted - ( value + 1 ) / 2 : predicted + value / 2;
		} else {
			step [ i ] = false;
			final_y [ i ] = predicted;
		}
	}

	int32_t lx = 0;
	int32_t ly = final_y [ floor.order [ 0 ] ] * floor.multiplier;
	int32_t hx = 0;
	int32_t hy = ly;

	for ( int32_t i = 1; i < count; i++ ) {
		int32_t index = floor.order [ i ];

		if ( !step [ index ] )
			continue;

		hy = final_y [ index ] * floor.multiplier;
		hx = floor.xs [ index ];

		int32_t dy = hy - ly;
		int32_t adx = hx - lx;
		int32_t ady = dy < 0 ? -dy : dy;
		int32_t base_step = adx ? dy / adx : 0;
		int32_t sy = dy < 0 ? base_step - 1 : base_step + 1;
		int32_t y = ly;
		int32_t err = 0;

		ady -= ( base_step < 0 ? -base_step : base_step ) * adx;

		if ( lx < half )
			out [ lx ] = vorbis_floor_decibels [ base::clamp ( y, 0, 255 ) ];

		for ( int32_t x = lx + 1; x < hx; x++ ) {
			err += ady;

			if ( err >= adx ) {
				err -= adx;
				y += sy;
			} else {
				y += base_step;
			}

			if ( x < half )
				out [ x ] = vorbis_floor_decibels [ base::clamp ( y, 0, 255 ) ];
		}

		lx = hx;
		ly = hy;
	}

	for ( int32_t x = hx; x < half; x++ )
		out [ x ] = vorbis_floor_decibels [ base::clamp ( hy, 0, 255 ) ];
}

bool media::vorbis_residue_fill ( const vorbis_decoder& decoder, const vorbis_residue& residue, vorbis_bits& from, float** targets, const bool* quiet, int32_t vectors, int32_t length ) {
	int32_t begin = base::least ( residue.begin, length );
	int32_t end = base::least ( residue.end, length );
	int32_t to_read = end - begin;
	const vorbis_book& classbook = decoder.books [ residue.classbook ];
	int32_t per_word = classbook.dimensions;
	int32_t partitions = to_read > 0 ? to_read / residue.partition_size : 0;
	base::list < int32_t > classes;

	if ( partitions <= 0 )
		return true;

	classes.resize ( vectors * ( partitions + per_word ) );

	for ( int32_t pass = 0; pass < 8; pass++ ) {
		int32_t done = 0;

		while ( done < partitions ) {
			if ( pass == 0 ) {
				for ( int32_t j = 0; j < vectors; j++ ) {
					if ( quiet [ j ] )
						continue;

					int32_t word = vorbis_entry ( classbook, from );

					if ( word < 0 )
						return false;

					for ( int32_t i = per_word - 1; i >= 0; i-- ) {
						classes [ j * ( partitions + per_word ) + done + i ] = word % residue.classifications;
						word /= residue.classifications;
					}
				}
			}

			for ( int32_t i = 0; i < per_word && done < partitions; i++, done++ ) {
				for ( int32_t j = 0; j < vectors; j++ ) {
					if ( quiet [ j ] )
						continue;

					int32_t kind = classes [ j * ( partitions + per_word ) + done ];
					int32_t book_index = residue.books [ kind ] [ pass ];

					if ( book_index < 0 )
						continue;

					const vorbis_book& book = decoder.books [ book_index ];
					float* target = targets [ j ] + begin + done * residue.partition_size;
					int32_t dimensions = book.dimensions;

					if ( book.values.empty ( ) )
						return false;

					if ( residue.kind == 0 ) {
						int32_t stride = residue.partition_size / dimensions;

						for ( int32_t k = 0; k < stride; k++ ) {
							int32_t entry = vorbis_entry ( book, from );

							if ( entry < 0 )
								return false;

							for ( int32_t d = 0; d < dimensions; d++ )
								target [ k + d * stride ] += book.values [ entry * dimensions + d ];
						}
					} else {
						for ( int32_t k = 0; k < residue.partition_size; ) {
							int32_t entry = vorbis_entry ( book, from );

							if ( entry < 0 )
								return false;

							for ( int32_t d = 0; d < dimensions && k < residue.partition_size; d++ )
								target [ k++ ] += book.values [ entry * dimensions + d ];
						}
					}
				}
			}
		}
	}

	return true;
}

void media::vorbis_residue_decode ( vorbis_decoder& decoder, const vorbis_residue& residue, vorbis_bits& from, int32_t* members, int32_t count, const bool* skipped, int32_t half ) {
	bool interleaved = residue.kind == 2;
	int32_t vectors = interleaved ? 1 : count;
	int32_t length = interleaved ? half * count : half;
	base::list < float > joined;
	float* targets [ vorbis_max_channels ] = { };
	bool quiet [ vorbis_max_channels ] = { };
	bool everything_quiet = true;

	for ( int32_t i = 0; i < count; i++ )
		everything_quiet = everything_quiet && skipped [ i ];

	if ( interleaved ) {
		if ( everything_quiet )
			return;

		joined.resize ( length );

		for ( int32_t i = 0; i < length; i++ )
			joined [ i ] = 0.0f;

		targets [ 0 ] = joined.data ( );
	} else {
		for ( int32_t i = 0; i < count; i++ ) {
			targets [ i ] = decoder.spectra [ members [ i ] ].data ( );
			quiet [ i ] = skipped [ i ];
		}
	}

	vorbis_residue_fill ( decoder, residue, from, targets, quiet, vectors, length );

	if ( interleaved )
		for ( int32_t i = 0; i < half; i++ )
			for ( int32_t c = 0; c < count; c++ )
				decoder.spectra [ members [ c ] ] [ i ] = joined [ i * count + c ];
}

void media::vorbis_window ( vorbis_decoder& decoder, int32_t size, bool previous_long, bool next_long ) {
	double half_pi = 1.5707963267948966;
	bool long_block = size == decoder.sizes [ 1 ] && decoder.sizes [ 0 ] != decoder.sizes [ 1 ];
	int32_t short_size = decoder.sizes [ 0 ];
	int32_t left_start = 0;
	int32_t left_end = size / 2;
	int32_t right_start = size / 2;
	int32_t right_end = size;

	if ( long_block && !previous_long ) {
		left_start = size / 4 - short_size / 4;
		left_end = size / 4 + short_size / 4;
	}

	if ( long_block && !next_long ) {
		right_start = size * 3 / 4 - short_size / 4;
		right_end = size * 3 / 4 + short_size / 4;
	}

	int32_t left_n = left_end - left_start;
	int32_t right_n = right_end - right_start;

	for ( int32_t i = 0; i < size; i++ ) {
		double value = 0.0;

		if ( i >= left_start && i < left_end ) {
			double inner = base::sine_wide ( ( static_cast < double > ( i - left_start ) + 0.5 ) / left_n * half_pi );

			value = base::sine_wide ( half_pi * inner * inner );
		} else if ( i >= left_end && i < right_start ) {
			value = 1.0;
		} else if ( i >= right_start && i < right_end ) {
			double inner = base::sine_wide ( ( static_cast < double > ( i - right_start ) + 0.5 ) / right_n * half_pi + half_pi );

			value = base::sine_wide ( half_pi * inner * inner );
		}

		decoder.window [ i ] = static_cast < float > ( value );
	}
}

int32_t media::vorbis_packet ( vorbis_decoder& decoder, const uint8_t* data, int64_t size, base::list < float >& out ) {
	vorbis_bits from;

	from.data = data;
	from.size = size;

	if ( decoder.headers < 3 || size < 1 || vorbis_take ( from, 1 ) != 0 )
		return 0;

	int32_t mode_index = static_cast < int32_t > ( vorbis_take ( from, vorbis_log ( static_cast < uint32_t > ( decoder.modes.count ( ) - 1 ) ) ) );

	if ( mode_index >= decoder.modes.count ( ) )
		return 0;

	const vorbis_mode& mode = decoder.modes [ mode_index ];
	int32_t size_now = decoder.sizes [ mode.long_block ? 1 : 0 ];
	int32_t half = size_now / 2;
	bool previous_long = true;
	bool next_long = true;

	if ( mode.long_block ) {
		previous_long = vorbis_take ( from, 1 ) != 0;
		next_long = vorbis_take ( from, 1 ) != 0;
	}

	const vorbis_mapping& mapping = decoder.mappings [ mode.mapping ];
	bool no_residue [ vorbis_max_channels ] = { };
	bool floor_used [ vorbis_max_channels ] = { };

	for ( int32_t c = 0; c < decoder.channels; c++ ) {
		const vorbis_floor& floor = decoder.floors [ mapping.submap_floor [ mapping.mux [ c ] ] ];

		if ( floor.kind == 0 )
			floor_used [ c ] = vorbis_lsp_floor_decode ( decoder, floor, from, decoder.floor_lsp [ c ] );
		else
			floor_used [ c ] = vorbis_floor_decode ( decoder, floor, from, decoder.floor_ys [ c ] );
		no_residue [ c ] = !floor_used [ c ];
	}

	for ( int32_t i = 0; i < mapping.steps; i++ ) {
		if ( !no_residue [ mapping.magnitudes [ i ] ] || !no_residue [ mapping.angles [ i ] ] ) {
			no_residue [ mapping.magnitudes [ i ] ] = false;
			no_residue [ mapping.angles [ i ] ] = false;
		}
	}

	for ( int32_t c = 0; c < decoder.channels; c++ )
		for ( int32_t i = 0; i < half; i++ )
			decoder.spectra [ c ] [ i ] = 0.0f;

	for ( int32_t s = 0; s < mapping.submaps; s++ ) {
		int32_t members [ vorbis_max_channels ] = { };
		bool skipped [ vorbis_max_channels ] = { };
		int32_t count = 0;

		for ( int32_t c = 0; c < decoder.channels; c++ ) {
			if ( mapping.mux [ c ] != s )
				continue;

			skipped [ count ] = no_residue [ c ];
			members [ count++ ] = c;
		}

		vorbis_residue_decode ( decoder, decoder.residues [ mapping.submap_residue [ s ] ], from, members, count, skipped, half );
	}

	for ( int32_t i = mapping.steps - 1; i >= 0; i-- ) {
		float* magnitude = decoder.spectra [ mapping.magnitudes [ i ] ].data ( );
		float* angle = decoder.spectra [ mapping.angles [ i ] ].data ( );

		for ( int32_t j = 0; j < half; j++ ) {
			float m = magnitude [ j ];
			float a = angle [ j ];

			if ( m > 0.0f ) {
				if ( a > 0.0f ) {
					angle [ j ] = m - a;
				} else {
					angle [ j ] = m;
					magnitude [ j ] = m + a;
				}
			} else {
				if ( a > 0.0f ) {
					angle [ j ] = m + a;
				} else {
					angle [ j ] = m;
					magnitude [ j ] = m - a;
				}
			}
		}
	}

	base::list < float > curve;

	curve.resize ( half );
	vorbis_window ( decoder, size_now, previous_long, next_long );

	for ( int32_t c = 0; c < decoder.channels; c++ ) {
		float* spectrum = decoder.spectra [ c ].data ( );

		if ( floor_used [ c ] ) {
			const vorbis_floor& floor = decoder.floors [ mapping.submap_floor [ mapping.mux [ c ] ] ];

			if ( floor.kind == 0 )
				vorbis_lsp_floor_render ( floor, decoder.floor_lsp [ c ], curve.data ( ), half );
			else
				vorbis_floor_render ( floor, decoder.floor_ys [ c ], curve.data ( ), half );

			for ( int32_t i = 0; i < half; i++ )
				spectrum [ i ] *= curve [ i ];
		} else {
			for ( int32_t i = 0; i < half; i++ )
				spectrum [ i ] = 0.0f;
		}

		aac_inverse ( decoder.transforms [ mode.long_block ? 1 : 0 ], spectrum, decoder.blocks [ c ].data ( ), 1.0f );

		for ( int32_t i = 0; i < size_now; i++ )
			decoder.blocks [ c ] [ i ] *= decoder.window [ i ];
	}

	int32_t produced = 0;

	if ( decoder.started ) {
		int32_t previous = decoder.previous_size;
		int32_t start = previous * 3 / 4 - size_now / 4;

		produced = previous / 4 + size_now / 4;

		int32_t first = out.count ( );

		out.resize ( first + produced * decoder.channels );

		for ( int32_t j = 0; j < produced; j++ ) {
			int32_t t = previous / 2 + j;

			for ( int32_t c = 0; c < decoder.channels; c++ ) {
				float value = t < previous ? decoder.previous [ c ] [ t - previous / 2 ] : 0.0f;

				if ( t >= start && t - start < size_now )
					value += decoder.blocks [ c ] [ t - start ];

				out [ first + j * decoder.channels + c ] = value;
			}
		}
	}

	for ( int32_t c = 0; c < decoder.channels; c++ )
		for ( int32_t i = 0; i < half; i++ )
			decoder.previous [ c ] [ i ] = decoder.blocks [ c ] [ half + i ];

	decoder.previous_size = size_now;
	decoder.started = true;

	return produced;
}

void media::vorbis_mix ( const vorbis_decoder& decoder, const base::list < float >& planar, int32_t frames, int32_t channels, base::list < float >& samples ) {
	sound_fold ( planar.data ( ), frames, decoder.channels, channels, samples );
}

bool media::vorbis_setup_lacing ( const uint8_t* data, int64_t size, vorbis_decoder& decoder ) {
	if ( size < 3 || data [ 0 ] != 2 )
		return false;

	int64_t at = 1;
	int64_t lengths [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {
		while ( at < size && data [ at ] == 255 ) {
			lengths [ i ] += 255;
			at++;
		}

		if ( at >= size )
			return false;

		lengths [ i ] += data [ at++ ];
	}

	int64_t third = size - at - lengths [ 0 ] - lengths [ 1 ];

	if ( third <= 0 )
		return false;

	return vorbis_header ( decoder, data + at, lengths [ 0 ] ) && vorbis_header ( decoder, data + at + lengths [ 0 ], lengths [ 1 ] ) && vorbis_header ( decoder, data + at + lengths [ 0 ] + lengths [ 1 ], third );
}

bool media::vorbis_packets ( const uint8_t* setup, int64_t setup_size, const base::list < const uint8_t* >& packets, const base::list < int32_t >& sizes, sound& out ) {
	vorbis_decoder* decoder = new ( base::allocate ( sizeof ( vorbis_decoder ) ) ) vorbis_decoder ( );
	base::list < float > planar;
	int32_t frames = 0;
	bool fine = vorbis_setup_lacing ( setup, setup_size, *decoder );

	for ( int32_t p = 0; fine && p < packets.count ( ); p++ )
		frames += vorbis_packet ( *decoder, packets [ p ], sizes [ p ], planar );

	if ( fine ) {
		out.rate = decoder->rate;
		out.channels = decoder->channels == 1 ? 1 : 2;
		out.samples.clear ( );
		vorbis_mix ( *decoder, planar, frames, out.channels, out.samples );
		fine = !out.samples.empty ( );
	}

	decoder->~vorbis_decoder ( );
	base::release ( decoder );

	return fine;
}