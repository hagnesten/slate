#include "fx/worlds/worlds.h"
#include "fx/channel_math/channel_math.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::card_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	draw::canvas grade;
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	int32_t rows = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ), 1.0f, 32.0f ) );
	int32_t columns = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ), 1.0f, 32.0f ) );
	float cw = width / static_cast < float > ( columns );
	float ch = height / static_cast < float > ( rows );
	const draw::canvas& from = values [ 2 ] [ 0 ] >= 0.5f && other_layer ( picture, values [ 2 ] [ 0 ], when, grade ) ? grade : picture;

	table.clear ( );
	extra [ 0 ] = static_cast < float > ( rows * columns );
	extra [ 1 ] = width * 0.5f;
	extra [ 2 ] = height * 0.5f;
	extra [ 3 ] = base::most ( base::root ( width * width + height * height ), 1.0f );

	for ( int32_t r = 0; r < rows; r++ ) {
		for ( int32_t c = 0; c < columns; c++ ) {
			float cx = ( static_cast < float > ( c ) + 0.5f ) * cw;
			float cy = ( static_cast < float > ( r ) + 0.5f ) * ch;
			float seen [ 4 ];

			draw::canvas_sample ( from, cx, cy, seen );

			float safe = base::most ( seen [ 3 ], 0.00000001f );
			float rgb [ 3 ] = { draw::to_encoded ( seen [ 0 ] / safe ), draw::to_encoded ( seen [ 1 ] / safe ), draw::to_encoded ( seen [ 2 ] / safe ) };
			float g = luma_of ( rgb ) * seen [ 3 ];
			float turns [ 3 ];

			for ( int32_t k = 0; k < 3; k++ ) {
				turns [ k ] = g * values [ 4 + k ] [ 0 ] * base::pi / 180.0f;
				turns [ k ] -= 2.0f * base::pi * base::floor ( turns [ k ] / ( 2.0f * base::pi ) );
			}

			float cxr = base::cosine ( turns [ 0 ] );
			float sxr = base::sine ( turns [ 0 ] );
			float cyr = base::cosine ( turns [ 1 ] );
			float syr = base::sine ( turns [ 1 ] );
			float czr = base::cosine ( turns [ 2 ] );
			float szr = base::sine ( turns [ 2 ] );
			float m [ 9 ] = {
				czr * cyr, szr * cyr, -syr,
				czr * syr * sxr - szr * cxr, szr * syr * sxr + czr * cxr, cyr * sxr,
				czr * syr * cxr + szr * sxr, szr * syr * cxr - czr * sxr, cyr * cxr
			};

			table.push ( cx );
			table.push ( cy );
			table.push ( g * values [ 3 ] [ 0 ] );
			table.push ( base::most ( 1.0f + g * values [ 7 ] [ 0 ] / 100.0f, 0.01f ) );

			for ( int32_t row = 0; row < 3; row++ ) {
				table.push ( m [ row * 3 ] );
				table.push ( m [ row * 3 + 1 ] );
				table.push ( m [ row * 3 + 2 ] );
				table.push ( row == 0 ? cw : row == 1 ? ch : 0.0f );
			}

			table.push ( static_cast < float > ( c ) * cw );
			table.push ( static_cast < float > ( r ) * ch );
			table.push ( 0.0f );
			table.push ( 0.0f );
		}
	}
}

