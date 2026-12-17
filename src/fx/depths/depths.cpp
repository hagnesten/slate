#include "fx/depths/depths.h"
#include "fx/channel_math/channel_math.h"
#include "fx/directed_blurs/directed_blurs.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

void fx::depth_plane ( const draw::canvas& picture, float id, const context& when, base::list < float >& table ) {
	draw::canvas other;
	const draw::canvas& from = id >= 0.5f && other_layer ( picture, id, when, other ) ? other : picture;
	int32_t count = picture.width * picture.height;

	table.resize ( count * 4 );

	for ( int32_t i = 0; i < count; i++ ) {
		const float* pixel = from.rgba.data ( ) + i * 4;
		float safe = base::most ( pixel [ 3 ], 0.00000001f );
		float rgb [ 3 ] = { draw::to_encoded ( pixel [ 0 ] / safe ), draw::to_encoded ( pixel [ 1 ] / safe ), draw::to_encoded ( pixel [ 2 ] / safe ) };

		table [ i * 4 ] = luma_of ( rgb );
		table [ i * 4 + 1 ] = pixel [ 3 ];
		table [ i * 4 + 2 ] = 0.0f;
		table [ i * 4 + 3 ] = 0.0f;
	}
}

float fx::depth_at ( const base::list < float >& table, int32_t width, int32_t height, int32_t x, int32_t y ) {
	return table [ ( base::clamp ( y, 0, height - 1 ) * width + base::clamp ( x, 0, width - 1 ) ) * 4 ];
}

void fx::id_color ( float id, float* out ) {
	float hsl [ 3 ] = { noise_at ( static_cast < uint32_t > ( static_cast < int32_t > ( id ) ), 7u, 0u ) * 360.0f, 0.7f, 0.5f };
	float rgb [ 3 ];

	from_hsl ( hsl, rgb );

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = id < 0.5f ? 0.0f : rgb [ c ];
}

void fx::channel_extract ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	int32_t channel = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ), 0.0f, 3.0f ) );
	float black = values [ 2 ] [ 0 ] / 100.0f;
	float white = base::most ( values [ 3 ] [ 0 ] / 100.0f, black + 0.0001f );

	depth_plane ( picture, values [ 0 ] [ 0 ], when, table );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float d = depth_at ( table, picture.width, picture.height, x, y );
			float rgb [ 3 ];
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			if ( channel == 0 || channel == 3 ) {
				float level = channel == 0 ? d : table [ ( y * picture.width + x ) * 4 + 1 ];
				float g = base::clamp ( ( level - black ) / ( white - black ), 0.0f, 1.0f );

				rgb [ 0 ] = rgb [ 1 ] = rgb [ 2 ] = g;
			} else if ( channel == 1 ) {
				id_color ( base::floor ( d * 255.0f + 0.5f ), rgb );
			} else {
				float gx = ( depth_at ( table, picture.width, picture.height, x + 1, y ) - depth_at ( table, picture.width, picture.height, x - 1, y ) ) * 0.5f;
				float gy = ( depth_at ( table, picture.width, picture.height, x, y + 1 ) - depth_at ( table, picture.width, picture.height, x, y - 1 ) ) * 0.5f;
				float nx = -gx * 20.0f;
				float ny = -gy * 20.0f;
				float inverse = 1.0f / base::root ( nx * nx + ny * ny + 1.0f );

				rgb [ 0 ] = nx * inverse * 0.5f + 0.5f;
				rgb [ 1 ] = ny * inverse * 0.5f + 0.5f;
				rgb [ 2 ] = inverse * 0.5f + 0.5f;
			}

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = draw::to_linear ( rgb [ c ] );

			pixel [ 3 ] = 1.0f;
		}
	}
}

void fx::depth_matte ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float edge = values [ 1 ] [ 0 ] / 100.0f;
	float soft = base::most ( values [ 2 ] [ 0 ] / 100.0f, 0.0001f );
	bool invert = values [ 3 ] [ 0 ] >= 0.5f;

	depth_plane ( picture, values [ 0 ] [ 0 ], when, table );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float keep = base::clamp ( ( edge - table [ i * 4 ] ) / soft + 0.5f, 0.0f, 1.0f );

		keep = invert ? 1.0f - keep : keep;

		for ( int32_t c = 0; c < 4; c++ )
			picture.rgba [ i * 4 + c ] *= keep;
	}
}

