#include "fx/joins/joins.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const char* const fx::join_names [ join_count ] = { "dissolve", "dip_black", "dip_white", "push_left", "push_right", "push_up", "push_down", "slide", "wipe", "iris", "zoom", "luma" };

int32_t fx::join_find ( const char* name ) {
	for ( int32_t i = 0; i < join_count; i++ )
		if ( base::equal_loose ( join_names [ i ], name ) )
			return i;

	return -1;
}

void fx::join_pixel ( const draw::canvas& from, int32_t x, int32_t y, float* out ) {
	if ( x < 0 || y < 0 || x >= from.width || y >= from.height ) {
		for ( int32_t c = 0; c < 4; c++ )
			out [ c ] = 0.0f;

		return;
	}

	const float* pixel = from.rgba.data ( ) + ( y * from.width + x ) * 4;

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = pixel [ c ];
}

void fx::join_mix ( const float* a, const float* b, float t, float* out ) {
	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = a [ c ] + ( b [ c ] - a [ c ] ) * t;
}

void fx::join ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t kind = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, join_count - 1 );
	float length = base::most ( values [ 3 ] [ 0 ], 0.001f );
	float progress = base::clamp ( static_cast < float > ( when.time - values [ 2 ] [ 0 ] ) / length, 0.0f, 1.0f );
	float eased = progress * progress * ( 3.0f - 2.0f * progress );
	float soft = base::most ( values [ 4 ] [ 0 ], 0.5f );
	int32_t width = picture.width;
	int32_t height = picture.height;
	draw::canvas other;
	draw::canvas made;

	if ( !when.fetch_layer || !when.fetch_layer ( when.from, static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), when.time, other ) || other.width != width || other.height != height )
		draw::canvas_size ( other, width, height );

	draw::canvas_size ( made, width, height );

	int32_t shift_x = static_cast < int32_t > ( base::round ( eased * static_cast < float > ( width ) ) );
	int32_t shift_y = static_cast < int32_t > ( base::round ( eased * static_cast < float > ( height ) ) );
	float middle_x = static_cast < float > ( width ) * 0.5f;
	float middle_y = static_cast < float > ( height ) * 0.5f;
	float reach = base::root ( middle_x * middle_x + middle_y * middle_y );

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float a [ 4 ];
			float b [ 4 ];
			float* out = made.rgba.data ( ) + ( y * width + x ) * 4;

			join_pixel ( other, x, y, a );
			join_pixel ( picture, x, y, b );

			if ( kind == 0 ) {
				join_mix ( a, b, progress, out );
			} else if ( kind == 1 || kind == 2 ) {
				float shade = kind == 1 ? 0.0f : 1.0f;
				float plain [ 4 ] = { shade, shade, shade, 1.0f };

				if ( progress < 0.5f )
					join_mix ( a, plain, progress * 2.0f, out );
				else
					join_mix ( plain, b, progress * 2.0f - 1.0f, out );
			} else if ( kind >= 3 && kind <= 6 ) {
				bool across = kind <= 4;
				int32_t step = across ? shift_x : shift_y;
				int32_t size = across ? width : height;
				int32_t along = across ? x : y;
				int32_t moved = kind == 3 || kind == 5 ? along + step : along - step;
				bool old = moved >= 0 && moved < size;
				int32_t fresh = kind == 3 || kind == 5 ? moved - size : moved + size;

				if ( old )
					join_pixel ( other, across ? moved : x, across ? y : moved, out );
				else
					join_pixel ( picture, across ? fresh : x, across ? y : fresh, out );
			} else if ( kind == 7 ) {
				if ( x >= width - shift_x )
					join_pixel ( picture, x - ( width - shift_x ), y, out );
				else
					join_pixel ( other, x, y, out );
			} else if ( kind == 8 ) {
				float edge = eased * ( static_cast < float > ( width ) + soft * 2.0f ) - soft;

				join_mix ( a, b, base::clamp ( ( edge - static_cast < float > ( x ) ) / soft + 0.5f, 0.0f, 1.0f ), out );
			} else if ( kind == 9 ) {
				float dx = static_cast < float > ( x ) + 0.5f - middle_x;
				float dy = static_cast < float > ( y ) + 0.5f - middle_y;
				float radius = eased * ( reach + soft );

				join_mix ( a, b, base::clamp ( ( radius - base::root ( dx * dx + dy * dy ) ) / soft + 0.5f, 0.0f, 1.0f ), out );
			} else if ( kind == 10 ) {
				float grow = 1.0f + eased * 0.5f;
				float arrive = 0.6f + eased * 0.4f;
				float far [ 4 ];
				float near [ 4 ];

				draw::canvas_sample ( other, middle_x + ( static_cast < float > ( x ) + 0.5f - middle_x ) / grow - 0.5f, middle_y + ( static_cast < float > ( y ) + 0.5f - middle_y ) / grow - 0.5f, far );
				draw::canvas_sample ( picture, middle_x + ( static_cast < float > ( x ) + 0.5f - middle_x ) / arrive - 0.5f, middle_y + ( static_cast < float > ( y ) + 0.5f - middle_y ) / arrive - 0.5f, near );
				join_mix ( far, near, progress, out );
			} else {
				float shown = a [ 3 ] > 0.0f ? ( a [ 0 ] * 0.2126f + a [ 1 ] * 0.7152f + a [ 2 ] * 0.0722f ) / a [ 3 ] : 0.0f;
				float band = base::most ( soft / 100.0f, 0.01f );
				float edge = progress * ( 1.0f + band ) - band * 0.5f;

				join_mix ( a, b, base::clamp ( ( edge - shown ) / band + 0.5f, 0.0f, 1.0f ), out );
			}
		}
	}

	picture.rgba = made.rgba;
}

void fx::joins_add ( ) {
	kind& made = catalog_add ( "join", "Join clips", "Transition", "Blends the clip under it into this one over a span of time: a dissolve, a dip through black or white, a push, slide, wipe, iris, zoom or luma dissolve. transition_join sets it up between two clips.", join );

	with_number ( made, "kind", 0.0f, 0.0f, static_cast < float > ( join_count - 1 ), "0 dissolve, 1 dip to black, 2 dip to white, 3 push left, 4 push right, 5 push up, 6 push down, 7 slide, 8 wipe, 9 iris, 10 zoom, 11 luma dissolve" );
	with_number ( made, "partner", 0.0f, 0.0f, 1.0e9f, "Layer number of the outgoing clip" );
	with_number ( made, "start", 0.0f, -1.0e6f, 1.0e6f, "Time the transition starts, in seconds" );
	with_number ( made, "length", 1.0f, 0.001f, 1.0e6f, "Length of the transition in seconds" );
	with_number ( made, "softness", 24.0f, 0.0f, 1000.0f, "Edge softness in pixels for wipe and iris, and the blend band in percent for luma" );
}