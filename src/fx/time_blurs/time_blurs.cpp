#include "fx/time_blurs/time_blurs.h"
#include "fx/tools/tools.h"
#include "draw/flow/flow.h"
#include "base/math/math.h"

int32_t fx::force_samples ( const float values [ param_room ] [ 4 ] ) {
	return static_cast < int32_t > ( base::clamp ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ), 2.0f, 64.0f ) );
}

double fx::force_moment ( const float values [ param_room ] [ 4 ], const context& when, int32_t index ) {
	int32_t count = force_samples ( values );
	double frame = 1.0 / base::most ( when.rate, 1.0 );
	double angle = static_cast < double > ( values [ 1 ] [ 0 ] ) / 360.0;
	double phase = static_cast < double > ( values [ 2 ] [ 0 ] ) / 360.0;

	return when.time + ( phase + angle * static_cast < double > ( index ) / static_cast < double > ( count - 1 ) ) * frame;
}

int32_t fx::wide_samples ( const float values [ param_room ] [ 4 ] ) {
	return static_cast < int32_t > ( base::clamp ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ), 0.0f, 32.0f ) + base::clamp ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ), 0.0f, 32.0f ) ) + 1;
}

double fx::wide_moment ( const float values [ param_room ] [ 4 ], const context& when, int32_t index ) {
	int32_t back = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ), 0.0f, 32.0f ) );
	double step = base::most ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ), 1.0f ) / base::most ( when.rate, 1.0 );

	return when.time + static_cast < double > ( index - back ) * step;
}

void fx::moment_frame ( const draw::canvas& picture, const context& when, double at, draw::canvas& out ) {
	if ( !when.fetch || !when.fetch ( when.from, at, out ) || out.width != picture.width || out.height != picture.height )
		copy_canvas ( picture, out );
}

void fx::force_motion_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas start;
	draw::canvas frame;
	int32_t count = force_samples ( values );
	float weight = 1.0f / static_cast < float > ( count );

	copy_canvas ( picture, start );

	for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
		picture.rgba [ i ] = 0.0f;

	for ( int32_t k = 0; k < count; k++ ) {
		moment_frame ( start, when, force_moment ( values, when, k ), frame );

		for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
			picture.rgba [ i ] += frame.rgba [ i ] * weight;
	}
}

bool fx::force_motion_blur_rounds ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table ) {
	draw::canvas frame;
	int32_t count = force_samples ( values );

	if ( round >= count )
		return false;

	moment_frame ( picture, when, force_moment ( values, when, round ), frame );
	extra [ 0 ] = 1.0f / static_cast < float > ( count );
	extra [ 1 ] = round == 0 ? 1.0f : 0.0f;
	table = frame.rgba;

	return true;
}

void fx::wide_time ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas start;
	draw::canvas frame;
	int32_t count = wide_samples ( values );
	float weight = 1.0f / static_cast < float > ( count );

	copy_canvas ( picture, start );

	for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
		picture.rgba [ i ] = 0.0f;

	for ( int32_t k = 0; k < count; k++ ) {
		moment_frame ( start, when, wide_moment ( values, when, k ), frame );

		for ( int32_t i = 0; i < picture.rgba.count ( ); i++ )
			picture.rgba [ i ] += frame.rgba [ i ] * weight;
	}
}

bool fx::wide_time_rounds ( const draw::canvas& picture, const draw::canvas& now, const float values [ param_room ] [ 4 ], const context& when, int32_t round, float* extra, base::list < float >& table ) {
	draw::canvas frame;
	int32_t count = wide_samples ( values );

	if ( round >= count )
		return false;

	moment_frame ( picture, when, wide_moment ( values, when, round ), frame );
	extra [ 0 ] = 1.0f / static_cast < float > ( count );
	extra [ 1 ] = round == 0 ? 1.0f : 0.0f;
	table = frame.rgba;

	return true;
}

