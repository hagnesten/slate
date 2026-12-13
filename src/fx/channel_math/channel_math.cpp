#include "fx/channel_math/channel_math.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

int32_t fx::pick_index ( float value, int32_t most ) {
	return base::clamp ( static_cast < int32_t > ( base::floor ( value + 0.5f ) ), 0, most );
}

void fx::straight_of ( const float* pixel, float* rgb ) {
	if ( color_get ( pixel, rgb ) )
		return;

	rgb [ 0 ] = rgb [ 1 ] = rgb [ 2 ] = 0.0f;
}

float fx::channel_pick ( const float* rgb, float alpha, int32_t which ) {
	float hsl [ 3 ];

	if ( which < 3 )
		return rgb [ which ];

	if ( which == 3 )
		return alpha;

	if ( which == 4 )
		return luma_of ( rgb );

	if ( which == 8 )
		return 1.0f;

	if ( which >= 9 )
		return 0.0f;

	to_hsl ( rgb, hsl );

	if ( which == 5 )
		return hsl [ 0 ] / 360.0f;

	if ( which == 6 )
		return hsl [ 2 ];

	return base::clamp ( hsl [ 1 ], 0.0f, 1.0f );
}

bool fx::other_layer ( const draw::canvas& picture, float id, const context& when, draw::canvas& out ) {
	int32_t source = static_cast < int32_t > ( id + 0.5f );

	if ( source < 1 ) {
		copy_canvas ( picture, out );

		return true;
	}

	return when.fetch_layer && when.fetch_layer ( when.from, source, when.time, out ) && out.width == picture.width && out.height == picture.height;
}

void fx::arithmetic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t operation = pick_index ( values [ 0 ] [ 0 ], 12 );
	bool clip = values [ 4 ] [ 0 ] >= 0.5f;
	float keys [ 3 ];

	for ( int32_t c = 0; c < 3; c++ )
		keys [ c ] = base::floor ( base::clamp ( values [ c + 1 ] [ 0 ], 0.0f, 255.0f ) + 0.5f );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ ) {
			float a = base::floor ( rgb [ c ] * 255.0f + 0.5f );
			float k = keys [ c ];
			int32_t whole = static_cast < int32_t > ( a );
			int32_t key = static_cast < int32_t > ( k );
			float result = a;

			if ( operation == 0 )
				result = static_cast < float > ( whole & key );
			else if ( operation == 1 )
				result = static_cast < float > ( whole | key );
			else if ( operation == 2 )
				result = static_cast < float > ( whole ^ key );
			else if ( operation == 3 )
				result = a + k;
			else if ( operation == 4 )
				result = a - k;
			else if ( operation == 5 )
				result = base::absolute ( a - k );
			else if ( operation == 6 )
				result = base::least ( a, k );
			else if ( operation == 7 )
				result = base::most ( a, k );
			else if ( operation == 8 )
				result = a > k ? 0.0f : a;
			else if ( operation == 9 )
				result = a < k ? 0.0f : a;
			else if ( operation == 10 )
				result = a >= k ? 255.0f : 0.0f;
			else if ( operation == 11 )
				result = a * k / 255.0f;
			else
				result = 255.0f - ( 255.0f - a ) * ( 255.0f - k ) / 255.0f;

			result = clip ? base::clamp ( result, 0.0f, 255.0f ) : result - 256.0f * base::floor ( result * 0.00390625f );
			rgb [ c ] = result / 255.0f;
		}

		color_put ( pixel, rgb );
	}
}

void fx::set_channels ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t picks [ 4 ];

	if ( !other_layer ( picture, values [ 0 ] [ 0 ], when, source ) )
		return;

	for ( int32_t k = 0; k < 4; k++ )
		picks [ k ] = pick_index ( values [ k + 1 ] [ 0 ], 9 );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* from = source.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float made [ 4 ];

		straight_of ( from, rgb );

		for ( int32_t k = 0; k < 4; k++ )
			made [ k ] = channel_pick ( rgb, from [ 3 ], picks [ k ] );

		pixel [ 3 ] = base::clamp ( made [ 3 ], 0.0f, 1.0f );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = linear ( made [ c ] ) * pixel [ 3 ];
	}
}

