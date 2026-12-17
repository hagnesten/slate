#include "fx/upscales/upscales.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::catmull_weights ( float t, float* out ) {
	out [ 0 ] = ( -t * t * t + 2.0f * t * t - t ) * 0.5f;
	out [ 1 ] = ( 3.0f * t * t * t - 5.0f * t * t + 2.0f ) * 0.5f;
	out [ 2 ] = ( -3.0f * t * t * t + 4.0f * t * t + t ) * 0.5f;
	out [ 3 ] = ( t * t * t - t * t ) * 0.5f;
}

void fx::catmull_sample ( const draw::canvas& from, float x, float y, float* out ) {
	float sx = x - 0.5f;
	float sy = y - 0.5f;
	float left = base::floor ( sx );
	float top = base::floor ( sy );
	float across [ 4 ];
	float down [ 4 ];
	int32_t x1 = static_cast < int32_t > ( left );
	int32_t y1 = static_cast < int32_t > ( top );

	catmull_weights ( sx - left, across );
	catmull_weights ( sy - top, down );

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = 0.0f;

	for ( int32_t j = 0; j < 4; j++ ) {
		float row [ 4 ] = { };

		for ( int32_t i = 0; i < 4; i++ ) {
			int32_t px = x1 - 1 + i;
			int32_t py = y1 - 1 + j;

			if ( px < 0 || py < 0 || px >= from.width || py >= from.height )
				continue;

			for ( int32_t c = 0; c < 4; c++ )
				row [ c ] += from.rgba [ ( py * from.width + px ) * 4 + c ] * across [ i ];
		}

		for ( int32_t c = 0; c < 4; c++ )
			out [ c ] += row [ c ] * down [ j ];
	}
}

void fx::detail_upscale ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	const int32_t ring [ 8 ] [ 2 ] = { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } };
	int32_t width = picture.width;
	int32_t height = picture.height;
	float scale = base::most ( values [ 0 ] [ 0 ] / 100.0f, 0.01f );
	float detail = values [ 1 ] [ 0 ] / 50.0f;
	float calm = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float cx = static_cast < float > ( width ) * values [ 3 ] [ 0 ] / 100.0f;
	float cy = static_cast < float > ( height ) * values [ 3 ] [ 1 ] / 100.0f;
	draw::canvas smooth;
	draw::canvas grown;

	copy_canvas ( picture, smooth );
	copy_canvas ( picture, grown );

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			for ( int32_t c = 0; c < 4; c++ ) {
				float sum = 0.0f;

				for ( const int32_t* step : ring ) {
					int32_t px = x + step [ 0 ];
					int32_t py = y + step [ 1 ];

					sum += px >= 0 && py >= 0 && px < width && py < height ? picture.rgba [ ( py * width + px ) * 4 + c ] : 0.0f;
				}

				smooth.rgba [ ( y * width + x ) * 4 + c ] = ( picture.rgba [ ( y * width + x ) * 4 + c ] + sum * calm ) / ( 1.0f + 8.0f * calm );
			}
		}
	}

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float* pixel = grown.rgba.data ( ) + ( y * width + x ) * 4;
			float found [ 4 ];

			catmull_sample ( smooth, cx + ( static_cast < float > ( x ) + 0.5f - cx ) / scale, cy + ( static_cast < float > ( y ) + 0.5f - cy ) / scale, found );

			float alpha = base::clamp ( found [ 3 ], 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::clamp ( found [ c ], 0.0f, alpha );

			pixel [ 3 ] = alpha;
		}
	}

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float made [ 4 ];
			float* out = picture.rgba.data ( ) + ( y * width + x ) * 4;

			for ( int32_t c = 0; c < 4; c++ ) {
				float sum = 0.0f;
				float own = grown.rgba [ ( y * width + x ) * 4 + c ];

				for ( const int32_t* step : ring ) {
					int32_t px = base::clamp ( x + step [ 0 ], 0, width - 1 );
					int32_t py = base::clamp ( y + step [ 1 ], 0, height - 1 );

					sum += grown.rgba [ ( py * width + px ) * 4 + c ];
				}

				made [ c ] = own + ( own - sum / 8.0f ) * detail;
			}

			float alpha = base::clamp ( made [ 3 ], 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				out [ c ] = base::clamp ( made [ c ], 0.0f, alpha );

			out [ 3 ] = alpha;
		}
	}
}