void fx::pixel_vectors ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table ) {
	draw::canvas next;
	draw::flow_field field;
	float shutter = values [ 0 ] [ 0 ] / 360.0f;
	int32_t count = picture.width * picture.height;

	table.resize ( count * 4 );

	for ( int32_t i = 0; i < count * 4; i++ )
		table [ i ] = 0.0f;

	if ( !when.fetch || !when.fetch ( when.from, when.time + 1.0 / base::most ( when.rate, 1.0 ), next ) || next.width != picture.width || next.height != picture.height )
		return;

	draw::flow_estimate ( picture, next, field );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float vx = 0.0f;
			float vy = 0.0f;

			draw::flow_sample ( field, static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, vx, vy );
			table [ ( y * picture.width + x ) * 4 ] = vx * shutter;
			table [ ( y * picture.width + x ) * 4 + 1 ] = vy * shutter;
		}
	}
}

void fx::pixel_motion_blur ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas source;
	int32_t taps = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ), 2.0f, 64.0f ) );

	pixel_vectors ( picture, values, when, table );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			const float* v = table.data ( ) + ( y * picture.width + x ) * 4;
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float sum [ 4 ] = { };

			for ( int32_t k = 0; k < taps; k++ ) {
				float f = static_cast < float > ( k ) / static_cast < float > ( taps - 1 ) - 0.5f;
				float seen [ 4 ];

				draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + v [ 0 ] * f, static_cast < float > ( y ) + 0.5f + v [ 1 ] * f, seen );

				for ( int32_t c = 0; c < 4; c++ )
					sum [ c ] += seen [ c ];
			}

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = sum [ c ] / static_cast < float > ( taps );
		}
	}
}

void fx::pixel_motion_blur_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	pixel_vectors ( picture, values, when, table );
}

void fx::timewarp_frame ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::canvas& out ) {
	double rate = base::most ( when.rate, 1.0 );
	double source = values [ 1 ] [ 0 ] >= 0.5f ? static_cast < double > ( values [ 2 ] [ 0 ] ) / rate : when.time * static_cast < double > ( values [ 0 ] [ 0 ] ) / 100.0;
	double exact = source * rate;
	double whole = base::floor_wide ( exact + 0.0001 );
	float part = static_cast < float > ( base::clamp ( exact - whole, 0.0, 1.0 ) );
	int32_t method = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 3 ] [ 0 ] + 0.5f ), 0.0f, 2.0f ) );
	draw::canvas first;
	draw::canvas second;
	draw::canvas made;

	moment_frame ( picture, when, whole / rate, first );

	if ( method == 0 || part < 0.0001f ) {
		made = first;
	} else {
		moment_frame ( picture, when, ( whole + 1.0 ) / rate, second );

		if ( method == 2 ) {
			draw::flow_field field;

			draw::flow_estimate ( first, second, field );
			draw::flow_blend ( first, second, field, part, made );
		} else {
			made = first;

			for ( int32_t i = 0; i < made.rgba.count ( ); i++ )
				made.rgba [ i ] = base::mix ( first.rgba [ i ], second.rgba [ i ], part );
		}
	}

	if ( made.width != picture.width || made.height != picture.height )
		copy_canvas ( picture, made );

	int32_t left = static_cast < int32_t > ( base::clamp ( values [ 4 ] [ 0 ], 0.0f, static_cast < float > ( picture.width - 1 ) ) );
	int32_t top = static_cast < int32_t > ( base::clamp ( values [ 4 ] [ 1 ], 0.0f, static_cast < float > ( picture.height - 1 ) ) );
	int32_t right = base::most ( picture.width - 1 - static_cast < int32_t > ( base::clamp ( values [ 4 ] [ 2 ], 0.0f, static_cast < float > ( picture.width - 1 ) ) ), left );
	int32_t bottom = base::most ( picture.height - 1 - static_cast < int32_t > ( base::clamp ( values [ 4 ] [ 3 ], 0.0f, static_cast < float > ( picture.height - 1 ) ) ), top );

	copy_canvas ( made, out );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			int32_t sx = base::clamp ( x, left, right );
			int32_t sy = base::clamp ( y, top, bottom );

			if ( sx == x && sy == y )
				continue;

			for ( int32_t c = 0; c < 4; c++ )
				out.rgba [ ( y * picture.width + x ) * 4 + c ] = made.rgba [ ( sy * picture.width + sx ) * 4 + c ];
		}
	}
}

