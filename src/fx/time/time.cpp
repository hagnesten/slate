#include "fx/time/time.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::time_echo ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	double gap = values [ 0 ] [ 0 ];
	int32_t echoes = static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f );
	float first = values [ 2 ] [ 0 ] / 100.0f;
	float decay = values [ 3 ] [ 0 ] / 100.0f;
	int32_t mode = static_cast < int32_t > ( values [ 4 ] [ 0 ] + 0.5f );
	int32_t count = picture.width * picture.height * 4;
	float total = first;
	draw::canvas earlier;

	if ( !when.fetch || echoes < 1 || base::absolute ( static_cast < float > ( gap ) ) < 0.0001f )
		return;

	for ( int32_t i = 0; i < count; i++ )
		picture.rgba [ i ] *= first;

	for ( int32_t k = 1; k <= echoes; k++ ) {
		double at = when.time + gap * static_cast < double > ( k );
		float weight = first * base::power ( decay, static_cast < float > ( k ) );

		if ( at < 0.0 || at > when.length || !when.fetch ( when.from, at, earlier ) || earlier.rgba.count ( ) != count )
			continue;

		total += weight;

		for ( int32_t i = 0; i < count; i += 4 ) {
			float* pixel = picture.rgba.data ( ) + i;
			const float* past = earlier.rgba.data ( ) + i;
			float clear_here = 1.0f - pixel [ 3 ];
			float clear_past = 1.0f - past [ 3 ] * weight;

			for ( int32_t c = 0; c < 4; c++ ) {
				float add = past [ c ] * weight;

				if ( mode == 1 )
					pixel [ c ] = base::most ( pixel [ c ], add );
				else if ( mode == 2 )
					pixel [ c ] = base::least ( pixel [ c ], add );
				else if ( mode == 3 )
					pixel [ c ] = pixel [ c ] + add - pixel [ c ] * add;
				else if ( mode == 4 )
					pixel [ c ] = pixel [ c ] + add * clear_here;
				else if ( mode == 5 )
					pixel [ c ] = add + pixel [ c ] * clear_past;
				else
					pixel [ c ] += add;
			}
		}
	}

	for ( int32_t i = 0; i < count; i++ )
		picture.rgba [ i ] = base::clamp ( mode == 6 && total > 0.0001f ? picture.rgba [ i ] / total : picture.rgba [ i ], 0.0f, 1.0f );
}

void fx::posterize_time ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	double rate = values [ 0 ] [ 0 ];
	draw::canvas held;

	if ( !when.fetch || rate <= 0.0 )
		return;

	double at = base::floor ( static_cast < float > ( when.time * rate + 0.0001 ) ) / rate;

	if ( base::absolute ( static_cast < float > ( at - when.time ) ) < 0.00001f || !when.fetch ( when.from, at, held ) || held.rgba.count ( ) != picture.rgba.count ( ) )
		return;

	picture.rgba = held.rgba;
}

void fx::time_difference ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	double offset = values [ 0 ] [ 0 ];
	float contrast = values [ 1 ] [ 0 ] / 100.0f;
	bool signed_difference = values [ 2 ] [ 0 ] < 0.5f;
	draw::canvas other;

	if ( !when.fetch || !when.fetch ( when.from, base::clamp ( when.time + offset, 0.0, when.length ), other ) || other.rgba.count ( ) != picture.rgba.count ( ) )
		return;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		const float* then = other.rgba.data ( ) + i * 4;

		for ( int32_t c = 0; c < 3; c++ ) {
			float change = ( pixel [ c ] - then [ c ] ) * contrast;

			pixel [ c ] = base::clamp ( signed_difference ? 0.5f + change : base::absolute ( change ), 0.0f, 1.0f );
		}

		pixel [ 3 ] = signed_difference ? 1.0f : base::most ( pixel [ 3 ], then [ 3 ] );
	}
}

