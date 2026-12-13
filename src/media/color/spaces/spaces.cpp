#include "media/color/spaces/spaces.h"
#include "base/matrix/matrix.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const media::gamut_info media::gamuts [ static_cast < int32_t > ( gamut::COUNT ) ] = {
	{ { 0.64f, 0.33f, 0.30f, 0.60f, 0.15f, 0.06f, 0.3127f, 0.3290f } },
	{ { 0.708f, 0.292f, 0.170f, 0.797f, 0.131f, 0.046f, 0.3127f, 0.3290f } },
	{ { 0.680f, 0.320f, 0.265f, 0.690f, 0.150f, 0.060f, 0.3127f, 0.3290f } },
	{ { 0.713f, 0.293f, 0.165f, 0.830f, 0.128f, 0.044f, 0.32168f, 0.33767f } },
	{ { 0.7347f, 0.2653f, 0.0f, 1.0f, 0.0001f, -0.0770f, 0.32168f, 0.33767f } },
	{ { 0.730f, 0.280f, 0.140f, 0.855f, 0.100f, -0.050f, 0.3127f, 0.3290f } },
	{ { 0.730f, 0.280f, 0.165f, 0.840f, 0.100f, -0.030f, 0.3127f, 0.3290f } },
	{ { 0.6840f, 0.3130f, 0.2210f, 0.8480f, 0.0861f, -0.1020f, 0.3127f, 0.3290f } }
};

const media::space_info media::spaces [ space_count ] = {
	{ "srgb", "sRGB", gamut::REC709, curve::SRGB, false },
	{ "srgb_linear", "Linear sRGB", gamut::REC709, curve::LINEAR, true },
	{ "rec709", "Rec.709", gamut::REC709, curve::GAMMA24, false },
	{ "rec2020", "Rec.2020", gamut::REC2020, curve::GAMMA24, false },
	{ "rec2020_linear", "Linear Rec.2020", gamut::REC2020, curve::LINEAR, true },
	{ "rec2020_pq", "Rec.2020 PQ", gamut::REC2020, curve::PQ, false },
	{ "rec2020_hlg", "Rec.2020 HLG", gamut::REC2020, curve::HLG, false },
	{ "p3", "Display P3", gamut::P3, curve::SRGB, false },
	{ "p3_linear", "Linear P3", gamut::P3, curve::LINEAR, true },
	{ "acescg", "ACEScg", gamut::AP1, curve::LINEAR, true },
	{ "aces", "ACES2065-1", gamut::AP0, curve::LINEAR, true },
	{ "acescct", "ACEScct", gamut::AP1, curve::ACESCCT, false },
	{ "logc3", "ARRI LogC3", gamut::AWG3, curve::LOGC3, false },
	{ "slog3", "Sony S-Log3", gamut::SGAMUT3, curve::SLOG3, false },
	{ "vlog", "Panasonic V-Log", gamut::VGAMUT, curve::VLOG, false },
	{ "gamma22", "Gamma 2.2", gamut::REC709, curve::GAMMA22, false }
};

int32_t media::space_find ( const char* name ) {
	for ( int32_t i = 0; i < space_count; i++ )
		if ( base::equal_loose ( spaces [ i ].name, name ) || base::equal_loose ( spaces [ i ].title, name ) )
			return i;

	return -1;
}

float media::curve_decode ( curve which, float v ) {
	const float ten = 2.302585093f;
	const float two = 0.693147181f;

	switch ( which ) {
		case curve::SRGB:
			return v <= 0.04045f ? v / 12.92f : base::power ( ( base::most ( v, 0.0f ) + 0.055f ) / 1.055f, 2.4f );
		case curve::GAMMA22:
			return base::power ( base::most ( v, 0.0f ), 2.2f );
		case curve::GAMMA24:
			return base::power ( base::most ( v, 0.0f ), 2.4f );
		case curve::PQ: {
			float lifted = base::power ( base::clamp ( v, 0.0f, 1.0f ), 1.0f / 78.84375f );
			float nits = base::power ( base::most ( lifted - 0.8359375f, 0.0f ) / ( 18.8515625f - 18.6875f * lifted ), 1.0f / 0.1593017578125f );

			return nits * 100.0f;
		}
		case curve::HLG:
			return v <= 0.5f ? v * v / 3.0f : ( base::exponent ( ( v - 0.55991073f ) / 0.17883277f ) + 0.28466892f ) / 12.0f;
		case curve::LOGC3:
			return v > 0.149658f ? ( base::exponent ( ( v - 0.385537f ) / 0.247190f * ten ) - 0.052272f ) / 5.555556f : ( v - 0.092809f ) / 5.367655f;
		case curve::SLOG3:
			return v >= 171.2102946929f / 1023.0f ? base::exponent ( ( v * 1023.0f - 420.0f ) / 261.5f * ten ) * 0.19f - 0.01f : ( v * 1023.0f - 95.0f ) * 0.01125f / ( 171.2102946929f - 95.0f );
		case curve::VLOG:
			return v < 0.181f ? ( v - 0.125f ) / 5.6f : base::exponent ( ( v - 0.598206f ) / 0.241514f * ten ) - 0.00873f;
		case curve::ACESCCT:
			return v <= 0.155251141552511f ? ( v - 0.0729055341958355f ) / 10.5402377416545f : base::exponent ( ( v * 17.52f - 9.72f ) * two );
		default:
			return v;
	}
}

