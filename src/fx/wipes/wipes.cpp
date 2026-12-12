#include "fx/wipes/wipes.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::wipe_fade ( float* pixel, float keep ) {
	keep = base::clamp ( keep, 0.0f, 1.0f );

	for ( int32_t c = 0; c < 4; c++ )
		pixel [ c ] *= keep;
}

void fx::diamond_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );
	float cx = values [ 1 ] [ 0 ] / 100.0f * wide;
	float cy = values [ 1 ] [ 1 ] / 100.0f * tall;
	float soft = base::most ( values [ 2 ] [ 0 ], 0.5f );
	float reach = base::most ( cx, wide - cx ) + base::most ( cy, tall - cy ) * wide / tall;
	float edge = ( 1.0f - base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) ) * ( reach + soft ) - soft * 0.5f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float away = base::absolute ( static_cast < float > ( x ) + 0.5f - cx ) + base::absolute ( static_cast < float > ( y ) + 0.5f - cy ) * wide / tall;

			wipe_fade ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, ( edge - away ) / soft + 0.5f );
		}
	}
}

void fx::random_bars ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float width = base::most ( values [ 1 ] [ 0 ], 1.0f );
	uint32_t seed = when.seed + static_cast < uint32_t > ( values [ 2 ] [ 0 ] );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float line = noise_at ( static_cast < uint32_t > ( static_cast < float > ( x ) / width ), 7u, seed ) * 0.98f + 0.01f;

			wipe_fade ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, line >= gone ? 1.0f : 0.0f );
		}
	}
}

void fx::wave_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );
	float swing = values [ 2 ] [ 0 ] / 100.0f * wide;
	float edge = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) * ( wide + swing * 2.0f + 2.0f ) - swing - 1.0f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		float bend = base::sine ( ( static_cast < float > ( y ) + 0.5f ) / tall * values [ 1 ] [ 0 ] * base::pi * 2.0f ) * swing;

		for ( int32_t x = 0; x < picture.width; x++ )
			wipe_fade ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, static_cast < float > ( x ) + 0.5f + bend - edge + 0.5f );
	}
}

void fx::spiral_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float wide = static_cast < float > ( picture.width );
	float tall = static_cast < float > ( picture.height );
	float turns = base::most ( values [ 1 ] [ 0 ], 0.5f );
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float reach = base::root ( wide * wide + tall * tall ) * 0.5f;

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float dx = static_cast < float > ( x ) + 0.5f - wide * 0.5f;
			float dy = static_cast < float > ( y ) + 0.5f - tall * 0.5f;
			float around = base::angle_of ( dy, dx ) / ( base::pi * 2.0f ) + 0.5f;
			float order = ( base::floor ( base::root ( dx * dx + dy * dy ) / reach * turns - around + 1.0f ) + around ) / ( turns + 1.0f );

			wipe_fade ( picture.rgba.data ( ) + ( y * picture.width + x ) * 4, order >= gone * 1.001f ? 1.0f : 0.0f );
		}
	}
}

void fx::pixel_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float block = 1.0f + gone * base::most ( values [ 1 ] [ 0 ] - 1.0f, 0.0f );
	float keep = 1.0f - base::clamp ( ( gone - 0.5f ) * 2.0f, 0.0f, 1.0f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float sx = base::least ( ( base::floor ( static_cast < float > ( x ) / block ) + 0.5f ) * block, static_cast < float > ( picture.width ) - 0.5f );
			float sy = base::least ( ( base::floor ( static_cast < float > ( y ) / block ) + 0.5f ) * block, static_cast < float > ( picture.height ) - 0.5f );
			const float* seen = source.rgba.data ( ) + ( static_cast < int32_t > ( sy ) * picture.width + static_cast < int32_t > ( sx ) ) * 4;

			for ( int32_t c = 0; c < 4; c++ )
				out [ c ] = seen [ c ] * keep;
		}
	}
}

void fx::blur_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float radius = values [ 1 ] [ 0 ] * gone;

	if ( radius > 0.25f )
		blur_canvas ( picture, radius, radius );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ )
		wipe_fade ( picture.rgba.data ( ) + i * 4, 1.0f - gone * gone );
}

