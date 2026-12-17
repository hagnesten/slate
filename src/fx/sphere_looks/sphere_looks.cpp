#include "fx/sphere_looks/sphere_looks.h"
#include "fx/spheres/spheres.h"
#include "fx/directed_blurs/directed_blurs.h"
#include "fx/blend_picks/blend_picks.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::sphere_rows ( int32_t width, int32_t height, float reach, int32_t cap, base::list < float >& table ) {
	for ( int32_t y = 0; y < height; y++ ) {
		float lat = ( 0.5f - ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( height ) ) * base::pi;
		float wide = reach / base::most ( base::cosine ( lat ), 0.02f );
		int32_t r = base::clamp ( static_cast < int32_t > ( base::least ( wide, 1000000.0f ) + 0.5f ), 0, base::most ( cap, 0 ) );

		table.push ( static_cast < float > ( r ) );
		table.push ( 0.0f );
		table.push ( 0.0f );
		table.push ( 0.0f );
	}
}

void fx::sphere_box_rows ( draw::canvas& picture, const base::list < float >& table ) {
	base::list < float > line;
	int32_t width = picture.width;

	line.resize ( width * 4 );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		int32_t r = static_cast < int32_t > ( table [ y * 4 ] );
		float* row = picture.rgba.data ( ) + y * width * 4;
		float sum [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float count = static_cast < float > ( r * 2 + 1 );

		if ( r <= 0 )
			continue;

		for ( int32_t i = 0; i < width * 4; i++ )
			line [ i ] = row [ i ];

		for ( int32_t k = -r; k <= r; k++ ) {
			int32_t at = ( ( k % width ) + width ) % width;

			for ( int32_t c = 0; c < 4; c++ )
				sum [ c ] += line [ at * 4 + c ];
		}

		for ( int32_t x = 0; x < width; x++ ) {
			int32_t in = ( ( ( x + r + 1 ) % width ) + width ) % width;
			int32_t out = ( ( ( x - r ) % width ) + width ) % width;

			for ( int32_t c = 0; c < 4; c++ ) {
				row [ x * 4 + c ] = sum [ c ] / count;
				sum [ c ] += line [ in * 4 + c ] - line [ out * 4 + c ];
			}
		}
	}
}

void fx::sphere_box_columns ( draw::canvas& picture, int32_t reach ) {
	base::list < float > line;
	int32_t height = picture.height;
	float count = static_cast < float > ( reach * 2 + 1 );

	if ( reach <= 0 || height <= 0 )
		return;

	line.resize ( height * 4 );

	for ( int32_t x = 0; x < picture.width; x++ ) {
		float sum [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

		for ( int32_t y = 0; y < height; y++ )
			for ( int32_t c = 0; c < 4; c++ )
				line [ y * 4 + c ] = picture.rgba [ ( y * picture.width + x ) * 4 + c ];

		for ( int32_t k = -reach; k <= reach; k++ ) {
			int32_t at = base::clamp ( k, 0, height - 1 );

			for ( int32_t c = 0; c < 4; c++ )
				sum [ c ] += line [ at * 4 + c ];
		}

		for ( int32_t y = 0; y < height; y++ ) {
			int32_t in = base::clamp ( y + reach + 1, 0, height - 1 );
			int32_t out = base::clamp ( y - reach, 0, height - 1 );

			for ( int32_t c = 0; c < 4; c++ ) {
				picture.rgba [ ( y * picture.width + x ) * 4 + c ] = sum [ c ] / count;
				sum [ c ] += line [ in * 4 + c ] - line [ out * 4 + c ];
			}
		}
	}
}

void fx::sphere_blur ( draw::canvas& picture, const base::list < float >& table, int32_t reach ) {
	for ( int32_t pass = 0; pass < 3; pass++ )
		sphere_box_rows ( picture, table );

	for ( int32_t pass = 0; pass < 3; pass++ )
		sphere_box_columns ( picture, reach );
}

void fx::sphere_blur_text ( base::writer& out, const char* first ) {
	for ( int32_t pass = 0; pass < 3; pass++ ) {
		if ( out.size ( ) > 0 )
			out.add ( "---" );

		out.add ( "row = item(pos.y); r = row.x; sum = 0; repeat k from -r to r { c = pos.x + k; c = c - size.x * floor(c / size.x); sum = sum + fetch_edge(" ).add ( pass == 0 ? first : "in0" ).add ( ", c - pos.x, 0); } out = sum / (2 * r + 1);" );
	}

	for ( int32_t pass = 0; pass < 3; pass++ )
		out.add ( "---r = p8.x; sum = 0; repeat k from -r to r { sum = sum + fetch_edge(in0, 0, k); } out = sum / (2 * r + 1);" );
}

void fx::sphere_blur_prepare_at ( const draw::canvas& picture, float radius, float* extra, base::list < float >& table ) {
	float r = base::most ( radius, 0.0f );

	extra [ 0 ] = static_cast < float > ( blur_reach ( r ) );
	sphere_rows ( picture.width, picture.height, r * 0.6f, picture.width, table );
}

void fx::vr_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float extra [ 24 ] = { };

	sphere_blur_prepare_at ( picture, values [ 0 ] [ 0 ], extra, table );
	sphere_blur ( picture, table, static_cast < int32_t > ( extra [ 0 ] ) );
}

