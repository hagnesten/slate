#include "fx/union_shaders/union_shaders.h"
#include "fx/strokes/strokes.h"
#include "draw/working/working.h"
#include "base/math/math.h"

const char* const fx::union_fill_shade =
	"inbox = step(p8.x, pos.x) * step(p8.y, pos.y) * (1 - step(p8.x + p8.z, pos.x)) * (1 - step(p8.y + p8.w, pos.y));"
	"head = item((pos.y - p8.y) * inbox);"
	"first = head.x; n = head.y * inbox;"
	"a = pos.x; b = pos.x + 1;"
	"total = 0;"
	"repeat s from 0 to 15 {"
	"  sy = pos.y + (s + 0.5) / 16;"
	"  wa = 0; low = b;"
	"  repeat i from 0 to n - 1 {"
	"    e = item(first + i);"
	"    hit = step(e.y, sy) * (1 - step(e.w, sy)) + step(e.w, sy) * (1 - step(e.y, sy));"
	"    x = e.x + (sy - e.y) * (e.z - e.x) / (e.w - e.y);"
	"    way = step(e.y, e.w) * 2 - 1;"
	"    wa = wa + way * hit * step(x, a);"
	"    inner = hit * (1 - step(x, a)) * (1 - step(b, x));"
	"    low = min(low, mix(b, x, inner));"
	"  }"
	"  covered = (low - a) * step(0.5, abs(wa));"
	"  repeat i from 0 to n - 1 {"
	"    e = item(first + i);"
	"    hit = step(e.y, sy) * (1 - step(e.w, sy)) + step(e.w, sy) * (1 - step(e.y, sy));"
	"    x = e.x + (sy - e.y) * (e.z - e.x) / (e.w - e.y);"
	"    inner = hit * (1 - step(x, a)) * (1 - step(b, x));"
	"    w = wa; next = b; dup = 0;"
	"    repeat j from 0 to n - 1 {"
	"      f = item(first + j);"
	"      hj = step(f.y, sy) * (1 - step(f.w, sy)) + step(f.w, sy) * (1 - step(f.y, sy));"
	"      xj = f.x + (sy - f.y) * (f.z - f.x) / (f.w - f.y);"
	"      wj = step(f.y, f.w) * 2 - 1;"
	"      ij = hj * (1 - step(xj, a)) * (1 - step(b, xj));"
	"      w = w + wj * ij * step(xj, x);"
	"      next = min(next, mix(b, xj, ij * (1 - step(xj, x))));"
	"      dup = dup + ij * step(i + 0.5, j) * step(xj, x) * step(x, xj);"
	"    }"
	"    covered = covered + inner * (1 - step(0.5, dup)) * (next - x) * step(0.5, abs(w));"
	"  }"
	"  total = total + covered / 16;"
	"}"
	"cover = min(total, 1) * p9.w;"
	"under_kept = under * (1 - step(0.5, p10.x));"
	"out = vec(p9.x, p9.y, p9.z, 1) * cover + under_kept * (1 - cover);";

void fx::union_table ( const draw::outline& shape, int32_t width, int32_t height, float* extra, base::list < float >& table ) {
	base::list < int32_t > starts;
	float low_x = 1.0e30f;
	float low_y = 1.0e30f;
	float high_x = -1.0e30f;
	float high_y = -1.0e30f;
	int32_t begin = 0;

	for ( int32_t i = 0; i < 4; i++ )
		extra [ i ] = 0.0f;

	for ( int32_t i = 0; i < shape.xs.count ( ); i++ ) {
		low_x = base::least ( low_x, shape.xs [ i ] );
		low_y = base::least ( low_y, shape.ys [ i ] );
		high_x = base::most ( high_x, shape.xs [ i ] );
		high_y = base::most ( high_y, shape.ys [ i ] );
	}

	if ( shape.xs.empty ( ) || high_x <= 0.0f || high_y <= 0.0f || low_x >= static_cast < float > ( width ) || low_y >= static_cast < float > ( height ) )
		return;

	int32_t box_x = base::most ( static_cast < int32_t > ( base::floor ( low_x ) ), 0 );
	int32_t box_y = base::most ( static_cast < int32_t > ( base::floor ( low_y ) ), 0 );
	int32_t box_w = base::least ( static_cast < int32_t > ( base::ceil ( high_x ) ) + 1, width ) - box_x;
	int32_t box_h = base::least ( static_cast < int32_t > ( base::ceil ( high_y ) ) + 1, height ) - box_y;

	if ( box_w <= 0 || box_h <= 0 )
		return;

	starts.resize ( shape.xs.count ( ) );

	for ( int32_t end : shape.ends ) {
		for ( int32_t i = begin; i < end; i++ )
			starts [ i ] = i + 1 < end ? i + 1 : begin;

		begin = end;
	}

	extra [ 0 ] = static_cast < float > ( box_x );
	extra [ 1 ] = static_cast < float > ( box_y );
	extra [ 2 ] = static_cast < float > ( box_w );
	extra [ 3 ] = static_cast < float > ( box_h );
	table.resize ( box_h * 4 );

	for ( int32_t y = 0; y < box_h; y++ ) {
		float top = static_cast < float > ( box_y + y );
		int32_t count = 0;

		table [ y * 4 ] = static_cast < float > ( table.count ( ) / 4 );
		table [ y * 4 + 2 ] = 0.0f;
		table [ y * 4 + 3 ] = 0.0f;

		for ( int32_t i = 0; i < shape.xs.count ( ); i++ ) {
			float a = shape.ys [ i ];
			float b = shape.ys [ starts [ i ] ];

			if ( a == b || base::least ( a, b ) >= top + 1.0f || base::most ( a, b ) <= top )
				continue;

			table.push ( shape.xs [ i ] );
			table.push ( a );
			table.push ( shape.xs [ starts [ i ] ] );
			table.push ( b );
			count++;
		}

		table [ y * 4 + 1 ] = static_cast < float > ( count );
	}
}

