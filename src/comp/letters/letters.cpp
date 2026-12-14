#include "comp/letters/letters.h"
#include "draw/type/type.h"
#include "media/fonts/kerning/kerning.h"
#include "media/fonts/library/library.h"
#include "media/fonts/names/names.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const media::font_face* comp::letters_face ( const letters_style& style ) {
	if ( style.font && style.font [ 0 ] ) {
		const char* wanted = style.font_style && style.font_style [ 0 ] ? style.font_style : style.bold ? "Bold" : "Regular";
		const media::font_face* chosen = media::library_face ( style.font, wanted );

		if ( chosen )
			return chosen;
	}

	if ( !draw::type_load ( ) )
		return nullptr;

	return style.bold && draw::type_shared.faces [ 1 ].ready ? &draw::type_shared.faces [ 1 ] : &draw::type_shared.faces [ 0 ];
}

bool comp::letters_system_family ( base::writer& out ) {
	base::writer style;

	out.clear ( );

	if ( !draw::type_load ( ) )
		return false;

	const media::font_face& face = draw::type_shared.faces [ 0 ];
	uint32_t at = media::font_table ( face, "name" );

	return at && media::names_family ( face.file.data ( ) + at, media::font_table_size ( face, "name" ), out, style );
}

float comp::letters_line_width ( const media::font_face& face, const char* words, int32_t size, const letters_style& style ) {
	float scale = style.size / static_cast < float > ( face.units );
	float wide = 0.0f;
	int32_t at = 0;
	int32_t before = 0;

	while ( at < size ) {
		uint32_t code = 0;

		at += base::next_code ( words + at, code );

		int32_t glyph = media::font_glyph ( face, code );

		wide += ( media::font_advance ( face, glyph ) + media::font_kern ( face, before, glyph ) ) * scale + style.tracking * style.size / 1000.0f;
		before = glyph;
	}

	return wide;
}

int32_t comp::letters_count ( const char* words ) {
	int32_t count = 0;
	int32_t at = 0;
	int32_t total = base::length ( words );

	while ( at < total ) {
		uint32_t code = 0;

		at += base::next_code ( words + at, code );
		count += code != '\n' ? 1 : 0;
	}

	return count;
}

float comp::letters_weight ( const letters_style& style, int32_t index, int32_t count ) {
	float place = ( static_cast < float > ( index ) + 0.5f ) / static_cast < float > ( base::most ( count, 1 ) ) * 100.0f;
	float soft = base::most ( style.range_soft, 0.001f );

	return base::clamp ( ( place - style.range_start ) / soft + 0.5f, 0.0f, 1.0f ) * base::clamp ( ( style.range_end - place ) / soft + 0.5f, 0.0f, 1.0f );
}

int32_t comp::letters_units ( const char* words, int32_t unit ) {
	int32_t count = 0;
	int32_t at = 0;
	int32_t total = base::length ( words );
	bool inside = false;

	if ( unit == 0 )
		return letters_count ( words );

	if ( unit == 2 ) {
		for ( int32_t i = 0; i < total; i++ )
			count += words [ i ] == '\n' ? 1 : 0;

		return count + 1;
	}

	while ( at < total ) {
		uint32_t code = 0;

		at += base::next_code ( words + at, code );

		bool gap = code == ' ' || code == '\t' || code == '\n';

		count += !gap && !inside ? 1 : 0;
		inside = !gap;
	}

	return count;
}

const char* const comp::letters_align_names [ letters_align_count ] = { "left", "center", "right", "justify_left", "justify_center", "justify_right", "justify_all" };

int32_t comp::letters_align_find ( const char* name ) {
	for ( int32_t i = 0; name && i < letters_align_count; i++ )
		if ( base::equal ( name, letters_align_names [ i ] ) )
			return i;

	return -1;
}

float comp::letters_line_room ( const letters_style& style, bool first ) {
	return base::most ( style.box_width - style.indent_left - style.indent_right - ( first ? style.indent_first : 0.0f ), 1.0f );
}

void comp::letters_wrap ( const media::font_face& face, const char* words, const letters_style& style, base::writer& out, base::list < bool >& ends ) {
	int32_t total = base::length ( words );
	int32_t line = 0;
	bool first = true;

	out.clear ( );
	ends.clear ( );

	for ( int32_t at = 0; at < total; ) {
		int32_t end = at;

		while ( end < total && words [ end ] != ' ' && words [ end ] != '\n' )
			end++;

		int32_t candidate = out.size ( ) - line;

		if ( candidate > 0 ) {
			base::writer trial;

			trial.add ( out.get ( ) + line, candidate ).add ( " " ).add ( words + at, end - at );

			if ( letters_line_width ( face, trial.get ( ), trial.size ( ), style ) > letters_line_room ( style, first ) ) {
				out.add ( "\n" );
				ends.push ( false );
				line = out.size ( );
				first = false;
			} else {
				out.add ( " " );
			}
		}

		out.add ( words + at, end - at );

		if ( end < total && words [ end ] == '\n' ) {
			out.add ( "\n" );
			ends.push ( true );
			line = out.size ( );
			first = true;
		}

		at = end + 1;

		while ( at < total && words [ at ] == ' ' )
			at++;
	}

	ends.push ( true );
}