void fx::vr_blur_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	sphere_blur_prepare_at ( picture, values [ 0 ] [ 0 ], extra, table );
}

void fx::vr_sharpen ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas soft;
	float extra [ 24 ] = { };
	float amount = values [ 0 ] [ 0 ] / 100.0f;

	sphere_blur_prepare_at ( picture, values [ 1 ] [ 0 ], extra, table );
	copy_canvas ( picture, soft );
	sphere_blur ( soft, table, static_cast < int32_t > ( extra [ 0 ] ) );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* blurred = soft.rgba.data ( ) + i * 4;
		float alpha = pixel [ 3 ];

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = base::clamp ( pixel [ c ] + ( pixel [ c ] - blurred [ c ] ) * amount, 0.0f, alpha );
	}
}

void fx::vr_sharpen_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	sphere_blur_prepare_at ( picture, values [ 1 ] [ 0 ], extra, table );
}

float fx::glow_keep ( const float* pixel, float threshold ) {
	float alpha = base::most ( pixel [ 3 ], 0.00000001f );
	float lum = draw::to_encoded ( pixel [ 0 ] / alpha ) * 0.2126f + draw::to_encoded ( pixel [ 1 ] / alpha ) * 0.7152f + draw::to_encoded ( pixel [ 2 ] / alpha ) * 0.0722f;

	return base::clamp ( ( lum - threshold ) * 20.0f, 0.0f, 1.0f );
}

void fx::vr_glow ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas bright;
	float extra [ 24 ] = { };
	float tint [ 3 ];
	float saturation = values [ 3 ] [ 0 ] / 100.0f;
	float strength = values [ 2 ] [ 0 ] / 100.0f;
	bool tinted = values [ 4 ] [ 0 ] >= 0.5f;

	plain_color ( values [ 5 ], tint );
	sphere_blur_prepare_at ( picture, values [ 1 ] [ 0 ], extra, table );
	copy_canvas ( picture, bright );

	for ( int32_t i = 0; i < bright.width * bright.height; i++ ) {
		float* pixel = bright.rgba.data ( ) + i * 4;
		float keep = glow_keep ( pixel, values [ 0 ] [ 0 ] / 100.0f );

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= keep;
	}

	sphere_blur ( bright, table, static_cast < int32_t > ( extra [ 0 ] ) );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* glow = bright.rgba.data ( ) + i * 4;
		float gray = glow [ 0 ] * 0.2126f + glow [ 1 ] * 0.7152f + glow [ 2 ] * 0.0722f;
		float made [ 3 ];

		for ( int32_t c = 0; c < 3; c++ ) {
			float shade = base::most ( gray + ( glow [ c ] - gray ) * saturation, 0.0f );

			made [ c ] = base::least ( pixel [ c ] + ( tinted ? gray * tint [ c ] : shade ) * strength, 1.0f );
		}

		pixel [ 3 ] = base::most ( pixel [ 3 ], base::most ( made [ 0 ], base::most ( made [ 1 ], made [ 2 ] ) ) );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = made [ c ];
	}
}

void fx::vr_glow_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	sphere_blur_prepare_at ( picture, values [ 1 ] [ 0 ], extra, table );
}

void fx::denoise_rows ( const draw::canvas& picture, float radius, float* extra, base::list < float >& table ) {
	int32_t reach = base::clamp ( static_cast < int32_t > ( base::floor ( radius + 0.5f ) ), 0, 10 );

	extra [ 0 ] = static_cast < float > ( reach );
	sphere_rows ( picture.width, picture.height, static_cast < float > ( reach ), base::least ( reach * 3, ( picture.width - 1 ) / 2 ), table );
}