void fx::depth_of_field ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas source;
	float focus = values [ 1 ] [ 0 ] / 100.0f;
	float most = base::most ( values [ 2 ] [ 0 ], 0.0f );
	float half = base::clamp ( values [ 3 ] [ 0 ] / 200.0f, 0.0f, 0.4999f );
	float lean = base::power ( 2.0f, ( 50.0f - values [ 4 ] [ 0 ] ) / 50.0f );

	depth_plane ( picture, values [ 0 ] [ 0 ], when, table );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float d = table [ ( y * picture.width + x ) * 4 ];
			float spread = base::clamp ( ( base::absolute ( d - focus ) - half ) / ( 1.0f - half ), 0.0f, 1.0f );
			float radius = most * base::power ( spread, lean );
			float sum [ 4 ] = { };
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t k = 0; k < focus_taps; k++ ) {
				float turn = static_cast < float > ( k ) * 2.39996323f;
				float reach = base::root ( ( static_cast < float > ( k ) + 0.5f ) / static_cast < float > ( focus_taps ) ) * radius;
				float seen [ 4 ];

				turn -= 6.2831853f * base::floor ( turn / 6.2831853f );
				draw::canvas_sample ( source, static_cast < float > ( x ) + 0.5f + base::cosine ( turn ) * reach, static_cast < float > ( y ) + 0.5f + base::sine ( turn ) * reach, seen );

				for ( int32_t c = 0; c < 4; c++ )
					sum [ c ] += seen [ c ];
			}

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = sum [ c ] / static_cast < float > ( focus_taps );
		}
	}
}

void fx::fog_3d ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float start = values [ 2 ] [ 0 ] / 100.0f;
	float end = values [ 3 ] [ 0 ] / 100.0f;
	float strength = base::clamp ( values [ 4 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float thick = 1.0f + base::most ( values [ 5 ] [ 0 ], 0.0f ) / 10.0f;
	float fog [ 3 ];

	depth_plane ( picture, values [ 0 ] [ 0 ], when, table );

	for ( int32_t c = 0; c < 3; c++ )
		fog [ c ] = draw::to_linear ( values [ 1 ] [ c ] );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float amount = base::clamp ( ( table [ i * 4 ] - start ) / ( base::absolute ( end - start ) < 0.0001f ? 0.0001f : end - start ), 0.0f, 1.0f );
		float f = ( 1.0f - base::exponent ( -amount * thick ) ) / ( 1.0f - base::exponent ( -thick ) ) * strength;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = base::mix ( pixel [ c ], fog [ c ] * pixel [ 3 ], f );
	}
}

void fx::id_matte_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table ) {
	float wanted = base::floor ( values [ 1 ] [ 0 ] + 0.5f );
	bool invert = values [ 3 ] [ 0 ] >= 0.5f;
	bool cover = values [ 4 ] [ 0 ] >= 0.5f;
	int32_t reach = blur_reach ( values [ 2 ] [ 0 ] );

	depth_plane ( picture, values [ 0 ] [ 0 ], when, table );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float id = base::floor ( table [ i * 4 ] * 255.0f + 0.5f );
		float m = base::absolute ( id - wanted ) < 0.5f ? 1.0f : 0.0f;

		m = invert ? 1.0f - m : m;
		table [ i * 4 ] = cover ? m * table [ i * 4 + 1 ] : m;
		table [ i * 4 + 1 ] = 0.0f;
	}

	if ( reach > 0 )
		blur_plane ( table.data ( ), picture.width, picture.height, 4, reach, reach, true );
}

void fx::id_matte ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;

	id_matte_table ( picture, values, when, table );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			picture.rgba [ i * 4 + c ] *= table [ i * 4 ];
}

void fx::identifier ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	bool luma = values [ 1 ] [ 0 ] >= 0.5f;
	float pick = base::floor ( values [ 2 ] [ 0 ] + 0.5f );
	float strength = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	depth_plane ( picture, values [ 0 ] [ 0 ], when, table );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float id = base::floor ( table [ i * 4 ] * 255.0f + 0.5f );
		float rgb [ 3 ];

		if ( luma )
			rgb [ 0 ] = rgb [ 1 ] = rgb [ 2 ] = id / 255.0f;
		else
			id_color ( id, rgb );

		float dim = pick >= 0.0f && base::absolute ( id - pick ) >= 0.5f ? 0.25f : 1.0f;

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = base::mix ( pixel [ c ], draw::to_linear ( rgb [ c ] * dim ), strength );

		pixel [ 3 ] = base::mix ( pixel [ 3 ], 1.0f, strength );
	}
}

void fx::first_depth_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	depth_plane ( picture, values [ 0 ] [ 0 ], when, table );
}

void fx::id_matte_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	id_matte_table ( picture, values, when, table );
}

