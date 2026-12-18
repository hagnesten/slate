#include "draw/path/path.h"
#include "host/threads/threads.h"
#include "draw/working/working.h"
#include "media/fonts/glyphs/glyphs.h"
#include "base/math/math.h"

draw::cover_state draw::cover_now;

void draw::outline_clear ( outline& out ) {
	out.xs.clear ( );
	out.ys.clear ( );
	out.ends.clear ( );
	out.open.clear ( );
}

void draw::outline_point ( outline& out, float x, float y ) {
	out.xs.push ( x );
	out.ys.push ( y );
}

void draw::outline_quad ( outline& out, float cx, float cy, float x, float y ) {
	float from_x = out.xs.back ( );
	float from_y = out.ys.back ( );

	for ( int32_t i = 1; i <= 12; i++ ) {
		float t = static_cast < float > ( i ) / 12.0f;
		float u = 1.0f - t;

		outline_point ( out, u * u * from_x + 2.0f * u * t * cx + t * t * x, u * u * from_y + 2.0f * u * t * cy + t * t * y );
	}
}

void draw::outline_cubic ( outline& out, float ax, float ay, float bx, float by, float x, float y ) {
	float from_x = out.xs.back ( );
	float from_y = out.ys.back ( );

	for ( int32_t i = 1; i <= 20; i++ ) {
		float t = static_cast < float > ( i ) / 20.0f;
		float u = 1.0f - t;

		outline_point ( out, u * u * u * from_x + 3.0f * u * u * t * ax + 3.0f * u * t * t * bx + t * t * t * x, u * u * u * from_y + 3.0f * u * u * t * ay + 3.0f * u * t * t * by + t * t * t * y );
	}
}

void draw::outline_close ( outline& out ) {
	outline_end ( out, false );
}

void draw::outline_end ( outline& out, bool open ) {
	int32_t begin = out.ends.empty ( ) ? 0 : out.ends.back ( );

	if ( out.xs.count ( ) <= begin )
		return;

	out.ends.push ( out.xs.count ( ) );
	out.open.push ( open );
}

void draw::blur_alpha ( base::list < float >& alpha, int32_t width, int32_t height, float radius ) {
	base::list < float > spare;
	int32_t reach = static_cast < int32_t > ( radius * 0.6f + 0.5f );

	if ( reach < 1 || width < 1 || height < 1 )
		return;

	spare.resize ( width * height );

	for ( int32_t pass = 0; pass < 3; pass++ ) {
		for ( int32_t y = 0; y < height; y++ ) {
			const float* row = alpha.data ( ) + y * width;
			float sum = 0.0f;

			for ( int32_t x = -reach; x <= reach; x++ )
				sum += row [ base::clamp ( x, 0, width - 1 ) ];

			for ( int32_t x = 0; x < width; x++ ) {
				spare [ y * width + x ] = sum / static_cast < float > ( reach * 2 + 1 );
				sum += row [ base::clamp ( x + reach + 1, 0, width - 1 ) ] - row [ base::clamp ( x - reach, 0, width - 1 ) ];
			}
		}

		for ( int32_t x = 0; x < width; x++ ) {
			float sum = 0.0f;

			for ( int32_t y = -reach; y <= reach; y++ )
				sum += spare [ base::clamp ( y, 0, height - 1 ) * width + x ];

			for ( int32_t y = 0; y < height; y++ ) {
				alpha [ y * width + x ] = sum / static_cast < float > ( reach * 2 + 1 );
				sum += spare [ base::clamp ( y + reach + 1, 0, height - 1 ) * width + x ] - spare [ base::clamp ( y - reach, 0, height - 1 ) * width + x ];
			}
		}
	}
}

void draw::outline_rect ( outline& out, float x, float y, float width, float height, float radius ) {
	float r = base::clamp ( radius, 0.0f, base::least ( width, height ) * 0.5f );
	float k = r * 0.5522847f;

	if ( r <= 0.0f ) {
		outline_point ( out, x, y );
		outline_point ( out, x + width, y );
		outline_point ( out, x + width, y + height );
		outline_point ( out, x, y + height );
		outline_close ( out );

		return;
	}

	outline_point ( out, x + r, y );
	outline_point ( out, x + width - r, y );
	outline_cubic ( out, x + width - r + k, y, x + width, y + r - k, x + width, y + r );
	outline_point ( out, x + width, y + height - r );
	outline_cubic ( out, x + width, y + height - r + k, x + width - r + k, y + height, x + width - r, y + height );
	outline_point ( out, x + r, y + height );
	outline_cubic ( out, x + r - k, y + height, x, y + height - r + k, x, y + height - r );
	outline_point ( out, x, y + r );
	outline_cubic ( out, x, y + r - k, x + r - k, y, x + r, y );
	outline_close ( out );
}

