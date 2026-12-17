#include "fx/scribbles/scribbles.h"
#include "fx/union_shaders/union_shaders.h"

const char* const fx::drawn_shade =
	"inbox = step(p8.x, pos.x) * step(p8.y, pos.y) * (1 - step(p8.x + p8.z, pos.x)) * (1 - step(p8.y + p8.w, pos.y));"
	"k = ((pos.y - p8.y) * p8.z + (pos.x - p8.x)) * inbox; slot = floor(k / 4); lane = k - slot * 4;"
	"pick = vec(1 - step(0.5, lane), step(0.5, lane) * (1 - step(1.5, lane)), step(1.5, lane) * (1 - step(2.5, lane)), step(2.5, lane));"
	"cover = dot(item(slot), pick) * inbox * p9.w;"
	"kept = under * (1 - step(0.5, p10.x));"
	"out = vec(p9.x, p9.y, p9.z, 1) * cover + kept * (1 - cover);";
#include "fx/mask_warps/mask_warps.h"
#include "fx/tools/tools.h"
#include "fx/blend_picks/blend_picks.h"
#include "base/math/math.h"

void fx::drawn_fill ( draw::canvas& picture, const draw::outline& shape, const float* color, float opacity, bool alone, uint32_t seed ) {
	draw::cover covered;
	const float ink [ 4 ] = { color [ 0 ], color [ 1 ], color [ 2 ], 1.0f };

	if ( alone )
		for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
			picture.rgba [ i ] = 0.0f;

	if ( shape.xs.empty ( ) || opacity <= 0.0f )
		return;

	draw::outline_cover_union ( shape, picture.width, picture.height, covered );
	draw::canvas_cover ( picture, covered, ink, opacity, draw::blend_mode::NORMAL, seed );
}

void fx::drawn_prepare ( const draw::canvas& picture, const draw::outline& shape, const float* color, float opacity, bool alone, float* extra, base::list < float >& table ) {
	const float ink [ 4 ] = { color [ 0 ], color [ 1 ], color [ 2 ], 1.0f };
	draw::cover covered;

	union_tint ( ink, base::clamp ( opacity, 0.0f, 1.0f ), extra + 4 );
	extra [ 0 ] = 0.0f;
	extra [ 1 ] = 0.0f;
	extra [ 2 ] = 0.0f;
	extra [ 3 ] = 0.0f;
	extra [ 8 ] = alone ? 1.0f : 0.0f;
	table.clear ( );

	if ( shape.xs.empty ( ) || opacity <= 0.0f )
		return;

	draw::outline_cover_union ( shape, picture.width, picture.height, covered );

	if ( covered.width <= 0 || covered.height <= 0 )
		return;

	extra [ 0 ] = static_cast < float > ( covered.x );
	extra [ 1 ] = static_cast < float > ( covered.y );
	extra [ 2 ] = static_cast < float > ( covered.width );
	extra [ 3 ] = static_cast < float > ( covered.height );
	table.resize ( ( covered.alpha.count ( ) + 3 ) / 4 * 4 );

	for ( int32_t i = 0; i < table.count ( ); i++ )
		table [ i ] = i < covered.alpha.count ( ) ? covered.alpha [ i ] : 0.0f;
}