void fx::upscales_add ( ) {
	kind& up = catalog_add ( "detail_upscale", "Detail-preserving upscale", "Distort", "Enlarges the picture with a sharp cubic filter and restores fine detail, so a small source holds up at a larger size.", detail_upscale );

	with_number ( up, "scale", 200.0f, 1.0f, 1000.0f, "Enlargement in percent" );
	with_number ( up, "detail", 50.0f, 0.0f, 100.0f, "How much fine detail is brought back, in percent" );
	with_number ( up, "reduce_noise", 0.0f, 0.0f, 100.0f, "Smooths the source before it is enlarged, in percent" );
	with_point ( up, "center", 50.0f, 50.0f, "Point the picture grows from, in percent of width and height" );
	with_shade ( up,
		"k = clamp(p2.x / 100, 0, 1);"
		"n = fetch(in1, -1, -1) + fetch(in1, 0, -1) + fetch(in1, 1, -1) + fetch(in1, -1, 0) + fetch(in1, 1, 0) + fetch(in1, -1, 1) + fetch(in1, 0, 1) + fetch(in1, 1, 1);"
		"out = (in1 + n * k) / (1 + 8 * k);"
		"---"
		"s = max(p0.x / 100, 0.01); cx = size.x * p3.x / 100; cy = size.y * p3.y / 100;"
		"sx = cx + (pos.x + 0.5 - cx) / s - 0.5; sy = cy + (pos.y + 0.5 - cy) / s - 0.5;"
		"x1 = floor(sx); y1 = floor(sy); t = sx - x1; u = sy - y1;"
		"wx = vec((-t * t * t + 2 * t * t - t) * 0.5, (3 * t * t * t - 5 * t * t + 2) * 0.5, (-3 * t * t * t + 4 * t * t + t) * 0.5, (t * t * t - t * t) * 0.5);"
		"wy = vec((-u * u * u + 2 * u * u - u) * 0.5, (3 * u * u * u - 5 * u * u + 2) * 0.5, (-3 * u * u * u + 4 * u * u + u) * 0.5, (u * u * u - u * u) * 0.5);"
		"ox = x1 - pos.x; oy = y1 - pos.y;"
		"r0 = fetch(in0, ox - 1, oy - 1) * wx.x + fetch(in0, ox, oy - 1) * wx.y + fetch(in0, ox + 1, oy - 1) * wx.z + fetch(in0, ox + 2, oy - 1) * wx.w;"
		"r1 = fetch(in0, ox - 1, oy) * wx.x + fetch(in0, ox, oy) * wx.y + fetch(in0, ox + 1, oy) * wx.z + fetch(in0, ox + 2, oy) * wx.w;"
		"r2 = fetch(in0, ox - 1, oy + 1) * wx.x + fetch(in0, ox, oy + 1) * wx.y + fetch(in0, ox + 1, oy + 1) * wx.z + fetch(in0, ox + 2, oy + 1) * wx.w;"
		"r3 = fetch(in0, ox - 1, oy + 2) * wx.x + fetch(in0, ox, oy + 2) * wx.y + fetch(in0, ox + 1, oy + 2) * wx.z + fetch(in0, ox + 2, oy + 2) * wx.w;"
		"v = r0 * wy.x + r1 * wy.y + r2 * wy.z + r3 * wy.w;"
		"a = clamp(v.w, 0, 1); out = vec(clamp(v.x, 0, a), clamp(v.y, 0, a), clamp(v.z, 0, a), a);"
		"---"
		"n = fetch_edge(in0, -1, -1) + fetch_edge(in0, 0, -1) + fetch_edge(in0, 1, -1) + fetch_edge(in0, -1, 0) + fetch_edge(in0, 1, 0) + fetch_edge(in0, -1, 1) + fetch_edge(in0, 0, 1) + fetch_edge(in0, 1, 1);"
		"v = under + (under - n / 8) * (p1.x / 50);"
		"a = clamp(v.w, 0, 1); out = vec(clamp(v.x, 0, a), clamp(v.y, 0, a), clamp(v.z, 0, a), a);" );
}