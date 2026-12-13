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

void comp::letters_ring ( const media::font_point* ring, int32_t count, float scale, float pen_x, float pen_y, draw::outline& out ) {
	media::font_point first = ring [ 0 ];
	int32_t offset = 1;
	int32_t steps = count - 1;
	float hold_x = 0.0f;
	float hold_y = 0.0f;
	bool waiting = false;

	if ( count < 2 )
		return;

	if ( !ring [ 0 ].on && ring [ count - 1 ].on ) {
		first = ring [ count - 1 ];
		offset = 0;
	} else if ( !ring [ 0 ].on ) {
		first.x = ( ring [ 0 ].x + ring [ count - 1 ].x ) * 0.5f;
		first.y = ( ring [ 0 ].y + ring [ count - 1 ].y ) * 0.5f;
		offset = 0;
		steps = count;
	}

	float home_x = pen_x + first.x * scale;
	float home_y = pen_y - first.y * scale;

	draw::outline_point ( out, home_x, home_y );

	for ( int32_t i = 0; i < steps; i++ ) {
		const media::font_point& here = ring [ offset + i ];
		float x = pen_x + here.x * scale;
		float y = pen_y - here.y * scale;

		if ( here.on ) {
			if ( waiting )
				draw::outline_quad ( out, hold_x, hold_y, x, y );
			else
				draw::outline_point ( out, x, y );

			waiting = false;

			continue;
		}

		if ( waiting )
			draw::outline_quad ( out, hold_x, hold_y, ( hold_x + x ) * 0.5f, ( hold_y + y ) * 0.5f );

		hold_x = x;
		hold_y = y;
		waiting = true;
	}

	if ( waiting )
		draw::outline_quad ( out, hold_x, hold_y, home_x, home_y );

	draw::outline_close ( out );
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

void comp::letters_outline ( const char* words, const letters_style& style, draw::outline& out ) {
	const media::font_face* face = letters_face ( style );
	base::list < media::font_point > points;
	float pen_y = 0.0f;
	int32_t begin = 0;
	int32_t total = base::length ( words );
	int32_t letters = style.lively ? letters_count ( words ) : 0;
	int32_t letter = 0;

	if ( !face || style.size <= 0.0f )
		return;

	float scale = style.size / static_cast < float > ( face->units );

	while ( begin <= total ) {
		int32_t end = begin;

		while ( end < total && words [ end ] != '\n' )
			end++;

		float wide = letters_line_width ( *face, words + begin, end - begin, style );
		float pen_x = style.align == 1 ? -wide * 0.5f : style.align == 2 ? -wide : 0.0f;
		int32_t at = begin;
		int32_t previous = 0;

		if ( style.underline && wide > 0.0f )
			draw::outline_rect ( out, pen_x, pen_y + style.size * 0.1f, wide, base::most ( style.size * 0.05f, 1.0f ), 0.0f );

		while ( at < end ) {
			uint32_t code = 0;

			at += base::next_code ( words + at, code );

			int32_t glyph = media::font_glyph ( *face, code );
			int32_t ring = 0;

			pen_x += media::font_kern ( *face, previous, glyph ) * scale;
			previous = glyph;
			int32_t before = out.xs.count ( );
			float advance = media::font_advance ( *face, glyph ) * scale;

			points.clear ( );

			if ( media::font_outline ( *face, glyph, points ) ) {
				for ( int32_t i = 0; i < points.count ( ); i++ ) {
					if ( !points [ i ].last )
						continue;

					letters_ring ( points.data ( ) + ring, i + 1 - ring, scale, pen_x, pen_y, out );
					ring = i + 1;
				}
			}

			float weight = style.lively ? letters_weight ( style, letter, letters ) : 0.0f;

			if ( weight > 0.0f ) {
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
			pen_x += advance + style.tracking * style.size / 1000.0f;
		}

		pen_y += style.size * style.leading / 100.0f;
		begin = end + 1;
	}
}

float comp::letters_width ( const char* words, const letters_style& style ) {
	const media::font_face* face = letters_face ( style );
	float most = 0.0f;
	int32_t begin = 0;
	int32_t total = base::length ( words );

	while ( face && begin <= total ) {
		int32_t end = begin;

		while ( end < total && words [ end ] != '\n' )
			end++;

		most = base::most ( most, letters_line_width ( *face, words + begin, end - begin, style ) );
		begin = end + 1;
	}

	return most;
}