void fx::card_hit ( const base::list < float >& table, const float* extra, float px, float py, float* out ) {
	int32_t count = static_cast < int32_t > ( extra [ 0 ] );
	float best = 1.0e30f;
	float dx = px - extra [ 1 ];
	float dy = py - extra [ 2 ];
	float dz = extra [ 3 ];

	out [ 0 ] = 0.0f;
	out [ 1 ] = 0.0f;
	out [ 2 ] = 0.0f;

	for ( int32_t k = 0; k < count; k++ ) {
		const float* card = table.data ( ) + k * 20;
		const float* m0 = card + 4;
		const float* m1 = card + 8;
		const float* m2 = card + 12;
		const float* corner = card + 16;
		float denom = m2 [ 0 ] * dx + m2 [ 1 ] * dy + m2 [ 2 ] * dz;
		float wx = card [ 0 ] - extra [ 1 ];
		float wy = card [ 1 ] - extra [ 2 ];
		float wz = card [ 2 ] + extra [ 3 ];
		float safe = base::absolute ( denom ) <= 0.000001f ? 0.000001f : denom;
		float t = ( m2 [ 0 ] * wx + m2 [ 1 ] * wy + m2 [ 2 ] * wz ) / safe;
		float hx = dx * t - wx;
		float hy = dy * t - wy;
		float hz = dz * t - wz;
		float u = ( m0 [ 0 ] * hx + m0 [ 1 ] * hy + m0 [ 2 ] * hz ) / card [ 3 ];
		float v = ( m1 [ 0 ] * hx + m1 [ 1 ] * hy + m1 [ 2 ] * hz ) / card [ 3 ];
		bool inside = t > 0.0f && base::absolute ( u ) <= m0 [ 3 ] * 0.5f && base::absolute ( v ) <= m1 [ 3 ] * 0.5f;

		if ( inside && t < best ) {
			best = t;
			out [ 0 ] = corner [ 0 ] + u + m0 [ 3 ] * 0.5f;
			out [ 1 ] = corner [ 1 ] + v + m1 [ 3 ] * 0.5f;
			out [ 2 ] = 1.0f;
		}
	}
}

void fx::card_map ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& map ) {
	base::list < float > table;
	float extra [ 4 ];

	card_table ( picture, values, when, extra, table );
	map.resize ( picture.width * picture.height * 4 );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* hit = map.data ( ) + ( y * picture.width + x ) * 4;

			card_hit ( table, extra, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, hit );
			hit [ 3 ] = 0.0f;
		}
	}
}

void fx::card_dance ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > map;
	draw::canvas source;

	card_map ( picture, values, when, map );
	copy_canvas ( picture, source );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		const float* hit = map.data ( ) + i * 4;
		float* pixel = picture.rgba.data ( ) + i * 4;

		draw::canvas_sample ( source, hit [ 0 ], hit [ 1 ], pixel );

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= hit [ 2 ];
	}
}

void fx::card_dance_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	card_map ( picture, values, when, table );
}

void fx::polly_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	float spacing = base::most ( values [ 4 ] [ 0 ], 4.0f );
	bool triangles = values [ 5 ] [ 0 ] >= 0.5f;
	float age = static_cast < float > ( when.time ) - values [ 6 ] [ 0 ];
	float fx_point = width * values [ 3 ] [ 0 ] / 100.0f;
	float fy_point = height * values [ 3 ] [ 1 ] / 100.0f;
	float wander = base::clamp ( values [ 7 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	while ( base::ceil ( width / spacing ) * base::ceil ( height / spacing ) * ( triangles ? 2.0f : 1.0f ) > 8000.0f )
		spacing *= 1.25f;

	int32_t columns = static_cast < int32_t > ( base::ceil ( width / spacing ) );
	int32_t rows = static_cast < int32_t > ( base::ceil ( height / spacing ) );

	table.clear ( );
	extra [ 0 ] = 0.0f;
	extra [ 1 ] = spacing;

	if ( age <= 0.0f )
		return;

	for ( int32_t r = 0; r < rows; r++ ) {
		for ( int32_t c = 0; c < columns; c++ ) {
			for ( int32_t half = 0; half < ( triangles ? 2 : 1 ); half++ ) {
				uint32_t n = static_cast < uint32_t > ( ( r * columns + c ) * 2 + half );
				float x0 = static_cast < float > ( c ) * spacing;
				float y0 = static_cast < float > ( r ) * spacing;
				float rx = triangles ? x0 + spacing * ( half == 0 ? 0.33333333f : 0.66666667f ) : x0 + spacing * 0.5f;
				float ry = triangles ? y0 + spacing * ( half == 0 ? 0.33333333f : 0.66666667f ) : y0 + spacing * 0.5f;
				float ox = rx - fx_point;
				float oy = ry - fy_point;
				float size = base::most ( base::root ( ox * ox + oy * oy ), 0.001f );
				float lean = ( noise_at ( n, 1u, 59u ) - 0.5f ) * wander * base::pi;
				float lc = base::cosine ( lean );
				float ls = base::sine ( lean );
				float dx = ( ox * lc - oy * ls ) / size;
				float dy = ( ox * ls + oy * lc ) / size;
				float speed = values [ 0 ] [ 0 ] * 100.0f * ( 0.5f + noise_at ( n, 2u, 59u ) );
				float turn = values [ 2 ] [ 0 ] * base::pi / 180.0f * age * ( noise_at ( n, 3u, 59u ) * 2.0f - 1.0f );

				turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );
				table.push ( rx + dx * speed * age );
				table.push ( ry + dy * speed * age + 0.5f * values [ 1 ] [ 0 ] * 100.0f * age * age );
				table.push ( base::cosine ( turn ) );
				table.push ( base::sine ( turn ) );
				table.push ( rx );
				table.push ( ry );
				table.push ( triangles ? static_cast < float > ( half + 1 ) : 0.0f );
				table.push ( 0.0f );
				table.push ( x0 );
				table.push ( y0 );
				table.push ( 0.0f );
				table.push ( 0.0f );
			}
		}
	}

	extra [ 0 ] = static_cast < float > ( table.count ( ) / 12 );
}

