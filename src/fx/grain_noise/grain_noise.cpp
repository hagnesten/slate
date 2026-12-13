#include "fx/grain_noise/grain_noise.h"
#include "fx/tools/tools.h"
#include "fx/finishes/finishes.h"
#include "base/math/math.h"

uint32_t fx::noise_seed ( const context& when, bool moving, uint32_t offset ) {
	return ( moving ? when.seed : 7u ) + offset;
}

float fx::noise_signed ( uint32_t x, uint32_t y, uint32_t seed, bool squared ) {
	float spread = ( noise_at ( x, y, seed ) - 0.5f ) * 2.0f;

	return squared ? spread * base::absolute ( spread ) : spread;
}

void fx::seed_split ( uint32_t seed, float* out ) {
	out [ 0 ] = static_cast < float > ( seed % 7919u );
	out [ 1 ] = static_cast < float > ( seed / 7919u );
}

uint32_t fx::noise_auto_seed ( const context& when, float speed ) {
	float ticks = base::floor ( static_cast < float > ( when.time ) * base::most ( speed, 0.0f ) );

	return 7u + static_cast < uint32_t > ( base::most ( ticks, 0.0f ) ) * 101u;
}

void fx::noise_alpha ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 0 ] [ 0 ] / 100.0f;
	bool squared = values [ 1 ] [ 0 ] >= 0.5f;
	uint32_t seed = noise_seed ( when, values [ 2 ] [ 0 ] >= 0.5f, 0u );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float alpha = pixel [ 3 ];

			if ( alpha <= 0.0f )
				continue;

			float made = base::clamp ( alpha + noise_signed ( static_cast < uint32_t > ( x ), static_cast < uint32_t > ( y ), seed, squared ) * 0.5f * amount, 0.0f, 1.0f );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = pixel [ c ] / alpha * made;

			pixel [ 3 ] = made;
		}
	}
}

void fx::noise_hls_with ( draw::canvas& picture, const float values [ param_room ] [ 4 ], uint32_t base, bool squared ) {
	float hue = values [ 0 ] [ 0 ] / 100.0f * 180.0f;
	float light = values [ 1 ] [ 0 ] / 200.0f;
	float saturation = values [ 2 ] [ 0 ] / 200.0f;
	float size = base::most ( values [ 3 ] [ 0 ], 1.0f );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float rgb [ 3 ];
			float hsl [ 3 ];

			if ( !color_get ( pixel, rgb ) )
				continue;

			uint32_t cx = static_cast < uint32_t > ( base::floor ( static_cast < float > ( x ) / size + 0.00001f ) );
			uint32_t cy = static_cast < uint32_t > ( base::floor ( static_cast < float > ( y ) / size + 0.00001f ) );

			to_hsl ( rgb, hsl );
			hsl [ 0 ] += noise_signed ( cx, cy, base + 31u, squared ) * hue;
			hsl [ 2 ] = base::clamp ( hsl [ 2 ] + noise_signed ( cx, cy, base + 62u, squared ) * light, 0.0f, 1.0f );
			hsl [ 1 ] = base::clamp ( hsl [ 1 ] + noise_signed ( cx, cy, base + 93u, squared ) * saturation, 0.0f, 1.0f );
			from_hsl ( hsl, rgb );
			color_put ( pixel, rgb );
		}
	}
}

void fx::noise_hls ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	noise_hls_with ( picture, values, noise_seed ( when, values [ 5 ] [ 0 ] >= 0.5f, 0u ), values [ 4 ] [ 0 ] >= 0.5f );
}

void fx::noise_hls_auto ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	noise_hls_with ( picture, values, noise_auto_seed ( when, values [ 4 ] [ 0 ] ), false );
}

void fx::dust_and_scratches ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas smooth;
	float limit = values [ 1 ] [ 0 ] / 255.0f;

	copy_canvas ( picture, smooth );
	median ( smooth, values, when );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* calm = smooth.rgba.data ( ) + i * 4;

		for ( int32_t c = 0; c < 4; c++ )
			if ( base::absolute ( pixel [ c ] - calm [ c ] ) >= limit )
				pixel [ c ] = calm [ c ];

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = base::least ( pixel [ c ], pixel [ 3 ] );
	}
}

