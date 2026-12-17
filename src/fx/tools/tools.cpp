#include "fx/tools/tools.h"
#include "base/math/math.h"
#include "base/memory/memory.h"
#include "host/threads/threads.h"

fx::tone_tables fx::tones_shared;

fx::blur_state fx::blur_now;

void fx::tones_ready ( ) {
	if ( tones_shared.ready )
		return;

	for ( int32_t i = 0; i <= 4096; i++ ) {
		tones_shared.encode [ i ] = draw::to_encoded ( static_cast < float > ( i ) / 4096.0f );
		tones_shared.decode [ i ] = draw::to_linear ( static_cast < float > ( i ) / 4096.0f );
	}

	tones_shared.ready = true;
}

float fx::encoded ( float linear_value ) {
	float at = base::clamp ( linear_value, 0.0f, 1.0f ) * 4096.0f;
	int32_t low = static_cast < int32_t > ( at );
	int32_t high = low < 4096 ? low + 1 : low;

	return base::mix ( tones_shared.encode [ low ], tones_shared.encode [ high ], at - static_cast < float > ( low ) );
}

float fx::linear ( float encoded_value ) {
	float at = base::clamp ( encoded_value, 0.0f, 1.0f ) * 4096.0f;
	int32_t low = static_cast < int32_t > ( at );
	int32_t high = low < 4096 ? low + 1 : low;

	return base::mix ( tones_shared.decode [ low ], tones_shared.decode [ high ], at - static_cast < float > ( low ) );
}

bool fx::color_get ( const float* pixel, float* rgb ) {
	if ( pixel [ 3 ] <= 0.0f )
		return false;

	rgb [ 0 ] = encoded ( pixel [ 0 ] / pixel [ 3 ] );
	rgb [ 1 ] = encoded ( pixel [ 1 ] / pixel [ 3 ] );
	rgb [ 2 ] = encoded ( pixel [ 2 ] / pixel [ 3 ] );

	return true;
}

void fx::color_put ( float* pixel, const float* rgb ) {
	pixel [ 0 ] = linear ( rgb [ 0 ] ) * pixel [ 3 ];
	pixel [ 1 ] = linear ( rgb [ 1 ] ) * pixel [ 3 ];
	pixel [ 2 ] = linear ( rgb [ 2 ] ) * pixel [ 3 ];
}

float fx::luma_of ( const float* rgb ) {
	return rgb [ 0 ] * 0.2126f + rgb [ 1 ] * 0.7152f + rgb [ 2 ] * 0.0722f;
}

void fx::to_hsl ( const float* rgb, float* hsl ) {
	float high = base::most ( rgb [ 0 ], base::most ( rgb [ 1 ], rgb [ 2 ] ) );
	float low = base::least ( rgb [ 0 ], base::least ( rgb [ 1 ], rgb [ 2 ] ) );
	float spread = high - low;

	hsl [ 2 ] = ( high + low ) * 0.5f;
	hsl [ 0 ] = 0.0f;
	hsl [ 1 ] = 0.0f;

	if ( spread <= 0.00001f )
		return;

	hsl [ 1 ] = spread / ( 1.0f - base::absolute ( 2.0f * hsl [ 2 ] - 1.0f ) + 0.00001f );

	if ( high == rgb [ 0 ] )
		hsl [ 0 ] = ( rgb [ 1 ] - rgb [ 2 ] ) / spread + ( rgb [ 1 ] < rgb [ 2 ] ? 6.0f : 0.0f );
	else if ( high == rgb [ 1 ] )
		hsl [ 0 ] = ( rgb [ 2 ] - rgb [ 0 ] ) / spread + 2.0f;
	else
		hsl [ 0 ] = ( rgb [ 0 ] - rgb [ 1 ] ) / spread + 4.0f;

	hsl [ 0 ] *= 60.0f;
}