void fx::timewarp ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas made;

	timewarp_frame ( picture, values, when, made );
	copy_canvas ( made, picture );
}

void fx::timewarp_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	draw::canvas made;

	timewarp_frame ( picture, values, when, made );
	table = made.rgba;
}

void fx::time_blurs_add ( ) {
	const char* const gather = "out = under * (1 - p8.y) + item(pos.y * size.x + pos.x) * p8.x;";
	kind& force = catalog_add ( "force_motion_blur", "Force motion blur", "Time", "Blurs the layer's own motion by averaging it at several moments across a shutter, even for nested and effect-made movement.", force_motion_blur );

	with_number ( force, "motion_blur_samples", 8.0f, 2.0f, 64.0f, "Moments averaged" );
	with_number ( force, "shutter_angle", 180.0f, 0.0f, 720.0f, "How long the shutter stays open, in degrees of one frame" );
	with_number ( force, "shutter_phase", -90.0f, -720.0f, 720.0f, "When the shutter opens, in degrees of one frame from the current time" );
	with_shade ( force, gather );
	rounds_named ( "force_motion_blur", force_motion_blur_rounds );

	kind& wide = catalog_add ( "wide_time", "Wide time", "Time", "Averages the layer over a span of frames before and after the current one, for long, smeared motion.", wide_time );

	with_number ( wide, "forward_steps", 2.0f, 0.0f, 32.0f, "Frames after the current one that are averaged in" );
	with_number ( wide, "backward_steps", 2.0f, 0.0f, 32.0f, "Frames before the current one that are averaged in" );
	with_number ( wide, "step", 1.0f, 1.0f, 100.0f, "Frames between the averaged moments" );
	with_shade ( wide, gather );
	rounds_named ( "wide_time", wide_time_rounds );

	kind& pixels = catalog_add ( "pixel_motion_blur", "Pixel motion blur", "Time", "Measures how every part of the picture moves to the next frame and blurs it along that motion, like a camera shutter.", pixel_motion_blur );

	with_number ( pixels, "shutter_angle", 180.0f, 0.0f, 720.0f, "How long the shutter stays open, in degrees of one frame" );
	with_number ( pixels, "shutter_samples", 16.0f, 2.0f, 64.0f, "Samples taken along each motion" );
	with_shade ( pixels,
		"v = item(pos.y * size.x + pos.x); n = clamp(floor(p1.x + 0.5), 2, 64); sum = 0;"
		"repeat k from 0 to n - 1 { f = k / (n - 1) - 0.5; sum = sum + sample(vec(pos.x + 0.5 + v.x * f, pos.y + 0.5 + v.y * f, 0, 0)); }"
		"out = sum / n;" );
	prepare_named ( "pixel_motion_blur", pixel_motion_blur_prepare );

	const float no_crop [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	kind& warp = catalog_add ( "timewarp", "Timewarp", "Time", "Retimes the layer by a speed or a keyed source frame, showing whole frames, mixed frames or frames built from the motion between them, with source crops.", timewarp );

	with_number ( warp, "speed", 50.0f, -10000.0f, 10000.0f, "Playback speed in percent of real time" );
	with_number ( warp, "adjust_time_by", 0.0f, 0.0f, 1.0f, "0 by speed, 1 by the source frame" );
	with_number ( warp, "source_frame", 0.0f, 0.0f, 10000000.0f, "The source frame shown; key it to drive the timing" );
	with_number ( warp, "method", 2.0f, 0.0f, 2.0f, "0 whole frames, 1 frame mix, 2 pixel motion" );
	with_values ( warp, "source_crops", no_crop, 0.0f, 100000.0f, "Pixels at the left, top, right and bottom replaced by the nearest pixels inside" );
	with_shade ( warp, "out = item(pos.y * size.x + pos.x);" );
	prepare_named ( "timewarp", timewarp_prepare );
}