void fx::depths_add ( ) {
	kind& extract = catalog_add ( "channel_extract", "3D channel extract", "3D Channel", "Shows one channel of a render pass layer as a picture: depth between a black and a white point, object IDs as colors, surface normals worked out from the depth, or coverage.", channel_extract );

	with_number ( extract, "depth_layer", 0.0f, 0.0f, 100000.0f, "Id of the pass layer, brighter meaning farther or a higher ID; 0 uses this layer" );
	with_number ( extract, "channel", 0.0f, 0.0f, 3.0f, "0 Z depth, 1 object ID, 2 surface normals, 3 coverage" );
	with_number ( extract, "black_point", 0.0f, -1000.0f, 1000.0f, "Value shown as black, in percent" );
	with_number ( extract, "white_point", 100.0f, -1000.0f, 1000.0f, "Value shown as white, in percent" );
	with_shade ( extract,
		"w = size.x; h = size.y; row = pos.y * w; t = item(row + pos.x); d = t.x; ch = clamp(floor(p1.x + 0.5), 0, 3);"
		"black = p2.x / 100; white = max(p3.x / 100, black + 0.0001);"
		"level = mix(d, t.y, step(2.5, ch)); g = clamp((level - black) / (white - black), 0, 1);"
		"id = floor(d * 255 + 0.5); col = from_hsl(vec(hash(vec(id, 7, 0, 0)) * 360, 0.7, 0.5, 0)) * step(0.5, id);"
		"gx = (item(row + min(pos.x + 1, w - 1)).x - item(row + max(pos.x - 1, 0)).x) * 0.5;"
		"gy = (item(min(pos.y + 1, h - 1) * w + pos.x).x - item(max(pos.y - 1, 0) * w + pos.x).x) * 0.5;"
		"nx = -gx * 20; ny = -gy * 20; inv = 1 / sqrt(nx * nx + ny * ny + 1);"
		"nrm = vec(nx * inv * 0.5 + 0.5, ny * inv * 0.5 + 0.5, inv * 0.5 + 0.5, 0);"
		"made = vec(g, g, g, 0); made = mix(made, col, step(0.5, ch) * (1 - step(1.5, ch))); made = mix(made, nrm, step(1.5, ch) * (1 - step(2.5, ch)));"
		"rgb = decode(made);"
		"out = vec(rgb.x, rgb.y, rgb.z, 1);" );
	prepare_named ( "channel_extract", first_depth_prepare );

	kind& matte = catalog_add ( "depth_matte", "Depth matte", "3D Channel", "Keeps what is nearer than a depth read from a pass layer, with a soft edge, or what is farther when inverted.", depth_matte );

	with_number ( matte, "depth_layer", 0.0f, 0.0f, 100000.0f, "Id of the depth pass layer, brighter meaning farther; 0 uses this layer" );
	with_number ( matte, "depth", 50.0f, -1000.0f, 1000.0f, "Depth where the cut happens, in percent" );
	with_number ( matte, "feather", 5.0f, 0.0f, 1000.0f, "Width of the soft edge, in percent of the depth range" );
	with_number ( matte, "invert", 0.0f, 0.0f, 1.0f, "1 keeps what is farther instead" );
	with_shade ( matte,
		"d = item(pos.y * size.x + pos.x).x;"
		"keep = clamp((p1.x / 100 - d) / max(p2.x / 100, 0.0001) + 0.5, 0, 1); keep = mix(keep, 1 - keep, step(0.5, p3.x));"
		"out = under * keep;" );
	prepare_named ( "depth_matte", first_depth_prepare );

	kind& focus = catalog_add ( "depth_of_field", "Depth of field", "3D Channel", "Blurs the layer by how far each point lies from a focal plane, read from a depth pass layer, with a focal thickness and a bias toward near or far.", depth_of_field );

	with_number ( focus, "depth_layer", 0.0f, 0.0f, 100000.0f, "Id of the depth pass layer, brighter meaning farther; 0 uses this layer" );
	with_number ( focus, "focal_distance", 50.0f, -1000.0f, 1000.0f, "Depth in sharp focus, in percent" );
	with_number ( focus, "maximum_radius", 12.0f, 0.0f, 500.0f, "Largest blur in pixels" );
	with_number ( focus, "focal_thickness", 10.0f, 0.0f, 100.0f, "Depth range kept sharp around the focal distance, in percent" );
	with_number ( focus, "focal_bias", 50.0f, 0.0f, 100.0f, "How fast the blur grows away from focus; higher grows sooner, in percent" );
	with_shade ( focus,
		"d = item(pos.y * size.x + pos.x).x; half = clamp(p3.x / 200, 0, 0.4999);"
		"spread = clamp((abs(d - p1.x / 100) - half) / (1 - half), 0, 1);"
		"radius = max(p2.x, 0) * pow(spread, exp2((50 - p4.x) / 50)); sum = 0;"
		"repeat k from 0 to 31 {"
		"  turn = k * 2.39996323; turn = turn - 6.2831853 * floor(turn / 6.2831853); reach = sqrt((k + 0.5) / 32) * radius;"
		"  sum = sum + sample(vec(pos.x + 0.5 + cos(turn) * reach, pos.y + 0.5 + sin(turn) * reach, 0, 0));"
		"}"
		"out = sum / 32;" );
	prepare_named ( "depth_of_field", first_depth_prepare );

	kind& fog = catalog_add ( "fog_3d", "Fog 3D", "3D Channel", "Fills the distance with fog by the depth from a pass layer, between a start and an end depth, with an opacity and a density.", fog_3d );

	with_number ( fog, "depth_layer", 0.0f, 0.0f, 100000.0f, "Id of the depth pass layer, brighter meaning farther; 0 uses this layer" );
	with_color ( fog, "fog_color", 0xB8C4D0, "Color of the fog" );
	with_number ( fog, "fog_start_depth", 20.0f, -1000.0f, 1000.0f, "Depth where the fog begins, in percent" );
	with_number ( fog, "fog_end_depth", 100.0f, -1000.0f, 1000.0f, "Depth where the fog is thickest, in percent" );
	with_number ( fog, "fog_opacity", 100.0f, 0.0f, 100.0f, "Strength of the fog, in percent" );
	with_number ( fog, "scattering_density", 10.0f, 0.0f, 1000.0f, "How quickly the fog thickens with depth" );
	with_shade ( fog,
		"d = item(pos.y * size.x + pos.x).x; start = p2.x / 100; span = p3.x / 100 - start; span = mix(span, 0.0001, step(abs(span), 0.0001));"
		"amount = clamp((d - start) / span, 0, 1); thick = 1 + max(p5.x, 0) / 10;"
		"f = (1 - exp2(-amount * thick * 1.44269504)) / (1 - exp2(-thick * 1.44269504)) * clamp(p4.x / 100, 0, 1);"
		"rgb = mix(under, decode(p1) * under.w, f);"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );
	prepare_named ( "fog_3d", first_depth_prepare );

	kind& ids = catalog_add ( "id_matte", "ID matte", "3D Channel", "Keeps only the object with one ID, read from an ID pass layer, with a feathered edge, inversion and coverage.", id_matte );

	with_number ( ids, "depth_layer", 0.0f, 0.0f, 100000.0f, "Id of the ID pass layer, whose brightness times 255 is the object ID; 0 uses this layer" );
	with_number ( ids, "id_selection", 1.0f, 0.0f, 255.0f, "The object ID kept" );
	with_number ( ids, "feather", 0.0f, 0.0f, 500.0f, "Softens the matte edge, in pixels" );
	with_number ( ids, "invert", 0.0f, 0.0f, 1.0f, "1 keeps everything but that object" );
	with_number ( ids, "use_coverage", 0.0f, 0.0f, 1.0f, "1 multiplies by the pass layer's alpha for clean edges" );
	with_shade ( ids, "out = under * item(pos.y * size.x + pos.x).x;" );
	prepare_named ( "id_matte", id_matte_prepare );

	kind& marker = catalog_add ( "identifier", "Identifier", "3D Channel", "Shows the object IDs of a pass layer as distinct colors or gray levels, and can pick one object out.", identifier );

	with_number ( marker, "depth_layer", 0.0f, 0.0f, 100000.0f, "Id of the ID pass layer; 0 uses this layer" );
	with_number ( marker, "display", 0.0f, 0.0f, 1.0f, "0 a color for each ID, 1 the ID as a gray level" );
	with_number ( marker, "highlight_id", -1.0f, -1.0f, 255.0f, "ID shown at full strength while the rest are dimmed; -1 for none" );
	with_number ( marker, "opacity", 100.0f, 0.0f, 100.0f, "How much the IDs cover the layer, in percent" );
	with_shade ( marker,
		"d = item(pos.y * size.x + pos.x).x; id = floor(d * 255 + 0.5); pick = floor(p2.x + 0.5); k = clamp(p3.x / 100, 0, 1);"
		"col = from_hsl(vec(hash(vec(id, 7, 0, 0)) * 360, 0.7, 0.5, 0)) * step(0.5, id);"
		"col = mix(col, vec(id / 255, id / 255, id / 255, 0), step(0.5, p1.x));"
		"dim = mix(1, 0.25, step(0, pick) * step(0.5, abs(id - pick)));"
		"rgb = mix(under, decode(col * dim), k);"
		"out = vec(rgb.x, rgb.y, rgb.z, mix(under.w, 1, k));" );
	prepare_named ( "identifier", first_depth_prepare );
}