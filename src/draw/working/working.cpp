#include "draw/working/working.h"
#include "draw/canvas/canvas.h"
#include "media/color/spaces/spaces.h"
#include "base/matrix/matrix.h"
#include "base/math/math.h"

draw::working_state draw::working_now;

bool draw::working_set ( int32_t space ) {
	if ( space < 0 || space >= media::space_count || !media::spaces [ space ].working )
		return false;

	working_now.space = space;
	working_now.plain = media::spaces [ space ].primaries == media::gamut::REC709;
	media::gamut_convert ( media::gamut::REC709, media::spaces [ space ].primaries, working_now.in );
	media::gamut_convert ( media::spaces [ space ].primaries, media::gamut::REC709, working_now.out );

	if ( working_now.plain ) {
		base::matrix_identity ( working_now.in );
		base::matrix_identity ( working_now.out );
	}

	return true;
}

void draw::working_color ( const float* encoded, float* out ) {
	float linear [ 3 ] = { to_linear ( encoded [ 0 ] ), to_linear ( encoded [ 1 ] ), to_linear ( encoded [ 2 ] ) };

	if ( working_now.plain ) {
		out [ 0 ] = linear [ 0 ];
		out [ 1 ] = linear [ 1 ];
		out [ 2 ] = linear [ 2 ];

		return;
	}

	base::matrix_apply ( working_now.in, linear, out );
}

void draw::working_param ( float* rgb ) {
	float linear [ 3 ];

	if ( working_now.plain )
		return;

	working_color ( rgb, linear );

	for ( int32_t c = 0; c < 3; c++ )
		rgb [ c ] = to_encoded ( linear [ c ] );
}

void draw::working_display ( const float* linear, float* out ) {
	if ( working_now.plain ) {
		out [ 0 ] = linear [ 0 ];
		out [ 1 ] = linear [ 1 ];
		out [ 2 ] = linear [ 2 ];

		return;
	}

	base::matrix_apply ( working_now.out, linear, out );
}

void draw::working_import_matrix ( int32_t space, float* out ) {
	media::gamut from = space >= 0 && space < media::space_count ? media::spaces [ space ].primaries : media::gamut::REC709;
	media::gamut to = media::spaces [ working_now.space ].primaries;

	if ( from == to )
		base::matrix_identity ( out );
	else
		media::gamut_convert ( from, to, out );
}

void draw::working_import ( int32_t space, const float* encoded, float* out ) {
	float matrix [ 9 ];
	media::curve transfer = space >= 0 && space < media::space_count ? media::spaces [ space ].transfer : media::curve::SRGB;
	float linear [ 3 ] = { media::curve_decode ( transfer, encoded [ 0 ] ), media::curve_decode ( transfer, encoded [ 1 ] ), media::curve_decode ( transfer, encoded [ 2 ] ) };

	working_import_matrix ( space, matrix );
	base::matrix_apply ( matrix, linear, out );
}

void draw::working_export ( int32_t space, const float* linear, float* out ) {
	media::gamut to = space >= 0 && space < media::space_count ? media::spaces [ space ].primaries : media::gamut::REC709;
	media::curve transfer = space >= 0 && space < media::space_count ? media::spaces [ space ].transfer : media::curve::SRGB;
	media::gamut from = media::spaces [ working_now.space ].primaries;
	float moved [ 3 ] = { linear [ 0 ], linear [ 1 ], linear [ 2 ] };

	if ( from != to ) {
		float matrix [ 9 ];

		media::gamut_convert ( from, to, matrix );
		base::matrix_apply ( matrix, linear, moved );
	}

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = media::curve_encode ( transfer, moved [ c ] );
}