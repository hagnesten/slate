#include "media/video/scene_cuts/scene_cuts.h"
#include "base/math/math.h"

void media::scene_probe_of ( const picture& from, scene_probe& out ) {
	float counts [ scene_grid_wide * scene_grid_tall ] = { };
	float total = 0.0f;

	out = scene_probe { };

	if ( from.width < scene_grid_wide || from.height < scene_grid_tall || from.rgba.count ( ) < from.width * from.height * 4 )
		return;

	int32_t step = base::most ( 1, base::least ( from.width, from.height ) / 180 );

	for ( int32_t y = 0; y < from.height; y += step ) {
		int32_t row = y * scene_grid_tall / from.height;

		for ( int32_t x = 0; x < from.width; x += step ) {
			const uint8_t* pixel = from.rgba.data ( ) + ( static_cast < int64_t > ( y ) * from.width + x ) * 4;
			float light = ( 0.2126f * static_cast < float > ( pixel [ 0 ] ) + 0.7152f * static_cast < float > ( pixel [ 1 ] ) + 0.0722f * static_cast < float > ( pixel [ 2 ] ) ) / 255.0f;
			int32_t cell = row * scene_grid_wide + x * scene_grid_wide / from.width;

			out.grid [ cell ] += light;
			counts [ cell ] += 1.0f;
			out.bins [ base::clamp ( static_cast < int32_t > ( light * scene_bins ), 0, scene_bins - 1 ) ] += 1.0f;
			total += 1.0f;
		}
	}

	for ( int32_t i = 0; i < scene_grid_wide * scene_grid_tall; i++ )
		out.grid [ i ] /= base::most ( counts [ i ], 1.0f );

	for ( int32_t i = 0; i < scene_bins; i++ )
		out.bins [ i ] /= base::most ( total, 1.0f );

	out.ready = true;
}

float media::scene_distance ( const scene_probe& a, const scene_probe& b ) {
	float grid = 0.0f;
	float bins = 0.0f;

	if ( !a.ready || !b.ready )
		return 0.0f;

	for ( int32_t i = 0; i < scene_grid_wide * scene_grid_tall; i++ )
		grid += base::absolute ( a.grid [ i ] - b.grid [ i ] );

	for ( int32_t i = 0; i < scene_bins; i++ )
		bins += base::absolute ( a.bins [ i ] - b.bins [ i ] );

	return grid / static_cast < float > ( scene_grid_wide * scene_grid_tall ) + bins * 0.25f;
}

void media::scene_cuts ( const base::list < float >& distances, double rate, double sensitivity, base::list < int32_t >& out ) {
	float floor_value = static_cast < float > ( 0.16 - 0.12 * base::clamp ( sensitivity, 0.0, 100.0 ) / 100.0 );
	float ratio = static_cast < float > ( 5.0 - 3.0 * base::clamp ( sensitivity, 0.0, 100.0 ) / 100.0 );
	int32_t shortest = base::most ( 1, static_cast < int32_t > ( rate * 0.2 + 0.5 ) );
	int32_t last = -shortest;

	out.clear ( );

	for ( int32_t i = 1; i < distances.count ( ); i++ ) {
		float around = 0.0f;
		int32_t seen = 0;

		for ( int32_t k = base::most ( 1, i - 8 ); k <= base::least ( distances.count ( ) - 1, i + 8 ); k++ ) {
			if ( k == i )
				continue;

			around += distances [ k ];
			seen++;
		}

		around /= base::most ( seen, 1 );

		bool peak = distances [ i ] >= distances [ i - 1 ] && ( i + 1 >= distances.count ( ) || distances [ i ] >= distances [ i + 1 ] );

		if ( peak && distances [ i ] > floor_value && distances [ i ] > around * ratio && i - last >= shortest ) {
			out.push ( i );
			last = i;
		}
	}
}