#include "media/fonts/truetype/truetype.h"
#include "media/fonts/compact/compact.h"
#include "media/fonts/kerning/kerning.h"

uint32_t media::font_u16 ( const font_face& face, uint32_t at ) {
	if ( at + 2 > static_cast < uint32_t > ( face.file.count ( ) ) )
		return 0;

	return ( static_cast < uint32_t > ( face.file [ static_cast < int32_t > ( at ) ] ) << 8 ) | face.file [ static_cast < int32_t > ( at + 1 ) ];
}

int32_t media::font_s16 ( const font_face& face, uint32_t at ) {
	return static_cast < int16_t > ( font_u16 ( face, at ) );
}

uint32_t media::font_u32 ( const font_face& face, uint32_t at ) {
	return ( font_u16 ( face, at ) << 16 ) | font_u16 ( face, at + 2 );
}

uint32_t media::font_table_size ( const font_face& face, const char* tag ) {
	uint32_t count = font_u16 ( face, face.start + 4 );

	for ( uint32_t i = 0; i < count; i++ ) {
		uint32_t at = face.start + 12 + i * 16;
		bool match = true;

		for ( uint32_t k = 0; k < 4; k++ )
			match = match && at + k < static_cast < uint32_t > ( face.file.count ( ) ) && face.file [ static_cast < int32_t > ( at + k ) ] == static_cast < uint8_t > ( tag [ k ] );

		if ( match && font_u32 ( face, at + 8 ) + font_u32 ( face, at + 12 ) <= static_cast < uint32_t > ( face.file.count ( ) ) )
			return font_u32 ( face, at + 12 );
	}

	return 0;
}

uint32_t media::font_table ( const font_face& face, const char* tag ) {
	uint32_t count = font_u16 ( face, face.start + 4 );

	for ( uint32_t i = 0; i < count; i++ ) {
		uint32_t at = face.start + 12 + i * 16;
		bool match = true;

		for ( uint32_t k = 0; k < 4; k++ )
			match = match && at + k < static_cast < uint32_t > ( face.file.count ( ) ) && face.file [ static_cast < int32_t > ( at + k ) ] == static_cast < uint8_t > ( tag [ k ] );

		if ( match && font_u32 ( face, at + 8 ) + font_u32 ( face, at + 12 ) <= static_cast < uint32_t > ( face.file.count ( ) ) )
			return font_u32 ( face, at + 8 );
	}

	return 0;
}

bool media::font_read ( font_face& face, int32_t index ) {
	face.ready = false;
	face.start = 0;
	face.faces = 1;

	if ( font_u32 ( face, 0 ) == 0x74746366u ) {
		face.faces = static_cast < int32_t > ( font_u32 ( face, 8 ) );

		if ( index < 0 || index >= face.faces )
			return false;

		face.start = font_u32 ( face, 12 + static_cast < uint32_t > ( index ) * 4 );
	}

	uint32_t head = font_table ( face, "head" );
	uint32_t hhea = font_table ( face, "hhea" );
	uint32_t maxp = font_table ( face, "maxp" );
	uint32_t cmap = font_table ( face, "cmap" );
	uint32_t os2 = font_table ( face, "OS/2" );

	face.loca_at = font_table ( face, "loca" );
	face.glyf_at = font_table ( face, "glyf" );
	face.hmtx_at = font_table ( face, "hmtx" );

	face.compact = !face.glyf_at && compact_read ( face );

	if ( !head || !hhea || !maxp || !cmap || !face.hmtx_at || ( !face.compact && ( !face.loca_at || !face.glyf_at ) ) )
		return false;

	kerning_read ( face );

	face.units = static_cast < int32_t > ( font_u16 ( face, head + 18 ) );
	face.long_offsets = font_s16 ( face, head + 50 ) != 0;
	face.ascent = font_s16 ( face, hhea + 4 );
	face.descent = font_s16 ( face, hhea + 6 );
	face.line_gap = font_s16 ( face, hhea + 8 );
	face.metric_count = static_cast < int32_t > ( font_u16 ( face, hhea + 34 ) );
	face.glyph_count = static_cast < int32_t > ( font_u16 ( face, maxp + 4 ) );
	face.cap_height = os2 && font_u16 ( face, os2 ) >= 2 ? font_s16 ( face, os2 + 88 ) : face.ascent * 7 / 10;

	uint32_t tables = font_u16 ( face, cmap + 2 );
	int32_t best = -1;

	for ( uint32_t i = 0; i < tables; i++ ) {
		uint32_t record = cmap + 4 + i * 8;
		uint32_t system = font_u16 ( face, record );
		uint32_t encoding = font_u16 ( face, record + 2 );
		uint32_t at = cmap + font_u32 ( face, record + 4 );
		int32_t format = static_cast < int32_t > ( font_u16 ( face, at ) );
		int32_t rank = format == 12 && ( ( system == 3 && encoding == 10 ) || system == 0 ) ? 3 : format == 4 && ( ( system == 3 && encoding == 1 ) || system == 0 ) ? 2 : -1;

		if ( rank > best ) {
			best = rank;
			face.map_at = at;
			face.map_format = format;
		}
	}

	face.ready = best >= 0 && face.units > 0 && face.glyph_count > 0;

	return face.ready;
}