void fx::pixel_polly ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas source;
	float extra [ 2 ];

	polly_table ( picture, values, when, extra, table );

	int32_t count = static_cast < int32_t > ( extra [ 0 ] );
	float spacing = extra [ 1 ];

	if ( count < 1 )
		return;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float made [ 4 ] = { };
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;

			for ( int32_t k = 0; k < count; k++ ) {
				const float* piece = table.data ( ) + k * 12;
				float ox = px - piece [ 0 ];
				float oy = py - piece [ 1 ];
				float sx = piece [ 4 ] + ox * piece [ 2 ] + oy * piece [ 3 ];
				float sy = piece [ 5 ] - ox * piece [ 3 ] + oy * piece [ 2 ];
				float lx = sx - piece [ 8 ];
				float ly = sy - piece [ 9 ];
				bool square = lx >= 0.0f && ly >= 0.0f && lx <= spacing && ly <= spacing;
				bool inside = piece [ 6 ] < 0.5f ? square : piece [ 6 ] < 1.5f ? square && lx + ly <= spacing : square && lx + ly >= spacing;
				float found [ 4 ];

				if ( !inside )
					continue;

				draw::canvas_sample ( source, sx, sy, found );

				for ( int32_t c = 0; c < 4; c++ )
					made [ c ] = found [ c ] + made [ c ] * ( 1.0f - found [ 3 ] );
			}

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = made [ c ];
		}
	}
}

void fx::pixel_polly_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	polly_table ( picture, values, when, extra, table );
}

void fx::wave_grid ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	int32_t across = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ), 16.0f, 256.0f ) );
	int32_t down = base::most ( static_cast < int32_t > ( base::floor ( static_cast < float > ( across ) * static_cast < float > ( picture.height ) / base::most ( static_cast < float > ( picture.width ), 1.0f ) + 0.5f ) ), 4 );
	float speed = base::clamp ( values [ 1 ] [ 0 ], 0.01f, 0.7f );
	float damp = 1.0f - base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) / 30.0f;
	int32_t steps = static_cast < int32_t > ( base::clamp ( base::floor ( static_cast < float > ( when.time ) * 30.0f + 0.0001f ), 0.0f, 900.0f ) );
	int32_t count = across * down;
	base::list < float > now;
	base::list < float > before;
	base::list < float > next;
	int32_t sources [ 2 ];

	now.resize ( count );
	before.resize ( count );
	next.resize ( count );

	for ( int32_t i = 0; i < count; i++ ) {
		now [ i ] = 0.0f;
		before [ i ] = 0.0f;
	}

	for ( int32_t k = 0; k < 2; k++ ) {
		int32_t sx = base::clamp ( static_cast < int32_t > ( values [ 3 + k ] [ 0 ] / 100.0f * static_cast < float > ( across ) ), 0, across - 1 );
		int32_t sy = base::clamp ( static_cast < int32_t > ( values [ 3 + k ] [ 1 ] / 100.0f * static_cast < float > ( down ) ), 0, down - 1 );

		sources [ k ] = sy * across + sx;
	}

	for ( int32_t s = 0; s < steps; s++ ) {
		float phase = values [ 6 ] [ 0 ] * static_cast < float > ( s ) / 30.0f;
		float pulse = values [ 5 ] [ 0 ] * base::sine ( ( phase - base::floor ( phase ) ) * 2.0f * base::pi );

		now [ sources [ 0 ] ] = pulse;
		now [ sources [ 1 ] ] = pulse;

		for ( int32_t y = 0; y < down; y++ ) {
			for ( int32_t x = 0; x < across; x++ ) {
				float here = now [ y * across + x ];
				float around = now [ y * across + base::most ( x - 1, 0 ) ] + now [ y * across + base::least ( x + 1, across - 1 ) ] + now [ base::most ( y - 1, 0 ) * across + x ] + now [ base::least ( y + 1, down - 1 ) * across + x ] - 4.0f * here;

				next [ y * across + x ] = ( 2.0f * here - before [ y * across + x ] + speed * speed * around ) * damp;
			}
		}

		before = now;
		now = next;
	}

	table.resize ( count * 4 );

	for ( int32_t i = 0; i < count; i++ ) {
		table [ i * 4 ] = now [ i ];
		table [ i * 4 + 1 ] = 0.0f;
		table [ i * 4 + 2 ] = 0.0f;
		table [ i * 4 + 3 ] = 0.0f;
	}

	extra [ 0 ] = static_cast < float > ( across );
	extra [ 1 ] = static_cast < float > ( down );
}