void draw::outline_ellipse ( outline& out, float cx, float cy, float rx, float ry ) {
	float kx = rx * 0.5522847f;
	float ky = ry * 0.5522847f;

	outline_point ( out, cx + rx, cy );
	outline_cubic ( out, cx + rx, cy + ky, cx + kx, cy + ry, cx, cy + ry );
	outline_cubic ( out, cx - kx, cy + ry, cx - rx, cy + ky, cx - rx, cy );
	outline_cubic ( out, cx - rx, cy - ky, cx - kx, cy - ry, cx, cy - ry );
	outline_cubic ( out, cx + kx, cy - ry, cx + rx, cy - ky, cx + rx, cy );
	outline_close ( out );
}

void draw::outline_star ( outline& out, float cx, float cy, int32_t points, float outer, float inner ) {
	int32_t count = base::clamp ( points, 3, 128 );
	int32_t steps = inner > 0.0f ? count * 2 : count;

	for ( int32_t i = 0; i < steps; i++ ) {
		float angle = -base::pi * 0.5f + static_cast < float > ( i ) * 2.0f * base::pi / static_cast < float > ( steps );
		float reach = inner > 0.0f && i % 2 == 1 ? inner : outer;

		outline_point ( out, cx + base::cosine ( angle ) * reach, cy + base::sine ( angle ) * reach );
	}

	outline_close ( out );
}

void draw::outline_place ( outline& out, const affine& by ) {
	for ( int32_t i = 0; i < out.xs.count ( ); i++ )
		affine_apply ( by, out.xs [ i ], out.ys [ i ], out.xs [ i ], out.ys [ i ] );
}

void draw::outline_join ( outline& into, const outline& from ) {
	int32_t shift = into.xs.count ( );

	for ( int32_t i = 0; i < from.xs.count ( ); i++ )
		outline_point ( into, from.xs [ i ], from.ys [ i ] );

	for ( int32_t i = 0; i < from.ends.count ( ); i++ ) {
		into.ends.push ( from.ends [ i ] + shift );
		into.open.push ( from.open [ i ] );
	}
}

void draw::outline_rings ( const outline& from, int32_t first, int32_t last, outline& out ) {
	outline_clear ( out );

	for ( int32_t ring = base::most ( first, 0 ); ring < last && ring < from.ends.count ( ); ring++ ) {
		int32_t begin = ring > 0 ? from.ends [ ring - 1 ] : 0;

		for ( int32_t i = begin; i < from.ends [ ring ]; i++ )
			outline_point ( out, from.xs [ i ], from.ys [ i ] );

		outline_end ( out, from.open [ ring ] );
	}
}

void draw::outline_trim ( const outline& from, float start, float end, float offset, outline& out ) {
	float low = base::clamp ( base::least ( start, end ) / 100.0f, 0.0f, 1.0f );
	float high = base::clamp ( base::most ( start, end ) / 100.0f, 0.0f, 1.0f );
	float slide = offset / 100.0f - base::floor ( offset / 100.0f );
	int32_t begin = 0;

	outline_clear ( out );

	if ( high - low >= 0.9999f ) {
		outline_join ( out, from );

		return;
	}

	if ( high - low <= 0.00001f )
		return;

	for ( int32_t ring = 0; ring < from.ends.count ( ); ring++ ) {
		int32_t last = from.ends [ ring ];
		int32_t count = last - begin;
		bool closed = !from.open [ ring ];
		int32_t pieces = closed ? count : count - 1;
		float total = 0.0f;

		for ( int32_t i = 0; i < pieces; i++ ) {
			int32_t next = begin + ( i + 1 ) % count;
			float dx = from.xs [ next ] - from.xs [ begin + i ];
			float dy = from.ys [ next ] - from.ys [ begin + i ];

			total += base::root ( dx * dx + dy * dy );
		}

		float from_at = ( low + ( closed ? slide : 0.0f ) ) * total;
		float span = ( high - low ) * total;
		float walked = 0.0f;
		bool drawing = false;

		for ( int32_t step = 0; step < pieces * 2 && total > 0.0f && span > 0.0f; step++ ) {
			int32_t here = begin + step % pieces % count;
			int32_t next = begin + ( step % pieces + 1 ) % count;
			float dx = from.xs [ next ] - from.xs [ here ];
			float dy = from.ys [ next ] - from.ys [ here ];
			float length = base::root ( dx * dx + dy * dy );
			float piece_from = walked;
			float piece_to = walked + length;

			walked = piece_to;

			if ( length <= 0.0f || piece_to <= from_at )
				continue;

			if ( piece_from >= from_at + span )
				break;

			float enter = base::most ( from_at, piece_from );
			float leave = base::least ( from_at + span, piece_to );

			if ( !drawing )
				outline_point ( out, from.xs [ here ] + dx * ( enter - piece_from ) / length, from.ys [ here ] + dy * ( enter - piece_from ) / length );

			outline_point ( out, from.xs [ here ] + dx * ( leave - piece_from ) / length, from.ys [ here ] + dy * ( leave - piece_from ) / length );
			drawing = true;

			if ( !closed && step + 1 >= pieces )
				break;
		}

		outline_end ( out, true );
		begin = last;
	}
}