void fx::scribble_path ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::outline& out ) {
	draw::outline mask;
	draw::outline path;
	base::list < float > zig;
	int32_t type = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ) ), 0, 3 );
	float spacing = base::most ( values [ 5 ] [ 0 ], 1.0f );
	float wiggle = values [ 6 ] [ 0 ];
	uint32_t seed = static_cast < uint32_t > ( base::clamp ( values [ 0 ] [ 0 ], 0.0f, 1000.0f ) ) * 7919u + 331u;

	draw::outline_clear ( out );

	if ( !when.fetch_mask || !when.fetch_mask ( when.from, static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), when.time, mask ) )
		return;

	int32_t end = mask.ends.empty ( ) ? mask.xs.count ( ) : mask.ends [ 0 ];

	if ( end < 3 )
		return;

	if ( type == 0 ) {
		float turn = values [ 3 ] [ 0 ] * base::pi / 180.0f;

		turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

		float c = base::cosine ( turn );
		float s = base::sine ( turn );
		base::list < float > xs;
		base::list < float > ys;
		float low = 1.0e30f;
		float high = -1.0e30f;

		for ( int32_t i = 0; i < end; i++ ) {
			xs.push ( mask.xs [ i ] * c + mask.ys [ i ] * s );
			ys.push ( -mask.xs [ i ] * s + mask.ys [ i ] * c );
			low = base::least ( low, ys.back ( ) );
			high = base::most ( high, ys.back ( ) );
		}

		int32_t lines = base::clamp ( static_cast < int32_t > ( ( high - low ) / spacing ), 0, 4000 );

		for ( int32_t k = 0; k < lines; k++ ) {
			float y = low + spacing * ( static_cast < float > ( k ) + 0.5f );
			base::list < float > hits;

			for ( int32_t i = 0; i < end; i++ ) {
				int32_t next = ( i + 1 ) % end;
				float y0 = ys [ i ];
				float y1 = ys [ next ];

				if ( ( y0 > y ) == ( y1 > y ) )
					continue;

				float x = xs [ i ] + ( y - y0 ) * ( xs [ next ] - xs [ i ] ) / ( y1 - y0 );
				int32_t at = hits.count ( );

				hits.push ( x );

				while ( at > 0 && hits [ at - 1 ] > hits [ at ] ) {
					float kept = hits [ at - 1 ];

					hits [ at - 1 ] = hits [ at ];
					hits [ at ] = kept;
					at--;
				}
			}

			for ( int32_t h = 0; h + 1 < hits.count ( ); h += 2 ) {
				int32_t pair = k % 2 == 0 ? h : hits.count ( ) - 2 - h;
				float a = k % 2 == 0 ? hits [ pair ] : hits [ pair + 1 ];
				float b = k % 2 == 0 ? hits [ pair + 1 ] : hits [ pair ];

				zig.push ( a );
				zig.push ( y );
				zig.push ( b );
				zig.push ( y );
			}
		}

		for ( int32_t i = 0; i + 1 < zig.count ( ); i += 2 ) {
			float x = zig [ i ] + ( noise_at ( static_cast < uint32_t > ( i ), 1u, seed ) * 2.0f - 1.0f ) * wiggle;
			float y = zig [ i + 1 ] + ( noise_at ( static_cast < uint32_t > ( i ), 2u, seed ) * 2.0f - 1.0f ) * wiggle;

			draw::outline_point ( path, x * c - y * s, x * s + y * c );
		}
	} else {
		base::list < float > points;
		float area = 0.0f;
		float length = 0.0f;
		float band = spacing * 4.0f;

		for ( int32_t i = 0; i < end; i++ ) {
			int32_t next = ( i + 1 ) % end;

			area += mask.xs [ i ] * mask.ys [ next ] - mask.xs [ next ] * mask.ys [ i ];
			length += base::root ( ( mask.xs [ next ] - mask.xs [ i ] ) * ( mask.xs [ next ] - mask.xs [ i ] ) + ( mask.ys [ next ] - mask.ys [ i ] ) * ( mask.ys [ next ] - mask.ys [ i ] ) );
		}

		int32_t count = base::clamp ( static_cast < int32_t > ( length / ( spacing * 0.5f ) ), 4, 8000 );
		float inward = area > 0.0f ? 1.0f : -1.0f;

		outline_resample ( mask, count, points );

		for ( int32_t k = 0; k <= count; k++ ) {
			int32_t at = k % count;
			int32_t ahead = ( at + 1 ) % count;
			int32_t behind = ( at + count - 1 ) % count;
			float tx = points [ ahead * 2 ] - points [ behind * 2 ];
			float ty = points [ ahead * 2 + 1 ] - points [ behind * 2 + 1 ];
			float size = base::most ( base::root ( tx * tx + ty * ty ), 0.000001f );
			float nx = -ty / size * inward;
			float ny = tx / size * inward;
			float side = k % 2 == 0 ? 1.0f : 0.0f;
			float push = type == 1 ? ( side - 0.5f ) * band : type == 2 ? side * band : -side * band;
			float jitter_x = ( noise_at ( static_cast < uint32_t > ( k ), 1u, seed ) * 2.0f - 1.0f ) * wiggle;
			float jitter_y = ( noise_at ( static_cast < uint32_t > ( k ), 2u, seed ) * 2.0f - 1.0f ) * wiggle;

			draw::outline_point ( path, points [ at * 2 ] + nx * push + jitter_x, points [ at * 2 + 1 ] + ny * push + jitter_y );
		}
	}

	if ( path.xs.count ( ) < 2 )
		return;

	draw::outline_end ( path, true );

	draw::outline trimmed;

	draw::outline_trim ( path, 0.0f, values [ 7 ] [ 0 ], 0.0f, trimmed );
	draw::outline_stroke ( trimmed, base::most ( values [ 4 ] [ 0 ], 0.1f ), out );
}