void comp::letters_outline ( const char* given, const letters_style& style, draw::outline& out, base::list < int32_t >* ends, base::list < float >* weights ) {
	const media::font_face* face = letters_face ( style );
	base::list < media::font_point > points;
	base::writer wrapped;
	const char* words = given;
	float pen_y = 0.0f;
	int32_t begin = 0;
	int32_t letter = 0;
	int32_t word = -1;
	int32_t line = 0;
	bool inside = false;
	bool boxed = style.box_width > 0.0f;

	if ( !face || style.size <= 0.0f )
		return;

	base::list < bool > paragraph_ends;

	if ( boxed ) {
		letters_wrap ( *face, given, style, wrapped, paragraph_ends );
		words = wrapped.get ( );
	}

	int32_t total = base::length ( words );
	int32_t units = style.lively || ends ? letters_units ( words, style.unit ) : 0;
	float scale = style.size / static_cast < float > ( face->units );

	if ( boxed )
		pen_y = static_cast < float > ( face->ascent ) * scale;

	while ( begin <= total ) {
		int32_t end = begin;

		while ( end < total && words [ end ] != '\n' )
			end++;

		bool para_first = line == 0 || !boxed || ( line - 1 < paragraph_ends.count ( ) && paragraph_ends [ line - 1 ] );
		bool para_last = !boxed || line >= paragraph_ends.count ( ) || paragraph_ends [ line ];

		if ( para_first && line > 0 )
			pen_y += style.space_before;

		if ( boxed && style.box_height > 0.0f && pen_y > style.box_height )
			break;

		float wide = letters_line_width ( *face, words + begin, end - begin, style );
		float room = boxed ? letters_line_room ( style, para_first ) : 0.0f;
		float lead_x = style.indent_left + ( para_first ? style.indent_first : 0.0f );
		int32_t side = style.align <= 2 ? style.align : style.align == 6 ? 0 : style.align - 3;
		bool spread = boxed && style.align >= 3 && ( !para_last || style.align == 6 );
		int32_t gaps = 0;

		for ( int32_t k = begin; spread && k < end; k++ )
			gaps += words [ k ] == ' ' ? 1 : 0;

		float stretch = spread && gaps > 0 && room > wide ? ( room - wide ) / static_cast < float > ( gaps ) : 0.0f;
		float pen_x = lead_x + ( spread ? 0.0f : side == 1 ? ( room - wide ) * 0.5f : side == 2 ? room - wide : 0.0f );
		int32_t at = begin;
		int32_t previous = 0;

		if ( style.underline && wide > 0.0f )
			draw::outline_rect ( out, pen_x, pen_y + style.size * 0.1f, stretch > 0.0f ? room : wide, base::most ( style.size * 0.05f, 1.0f ), 0.0f );

		while ( at < end ) {
			uint32_t code = 0;

			at += base::next_code ( words + at, code );

			bool gap = code == ' ' || code == '\t';
			int32_t glyph = media::font_glyph ( *face, code );
			int32_t ring = 0;

			word += !gap && !inside ? 1 : 0;
			inside = !gap;
			pen_x += media::font_kern ( *face, previous, glyph ) * scale;
			previous = glyph;

			int32_t before = out.xs.count ( );
			float advance = media::font_advance ( *face, glyph ) * scale;
			int32_t unit_index = style.unit == 1 ? base::most ( word, 0 ) : style.unit == 2 ? line : letter;

			points.clear ( );

			if ( media::font_outline ( *face, glyph, points ) ) {
				for ( int32_t i = 0; i < points.count ( ); i++ ) {
					if ( !points [ i ].last )
						continue;

					draw::outline_font_ring ( points.data ( ) + ring, i + 1 - ring, scale, pen_x, pen_y, out );
					ring = i + 1;
				}
			}

			float weight = style.lively || ends ? letters_weight ( style, unit_index, units ) : 0.0f;

			if ( ends ) {
				ends->push ( out.ends.count ( ) );
				weights->push ( weight );
			}

			if ( style.lively && weight > 0.0f ) {
				float middle_x = pen_x + advance * 0.5f;
				float middle_y = pen_y - style.size * 0.35f;
				float size = 1.0f + ( style.grow / 100.0f - 1.0f ) * weight;
				float angle = style.turn * weight * base::pi / 180.0f;
				float turn_x = base::cosine ( angle ) * size;
				float turn_y = base::sine ( angle ) * size;

				for ( int32_t i = before; i < out.xs.count ( ); i++ ) {
					float dx = out.xs [ i ] - middle_x;
					float dy = out.ys [ i ] - middle_y;

					out.xs [ i ] = middle_x + dx * turn_x - dy * turn_y + style.shift_x * weight;
					out.ys [ i ] = middle_y + dx * turn_y + dy * turn_x + style.shift_y * weight;
				}
			}

			letter++;
			pen_x += advance + style.tracking * style.size / 1000.0f + ( code == ' ' ? stretch : 0.0f );
		}

		pen_y += style.size * style.leading / 100.0f + ( para_last ? style.space_after : 0.0f );
		begin = end + 1;
		line++;
		inside = false;
	}
}

float comp::letters_width ( const char* words, const letters_style& style ) {
	const media::font_face* face = letters_face ( style );
	float most = 0.0f;
	int32_t begin = 0;
	int32_t total = base::length ( words );

	if ( style.box_width > 0.0f )
		return style.box_width;

	while ( face && begin <= total ) {
		int32_t end = begin;

		while ( end < total && words [ end ] != '\n' )
			end++;

		most = base::most ( most, letters_line_width ( *face, words + begin, end - begin, style ) );
		begin = end + 1;
	}

	return most;
}