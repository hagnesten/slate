#include "fx/grading/grading.h"
#include "fx/tools/tools.h"
#include "fx/grades/grades.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

float fx::hue_gap ( float a, float b ) {
	float gap = base::absolute ( a - b );

	gap -= 360.0f * base::floor ( gap / 360.0f );

	return base::least ( gap, 360.0f - gap );
}

float fx::hue_turn ( float delta ) {
	return delta - 360.0f * base::floor ( ( delta + 180.0f ) / 360.0f );
}

float fx::smooth_rise ( float from, float to, float value ) {
	float t = base::clamp ( ( value - from ) / ( to - from ), 0.0f, 1.0f );

	return t * t * ( 3.0f - 2.0f * t );
}

void fx::change_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float target [ 3 ] = { values [ 3 ] [ 0 ], values [ 3 ] [ 1 ], values [ 3 ] [ 2 ] };
	float aim [ 3 ];
	float tolerance = values [ 4 ] [ 0 ] / 100.0f;
	float soft = base::most ( values [ 5 ] [ 0 ] / 100.0f, 0.0001f );

	to_hsl ( target, aim );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float hsl [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		to_hsl ( rgb, hsl );

		float weight = base::clamp ( 1.0f - ( hue_gap ( hsl [ 0 ], aim [ 0 ] ) / 180.0f - tolerance ) / soft, 0.0f, 1.0f ) * base::least ( hsl [ 1 ] * 10.0f, 1.0f );

		hsl [ 0 ] += values [ 0 ] [ 0 ] * weight;
		hsl [ 1 ] = base::clamp ( hsl [ 1 ] * ( 1.0f + values [ 2 ] [ 0 ] / 100.0f * weight ), 0.0f, 1.0f );
		hsl [ 2 ] = base::clamp ( hsl [ 2 ] + values [ 1 ] [ 0 ] / 200.0f * weight, 0.0f, 1.0f );
		from_hsl ( hsl, rgb );
		color_put ( pixel, rgb );
	}
}

void fx::change_to_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float source [ 3 ] = { values [ 0 ] [ 0 ], values [ 0 ] [ 1 ], values [ 0 ] [ 2 ] };
	float goal [ 3 ] = { values [ 1 ] [ 0 ], values [ 1 ] [ 1 ], values [ 1 ] [ 2 ] };
	float from [ 3 ];
	float to [ 3 ];
	float tolerance = values [ 2 ] [ 0 ] / 100.0f;
	float soft = base::most ( values [ 3 ] [ 0 ] / 100.0f, 0.0001f );
	bool saturation = values [ 4 ] [ 0 ] >= 0.5f;
	bool lightness = values [ 4 ] [ 0 ] >= 1.5f;

	to_hsl ( source, from );
	to_hsl ( goal, to );

	float turn = hue_turn ( to [ 0 ] - from [ 0 ] );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float hsl [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		to_hsl ( rgb, hsl );

		float weight = base::clamp ( 1.0f - ( hue_gap ( hsl [ 0 ], from [ 0 ] ) / 180.0f - tolerance ) / soft, 0.0f, 1.0f ) * base::least ( hsl [ 1 ] * 10.0f, 1.0f );

		hsl [ 0 ] += turn * weight;

		if ( saturation )
			hsl [ 1 ] = base::clamp ( hsl [ 1 ] + ( to [ 1 ] - from [ 1 ] ) * weight, 0.0f, 1.0f );

		if ( lightness )
			hsl [ 2 ] = base::clamp ( hsl [ 2 ] + ( to [ 2 ] - from [ 2 ] ) * weight, 0.0f, 1.0f );

		from_hsl ( hsl, rgb );
		color_put ( pixel, rgb );
	}
}

void fx::color_balance_hls ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float hsl [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		to_hsl ( rgb, hsl );
		hsl [ 0 ] += values [ 0 ] [ 0 ];
		hsl [ 2 ] = base::clamp ( hsl [ 2 ] + values [ 1 ] [ 0 ] / 200.0f, 0.0f, 1.0f );
		hsl [ 1 ] = base::clamp ( hsl [ 1 ] * ( 1.0f + values [ 2 ] [ 0 ] / 100.0f ), 0.0f, 1.0f );
		from_hsl ( hsl, rgb );
		color_put ( pixel, rgb );
	}
}