void fx::scribble ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::outline shape;

	scribble_path ( picture, values, when, shape );
	drawn_fill ( picture, shape, values [ 2 ], 1.0f, false, when.seed );
}

void fx::scribble_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	draw::outline shape;

	scribble_path ( picture, values, when, shape );
	drawn_prepare ( picture, shape, values [ 2 ], 1.0f, false, extra, table );
}

void fx::contour_rings ( const draw::canvas& picture, float level, draw::outline& out ) {
	int32_t wide = ( picture.width + contour_step - 1 ) / contour_step + 2;
	int32_t tall = ( picture.height + contour_step - 1 ) / contour_step + 2;
	int32_t across = wide + 1;
	int32_t flats = across * ( tall + 1 );
	const int32_t pairs [ 16 ] [ 4 ] = { { -1, -1, -1, -1 }, { 3, 2, -1, -1 }, { 2, 1, -1, -1 }, { 3, 1, -1, -1 }, { 0, 1, -1, -1 }, { 0, 1, 3, 2 }, { 0, 2, -1, -1 }, { 0, 3, -1, -1 }, { 0, 3, -1, -1 }, { 0, 2, -1, -1 }, { 0, 3, 2, 1 }, { 0, 1, -1, -1 }, { 3, 1, -1, -1 }, { 2, 1, -1, -1 }, { 3, 2, -1, -1 }, { -1, -1, -1, -1 } };
	base::list < float > grid;
	base::list < float > spots;
	base::list < int32_t > links;
	base::list < bool > seen;

	grid.resize ( wide * tall );
	spots.resize ( flats * 4 );
	links.resize ( flats * 4 );
	seen.resize ( flats * 2 );

	for ( int32_t j = 0; j < tall; j++ ) {
		for ( int32_t i = 0; i < wide; i++ ) {
			bool edge = i == 0 || j == 0 || i == wide - 1 || j == tall - 1;
			int32_t px = base::clamp ( ( i - 1 ) * contour_step, 0, picture.width - 1 );
			int32_t py = base::clamp ( ( j - 1 ) * contour_step, 0, picture.height - 1 );

			grid [ j * wide + i ] = edge ? 0.0f : picture.rgba [ ( py * picture.width + px ) * 4 + 3 ];
		}
	}

	for ( int32_t i = 0; i < flats * 4; i++ )
		links [ i ] = -1;

	for ( int32_t i = 0; i < flats * 2; i++ )
		seen [ i ] = false;

	for ( int32_t j = 0; j + 1 < tall; j++ ) {
		for ( int32_t i = 0; i + 1 < wide; i++ ) {
			float a = grid [ j * wide + i ];
			float b = grid [ j * wide + i + 1 ];
			float c = grid [ ( j + 1 ) * wide + i + 1 ];
			float d = grid [ ( j + 1 ) * wide + i ];
			int32_t shape = ( a > level ? 8 : 0 ) | ( b > level ? 4 : 0 ) | ( c > level ? 2 : 0 ) | ( d > level ? 1 : 0 );
			int32_t ids [ 4 ] = { j * across + i, flats + j * across + i + 1, ( j + 1 ) * across + i, flats + j * across + i };
			float x0 = static_cast < float > ( ( i - 1 ) * contour_step ) + 0.5f;
			float y0 = static_cast < float > ( ( j - 1 ) * contour_step ) + 0.5f;
			float step = static_cast < float > ( contour_step );
			float ends [ 4 ] [ 2 ] = {
				{ x0 + step * ( level - a ) / ( b - a == 0.0f ? 1.0f : b - a ), y0 },
				{ x0 + step, y0 + step * ( level - b ) / ( c - b == 0.0f ? 1.0f : c - b ) },
				{ x0 + step * ( level - d ) / ( c - d == 0.0f ? 1.0f : c - d ), y0 + step },
				{ x0, y0 + step * ( level - a ) / ( d - a == 0.0f ? 1.0f : d - a ) }
			};

			for ( int32_t k = 0; k < 4 && pairs [ shape ] [ k ] >= 0; k += 2 ) {
				int32_t first = ids [ pairs [ shape ] [ k ] ];
				int32_t second = ids [ pairs [ shape ] [ k + 1 ] ];

				spots [ first * 2 ] = ends [ pairs [ shape ] [ k ] ] [ 0 ];
				spots [ first * 2 + 1 ] = ends [ pairs [ shape ] [ k ] ] [ 1 ];
				spots [ second * 2 ] = ends [ pairs [ shape ] [ k + 1 ] ] [ 0 ];
				spots [ second * 2 + 1 ] = ends [ pairs [ shape ] [ k + 1 ] ] [ 1 ];
				links [ first * 2 + ( links [ first * 2 ] < 0 ? 0 : 1 ) ] = second;
				links [ second * 2 + ( links [ second * 2 ] < 0 ? 0 : 1 ) ] = first;
			}
		}
	}

	for ( int32_t start = 0; start < flats * 2; start++ ) {
		if ( seen [ start ] || links [ start * 2 ] < 0 )
			continue;

		int32_t previous = -1;
		int32_t now = start;
		int32_t added = 0;

		while ( now >= 0 && !seen [ now ] && added < 200000 ) {
			seen [ now ] = true;
			draw::outline_point ( out, spots [ now * 2 ], spots [ now * 2 + 1 ] );
			added++;

			int32_t next = links [ now * 2 ] != previous ? links [ now * 2 ] : links [ now * 2 + 1 ];

			previous = now;
			now = next;
		}

		if ( added >= 3 )
			draw::outline_close ( out );
		else if ( added > 0 ) {
			out.xs.resize ( out.xs.count ( ) - added );
			out.ys.resize ( out.ys.count ( ) - added );
		}
	}
}