void fx::from_hsl ( const float* hsl, float* rgb ) {
	float hue = hsl [ 0 ] - 360.0f * base::floor ( hsl [ 0 ] / 360.0f );
	float chroma = ( 1.0f - base::absolute ( 2.0f * hsl [ 2 ] - 1.0f ) ) * base::clamp ( hsl [ 1 ], 0.0f, 1.0f );
	float sector = hue / 60.0f;
	float second = chroma * ( 1.0f - base::absolute ( sector - 2.0f * base::floor ( sector * 0.5f ) - 1.0f ) );
	float base_value = hsl [ 2 ] - chroma * 0.5f;
	float r = 0.0f;
	float g = 0.0f;
	float b = 0.0f;

	if ( sector < 1.0f ) {
		r = chroma;
		g = second;
	} else if ( sector < 2.0f ) {
		r = second;
		g = chroma;
	} else if ( sector < 3.0f ) {
		g = chroma;
		b = second;
	} else if ( sector < 4.0f ) {
		g = second;
		b = chroma;
	} else if ( sector < 5.0f ) {
		r = second;
		b = chroma;
	} else {
		r = chroma;
		b = second;
	}

	rgb [ 0 ] = base::clamp ( r + base_value, 0.0f, 1.0f );
	rgb [ 1 ] = base::clamp ( g + base_value, 0.0f, 1.0f );
	rgb [ 2 ] = base::clamp ( b + base_value, 0.0f, 1.0f );
}

void fx::blur_bounds ( void* context, int32_t first, int32_t last ) {
	blur_job& job = *static_cast < blur_job* > ( context );

	for ( int32_t y = first; y < last; y++ ) {
		const float* row = job.from + static_cast < int64_t > ( y ) * job.pitch * 4;
		int32_t count = job.width * 4;
		int32_t low = 0;
		int32_t high = count - 1;

		for ( ; low + 16 <= count; low += 16 ) {
			int32_t filled = 0;

			for ( int32_t k = 0; k < 16; k++ )
				filled |= row [ low + k ] != 0.0f ? 1 : 0;

			if ( filled )
				break;
		}

		while ( low < count && row [ low ] == 0.0f )
			low++;

		if ( low == count ) {
			job.lows [ y ] = -1;
			job.highs [ y ] = -1;

			continue;
		}

		for ( ; high - 16 >= low; high -= 16 ) {
			int32_t filled = 0;

			for ( int32_t k = 0; k < 16; k++ )
				filled |= row [ high - k ] != 0.0f ? 1 : 0;

			if ( filled )
				break;
		}

		while ( row [ high ] == 0.0f )
			high--;

		job.lows [ y ] = low / 4;
		job.highs [ y ] = high / 4;
	}
}

void fx::blur_canvas ( draw::canvas& picture, float radius_x, float radius_y, const draw::box* within, draw::box* wrote ) {
	int32_t width = picture.width;
	int32_t height = picture.height;
	int32_t reach_x = static_cast < int32_t > ( radius_x * 0.6f + 0.5f );
	int32_t reach_y = static_cast < int32_t > ( radius_y * 0.6f + 0.5f );

	reach_x = reach_x < 0 ? 0 : reach_x;
	reach_y = reach_y < 0 ? 0 : reach_y;

	if ( wrote )
		*wrote = draw::box { };

	if ( width < 1 || height < 1 || ( reach_x < 1 && reach_y < 1 ) )
		return;

	blur_job job;
	draw::box seen;
	int32_t left = width;
	int32_t right = -1;
	int32_t top = height;
	int32_t bottom = -1;

	seen.whole = true;

	if ( within )
		seen = *within;

	draw::box_fit ( seen, width, height );

	if ( seen.x1 <= seen.x0 || seen.y1 <= seen.y0 )
		return;

	job.from = picture.rgba.data ( ) + static_cast < int64_t > ( seen.y0 ) * width * 4 + static_cast < int64_t > ( seen.x0 ) * 4;
	job.width = seen.x1 - seen.x0;
	job.pitch = width;
	blur_now.lows.resize ( height );
	blur_now.highs.resize ( height );
	job.lows = blur_now.lows.data ( );
	job.highs = blur_now.highs.data ( );
	host::share_rows ( blur_bounds, &job, seen.y1 - seen.y0 );

	for ( int32_t y = 0; y < seen.y1 - seen.y0; y++ ) {
		if ( job.lows [ y ] < 0 )
			continue;

		left = base::least ( left, job.lows [ y ] + seen.x0 );
		right = base::most ( right, job.highs [ y ] + seen.x0 );
		top = base::least ( top, y + seen.y0 );
		bottom = y + seen.y0;
	}

	if ( right < 0 )
		return;

	job.from = picture.rgba.data ( );
	job.width = width;
	job.height = height;

	job.x0 = base::most ( left - reach_x * 3 - 1, 0 );
	job.x1 = base::least ( right + reach_x * 3 + 2, width );
	job.y0 = base::most ( top - reach_y * 3 - 1, 0 );
	job.y1 = base::least ( bottom + reach_y * 3 + 2, height );

	if ( wrote )
		draw::box_add ( *wrote, job.x0, job.y0, job.x1, job.y1 );

	if ( blur_now.spare.count ( ) < width * height * 4 )
		blur_now.spare.resize ( width * height * 4 );

	float* here = picture.rgba.data ( );
	float* there = blur_now.spare.data ( );

	for ( int32_t pass = 0; pass < 3; pass++ ) {
		if ( reach_x > 0 ) {
			job.from = here;
			job.to = there;
			job.reach = reach_x;
			host::share_rows ( blur_across, &job, job.y1 - job.y0 );
			there = here;
			here = job.to;
		}

		if ( reach_y > 0 ) {
			job.from = here;
			job.to = there;
			job.reach = reach_y;
			host::share_rows ( blur_down, &job, ( job.x1 - job.x0 + 15 ) / 16, 1 );
			there = here;
			here = job.to;
		}
	}

	if ( here != picture.rgba.data ( ) )
		for ( int32_t y = job.y0; y < job.y1; y++ )
			base::copy ( picture.rgba.data ( ) + ( static_cast < int64_t > ( y ) * width + job.x0 ) * 4, here + ( static_cast < int64_t > ( y ) * width + job.x0 ) * 4, static_cast < size_t > ( job.x1 - job.x0 ) * 4 * sizeof ( float ) );
}