void fx::colorama ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float cycles = values [ 0 ] [ 0 ];
	float phase = values [ 1 ] [ 0 ] / 360.0f;
	float blend = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	int32_t palette = base::clamp ( static_cast < int32_t > ( values [ 3 ] [ 0 ] + 0.5f ), 0, 3 );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float made [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float t = luma_of ( rgb ) * cycles + phase;

		t -= base::floor ( t );

		if ( palette == 0 ) {
			float hsl [ 3 ] = { t * 360.0f, 1.0f, 0.5f };

			from_hsl ( hsl, made );
		} else if ( palette == 1 ) {
			made [ 0 ] = base::clamp ( t * 3.0f, 0.0f, 1.0f );
			made [ 1 ] = base::clamp ( t * 3.0f - 1.0f, 0.0f, 1.0f );
			made [ 2 ] = base::clamp ( t * 3.0f - 2.0f, 0.0f, 1.0f );
		} else if ( palette == 2 ) {
			made [ 0 ] = base::clamp ( t * 3.0f - 2.0f, 0.0f, 1.0f );
			made [ 1 ] = base::clamp ( t * 3.0f - 1.0f, 0.0f, 1.0f );
			made [ 2 ] = base::clamp ( t * 3.0f, 0.0f, 1.0f );
		} else {
			made [ 0 ] = made [ 1 ] = made [ 2 ] = t;
		}

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::mix ( rgb [ c ], made [ c ], blend );

		color_put ( pixel, rgb );
	}
}

void fx::selective_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t family = base::clamp ( static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), 0, 8 );
	float black = values [ 4 ] [ 0 ] / 100.0f;
	float shifts [ 3 ] = { values [ 1 ] [ 0 ] / 100.0f + black, values [ 2 ] [ 0 ] / 100.0f + black, values [ 3 ] [ 0 ] / 100.0f + black };

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];
		float hsl [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		to_hsl ( rgb, hsl );

		float high = base::most ( rgb [ 0 ], base::most ( rgb [ 1 ], rgb [ 2 ] ) );
		float low = base::least ( rgb [ 0 ], base::least ( rgb [ 1 ], rgb [ 2 ] ) );
		float chroma = high - low;
		float light = luma_of ( rgb );
		float weight = 0.0f;

		if ( family < 6 )
			weight = base::clamp ( 1.0f - hue_gap ( hsl [ 0 ], static_cast < float > ( family ) * 60.0f ) / 60.0f, 0.0f, 1.0f ) * chroma;
		else if ( family == 6 )
			weight = base::clamp ( ( light - 0.5f ) * 2.0f, 0.0f, 1.0f );
		else if ( family == 7 )
			weight = ( 1.0f - chroma ) * ( 1.0f - base::absolute ( 2.0f * light - 1.0f ) );
		else
			weight = base::clamp ( ( 0.5f - light ) * 2.0f, 0.0f, 1.0f );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ] - shifts [ c ] * weight, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::broadcast_colors ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	bool darken = values [ 0 ] [ 0 ] >= 0.5f;
	float limit = values [ 1 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float y = 0.299f * rgb [ 0 ] + 0.587f * rgb [ 1 ] + 0.114f * rgb [ 2 ];
		float in_phase = 0.596f * rgb [ 0 ] - 0.274f * rgb [ 1 ] - 0.322f * rgb [ 2 ];
		float quadrature = 0.211f * rgb [ 0 ] - 0.523f * rgb [ 1 ] + 0.312f * rgb [ 2 ];
		float chroma = base::root ( in_phase * in_phase + quadrature * quadrature );
		float over = y + chroma - limit;

		if ( over < 0.0000001f )
			continue;

		if ( darken ) {
			for ( int32_t c = 0; c < 3; c++ )
				rgb [ c ] = base::clamp ( rgb [ c ] - over, 0.0f, 1.0f );
		} else {
			float scale = base::clamp ( ( limit - y ) / base::most ( chroma, 0.000001f ), 0.0f, 1.0f );

			in_phase *= scale;
			quadrature *= scale;
			rgb [ 0 ] = base::clamp ( y + 0.956f * in_phase + 0.621f * quadrature, 0.0f, 1.0f );
			rgb [ 1 ] = base::clamp ( y - 0.272f * in_phase - 0.647f * quadrature, 0.0f, 1.0f );
			rgb [ 2 ] = base::clamp ( y - 1.106f * in_phase + 1.703f * quadrature, 0.0f, 1.0f );
		}

		color_put ( pixel, rgb );
	}
}

