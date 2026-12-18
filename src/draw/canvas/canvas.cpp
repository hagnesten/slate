#include "draw/canvas/canvas.h"
#include "draw/working/working.h"
#include "media/color/spaces/spaces.h"
#include "base/matrix/matrix.h"
#include "base/math/math.h"
#include "base/memory/memory.h"
#include "host/threads/threads.h"

draw::tone_table draw::tone_shared;

draw::region draw::region_now;

draw::place_state draw::place_now;

bool draw::region_applies ( const canvas& target ) {
	return region_now.on && target.width == region_now.width && target.height == region_now.height;
}

void draw::region_rows ( const canvas& target, int32_t& y0, int32_t& y1 ) {
	if ( !region_applies ( target ) )
		return;

	y0 = base::most ( y0, region_now.y0 );
	y1 = base::least ( y1, region_now.y1 );
}

void draw::region_columns ( const canvas& target, int32_t& x0, int32_t& x1 ) {
	if ( !region_applies ( target ) )
		return;

	x0 = base::most ( x0, region_now.x0 );
	x1 = base::least ( x1, region_now.x1 );
}

float draw::to_linear ( float encoded ) {
	encoded = base::clamp ( encoded, 0.0f, 1.0f );

	return encoded <= 0.04045f ? encoded / 12.92f : base::power ( ( encoded + 0.055f ) / 1.055f, 2.4f );
}

float draw::to_encoded ( float linear ) {
	linear = base::clamp ( linear, 0.0f, 1.0f );

	return linear <= 0.0031308f ? linear * 12.92f : 1.055f * base::power ( linear, 1.0f / 2.4f ) - 0.055f;
}

void draw::canvas_size ( canvas& target, int32_t width, int32_t height ) {
	target.width = width;
	target.height = height;
	target.rgba.resize ( width * height * 4 );
}

void draw::clear_value ( const float* encoded_rgba, float* out ) {
	float alpha = base::clamp ( encoded_rgba [ 3 ], 0.0f, 1.0f );
	float linear [ 3 ];

	working_color ( encoded_rgba, linear );
	out [ 0 ] = linear [ 0 ] * alpha;
	out [ 1 ] = linear [ 1 ] * alpha;
	out [ 2 ] = linear [ 2 ] * alpha;
	out [ 3 ] = alpha;
}

void draw::canvas_flood ( canvas& target, const float* value ) {
	canvas_fill_job job;

	job.target = &target;
	job.value [ 0 ] = value [ 0 ];
	job.value [ 1 ] = value [ 1 ];
	job.value [ 2 ] = value [ 2 ];
	job.value [ 3 ] = value [ 3 ];
	host::share_rows ( canvas_fill_rows, &job, target.height );
}

void draw::canvas_clear ( canvas& target, const float* encoded_rgba ) {
	float value [ 4 ];

	clear_value ( encoded_rgba, value );
	canvas_flood ( target, value );
}

bool draw::box_empty ( const box& which ) {
	return !which.whole && ( which.x1 <= which.x0 || which.y1 <= which.y0 );
}

void draw::box_add ( box& into, int32_t x0, int32_t y0, int32_t x1, int32_t y1 ) {
	if ( into.whole || x1 <= x0 || y1 <= y0 )
		return;

	if ( box_empty ( into ) ) {
		into.x0 = x0;
		into.y0 = y0;
		into.x1 = x1;
		into.y1 = y1;

		return;
	}

	into.x0 = base::least ( into.x0, x0 );
	into.y0 = base::least ( into.y0, y0 );
	into.x1 = base::most ( into.x1, x1 );
	into.y1 = base::most ( into.y1, y1 );
}

void draw::box_join ( box& into, const box& other ) {
	if ( other.whole )
		into.whole = true;
	else
		box_add ( into, other.x0, other.y0, other.x1, other.y1 );
}

