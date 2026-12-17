#include "fx/conversions/conversions.h"
#include "fx/tools/tools.h"
#include "draw/working/working.h"
#include "media/color/spaces/spaces.h"
#include "base/matrix/matrix.h"
#include "base/math/math.h"

int32_t fx::profile_pick ( float value ) {
	return base::clamp ( static_cast < int32_t > ( base::floor ( value + 0.5f ) ), 0, media::space_count - 1 );
}

void fx::profile_table ( const float values [ param_room ] [ 4 ], base::list < float >& table ) {
	int32_t from = profile_pick ( values [ 0 ] [ 0 ] );
	int32_t to = profile_pick ( values [ 2 ] [ 0 ] );
	media::curve in_curve = values [ 1 ] [ 0 ] >= 0.5f ? media::curve::LINEAR : media::spaces [ from ].transfer;
	media::curve out_curve = values [ 3 ] [ 0 ] >= 0.5f ? media::curve::LINEAR : media::spaces [ to ].transfer;
	float middle [ 9 ];
	const float* rows [ 3 ] = { draw::working_now.out, middle, draw::working_now.in };

	if ( media::spaces [ from ].primaries == media::spaces [ to ].primaries )
		base::matrix_identity ( middle );
	else
		media::gamut_convert ( media::spaces [ from ].primaries, media::spaces [ to ].primaries, middle );

	table.clear ( );

	for ( const float* each : rows ) {
		for ( int32_t r = 0; r < 3; r++ ) {
			table.push ( each [ r * 3 ] );
			table.push ( each [ r * 3 + 1 ] );
			table.push ( each [ r * 3 + 2 ] );
			table.push ( 0.0f );
		}
	}

	for ( int32_t k = 0; k <= profile_steps; k++ ) {
		float code = static_cast < float > ( k ) / static_cast < float > ( profile_steps );

		table.push ( media::curve_decode ( in_curve, code ) );
		table.push ( media::curve_decode ( out_curve, code ) );
		table.push ( 0.0f );
		table.push ( 0.0f );
	}
}

float fx::profile_code ( const base::list < float >& table, float value ) {
	float low = 0.0f;
	float high = static_cast < float > ( profile_steps );

	for ( int32_t n = 0; n < 12; n++ ) {
		float middle = base::floor ( ( low + high ) * 0.5f );
		bool past = value >= table [ ( profile_head + static_cast < int32_t > ( middle ) ) * 4 + 1 ];

		low = past ? middle : low;
		high = past ? high : middle;
	}

	float first = table [ ( profile_head + static_cast < int32_t > ( low ) ) * 4 + 1 ];
	float second = table [ ( profile_head + static_cast < int32_t > ( high ) ) * 4 + 1 ];
	float part = base::clamp ( ( value - first ) / base::most ( second - first, 0.00000001f ), 0.0f, 1.0f );

	return ( low + part ) / static_cast < float > ( profile_steps );
}