void fx::vegas_path ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::outline& out ) {
	draw::outline rings;
	int32_t segments = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ) ), 1, 1000 );
	float share = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float turn = values [ 4 ] [ 0 ] / 360.0f;
	int32_t begin = 0;
	int32_t budget = 4000;

	draw::outline_clear ( out );

	if ( values [ 0 ] [ 0 ] >= 0.5f )
		contour_rings ( picture, base::clamp ( values [ 7 ] [ 0 ] / 100.0f, 0.001f, 0.999f ), rings );
	else if ( !when.fetch_mask || !when.fetch_mask ( when.from, static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), when.time, rings ) )
		return;

	if ( share <= 0.0f )
		return;

	for ( int32_t r = 0; r < rings.ends.count ( ); r++ ) {
		draw::outline ring;
		draw::outline dashed;
		draw::outline stroked;
		int32_t end = rings.ends [ r ];
		float length = 0.0f;

		for ( int32_t i = begin; i < end; i++ )
			draw::outline_point ( ring, rings.xs [ i ], rings.ys [ i ] );

		draw::outline_end ( ring, r < rings.open.count ( ) && rings.open [ r ] );

		for ( int32_t i = begin; i < end; i++ ) {
			int32_t next = i + 1 < end ? i + 1 : begin;

			length += base::root ( ( rings.xs [ next ] - rings.xs [ i ] ) * ( rings.xs [ next ] - rings.xs [ i ] ) + ( rings.ys [ next ] - rings.ys [ i ] ) * ( rings.ys [ next ] - rings.ys [ i ] ) );
		}

		begin = end;

		int32_t pieces = base::clamp ( base::least ( segments, static_cast < int32_t > ( length * 0.5f ) ), 1, 1000 );

		if ( length < 8.0f || budget < pieces )
			continue;

		budget -= pieces;

		float cycle = length / static_cast < float > ( pieces );
		float pattern [ 2 ] = { base::most ( cycle * share, 0.01f ), base::most ( cycle * ( 1.0f - share ), 0.0f ) };

		if ( share >= 1.0f )
			draw::outline_join ( dashed, ring );
		else
			draw::outline_dash ( ring, pattern, 2, ( turn - base::floor ( turn ) ) * cycle, dashed );

		draw::outline_stroke ( dashed, base::most ( values [ 5 ] [ 0 ], 0.1f ), stroked );
		draw::outline_join ( out, stroked );
	}
}

void fx::vegas ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::outline shape;

	vegas_path ( picture, values, when, shape );
	drawn_fill ( picture, shape, values [ 6 ], 1.0f, false, when.seed );
}

void fx::vegas_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	draw::outline shape;

	vegas_path ( picture, values, when, shape );
	drawn_prepare ( picture, shape, values [ 6 ], 1.0f, false, extra, table );
}