void draw::box_fit ( box& which, int32_t width, int32_t height ) {
	if ( which.whole ) {
		which.x0 = 0;
		which.y0 = 0;
		which.x1 = width;
		which.y1 = height;

		return;
	}

	which.x0 = base::clamp ( which.x0, 0, width );
	which.y0 = base::clamp ( which.y0, 0, height );
	which.x1 = base::clamp ( which.x1, which.x0, width );
	which.y1 = base::clamp ( which.y1, which.y0, height );
}

void draw::canvas_wipe ( canvas& target, const box& inside ) {
	box fitted = inside;

	box_fit ( fitted, target.width, target.height );

	if ( fitted.x1 <= fitted.x0 )
		return;

	for ( int32_t y = fitted.y0; y < fitted.y1; y++ )
		base::fill ( target.rgba.data ( ) + ( static_cast < int64_t > ( y ) * target.width + fitted.x0 ) * 4, 0, static_cast < size_t > ( fitted.x1 - fitted.x0 ) * 4 * sizeof ( float ) );
}

void draw::canvas_fill_rows ( void* context, int32_t first, int32_t last ) {
	canvas_fill_job& job = *static_cast < canvas_fill_job* > ( context );
	float* pixel = job.target->rgba.data ( ) + static_cast < int64_t > ( first ) * job.target->width * 4;
	float* end = job.target->rgba.data ( ) + static_cast < int64_t > ( last ) * job.target->width * 4;

	for ( ; pixel < end; pixel += 4 ) {
		pixel [ 0 ] = job.value [ 0 ];
		pixel [ 1 ] = job.value [ 1 ];
		pixel [ 2 ] = job.value [ 2 ];
		pixel [ 3 ] = job.value [ 3 ];
	}
}

float draw::quad_cover ( const affine& inverse, float width, float height, int32_t px, int32_t py ) {
	int32_t inside = 0;

	for ( int32_t corner = 0; corner < 4; corner++ ) {
		float lx = 0.0f;
		float ly = 0.0f;

		affine_apply ( inverse, static_cast < float > ( px + ( corner & 1 ) ), static_cast < float > ( py + ( corner >> 1 ) ), lx, ly );

		if ( lx >= 0.0f && ly >= 0.0f && lx <= width && ly <= height )
			inside++;
	}

	if ( inside == 4 )
		return 1.0f;

	int32_t hits = 0;

	for ( int32_t sample = 0; sample < 64; sample++ ) {
		float lx = 0.0f;
		float ly = 0.0f;

		affine_apply ( inverse, static_cast < float > ( px ) + ( static_cast < float > ( sample & 7 ) + 0.5f ) * 0.125f, static_cast < float > ( py ) + ( static_cast < float > ( sample >> 3 ) + 0.5f ) * 0.125f, lx, ly );

		if ( lx >= 0.0f && ly >= 0.0f && lx < width && ly < height )
			hits++;
	}

	return static_cast < float > ( hits ) / 64.0f;
}

void draw::canvas_quad ( canvas& target, const affine& place, float width, float height, const float* encoded_rgba, float opacity ) {
	affine inverse;
	float low_x = 1.0e30f;
	float low_y = 1.0e30f;
	float high_x = -1.0e30f;
	float high_y = -1.0e30f;
	float alpha = base::clamp ( encoded_rgba [ 3 ] * opacity, 0.0f, 1.0f );
	float linear [ 3 ];

	working_color ( encoded_rgba, linear );

	float r = linear [ 0 ];
	float g = linear [ 1 ];
	float b = linear [ 2 ];

	if ( alpha <= 0.0f || width <= 0.0f || height <= 0.0f || !affine_invert ( place, inverse ) )
		return;

	for ( int32_t corner = 0; corner < 4; corner++ ) {
		float x = 0.0f;
		float y = 0.0f;

		affine_apply ( place, corner & 1 ? width : 0.0f, corner >> 1 ? height : 0.0f, x, y );
		low_x = base::least ( low_x, x );
		low_y = base::least ( low_y, y );
		high_x = base::most ( high_x, x );
		high_y = base::most ( high_y, y );
	}

	int32_t x0 = base::most ( static_cast < int32_t > ( base::floor ( low_x ) ), 0 );
	int32_t y0 = base::most ( static_cast < int32_t > ( base::floor ( low_y ) ), 0 );
	int32_t x1 = base::least ( static_cast < int32_t > ( base::ceil ( high_x ) ), target.width );
	int32_t y1 = base::least ( static_cast < int32_t > ( base::ceil ( high_y ) ), target.height );

	for ( int32_t y = y0; y < y1; y++ ) {
		for ( int32_t x = x0; x < x1; x++ ) {
			float cover = quad_cover ( inverse, width, height, x, y ) * alpha;

			if ( cover <= 0.0f )
				continue;

			float* pixel = target.rgba.data ( ) + ( y * target.width + x ) * 4;
			float keep = 1.0f - cover;

			pixel [ 0 ] = r * cover + pixel [ 0 ] * keep;
			pixel [ 1 ] = g * cover + pixel [ 1 ] * keep;
			pixel [ 2 ] = b * cover + pixel [ 2 ] * keep;
			pixel [ 3 ] = cover + pixel [ 3 ] * keep;
		}
	}
}