void draw::outline_stroke ( const outline& from, float width, outline& out ) {
	float half = width * 0.5f;
	int32_t round_steps = base::clamp ( static_cast < int32_t > ( 6.0f + half ), 8, 48 );
	int32_t begin = 0;

	if ( half <= 0.0f )
		return;

	for ( int32_t contour = 0; contour < from.ends.count ( ); contour++ ) {
		int32_t end = from.ends [ contour ];
		int32_t count = end - begin;

		for ( int32_t i = 0; i < count; i++ ) {
			float x0 = from.xs [ begin + i ];
			float y0 = from.ys [ begin + i ];
			float x1 = from.xs [ begin + ( i + 1 ) % count ];
			float y1 = from.ys [ begin + ( i + 1 ) % count ];
			float dx = x1 - x0;
			float dy = y1 - y0;
			float span = from.open [ contour ] && i + 1 == count ? 0.0f : base::root ( dx * dx + dy * dy );

			for ( int32_t step = 0; step < round_steps; step++ ) {
				float angle = -static_cast < float > ( step ) * 2.0f * base::pi / static_cast < float > ( round_steps );

				outline_point ( out, x0 + base::cosine ( angle ) * half, y0 + base::sine ( angle ) * half );
			}

			outline_close ( out );

			if ( span <= 0.0001f )
				continue;

			float nx = -dy / span * half;
			float ny = dx / span * half;

			outline_point ( out, x0 + nx, y0 + ny );
			outline_point ( out, x1 + nx, y1 + ny );
			outline_point ( out, x1 - nx, y1 - ny );
			outline_point ( out, x0 - nx, y0 - ny );
			outline_close ( out );
		}

		begin = end;
	}
}

void draw::outline_font_ring ( const media::font_point* ring, int32_t count, float scale, float pen_x, float pen_y, outline& out ) {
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

	outline_point ( out, home_x, home_y );

	for ( int32_t i = 0; i < steps; i++ ) {
		const media::font_point& here = ring [ offset + i ];
		float x = pen_x + here.x * scale;
		float y = pen_y - here.y * scale;

		if ( here.on ) {
			if ( waiting )
				outline_quad ( out, hold_x, hold_y, x, y );
			else
				outline_point ( out, x, y );

			waiting = false;

			continue;
		}

		if ( waiting )
			outline_quad ( out, hold_x, hold_y, ( hold_x + x ) * 0.5f, ( hold_y + y ) * 0.5f );

		hold_x = x;
		hold_y = y;
		waiting = true;
	}

	if ( waiting )
		outline_quad ( out, hold_x, hold_y, home_x, home_y );

	outline_close ( out );
}