void fx::set_matte ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t which = pick_index ( values [ 1 ] [ 0 ], 9 );
	bool invert = values [ 2 ] [ 0 ] >= 0.5f;
	bool combine = values [ 3 ] [ 0 ] >= 0.5f;

	if ( !other_layer ( picture, values [ 0 ] [ 0 ], when, source ) )
		return;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* from = source.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		straight_of ( from, rgb );

		float matte = base::clamp ( channel_pick ( rgb, from [ 3 ], which ), 0.0f, 1.0f );
		float own = pixel [ 3 ];

		if ( invert )
			matte = 1.0f - matte;

		float alpha = combine ? own * matte : matte;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = own > 0.0f ? pixel [ c ] / own * alpha : 0.0f;

		pixel [ 3 ] = alpha;
	}
}

void fx::channel_combiner ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t mode = pick_index ( values [ 0 ] [ 0 ], 10 );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float hsl [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		to_hsl ( rgb, hsl );

		float light = luma_of ( rgb );
		float high = base::most ( rgb [ 0 ], base::most ( rgb [ 1 ], rgb [ 2 ] ) );
		float low = base::least ( rgb [ 0 ], base::least ( rgb [ 1 ], rgb [ 2 ] ) );
		float one = 0.0f;

		if ( mode == 0 ) {
			made [ 0 ] = hsl [ 0 ] / 360.0f;
			made [ 1 ] = hsl [ 2 ];
			made [ 2 ] = base::clamp ( hsl [ 1 ], 0.0f, 1.0f );
		} else if ( mode == 1 ) {
			float wanted [ 3 ] = { rgb [ 0 ] * 360.0f, rgb [ 2 ], rgb [ 1 ] };

			from_hsl ( wanted, made );
		} else if ( mode == 2 ) {
			made [ 0 ] = light;
			made [ 1 ] = ( rgb [ 2 ] - light ) / 1.8556f + 0.5f;
			made [ 2 ] = ( rgb [ 0 ] - light ) / 1.5748f + 0.5f;
		} else if ( mode == 3 ) {
			made [ 0 ] = rgb [ 0 ] + 1.5748f * ( rgb [ 2 ] - 0.5f );
			made [ 2 ] = rgb [ 0 ] + 1.8556f * ( rgb [ 1 ] - 0.5f );
			made [ 1 ] = ( rgb [ 0 ] - 0.2126f * made [ 0 ] - 0.0722f * made [ 2 ] ) / 0.7152f;
		} else {
			if ( mode == 4 )
				one = light;
			else if ( mode == 5 )
				one = hsl [ 0 ] / 360.0f;
			else if ( mode == 6 )
				one = hsl [ 2 ];
			else if ( mode == 7 )
				one = base::clamp ( hsl [ 1 ], 0.0f, 1.0f );
			else if ( mode == 8 )
				one = pixel [ 3 ];
			else if ( mode == 9 )
				one = high;
			else
				one = low;

			made [ 0 ] = made [ 1 ] = made [ 2 ] = one;
		}

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( made [ c ], 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::layer_blend ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t mode = pick_index ( values [ 1 ] [ 0 ], 4 );
	float amount = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	if ( !other_layer ( picture, values [ 0 ] [ 0 ], when, source ) )
		return;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* from = source.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float theirs [ 3 ];
		float made [ 3 ];

		if ( mode == 0 ) {
			for ( int32_t k = 0; k < 4; k++ )
				pixel [ k ] = base::mix ( pixel [ k ], from [ k ], amount );

			continue;
		}

		if ( !color_get ( pixel, rgb ) )
			continue;

		straight_of ( from, theirs );

		if ( mode <= 2 ) {
			float own [ 3 ];
			float other [ 3 ];

			to_hsl ( rgb, own );
			to_hsl ( theirs, other );

			float wanted [ 3 ] = { other [ 0 ], mode == 1 ? other [ 1 ] : own [ 1 ], own [ 2 ] };

			from_hsl ( wanted, made );
		} else {
			for ( int32_t c = 0; c < 3; c++ )
				made [ c ] = mode == 3 ? base::least ( rgb [ c ], theirs [ c ] ) : base::most ( rgb [ c ], theirs [ c ] );
		}

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::mix ( rgb [ c ], made [ c ], amount );

		color_put ( pixel, rgb );
	}
}

float fx::calculate ( float a, float b, int32_t mode ) {
	if ( mode == 0 )
		return b;

	if ( mode == 1 )
		return a * b;

	if ( mode == 2 )
		return 1.0f - ( 1.0f - a ) * ( 1.0f - b );

	if ( mode == 3 )
		return a < 0.5f ? 2.0f * a * b : 1.0f - 2.0f * ( 1.0f - a ) * ( 1.0f - b );

	if ( mode == 4 )
		return a + b;

	if ( mode == 5 )
		return a - b;

	if ( mode == 6 )
		return base::absolute ( a - b );

	if ( mode == 7 )
		return base::least ( a, b );

	return base::most ( a, b );
}