void fx::curl_noise ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float amount = values [ 0 ] [ 0 ] * 2.0f;
	float size = base::most ( values [ 1 ] [ 0 ], 1.0f );
	float depth = values [ 2 ] [ 0 ] / 360.0f + static_cast < float > ( when.time ) * values [ 3 ] [ 0 ];

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float u = px / size;
			float v = py / size;
			float push_x = ( noise_layers ( u, v + 0.25f, depth, 3, 23u ) - noise_layers ( u, v - 0.25f, depth, 3, 23u ) ) * amount;
			float push_y = ( noise_layers ( u - 0.25f, v, depth, 3, 23u ) - noise_layers ( u + 0.25f, v, depth, 3, 23u ) ) * amount;

			draw::canvas_sample ( source, px + push_x, py + push_y, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::grain_noise_add ( ) {
	kind& alpha = catalog_add ( "noise_alpha", "Noise alpha", "Noise", "Scatters random holes and specks through the layer's transparency.", noise_alpha );

	with_number ( alpha, "amount", 30.0f, 0.0f, 200.0f, "Strength in percent" );
	with_number ( alpha, "squared", 0.0f, 0.0f, 1.0f, "1 squares the noise so specks are rarer and stronger" );
	with_number ( alpha, "moving", 1.0f, 0.0f, 1.0f, "1 changes the noise every frame, 0 holds it still" );

	kind& hls = catalog_add ( "noise_hls", "Noise HLS", "Noise", "Adds noise to hue, lightness and saturation separately, in grains of any size.", noise_hls );

	with_number ( hls, "hue", 0.0f, 0.0f, 100.0f, "Hue noise in percent" );
	with_number ( hls, "lightness", 20.0f, 0.0f, 100.0f, "Lightness noise in percent" );
	with_number ( hls, "saturation", 0.0f, 0.0f, 100.0f, "Saturation noise in percent" );
	with_number ( hls, "grain_size", 1.0f, 1.0f, 100.0f, "Size of one grain in pixels" );
	with_number ( hls, "squared", 0.0f, 0.0f, 1.0f, "1 squares the noise so grains are rarer and stronger" );
	with_number ( hls, "moving", 1.0f, 0.0f, 1.0f, "1 changes the noise every frame, 0 holds it still" );

	kind& auto_hls = catalog_add ( "noise_hls_auto", "Noise HLS auto", "Noise", "Hue, lightness and saturation noise that changes on its own at a set speed.", noise_hls_auto );

	with_number ( auto_hls, "hue", 0.0f, 0.0f, 100.0f, "Hue noise in percent" );
	with_number ( auto_hls, "lightness", 20.0f, 0.0f, 100.0f, "Lightness noise in percent" );
	with_number ( auto_hls, "saturation", 0.0f, 0.0f, 100.0f, "Saturation noise in percent" );
	with_number ( auto_hls, "grain_size", 1.0f, 1.0f, 100.0f, "Size of one grain in pixels" );
	with_number ( auto_hls, "speed", 10.0f, 0.0f, 60.0f, "How many times a second the noise changes" );

	kind& dust = catalog_add ( "dust_and_scratches", "Dust and scratches", "Noise", "Replaces only the pixels that differ sharply from their neighbors with the neighbors' median, removing specks and keeping the rest sharp.", dust_and_scratches );

	with_number ( dust, "radius", 1.0f, 1.0f, 4.0f, "Neighborhood size in pixels" );
	with_number ( dust, "threshold", 20.0f, 0.0f, 255.0f, "Smallest difference that counts as a speck, 0 to 255" );

	kind& curl = catalog_add ( "curl_noise", "Curl noise", "Distort", "Pushes pixels along swirling, flowing currents that never bunch up, like smoke or ink in water.", curl_noise );

	with_number ( curl, "amount", 20.0f, 0.0f, 100.0f, "How far pixels flow, in pixels" );
	with_number ( curl, "size", 120.0f, 4.0f, 400.0f, "Size of the swirls in pixels" );
	with_number ( curl, "evolution", 0.0f, -3600.0f, 3600.0f, "Moves through the currents, in degrees" );
	with_number ( curl, "speed", 0.2f, -10.0f, 10.0f, "Evolution cycles per second" );
}