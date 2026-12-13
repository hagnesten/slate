#include "draw/flow/flow.h"
#include "base/middle/middle.h"
#include "base/math/math.h"

void draw::flow_luma ( const canvas& from, flow_plane& out ) {
	out.width = from.width;
	out.height = from.height;
	out.values.resize ( from.width * from.height );

	for ( int32_t i = 0; i < from.width * from.height; i++ ) {
		const float* pixel = from.rgba.data ( ) + i * 4;

		out.values [ i ] = pixel [ 0 ] * 0.2126f + pixel [ 1 ] * 0.7152f + pixel [ 2 ] * 0.0722f;
	}
}

void draw::flow_shrink ( const flow_plane& from, flow_plane& out ) {
	out.width = base::most ( from.width / 2, 1 );
	out.height = base::most ( from.height / 2, 1 );
	out.values.resize ( out.width * out.height );

	for ( int32_t y = 0; y < out.height; y++ ) {
		for ( int32_t x = 0; x < out.width; x++ ) {
			int32_t x0 = base::least ( x * 2, from.width - 1 );
			int32_t y0 = base::least ( y * 2, from.height - 1 );
			int32_t x1 = base::least ( x0 + 1, from.width - 1 );
			int32_t y1 = base::least ( y0 + 1, from.height - 1 );

			out.values [ y * out.width + x ] = ( from.values [ y0 * from.width + x0 ] + from.values [ y0 * from.width + x1 ] + from.values [ y1 * from.width + x0 ] + from.values [ y1 * from.width + x1 ] ) * 0.25f;
		}
	}
}

float draw::flow_cost ( const flow_plane& a, const flow_plane& b, int32_t ax, int32_t ay, int32_t bx, int32_t by, int32_t size ) {
	float total = 0.0f;

	for ( int32_t y = 0; y < size; y++ ) {
		int32_t row_a = base::clamp ( ay + y, 0, a.height - 1 ) * a.width;
		int32_t row_b = base::clamp ( by + y, 0, b.height - 1 ) * b.width;

		for ( int32_t x = 0; x < size; x++ )
			total += base::absolute ( a.values [ row_a + base::clamp ( ax + x, 0, a.width - 1 ) ] - b.values [ row_b + base::clamp ( bx + x, 0, b.width - 1 ) ] );
	}

	return total;
}

void draw::flow_search ( const flow_plane& a, const flow_plane& b, int32_t size, int32_t reach, int32_t scale, flow_field& field ) {
	for ( int32_t row = 0; row < field.rows; row++ ) {
		for ( int32_t column = 0; column < field.columns; column++ ) {
			float* vector = field.vectors.data ( ) + ( row * field.columns + column ) * 2;
			int32_t ax = column * size;
			int32_t ay = row * size;
			int32_t guess_x = static_cast < int32_t > ( base::round ( vector [ 0 ] / static_cast < float > ( scale ) ) );
			int32_t guess_y = static_cast < int32_t > ( base::round ( vector [ 1 ] / static_cast < float > ( scale ) ) );
			float best = flow_cost ( a, b, ax, ay, ax + guess_x, ay + guess_y, size ) * 0.999f;
			int32_t best_x = guess_x;
			int32_t best_y = guess_y;

			for ( int32_t dy = -reach; dy <= reach; dy++ ) {
				for ( int32_t dx = -reach; dx <= reach; dx++ ) {
					float cost = flow_cost ( a, b, ax, ay, ax + guess_x + dx, ay + guess_y + dy, size );

					if ( cost < best ) {
						best = cost;
						best_x = guess_x + dx;
						best_y = guess_y + dy;
					}
				}
			}

			vector [ 0 ] = static_cast < float > ( best_x * scale );
			vector [ 1 ] = static_cast < float > ( best_y * scale );
		}
	}
}

void draw::flow_smooth ( flow_field& field ) {
	base::list < float > kept = field.vectors;

	for ( int32_t row = 0; row < field.rows; row++ ) {
		for ( int32_t column = 0; column < field.columns; column++ ) {
			int32_t block = row * field.columns + column;

			if ( field.texture [ block ] > 0.02f )
				continue;

			if ( field.change [ block ] < 0.02f ) {
				field.vectors [ block * 2 ] = 0.0f;
				field.vectors [ block * 2 + 1 ] = 0.0f;

				continue;
			}

			for ( int32_t c = 0; c < 2; c++ ) {
				base::list < float > around;

				for ( int32_t dy = -2; dy <= 2; dy++ )
					for ( int32_t dx = -2; dx <= 2; dx++ ) {
						int32_t x = column + dx;
						int32_t y = row + dy;

						if ( x >= 0 && y >= 0 && x < field.columns && y < field.rows && field.texture [ y * field.columns + x ] > 0.02f )
							around.push ( kept [ ( y * field.columns + x ) * 2 + c ] );
					}

				if ( !around.empty ( ) )
					field.vectors [ block * 2 + c ] = base::middle_of ( around );
			}
		}
	}
}