void fx::video_limiter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float low = values [ 0 ] [ 0 ] / 100.0f;
	float high = values [ 1 ] [ 0 ] / 100.0f;
	float most = values [ 2 ] [ 0 ] / 200.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float y = 0.2126f * rgb [ 0 ] + 0.7152f * rgb [ 1 ] + 0.0722f * rgb [ 2 ];
		float blue = ( rgb [ 2 ] - y ) / 1.8556f;
		float red = ( rgb [ 0 ] - y ) / 1.5748f;
		float kept = base::clamp ( y, low, high );
		float chroma = base::root ( blue * blue + red * red );
		float scale = base::least ( 1.0f, most / base::most ( chroma, 0.000000001f ) );

		if ( base::absolute ( kept - y ) < 0.0000001f && 1.0f - scale < 0.0000001f )
			continue;

		blue *= scale;
		red *= scale;
		rgb [ 0 ] = kept + 1.5748f * red;
		rgb [ 2 ] = kept + 1.8556f * blue;
		rgb [ 1 ] = ( kept - 0.2126f * rgb [ 0 ] - 0.0722f * rgb [ 2 ] ) / 0.7152f;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ], 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::color_offset ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t overflow = base::clamp ( static_cast < int32_t > ( values [ 3 ] [ 0 ] + 0.5f ), 0, 2 );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ ) {
			float moved = rgb [ c ] + values [ c ] [ 0 ] / 360.0f;

			if ( overflow == 0 ) {
				moved -= base::floor ( moved );
			} else if ( overflow == 1 ) {
				moved = base::clamp ( moved, 0.0f, 1.0f );
			} else {
				float half = moved * 0.5f;

				half -= base::floor ( half );
				moved = 1.0f - base::absolute ( 2.0f * half - 1.0f );
			}

			rgb [ c ] = moved;
		}

		color_put ( pixel, rgb );
	}
}

void fx::kernel ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas original;
	float divide = values [ 3 ] [ 0 ];
	float offset = values [ 4 ] [ 0 ] / 100.0f;

	if ( base::absolute ( divide ) <= 0.0001f )
		divide = 1.0f;

	copy_canvas ( picture, original );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float sum [ 3 ] = { };

			for ( int32_t dy = -1; dy <= 1; dy++ ) {
				for ( int32_t dx = -1; dx <= 1; dx++ ) {
					const float* from = original.rgba.data ( ) + ( base::clamp ( y + dy, 0, picture.height - 1 ) * picture.width + base::clamp ( x + dx, 0, picture.width - 1 ) ) * 4;
					float weight = values [ dy + 1 ] [ dx + 1 ];

					for ( int32_t c = 0; c < 3; c++ )
						sum [ c ] += from [ c ] * weight;
				}
			}

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = base::clamp ( sum [ c ] / divide + offset * pixel [ 3 ], 0.0f, pixel [ 3 ] );
		}
	}
}

void fx::color_neutralizer ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = values [ 3 ] [ 0 ] / 100.0f;
	float fixes [ 3 ] [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {
		float tone [ 3 ] = { values [ k ] [ 0 ], values [ k ] [ 1 ], values [ k ] [ 2 ] };
		float gray = luma_of ( tone );

		for ( int32_t c = 0; c < 3; c++ )
			fixes [ k ] [ c ] = gray - tone [ c ];
	}

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float light = luma_of ( rgb );
		float shadow = ( 1.0f - light ) * ( 1.0f - light );
		float bright = light * light;
		float middle = base::most ( 1.0f - shadow - bright, 0.0f );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ] + amount * ( shadow * fixes [ 0 ] [ c ] + middle * fixes [ 1 ] [ c ] + bright * fixes [ 2 ] [ c ] ), 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

void fx::arbitrary_map ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float frequency = values [ 0 ] [ 0 ];
	float phase = values [ 1 ] [ 0 ] * base::pi / 180.0f;
	float amount = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	int32_t channel = base::clamp ( static_cast < int32_t > ( values [ 3 ] [ 0 ] + 0.5f ), 0, 3 );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ ) {
			if ( channel != 0 && channel != c + 1 )
				continue;

			float angle = base::pi * rgb [ c ] * frequency + phase;

			angle -= base::floor ( angle / ( 2.0f * base::pi ) ) * 2.0f * base::pi;
			rgb [ c ] = base::mix ( rgb [ c ], 0.5f - 0.5f * base::cosine ( angle ), amount );
		}

		color_put ( pixel, rgb );
	}
}

