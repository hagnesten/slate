#include "media/fonts/glyphs/glyphs.h"
#include "base/math/math.h"

void media::glyph_line ( glyph_edges& into, float x0, float y0, float x1, float y1 ) {
	if ( y0 == y1 || into.width < 1 || into.height < 1 )
		return;

	float direction = 1.0f;

	if ( y0 > y1 ) {
		float swap_x = x0;
		float swap_y = y0;

		x0 = x1;
		y0 = y1;
		x1 = swap_x;
		y1 = swap_y;
		direction = -1.0f;
	}

	float slope = ( x1 - x0 ) / ( y1 - y0 );
	float x = x0;

	if ( y0 < 0.0f ) {
		x -= y0 * slope;
		y0 = 0.0f;
	}

	int32_t first = static_cast < int32_t > ( y0 );
	int32_t last = base::least ( into.height, static_cast < int32_t > ( base::ceil ( y1 ) ) );
	float limit = static_cast < float > ( into.width - 1 );

	for ( int32_t y = first; y < last; y++ ) {
		float dy = base::least ( static_cast < float > ( y + 1 ), y1 ) - base::most ( static_cast < float > ( y ), y0 );
		float next = x + slope * dy;
		float d = dy * direction;
		float low = base::clamp ( base::least ( x, next ), 0.0f, limit );
		float high = base::clamp ( base::most ( x, next ), 0.0f, limit );
		float low_floor = base::floor ( low );
		int32_t low_cell = static_cast < int32_t > ( low_floor );
		float high_ceil = base::ceil ( high );
		int32_t high_cell = static_cast < int32_t > ( high_ceil );
		float* row = into.sums.data ( ) + y * ( into.width + 2 );

		if ( high_cell <= low_cell + 1 ) {
			float middle = 0.5f * ( low + high ) - low_floor;

			row [ low_cell ] += d - d * middle;
			row [ low_cell + 1 ] += d * middle;
		} else {
			float scale = 1.0f / ( high - low );
			float start = low - low_floor;
			float a0 = 0.5f * scale * ( 1.0f - start ) * ( 1.0f - start );
			float end = high - high_ceil + 1.0f;
			float am = 0.5f * scale * end * end;

			row [ low_cell ] += d * a0;

			if ( high_cell == low_cell + 2 ) {
				row [ low_cell + 1 ] += d * ( 1.0f - a0 - am );
			} else {
				float a1 = scale * ( 1.5f - start );

				row [ low_cell + 1 ] += d * ( a1 - a0 );

				for ( int32_t cell = low_cell + 2; cell < high_cell - 1; cell++ )
					row [ cell ] += d * scale;

				float a2 = a1 + static_cast < float > ( high_cell - low_cell - 3 ) * scale;

				row [ high_cell - 1 ] += d * ( 1.0f - a2 - am );
			}

			row [ high_cell ] += d * am;
		}

		x = next;
	}
}

void media::glyph_curve ( glyph_edges& into, float x0, float y0, float cx, float cy, float x1, float y1 ) {
	float px = x0;
	float py = y0;

	for ( int32_t s = 1; s <= glyph_curve_steps; s++ ) {
		float t = static_cast < float > ( s ) / static_cast < float > ( glyph_curve_steps );
		float u = 1.0f - t;
		float x = u * u * x0 + 2.0f * u * t * cx + t * t * x1;
		float y = u * u * y0 + 2.0f * u * t * cy + t * t * y1;

		glyph_line ( into, px, py, x, y );
		px = x;
		py = y;
	}
}

void media::glyph_ring ( glyph_edges& into, const font_point* ring, int32_t count, float left, float top ) {
	font_point first = ring [ 0 ];
	int32_t offset = 1;
	int32_t steps = count - 1;

	if ( !ring [ 0 ].on && ring [ count - 1 ].on ) {
		first = ring [ count - 1 ];
		offset = 0;
	} else if ( !ring [ 0 ].on ) {
		first.x = ( ring [ 0 ].x + ring [ count - 1 ].x ) * 0.5f;
		first.y = ( ring [ 0 ].y + ring [ count - 1 ].y ) * 0.5f;
		offset = 0;
		steps = count;
	}

	float home_x = first.x - left;
	float home_y = first.y - top;
	float pen_x = home_x;
	float pen_y = home_y;
	float hold_x = 0.0f;
	float hold_y = 0.0f;
	bool waiting = false;

	for ( int32_t i = 0; i < steps; i++ ) {
		const font_point& here = ring [ offset + i ];
		float x = here.x - left;
		float y = here.y - top;

		if ( here.on ) {
			if ( waiting )
				glyph_curve ( into, pen_x, pen_y, hold_x, hold_y, x, y );
			else
				glyph_line ( into, pen_x, pen_y, x, y );

			pen_x = x;
			pen_y = y;
			waiting = false;

			continue;
		}

		if ( waiting ) {
			float middle_x = ( hold_x + x ) * 0.5f;
			float middle_y = ( hold_y + y ) * 0.5f;

			glyph_curve ( into, pen_x, pen_y, hold_x, hold_y, middle_x, middle_y );
			pen_x = middle_x;
			pen_y = middle_y;
		}

		hold_x = x;
		hold_y = y;
		waiting = true;
	}

	if ( waiting )
		glyph_curve ( into, pen_x, pen_y, hold_x, hold_y, home_x, home_y );
	else
		glyph_line ( into, pen_x, pen_y, home_x, home_y );
}

