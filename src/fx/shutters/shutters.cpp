#include "fx/shutters/shutters.h"
#include "fx/directed_blurs/directed_blurs.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

float fx::shutter_cost ( const base::list < float >& a, const base::list < float >& b, int32_t width, int32_t height, int32_t first, int32_t last, int32_t dx, int32_t dy ) {
	float sum = 0.0f;
	int32_t count = 0;

	for ( int32_t y = base::most ( first, -dy ); y < base::least ( last, height - dy ); y++ ) {
		for ( int32_t x = base::most ( 0, -dx ); x < base::least ( width, width - dx ); x++ ) {
			sum += base::absolute ( a [ y * width + x ] - b [ ( y + dy ) * width + x + dx ] );
			count++;
		}
	}

	return count * 4 >= width * ( last - first ) && count > 0 ? sum / static_cast < float > ( count ) : 1.0e30f;
}

bool fx::shutter_offset ( const base::list < float >& a, const base::list < float >& b, int32_t width, int32_t height, int32_t first, int32_t last, int32_t reach, float* out ) {
	float best = 1.0e30f;
	int32_t best_x = 0;
	int32_t best_y = 0;

	for ( int32_t dy = -reach; dy <= reach; dy++ ) {
		for ( int32_t dx = -reach; dx <= reach; dx++ ) {
			float cost = shutter_cost ( a, b, width, height, first, last, dx, dy );

			if ( cost < best ) {
				best = cost;
				best_x = dx;
				best_y = dy;
			}
		}
	}

	if ( best >= 1.0e29f )
		return false;

	float left = shutter_cost ( a, b, width, height, first, last, best_x - 1, best_y );
	float right = shutter_cost ( a, b, width, height, first, last, best_x + 1, best_y );
	float up = shutter_cost ( a, b, width, height, first, last, best_x, best_y - 1 );
	float down = shutter_cost ( a, b, width, height, first, last, best_x, best_y + 1 );
	float bend_x = left + right - 2.0f * best;
	float bend_y = up + down - 2.0f * best;

	out [ 0 ] = static_cast < float > ( best_x ) + ( left < 1.0e29f && right < 1.0e29f && bend_x > 0.0000001f ? base::clamp ( ( left - right ) / ( 2.0f * bend_x ), -0.5f, 0.5f ) : 0.0f );
	out [ 1 ] = static_cast < float > ( best_y ) + ( up < 1.0e29f && down < 1.0e29f && bend_y > 0.0000001f ? base::clamp ( ( up - down ) / ( 2.0f * bend_y ), -0.5f, 0.5f ) : 0.0f );

	return true;
}