void draw::canvas_sample ( const canvas& from, float x, float y, float* out ) {
	float fx = x - 0.5f;
	float fy = y - 0.5f;
	float left = base::floor ( fx );
	float top = base::floor ( fy );
	float tx = fx - left;
	float ty = fy - top;
	int32_t x0 = static_cast < int32_t > ( left );
	int32_t y0 = static_cast < int32_t > ( top );

	out [ 0 ] = 0.0f;
	out [ 1 ] = 0.0f;
	out [ 2 ] = 0.0f;
	out [ 3 ] = 0.0f;

	for ( int32_t corner = 0; corner < 4; corner++ ) {
		int32_t sx = x0 + ( corner & 1 );
		int32_t sy = y0 + ( corner >> 1 );
		float weight = ( corner & 1 ? tx : 1.0f - tx ) * ( corner >> 1 ? ty : 1.0f - ty );

		if ( sx < 0 || sy < 0 || sx >= from.width || sy >= from.height || weight <= 0.0f )
			continue;

		const float* pixel = from.rgba.data ( ) + ( sy * from.width + sx ) * 4;

		out [ 0 ] += pixel [ 0 ] * weight;
		out [ 1 ] += pixel [ 1 ] * weight;
		out [ 2 ] += pixel [ 2 ] * weight;
		out [ 3 ] += pixel [ 3 ] * weight;
	}
}

void draw::canvas_sample_near ( const canvas& from, float x, float y, float* out ) {
	int32_t sx = static_cast < int32_t > ( base::floor ( x ) );
	int32_t sy = static_cast < int32_t > ( base::floor ( y ) );

	if ( sx < 0 || sy < 0 || sx >= from.width || sy >= from.height ) {
		out [ 0 ] = 0.0f;
		out [ 1 ] = 0.0f;
		out [ 2 ] = 0.0f;
		out [ 3 ] = 0.0f;

		return;
	}

	const float* pixel = from.rgba.data ( ) + ( static_cast < int64_t > ( sy ) * from.width + sx ) * 4;

	out [ 0 ] = pixel [ 0 ];
	out [ 1 ] = pixel [ 1 ];
	out [ 2 ] = pixel [ 2 ];
	out [ 3 ] = pixel [ 3 ];
}