void media::glyph_render ( const font_face& face, const glyph_key& key, glyph_image& out ) {
	base::list < font_point > points;
	float scale = static_cast < float > ( key.size ) / 4.0f / static_cast < float > ( base::most ( face.units, 1 ) );

	out.key = key;
	out.width = 0;
	out.height = 0;
	out.cover.clear ( );
	out.advance = font_advance ( face, key.glyph ) * scale;

	if ( !font_outline ( face, key.glyph, points ) || points.empty ( ) )
		return;

	float shift = static_cast < float > ( key.phase ) / static_cast < float > ( glyph_phases );
	float min_x = 1.0e30f;
	float min_y = 1.0e30f;
	float max_x = -1.0e30f;
	float max_y = -1.0e30f;

	for ( font_point& point : points ) {
		point.x = point.x * scale + shift;
		point.y = -point.y * scale;
		min_x = base::least ( min_x, point.x );
		min_y = base::least ( min_y, point.y );
		max_x = base::most ( max_x, point.x );
		max_y = base::most ( max_y, point.y );
	}

	out.left = static_cast < int32_t > ( base::floor ( min_x ) ) - 1;
	out.top = static_cast < int32_t > ( base::floor ( min_y ) ) - 1;
	out.width = static_cast < int32_t > ( base::ceil ( max_x ) ) - out.left + 2;
	out.height = static_cast < int32_t > ( base::ceil ( max_y ) ) - out.top + 2;

	if ( out.width < 1 || out.height < 1 || out.width > 4096 || out.height > 4096 ) {
		out.width = 0;
		out.height = 0;

		return;
	}

	glyph_edges edges;

	edges.width = out.width;
	edges.height = out.height;
	edges.sums.resize ( ( out.width + 2 ) * out.height );

	for ( float& sum : edges.sums )
		sum = 0.0f;

	int32_t start = 0;

	for ( int32_t p = 0; p < points.count ( ); p++ ) {
		if ( !points [ p ].last )
			continue;

		int32_t count = p - start + 1;

		if ( count >= 2 )
			glyph_ring ( edges, points.data ( ) + start, count, static_cast < float > ( out.left ), static_cast < float > ( out.top ) );

		start = p + 1;
	}

	out.cover.resize ( out.width * out.height );

	for ( int32_t y = 0; y < out.height; y++ ) {
		float running = 0.0f;
		const float* row = edges.sums.data ( ) + y * ( out.width + 2 );

		for ( int32_t x = 0; x < out.width; x++ ) {
			running += row [ x ];
			out.cover [ y * out.width + x ] = static_cast < uint8_t > ( base::clamp ( base::absolute ( running ), 0.0f, 1.0f ) * 255.0f + 0.5f );
		}
	}
}

const media::glyph_image& media::glyph_get ( glyph_cache& cache, const font_face& face, const glyph_key& key ) {
	if ( !cache.started ) {
		for ( int32_t& head : cache.heads )
			head = -1;

		cache.started = true;
	}

	uint32_t mixed = static_cast < uint32_t > ( key.face ) * 2654435761u ^ static_cast < uint32_t > ( key.glyph ) * 2246822519u ^ static_cast < uint32_t > ( key.size ) * 3266489917u ^ static_cast < uint32_t > ( key.phase ) * 668265263u;
	int32_t bucket = static_cast < int32_t > ( ( mixed ^ ( mixed >> 15 ) ) % static_cast < uint32_t > ( glyph_buckets ) );

	for ( int32_t at = cache.heads [ bucket ]; at >= 0; at = cache.images [ at ].next ) {
		const glyph_key& held = cache.images [ at ].key;

		if ( held.face == key.face && held.glyph == key.glyph && held.size == key.size && held.phase == key.phase )
			return cache.images [ at ];
	}

	glyph_image& made = cache.images.emplace ( );

	glyph_render ( face, key, made );
	made.next = cache.heads [ bucket ];
	cache.heads [ bucket ] = cache.images.count ( ) - 1;

	return made;
}