void fx::waveform_path ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::outline& out ) {
	base::list < float > heard;
	float sx = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float sy = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float ex = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f;
	float ey = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f;
	float length = base::root ( ( ex - sx ) * ( ex - sx ) + ( ey - sy ) * ( ey - sy ) );
	int32_t count = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ) ), 2, 2000 );
	float tall = values [ 3 ] [ 0 ];
	double span = base::most ( values [ 4 ] [ 0 ], 1.0f ) / 1000.0;
	float thick = base::most ( values [ 5 ] [ 0 ], 0.1f );
	int32_t style = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 7 ] [ 0 ] + 0.5f ) ), 0, 2 );
	draw::outline line;

	draw::outline_clear ( out );

	if ( length < 1.0f )
		return;

	bool heard_any = when.fetch_sound && when.fetch_sound ( when.from, when.time - span * 0.5, when.time + span * 0.5, heard ) && !heard.empty ( );
	float dx = ( ex - sx ) / length;
	float dy = ( ey - sy ) / length;
	float nx = dy;
	float ny = -dx;

	for ( int32_t k = 0; k < count; k++ ) {
		int32_t first = heard_any ? k * heard.count ( ) / count : 0;
		int32_t last = heard_any ? base::most ( ( k + 1 ) * heard.count ( ) / count, first + 1 ) : 0;
		float peak = 0.0f;
		float middle = heard_any ? heard [ base::clamp ( ( first + last ) / 2, 0, heard.count ( ) - 1 ) ] : 0.0f;

		for ( int32_t i = first; heard_any && i < last && i < heard.count ( ); i++ )
			peak = base::most ( peak, base::absolute ( heard [ i ] ) );

		float along = length * static_cast < float > ( k ) / static_cast < float > ( count - 1 );
		float cx = sx + dx * along;
		float cy = sy + dy * along;

		if ( style == 0 ) {
			float rise = base::most ( peak * tall, 0.5f );
			float half = thick * 0.5f;

			draw::outline_point ( out, cx - dx * half - nx * rise, cy - dy * half - ny * rise );
			draw::outline_point ( out, cx + dx * half - nx * rise, cy + dy * half - ny * rise );
			draw::outline_point ( out, cx + dx * half + nx * rise, cy + dy * half + ny * rise );
			draw::outline_point ( out, cx - dx * half + nx * rise, cy - dy * half + ny * rise );
			draw::outline_close ( out );
		} else if ( style == 1 ) {
			draw::outline_point ( line, cx + nx * middle * tall, cy + ny * middle * tall );
		} else {
			draw::outline_ellipse ( out, cx + nx * middle * tall, cy + ny * middle * tall, thick * 0.5f, thick * 0.5f );
		}
	}

	if ( style == 1 ) {
		draw::outline_end ( line, true );
		draw::outline_stroke ( line, thick, out );
	}
}

void fx::audio_waveform ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::outline shape;

	waveform_path ( picture, values, when, shape );
	drawn_fill ( picture, shape, values [ 6 ], 1.0f, false, when.seed );
}

void fx::audio_waveform_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	draw::outline shape;

	waveform_path ( picture, values, when, shape );
	drawn_prepare ( picture, shape, values [ 6 ], 1.0f, false, extra, table );
}

void fx::brush_dabs ( const draw::canvas& picture, int32_t setting, float spacing, float length, const context& when, base::list < float >& table ) {
	float step = base::most ( spacing, 0.001f );
	double start = length > 0.0f ? base::most ( when.time - static_cast < double > ( length ), 0.0 ) : 0.0;

	table.clear ( );

	if ( !when.fetch_setting )
		return;

	for ( int32_t k = 0; k < write_on_dabs; k++ ) {
		double at = when.time - static_cast < double > ( step ) * static_cast < double > ( k );
		float spot [ 4 ] = { };

		if ( at < start - 0.000001 )
			break;

		if ( !when.fetch_setting ( when.from, setting, at, spot ) )
			break;

		table.push ( static_cast < float > ( picture.width ) * spot [ 0 ] / 100.0f );
		table.push ( static_cast < float > ( picture.height ) * spot [ 1 ] / 100.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
	}
}

float fx::write_on_cover ( const base::list < float >& table, int32_t count, float radius, float hardness, float opacity, float px, float py ) {
	float made = 0.0f;
	float soft = radius * ( 1.0f - hardness ) + 0.5f;

	for ( int32_t k = 0; k < count; k++ ) {
		float dx = px - table [ k * 4 ];
		float dy = py - table [ k * 4 + 1 ];
		float a = base::clamp ( ( radius - base::root ( dx * dx + dy * dy ) ) / soft, 0.0f, 1.0f ) * opacity;

		made = made + a * ( 1.0f - made );
	}

	return made;
}

void fx::write_on ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float shade [ 3 ];
	float radius = base::most ( values [ 2 ] [ 0 ] * 0.5f, 0.5f );
	float hardness = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float opacity = base::clamp ( values [ 4 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	int32_t style = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 7 ] [ 0 ] + 0.5f ) ), 0, 2 );

	brush_dabs ( picture, 0, values [ 6 ] [ 0 ], values [ 5 ] [ 0 ], when, table );

	if ( table.empty ( ) ) {
		table.push ( static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f );
		table.push ( static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
	}

	plain_color ( values [ 1 ], shade );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float m = write_on_cover ( table, table.count ( ) / 4, radius, hardness, opacity, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f );

			if ( style == 2 ) {
				for ( int32_t c = 0; c < 4; c++ )
					pixel [ c ] *= m;

				continue;
			}

			float keep = style == 1 ? 0.0f : 1.0f - m;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = shade [ c ] * m + pixel [ c ] * keep;

			pixel [ 3 ] = m + pixel [ 3 ] * keep;
		}
	}
}