void fx::zoom_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float scale = 1.0f + gone * gone * base::most ( values [ 1 ] [ 0 ], 0.0f ) / 100.0f;
	float cx = static_cast < float > ( picture.width ) * 0.5f;
	float cy = static_cast < float > ( picture.height ) * 0.5f;

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			draw::canvas_sample ( source, cx + ( static_cast < float > ( x ) + 0.5f - cx ) / scale, cy + ( static_cast < float > ( y ) + 0.5f - cy ) / scale, out );
			wipe_fade ( out, 1.0f - gone );
		}
	}
}

void fx::shrink_away ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float left = 1.0f - base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float cx = values [ 1 ] [ 0 ] / 100.0f * static_cast < float > ( picture.width );
	float cy = values [ 1 ] [ 1 ] / 100.0f * static_cast < float > ( picture.height );
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	if ( left <= 0.001f ) {
		draw::canvas_clear ( picture, clear );

		return;
	}

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float sx = cx + ( static_cast < float > ( x ) + 0.5f - cx ) / left;
			float sy = cy + ( static_cast < float > ( y ) + 0.5f - cy ) / left;
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 0.0f;

			if ( sx >= 0.0f && sy >= 0.0f && sx <= static_cast < float > ( picture.width ) && sy <= static_cast < float > ( picture.height ) )
				draw::canvas_sample ( source, sx, sy, out );
		}
	}
}

void fx::card_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	int32_t columns = base::clamp ( static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), 1, 200 );
	int32_t rows = base::clamp ( static_cast < int32_t > ( values [ 2 ] [ 0 ] + 0.5f ), 1, 200 );
	float card_wide = static_cast < float > ( picture.width ) / static_cast < float > ( columns );
	float card_tall = static_cast < float > ( picture.height ) / static_cast < float > ( rows );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			int32_t column = base::least ( static_cast < int32_t > ( static_cast < float > ( x ) / card_wide ), columns - 1 );
			int32_t row = base::least ( static_cast < int32_t > ( static_cast < float > ( y ) / card_tall ), rows - 1 );
			float wait = ( static_cast < float > ( column ) / static_cast < float > ( columns ) + static_cast < float > ( row ) / static_cast < float > ( rows ) ) * 0.25f;
			float turned = base::clamp ( ( gone * 1.5f - wait ) / 1.0f, 0.0f, 1.0f );
			float open = base::cosine ( turned * base::pi * 0.5f );
			float middle = ( static_cast < float > ( column ) + 0.5f ) * card_wide;
			float across = open > 0.001f ? ( static_cast < float > ( x ) + 0.5f - middle ) / open : card_wide;

			out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 0.0f;

			if ( base::absolute ( across ) >= card_wide * 0.5f || turned >= 1.0f )
				continue;

			draw::canvas_sample ( source, middle + across, static_cast < float > ( y ) + 0.5f, out );

			for ( int32_t c = 0; c < 3; c++ )
				out [ c ] *= 0.55f + 0.45f * open;
		}
	}
}

void fx::page_turn ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float wide = static_cast < float > ( picture.width );
	float gone = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float fold = wide * ( 1.0f - gone );
	float back = base::least ( wide - fold, fold ) * 0.4f;
	float pale = base::clamp ( values [ 1 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			if ( px >= fold ) {
				out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 0.0f;

				continue;
			}

			if ( px < fold - back ) {
				float near_fold = base::clamp ( 1.0f - ( fold - back - px ) / ( wide * 0.04f ), 0.0f, 1.0f ) * 0.35f * ( back > 1.0f ? 1.0f : 0.0f );

				for ( int32_t c = 0; c < 3; c++ )
					out [ c ] *= 1.0f - near_fold;

				continue;
			}

			float under [ 4 ];
			float curl = ( fold - px ) / base::most ( back, 1.0f );
			float shade = 0.75f + 0.25f * curl;

			draw::canvas_sample ( source, fold + ( fold - px ), static_cast < float > ( y ) + 0.5f, under );

			for ( int32_t c = 0; c < 3; c++ )
				under [ c ] = ( under [ c ] * ( 1.0f - pale ) + under [ 3 ] * pale ) * shade;

			for ( int32_t c = 0; c < 4; c++ )
				out [ c ] = under [ c ] + out [ c ] * ( 1.0f - under [ 3 ] );
		}
	}
}