void draw::canvas_place ( canvas& target, const canvas& from, const affine& place ) {
	affine inverse;
	float low_x = 1.0e30f;
	float low_y = 1.0e30f;
	float high_x = -1.0e30f;
	float high_y = -1.0e30f;

	if ( from.width < 1 || from.height < 1 || !affine_invert ( place, inverse ) )
		return;

	for ( int32_t corner = 0; corner < 4; corner++ ) {
		float x = 0.0f;
		float y = 0.0f;

		affine_apply ( place, corner & 1 ? static_cast < float > ( from.width ) : 0.0f, corner >> 1 ? static_cast < float > ( from.height ) : 0.0f, x, y );
		low_x = base::least ( low_x, x );
		low_y = base::least ( low_y, y );
		high_x = base::most ( high_x, x );
		high_y = base::most ( high_y, y );
	}

	float shrink = base::root ( base::absolute ( inverse.a * inverse.d - inverse.b * inverse.c ) );
	int32_t taps = base::clamp ( static_cast < int32_t > ( base::ceil ( shrink - 0.001f ) ), 1, 4 );
	int32_t x0 = base::most ( static_cast < int32_t > ( base::floor ( low_x ) ) - 1, 0 );
	int32_t y0 = base::most ( static_cast < int32_t > ( base::floor ( low_y ) ) - 1, 0 );
	int32_t x1 = base::least ( static_cast < int32_t > ( base::ceil ( high_x ) ) + 1, target.width );
	int32_t y1 = base::least ( static_cast < int32_t > ( base::ceil ( high_y ) ) + 1, target.height );

	region_rows ( target, y0, y1 );
	region_columns ( target, x0, x1 );

	if ( y1 <= y0 || x1 <= x0 )
		return;

	canvas_place_job job;

	job.target = &target;
	job.from = &from;
	job.inverse = inverse;
	job.rough = place_now.rough;
	job.taps = job.rough ? 1 : taps;
	job.x0 = x0;
	job.x1 = x1;
	job.y0 = y0;

	float near_x = base::round ( inverse.x );
	float near_y = base::round ( inverse.y );
	bool whole = base::absolute ( inverse.a - 1.0f ) < 0.00001f && base::absolute ( inverse.d - 1.0f ) < 0.00001f && base::absolute ( inverse.b ) < 0.00001f && base::absolute ( inverse.c ) < 0.00001f && base::absolute ( inverse.x - near_x ) < 0.001f && base::absolute ( inverse.y - near_y ) < 0.001f;

	if ( whole ) {
		job.inverse.x = near_x;
		job.inverse.y = near_y;
	}

	host::share_rows ( whole ? canvas_copy_rows : canvas_place_rows, &job, y1 - y0 );
}

void draw::canvas_copy_rows ( void* context, int32_t first, int32_t last ) {
	canvas_place_job& job = *static_cast < canvas_place_job* > ( context );
	canvas& target = *job.target;
	const canvas& from = *job.from;
	int32_t shift_x = static_cast < int32_t > ( job.inverse.x );
	int32_t shift_y = static_cast < int32_t > ( job.inverse.y );

	for ( int32_t y = job.y0 + first; y < job.y0 + last; y++ ) {
		int32_t sy = y + shift_y;

		if ( sy < 0 || sy >= from.height )
			continue;

		for ( int32_t x = job.x0; x < job.x1; x++ ) {
			int32_t sx = x + shift_x;

			if ( sx < 0 || sx >= from.width )
				continue;

			const float* got = from.rgba.data ( ) + ( static_cast < int64_t > ( sy ) * from.width + sx ) * 4;
			float sum [ 4 ] = { 0.0f + got [ 0 ] * 1.0f, 0.0f + got [ 1 ] * 1.0f, 0.0f + got [ 2 ] * 1.0f, 0.0f + got [ 3 ] * 1.0f };
			float alpha = sum [ 3 ] * 1.0f;

			if ( alpha <= 0.0f )
				continue;

			float* pixel = target.rgba.data ( ) + ( static_cast < int64_t > ( y ) * target.width + x ) * 4;
			float keep = 1.0f - alpha;

			pixel [ 0 ] = sum [ 0 ] * 1.0f + pixel [ 0 ] * keep;
			pixel [ 1 ] = sum [ 1 ] * 1.0f + pixel [ 1 ] * keep;
			pixel [ 2 ] = sum [ 2 ] * 1.0f + pixel [ 2 ] * keep;
			pixel [ 3 ] = alpha + pixel [ 3 ] * keep;
		}
	}
}