void fx::calculations ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t input = pick_index ( values [ 0 ] [ 0 ], 9 );
	int32_t second = pick_index ( values [ 2 ] [ 0 ], 9 );
	float opacity = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	int32_t mode = pick_index ( values [ 4 ] [ 0 ], 8 );
	bool invert = values [ 5 ] [ 0 ] >= 0.5f;
	bool keep = values [ 6 ] [ 0 ] >= 0.5f;

	if ( !other_layer ( picture, values [ 1 ] [ 0 ], when, source ) )
		return;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* from = source.rgba.data ( ) + i * 4;
		float own [ 3 ];
		float theirs [ 3 ];

		straight_of ( pixel, own );
		straight_of ( from, theirs );

		float a = channel_pick ( own, pixel [ 3 ], input );
		float b = channel_pick ( theirs, from [ 3 ], second );

		if ( invert )
			b = 1.0f - b;

		float gray = base::clamp ( base::mix ( a, calculate ( a, b, mode ), opacity ), 0.0f, 1.0f );
		float alpha = keep ? pixel [ 3 ] : 1.0f;
		float lit = linear ( gray ) * alpha;

		pixel [ 0 ] = pixel [ 1 ] = pixel [ 2 ] = lit;
		pixel [ 3 ] = alpha;
	}
}

float fx::compound ( float a, float b, int32_t mode ) {
	if ( mode == 0 )
		return b;

	if ( mode == 1 )
		return a + b;

	if ( mode == 2 )
		return a - b;

	if ( mode == 3 )
		return a * b;

	if ( mode == 4 )
		return base::absolute ( a - b );

	if ( mode == 5 )
		return base::least ( a, b );

	if ( mode == 6 )
		return base::most ( a, b );

	return 1.0f - ( 1.0f - a ) * ( 1.0f - b );
}

void fx::compound_arithmetic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	int32_t mode = pick_index ( values [ 1 ] [ 0 ], 7 );
	int32_t channels = pick_index ( values [ 2 ] [ 0 ], 2 );
	float original = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	if ( !other_layer ( picture, values [ 0 ] [ 0 ], when, source ) )
		return;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* from = source.rgba.data ( ) + i * 4;
		float own [ 4 ];
		float theirs [ 4 ];

		straight_of ( pixel, own );
		straight_of ( from, theirs );
		own [ 3 ] = pixel [ 3 ];
		theirs [ 3 ] = from [ 3 ];

		for ( int32_t k = 0; k < 4; k++ ) {
			bool touched = k < 3 ? channels <= 1 : channels >= 1;

			if ( touched )
				own [ k ] = base::mix ( base::clamp ( compound ( own [ k ], theirs [ k ], mode ), 0.0f, 1.0f ), own [ k ], original );
		}

		pixel [ 3 ] = own [ 3 ];

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = linear ( own [ c ] ) * own [ 3 ];
	}
}

void fx::remove_color_matting ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float back [ 3 ];

	for ( int32_t c = 0; c < 3; c++ )
		back [ c ] = linear ( values [ 0 ] [ c ] );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float alpha = pixel [ 3 ];

		if ( alpha <= 0.0f )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = base::clamp ( pixel [ c ] / alpha - back [ c ] * ( 1.0f - alpha ), 0.0f, alpha );
	}
}