float media::curve_encode ( curve which, float x ) {
	const float ten = 2.302585093f;
	const float two = 0.693147181f;

	switch ( which ) {
		case curve::SRGB:
			return x <= 0.0031308f ? x * 12.92f : 1.055f * base::power ( x, 1.0f / 2.4f ) - 0.055f;
		case curve::GAMMA22:
			return base::power ( base::most ( x, 0.0f ), 1.0f / 2.2f );
		case curve::GAMMA24:
			return base::power ( base::most ( x, 0.0f ), 1.0f / 2.4f );
		case curve::PQ: {
			float lifted = base::power ( base::clamp ( x / 100.0f, 0.0f, 1.0f ), 0.1593017578125f );

			return base::power ( ( 0.8359375f + 18.8515625f * lifted ) / ( 1.0f + 18.6875f * lifted ), 78.84375f );
		}
		case curve::HLG:
			return x <= 1.0f / 12.0f ? base::root ( 3.0f * base::most ( x, 0.0f ) ) : 0.17883277f * base::logarithm ( 12.0f * x - 0.28466892f ) + 0.55991073f;
		case curve::LOGC3:
			return x > 0.010591f ? 0.247190f * base::logarithm ( 5.555556f * x + 0.052272f ) / ten + 0.385537f : 5.367655f * x + 0.092809f;
		case curve::SLOG3:
			return x >= 0.01125f ? ( 420.0f + base::logarithm ( ( x + 0.01f ) / 0.19f ) / ten * 261.5f ) / 1023.0f : ( x * ( 171.2102946929f - 95.0f ) / 0.01125f + 95.0f ) / 1023.0f;
		case curve::VLOG:
			return x < 0.01f ? 5.6f * x + 0.125f : 0.241514f * base::logarithm ( x + 0.00873f ) / ten + 0.598206f;
		case curve::ACESCCT:
			return x <= 0.0078125f ? 10.5402377416545f * x + 0.0729055341958355f : ( base::logarithm ( x ) / two + 9.72f ) / 17.52f;
		default:
			return x;
	}
}

void media::gamut_to_xyz ( gamut which, float* out ) {
	const float* xy = gamuts [ static_cast < int32_t > ( which ) ].xy;
	float corners [ 9 ];
	float inverse [ 9 ];
	float white [ 3 ] = { xy [ 6 ] / xy [ 7 ], 1.0f, ( 1.0f - xy [ 6 ] - xy [ 7 ] ) / xy [ 7 ] };
	float weights [ 3 ];

	for ( int32_t c = 0; c < 3; c++ ) {
		float x = xy [ c * 2 ];
		float y = xy [ c * 2 + 1 ];

		corners [ c ] = x / y;
		corners [ 3 + c ] = 1.0f;
		corners [ 6 + c ] = ( 1.0f - x - y ) / y;
	}

	base::matrix_invert ( corners, inverse );
	base::matrix_apply ( inverse, white, weights );
	base::matrix_scale_columns ( corners, weights, out );
}

void media::gamut_convert ( gamut from, gamut to, float* out ) {
	const float bradford [ 9 ] = { 0.8951f, 0.2664f, -0.1614f, -0.7502f, 1.7135f, 0.0367f, 0.0389f, -0.0685f, 1.0296f };
	const float* source_xy = gamuts [ static_cast < int32_t > ( from ) ].xy;
	const float* target_xy = gamuts [ static_cast < int32_t > ( to ) ].xy;
	float source_white [ 3 ] = { source_xy [ 6 ] / source_xy [ 7 ], 1.0f, ( 1.0f - source_xy [ 6 ] - source_xy [ 7 ] ) / source_xy [ 7 ] };
	float target_white [ 3 ] = { target_xy [ 6 ] / target_xy [ 7 ], 1.0f, ( 1.0f - target_xy [ 6 ] - target_xy [ 7 ] ) / target_xy [ 7 ] };
	float source_cone [ 3 ];
	float target_cone [ 3 ];
	float bradford_back [ 9 ];
	float scale [ 9 ] = { };
	float adapt [ 9 ];
	float into [ 9 ];
	float out_of [ 9 ];
	float back [ 9 ];

	base::matrix_apply ( bradford, source_white, source_cone );
	base::matrix_apply ( bradford, target_white, target_cone );
	base::matrix_invert ( bradford, bradford_back );

	for ( int32_t c = 0; c < 3; c++ )
		scale [ c * 4 ] = target_cone [ c ] / source_cone [ c ];

	base::matrix_multiply ( scale, bradford, adapt );
	base::matrix_multiply ( bradford_back, adapt, adapt );
	gamut_to_xyz ( from, into );
	gamut_to_xyz ( to, out_of );
	base::matrix_invert ( out_of, back );
	base::matrix_multiply ( adapt, into, out );
	base::matrix_multiply ( back, out, out );
}