float fx::wave_height ( const base::list < float >& table, const float* extra, float width, float height, float px, float py ) {
	float across = extra [ 0 ];
	float down = extra [ 1 ];
	float gx = px / width * across - 0.5f;
	float gy = py / height * down - 0.5f;
	float left = base::floor ( gx );
	float top = base::floor ( gy );
	float u = gx - left;
	float v = gy - top;
	float x0 = base::clamp ( left, 0.0f, across - 1.0f );
	float x1 = base::clamp ( left + 1.0f, 0.0f, across - 1.0f );
	float y0 = base::clamp ( top, 0.0f, down - 1.0f );
	float y1 = base::clamp ( top + 1.0f, 0.0f, down - 1.0f );
	float a = table [ static_cast < int32_t > ( y0 * across + x0 ) * 4 ];
	float b = table [ static_cast < int32_t > ( y0 * across + x1 ) * 4 ];
	float c = table [ static_cast < int32_t > ( y1 * across + x0 ) * 4 ];
	float d = table [ static_cast < int32_t > ( y1 * across + x1 ) * 4 ];

	return a * ( ( 1.0f - u ) * ( 1.0f - v ) ) + b * ( u * ( 1.0f - v ) ) + c * ( ( 1.0f - u ) * v ) + d * ( u * v );
}

void fx::wave_world ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float extra [ 2 ];
	float lift = values [ 7 ] [ 0 ] / 100.0f * 0.5f;

	wave_grid ( picture, values, when, extra, table );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float h = wave_height ( table, extra, static_cast < float > ( picture.width ), static_cast < float > ( picture.height ), static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f );
			float gray = draw::to_linear ( base::clamp ( 0.5f + h * lift, 0.0f, 1.0f ) );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			pixel [ 0 ] = gray;
			pixel [ 1 ] = gray;
			pixel [ 2 ] = gray;
			pixel [ 3 ] = 1.0f;
		}
	}
}

void fx::wave_world_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	wave_grid ( picture, values, when, extra, table );
}