void fx::profile_convert ( const base::list < float >& table, const float* rgb, bool soft, float* out ) {
	float lifted [ 3 ];
	float moved [ 3 ];
	float shown [ 3 ];

	for ( int32_t c = 0; c < 3; c++ ) {
		const float* row = table.data ( ) + c * 4;
		float x = base::clamp ( row [ 0 ] * rgb [ 0 ] + row [ 1 ] * rgb [ 1 ] + row [ 2 ] * rgb [ 2 ], 0.0f, 1.0f );
		float spot = draw::to_encoded ( x ) * static_cast < float > ( profile_steps );
		float whole = base::least ( base::floor ( spot ), static_cast < float > ( profile_steps - 1 ) );
		int32_t at = profile_head + static_cast < int32_t > ( whole );

		lifted [ c ] = base::mix ( table [ at * 4 ], table [ at * 4 + 4 ], spot - whole );
	}

	for ( int32_t c = 0; c < 3; c++ ) {
		const float* row = table.data ( ) + ( 3 + c ) * 4;

		moved [ c ] = row [ 0 ] * lifted [ 0 ] + row [ 1 ] * lifted [ 1 ] + row [ 2 ] * lifted [ 2 ];
	}

	float luma = moved [ 0 ] * 0.2126f + moved [ 1 ] * 0.7152f + moved [ 2 ] * 0.0722f;
	float top = table [ ( profile_head + profile_steps ) * 4 + 1 ];
	float keep = 1.0f;

	for ( int32_t c = 0; c < 3; c++ ) {
		float low_part = moved [ c ] < 0.0f ? base::clamp ( luma / base::most ( luma - moved [ c ], 0.0000001f ), 0.0f, 1.0f ) : 1.0f;
		float high_part = moved [ c ] > top ? base::clamp ( ( top - luma ) / base::most ( moved [ c ] - luma, 0.0000001f ), 0.0f, 1.0f ) : 1.0f;

		keep = base::least ( keep, base::least ( low_part, high_part ) );
	}

	for ( int32_t c = 0; c < 3 && soft && luma >= 0.0000001f; c++ )
		moved [ c ] = luma + ( moved [ c ] - luma ) * keep;

	for ( int32_t c = 0; c < 3; c++ )
		shown [ c ] = draw::to_linear ( profile_code ( table, moved [ c ] ) );

	for ( int32_t c = 0; c < 3; c++ ) {
		const float* row = table.data ( ) + ( 6 + c ) * 4;

		out [ c ] = row [ 0 ] * shown [ 0 ] + row [ 1 ] * shown [ 1 ] + row [ 2 ] * shown [ 2 ];
	}
}

void fx::color_profile ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	bool soft = values [ 4 ] [ 0 ] >= 0.5f;

	profile_table ( values, table );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float alpha = base::most ( pixel [ 3 ], 0.00000001f );
		float rgb [ 3 ] = { pixel [ 0 ] / alpha, pixel [ 1 ] / alpha, pixel [ 2 ] / alpha };
		float made [ 3 ];

		profile_convert ( table, rgb, soft, made );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = base::clamp ( made [ c ], 0.0f, 1.0f ) * pixel [ 3 ];
	}
}

void fx::color_profile_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	profile_table ( values, table );
}

void fx::highlight_compression ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	float amount = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float knee = 1.0f - 0.75f * amount;
	float room = base::most ( 1.0f - knee, 0.00001f );

	if ( amount < 0.0001f )
		return;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float alpha = base::most ( pixel [ 3 ], 0.00000001f );
		float high = base::most ( pixel [ 0 ], base::most ( pixel [ 1 ], pixel [ 2 ] ) ) / alpha;

		if ( high < knee )
			continue;

		float squeezed = knee + room * ( 1.0f - base::exponent ( -( high - knee ) / room ) );
		float scale = squeezed / base::most ( high, 0.00000001f );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] *= scale;
	}
}

void fx::grow_bounds ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
}

