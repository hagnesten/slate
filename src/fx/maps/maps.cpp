#include "fx/maps/maps.h"
#include "fx/tools/tools.h"
#include "base/middle/middle.h"
#include "base/math/math.h"

float fx::map_weight ( int32_t index, float t ) {
	if ( index == 0 )
		return ( 1.0f - t ) * ( 1.0f - 2.0f * t );

	if ( index == 1 )
		return 4.0f * t * ( 1.0f - t );

	return t * ( 2.0f * t - 1.0f );
}

void fx::layer_displace ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t source = static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f );
	float across = values [ 1 ] [ 0 ];
	float down = values [ 2 ] [ 0 ];
	bool wrap = values [ 3 ] [ 0 ] > 0.5f;
	draw::canvas map;
	draw::canvas original;

	if ( across == 0.0f && down == 0.0f )
		return;

	if ( source > 0 && ( !when.fetch_layer || !when.fetch_layer ( when.from, source, when.time, map ) || map.width != picture.width || map.height != picture.height ) )
		return;

	copy_canvas ( picture, original );

	if ( source <= 0 )
		copy_canvas ( picture, map );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			const float* guide = map.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float rgb [ 3 ] = { 0.5f, 0.5f, 0.5f };
			float sx = static_cast < float > ( x ) + 0.5f;
			float sy = static_cast < float > ( y ) + 0.5f;

			if ( color_get ( guide, rgb ) ) {
				float lift = ( encoded ( base::clamp ( luma_of ( rgb ), 0.0f, 1.0f ) ) - 0.5f ) * 2.0f * guide [ 3 ];

				sx += lift * across;
				sy += lift * down;
			}

			if ( wrap ) {
				float wide = static_cast < float > ( picture.width );
				float tall = static_cast < float > ( picture.height );

				sx -= base::floor ( sx / wide ) * wide;
				sy -= base::floor ( sy / tall ) * tall;
			}

			draw::canvas_sample ( original, sx, sy, picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::mesh_warp ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	const int32_t ring [ 8 ] [ 2 ] = { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 2, 1 }, { 2, 2 }, { 1, 2 }, { 0, 2 }, { 0, 1 } };
	float grid [ 3 ] [ 3 ] [ 2 ] = { };
	bool moved = false;
	draw::canvas original;

	for ( int32_t i = 0; i < 8; i++ ) {
		grid [ ring [ i ] [ 1 ] ] [ ring [ i ] [ 0 ] ] [ 0 ] = values [ i ] [ 0 ];
		grid [ ring [ i ] [ 1 ] ] [ ring [ i ] [ 0 ] ] [ 1 ] = values [ i ] [ 1 ];
		moved = moved || values [ i ] [ 0 ] != 0.0f || values [ i ] [ 1 ] != 0.0f;
	}

	if ( !moved )
		return;

	for ( int32_t c = 0; c < 2; c++ )
		grid [ 1 ] [ 1 ] [ c ] = ( grid [ 0 ] [ 1 ] [ c ] + grid [ 2 ] [ 1 ] [ c ] + grid [ 1 ] [ 0 ] [ c ] + grid [ 1 ] [ 2 ] [ c ] ) * 0.5f - ( grid [ 0 ] [ 0 ] [ c ] + grid [ 0 ] [ 2 ] [ c ] + grid [ 2 ] [ 0 ] [ c ] + grid [ 2 ] [ 2 ] [ c ] ) * 0.25f;

	copy_canvas ( picture, original );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float v = ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( picture.height );

		for ( int32_t x = 0; x < picture.width; x++ ) {
			float u = ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( picture.width );
			float shift [ 2 ] = { };

			for ( int32_t row = 0; row < 3; row++ ) {
				for ( int32_t column = 0; column < 3; column++ ) {
					float weight = map_weight ( column, u ) * map_weight ( row, v );

					shift [ 0 ] += grid [ row ] [ column ] [ 0 ] * weight;
					shift [ 1 ] += grid [ row ] [ column ] [ 1 ] * weight;
				}
			}

			draw::canvas_sample ( original, static_cast < float > ( x ) + 0.5f - shift [ 0 ], static_cast < float > ( y ) + 0.5f - shift [ 1 ], picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::environment ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t source = static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f );
	float strength = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float bump = values [ 2 ] [ 0 ];
	float spin = values [ 3 ] [ 0 ] / 360.0f;
	draw::canvas world;
	base::list < float > light;
	int32_t width = picture.width;
	int32_t height = picture.height;

	if ( strength <= 0.0f || source < 1 || !when.fetch_layer || !when.fetch_layer ( when.from, source, when.time, world ) || world.width < 2 || world.height < 2 )
		return;

	light.resize ( width * height );

	for ( int32_t i = 0; i < width * height; i++ ) {
		float rgb [ 3 ] = { 0.0f, 0.0f, 0.0f };

		color_get ( picture.rgba.data ( ) + i * 4, rgb );
		light [ i ] = encoded ( base::clamp ( luma_of ( rgb ), 0.0f, 1.0f ) ) * picture.rgba [ i * 4 + 3 ];
	}

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * width + x ) * 4;

			if ( pixel [ 3 ] <= 0.0f )
				continue;

			float gx = ( light [ y * width + base::least ( x + 1, width - 1 ) ] - light [ y * width + base::most ( x - 1, 0 ) ] ) * bump;
			float gy = ( light [ base::least ( y + 1, height - 1 ) * width + x ] - light [ base::most ( y - 1, 0 ) * width + x ] ) * bump;
			float nx = ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( width ) * 2.0f - 1.0f - gx;
			float ny = ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( height ) * 2.0f - 1.0f - gy;
			float nz = 0.5f;
			float length = base::root ( nx * nx + ny * ny + nz * nz );
			float around = base::angle_of ( nx / length, nz / length ) / ( 2.0f * base::pi ) + 0.5f + spin;
			float up = base::clamp ( 0.5f + ny / length * 0.5f, 0.0f, 1.0f );
			float seen [ 4 ];

			around -= base::floor ( around );
			draw::canvas_sample ( world, around * static_cast < float > ( world.width ), up * static_cast < float > ( world.height ), seen );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::mix ( pixel [ c ], seen [ c ] * pixel [ 3 ], strength * seen [ 3 ] );
		}
	}
}