void fx::hair_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	float length = base::most ( values [ 0 ] [ 0 ], 1.0f );
	float half = base::most ( values [ 1 ] [ 0 ] * 0.5f, 0.1f );
	float weight = values [ 2 ] [ 0 ];
	int32_t count = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 3 ] [ 0 ] * width * height / 1000.0f ), 0.0f, static_cast < float > ( hair_most ) ) );
	float keep = base::clamp ( values [ 4 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	bool fixed = values [ 5 ] [ 0 ] >= 0.5f;
	uint32_t seed = static_cast < uint32_t > ( base::clamp ( values [ 7 ] [ 0 ], 0.0f, 100000.0f ) ) * 7919u + 401u;
	int32_t columns = ( picture.width + hair_tile - 1 ) / hair_tile;
	int32_t rows = ( picture.height + hair_tile - 1 ) / hair_tile;
	base::list < float > strands;
	base::list < base::list < int32_t > > tiles;

	tiles.resize ( columns * rows );

	for ( int32_t i = 0; i < count; i++ ) {
		uint32_t n = static_cast < uint32_t > ( i );
		float rx = noise_at ( n, 1u, seed ) * width;
		float ry = noise_at ( n, 2u, seed ) * height;
		float root [ 4 ];

		draw::canvas_sample ( picture, rx, ry, root );

		if ( root [ 3 ] <= keep || root [ 3 ] <= 0.0f )
			continue;

		float lean = -base::pi * 0.5f + ( noise_at ( n, 3u, seed ) * 2.0f - 1.0f ) * 0.5f;
		float reach = length * ( 0.6f + 0.4f * noise_at ( n, 4u, seed ) );
		float dx = base::cosine ( lean );
		float dy = base::sine ( lean );
		float tint [ 3 ];

		for ( int32_t c = 0; c < 3; c++ )
			tint [ c ] = fixed ? draw::to_linear ( values [ 6 ] [ c ] ) : root [ c ] / root [ 3 ];

		float points [ 6 ] = { rx, ry, rx + dx * reach * 0.5f, ry + dy * reach * 0.5f + weight * reach * 0.125f, rx + dx * reach, ry + dy * reach + weight * reach * 0.5f };

		for ( int32_t s = 0; s < 2; s++ ) {
			int32_t at = strands.count ( ) / 8;
			float x0 = points [ s * 2 ];
			float y0 = points [ s * 2 + 1 ];
			float x1 = points [ s * 2 + 2 ];
			float y1 = points [ s * 2 + 3 ];

			strands.push ( x0 );
			strands.push ( y0 );
			strands.push ( x1 );
			strands.push ( y1 );
			strands.push ( tint [ 0 ] );
			strands.push ( tint [ 1 ] );
			strands.push ( tint [ 2 ] );
			strands.push ( 1.0f );

			int32_t left = base::clamp ( static_cast < int32_t > ( base::floor ( ( base::least ( x0, x1 ) - half - 1.0f ) / static_cast < float > ( hair_tile ) ) ), 0, columns - 1 );
			int32_t right = base::clamp ( static_cast < int32_t > ( base::floor ( ( base::most ( x0, x1 ) + half + 1.0f ) / static_cast < float > ( hair_tile ) ) ), 0, columns - 1 );
			int32_t top = base::clamp ( static_cast < int32_t > ( base::floor ( ( base::least ( y0, y1 ) - half - 1.0f ) / static_cast < float > ( hair_tile ) ) ), 0, rows - 1 );
			int32_t bottom = base::clamp ( static_cast < int32_t > ( base::floor ( ( base::most ( y0, y1 ) + half + 1.0f ) / static_cast < float > ( hair_tile ) ) ), 0, rows - 1 );

			for ( int32_t ty = top; ty <= bottom; ty++ )
				for ( int32_t tx = left; tx <= right; tx++ )
					tiles [ ty * columns + tx ].push ( at );
		}
	}

	table.clear ( );
	table.resize ( columns * rows * 4 );

	for ( int32_t t = 0; t < columns * rows; t++ ) {
		table [ t * 4 ] = static_cast < float > ( table.count ( ) / 4 );
		table [ t * 4 + 1 ] = static_cast < float > ( tiles [ t ].count ( ) );
		table [ t * 4 + 2 ] = 0.0f;
		table [ t * 4 + 3 ] = 0.0f;

		for ( int32_t k : tiles [ t ] )
			for ( int32_t j = 0; j < 8; j++ )
				table.push ( strands [ k * 8 + j ] );
	}

	extra [ 0 ] = static_cast < float > ( columns );
	extra [ 1 ] = half;
}

void fx::hair_draw ( const base::list < float >& table, const float* extra, float px, float py, float* out ) {
	int32_t columns = static_cast < int32_t > ( extra [ 0 ] );
	int32_t tile = static_cast < int32_t > ( base::floor ( py / static_cast < float > ( hair_tile ) ) ) * columns + static_cast < int32_t > ( base::floor ( px / static_cast < float > ( hair_tile ) ) );
	int32_t first = static_cast < int32_t > ( table [ tile * 4 ] );
	int32_t count = static_cast < int32_t > ( table [ tile * 4 + 1 ] );

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = 0.0f;

	for ( int32_t k = 0; k < count; k++ ) {
		const float* s = table.data ( ) + ( first + k * 2 ) * 4;
		float ex = s [ 2 ] - s [ 0 ];
		float ey = s [ 3 ] - s [ 1 ];
		float rx = px - s [ 0 ];
		float ry = py - s [ 1 ];
		float t = base::clamp ( ( rx * ex + ry * ey ) / base::most ( ex * ex + ey * ey, 0.000001f ), 0.0f, 1.0f );
		float qx = rx - ex * t;
		float qy = ry - ey * t;
		float cover = base::clamp ( extra [ 1 ] - base::root ( qx * qx + qy * qy ) + 0.5f, 0.0f, 1.0f );

		for ( int32_t c = 0; c < 4; c++ )
			out [ c ] = s [ 4 + c ] * cover + out [ c ] * ( 1.0f - cover );
	}
}

void fx::hair ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float extra [ 2 ];

	hair_table ( picture, values, when, extra, table );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float strand [ 4 ];
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			hair_draw ( table, extra, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, strand );

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = strand [ c ] + pixel [ c ] * ( 1.0f - strand [ 3 ] );
		}
	}
}