void fx::conversions_add ( ) {
	kind& profile = catalog_add ( "color_profile", "Color profile converter", "Utility", "Reads the layer's colors as if they were written in one color space and rewrites them for another, such as S-Log3 to Rec.709 or Display P3 to sRGB.", color_profile );

	with_number ( profile, "input", 0.0f, 0.0f, 15.0f, "Space the colors are read in: 0 sRGB, 1 linear sRGB, 2 Rec.709, 3 Rec.2020, 4 linear Rec.2020, 5 Rec.2020 PQ, 6 Rec.2020 HLG, 7 Display P3, 8 linear P3, 9 ACEScg, 10 ACES2065-1, 11 ACEScct, 12 ARRI LogC3, 13 Sony S-Log3, 14 Panasonic V-Log, 15 gamma 2.2" );
	with_number ( profile, "linearize_input", 0.0f, 0.0f, 1.0f, "1 reads the input space without its curve, as linear values" );
	with_number ( profile, "output", 0.0f, 0.0f, 15.0f, "Space the colors are written in, numbered as for input" );
	with_number ( profile, "linearize_output", 0.0f, 0.0f, 1.0f, "1 writes the output space without its curve, as linear values" );
	with_number ( profile, "intent", 0.0f, 0.0f, 1.0f, "0 relative colorimetric clips colors the output cannot hold, 1 perceptual eases them in toward gray" );
	with_shade ( profile,
		"w = under / max(under.w, 0.00000001);"
		"x = clamp(vec(dot3(w, item(0)), dot3(w, item(1)), dot3(w, item(2)), 0), 0, 1);"
		"s = encode(x) * 4096; k = min(floor(s), 4095); f = s - k;"
		"a = vec(mix(item(9 + k.x).x, item(10 + k.x).x, f.x), mix(item(9 + k.y).x, item(10 + k.y).x, f.y), mix(item(9 + k.z).x, item(10 + k.z).x, f.z), 0);"
		"y = vec(dot3(a, item(3)), dot3(a, item(4)), dot3(a, item(5)), 0);"
		"luma = dot3(y, vec(0.2126, 0.7152, 0.0722, 0)); top = item(4105).y;"
		"lowpart = mix(1, clamp(luma / max(luma - y, 0.0000001), 0, 1), 1 - step(0, y));"
		"highpart = mix(1, clamp((top - luma) / max(y - luma, 0.0000001), 0, 1), 1 - step(y, top));"
		"both = min(lowpart, highpart); keep = min(min(both.x, both.y), both.z);"
		"y = mix(y, luma + (y - luma) * keep, step(0.5, p4.x) * step(0.0000001, luma));"
		"lo = vec(0, 0, 0, 0); hi = vec(4096, 4096, 4096, 0);"
		"repeat n from 0 to 11 {"
		"  mid = floor((lo + hi) * 0.5);"
		"  seen = vec(item(9 + mid.x).y, item(9 + mid.y).y, item(9 + mid.z).y, 0);"
		"  go = step(seen, y);"
		"  lo = mix(lo, mid, go); hi = mix(mid, hi, go);"
		"}"
		"first = vec(item(9 + lo.x).y, item(9 + lo.y).y, item(9 + lo.z).y, 0);"
		"second = vec(item(9 + hi.x).y, item(9 + hi.y).y, item(9 + hi.z).y, 0);"
		"part = clamp((y - first) / max(second - first, 0.00000001), 0, 1);"
		"shown = decode((lo + part) / 4096);"
		"r = clamp(vec(dot3(shown, item(6)), dot3(shown, item(7)), dot3(shown, item(8)), 0), 0, 1) * under.w;"
		"out = vec(r.x, r.y, r.z, under.w);" );
	prepare_named ( "color_profile", color_profile_prepare );

	kind& compress = catalog_add ( "highlight_compression", "HDR highlight compression", "Utility", "Rolls bright values above white smoothly back under it, so a high dynamic range picture keeps its highlight detail in an ordinary one.", highlight_compression );

	with_number ( compress, "amount", 100.0f, 0.0f, 100.0f, "How far down the roll-off starts, in percent; 0 leaves the picture alone" );
	with_shade ( compress,
		"u = under / max(under.w, 0.00000001);"
		"a = clamp(p0.x / 100, 0, 1); knee = 1 - 0.75 * a; room = max(1 - knee, 0.00001);"
		"high = max(u.x, max(u.y, u.z));"
		"squeezed = knee + room * (1 - exp2(-(high - knee) / room * 1.44269504));"
		"scale = mix(1, squeezed / max(high, 0.00000001), step(knee, high) * step(0.0001, a));"
		"r = under * scale;"
		"out = vec(r.x, r.y, r.z, under.w);" );

	kind& bounds = catalog_add ( "grow_bounds", "Grow bounds", "Utility", "Kept for After Effects projects and presets: Slate draws every layer across the whole frame, so effects after this one can already reach past the layer's edges.", grow_bounds );

	with_number ( bounds, "pixels", 100.0f, 0.0f, 30000.0f, "How far After Effects would widen the layer's box, in pixels; the picture is left as it is" );
	with_shade ( bounds, "out = under;" );
}