void fx::blur_inked ( draw::canvas& picture, float radius_x, float radius_y ) {
	draw::box wrote;

	blur_canvas ( picture, radius_x, radius_y, extent_within ( ), &wrote );
	extent_tell ( wrote.x0, wrote.y0, wrote.x1, wrote.y1 );
}

void fx::blur_across ( void* context, int32_t first, int32_t last ) {
	blur_job& job = *static_cast < blur_job* > ( context );
	int32_t width = job.width;
	int32_t reach = job.reach;
	int32_t x0 = job.x0;
	int32_t x1 = job.x1;
	float scale = 1.0f / static_cast < float > ( reach * 2 + 1 );

	for ( int32_t y = job.y0 + first; y < job.y0 + last; y++ ) {
		const float* row = job.from + static_cast < int64_t > ( y ) * width * 4;
		float* out = job.to + static_cast < int64_t > ( y ) * width * 4;
		float sum [ 4 ] = { };

		for ( int32_t x = x0 - reach; x <= x0 + reach; x++ )
			for ( int32_t c = 0; c < 4 && x >= x0 && x < x1; c++ )
				sum [ c ] += row [ x * 4 + c ];

		int32_t dropping = base::clamp ( x0 + reach, x0, x1 );
		int32_t adding = base::clamp ( x1 - reach - 1, x0, x1 );
		int32_t first = base::least ( dropping, adding );
		int32_t second = base::most ( dropping, adding );

		for ( int32_t x = x0; x < first; x++ ) {
			for ( int32_t c = 0; c < 4; c++ ) {
				out [ x * 4 + c ] = sum [ c ] * scale;
				sum [ c ] += row [ ( x + reach + 1 ) * 4 + c ];
			}
		}

		for ( int32_t x = first; x < second && dropping <= adding; x++ ) {
			for ( int32_t c = 0; c < 4; c++ ) {
				out [ x * 4 + c ] = sum [ c ] * scale;
				sum [ c ] += row [ ( x + reach + 1 ) * 4 + c ] - row [ ( x - reach ) * 4 + c ];
			}
		}

		for ( int32_t x = first; x < second && dropping > adding; x++ ) {
			for ( int32_t c = 0; c < 4; c++ ) {
				out [ x * 4 + c ] = sum [ c ] * scale;
				sum [ c ] += 0.0f;
			}
		}

		for ( int32_t x = second; x < x1; x++ ) {
			for ( int32_t c = 0; c < 4; c++ ) {
				out [ x * 4 + c ] = sum [ c ] * scale;
				sum [ c ] += 0.0f - row [ ( x - reach ) * 4 + c ];
			}
		}
	}
}