void fx::wipes_add ( ) {
	with_number ( with_point ( with_number ( catalog_add ( "diamond_wipe", "Diamond wipe", "Transition", "Closes a diamond in on a point until the layer is gone.", diamond_wipe ), "progress", 50.0f, 0.0f, 100.0f, "How far the diamond has closed, in percent" ), "center", 50.0f, 50.0f, "Center of the diamond, in percent" ), "feather", 1.0f, 0.0f, 2000.0f, "Soft edge in pixels" );
	with_number ( with_number ( with_number ( catalog_add ( "random_bars", "Random bars", "Transition", "Removes the layer in upright bars, in no particular order.", random_bars ), "progress", 50.0f, 0.0f, 100.0f, "How much is wiped away, in percent" ), "width", 12.0f, 1.0f, 2000.0f, "Bar width in pixels" ), "seed", 1.0f, 0.0f, 100000.0f, "Picks a different order" );
	with_number ( with_number ( with_number ( catalog_add ( "wave_wipe", "Wave wipe", "Transition", "Wipes the layer away along a wavy edge.", wave_wipe ), "progress", 50.0f, 0.0f, 100.0f, "How much is wiped away, in percent" ), "waves", 3.0f, 0.0f, 100.0f, "Number of waves along the edge" ), "height", 6.0f, 0.0f, 100.0f, "Height of the waves, in percent of the width" );
	with_number ( with_number ( catalog_add ( "spiral_wipe", "Spiral wipe", "Transition", "Unwinds the layer from the center outward in a spiral.", spiral_wipe ), "progress", 50.0f, 0.0f, 100.0f, "How much is wiped away, in percent" ), "turns", 4.0f, 0.5f, 60.0f, "Number of turns in the spiral" );
	with_number ( with_number ( catalog_add ( "pixel_wipe", "Pixelate out", "Transition", "Breaks the layer into bigger and bigger blocks as it fades away.", pixel_wipe ), "progress", 50.0f, 0.0f, 100.0f, "How far it has gone, in percent" ), "size", 80.0f, 1.0f, 2000.0f, "Largest block size in pixels" );
	with_number ( with_number ( catalog_add ( "blur_wipe", "Blur out", "Transition", "Melts the layer into a blur as it fades away.", blur_wipe ), "progress", 50.0f, 0.0f, 100.0f, "How far it has gone, in percent" ), "radius", 60.0f, 0.0f, 500.0f, "Largest blur in pixels" );
	with_number ( with_number ( catalog_add ( "zoom_wipe", "Zoom out of view", "Transition", "Rushes the layer toward the viewer as it fades away.", zoom_wipe ), "progress", 50.0f, 0.0f, 100.0f, "How far it has gone, in percent" ), "amount", 300.0f, 0.0f, 5000.0f, "How much it grows by the end, in percent" );
	with_point ( with_number ( catalog_add ( "shrink_away", "Shrink away", "Transition", "Shrinks the layer into a point until nothing is left.", shrink_away ), "progress", 50.0f, 0.0f, 100.0f, "How far it has shrunk, in percent" ), "center", 50.0f, 50.0f, "Point it shrinks into, in percent" );
	with_number ( with_number ( with_number ( catalog_add ( "card_wipe", "Card wipe", "Transition", "Cuts the layer into cards that turn edge-on and vanish, sweeping across the frame.", card_wipe ), "progress", 50.0f, 0.0f, 100.0f, "How far the cards have turned, in percent" ), "columns", 12.0f, 1.0f, 200.0f, "Cards across" ), "rows", 1.0f, 1.0f, 200.0f, "Cards down" );
	with_number ( with_number ( catalog_add ( "page_turn", "Page turn", "Transition", "Folds the layer back from the right like a page being turned.", page_turn ), "progress", 50.0f, 0.0f, 100.0f, "How far the page has turned, in percent" ), "back", 70.0f, 0.0f, 100.0f, "How pale the back of the page is, in percent" );
}