void fx::vr_denoise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas source;
	float extra [ 24 ] = { };
	float sigma = base::clamp ( values [ 0 ] [ 0 ], 0.0f, 100.0f ) / 100.0f * 0.2f;
	float sharp = 1.0f / base::most ( sigma * sigma, 0.000001f );
	int32_t width = picture.width;

	denoise_rows ( picture, values [ 1 ] [ 0 ], extra, table );
	copy_canvas ( picture, source );

	int32_t ry = static_cast < int32_t > ( extra [ 0 ] );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		int32_t rx = static_cast < int32_t > ( table [ y * 4 ] );

		for ( int32_t x = 0; x < width; x++ ) {
			const float* center = source.rgba.data ( ) + ( y * width + x ) * 4;
			float sum [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
			float total = 0.0f;

			for ( int32_t j = -ry; j <= ry; j++ ) {
				int32_t row = base::clamp ( y + j, 0, picture.height - 1 );

				for ( int32_t i = -rx; i <= rx; i++ ) {
					int32_t col = ( ( ( x + i ) % width ) + width ) % width;
					const float* other = source.rgba.data ( ) + ( row * width + col ) * 4;
					float distance = 0.0f;

					for ( int32_t c = 0; c < 4; c++ )
						distance += ( other [ c ] - center [ c ] ) * ( other [ c ] - center [ c ] );

					float weight = base::exponent ( base::most ( -distance * sharp, -126.0f ) * 0.6931472f );

					for ( int32_t c = 0; c < 4; c++ )
						sum [ c ] += other [ c ] * weight;

					total += weight;
				}
			}

			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * width + x ) * 4 + c ] = sum [ c ] / total;
		}
	}
}

void fx::vr_denoise_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float sigma = base::clamp ( values [ 0 ] [ 0 ], 0.0f, 100.0f ) / 100.0f * 0.2f;

	denoise_rows ( picture, values [ 1 ] [ 0 ], extra, table );
	extra [ 1 ] = 1.0f / base::most ( sigma * sigma, 0.000001f );
}

void fx::sphere_point ( const draw::canvas& picture, const float* point, float* out ) {
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );

	sphere_direction ( point [ 0 ] / 100.0f * width, point [ 1 ] / 100.0f * height, width, height, out );
}

void fx::vr_chromatic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float center [ 3 ];
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	float reach = base::clamp ( values [ 4 ] [ 0 ], 1.0f, 180.0f ) * base::pi / 180.0f;
	bool reverse = values [ 5 ] [ 0 ] >= 0.5f;

	sphere_point ( picture, values [ 3 ], center );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float d [ 3 ];
			float side [ 3 ];
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			sphere_direction ( static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, width, height, d );

			float along = d [ 0 ] * center [ 0 ] + d [ 1 ] * center [ 1 ] + d [ 2 ] * center [ 2 ];

			for ( int32_t k = 0; k < 3; k++ )
				side [ k ] = d [ k ] - center [ k ] * along;

			float apart = base::root ( side [ 0 ] * side [ 0 ] + side [ 1 ] * side [ 1 ] + side [ 2 ] * side [ 2 ] );
			float theta = base::angle_of ( apart, along );
			float fall = base::clamp ( theta / reach, 0.0f, 1.0f );
			float alpha = 0.0f;

			fall = reverse ? 1.0f - fall : fall;

			for ( int32_t k = 0; k < 3; k++ )
				side [ k ] /= base::most ( apart, 0.0000001f );

			for ( int32_t channel = 0; channel < 3; channel++ ) {
				float turned = theta * ( 1.0f - values [ channel ] [ 0 ] / 100.0f * fall );
				float e [ 3 ];
				float spot [ 2 ];
				float got [ 4 ];

				for ( int32_t k = 0; k < 3; k++ )
					e [ k ] = center [ k ] * base::cosine ( turned ) + side [ k ] * base::sine ( turned );

				sphere_coords ( e, width, height, spot );
				sphere_sample ( source, spot [ 0 ], spot [ 1 ], got );
				out [ channel ] = got [ channel ];
				alpha = base::most ( alpha, got [ 3 ] );
			}

			out [ 3 ] = alpha;
		}
	}
}

void fx::vr_chromatic_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	sphere_point ( picture, values [ 3 ], extra );
	extra [ 3 ] = 0.0f;
}

void fx::vr_color_gradients ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float centers [ 3 ] [ 3 ];
	float colors [ 3 ] [ 3 ];
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	float power = base::clamp ( values [ 6 ] [ 0 ], 0.5f, 10.0f );
	float opacity = base::clamp ( values [ 7 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	for ( int32_t i = 0; i < 3; i++ ) {
		sphere_point ( picture, values [ i * 2 ], centers [ i ] );
		plain_color ( values [ i * 2 + 1 ], colors [ i ] );
	}

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float d [ 3 ];
			float mixed [ 3 ] = { 0.0f, 0.0f, 0.0f };
			float total = 0.0f;
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			sphere_direction ( static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, width, height, d );

			for ( int32_t i = 0; i < 3; i++ ) {
				float along = d [ 0 ] * centers [ i ] [ 0 ] + d [ 1 ] * centers [ i ] [ 1 ] + d [ 2 ] * centers [ i ] [ 2 ];
				float side = 0.0f;

				for ( int32_t k = 0; k < 3; k++ )
					side += ( d [ k ] - centers [ i ] [ k ] * along ) * ( d [ k ] - centers [ i ] [ k ] * along );

				float weight = 1.0f / base::power ( base::most ( base::angle_of ( base::root ( side ), along ), 0.001f ), power );

				for ( int32_t c = 0; c < 3; c++ )
					mixed [ c ] += colors [ i ] [ c ] * weight;

				total += weight;
			}

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( pixel [ c ], mixed [ c ] / total * pixel [ 3 ], opacity );
		}
	}
}