void draw::outline_dash ( const outline& from, const float* pattern, int32_t count, float offset, outline& out ) {
	float cycle = 0.0f;
	int32_t begin = 0;

	outline_clear ( out );

	for ( int32_t i = 0; i < count; i++ )
		cycle += base::most ( pattern [ i ], 0.0f );

	if ( count <= 0 || cycle <= 0.0001f ) {
		outline_join ( out, from );

		return;
	}

	for ( int32_t ring = 0; ring < from.ends.count ( ); ring++ ) {
		int32_t last = from.ends [ ring ];
		int32_t points = last - begin;
		int32_t pieces = from.open [ ring ] ? points - 1 : points;
		float phase = offset - cycle * base::floor ( offset / cycle );
		int32_t slot = 0;
		bool drawing = false;

		while ( phase >= base::most ( pattern [ slot ], 0.0f ) ) {
			phase -= base::most ( pattern [ slot ], 0.0f );
			slot = ( slot + 1 ) % count;
		}

		float left = base::most ( pattern [ slot ], 0.0f ) - phase;

		for ( int32_t i = 0; i < pieces; i++ ) {
			int32_t here = begin + i;
			int32_t next = begin + ( i + 1 ) % points;
			float dx = from.xs [ next ] - from.xs [ here ];
			float dy = from.ys [ next ] - from.ys [ here ];
			float length = base::root ( dx * dx + dy * dy );
			float walked = 0.0f;

			while ( length > 0.0f && walked < length ) {
				float step = base::least ( left, length - walked );
				bool on = slot % 2 == 0;

				if ( on && !drawing ) {
					outline_point ( out, from.xs [ here ] + dx * walked / length, from.ys [ here ] + dy * walked / length );
					drawing = true;
				}

				walked += step;
				left -= step;

				if ( on )
					outline_point ( out, from.xs [ here ] + dx * walked / length, from.ys [ here ] + dy * walked / length );

				if ( left <= 0.0001f ) {
					if ( on && drawing ) {
						outline_end ( out, true );
						drawing = false;
					}

					slot = ( slot + 1 ) % count;
					left = base::most ( pattern [ slot ], 0.0f );
				}
			}
		}

		if ( drawing )
			outline_end ( out, true );

		begin = last;
	}
}

void draw::cover_reset ( cover& out ) {
	out.x = 0;
	out.y = 0;
	out.width = 0;
	out.height = 0;
	out.alpha.clear ( );
}

void draw::outline_cover ( const outline& from, int32_t width, int32_t height, cover& out, bool even ) {
	media::glyph_edges& edges = cover_now.edges;
	float low_x = 1.0e30f;
	float low_y = 1.0e30f;
	float high_x = -1.0e30f;
	float high_y = -1.0e30f;
	int32_t begin = 0;

	cover_reset ( out );

	for ( int32_t i = 0; i < from.xs.count ( ); i++ ) {
		low_x = base::least ( low_x, from.xs [ i ] );
		low_y = base::least ( low_y, from.ys [ i ] );
		high_x = base::most ( high_x, from.xs [ i ] );
		high_y = base::most ( high_y, from.ys [ i ] );
	}

	if ( from.xs.empty ( ) || high_x <= 0.0f || high_y <= 0.0f || low_x >= static_cast < float > ( width ) || low_y >= static_cast < float > ( height ) )
		return;

	out.x = base::most ( static_cast < int32_t > ( base::floor ( low_x ) ), 0 );
	out.y = base::most ( static_cast < int32_t > ( base::floor ( low_y ) ), 0 );
	out.width = base::least ( static_cast < int32_t > ( base::ceil ( high_x ) ) + 1, width ) - out.x;
	out.height = base::least ( static_cast < int32_t > ( base::ceil ( high_y ) ) + 1, height ) - out.y;

	if ( out.width <= 0 || out.height <= 0 ) {
		cover_reset ( out );

		return;
	}

	edges.width = out.width;
	edges.height = out.height;
	edges.sums.clear ( );
	edges.sums.resize ( ( out.width + 2 ) * out.height );

	for ( int32_t end : from.ends ) {
		int32_t count = end - begin;

		for ( int32_t i = 0; i < count; i++ ) {
			int32_t next = begin + ( i + 1 ) % count;

			media::glyph_line ( edges, from.xs [ begin + i ] - static_cast < float > ( out.x ), from.ys [ begin + i ] - static_cast < float > ( out.y ), from.xs [ next ] - static_cast < float > ( out.x ), from.ys [ next ] - static_cast < float > ( out.y ) );
		}

		begin = end;
	}

	out.alpha.resize ( out.width * out.height );

	cover_job job;

	job.sums = edges.sums.data ( );
	job.alpha = out.alpha.data ( );
	job.width = out.width;
	job.even = even;
	host::share_rows ( cover_fold_rows, &job, out.height );
}