int32_t media::font_glyph ( const font_face& face, uint32_t code ) {
	if ( !face.ready )
		return 0;

	if ( face.map_format == 12 ) {
		uint32_t groups = font_u32 ( face, face.map_at + 12 );
		uint32_t low = 0;
		uint32_t high = groups;

		while ( low < high ) {
			uint32_t middle = ( low + high ) / 2;
			uint32_t at = face.map_at + 16 + middle * 12;
			uint32_t first = font_u32 ( face, at );
			uint32_t last = font_u32 ( face, at + 4 );

			if ( code < first )
				high = middle;
			else if ( code > last )
				low = middle + 1;
			else
				return static_cast < int32_t > ( font_u32 ( face, at + 8 ) + ( code - first ) );
		}

		return 0;
	}

	if ( code > 0xFFFF )
		return 0;

	uint32_t segments = font_u16 ( face, face.map_at + 6 ) / 2;
	uint32_t ends = face.map_at + 14;
	uint32_t starts = ends + segments * 2 + 2;
	uint32_t deltas = starts + segments * 2;
	uint32_t ranges = deltas + segments * 2;

	for ( uint32_t s = 0; s < segments; s++ ) {
		if ( code > font_u16 ( face, ends + s * 2 ) )
			continue;

		uint32_t first = font_u16 ( face, starts + s * 2 );

		if ( code < first )
			return 0;

		uint32_t range = font_u16 ( face, ranges + s * 2 );

		if ( range == 0 )
			return static_cast < int32_t > ( ( code + font_u16 ( face, deltas + s * 2 ) ) & 0xFFFF );

		uint32_t glyph = font_u16 ( face, ranges + s * 2 + range + ( code - first ) * 2 );

		return glyph ? static_cast < int32_t > ( ( glyph + font_u16 ( face, deltas + s * 2 ) ) & 0xFFFF ) : 0;
	}

	return 0;
}

float media::font_advance ( const font_face& face, int32_t glyph ) {
	if ( !face.ready || face.metric_count < 1 )
		return 0.0f;

	int32_t index = glyph < face.metric_count ? glyph : face.metric_count - 1;

	return static_cast < float > ( font_u16 ( face, face.hmtx_at + static_cast < uint32_t > ( index ) * 4 ) );
}

