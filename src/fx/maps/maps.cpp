#include "fx/maps/maps.h"
#include "fx/tools/tools.h"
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

void fx::maps_add ( ) {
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