void draw::flow_estimate ( const canvas& a, const canvas& b, flow_field& out ) {
	flow_plane full_a;
	flow_plane full_b;
	flow_plane half_a;
	flow_plane half_b;
	flow_plane quarter_a;
	flow_plane quarter_b;

	flow_luma ( a, full_a );
	flow_luma ( b, full_b );
	flow_shrink ( full_a, half_a );
	flow_shrink ( full_b, half_b );
	flow_shrink ( half_a, quarter_a );
	flow_shrink ( half_b, quarter_b );
	out.columns = base::most ( ( a.width + flow_block - 1 ) / flow_block, 1 );
	out.rows = base::most ( ( a.height + flow_block - 1 ) / flow_block, 1 );
	out.vectors.clear ( );
	out.vectors.resize ( out.columns * out.rows * 2 );

	for ( float& each : out.vectors )
		each = 0.0f;

	out.texture.clear ( );
	out.texture.resize ( out.columns * out.rows );
	out.change.clear ( );
	out.change.resize ( out.columns * out.rows );

	for ( int32_t row = 0; row < out.rows; row++ ) {
		for ( int32_t column = 0; column < out.columns; column++ ) {
			float low = 1e9f;
			float high = -1e9f;

			for ( int32_t y = row * flow_block; y < ( row + 1 ) * flow_block && y < full_a.height; y++ )
				for ( int32_t x = column * flow_block; x < ( column + 1 ) * flow_block && x < full_a.width; x++ ) {
					low = base::least ( low, full_a.values [ y * full_a.width + x ] );
					high = base::most ( high, full_a.values [ y * full_a.width + x ] );
				}

			out.texture [ row * out.columns + column ] = high - low;
			out.change [ row * out.columns + column ] = flow_cost ( full_a, full_b, column * flow_block, row * flow_block, column * flow_block, row * flow_block, flow_block ) / static_cast < float > ( flow_block * flow_block );
		}
	}

	flow_search ( quarter_a, quarter_b, flow_block / 4, flow_reach, 4, out );
	flow_search ( half_a, half_b, flow_block / 2, 1, 2, out );
	flow_search ( full_a, full_b, flow_block, 1, 1, out );
	flow_smooth ( out );
}

void draw::flow_sample ( const flow_field& field, float x, float y, float& vx, float& vy ) {
	float gx = base::clamp ( x / static_cast < float > ( flow_block ) - 0.5f, 0.0f, static_cast < float > ( field.columns - 1 ) );
	float gy = base::clamp ( y / static_cast < float > ( flow_block ) - 0.5f, 0.0f, static_cast < float > ( field.rows - 1 ) );
	int32_t x0 = base::least ( static_cast < int32_t > ( gx ), field.columns - 1 );
	int32_t y0 = base::least ( static_cast < int32_t > ( gy ), field.rows - 1 );
	int32_t x1 = base::least ( x0 + 1, field.columns - 1 );
	int32_t y1 = base::least ( y0 + 1, field.rows - 1 );
	float fx = gx - static_cast < float > ( x0 );
	float fy = gy - static_cast < float > ( y0 );
	const float* v = field.vectors.data ( );

	vx = base::mix ( base::mix ( v [ ( y0 * field.columns + x0 ) * 2 ], v [ ( y0 * field.columns + x1 ) * 2 ], fx ), base::mix ( v [ ( y1 * field.columns + x0 ) * 2 ], v [ ( y1 * field.columns + x1 ) * 2 ], fx ), fy );
	vy = base::mix ( base::mix ( v [ ( y0 * field.columns + x0 ) * 2 + 1 ], v [ ( y0 * field.columns + x1 ) * 2 + 1 ], fx ), base::mix ( v [ ( y1 * field.columns + x0 ) * 2 + 1 ], v [ ( y1 * field.columns + x1 ) * 2 + 1 ], fx ), fy );
}

void draw::flow_blend ( const canvas& a, const canvas& b, const flow_field& field, float t, canvas& out ) {
	canvas_size ( out, a.width, a.height );

	for ( int32_t y = 0; y < a.height; y++ ) {
		for ( int32_t x = 0; x < a.width; x++ ) {
			float vx = 0.0f;
			float vy = 0.0f;
			float from [ 4 ];
			float to [ 4 ];
			float* pixel = out.rgba.data ( ) + ( y * a.width + x ) * 4;

			flow_sample ( field, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, vx, vy );
			canvas_sample ( a, static_cast < float > ( x ) - t * vx, static_cast < float > ( y ) - t * vy, from );
			canvas_sample ( b, static_cast < float > ( x ) + ( 1.0f - t ) * vx, static_cast < float > ( y ) + ( 1.0f - t ) * vy, to );

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = from [ c ] + ( to [ c ] - from [ c ] ) * t;
		}
	}
}