bool media::font_outline ( const font_face& face, int32_t glyph, base::list < font_point >& out, int32_t depth ) {
	if ( !face.ready || glyph < 0 || glyph >= face.glyph_count || depth > font_nesting )
		return false;

	if ( face.compact )
		return compact_outline ( face, glyph, out );

	uint32_t index = static_cast < uint32_t > ( glyph );
	uint32_t from = face.long_offsets ? font_u32 ( face, face.loca_at + index * 4 ) : font_u16 ( face, face.loca_at + index * 2 ) * 2;
	uint32_t to = face.long_offsets ? font_u32 ( face, face.loca_at + index * 4 + 4 ) : font_u16 ( face, face.loca_at + index * 2 + 2 ) * 2;

	if ( to <= from )
		return true;

	uint32_t at = face.glyf_at + from;
	int32_t contours = font_s16 ( face, at );

	if ( contours < 0 ) {
		uint32_t part = at + 10;
		bool more = true;

		while ( more ) {
			uint32_t flags = font_u16 ( face, part );
			int32_t child = static_cast < int32_t > ( font_u16 ( face, part + 2 ) );
			float dx = 0.0f;
			float dy = 0.0f;
			float m [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };

			part += 4;

			if ( flags & 1 ) {
				dx = static_cast < float > ( font_s16 ( face, part ) );
				dy = static_cast < float > ( font_s16 ( face, part + 2 ) );
				part += 4;
			} else {
				dx = static_cast < float > ( static_cast < int8_t > ( face.file [ static_cast < int32_t > ( part ) ] ) );
				dy = static_cast < float > ( static_cast < int8_t > ( face.file [ static_cast < int32_t > ( part + 1 ) ] ) );
				part += 2;
			}

			if ( flags & 8 ) {
				m [ 0 ] = m [ 3 ] = static_cast < float > ( font_s16 ( face, part ) ) / 16384.0f;
				part += 2;
			} else if ( flags & 0x40 ) {
				m [ 0 ] = static_cast < float > ( font_s16 ( face, part ) ) / 16384.0f;
				m [ 3 ] = static_cast < float > ( font_s16 ( face, part + 2 ) ) / 16384.0f;
				part += 4;
			} else if ( flags & 0x80 ) {
				for ( int32_t k = 0; k < 4; k++ )
					m [ k ] = static_cast < float > ( font_s16 ( face, part + static_cast < uint32_t > ( k ) * 2 ) ) / 16384.0f;

				part += 8;
			}

			int32_t first = out.count ( );

			if ( !font_outline ( face, child, out, depth + 1 ) )
				return false;

			for ( int32_t p = first; p < out.count ( ); p++ ) {
				float x = out [ p ].x;
				float y = out [ p ].y;

				out [ p ].x = x * m [ 0 ] + y * m [ 2 ] + ( flags & 2 ? dx : 0.0f );
				out [ p ].y = x * m [ 1 ] + y * m [ 3 ] + ( flags & 2 ? dy : 0.0f );
			}

			more = ( flags & 0x20 ) != 0;
		}

		return true;
	}

	uint32_t ends = at + 10;
	int32_t points = contours ? static_cast < int32_t > ( font_u16 ( face, ends + static_cast < uint32_t > ( contours - 1 ) * 2 ) ) + 1 : 0;
	uint32_t cursor = ends + static_cast < uint32_t > ( contours ) * 2;

	cursor += 2 + font_u16 ( face, cursor );

	if ( points <= 0 || points > 20000 || cursor >= static_cast < uint32_t > ( face.file.count ( ) ) )
		return points == 0;

	base::list < uint8_t > flags;

	while ( flags.count ( ) < points && cursor < static_cast < uint32_t > ( face.file.count ( ) ) ) {
		uint8_t flag = face.file [ static_cast < int32_t > ( cursor++ ) ];
		int32_t repeat = ( flag & 8 ) && cursor < static_cast < uint32_t > ( face.file.count ( ) ) ? face.file [ static_cast < int32_t > ( cursor++ ) ] : 0;

		for ( int32_t r = 0; r <= repeat && flags.count ( ) < points; r++ )
			flags.push ( flag );
	}

	if ( flags.count ( ) < points )
		return false;

	int32_t first = out.count ( );
	int32_t value = 0;

	for ( int32_t p = 0; p < points; p++ ) {
		uint8_t flag = flags [ p ];

		if ( flag & 2 ) {
			int32_t step = cursor < static_cast < uint32_t > ( face.file.count ( ) ) ? face.file [ static_cast < int32_t > ( cursor ) ] : 0;

			cursor++;
			value += ( flag & 16 ) ? step : -step;
		} else if ( !( flag & 16 ) ) {
			value += font_s16 ( face, cursor );
			cursor += 2;
		}

		font_point& made = out.emplace ( );

		made.x = static_cast < float > ( value );
		made.on = ( flag & 1 ) != 0;
	}

	value = 0;

	for ( int32_t p = 0; p < points; p++ ) {
		uint8_t flag = flags [ p ];

		if ( flag & 4 ) {
			int32_t step = cursor < static_cast < uint32_t > ( face.file.count ( ) ) ? face.file [ static_cast < int32_t > ( cursor ) ] : 0;

			cursor++;
			value += ( flag & 32 ) ? step : -step;
		} else if ( !( flag & 32 ) ) {
			value += font_s16 ( face, cursor );
			cursor += 2;
		}

		out [ first + p ].y = static_cast < float > ( value );
	}

	for ( int32_t c = 0; c < contours; c++ ) {
		int32_t last = static_cast < int32_t > ( font_u16 ( face, ends + static_cast < uint32_t > ( c ) * 2 ) );

		if ( last < points )
			out [ first + last ].last = true;
	}

	return true;
}