void draw::cover_fold_rows ( void* context, int32_t first, int32_t last ) {
	cover_job& job = *static_cast < cover_job* > ( context );

	for ( int32_t y = first; y < last; y++ ) {
		const float* row = job.sums + static_cast < int64_t > ( y ) * ( job.width + 2 );
		float* out = job.alpha + static_cast < int64_t > ( y ) * job.width;
		float running = 0.0f;

		for ( int32_t x = 0; x < job.width; x++ ) {
			running += row [ x ];

			float folded = base::absolute ( running );

			if ( job.even ) {
				folded -= 2.0f * base::floor ( folded * 0.5f );
				folded = folded > 1.0f ? 2.0f - folded : folded;
			}

			out [ x ] = base::least ( folded, 1.0f );
		}
	}
}

void draw::cover_span ( float* row, int32_t width, float from, float to, float weight ) {
	from = base::clamp ( from, 0.0f, static_cast < float > ( width ) );
	to = base::clamp ( to, 0.0f, static_cast < float > ( width ) );

	if ( to <= from )
		return;

	int32_t first = static_cast < int32_t > ( from );
	int32_t last = static_cast < int32_t > ( to );

	if ( first == last ) {
		row [ first ] += ( to - from ) * weight;

		return;
	}

	row [ first ] += ( static_cast < float > ( first + 1 ) - from ) * weight;

	for ( int32_t x = first + 1; x < last; x++ )
		row [ x ] += weight;

	if ( last < width )
		row [ last ] += ( to - static_cast < float > ( last ) ) * weight;
}

void draw::outline_cover_union ( const outline& from, int32_t width, int32_t height, cover& out ) {
	base::list < int32_t > starts;
	base::list < int32_t > active;
	base::list < float > cross_x;
	base::list < int32_t > cross_way;
	float low_x = 1.0e30f;
	float low_y = 1.0e30f;
	float high_x = -1.0e30f;
	float high_y = -1.0e30f;
	int32_t begin = 0;

	out = cover { };

	for ( int32_t i = 0; i < from.xs.count ( ); i++ ) {
		low_x = base::least ( low_x, from.xs [ i ] );
		low_y = base::least ( low_y, from.ys [ i ] );
		high_x = base::most ( high_x, from.xs [ i ] );
		high_y = base::most ( high_y, from.ys [ i ] );
	}

	if ( from.xs.empty ( ) || high_x <= 0.0f || high_y <= 0.0f || low_x >= static_cast < float > ( width ) || low_y >= static_cast < float > ( height ) )
		return;

	out.x = base::most ( static_cast < int32_t > ( base::floor ( low_x ) ), 0 );
	out.y = base::most ( static_cast < int32_t > ( base::floor ( low_y ) ), 0 );
	out.width = base::least ( static_cast < int32_t > ( base::ceil ( high_x ) ) + 1, width ) - out.x;
	out.height = base::least ( static_cast < int32_t > ( base::ceil ( high_y ) ) + 1, height ) - out.y;

	if ( out.width <= 0 || out.height <= 0 ) {
		out = cover { };

		return;
	}

	starts.resize ( from.xs.count ( ) );

	for ( int32_t end : from.ends ) {
		for ( int32_t i = begin; i < end; i++ )
			starts [ i ] = i + 1 < end ? i + 1 : begin;

		begin = end;
	}

	out.alpha.resize ( out.width * out.height );

	for ( int32_t y = 0; y < out.height; y++ ) {
		float top = static_cast < float > ( out.y + y );
		float* row = out.alpha.data ( ) + y * out.width;

		active.clear ( );

		for ( int32_t i = 0; i < from.xs.count ( ); i++ ) {
			float a = from.ys [ i ];
			float b = from.ys [ starts [ i ] ];

			if ( a != b && base::least ( a, b ) < top + 1.0f && base::most ( a, b ) > top )
				active.push ( i );
		}

		for ( int32_t part = 0; part < 16 && !active.empty ( ); part++ ) {
			float sample = top + ( static_cast < float > ( part ) + 0.5f ) / 16.0f;

			cross_x.clear ( );
			cross_way.clear ( );

			for ( int32_t index : active ) {
				float x0 = from.xs [ index ];
				float y0 = from.ys [ index ];
				float x1 = from.xs [ starts [ index ] ];
				float y1 = from.ys [ starts [ index ] ];

				if ( !( ( y0 <= sample && sample < y1 ) || ( y1 <= sample && sample < y0 ) ) )
					continue;

				float x = x0 + ( sample - y0 ) * ( x1 - x0 ) / ( y1 - y0 ) - static_cast < float > ( out.x );
				int32_t way = y1 > y0 ? 1 : -1;
				int32_t at = cross_x.count ( );

				cross_x.push ( x );
				cross_way.push ( way );

				while ( at > 0 && cross_x [ at - 1 ] > x ) {
					cross_x [ at ] = cross_x [ at - 1 ];
					cross_way [ at ] = cross_way [ at - 1 ];
					at--;
				}

				cross_x [ at ] = x;
				cross_way [ at ] = way;
			}

			int32_t winding = 0;
			float opened = 0.0f;

			for ( int32_t i = 0; i < cross_x.count ( ); i++ ) {
				if ( winding == 0 )
					opened = cross_x [ i ];

				winding += cross_way [ i ];

				if ( winding == 0 )
					cover_span ( row, out.width, opened, cross_x [ i ], 1.0f / 16.0f );
			}
		}

		for ( int32_t x = 0; x < out.width; x++ )
			row [ x ] = base::least ( row [ x ], 1.0f );
	}
}