void fx::blur_down ( void* context, int32_t first, int32_t last ) {
	blur_job& job = *static_cast < blur_job* > ( context );
	int32_t width = job.width;
	int32_t y0 = job.y0;
	int32_t height = job.y1;
	int32_t reach = job.reach;
	int32_t x0 = job.x0 + first * 16;
	int32_t x1 = base::least ( job.x0 + last * 16, job.x1 );
	int32_t span = ( x1 - x0 ) * 4;
	float scale = 1.0f / static_cast < float > ( reach * 2 + 1 );
	base::list < float > sums;

	if ( span <= 0 )
		return;

	sums.resize ( span );

	float* sum = sums.data ( );

	for ( int32_t i = 0; i < span; i++ )
		sum [ i ] = 0.0f;

	for ( int32_t y = y0 - reach; y <= y0 + reach; y++ ) {
		if ( y < y0 || y >= height )
			continue;

		const float* row = job.from + ( static_cast < int64_t > ( y ) * width + x0 ) * 4;

		for ( int32_t i = 0; i < span; i++ )
			sum [ i ] += row [ i ];
	}

	for ( int32_t y = y0; y < height; y++ ) {
		int32_t add = y + reach + 1;
		int32_t drop = y - reach;
		float* out = job.to + ( static_cast < int64_t > ( y ) * width + x0 ) * 4;
		const float* added = add < height ? job.from + ( static_cast < int64_t > ( add ) * width + x0 ) * 4 : nullptr;
		const float* dropped = drop >= y0 ? job.from + ( static_cast < int64_t > ( drop ) * width + x0 ) * 4 : nullptr;

		for ( int32_t i = 0; i < span; i++ ) {
			out [ i ] = sum [ i ] * scale;
			sum [ i ] += ( added ? added [ i ] : 0.0f ) - ( dropped ? dropped [ i ] : 0.0f );
		}
	}
}

void fx::copy_canvas ( const draw::canvas& from, draw::canvas& out ) {
	out.width = from.width;
	out.height = from.height;
	out.rgba = from.rgba;
}

float fx::noise_smooth ( float x, float y, float z, uint32_t seed ) {
	float left = base::floor ( x );
	float top = base::floor ( y );
	float back = base::floor ( z );
	float across = x - left;
	float down = y - top;
	float deep = z - back;
	uint32_t cell_x = static_cast < uint32_t > ( static_cast < int32_t > ( left ) );
	uint32_t cell_y = static_cast < uint32_t > ( static_cast < int32_t > ( top ) );
	uint32_t slice = seed + static_cast < uint32_t > ( static_cast < int32_t > ( back ) ) * 7919u;
	float result [ 2 ];
	float ease_x = across * across * across * ( across * ( across * 6.0f - 15.0f ) + 10.0f );
	float ease_y = down * down * down * ( down * ( down * 6.0f - 15.0f ) + 10.0f );
	const float slopes [ 8 ] [ 2 ] = { { 1.0f, 0.0f }, { 0.7071f, 0.7071f }, { 0.0f, 1.0f }, { -0.7071f, 0.7071f }, { -1.0f, 0.0f }, { -0.7071f, -0.7071f }, { 0.0f, -1.0f }, { 0.7071f, -0.7071f } };

	deep = deep * deep * ( 3.0f - 2.0f * deep );

	for ( uint32_t k = 0; k < 2; k++ ) {
		float corner [ 4 ];

		for ( uint32_t i = 0; i < 4; i++ ) {
			const float* slope = slopes [ static_cast < int32_t > ( noise_at ( cell_x + ( i & 1 ), cell_y + ( i >> 1 ), slice + k * 7919u ) * 8.0f ) & 7 ];

			corner [ i ] = slope [ 0 ] * ( across - static_cast < float > ( i & 1 ) ) + slope [ 1 ] * ( down - static_cast < float > ( i >> 1 ) );
		}

		result [ k ] = base::mix ( base::mix ( corner [ 0 ], corner [ 1 ], ease_x ), base::mix ( corner [ 2 ], corner [ 3 ], ease_x ), ease_y );
	}

	return base::clamp ( 0.5f + base::mix ( result [ 0 ], result [ 1 ], deep ) * 0.7071f, 0.0f, 1.0f );
}

float fx::noise_layers ( float x, float y, float z, int32_t layers, uint32_t seed ) {
	float sum = 0.0f;
	float weight = 0.5f;
	float total = 0.0f;

	for ( int32_t i = 0; i < layers; i++ ) {
		sum += noise_smooth ( x, y, z, seed + static_cast < uint32_t > ( i ) * 101u ) * weight;
		total += weight;
		weight *= 0.5f;
		x *= 2.0f;
		y *= 2.0f;
	}

	return total > 0.0f ? sum / total : 0.0f;
}

float fx::noise_at ( uint32_t x, uint32_t y, uint32_t seed ) {
	uint32_t mixed = x * 374761393u + y * 668265263u + seed * 2246822519u;

	mixed = ( mixed ^ ( mixed >> 13 ) ) * 1274126177u;
	mixed ^= mixed >> 16;

	return static_cast < float > ( mixed & 0xFFFFFF ) / 16777216.0f;
}