void draw::canvas_place_rows ( void* context, int32_t first, int32_t last ) {
	canvas_place_job& job = *static_cast < canvas_place_job* > ( context );
	canvas& target = *job.target;
	const canvas& from = *job.from;
	const affine& inverse = job.inverse;
	int32_t taps = job.taps;

	for ( int32_t y = job.y0 + first; y < job.y0 + last; y++ ) {
		for ( int32_t x = job.x0; x < job.x1; x++ ) {
			float sum [ 4 ] = { };

			for ( int32_t tap = 0; tap < taps * taps; tap++ ) {
				float lx = 0.0f;
				float ly = 0.0f;
				float got [ 4 ] = { };

				affine_apply ( inverse, static_cast < float > ( x ) + ( static_cast < float > ( tap % taps ) + 0.5f ) / static_cast < float > ( taps ), static_cast < float > ( y ) + ( static_cast < float > ( tap / taps ) + 0.5f ) / static_cast < float > ( taps ), lx, ly );

				if ( job.rough )
					canvas_sample_near ( from, lx, ly, got );
				else
					canvas_sample ( from, lx, ly, got );
				sum [ 0 ] += got [ 0 ];
				sum [ 1 ] += got [ 1 ];
				sum [ 2 ] += got [ 2 ];
				sum [ 3 ] += got [ 3 ];
			}

			float scale = 1.0f / static_cast < float > ( taps * taps );
			float alpha = sum [ 3 ] * scale;

			if ( alpha <= 0.0f )
				continue;

			float* pixel = target.rgba.data ( ) + ( y * target.width + x ) * 4;
			float keep = 1.0f - alpha;

			pixel [ 0 ] = sum [ 0 ] * scale + pixel [ 0 ] * keep;
			pixel [ 1 ] = sum [ 1 ] * scale + pixel [ 1 ] * keep;
			pixel [ 2 ] = sum [ 2 ] * scale + pixel [ 2 ] * keep;
			pixel [ 3 ] = alpha + pixel [ 3 ] * keep;
		}
	}
}

uint32_t draw::tone_byte ( float linear ) {
	if ( !tone_shared.ready ) {
		for ( int32_t i = 0; i <= 4096; i++ )
			tone_shared.encode [ i ] = static_cast < uint8_t > ( to_encoded ( static_cast < float > ( i ) / 4096.0f ) * 255.0f + 0.5f );

		tone_shared.ready = true;
	}

	return tone_shared.encode [ static_cast < int32_t > ( base::clamp ( linear, 0.0f, 1.0f ) * 4096.0f + 0.5f ) ];
}

uint32_t draw::canvas_pixel ( const canvas& from, int32_t x, int32_t y ) {
	const float* pixel = from.rgba.data ( ) + ( y * from.width + x ) * 4;
	float shown [ 3 ];

	working_display ( pixel, shown );

	uint32_t r = tone_byte ( shown [ 0 ] );
	uint32_t g = tone_byte ( shown [ 1 ] );
	uint32_t b = tone_byte ( shown [ 2 ] );
	uint32_t a = static_cast < uint32_t > ( base::clamp ( pixel [ 3 ], 0.0f, 1.0f ) * 255.0f + 0.5f );

	return ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b;
}