void fx::hair_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	hair_table ( picture, values, when, extra, table );
}

void fx::worlds_add ( ) {
	kind& cards = catalog_add ( "card_dance", "Card dance", "Simulation", "Cuts the layer into a grid of cards that lift, turn and grow in depth by the brightness of a gradient layer, seen through a perspective camera.", card_dance );

	with_number ( cards, "rows", 8.0f, 1.0f, 32.0f, "Rows of cards" );
	with_number ( cards, "columns", 12.0f, 1.0f, 32.0f, "Columns of cards" );
	with_number ( cards, "gradient_layer", 0.0f, 0.0f, 100000.0f, "Id of the layer whose brightness drives the cards; 0 uses this layer" );
	with_number ( cards, "z_position", 0.0f, -100000.0f, 100000.0f, "How far a bright card moves toward or away from the camera, in pixels" );
	with_number ( cards, "x_rotation", 0.0f, -3600.0f, 3600.0f, "Tilt of a bright card, in degrees" );
	with_number ( cards, "y_rotation", 90.0f, -3600.0f, 3600.0f, "Swing of a bright card, in degrees" );
	with_number ( cards, "z_rotation", 0.0f, -3600.0f, 3600.0f, "Spin of a bright card, in degrees" );
	with_number ( cards, "scale", 0.0f, -100.0f, 1000.0f, "Growth of a bright card, in percent" );
	with_shade ( cards, "h = item(pos.y * size.x + pos.x); out = sample(vec(h.x, h.y, 0, 0)) * h.z;" );
	prepare_named ( "card_dance", card_dance_prepare );

	kind& polly = catalog_add ( "pixel_polly", "Pixel polly", "Simulation", "Breaks the layer into squares or triangles that fly out from a force center, spin and fall.", pixel_polly );

	with_number ( polly, "force", 2.0f, -100.0f, 100.0f, "How hard the pieces are thrown" );
	with_number ( polly, "gravity", 1.0f, -100.0f, 100.0f, "How fast the pieces fall" );
	with_number ( polly, "spinning", 60.0f, -36000.0f, 36000.0f, "How fast the pieces spin, in degrees a second" );
	with_point ( polly, "force_center", 50.0f, 50.0f, "Where the pieces are thrown from, in percent of width and height" );
	with_number ( polly, "grid_spacing", 40.0f, 4.0f, 2000.0f, "Size of the pieces in pixels" );
	with_number ( polly, "object", 1.0f, 0.0f, 1.0f, "0 squares, 1 triangles" );
	with_number ( polly, "start_time", 0.0f, -100000.0f, 100000.0f, "When the layer breaks, in seconds" );
	with_number ( polly, "direction_randomness", 30.0f, 0.0f, 100.0f, "How much the pieces stray from flying straight out, in percent" );
	with_shade ( polly,
		"px = pos.x + 0.5; py = pos.y + 0.5; sp = p8.y; made = vec(0, 0, 0, 0);"
		"repeat k from 0 to p8.x - 1 {"
		"  a = item(k * 3); b = item(k * 3 + 1); o = item(k * 3 + 2);"
		"  ox = px - a.x; oy = py - a.y; sx = b.x + ox * a.z + oy * a.w; sy = b.y - ox * a.w + oy * a.z;"
		"  lx = sx - o.x; ly = sy - o.y;"
		"  sq = step(0, lx) * step(0, ly) * step(lx, sp) * step(ly, sp);"
		"  inside = mix(mix(sq, sq * step(lx + ly, sp), step(0.5, b.z)), sq * step(sp, lx + ly), step(1.5, b.z));"
		"  found = sample(vec(sx, sy, 0, 0));"
		"  made = mix(made, found + made * (1 - found.w), inside);"
		"}"
		"out = mix(under, made, step(0.5, p8.x));" );
	prepare_named ( "pixel_polly", pixel_polly_prepare );

	kind& waves = catalog_add ( "wave_world", "Wave world", "Simulation", "Simulates water waves spreading from two pulsing producers and draws the water's height as a gray map, ready to displace or light other layers.", wave_world );

	with_number ( waves, "grid_resolution", 96.0f, 16.0f, 256.0f, "Cells across the simulated water" );
	with_number ( waves, "wave_speed", 0.3f, 0.01f, 0.7f, "How fast the waves travel, in cells a step" );
	with_number ( waves, "damping", 5.0f, 0.0f, 100.0f, "How fast the waves die away, in percent a second" );
	with_point ( waves, "producer_1", 30.0f, 50.0f, "First wave source, in percent of width and height" );
	with_point ( waves, "producer_2", 70.0f, 50.0f, "Second wave source, in percent of width and height" );
	with_number ( waves, "amplitude", 1.0f, -100.0f, 100.0f, "Height of the pulses" );
	with_number ( waves, "frequency", 1.0f, 0.0f, 30.0f, "Pulses a second" );
	with_number ( waves, "brightness", 100.0f, 0.0f, 10000.0f, "How strongly height shows as light and dark, in percent" );
	with_shade ( waves,
		"across = p8.x; down = p8.y; gx = (pos.x + 0.5) / size.x * across - 0.5; gy = (pos.y + 0.5) / size.y * down - 0.5;"
		"left = floor(gx); top = floor(gy); u = gx - left; v = gy - top;"
		"x0 = clamp(left, 0, across - 1); x1 = clamp(left + 1, 0, across - 1); y0 = clamp(top, 0, down - 1); y1 = clamp(top + 1, 0, down - 1);"
		"h = item(y0 * across + x0).x * ((1 - u) * (1 - v)) + item(y0 * across + x1).x * (u * (1 - v)) + item(y1 * across + x0).x * ((1 - u) * v) + item(y1 * across + x1).x * (u * v);"
		"g = decode(clamp(vec(0.5, 0.5, 0.5, 0) + h * (p7.x / 100 * 0.5), 0, 1));"
		"out = vec(g.x, g.y, g.z, 1);" );
	prepare_named ( "wave_world", wave_world_prepare );

	kind& strands = catalog_add ( "hair", "Hair", "Simulation", "Grows strands of hair from the layer, colored by the layer or one color, that droop under their weight.", hair );

	with_number ( strands, "length", 40.0f, 1.0f, 2000.0f, "Length of a strand in pixels" );
	with_number ( strands, "thickness", 1.5f, 0.1f, 50.0f, "Width of a strand in pixels" );
	with_number ( strands, "weight", 0.5f, -10.0f, 10.0f, "How much the strands droop" );
	with_number ( strands, "density", 4.0f, 0.0f, 1000.0f, "Strands for every thousand pixels of the frame" );
	with_number ( strands, "hairfall", 10.0f, 0.0f, 100.0f, "Alpha the layer needs for a strand to grow there, in percent" );
	with_number ( strands, "fixed_color", 0.0f, 0.0f, 1.0f, "1 colors every strand with the color below" );
	with_color ( strands, "color", 0x5A3A22, "Strand color when fixed color is on" );
	with_number ( strands, "seed", 1.0f, 0.0f, 100000.0f, "Picks a different arrangement" );
	with_shade ( strands,
		"px = pos.x + 0.5; py = pos.y + 0.5; tile = floor(py / 32) * p8.x + floor(px / 32); head = item(tile); made = vec(0, 0, 0, 0);"
		"repeat k from 0 to head.y - 1 {"
		"  s = item(head.x + k * 2); col = item(head.x + k * 2 + 1);"
		"  ex = s.z - s.x; ey = s.w - s.y; rx = px - s.x; ry = py - s.y;"
		"  t = clamp((rx * ex + ry * ey) / max(ex * ex + ey * ey, 0.000001), 0, 1);"
		"  qx = rx - ex * t; qy = ry - ey * t; cover = clamp(p8.y - sqrt(qx * qx + qy * qy) + 0.5, 0, 1);"
		"  made = col * cover + made * (1 - cover);"
		"}"
		"out = made + under * (1 - made.w);" );
	prepare_named ( "hair", hair_prepare );
}