void draw::canvas_merge ( canvas& target, const canvas& from, float opacity, blend_mode mode, uint32_t seed, const box* ink ) {
	int32_t y0 = 0;
	int32_t y1 = base::least ( target.height, from.height );
	int32_t x0 = 0;
	int32_t x1 = base::least ( target.width, from.width );

	if ( ink && !ink->whole ) {
		x0 = base::most ( x0, ink->x0 );
		y0 = base::most ( y0, ink->y0 );
		x1 = base::least ( x1, ink->x1 );
		y1 = base::least ( y1, ink->y1 );
	}

	region_rows ( target, y0, y1 );
	region_columns ( target, x0, x1 );

	if ( y1 <= y0 || x1 <= x0 )
		return;

	merge_job job;

	job.target = &target;
	job.from = &from;
	job.alpha = opacity;
	job.mode = mode;
	job.seed = seed;
	job.x0 = x0;
	job.x1 = x1;
	job.y0 = y0;
	host::share_rows ( merge_rows, &job, y1 - y0 );
}

void draw::canvas_merge_moved ( canvas& target, const canvas& from, int32_t shift_x, int32_t shift_y, float opacity, blend_mode mode, uint32_t seed ) {
	int32_t y0 = base::most ( 0, -shift_y );
	int32_t y1 = base::least ( target.height, from.height - shift_y );
	int32_t x0 = base::most ( 0, -shift_x );
	int32_t x1 = base::least ( target.width, from.width - shift_x );

	region_rows ( target, y0, y1 );
	region_columns ( target, x0, x1 );

	if ( y1 <= y0 || x1 <= x0 )
		return;

	merge_job job;

	job.target = &target;
	job.from = &from;
	job.alpha = opacity;
	job.mode = mode;
	job.seed = seed;
	job.x0 = x0;
	job.x1 = x1;
	job.y0 = y0;
	job.shift_x = shift_x;
	job.shift_y = shift_y;
	host::share_rows ( merge_rows, &job, y1 - y0 );
}

void draw::merge_rows ( void* context, int32_t first, int32_t last ) {
	merge_job& job = *static_cast < merge_job* > ( context );
	const canvas& from = *job.from;
	canvas& target = *job.target;

	for ( int32_t y = job.y0 + first; y < job.y0 + last && job.mode == blend_mode::NORMAL; y++ ) {
		const float* over = from.rgba.data ( ) + ( static_cast < int64_t > ( y + job.shift_y ) * from.width + job.x0 + job.shift_x ) * 4;
		float* pixel = target.rgba.data ( ) + ( static_cast < int64_t > ( y ) * target.width + job.x0 ) * 4;

		for ( int32_t x = job.x0; x < job.x1; x++, over += 4, pixel += 4 ) {
			if ( over [ 3 ] <= 0.0f )
				continue;

			float alpha = over [ 3 ] * job.alpha;

			if ( alpha <= 0.0f )
				continue;

			float keep = 1.0f - alpha;
			float under_alpha = pixel [ 3 ];

			pixel [ 0 ] = over [ 0 ] / over [ 3 ] * alpha + pixel [ 0 ] * keep;
			pixel [ 1 ] = over [ 1 ] / over [ 3 ] * alpha + pixel [ 1 ] * keep;
			pixel [ 2 ] = over [ 2 ] / over [ 3 ] * alpha + pixel [ 2 ] * keep;
			pixel [ 3 ] = alpha + under_alpha * keep;
		}
	}

	for ( int32_t y = job.y0 + first; y < job.y0 + last && job.mode != blend_mode::NORMAL; y++ ) {
		for ( int32_t x = job.x0; x < job.x1; x++ ) {
			const float* over = from.rgba.data ( ) + ( static_cast < int64_t > ( y + job.shift_y ) * from.width + x + job.shift_x ) * 4;

			if ( over [ 3 ] <= 0.0f )
				continue;

			float straight [ 3 ] = { over [ 0 ] / over [ 3 ], over [ 1 ] / over [ 3 ], over [ 2 ] / over [ 3 ] };

			blend_over ( target.rgba.data ( ) + ( y * target.width + x ) * 4, straight, over [ 3 ] * job.alpha, job.mode, static_cast < uint32_t > ( x ), static_cast < uint32_t > ( y ), job.seed );
		}
	}
}