void fx::write_on_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	brush_dabs ( picture, 0, values [ 6 ] [ 0 ], values [ 5 ] [ 0 ], when, table );

	if ( table.empty ( ) ) {
		table.push ( static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f );
		table.push ( static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
	}

	plain_color ( values [ 1 ], extra );
	extra [ 3 ] = static_cast < float > ( table.count ( ) / 4 );
}

void fx::glue_field ( const base::list < float >& table, int32_t count, float radius, float px, float py, float* out ) {
	float height = 0.0f;
	float gx = 0.0f;
	float gy = 0.0f;
	float inverse = 1.0f / ( radius * radius );

	for ( int32_t k = 0; k < count; k++ ) {
		float dx = px - table [ k * 4 ];
		float dy = py - table [ k * 4 + 1 ];
		float f = base::most ( 1.0f - ( dx * dx + dy * dy ) * inverse, 0.0f );

		height += f * f;
		gx += -4.0f * f * dx * inverse;
		gy += -4.0f * f * dy * inverse;
	}

	out [ 0 ] = height;
	out [ 1 ] = gx;
	out [ 2 ] = gy;
}

void fx::glue_light ( const float values [ param_room ] [ 4 ], float* light ) {
	float turn = values [ 6 ] [ 0 ] * base::pi / 180.0f;

	turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

	float lx = base::cosine ( turn ) * 0.70710678f;
	float ly = base::sine ( turn ) * 0.70710678f;
	float hz = 0.70710678f + 1.0f;
	float size = base::root ( lx * lx + ly * ly + hz * hz );

	light [ 0 ] = lx / size;
	light [ 1 ] = ly / size;
	light [ 2 ] = hz / size;
}

void fx::glue_gun ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas source;
	float light [ 3 ];
	float tint [ 3 ];
	float radius = base::most ( values [ 1 ] [ 0 ] * 0.5f, 0.5f );
	float spacing = 1.0f / ( static_cast < float > ( base::most ( when.rate, 1.0 ) ) * 4.0f * base::most ( values [ 2 ] [ 0 ] / 100.0f, 0.05f ) );
	float shine = values [ 4 ] [ 0 ] / 100.0f;
	float bend = values [ 5 ] [ 0 ] / 100.0f * radius * 0.25f;

	brush_dabs ( picture, 0, spacing, base::most ( values [ 3 ] [ 0 ], 0.001f ), when, table );

	if ( table.empty ( ) ) {
		table.push ( static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f );
		table.push ( static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
	}

	glue_light ( values, light );
	plain_color ( values [ 7 ], tint );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float field [ 3 ];
			float seen [ 4 ];

			glue_field ( table, table.count ( ) / 4, radius, px, py, field );

			float part = base::clamp ( ( field [ 0 ] - 0.3f ) / 0.3f, 0.0f, 1.0f );
			float m = part * part * ( 3.0f - 2.0f * part );
			float nx = -field [ 1 ] * radius * 0.6f;
			float ny = -field [ 2 ] * radius * 0.6f;
			float inverse = 1.0f / base::root ( nx * nx + ny * ny + 1.0f );
			float spec = base::power ( base::most ( ( nx * light [ 0 ] + ny * light [ 1 ] + light [ 2 ] ) * inverse, 0.0f ), 40.0f ) * shine;

			draw::canvas_sample ( source, px + field [ 1 ] * bend * radius, py + field [ 2 ] * bend * radius, seen );

			float alpha = base::most ( seen [ 3 ], 0.35f );

			for ( int32_t c = 0; c < 3; c++ ) {
				float glue = base::clamp ( seen [ c ] * tint [ c ] + spec * alpha, 0.0f, alpha );

				pixel [ c ] = glue * m + pixel [ c ] * ( 1.0f - m );
			}

			pixel [ 3 ] = alpha * m + pixel [ 3 ] * ( 1.0f - m );
		}
	}
}