void fx::basic_correction ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float gain = base::power ( 2.0f, values [ 2 ] [ 0 ] );
	float warm = values [ 0 ] [ 0 ] * 0.003f;
	float green = values [ 1 ] [ 0 ] * 0.003f;
	float contrast = 1.0f + values [ 3 ] [ 0 ] / 100.0f;
	float highlights = values [ 4 ] [ 0 ] / 200.0f;
	float shadows = values [ 5 ] [ 0 ] / 200.0f;
	float saturation = values [ 6 ] [ 0 ] / 100.0f;
	float vibrance = values [ 7 ] [ 0 ] / 100.0f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		float scale [ 3 ] = { gain * ( 1.0f + warm ), gain * ( 1.0f - green ), gain * ( 1.0f - warm ) };

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( ( encoded ( linear ( rgb [ c ] ) * scale [ c ] ) - 0.5f ) * contrast + 0.5f, 0.0f, 1.0f );

		float light = luma_of ( rgb );
		float bright = smooth_rise ( 0.5f, 1.0f, light );
		float dark = 1.0f - smooth_rise ( 0.0f, 0.5f, light );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( rgb [ c ] + highlights * bright + shadows * dark, 0.0f, 1.0f );

		light = luma_of ( rgb );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( light + ( rgb [ c ] - light ) * saturation, 0.0f, 1.0f );

		float high = base::most ( rgb [ 0 ], base::most ( rgb [ 1 ], rgb [ 2 ] ) );
		float low = base::least ( rgb [ 0 ], base::least ( rgb [ 1 ], rgb [ 2 ] ) );
		float push = 1.0f + vibrance * ( 1.0f - ( high - low ) );

		light = luma_of ( rgb );

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::clamp ( light + ( rgb [ c ] - light ) * push, 0.0f, 1.0f );

		color_put ( pixel, rgb );
	}
}

bool fx::channel_bounds ( const draw::canvas& picture, float black, float white, float* low, float* range ) {
	int32_t* counts = static_cast < int32_t* > ( base::allocate ( 3 * 256 * sizeof ( int32_t ) ) );
	int32_t total = 0;

	base::fill ( counts, 0, 3 * 256 * sizeof ( int32_t ) );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float rgb [ 3 ];

		if ( !color_get ( picture.rgba.data ( ) + i * 4, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			counts [ c * 256 + base::clamp ( static_cast < int32_t > ( rgb [ c ] * 255.0f + 0.5f ), 0, 255 ) ]++;

		total++;
	}

	for ( int32_t c = 0; c < 3; c++ ) {
		const int32_t* bins = counts + c * 256;
		int32_t skip_low = static_cast < int32_t > ( static_cast < float > ( total ) * base::clamp ( black, 0.0f, 25.0f ) / 100.0f );
		int32_t skip_high = static_cast < int32_t > ( static_cast < float > ( total ) * base::clamp ( white, 0.0f, 25.0f ) / 100.0f );
		int32_t bottom = 0;
		int32_t top = 255;

		for ( int32_t seen = 0; bottom < 255 && seen + bins [ bottom ] <= skip_low; bottom++ )
			seen += bins [ bottom ];

		for ( int32_t seen = 0; top > bottom && seen + bins [ top ] <= skip_high; top-- )
			seen += bins [ top ];

		low [ c ] = top > bottom ? static_cast < float > ( bottom ) / 255.0f : 0.0f;
		range [ c ] = top > bottom ? static_cast < float > ( top - bottom ) / 255.0f : 1.0f;
	}

	base::release ( counts );

	return total >= 1;
}

void fx::auto_color ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float low [ 3 ];
	float range [ 3 ];
	float blend = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	if ( !channel_bounds ( picture, values [ 0 ] [ 0 ], values [ 1 ] [ 0 ], low, range ) )
		return;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float rgb [ 3 ];

		if ( !color_get ( pixel, rgb ) )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = base::mix ( rgb [ c ], base::clamp ( ( rgb [ c ] - low [ c ] ) / range [ c ], 0.0f, 1.0f ), blend );

		color_put ( pixel, rgb );
	}
}