void fx::vr_color_gradients_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	for ( int32_t i = 0; i < 3; i++ ) {
		sphere_point ( picture, values [ i * 2 ], extra + i * 4 );
		extra [ i * 4 + 3 ] = 0.0f;
	}
}

void fx::vr_digital_glitch ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	float amp = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float bands = base::clamp ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ), 1.0f, 512.0f );
	uint32_t tick = static_cast < uint32_t > ( static_cast < int32_t > ( base::floor ( static_cast < float > ( when.time ) * values [ 6 ] [ 0 ] ) ) );
	uint32_t seed = static_cast < uint32_t > ( static_cast < int32_t > ( base::floor ( values [ 7 ] [ 0 ] ) ) );
	float cols = base::most ( base::floor ( width * bands / height + 0.5f ), 1.0f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float py = static_cast < float > ( y );
		float band = base::floor ( py * bands / height + 0.00001f );
		uint32_t row = static_cast < uint32_t > ( band );
		float torn = noise_at ( row, tick, seed + 17u ) >= 1.0f - amp * 0.6f ? 1.0f : 0.0f;
		float shift = ( noise_at ( row, tick, seed ) - 0.5f ) * 2.0f * ( values [ 1 ] [ 0 ] / 100.0f ) * width * amp * torn;
		float split = values [ 3 ] [ 0 ] * amp * ( 1.0f + torn );
		float scan = 1.0f - values [ 5 ] [ 0 ] / 100.0f * amp * ( py - 2.0f * base::floor ( py * 0.5f ) );

		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x );
			float cx = base::floor ( px * cols / width + 0.00001f );
			uint32_t cell = static_cast < uint32_t > ( cx + 4096.0f * band );
			float block = noise_at ( cell, tick, seed + 29u ) >= 1.0f - values [ 4 ] [ 0 ] / 100.0f * amp ? 1.0f : 0.0f;
			float moved = ( noise_at ( cell, tick, seed + 31u ) - 0.5f ) * width * 0.5f * block;
			float at = px + 0.5f - shift - moved;
			float red [ 4 ];
			float green [ 4 ];
			float blue [ 4 ];
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			sphere_sample ( source, at + split, py + 0.5f, red );
			sphere_sample ( source, at, py + 0.5f, green );
			sphere_sample ( source, at - split, py + 0.5f, blue );

			float made [ 3 ] = { red [ 0 ], green [ 1 ], blue [ 2 ] };
			float alpha = base::most ( green [ 3 ], base::most ( red [ 3 ], blue [ 3 ] ) );

			for ( int32_t c = 0; c < 3; c++ )
				out [ c ] = base::mix ( made [ c ], made [ ( c + 1 ) % 3 ], block ) * scan;

			out [ 3 ] = alpha;
		}
	}
}

float fx::sphere_noise_value ( const float values [ param_room ] [ 4 ], const float* d, float reach ) {
	float type = base::clamp ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ), 0.0f, 3.0f );
	int32_t layers = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 4 ] [ 0 ] + 0.5f ), 1.0f, 10.0f ) );
	float evolution = values [ 5 ] [ 0 ] / 360.0f + 200.0f;
	float first = base::floor ( evolution );
	float part = evolution - first;
	float ease = part * part * ( 3.0f - 2.0f * part );
	uint32_t slice = static_cast < uint32_t > ( first );
	float x = d [ 0 ] * reach;
	float y = d [ 1 ] * reach;
	float z = d [ 2 ] * reach;
	float turbulent = type >= 0.5f ? 1.0f : 0.0f;
	float sharp = type >= 1.5f && type < 2.5f ? 1.0f : 0.0f;
	float dynamic = type >= 2.5f ? 1.0f : 0.0f;
	float sum = 0.0f;
	float total = 0.0f;
	float weight = 0.5f;
	float last = 0.0f;

	for ( int32_t i = 0; i < layers; i++ ) {
		float wrapped = z - 1024.0f * base::floor ( z / 1024.0f );
		uint32_t seed = 3u + static_cast < uint32_t > ( i ) * 101u + slice * 15731u;
		float n = base::mix ( noise_smooth ( x + last * dynamic, y + last * dynamic, wrapped, seed ), noise_smooth ( x + last * dynamic, y + last * dynamic, wrapped, seed + 15731u ), ease );
		float ridge = base::absolute ( n * 2.0f - 1.0f );
		float made = base::mix ( n, base::mix ( ridge * ridge, ridge, sharp ), turbulent );

		sum += made * weight;
		total += weight;
		last = made * 0.75f;
		weight *= 0.5f;
		x *= 2.0f;
		y *= 2.0f;
		z *= 2.0f;
	}

	float level = base::clamp ( ( sum / total - 0.5f ) * values [ 1 ] [ 0 ] / 100.0f + 0.5f + values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	return values [ 7 ] [ 0 ] >= 0.5f ? 1.0f - level : level;
}