void fx::glue_gun_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float spacing = 1.0f / ( static_cast < float > ( base::most ( when.rate, 1.0 ) ) * 4.0f * base::most ( values [ 2 ] [ 0 ] / 100.0f, 0.05f ) );

	brush_dabs ( picture, 0, spacing, base::most ( values [ 3 ] [ 0 ], 0.001f ), when, table );

	if ( table.empty ( ) ) {
		table.push ( static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f );
		table.push ( static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
	}

	glue_light ( values, extra );
	extra [ 3 ] = static_cast < float > ( table.count ( ) / 4 );
	plain_color ( values [ 7 ], extra + 4 );
}

void fx::scribbles_add ( ) {
	kind& scrawl = catalog_add ( "scribble", "Scribble", "Generate", "Fills a mask with a zigzag pen stroke, or scribbles along its edge, and can write the stroke on over time.", scribble );

	with_number ( scrawl, "mask", 1.0f, 1.0f, 100.0f, "Mask to scribble in, counting from 1" );
	with_number ( scrawl, "fill_type", 0.0f, 0.0f, 3.0f, "0 inside, 1 centered on the edge, 2 inside the edge, 3 outside the edge" );
	with_color ( scrawl, "color", 0xE6C34A, "Stroke color" );
	with_number ( scrawl, "angle", 45.0f, -3600.0f, 3600.0f, "Direction of the zigzag lines, in degrees" );
	with_number ( scrawl, "stroke_width", 4.0f, 0.1f, 500.0f, "Width of the stroke in pixels" );
	with_number ( scrawl, "spacing", 10.0f, 1.0f, 1000.0f, "Distance between zigzag lines in pixels" );
	with_number ( scrawl, "wiggle", 2.0f, 0.0f, 500.0f, "How far each turn of the stroke strays, in pixels" );
	with_number ( scrawl, "end", 100.0f, 0.0f, 100.0f, "How much of the stroke is drawn, in percent; key it to write the scribble on" );
	with_shade ( scrawl, drawn_shade );
	prepare_named ( "scribble", scribble_prepare );

	kind& lights = catalog_add ( "vegas", "Vegas", "Generate", "Runs dashes of light around a mask or around the edges of the picture, like marquee bulbs chasing each other.", vegas );

	with_number ( lights, "source", 0.0f, 0.0f, 1.0f, "0 follows a mask, 1 follows the edges of the layer's alpha" );
	with_number ( lights, "mask", 1.0f, 1.0f, 100.0f, "Mask to follow, counting from 1" );
	with_number ( lights, "segments", 24.0f, 1.0f, 1000.0f, "Number of dashes around each path" );
	with_number ( lights, "length", 50.0f, 0.0f, 100.0f, "How much of each dash's share of the path it covers, in percent" );
	with_number ( lights, "rotation", 0.0f, -36000.0f, 36000.0f, "Moves the dashes along the path; a full turn of 360 moves them by one dash" );
	with_number ( lights, "width", 4.0f, 0.1f, 500.0f, "Width of the dashes in pixels" );
	with_color ( lights, "color", 0xFFFFFF, "Dash color" );
	with_number ( lights, "threshold", 50.0f, 0.0f, 100.0f, "Alpha level the edges are traced at, in percent" );
	with_shade ( lights, drawn_shade );
	prepare_named ( "vegas", vegas_prepare );

	kind& wave = catalog_add ( "audio_waveform", "Audio waveform", "Generate", "Draws the composition's sound around the playhead as a waveform along a line: bars, a line or dots.", audio_waveform );

	with_point ( wave, "start", 10.0f, 50.0f, "Where the waveform starts, in percent of width and height" );
	with_point ( wave, "end", 90.0f, 50.0f, "Where it ends, in percent of width and height" );
	with_number ( wave, "displayed_samples", 120.0f, 2.0f, 2000.0f, "Number of points or bars drawn" );
	with_number ( wave, "maximum_height", 200.0f, 1.0f, 4000.0f, "Height of a full-scale sample in pixels" );
	with_number ( wave, "audio_duration", 200.0f, 1.0f, 30000.0f, "Length of sound shown, in milliseconds around the playhead" );
	with_number ( wave, "thickness", 3.0f, 0.1f, 500.0f, "Width of bars, lines or dots in pixels" );
	with_color ( wave, "color", 0xE6C34A, "Waveform color" );
	with_number ( wave, "display", 1.0f, 0.0f, 2.0f, "0 digital bars, 1 analog line, 2 analog dots" );
	with_shade ( wave, drawn_shade );
	prepare_named ( "audio_waveform", audio_waveform_prepare );

	kind& write = catalog_add ( "write_on", "Write-on", "Generate", "Paints a brush stroke that follows the brush position as it is keyed over time, on the picture, on its own, or revealing the picture.", write_on );

	with_point ( write, "brush_position", 50.0f, 50.0f, "Key this; the stroke follows where it has been, in percent of width and height" );
	with_color ( write, "color", 0xE6C34A, "Paint color" );
	with_number ( write, "brush_size", 24.0f, 0.5f, 2000.0f, "Brush diameter in pixels" );
	with_number ( write, "brush_hardness", 75.0f, 0.0f, 100.0f, "How crisp the brush edge is, in percent" );
	with_number ( write, "brush_opacity", 100.0f, 0.0f, 100.0f, "Strength of each dab, in percent" );
	with_number ( write, "stroke_length", 0.0f, 0.0f, 100000.0f, "Seconds of stroke kept behind the brush; 0 keeps it all" );
	with_number ( write, "brush_spacing", 0.01f, 0.001f, 10.0f, "Seconds between dabs" );
	with_number ( write, "paint_style", 0.0f, 0.0f, 2.0f, "0 on the picture, 1 on a clear layer, 2 reveals the picture where painted" );
	with_shade ( write,
		"px = pos.x + 0.5; py = pos.y + 0.5; r = max(p2.x * 0.5, 0.5); soft = r * (1 - clamp(p3.x / 100, 0, 1)) + 0.5; o = clamp(p4.x / 100, 0, 1); m = 0;"
		"repeat k from 0 to p8.w - 1 {"
		"  d = item(k); dx = px - d.x; dy = py - d.y;"
		"  a = clamp((r - sqrt(dx * dx + dy * dy)) / soft, 0, 1) * o;"
		"  m = m + a * (1 - m);"
		"}"
		"st = clamp(floor(p7.x + 0.5), 0, 2); keep = mix(1 - m, 0, step(0.5, st));"
		"painted = vec(p8.x, p8.y, p8.z, 1) * m + under * keep;"
		"out = mix(painted, under * m, step(1.5, st));" );
	prepare_named ( "write_on", write_on_prepare );

	kind& glue = catalog_add ( "glue_gun", "Glue gun", "Generate", "Lays a glossy bead of glue along the keyed brush position, bending the picture beneath it and catching a highlight.", glue_gun );

	with_point ( glue, "brush_position", 50.0f, 50.0f, "Key this; the bead follows where it has been, in percent of width and height" );
	with_number ( glue, "stroke_width", 40.0f, 1.0f, 2000.0f, "Width of the bead in pixels" );
	with_number ( glue, "density", 100.0f, 5.0f, 1000.0f, "How closely the blobs of glue sit, in percent" );
	with_number ( glue, "time_span", 2.0f, 0.001f, 100000.0f, "Seconds of bead kept behind the brush" );
	with_number ( glue, "reflection", 80.0f, 0.0f, 400.0f, "Strength of the highlight, in percent" );
	with_number ( glue, "strength", 60.0f, -1000.0f, 1000.0f, "How much the glue bends the picture, in percent" );
	with_number ( glue, "light_direction", -45.0f, -3600.0f, 3600.0f, "Direction the light comes from, in degrees" );
	with_color ( glue, "glue_color", 0xFFFFFF, "Tint of the glue" );
	with_shade ( glue,
		"px = pos.x + 0.5; py = pos.y + 0.5; r = max(p1.x * 0.5, 0.5); inv = 1 / (r * r); h = 0; gx = 0; gy = 0;"
		"repeat k from 0 to p8.w - 1 {"
		"  d = item(k); dx = px - d.x; dy = py - d.y;"
		"  f = max(1 - (dx * dx + dy * dy) * inv, 0);"
		"  h = h + f * f; gx = gx + -4 * f * dx * inv; gy = gy + -4 * f * dy * inv;"
		"}"
		"part = clamp((h - 0.3) / 0.3, 0, 1); m = part * part * (3 - 2 * part);"
		"nx = -gx * r * 0.6; ny = -gy * r * 0.6; nin = 1 / sqrt(nx * nx + ny * ny + 1);"
		"spec = pow(max((nx * p8.x + ny * p8.y + p8.z) * nin, 0), 40) * (p4.x / 100);"
		"bend = p5.x / 100 * r * 0.25;"
		"seen = sample(vec(px + gx * bend * r, py + gy * bend * r, 0, 0));"
		"alpha = max(seen.w, 0.35);"
		"g = clamp(seen * vec(p9.x, p9.y, p9.z, 1) + spec * alpha, 0, alpha);"
		"rgb = g * m + under * (1 - m);"
		"out = vec(rgb.x, rgb.y, rgb.z, alpha * m + under.w * (1 - m));" );
	prepare_named ( "glue_gun", glue_gun_prepare );
}