void draw::canvas_show_rows ( void* context, int32_t first, int32_t last ) {
	canvas_show_job& job = *static_cast < canvas_show_job* > ( context );

	for ( int32_t y = job.y0 + first; y < job.y0 + last; y++ ) {
		const float* pixel = job.from->rgba.data ( ) + ( ( y - job.shift_y ) * job.from->width + ( job.x0 - job.shift_x ) ) * 4;
		uint32_t* out = job.target->pixels.data ( ) + y * job.target->width;

		for ( int32_t x = job.x0; x < job.x1; x++, pixel += 4 ) {
			float shown [ 3 ];

			if ( x > job.x0 && pixel [ 0 ] == pixel [ -4 ] && pixel [ 1 ] == pixel [ -3 ] && pixel [ 2 ] == pixel [ -2 ] ) {
				out [ x ] = out [ x - 1 ];

				continue;
			}

			working_display ( pixel, shown );
			out [ x ] = 0xFF000000u | ( static_cast < uint32_t > ( tone_shared.encode [ static_cast < int32_t > ( base::clamp ( shown [ 0 ], 0.0f, 1.0f ) * 4096.0f + 0.5f ) ] ) << 16 ) | ( static_cast < uint32_t > ( tone_shared.encode [ static_cast < int32_t > ( base::clamp ( shown [ 1 ], 0.0f, 1.0f ) * 4096.0f + 0.5f ) ] ) << 8 ) | tone_shared.encode [ static_cast < int32_t > ( base::clamp ( shown [ 2 ], 0.0f, 1.0f ) * 4096.0f + 0.5f ) ];
		}
	}
}

void draw::canvas_show ( const canvas& from, surface& target, rect area ) {
	rect seen = overlap ( area, target.clip );

	if ( from.width <= 0 || from.height <= 0 || area.w <= 0.0f || area.h <= 0.0f )
		return;

	int32_t x0 = base::most ( static_cast < int32_t > ( seen.x ), 0 );
	int32_t y0 = base::most ( static_cast < int32_t > ( seen.y ), 0 );
	int32_t x1 = base::least ( static_cast < int32_t > ( seen.x + seen.w ), target.width );
	int32_t y1 = base::least ( static_cast < int32_t > ( seen.y + seen.h ), target.height );
	float step_x = static_cast < float > ( from.width ) / area.w;
	float step_y = static_cast < float > ( from.height ) / area.h;
	int32_t shift_x = static_cast < int32_t > ( area.x );
	int32_t shift_y = static_cast < int32_t > ( area.y );

	if ( static_cast < float > ( shift_x ) == area.x && static_cast < float > ( shift_y ) == area.y && area.w == static_cast < float > ( from.width ) && area.h == static_cast < float > ( from.height ) ) {
		canvas_show_job job;

		tone_byte ( 0.0f );
		job.from = &from;
		job.target = &target;
		job.x0 = x0;
		job.x1 = x1;
		job.y0 = y0;
		job.shift_x = shift_x;
		job.shift_y = shift_y;

		if ( y1 > y0 && x1 > x0 )
			host::share_rows ( canvas_show_rows, &job, y1 - y0 );

		return;
	}

	canvas_show_job job;

	tone_byte ( 0.0f );
	job.from = &from;
	job.target = &target;
	job.x0 = x0;
	job.x1 = x1;
	job.y0 = y0;
	job.area = area;
	job.step_x = step_x;
	job.step_y = step_y;

	if ( y1 > y0 && x1 > x0 )
		host::share_rows ( canvas_scale_rows, &job, y1 - y0 );
}

void draw::canvas_scale_rows ( void* context, int32_t first, int32_t last ) {
	canvas_show_job& job = *static_cast < canvas_show_job* > ( context );
	const canvas& from = *job.from;
	surface& target = *job.target;
	rect area = job.area;

	for ( int32_t y = job.y0 + first; y < job.y0 + last; y++ ) {
		int32_t from_y0 = base::clamp ( static_cast < int32_t > ( ( static_cast < float > ( y ) - area.y ) * job.step_y ), 0, from.height - 1 );
		int32_t from_y1 = base::clamp ( static_cast < int32_t > ( ( static_cast < float > ( y + 1 ) - area.y ) * job.step_y ), from_y0 + 1, from.height );

		for ( int32_t x = job.x0; x < job.x1; x++ ) {
			int32_t from_x0 = base::clamp ( static_cast < int32_t > ( ( static_cast < float > ( x ) - area.x ) * job.step_x ), 0, from.width - 1 );
			int32_t from_x1 = base::clamp ( static_cast < int32_t > ( ( static_cast < float > ( x + 1 ) - area.x ) * job.step_x ), from_x0 + 1, from.width );
			float sum [ 4 ] = { };
			int32_t count = 0;

			for ( int32_t sy = from_y0; sy < from_y1; sy++ ) {
				for ( int32_t sx = from_x0; sx < from_x1; sx++ ) {
					const float* pixel = from.rgba.data ( ) + ( sy * from.width + sx ) * 4;

					sum [ 0 ] += pixel [ 0 ];
					sum [ 1 ] += pixel [ 1 ];
					sum [ 2 ] += pixel [ 2 ];
					sum [ 3 ] += pixel [ 3 ];
					count++;
				}
			}

			float inv = 1.0f / static_cast < float > ( count );
			float mean [ 3 ] = { sum [ 0 ] * inv, sum [ 1 ] * inv, sum [ 2 ] * inv };
			float shown [ 3 ];

			working_display ( mean, shown );
			target.pixels [ y * target.width + x ] = 0xFF000000u | ( tone_byte ( shown [ 0 ] ) << 16 ) | ( tone_byte ( shown [ 1 ] ) << 8 ) | tone_byte ( shown [ 2 ] );
		}
	}
}