float fx::grain_level ( const draw::canvas& from, int32_t channel, int32_t radius ) {
	base::list < float > residual;
	int32_t width = from.width;
	int32_t height = from.height;

	for ( int32_t y = radius; y + radius < height; y += 2 ) {
		for ( int32_t x = radius; x + radius < width; x += 2 ) {
			float here = from.rgba [ ( y * width + x ) * 4 + channel ];
			float sum = 0.0f;
			int32_t count = 0;

			if ( from.rgba [ ( y * width + x ) * 4 + 3 ] < 0.99f )
				continue;

			for ( int32_t dy = -radius; dy <= radius; dy++ ) {
				for ( int32_t dx = -radius; dx <= radius; dx++ ) {
					sum += from.rgba [ ( ( y + dy ) * width + x + dx ) * 4 + channel ];
					count++;
				}
			}

			residual.push ( base::absolute ( here - sum / static_cast < float > ( count ) ) );

			if ( residual.count ( ) >= 60000 )
				return base::middle_of ( residual ) * 1.4826f;
		}
	}

	return residual.empty ( ) ? 0.0f : base::middle_of ( residual ) * 1.4826f;
}

void fx::match_grain ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 1 ] [ 0 ] / 100.0f;
	draw::canvas grain;
	float scales [ 3 ];
	float size = 0.0f;

	if ( !match_grain_plan ( picture, values, when, grain, scales, size ) )
		return;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = base::clamp ( pixel [ c ] + grain.rgba [ i * 4 + c ] * scales [ c ] * amount * pixel [ 3 ], 0.0f, pixel [ 3 ] );
	}
}

bool fx::match_grain_plan ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::canvas& grain, float* scales, float& size ) {
	int32_t source = static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f );
	float amount = values [ 1 ] [ 0 ] / 100.0f;
	bool moving = values [ 2 ] [ 0 ] > 0.5f;
	draw::canvas reference;
	float wanted [ 3 ];
	float fine [ 3 ];
	float have [ 3 ];
	uint32_t seed = moving ? when.seed : 77u;

	if ( amount <= 0.0f || source < 1 || !when.fetch_layer || !when.fetch_layer ( when.from, source, when.time, reference ) )
		return false;

	for ( int32_t c = 0; c < 3; c++ ) {
		wanted [ c ] = grain_level ( reference, c, 1 );
		fine [ c ] = grain_level ( reference, c, 2 );
		have [ c ] = grain_level ( picture, c, 1 );
	}

	float ratio = wanted [ 0 ] + wanted [ 1 ] + wanted [ 2 ] > 0.0f ? ( fine [ 0 ] + fine [ 1 ] + fine [ 2 ] ) / ( wanted [ 0 ] + wanted [ 1 ] + wanted [ 2 ] ) : 1.0f;

	draw::canvas_size ( grain, picture.width, picture.height );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ )
		grain.rgba [ i * 4 + 3 ] = 1.0f;

	for ( int32_t y = 0; y < picture.height; y++ )
		for ( int32_t x = 0; x < picture.width; x++ )
			for ( int32_t c = 0; c < 3; c++ ) {
				float u1 = base::most ( noise_at ( static_cast < uint32_t > ( x ), static_cast < uint32_t > ( y ), seed * 3u + static_cast < uint32_t > ( c ) ), 0.000001f );
				float u2 = noise_at ( static_cast < uint32_t > ( x ), static_cast < uint32_t > ( y ), seed * 3u + 101u + static_cast < uint32_t > ( c ) );

				grain.rgba [ ( y * picture.width + x ) * 4 + c ] = base::root ( -2.0f * base::logarithm ( u1 ) ) * base::cosine ( 2.0f * base::pi * u2 );
			}

	const float sizes [ 7 ] = { 0.0f, 0.4f, 0.7f, 1.0f, 1.5f, 2.2f, 3.0f };
	float closest = 1.0e30f;
	draw::canvas chosen = grain;

	for ( int32_t s = 0; s < 7; s++ ) {
		draw::canvas trial = grain;

		if ( sizes [ s ] > 0.0f )
			blur_canvas ( trial, sizes [ s ], sizes [ s ] );

		float near = grain_level ( trial, 0, 1 );
		float far = grain_level ( trial, 0, 2 );
		float miss = near > 0.000001f ? base::absolute ( far / near - ratio ) : 1.0e20f;

		if ( miss < closest ) {
			closest = miss;
			chosen = trial;
			size = sizes [ s ];
		}
	}

	grain = chosen;

	float spread [ 3 ] = { grain_level ( grain, 0, 1 ), grain_level ( grain, 1, 1 ), grain_level ( grain, 2, 1 ) };

	for ( int32_t c = 0; c < 3; c++ ) {
		float add = base::most ( wanted [ c ] * wanted [ c ] - have [ c ] * have [ c ], 0.0f );

		scales [ c ] = spread [ c ] > 0.000001f ? base::root ( add ) / spread [ c ] : 0.0f;
	}

	return true;
}