void fx::channel_math_add ( ) {
	const char* const picks = "0 red, 1 green, 2 blue, 3 alpha, 4 luminance, 5 hue, 6 lightness, 7 saturation, 8 full, 9 off";
	kind& math = catalog_add ( "arithmetic", "Arithmetic", "Channel", "Combines each color channel with a fixed value by a bitwise or arithmetic operator, on 0 to 255 values.", arithmetic );

	with_number ( math, "operator", 3.0f, 0.0f, 12.0f, "0 and, 1 or, 2 xor, 3 add, 4 subtract, 5 difference, 6 min, 7 max, 8 block above, 9 block below, 10 slice, 11 multiply, 12 screen" );
	with_number ( math, "red", 0.0f, 0.0f, 255.0f, "Red value, 0 to 255" );
	with_number ( math, "green", 0.0f, 0.0f, 255.0f, "Green value, 0 to 255" );
	with_number ( math, "blue", 0.0f, 0.0f, 255.0f, "Blue value, 0 to 255" );
	with_number ( math, "clip", 1.0f, 0.0f, 1.0f, "1 clips results to 0 to 255, 0 wraps them around" );

	kind& sets = catalog_add ( "set_channels", "Set channels", "Channel", "Builds each of red, green, blue and alpha from any channel of a source layer.", set_channels );

	with_number ( sets, "source_layer", 0.0f, 0.0f, 1000000.0f, "Id of the source layer, as layer_list reports it; 0 uses this layer" );
	with_number ( sets, "red", 0.0f, 0.0f, 9.0f, picks );
	with_number ( sets, "green", 1.0f, 0.0f, 9.0f, picks );
	with_number ( sets, "blue", 2.0f, 0.0f, 9.0f, picks );
	with_number ( sets, "alpha", 3.0f, 0.0f, 9.0f, picks );

	kind& matte = catalog_add ( "set_matte", "Set matte", "Channel", "Takes the layer's transparency from any channel of another layer.", set_matte );

	with_number ( matte, "matte_layer", 0.0f, 0.0f, 1000000.0f, "Id of the layer the matte comes from, as layer_list reports it; 0 uses this layer" );
	with_number ( matte, "channel", 4.0f, 0.0f, 9.0f, picks );
	with_number ( matte, "invert", 0.0f, 0.0f, 1.0f, "1 inverts the matte" );
	with_number ( matte, "combine", 0.0f, 0.0f, 1.0f, "0 replaces the layer's transparency, 1 multiplies it" );

	with_number ( catalog_add ( "channel_combiner", "Channel combiner", "Channel", "Converts between RGB, HLS and YUV, or spreads one channel across all three.", channel_combiner ), "mode", 0.0f, 0.0f, 10.0f, "0 RGB to HLS, 1 HLS to RGB, 2 RGB to YUV, 3 YUV to RGB, 4 luminance, 5 hue, 6 lightness, 7 saturation, 8 alpha, 9 max of RGB, 10 min of RGB" );

	kind& blend = catalog_add ( "layer_blend", "Blend", "Channel", "Blends the layer with another layer by crossfading or taking only its color, tint, darker or lighter values.", layer_blend );

	with_number ( blend, "blend_layer", 0.0f, 0.0f, 1000000.0f, "Id of the layer to blend with, as layer_list reports it" );
	with_number ( blend, "mode", 0.0f, 0.0f, 4.0f, "0 crossfade, 1 color only, 2 tint only, 3 darken only, 4 lighten only" );
	with_number ( blend, "amount", 50.0f, 0.0f, 100.0f, "How much of the other layer, in percent" );

	kind& calc = catalog_add ( "calculations", "Calculations", "Channel", "Blends one channel of this layer with one channel of another layer into a gray picture.", calculations );

	with_number ( calc, "input", 4.0f, 0.0f, 9.0f, picks );
	with_number ( calc, "second_layer", 0.0f, 0.0f, 1000000.0f, "Id of the second layer, as layer_list reports it; 0 uses this layer" );
	with_number ( calc, "second_channel", 4.0f, 0.0f, 9.0f, picks );
	with_number ( calc, "opacity", 100.0f, 0.0f, 100.0f, "Strength of the second layer, in percent" );
	with_number ( calc, "mode", 1.0f, 0.0f, 8.0f, "0 normal, 1 multiply, 2 screen, 3 overlay, 4 add, 5 subtract, 6 difference, 7 darken, 8 lighten" );
	with_number ( calc, "invert_second", 0.0f, 0.0f, 1.0f, "1 inverts the second channel first" );
	with_number ( calc, "keep_transparency", 1.0f, 0.0f, 1.0f, "1 keeps the layer's transparency, 0 makes it solid" );

	kind& mixed = catalog_add ( "compound_arithmetic", "Compound arithmetic", "Channel", "Combines the layer with another layer channel by channel: add, subtract, multiply, difference, darken, lighten or screen.", compound_arithmetic );

	with_number ( mixed, "second_layer", 0.0f, 0.0f, 1000000.0f, "Id of the second layer, as layer_list reports it; 0 uses this layer" );
	with_number ( mixed, "operator", 1.0f, 0.0f, 7.0f, "0 copy, 1 add, 2 subtract, 3 multiply, 4 difference, 5 darken, 6 lighten, 7 screen" );
	with_number ( mixed, "channels", 0.0f, 0.0f, 2.0f, "0 color, 1 color and alpha, 2 alpha only" );
	with_number ( mixed, "blend_original", 0.0f, 0.0f, 100.0f, "How much of the original to keep, in percent" );

	with_color ( catalog_add ( "remove_color_matting", "Remove color matting", "Channel", "Takes out the background color baked into the soft edges of a premultiplied picture.", remove_color_matting ), "background", 0x000000, "The color the picture was matted against" );
}