void draw::canvas_pack ( const canvas& from, base::list < uint8_t >& rgba ) {
	canvas_pack_job job;

	rgba.resize_raw ( from.width * from.height * 4 );
	tone_byte ( 0.0f );
	job.from = &from;
	job.out = rgba.data ( );
	host::share_rows ( canvas_pack_rows, &job, from.height );
}

void draw::canvas_pack_rows ( void* context, int32_t first, int32_t last ) {
	canvas_pack_job& job = *static_cast < canvas_pack_job* > ( context );
	const canvas& from = *job.from;

	for ( int32_t y = first; y < last; y++ ) {
		const float* source = from.rgba.data ( ) + static_cast < int64_t > ( y ) * from.width * 4;
		uint8_t* out = job.out + static_cast < int64_t > ( y ) * from.width * 4;
		uint32_t pixel = from.width > 0 ? canvas_pixel ( from, 0, y ) : 0;

		for ( int32_t x = 0; x < from.width; x++, source += 4, out += 4 ) {
			if ( x > 0 && ( source [ 0 ] != source [ -4 ] || source [ 1 ] != source [ -3 ] || source [ 2 ] != source [ -2 ] || source [ 3 ] != source [ -1 ] ) )
				pixel = canvas_pixel ( from, x, y );

			out [ 0 ] = static_cast < uint8_t > ( pixel >> 16 );
			out [ 1 ] = static_cast < uint8_t > ( pixel >> 8 );
			out [ 2 ] = static_cast < uint8_t > ( pixel );
			out [ 3 ] = static_cast < uint8_t > ( pixel >> 24 );
		}
	}
}

void draw::canvas_pack_space ( const canvas& from, int32_t space, base::list < uint8_t >& rgba ) {
	float matrix [ 9 ];

	if ( space <= 0 || space >= media::space_count ) {
		canvas_pack ( from, rgba );

		return;
	}

	media::gamut to = media::spaces [ space ].primaries;
	media::gamut working = media::spaces [ working_now.space ].primaries;

	if ( to == working )
		base::matrix_identity ( matrix );
	else
		media::gamut_convert ( working, to, matrix );

	rgba.resize ( from.width * from.height * 4 );

	for ( int32_t i = 0; i < from.width * from.height; i++ ) {
		const float* pixel = from.rgba.data ( ) + i * 4;
		uint8_t* out = rgba.data ( ) + i * 4;
		float moved [ 3 ];

		base::matrix_apply ( matrix, pixel, moved );

		for ( int32_t c = 0; c < 3; c++ )
			out [ c ] = static_cast < uint8_t > ( base::clamp ( media::curve_encode ( media::spaces [ space ].transfer, base::most ( moved [ c ], 0.0f ) ), 0.0f, 1.0f ) * 255.0f + 0.5f );

		out [ 3 ] = static_cast < uint8_t > ( base::clamp ( pixel [ 3 ], 0.0f, 1.0f ) * 255.0f + 0.5f );
	}
}