void fx::time_displacement ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	double shift = values [ 0 ] [ 0 ];
	int32_t slices = base::clamp ( static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), 2, 64 );
	int32_t pixels = picture.width * picture.height;
	base::list < int32_t > slice_of;
	draw::canvas moment;

	if ( !when.fetch || base::absolute ( static_cast < float > ( shift ) ) < 0.0001f )
		return;

	slice_of.resize ( pixels );

	for ( int32_t i = 0; i < pixels; i++ ) {
		float rgb [ 3 ] = { 0.5f, 0.5f, 0.5f };

		if ( !color_get ( picture.rgba.data ( ) + i * 4, rgb ) ) {
			slice_of [ i ] = -1;

			continue;
		}

		slice_of [ i ] = base::clamp ( static_cast < int32_t > ( base::clamp ( luma_of ( rgb ), 0.0f, 1.0f ) * static_cast < float > ( slices - 1 ) + 0.5f ), 0, slices - 1 );
	}

	base::list < float > result = picture.rgba;

	for ( int32_t s = 0; s < slices; s++ ) {
		double at = when.time + ( static_cast < double > ( s ) / static_cast < double > ( slices - 1 ) * 2.0 - 1.0 ) * shift;
		bool used = false;

		for ( int32_t i = 0; i < pixels && !used; i++ )
			used = slice_of [ i ] == s;

		if ( !used || !when.fetch ( when.from, base::clamp ( at, 0.0, when.length ), moment ) || moment.rgba.count ( ) != picture.rgba.count ( ) )
			continue;

		for ( int32_t i = 0; i < pixels; i++ )
			if ( slice_of [ i ] == s )
				for ( int32_t c = 0; c < 4; c++ )
					result [ i * 4 + c ] = moment.rgba [ i * 4 + c ];
	}

	picture.rgba = result;
}

void fx::time_add ( ) {
	kind& echo = catalog_add ( "time_echo", "Echo", "Time", "Lays earlier or later frames of the layer over the current one, each fainter than the last, for trails and smears.", time_echo );

	with_number ( echo, "echo_time", -0.05f, -5.0f, 5.0f, "Seconds between echoes; below zero looks back in time" );
	with_number ( echo, "echoes", 6.0f, 0.0f, 50.0f, "How many echoes" );
	with_number ( echo, "starting_intensity", 100.0f, 0.0f, 100.0f, "Strength of the current frame, in percent" );
	with_number ( echo, "decay", 70.0f, 0.0f, 100.0f, "Each echo's strength against the one before, in percent" );
	with_number ( echo, "operator", 4.0f, 0.0f, 6.0f, "0 add, 1 maximum, 2 minimum, 3 screen, 4 composite in back, 5 composite in front, 6 blend" );
	with_number ( catalog_add ( "posterize_time", "Posterize time", "Time", "Holds each frame for a while so the layer moves at a lower frame rate.", posterize_time ), "frame_rate", 8.0f, 1.0f, 120.0f, "Frames per second the layer updates at" );

	kind& difference = catalog_add ( "time_difference", "Time difference", "Time", "Shows how the layer differs from itself a moment earlier or later, to find motion or line up clips.", time_difference );

	with_number ( difference, "offset", -0.04f, -5.0f, 5.0f, "Seconds to the frame compared against" );
	with_number ( difference, "contrast", 100.0f, 0.0f, 1000.0f, "Strength of the difference, in percent" );
	with_number ( difference, "absolute", 1.0f, 0.0f, 1.0f, "1 shows the size of the change, 0 shows it around middle gray" );

	kind& displace = catalog_add ( "time_displacement", "Time displacement", "Time", "Takes each pixel from a different moment by its brightness: white looks ahead, black looks back, middle gray and clear areas stay.", time_displacement );

	with_number ( displace, "max_shift", 0.5f, -5.0f, 5.0f, "Largest shift in seconds" );
	with_number ( displace, "slices", 12.0f, 2.0f, 64.0f, "How many separate moments the brightness is split into" );
}