void fx::vr_fractal_noise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float extra [ 24 ] = { };
	base::list < float > table;
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );

	vr_fractal_noise_prepare ( picture, values, when, extra, table );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float d [ 3 ];
			float e [ 3 ];
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			sphere_direction ( static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, width, height, d );

			for ( int32_t r = 0; r < 3; r++ )
				e [ r ] = extra [ r * 4 ] * d [ 0 ] + extra [ r * 4 + 1 ] * d [ 1 ] + extra [ r * 4 + 2 ] * d [ 2 ];

			float gray = draw::to_linear ( sphere_noise_value ( values, e, extra [ 12 ] ) );

			pixel [ 0 ] = gray;
			pixel [ 1 ] = gray;
			pixel [ 2 ] = gray;
			pixel [ 3 ] = 1.0f;
		}
	}
}

void fx::vr_fractal_noise_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	sphere_turn_pack ( ( values [ 6 ] [ 0 ] - 50.0f ) / 100.0f * 360.0f, ( values [ 6 ] [ 1 ] - 50.0f ) / 100.0f * 180.0f, 0.0f, false, extra );
	extra [ 12 ] = static_cast < float > ( picture.width ) / ( 2.0f * base::pi ) / base::most ( values [ 3 ] [ 0 ], 1.0f );
}