void fx::maps_add ( ) {
	kind& grain = catalog_add ( "match_grain", "Match grain", "Noise", "Measures the grain of another layer, its strength per color and its size, and adds just enough matching grain to this layer so the two sit together.", match_grain );

	with_number ( grain, "reference_layer", 0.0f, 0.0f, 1000000.0f, "Id of the layer whose grain to match, as layer_list reports it" );
	with_number ( grain, "amount", 100.0f, 0.0f, 200.0f, "How much of the measured grain to add, in percent" );
	with_number ( grain, "moving", 1.0f, 0.0f, 1.0f, "1 changes the grain on every frame" );

	kind& mirror = catalog_add ( "environment", "Environment map", "Perspective", "Reflects another layer on the picture as if it were a shiny surface around the viewer, bent by the picture's own light and dark.", environment );

	with_number ( mirror, "environment_layer", 0.0f, 0.0f, 1000000.0f, "Id of the layer to reflect, as layer_list reports it" );
	with_number ( mirror, "strength", 60.0f, 0.0f, 100.0f, "How much of the reflection shows, in percent" );
	with_number ( mirror, "bump", 4.0f, -100.0f, 100.0f, "How much the picture's light and dark bend the reflection" );
	with_number ( mirror, "rotation", 0.0f, -3600.0f, 3600.0f, "Turns the surroundings around the viewer, in degrees" );

	kind& displace = catalog_add ( "layer_displace", "Displace by layer", "Distort", "Pushes the layer's pixels by the brightness of another layer: bright moves one way, dark the other, middle gray stays.", layer_displace );

	with_number ( displace, "map_layer", 0.0f, 0.0f, 1000000.0f, "Id of the layer whose brightness drives the push, as layer_list reports it, so it holds when layers are reordered; 0 uses this layer itself" );
	with_number ( displace, "horizontal", 20.0f, -2000.0f, 2000.0f, "Largest push sideways in pixels" );
	with_number ( displace, "vertical", 20.0f, -2000.0f, 2000.0f, "Largest push up and down in pixels" );
	with_number ( displace, "wrap", 0.0f, 0.0f, 1.0f, "1 wraps pixels pushed off one edge around to the other" );

	kind& mesh = catalog_add ( "mesh_warp", "Mesh warp", "Distort", "Bends the picture with eight handles on its corners and edge middles, each moved by an offset, for smooth bulges, leans and sways.", mesh_warp );

	with_point ( mesh, "top_left", 0.0f, 0.0f, "Offset of the top left corner in pixels" );
	with_point ( mesh, "top", 0.0f, 0.0f, "Offset of the middle of the top edge in pixels" );
	with_point ( mesh, "top_right", 0.0f, 0.0f, "Offset of the top right corner in pixels" );
	with_point ( mesh, "right", 0.0f, 0.0f, "Offset of the middle of the right edge in pixels" );
	with_point ( mesh, "bottom_right", 0.0f, 0.0f, "Offset of the bottom right corner in pixels" );
	with_point ( mesh, "bottom", 0.0f, 0.0f, "Offset of the middle of the bottom edge in pixels" );
	with_point ( mesh, "bottom_left", 0.0f, 0.0f, "Offset of the bottom left corner in pixels" );
	with_point ( mesh, "left", 0.0f, 0.0f, "Offset of the middle of the left edge in pixels" );
}