void fx::grading_add ( ) {
	const float identity_top [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	const float identity_middle [ 4 ] = { 0.0f, 1.0f, 0.0f, 0.0f };
	kind& change = catalog_add ( "change_color", "Change color", "Color", "Shifts the hue, lightness and saturation of one color range, leaving the rest alone.", change_color );

	with_number ( change, "hue", 0.0f, -360.0f, 360.0f, "Hue shift in degrees" );
	with_number ( change, "lightness", 0.0f, -100.0f, 100.0f, "Lightness change, -100 to 100" );
	with_number ( change, "saturation", 0.0f, -100.0f, 100.0f, "Saturation change, -100 to 100" );
	with_color ( change, "color", 0xD04040, "The color range to change" );
	with_number ( change, "tolerance", 15.0f, 0.0f, 100.0f, "How far in hue still counts fully, in percent of the wheel's half" );
	with_number ( change, "softness", 10.0f, 0.0f, 100.0f, "Width of the soft edge past the tolerance, in percent" );

	kind& swap = catalog_add ( "change_to_color", "Change to color", "Color", "Turns one color range into another color, keeping shading.", change_to_color );

	with_color ( swap, "from", 0xD04040, "The color range to change" );
	with_color ( swap, "to", 0x40A0FF, "The color it becomes" );
	with_number ( swap, "tolerance", 15.0f, 0.0f, 100.0f, "How far in hue still counts fully, in percent of the wheel's half" );
	with_number ( swap, "softness", 10.0f, 0.0f, 100.0f, "Width of the soft edge past the tolerance, in percent" );
	with_number ( swap, "change", 0.0f, 0.0f, 2.0f, "0 changes hue, 1 hue and saturation, 2 hue, saturation and lightness" );

	kind& balance = catalog_add ( "color_balance_hls", "Color balance (HLS)", "Color", "Turns the hue and changes lightness and saturation across the whole layer.", color_balance_hls );

	with_number ( balance, "hue", 0.0f, -360.0f, 360.0f, "Hue turn in degrees" );
	with_number ( balance, "lightness", 0.0f, -100.0f, 100.0f, "Lightness change, -100 to 100" );
	with_number ( balance, "saturation", 0.0f, -100.0f, 100.0f, "Saturation change, -100 to 100" );

	kind& cycle = catalog_add ( "colorama", "Colorama", "Color", "Remaps the layer's brightness through a cycling palette for psychedelic, heat-map or banded looks.", colorama );

	with_number ( cycle, "cycles", 1.0f, 0.0f, 20.0f, "How many times the palette repeats from black to white" );
	with_number ( cycle, "phase", 0.0f, -3600.0f, 3600.0f, "Turns the palette, in degrees; animate it to cycle the colors" );
	with_number ( cycle, "blend", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( cycle, "palette", 0.0f, 0.0f, 3.0f, "0 hue wheel, 1 fire, 2 ice, 3 gray" );

	kind& selective = catalog_add ( "selective_color", "Selective color", "Color", "Adds or removes cyan, magenta, yellow and black in one color family, like a print correction.", selective_color );

	with_number ( selective, "colors", 0.0f, 0.0f, 8.0f, "0 reds, 1 yellows, 2 greens, 3 cyans, 4 blues, 5 magentas, 6 whites, 7 neutrals, 8 blacks" );
	with_number ( selective, "cyan", 0.0f, -100.0f, 100.0f, "Cyan, -100 to 100" );
	with_number ( selective, "magenta", 0.0f, -100.0f, 100.0f, "Magenta, -100 to 100" );
	with_number ( selective, "yellow", 0.0f, -100.0f, 100.0f, "Yellow, -100 to 100" );
	with_number ( selective, "black", 0.0f, -100.0f, 100.0f, "Black, -100 to 100" );

	kind& broadcast = catalog_add ( "broadcast_colors", "Broadcast colors", "Color", "Keeps the signal of each pixel under a broadcast limit by lowering saturation or brightness only where it is too hot.", broadcast_colors );

	with_number ( broadcast, "method", 0.0f, 0.0f, 1.0f, "0 lowers saturation, 1 lowers brightness" );
	with_number ( broadcast, "limit", 110.0f, 90.0f, 120.0f, "Highest signal allowed, in IRE" );

	kind& limiter = catalog_add ( "video_limiter", "Video limiter", "Color", "Clamps brightness to a legal range and caps color strength, for broadcast delivery.", video_limiter );

	with_number ( limiter, "luma_min", 0.0f, 0.0f, 50.0f, "Lowest brightness, in percent" );
	with_number ( limiter, "luma_max", 100.0f, 50.0f, 100.0f, "Highest brightness, in percent" );
	with_number ( limiter, "chroma_max", 100.0f, 0.0f, 100.0f, "Strongest color allowed, in percent" );

	kind& offset = catalog_add ( "color_offset", "Color offset", "Color", "Rotates each channel's values around the range, wrapping, clamping or mirroring past white.", color_offset );

	with_number ( offset, "red_phase", 0.0f, -360.0f, 360.0f, "Red offset in degrees of the full range" );
	with_number ( offset, "green_phase", 0.0f, -360.0f, 360.0f, "Green offset in degrees of the full range" );
	with_number ( offset, "blue_phase", 0.0f, -360.0f, 360.0f, "Blue offset in degrees of the full range" );
	with_number ( offset, "overflow", 0.0f, 0.0f, 2.0f, "0 wraps around, 1 clamps, 2 mirrors back" );

	kind& matrix = catalog_add ( "kernel", "Kernel", "Color", "Runs a 3 x 3 convolution over the picture for custom sharpening, embossing or edge finding.", kernel );

	with_values ( matrix, "top_row", identity_top, -100.0f, 100.0f, "Weights left, middle and right of the row above" );
	with_values ( matrix, "middle_row", identity_middle, -100.0f, 100.0f, "Weights left, middle and right of the pixel's own row" );
	with_values ( matrix, "bottom_row", identity_top, -100.0f, 100.0f, "Weights left, middle and right of the row below" );
	with_number ( matrix, "divisor", 1.0f, -100.0f, 100.0f, "The sum is divided by this; 0 counts as 1" );
	with_number ( matrix, "offset", 0.0f, -100.0f, 100.0f, "Brightness added after dividing, in percent" );

	kind& neutral = catalog_add ( "color_neutralizer", "Color neutralizer", "Color", "Removes a color cast separately in the shadows, midtones and highlights by naming the colors that should be gray.", color_neutralizer );

	with_color ( neutral, "shadows", 0x000000, "A shadow color that should be neutral" );
	with_color ( neutral, "midtones", 0x808080, "A midtone color that should be neutral" );
	with_color ( neutral, "highlights", 0xFFFFFF, "A highlight color that should be neutral" );
	with_number ( neutral, "amount", 100.0f, 0.0f, 200.0f, "Strength in percent" );

	kind& mapped = catalog_add ( "arbitrary_map", "Arbitrary map", "Color", "Remaps channel values through a repeating curve for solarized, banded or inverted tones.", arbitrary_map );

	with_number ( mapped, "frequency", 1.0f, 0.0f, 20.0f, "How many times the curve rises and falls across the range" );
	with_number ( mapped, "phase", 0.0f, -360.0f, 360.0f, "Shifts the curve, in degrees" );
	with_number ( mapped, "amount", 100.0f, 0.0f, 100.0f, "Strength in percent" );
	with_number ( mapped, "channel", 0.0f, 0.0f, 3.0f, "0 all channels, 1 red, 2 green, 3 blue" );

	kind& basic = catalog_add ( "basic_correction", "Basic correction", "Color", "One-stop grade in the order a colorist works: white balance, exposure, contrast, highlights, shadows, saturation and vibrance.", basic_correction );

	with_number ( basic, "temperature", 0.0f, -100.0f, 100.0f, "Cooler to warmer" );
	with_number ( basic, "tint", 0.0f, -100.0f, 100.0f, "Magenta to green" );
	with_number ( basic, "exposure", 0.0f, -5.0f, 5.0f, "Exposure in stops" );
	with_number ( basic, "contrast", 0.0f, -100.0f, 100.0f, "Contrast, -100 to 100" );
	with_number ( basic, "highlights", 0.0f, -100.0f, 100.0f, "Brighter or darker highlights" );
	with_number ( basic, "shadows", 0.0f, -100.0f, 100.0f, "Brighter or darker shadows" );
	with_number ( basic, "saturation", 100.0f, 0.0f, 200.0f, "Saturation in percent" );
	with_number ( basic, "vibrance", 0.0f, -100.0f, 100.0f, "Boosts muted colors more than vivid ones" );

	kind& automatic = catalog_add ( "auto_color", "Auto color", "Color", "Stretches each channel on its own to the full range, removing casts and flat contrast in one step.", auto_color );

	with_number ( automatic, "black_clip", 0.1f, 0.0f, 10.0f, "Share of pixels allowed to clip to black, in percent" );
	with_number ( automatic, "white_clip", 0.1f, 0.0f, 10.0f, "Share of pixels allowed to clip to white, in percent" );
	with_number ( automatic, "blend", 100.0f, 0.0f, 100.0f, "Strength in percent" );

	with_number ( catalog_add ( "auto_contrast", "Auto contrast", "Color", "Stretches brightness to the full range without changing the balance of the colors.", auto_levels ), "clip", 0.5f, 0.0f, 25.0f, "Share of pixels allowed to clip at each end, in percent" );
}