void fx::sphere_looks_add ( ) {
	base::writer& soft = sphere_text ( );

	sphere_blur_text ( soft, "in1" );

	kind& blur = catalog_add ( "vr_blur", "VR blur", "Immersive Video", "Blurs a 360 degree equirectangular picture evenly on the sphere, wider toward the poles and wrapping across the seam, in pixels at the horizon.", vr_blur );

	with_number ( blur, "blur_amount", 20.0f, 0.0f, 1000.0f, "Blur radius at the horizon, in pixels" );
	with_shade ( blur, soft.get ( ) );
	prepare_named ( "vr_blur", vr_blur_prepare );

	base::writer& crisp = sphere_text ( );

	sphere_blur_text ( crisp, "in1" );
	crisp.add ( "---e = in1 + (in1 - under) * (p0.x / 100); a = in1.w; out = vec(clamp(e.x, 0, a), clamp(e.y, 0, a), clamp(e.z, 0, a), a);" );

	kind& sharpen = catalog_add ( "vr_sharpen", "VR sharpen", "Immersive Video", "Sharpens a 360 degree equirectangular picture evenly on the sphere, with no seam at the edges, using a radius in pixels at the horizon.", vr_sharpen );

	with_number ( sharpen, "sharpen_amount", 100.0f, 0.0f, 500.0f, "Strength in percent" );
	with_number ( sharpen, "radius", 3.0f, 0.0f, 100.0f, "Size of the detail to bring out, in pixels at the horizon" );
	with_shade ( sharpen, crisp.get ( ) );
	prepare_named ( "vr_sharpen", vr_sharpen_prepare );

	base::writer& shine = sphere_text ( );

	shine.add ( "a = under.w; s = encode(under / max(a, 0.00000001)); lum = dot3(s, vec(0.2126, 0.7152, 0.0722, 0)); out = under * clamp((lum - p0.x / 100) * 20, 0, 1);" );
	sphere_blur_text ( shine, "in0" );
	shine.add ( "---g = under; gray = dot3(g, vec(0.2126, 0.7152, 0.0722, 0)); tint = decode(p5); sat = p3.x / 100;" );
	shine.add ( "shade = vec(max(gray + (g.x - gray) * sat, 0), max(gray + (g.y - gray) * sat, 0), max(gray + (g.z - gray) * sat, 0), 0);" );
	shine.add ( "shade = mix(shade, vec(gray * tint.x, gray * tint.y, gray * tint.z, 0), step(0.5, p4.x)) * (p2.x / 100);" );
	shine.add ( "r = min(in1.x + shade.x, 1); gg = min(in1.y + shade.y, 1); b = min(in1.z + shade.z, 1);" );
	shine.add ( "out = vec(r, gg, b, max(in1.w, max(r, max(gg, b))));" );

	kind& glow = catalog_add ( "vr_glow", "VR glow", "Immersive Video", "Makes the bright parts of a 360 degree equirectangular picture glow, spread evenly on the sphere and across the seam, in pixels at the horizon.", vr_glow );

	with_number ( glow, "luminance_threshold", 70.0f, 0.0f, 100.0f, "Brightness above which parts glow, in percent" );
	with_number ( glow, "glow_radius", 30.0f, 0.0f, 1000.0f, "Spread of the glow, in pixels at the horizon" );
	with_number ( glow, "glow_brightness", 100.0f, 0.0f, 1000.0f, "Strength of the glow, in percent" );
	with_number ( glow, "glow_saturation", 100.0f, 0.0f, 300.0f, "Color of the glow, from gray at 0 to extra vivid, in percent" );
	with_number ( glow, "use_tint_color", 0.0f, 0.0f, 1.0f, "1 colors the glow with the tint color" );
	with_color ( glow, "tint_color", 0xFFB04A, "Color of the glow when the tint is on" );
	with_shade ( glow, shine.get ( ) );
	prepare_named ( "vr_glow", vr_glow_prepare );

	kind& quiet = catalog_add ( "vr_denoise", "VR de-noise", "Immersive Video", "Smooths noise and grain in a 360 degree equirectangular picture while keeping edges, wider toward the poles and across the seam, in pixels at the horizon.", vr_denoise );

	with_number ( quiet, "denoise_level", 40.0f, 0.0f, 100.0f, "How different a neighbor may be and still be averaged in, in percent" );
	with_number ( quiet, "radius", 2.0f, 0.0f, 10.0f, "Size of the area averaged, in pixels at the horizon" );
	with_shade ( quiet,
		"ry = p8.x; row = item(pos.y); rx = row.x; k = p8.y; sum = 0; total = 0;"
		"repeat j from -ry to ry {"
		"  repeat i from -rx to rx {"
		"    c = pos.x + i; c = c - size.x * floor(c / size.x); s = fetch_edge(in1, c - pos.x, j); e = s - in1;"
		"    wt = exp2(max(-dot(e, e) * k, -126)); sum = sum + s * wt; total = total + wt;"
		"  }"
		"}"
		"out = sum / total;" );
	prepare_named ( "vr_denoise", vr_denoise_prepare );

	base::writer& fringe = sphere_text ( );
	const char* const fetched [ 3 ] = { "ra", "ga", "ba" };
	const char* const placed [ 3 ] = { "ca", "cb", "cc" };
	const char* const amounts [ 3 ] = { "p0.x", "p1.x", "p2.x" };

	sphere_dir_text ( fringe, "d" );
	fringe.add ( "c = p8; dt = dot3(d, c); w = d - c * dt; s = sqrt(dot3(w, w)); th = angle(vec(s, dt, 0, 0)); t = w / max(s, 0.0000001);" );
	fringe.add ( "f = clamp(th / (clamp(p4.x, 1, 180) * 3.14159265 / 180), 0, 1); f = mix(f, 1 - f, step(0.5, p5.x));" );

	for ( int32_t channel = 0; channel < 3; channel++ ) {
		base::writer x;
		base::writer y;

		fringe.add ( "ts = th * (1 - " ).add ( amounts [ channel ] ).add ( " / 100 * f); e = c * cos(ts) + t * sin(ts);" );
		sphere_coords_text ( fringe, placed [ channel ], "e" );
		x.add ( placed [ channel ] ).add ( "x" );
		y.add ( placed [ channel ] ).add ( "y" );
		sphere_fetch_text ( fringe, fetched [ channel ], x.get ( ), y.get ( ), "in1" );
	}

	fringe.add ( "out = vec(ra.x, ga.y, ba.z, max(ra.w, max(ga.w, ba.w)));" );

	kind& chromatic = catalog_add ( "vr_chromatic", "VR chromatic aberrations", "Immersive Video", "Splits the red, green and blue of a 360 degree equirectangular picture around a center on the sphere, like a lens, with a falloff and no seam.", vr_chromatic );

	with_number ( chromatic, "aberration_red", 2.0f, -50.0f, 50.0f, "How far red spreads out from the center, in percent" );
	with_number ( chromatic, "aberration_green", 0.0f, -50.0f, 50.0f, "How far green spreads out from the center, in percent" );
	with_number ( chromatic, "aberration_blue", -2.0f, -50.0f, 50.0f, "How far blue spreads out from the center, in percent" );
	with_point ( chromatic, "center_point", 50.0f, 50.0f, "Center of the effect, in percent of width and height" );
	with_number ( chromatic, "falloff_distance", 90.0f, 1.0f, 180.0f, "Angle from the center where the effect is full, in degrees" );
	with_number ( chromatic, "reverse_falloff", 0.0f, 0.0f, 1.0f, "1 makes the effect strongest near the center instead" );
	with_shade ( chromatic, fringe.get ( ) );
	prepare_named ( "vr_chromatic", vr_chromatic_prepare );

	base::writer& blend = sphere_text ( );
	const char* const rows [ 3 ] = { "p8", "p9", "p10" };
	const char* const indexes [ 3 ] = { "1", "2", "3" };

	sphere_dir_text ( blend, "d" );
	blend.add ( "pw = clamp(p6.x, 0.5, 10);" );

	for ( int32_t i = 0; i < 3; i++ ) {
		blend.add ( "t" ).add ( indexes [ i ] ).add ( " = dot3(d, " ).add ( rows [ i ] ).add ( "); " );
		blend.add ( "w" ).add ( indexes [ i ] ).add ( " = d - " ).add ( rows [ i ] ).add ( " * t" ).add ( indexes [ i ] ).add ( "; " );
		blend.add ( "k" ).add ( indexes [ i ] ).add ( " = 1 / pow(max(angle(vec(sqrt(dot3(w" ).add ( indexes [ i ] ).add ( ", w" ).add ( indexes [ i ] ).add ( ")), t" ).add ( indexes [ i ] ).add ( ", 0, 0)), 0.001), pw);" );
	}

	blend.add ( "col = (decode(p1) * k1 + decode(p3) * k2 + decode(p5) * k3) / (k1 + k2 + k3); m = clamp(p7.x / 100, 0, 1);" );
	blend.add ( "out = vec(mix(under.x, col.x * under.w, m), mix(under.y, col.y * under.w, m), mix(under.z, col.z * under.w, m), under.w);" );

	kind& gradients = catalog_add ( "vr_color_gradients", "VR color gradients", "Immersive Video", "Fills a 360 degree equirectangular picture with smooth color from three points on the sphere, blending across the seam and the poles.", vr_color_gradients );

	with_point ( gradients, "point_1", 25.0f, 35.0f, "Place of the first color, in percent of width and height" );
	with_color ( gradients, "color_1", 0xE6C34A, "First color" );
	with_point ( gradients, "point_2", 60.0f, 50.0f, "Place of the second color, in percent of width and height" );
	with_color ( gradients, "color_2", 0x3E7BD6, "Second color" );
	with_point ( gradients, "point_3", 85.0f, 70.0f, "Place of the third color, in percent of width and height" );
	with_color ( gradients, "color_3", 0xE5484D, "Third color" );
	with_number ( gradients, "gradient_power", 2.0f, 0.5f, 10.0f, "How tightly each color holds around its point" );
	with_number ( gradients, "opacity", 100.0f, 0.0f, 100.0f, "How much of the gradient covers the layer, in percent" );
	with_shade ( gradients, blend.get ( ) );
	prepare_named ( "vr_color_gradients", vr_color_gradients_prepare );

	base::writer& torn = sphere_text ( );

	torn.add ( "amp = clamp(p0.x / 100, 0, 1); bands = clamp(floor(p2.x + 0.5), 1, 512); tick = floor(p14.x * p6.x); seed = floor(p7.x);" );
	torn.add ( "cols = max(floor(size.x * bands / size.y + 0.5), 1); band = floor(pos.y * bands / size.y + 0.00001); cx = floor(pos.x * cols / size.x + 0.00001);" );
	torn.add ( "torn = step(1 - amp * 0.6, hash(vec(band, tick, seed + 17, 0)));" );
	torn.add ( "shift = (hash(vec(band, tick, seed, 0)) - 0.5) * 2 * (p1.x / 100) * size.x * amp * torn;" );
	torn.add ( "cell = cx + 4096 * band; block = step(1 - p4.x / 100 * amp, hash(vec(cell, tick, seed + 29, 0)));" );
	torn.add ( "moved = (hash(vec(cell, tick, seed + 31, 0)) - 0.5) * size.x * 0.5 * block;" );
	torn.add ( "split = p3.x * amp * (1 + torn); at = pos.x + 0.5 - shift - moved; y = pos.y + 0.5;" );
	sphere_fetch_text ( torn, "ra", "at + split", "y", "in1" );
	sphere_fetch_text ( torn, "ga", "at", "y", "in1" );
	sphere_fetch_text ( torn, "ba", "at - split", "y", "in1" );
	torn.add ( "o = vec(ra.x, ga.y, ba.z, max(ga.w, max(ra.w, ba.w))); o = mix(o, vec(o.y, o.z, o.x, o.w), block);" );
	torn.add ( "scan = 1 - p5.x / 100 * amp * (pos.y - 2 * floor(pos.y * 0.5)); out = vec(o.x * scan, o.y * scan, o.z * scan, o.w);" );

	kind& glitch = catalog_add ( "vr_digital_glitch", "VR digital glitch", "Immersive Video", "Tears a 360 degree equirectangular picture into jumping bands and blocks with split color and scan lines, wrapping across the seam, changing over time.", vr_digital_glitch );

	with_number ( glitch, "master_amplitude", 50.0f, 0.0f, 100.0f, "Strength of all the glitches, in percent" );
	with_number ( glitch, "distortion", 5.0f, 0.0f, 100.0f, "Largest jump of a torn band, in percent of the width" );
	with_number ( glitch, "bands", 24.0f, 1.0f, 512.0f, "Number of horizontal bands" );
	with_number ( glitch, "color_split", 6.0f, 0.0f, 500.0f, "Distance between red, green and blue, in pixels" );
	with_number ( glitch, "blocks", 15.0f, 0.0f, 100.0f, "Share of blocks that jump and swap colors, in percent" );
	with_number ( glitch, "scan_lines", 20.0f, 0.0f, 100.0f, "Darkening of every other line, in percent" );
	with_number ( glitch, "speed", 10.0f, 0.0f, 120.0f, "Changes per second" );
	with_number ( glitch, "random_seed", 1.0f, 0.0f, 100000.0f, "Picks a different random pattern" );
	with_shade ( glitch, torn.get ( ) );

	base::writer& cloud = sphere_text ( );

	sphere_dir_text ( cloud, "d" );
	cloud.add ( "e = vec(dot3(p8, d), dot3(p9, d), dot3(p10, d), 0) * p11.x;" );
	cloud.add ( "type = clamp(floor(p0.x + 0.5), 0, 3); count = clamp(floor(p4.x + 0.5), 1, 10); evo = p5.x / 360 + 200; ka = floor(evo); fe = evo - ka; ee = fe * fe * (3 - 2 * fe);" );
	cloud.add ( "x = e.x; y = e.y; z = e.z; turb = step(0.5, type); sharp = step(1.5, type) * (1 - step(2.5, type)); dyn = step(2.5, type);" );
	cloud.add ( "sum = 0; total = 0; w = 0.5; last = 0;" );
	cloud.add ( "repeat i from 0 to count - 1 {" );
	cloud.add ( "  zz = z - 1024 * floor(z / 1024); sa = 3 + i * 101 + ka * 15731;" );
	cloud.add ( "  n = mix(noise(vec(x + last * dyn, y + last * dyn, zz, sa)), noise(vec(x + last * dyn, y + last * dyn, zz, sa + 15731)), ee);" );
	cloud.add ( "  ridge = abs(n * 2 - 1); made = mix(n, mix(ridge * ridge, ridge, sharp), turb);" );
	cloud.add ( "  sum = sum + made * w; total = total + w; last = made * 0.75; w = w * 0.5; x = x * 2; y = y * 2; z = z * 2;" );
	cloud.add ( "}" );
	cloud.add ( "level = clamp((sum / total - 0.5) * (p1.x / 100) + 0.5 + p2.x / 100, 0, 1); level = mix(level, 1 - level, step(0.5, p7.x));" );
	cloud.add ( "g = decode(vec(level, level, level, 0)); out = vec(g.x, g.y, g.z, 1);" );

	kind& noise = catalog_add ( "vr_fractal_noise", "VR fractal noise", "Immersive Video", "Fills a 360 degree equirectangular picture with fractal noise made on the sphere, so it has no seam and no pinching at the poles.", vr_fractal_noise );

	with_number ( noise, "fractal_type", 1.0f, 0.0f, 3.0f, "0 basic, 1 turbulent smooth, 2 turbulent sharp, 3 dynamic" );
	with_number ( noise, "contrast", 100.0f, 0.0f, 1000.0f, "Contrast in percent" );
	with_number ( noise, "brightness", 0.0f, -100.0f, 100.0f, "Brightness shift in percent" );
	with_number ( noise, "scale", 100.0f, 1.0f, 10000.0f, "Size of the largest features, in pixels at the horizon" );
	with_number ( noise, "complexity", 6.0f, 1.0f, 10.0f, "Layers of finer noise" );
	with_number ( noise, "evolution", 0.0f, -36000.0f, 36000.0f, "Shape of the noise, in degrees; key it to make the noise change" );
	with_point ( noise, "offset", 50.0f, 50.0f, "Turns the noise around the sphere, in percent of width and height" );
	with_number ( noise, "invert", 0.0f, 0.0f, 1.0f, "1 swaps light and dark" );
	with_shade ( noise, cloud.get ( ) );
	prepare_named ( "vr_fractal_noise", vr_fractal_noise_prepare );
}