void fx::union_tint ( const float* encoded_rgba, float opacity, float* extra ) {
	draw::working_color ( encoded_rgba, extra );
	extra [ 3 ] = base::clamp ( encoded_rgba [ 3 ] * opacity, 0.0f, 1.0f );
}

void fx::stroke_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	int32_t index = static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f );
	float width = values [ 2 ] [ 0 ];
	float alpha = values [ 5 ] [ 0 ] / 100.0f;
	const float ink [ 4 ] = { values [ 1 ] [ 0 ], values [ 1 ] [ 1 ], values [ 1 ] [ 2 ], 1.0f };
	draw::outline path;
	draw::outline trimmed;
	draw::outline edge;

	extra [ 8 ] = values [ 6 ] [ 0 ] > 0.5f ? 1.0f : 0.0f;
	union_tint ( ink, alpha, extra + 4 );

	if ( !when.fetch_mask || width <= 0.0f || alpha <= 0.0f || !when.fetch_mask ( when.from, index, when.time, path ) )
		return;

	draw::outline_trim ( path, values [ 3 ] [ 0 ], values [ 4 ] [ 0 ], 0.0f, trimmed );
	draw::outline_stroke ( trimmed, width, edge );
	union_table ( edge, picture.width, picture.height, extra, table );
}

void fx::audio_spectrum_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float sx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float sy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float ex = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float ey = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	int32_t bands = base::clamp ( static_cast < int32_t > ( values [ 2 ] [ 0 ] + 0.5f ), 2, 512 );
	float tallest = values [ 3 ] [ 0 ];
	float thickness = base::clamp ( values [ 5 ] [ 0 ] / 100.0f, 0.05f, 1.0f );
	const float ink [ 4 ] = { values [ 4 ] [ 0 ], values [ 4 ] [ 1 ], values [ 4 ] [ 2 ], 1.0f };
	float length = base::root ( ( ex - sx ) * ( ex - sx ) + ( ey - sy ) * ( ey - sy ) );
	base::list < float > levels;
	draw::outline bars;

	extra [ 8 ] = 0.0f;
	union_tint ( ink, 1.0f, extra + 4 );

	if ( length < 1.0f || !spectrum_levels ( when, bands, values [ 6 ] [ 0 ], levels ) )
		return;

	float dx = ( ex - sx ) / length;
	float dy = ( ey - sy ) / length;
	float nx = dy;
	float ny = -dx;
	float half = length / static_cast < float > ( bands ) * thickness * 0.5f;

	for ( int32_t b = 0; b < bands; b++ ) {
		float along = length * ( static_cast < float > ( b ) + 0.5f ) / static_cast < float > ( bands );
		float cx = sx + dx * along;
		float cy = sy + dy * along;
		float rise = base::most ( levels [ b ] * tallest, 1.0f );

		draw::outline_point ( bars, cx - dx * half, cy - dy * half );
		draw::outline_point ( bars, cx + dx * half, cy + dy * half );
		draw::outline_point ( bars, cx + dx * half + nx * rise, cy + dy * half + ny * rise );
		draw::outline_point ( bars, cx - dx * half + nx * rise, cy - dy * half + ny * rise );
		draw::outline_close ( bars );
	}

	union_table ( bars, picture.width, picture.height, extra, table );
}

void fx::union_shaders_add ( ) {
	shade_named ( "stroke", union_fill_shade );
	prepare_named ( "stroke", stroke_prepare );
	shade_named ( "audio_spectrum", union_fill_shade );
	prepare_named ( "audio_spectrum", audio_spectrum_prepare );
}