void draw::cover_rows ( void* context, int32_t first, int32_t last ) {
	merge_job& job = *static_cast < merge_job* > ( context );
	const cover& from = *job.covered;
	canvas& target = *job.target;

	for ( int32_t y = job.y0 + first; y < job.y0 + last && job.mode == blend_mode::NORMAL; y++ ) {
		const float* cover = from.alpha.data ( ) + static_cast < int64_t > ( y ) * from.width + job.x0;
		float* pixel = target.rgba.data ( ) + ( static_cast < int64_t > ( from.y + y ) * target.width + from.x + job.x0 ) * 4;

		for ( int32_t x = job.x0; x < job.x1; x++, cover++, pixel += 4 ) {
			float amount = *cover * job.alpha;

			if ( amount <= 0.0f )
				continue;

			float keep = 1.0f - amount;
			float under_alpha = pixel [ 3 ];

			pixel [ 0 ] = job.tint [ 0 ] * amount + pixel [ 0 ] * keep;
			pixel [ 1 ] = job.tint [ 1 ] * amount + pixel [ 1 ] * keep;
			pixel [ 2 ] = job.tint [ 2 ] * amount + pixel [ 2 ] * keep;
			pixel [ 3 ] = amount + under_alpha * keep;
		}
	}

	for ( int32_t y = job.y0 + first; y < job.y0 + last && job.mode != blend_mode::NORMAL; y++ ) {
		for ( int32_t x = job.x0; x < job.x1; x++ ) {
			float amount = from.alpha [ y * from.width + x ] * job.alpha;

			if ( amount > 0.0f )
				blend_over ( target.rgba.data ( ) + ( ( from.y + y ) * target.width + from.x + x ) * 4, job.tint, amount, job.mode, static_cast < uint32_t > ( from.x + x ), static_cast < uint32_t > ( from.y + y ), job.seed );
		}
	}
}

void draw::cover_harden ( cover& from ) {
	for ( float& each : from.alpha )
		each = each >= 0.5f ? 1.0f : 0.0f;
}

void draw::canvas_cover ( canvas& target, const cover& from, const float* encoded_rgba, float opacity, blend_mode mode, uint32_t seed ) {
	float alpha = base::clamp ( encoded_rgba [ 3 ] * opacity, 0.0f, 1.0f );
	float tint [ 3 ];

	working_color ( encoded_rgba, tint );

	if ( alpha <= 0.0f )
		return;

	int32_t y0 = from.y;
	int32_t y1 = from.y + from.height;
	int32_t x0 = from.x;
	int32_t x1 = from.x + from.width;

	region_rows ( target, y0, y1 );
	region_columns ( target, x0, x1 );

	if ( y1 <= y0 || x1 <= x0 )
		return;

	merge_job job;

	job.target = &target;
	job.covered = &from;
	job.tint [ 0 ] = tint [ 0 ];
	job.tint [ 1 ] = tint [ 1 ];
	job.tint [ 2 ] = tint [ 2 ];
	job.alpha = alpha;
	job.mode = mode;
	job.seed = seed;
	job.x0 = x0 - from.x;
	job.x1 = x1 - from.x;
	job.y0 = y0 - from.y;
	host::share_rows ( cover_rows, &job, y1 - y0 );
}