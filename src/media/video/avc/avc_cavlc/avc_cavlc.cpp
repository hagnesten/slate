#include "media/video/avc/avc_cavlc/avc_cavlc.h"
#include "media/video/avc/avc_constants/avc_constants.h"
#include "media/video/h264_tables/h264_tables.h"
#include "base/math/math.h"

bool media::avc_cavlc_token ( base::bits_in& from, int32_t context, int32_t& total, int32_t& ones ) {
	uint32_t window = base::bits_peek ( from, 16 );
	int32_t table = context < 2 ? 0 : context < 4 ? 1 : context < 8 ? 2 : 3;
	int32_t entries = context == -1 ? 20 : context == -2 ? 36 : 68;

	for ( int32_t i = 0; i < entries; i++ ) {
		int32_t size = context == -1 ? h264_small_token_size [ i ] : context == -2 ? avc_dc422_size [ i ] : h264_token_size [ table ] [ i ];
		uint32_t code = context == -1 ? h264_small_token_code [ i ] : context == -2 ? avc_dc422_code [ i ] : h264_token_code [ table ] [ i ];

		if ( size > 0 && window >> ( 16 - size ) == code ) {
			total = i / 4;
			ones = i % 4;
			base::bits_skip ( from, size );

			return true;
		}
	}

	from.failed = true;

	return false;
}

int32_t media::avc_cavlc_zeros ( base::bits_in& from, int32_t total, int32_t count ) {
	uint32_t window = base::bits_peek ( from, 16 );
	int32_t entries = count == 4 ? 4 : count == 8 ? 8 : 16;

	for ( int32_t i = 0; i < entries; i++ ) {
		int32_t size = count == 4 ? h264_small_zeros_size [ total - 1 ] [ i ] : count == 8 ? avc_zeros422_size [ total - 1 ] [ i ] : h264_zeros_size [ total - 1 ] [ i ];
		uint32_t code = count == 4 ? h264_small_zeros_code [ total - 1 ] [ i ] : count == 8 ? avc_zeros422_code [ total - 1 ] [ i ] : h264_zeros_code [ total - 1 ] [ i ];

		if ( size > 0 && window >> ( 16 - size ) == code ) {
			base::bits_skip ( from, size );

			return i;
		}
	}

	from.failed = true;

	return 0;
}

int32_t media::avc_cavlc_run ( base::bits_in& from, int32_t zeros ) {
	uint32_t window = base::bits_peek ( from, 16 );
	int32_t row = base::least ( zeros, 7 ) - 1;

	for ( int32_t k = 0; k < 16; k++ ) {
		int32_t size = h264_run_size [ row ] [ k ];

		if ( size > 0 && window >> ( 16 - size ) == h264_run_code [ row ] [ k ] ) {
			base::bits_skip ( from, size );

			return k;
		}
	}

	from.failed = true;

	return 0;
}

int32_t media::avc_cavlc_block ( base::bits_in& from, int32_t context, int32_t start, int32_t end, int32_t count, int32_t* levels ) {
	int32_t found [ 16 ];
	int32_t total = 0;
	int32_t ones = 0;

	for ( int32_t i = 0; i < count; i++ )
		levels [ i ] = 0;

	if ( !avc_cavlc_token ( from, context, total, ones ) || total > end - start + 1 ) {
		from.failed = true;

		return 0;
	}

	if ( total == 0 )
		return 0;

	int32_t suffix = total > 10 && ones < 3 ? 1 : 0;

	for ( int32_t i = 0; i < total; i++ ) {
		if ( i < ones ) {
			found [ i ] = base::bits_take ( from, 1 ) ? -1 : 1;

			continue;
		}

		int32_t prefix = 0;

		while ( prefix < 32 && base::bits_take ( from, 1 ) == 0 && !from.failed )
			prefix++;

		if ( prefix >= 32 || from.failed ) {
			from.failed = true;

			return 0;
		}

		int32_t code = base::least ( prefix, 15 ) << suffix;
		int32_t extra = prefix == 14 && suffix == 0 ? 4 : prefix >= 15 ? prefix - 3 : suffix;

		if ( extra > 0 )
			code += static_cast < int32_t > ( base::bits_take ( from, extra ) );

		if ( prefix >= 15 && suffix == 0 )
			code += 15;

		if ( prefix >= 16 )
			code += ( 1 << ( prefix - 3 ) ) - 4096;

		if ( i == ones && ones < 3 )
			code += 2;

		found [ i ] = code % 2 == 0 ? ( code + 2 ) >> 1 : ( -code - 1 ) >> 1;

		if ( suffix == 0 )
			suffix = 1;

		if ( ( found [ i ] < 0 ? -found [ i ] : found [ i ] ) > ( 3 << ( suffix - 1 ) ) && suffix < 6 )
			suffix++;
	}

	int32_t zeros = total < end - start + 1 ? avc_cavlc_zeros ( from, total, context == -1 ? 4 : context == -2 ? 8 : 16 ) : 0;
	int32_t runs [ 16 ] = { };

	for ( int32_t i = 0; i < total - 1; i++ ) {
		runs [ i ] = zeros > 0 ? avc_cavlc_run ( from, zeros ) : 0;
		zeros -= runs [ i ];
	}

	if ( zeros < 0 ) {
		from.failed = true;

		return 0;
	}

	runs [ total - 1 ] = zeros;

	int32_t position = -1;

	for ( int32_t i = total - 1; i >= 0; i-- ) {
		position += runs [ i ] + 1;

		if ( start + position >= count ) {
			from.failed = true;

			return 0;
		}

		levels [ start + position ] = found [ i ];
	}

	return total;
}