void fx::shutter_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table ) {
	int32_t direction = base::clamp ( static_cast < int32_t > ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ) ), 0, 3 );
	bool sideways = direction >= 2;
	bool backward = direction == 1 || direction == 3;
	int32_t bands = values [ 2 ] [ 0 ] >= 0.5f ? shutter_bands : 1;
	int32_t reach = base::clamp ( static_cast < int32_t > ( base::ceil ( values [ 3 ] [ 0 ] / 4.0f ) ), 1, 32 );
	int32_t lines = sideways ? picture.width : picture.height;
	float rate = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 2.0f );
	double gap = 1.0 / base::most ( when.rate, 1.0 );
	float speeds [ shutter_bands ] [ 2 ] = { };
	base::list < float > now;
	base::list < float > other;
	draw::canvas frame;
	int32_t width = 0;
	int32_t height = 0;
	int32_t found [ shutter_bands ] = { };

	table.resize ( base::most ( lines, 1 ) * 4 );

	for ( int32_t i = 0; i < table.count ( ); i++ )
		table [ i ] = 0.0f;

	if ( !when.fetch )
		return;

	shake_luma ( picture, now, width, height );

	if ( sideways ) {
		base::list < float > turned;

		turned.resize ( width * height );

		for ( int32_t y = 0; y < height; y++ )
			for ( int32_t x = 0; x < width; x++ )
				turned [ x * height + y ] = now [ y * width + x ];

		now = turned;

		int32_t swap = width;

		width = height;
		height = swap;
	}

	for ( int32_t side = -1; side <= 1; side += 2 ) {
		int32_t other_width = 0;
		int32_t other_height = 0;

		if ( !when.fetch ( when.from, when.time + gap * side, frame ) || frame.width != picture.width || frame.height != picture.height )
			continue;

		shake_luma ( frame, other, other_width, other_height );

		if ( sideways ) {
			base::list < float > turned;

			turned.resize ( other_width * other_height );

			for ( int32_t y = 0; y < other_height; y++ )
				for ( int32_t x = 0; x < other_width; x++ )
					turned [ x * other_height + y ] = other [ y * other_width + x ];

			other = turned;
		}

		for ( int32_t b = 0; b < bands; b++ ) {
			float moved [ 2 ];
			int32_t first = b * height / bands;
			int32_t last = base::most ( ( b + 1 ) * height / bands, first + 1 );

			if ( !shutter_offset ( now, other, width, height, first, last, reach, moved ) )
				continue;

			speeds [ b ] [ 0 ] += moved [ 0 ] * 4.0f * static_cast < float > ( side );
			speeds [ b ] [ 1 ] += moved [ 1 ] * 4.0f * static_cast < float > ( side );
			found [ b ]++;
		}
	}

	for ( int32_t b = 0; b < bands; b++ ) {
		speeds [ b ] [ 0 ] /= static_cast < float > ( base::most ( found [ b ], 1 ) );
		speeds [ b ] [ 1 ] /= static_cast < float > ( base::most ( found [ b ], 1 ) );
	}

	for ( int32_t line = 0; line < lines; line++ ) {
		float along = ( static_cast < float > ( line ) + 0.5f ) / static_cast < float > ( lines );
		float spot = base::clamp ( along * static_cast < float > ( bands ) - 0.5f, 0.0f, static_cast < float > ( bands - 1 ) );
		int32_t low = static_cast < int32_t > ( base::floor ( spot ) );
		int32_t high = base::least ( low + 1, bands - 1 );
		float part = spot - static_cast < float > ( low );
		float speed_a = base::mix ( speeds [ low ] [ 0 ], speeds [ high ] [ 0 ], part );
		float speed_b = base::mix ( speeds [ low ] [ 1 ], speeds [ high ] [ 1 ], part );
		float late = ( along - 0.5f ) * rate * ( backward ? -1.0f : 1.0f );

		table [ line * 4 ] = ( sideways ? speed_b : speed_a ) * late;
		table [ line * 4 + 1 ] = ( sideways ? speed_a : speed_b ) * late;
	}
}

void fx::rolling_shutter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas source;
	bool sideways = values [ 1 ] [ 0 ] >= 1.5f;

	shutter_table ( picture, values, when, table );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			const float* shift = table.data ( ) + ( sideways ? x : y ) * 4;

			draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + shift [ 0 ], static_cast < float > ( y ) + 0.5f + shift [ 1 ], picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::rolling_shutter_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	shutter_table ( picture, values, when, table );
	extra [ 0 ] = values [ 1 ] [ 0 ] >= 1.5f ? 1.0f : 0.0f;
}

void fx::shutters_add ( ) {
	kind& shutter = catalog_add ( "rolling_shutter", "Rolling shutter repair", "Distort", "Straightens the lean and wobble of a rolling-shutter camera by measuring the motion against the neighboring frames and moving each line back to where it was when the frame began.", rolling_shutter );

	with_number ( shutter, "rate", 50.0f, 0.0f, 200.0f, "Share of the frame time the camera takes to read from first to last line, in percent" );
	with_number ( shutter, "scan_direction", 0.0f, 0.0f, 3.0f, "0 top to bottom, 1 bottom to top, 2 left to right, 3 right to left" );
	with_number ( shutter, "method", 1.0f, 0.0f, 1.0f, "0 one motion for the whole frame, 1 a motion for each band of lines" );
	with_number ( shutter, "search_range", 24.0f, 1.0f, 128.0f, "Largest movement between frames that is looked for, in pixels" );
	with_shade ( shutter,
		"f = item(mix(pos.y, pos.x, p8.x));"
		"out = sample(vec(pos.x + 0.5 + f.x, pos.y + 0.5 + f.y, 0, 0));" );
	prepare_named ( "rolling_shutter", rolling_shutter_prepare );
}