#include "fx/flips/flips.h"
#include "fx/directed_blurs/directed_blurs.h"
#include "fx/channel_math/channel_math.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

float fx::grid_wipe_cover ( const float values [ param_room ] [ 4 ], float width, float height, float px, float py ) {
	float done = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float cx = width * values [ 1 ] [ 0 ] / 100.0f;
	float cy = height * values [ 1 ] [ 1 ] / 100.0f;
	float turn = values [ 2 ] [ 0 ] * base::pi / 180.0f;
	float border = base::most ( values [ 3 ] [ 0 ], 0.5f );
	float tile = width / base::clamp ( base::floor ( values [ 4 ] [ 0 ] + 0.5f ), 1.0f, 1000.0f );
	int32_t shape = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 5 ] [ 0 ] + 0.5f ), 0.0f, 2.0f ) );
	bool reverse = values [ 6 ] [ 0 ] >= 0.5f;
	float reach = base::most ( base::root ( width * width + height * height ) * 0.5f, 1.0f );

	turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

	float c = base::cosine ( turn );
	float s = base::sine ( turn );
	float dx = px - cx;
	float dy = py - cy;
	float lx = dx * c + dy * s;
	float ly = -dx * s + dy * c;
	float tx = ( base::floor ( lx / tile ) + 0.5f ) * tile;
	float ty = ( base::floor ( ly / tile ) + 0.5f ) * tile;
	float far = shape == 0 ? base::absolute ( tx ) : shape == 1 ? base::root ( tx * tx + ty * ty ) : base::most ( base::absolute ( tx ), base::absolute ( ty ) );
	float delay = base::clamp ( far / reach, 0.0f, 1.0f );

	delay = reverse ? 1.0f - delay : delay;

	float part = base::clamp ( done * 2.0f - delay, 0.0f, 1.0f );
	float half = ( tile * 0.5f + border ) * ( 1.0f - part );
	float gap = base::most ( base::absolute ( lx - tx ), base::absolute ( ly - ty ) );

	return base::clamp ( ( half - gap ) / border, 0.0f, 1.0f );
}

void fx::grid_wipe ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float keep = grid_wipe_cover ( values, static_cast < float > ( picture.width ), static_cast < float > ( picture.height ), static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] *= keep;
		}
	}
}

void fx::twister_frame ( const float values [ param_room ] [ 4 ], float width, float height, float* frame ) {
	float turn = values [ 4 ] [ 0 ] * base::pi / 180.0f;

	turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

	float tx = base::cosine ( turn );
	float ty = base::sine ( turn );
	float cx = width * values [ 3 ] [ 0 ] / 100.0f;
	float cy = height * values [ 3 ] [ 1 ] / 100.0f;
	float low = 1.0e30f;
	float high = -1.0e30f;
	const float corners [ 4 ] [ 2 ] = { { 0.0f, 0.0f }, { width, 0.0f }, { 0.0f, height }, { width, height } };

	for ( const float* corner : corners ) {
		float s = ( corner [ 0 ] - cx ) * tx + ( corner [ 1 ] - cy ) * ty;

		low = base::least ( low, s );
		high = base::most ( high, s );
	}

	frame [ 0 ] = cx;
	frame [ 1 ] = cy;
	frame [ 2 ] = tx;
	frame [ 3 ] = ty;
	frame [ 4 ] = low;
	frame [ 5 ] = base::most ( high - low, 1.0f );
}

void fx::twister_back ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::canvas& out ) {
	if ( values [ 1 ] [ 0 ] < 0.5f || !other_layer ( picture, values [ 1 ] [ 0 ], when, out ) )
		copy_canvas ( picture, out );
}

void fx::twister ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	draw::canvas back;
	float frame [ 8 ];
	float done = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	bool shaded = values [ 2 ] [ 0 ] >= 0.5f;

	twister_frame ( values, static_cast < float > ( picture.width ), static_cast < float > ( picture.height ), frame );
	twister_back ( picture, values, when, back );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float rx = static_cast < float > ( x ) + 0.5f - frame [ 0 ];
			float ry = static_cast < float > ( y ) + 0.5f - frame [ 1 ];
			float s = rx * frame [ 2 ] + ry * frame [ 3 ];
			float d = -rx * frame [ 3 ] + ry * frame [ 2 ];
			float u = ( s - frame [ 4 ] ) / frame [ 5 ];
			float angle = 3.14159265f * base::clamp ( ( done * 1.5f - u ) / 0.5f, 0.0f, 1.0f );
			float co = base::cosine ( angle );
			float safe = base::absolute ( co ) <= 0.0001f ? 0.0001f : co;
			float flat = d / safe;
			float shade = shaded ? 0.3f + 0.7f * base::absolute ( co ) : 1.0f;
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float seen [ 4 ];

			if ( co >= 0.0f )
				draw::canvas_sample ( source, frame [ 0 ] + s * frame [ 2 ] - flat * frame [ 3 ], frame [ 1 ] + s * frame [ 3 ] + flat * frame [ 2 ], seen );
			else
				draw::canvas_sample ( back, frame [ 0 ] + s * frame [ 2 ] + flat * frame [ 3 ], frame [ 1 ] + s * frame [ 3 ] - flat * frame [ 2 ], seen );

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = seen [ c ] * shade;

			pixel [ 3 ] = seen [ 3 ];
		}
	}
}

void fx::twister_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	draw::canvas back;

	twister_frame ( values, static_cast < float > ( picture.width ), static_cast < float > ( picture.height ), extra );
	twister_back ( picture, values, when, back );
	table = back.rgba;
}

void fx::table_sample ( const base::list < float >& table, int32_t stride, int32_t offset, int32_t width, int32_t height, float x, float y, float* out ) {
	float fx = x - 0.5f;
	float fy = y - 0.5f;
	float left = base::floor ( fx );
	float top = base::floor ( fy );
	float tx = fx - left;
	float ty = fy - top;
	int32_t x0 = static_cast < int32_t > ( left );
	int32_t y0 = static_cast < int32_t > ( top );

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = 0.0f;

	for ( int32_t corner = 0; corner < 4; corner++ ) {
		int32_t sx = x0 + ( corner & 1 );
		int32_t sy = y0 + ( corner >> 1 );
		float weight = ( corner & 1 ? tx : 1.0f - tx ) * ( corner >> 1 ? ty : 1.0f - ty );

		if ( sx < 0 || sy < 0 || sx >= width || sy >= height || weight <= 0.0f )
			continue;

		for ( int32_t c = 0; c < 4; c++ )
			out [ c ] += table [ ( sy * width + sx ) * stride + offset + c ] * weight;
	}
}

void fx::warpomatic_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table ) {
	draw::canvas reveal;
	int32_t count = picture.width * picture.height;
	int32_t reactor = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ), 0.0f, 2.0f ) );
	int32_t reach = blur_reach ( values [ 3 ] [ 0 ] );
	bool shown = values [ 1 ] [ 0 ] >= 0.5f && other_layer ( picture, values [ 1 ] [ 0 ], when, reveal );
	base::list < float > own;
	base::list < float > soft;

	own.resize ( count );
	table.resize ( count * 8 );

	for ( int32_t i = 0; i < count; i++ ) {
		const float* pixel = picture.rgba.data ( ) + i * 4;
		float safe = base::most ( pixel [ 3 ], 0.00000001f );
		float rgb [ 3 ] = { draw::to_encoded ( pixel [ 0 ] / safe ), draw::to_encoded ( pixel [ 1 ] / safe ), draw::to_encoded ( pixel [ 2 ] / safe ) };

		own [ i ] = luma_of ( rgb ) * pixel [ 3 ];
	}

	soft = own;
	blur_plane ( soft.data ( ), picture.width, picture.height, 1, base::most ( reach, 2 ), base::most ( reach, 2 ), true );

	base::list < float > levels;

	levels.resize ( count );

	for ( int32_t i = 0; i < count; i++ ) {
		float level = own [ i ];

		if ( reactor == 1 )
			level = base::clamp ( base::absolute ( own [ i ] - soft [ i ] ) * 4.0f, 0.0f, 1.0f );
		else if ( reactor == 2 ) {
			float other = 0.0f;

			if ( shown ) {
				const float* pixel = reveal.rgba.data ( ) + i * 4;
				float safe = base::most ( pixel [ 3 ], 0.00000001f );
				float rgb [ 3 ] = { draw::to_encoded ( pixel [ 0 ] / safe ), draw::to_encoded ( pixel [ 1 ] / safe ), draw::to_encoded ( pixel [ 2 ] / safe ) };

				other = luma_of ( rgb ) * pixel [ 3 ];
			}

			level = base::absolute ( own [ i ] - other );
		}

		levels [ i ] = level;
	}

	blur_plane ( levels.data ( ), picture.width, picture.height, 1, reach, reach, true );

	for ( int32_t i = 0; i < count; i++ ) {
		table [ i * 8 ] = levels [ i ];
		table [ i * 8 + 1 ] = 0.0f;
		table [ i * 8 + 2 ] = 0.0f;
		table [ i * 8 + 3 ] = 0.0f;

		for ( int32_t c = 0; c < 4; c++ )
			table [ i * 8 + 4 + c ] = shown ? reveal.rgba [ i * 4 + c ] : 0.0f;
	}
}

void fx::warpomatic ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas source;
	int32_t width = picture.width;
	int32_t height = picture.height;
	float span = base::most ( values [ 6 ] [ 0 ] / 100.0f, 0.001f );
	float done = base::clamp ( values [ 0 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float edge = done * ( 1.0f + span ) - span;
	float amount = values [ 4 ] [ 0 ] * 10.0f;
	int32_t way = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 5 ] [ 0 ] + 0.5f ), 0.0f, 2.0f ) );

	warpomatic_table ( picture, values, when, table );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float level = table [ ( y * width + x ) * 8 ];
			float gx = ( table [ ( y * width + base::least ( x + 1, width - 1 ) ) * 8 ] - table [ ( y * width + base::most ( x - 1, 0 ) ) * 8 ] ) * 0.5f;
			float gy = ( table [ ( base::least ( y + 1, height - 1 ) * width + x ) * 8 ] - table [ ( base::most ( y - 1, 0 ) * width + x ) * 8 ] ) * 0.5f;
			float a = base::clamp ( ( level - edge ) / span, 0.0f, 1.0f );
			float dx = gx * amount * ( 1.0f - a );
			float dy = gy * amount * ( 1.0f - a );
			float ox = way == 2 ? -dy : dx;
			float oy = way == 2 ? dx : dy;
			float rx = way == 0 ? ox : -ox;
			float ry = way == 0 ? oy : -oy;
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float mine [ 4 ];
			float theirs [ 4 ];
			float* pixel = picture.rgba.data ( ) + ( y * width + x ) * 4;

			draw::canvas_sample ( source, px + ox, py + oy, mine );
			table_sample ( table, 8, 4, width, height, px + rx, py + ry, theirs );

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = theirs [ c ] * ( 1.0f - a ) + mine [ c ] * a;
		}
	}
}

void fx::warpomatic_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	warpomatic_table ( picture, values, when, table );
}

void fx::flips_add ( ) {
	kind& grid = catalog_add ( "grid_wipe", "Grid wipe", "Transition", "Wipes the layer away as a grid of tiles that shrink in turn from a center, in doors, radial or rectangular order, turned to any angle.", grid_wipe );

	with_number ( grid, "completion", 50.0f, 0.0f, 100.0f, "How far the wipe has gone, in percent" );
	with_point ( grid, "center", 50.0f, 50.0f, "Where the wipe starts, in percent of width and height" );
	with_number ( grid, "rotation", 0.0f, -3600.0f, 3600.0f, "Turn of the grid, in degrees" );
	with_number ( grid, "border", 1.0f, 0.0f, 500.0f, "Softness of the tile edges, in pixels" );
	with_number ( grid, "tiles", 12.0f, 1.0f, 1000.0f, "Number of tiles across" );
	with_number ( grid, "shape", 1.0f, 0.0f, 2.0f, "Order the tiles go in: 0 doors, 1 radial, 2 rectangular" );
	with_number ( grid, "reverse_transition", 0.0f, 0.0f, 1.0f, "1 starts from the outside instead" );
	with_shade ( grid,
		"spot = pos + 0.5; area = size; done = clamp(p0.x / 100, 0, 1);"
		"cx = area.x * p1.x / 100; cy = area.y * p1.y / 100; border = max(p3.x, 0.5);"
		"tile = area.x / clamp(floor(p4.x + 0.5), 1, 1000); shape = clamp(floor(p5.x + 0.5), 0, 2);"
		"reach = max(sqrt(area.x * area.x + area.y * area.y) * 0.5, 1);"
		"a = p2.x * 3.14159265 / 180; a = a - 6.2831853 * floor(a / 6.2831853); c = cos(a); s = sin(a);"
		"dx = spot.x - cx; dy = spot.y - cy; lx = dx * c + dy * s; ly = -dx * s + dy * c;"
		"tx = (floor(lx / tile) + 0.5) * tile; ty = (floor(ly / tile) + 0.5) * tile;"
		"far = mix(mix(abs(tx), sqrt(tx * tx + ty * ty), step(0.5, shape)), max(abs(tx), abs(ty)), step(1.5, shape));"
		"delay = clamp(far / reach, 0, 1); delay = mix(delay, 1 - delay, step(0.5, p6.x));"
		"part = clamp(done * 2 - delay, 0, 1); half = (tile * 0.5 + border) * (1 - part);"
		"gap = max(abs(lx - tx), abs(ly - ty));"
		"out = under * clamp((half - gap) / border, 0, 1);" );

	kind& twist = catalog_add ( "twister", "Twister", "Transition", "Twists the layer over like a ribbon along an axis, showing a backside layer as it turns, with shading.", twister );

	with_number ( twist, "completion", 50.0f, 0.0f, 100.0f, "How far the twist has travelled, in percent" );
	with_number ( twist, "backside", 0.0f, 0.0f, 100000.0f, "Id of the layer seen on the back; 0 uses this layer" );
	with_number ( twist, "shading", 1.0f, 0.0f, 1.0f, "1 darkens the ribbon as it turns away" );
	with_point ( twist, "center", 50.0f, 50.0f, "A point on the axis, in percent of width and height" );
	with_number ( twist, "axis", 0.0f, -3600.0f, 3600.0f, "Direction the twist travels along, in degrees" );
	with_shade ( twist,
		"rx = pos.x + 0.5 - p8.x; ry = pos.y + 0.5 - p8.y; s = rx * p8.z + ry * p8.w; d = -rx * p8.w + ry * p8.z;"
		"u = (s - p9.x) / p9.y; done = clamp(p0.x / 100, 0, 1);"
		"angle = 3.14159265 * clamp((done * 1.5 - u) / 0.5, 0, 1); co = cos(angle);"
		"safe = mix(co, 0.0001, step(abs(co), 0.0001)); flat = d / safe;"
		"shade = mix(1, 0.3 + 0.7 * abs(co), step(0.5, p2.x));"
		"front = sample(vec(p8.x + s * p8.z - flat * p8.w, p8.y + s * p8.w + flat * p8.z, 0, 0));"
		"bx = p8.x + s * p8.z + flat * p8.w - 0.5; by = p8.y + s * p8.w - flat * p8.z - 0.5;"
		"bl = floor(bx); bt = floor(by); bu = bx - bl; bv = by - bt;"
		"back = pick(in2, vec(bl, bt, size.x, size.y)) * ((1 - bu) * (1 - bv)) + pick(in2, vec(bl + 1, bt, size.x, size.y)) * (bu * (1 - bv)) + pick(in2, vec(bl, bt + 1, size.x, size.y)) * ((1 - bu) * bv) + pick(in2, vec(bl + 1, bt + 1, size.x, size.y)) * (bu * bv);"
		"seen = mix(back, front, step(0, co));"
		"out = vec(seen.x * shade, seen.y * shade, seen.z * shade, seen.w);" );
	prepare_named ( "twister", twister_prepare );

	kind& warp = catalog_add ( "warpomatic", "WarpoMatic", "Transition", "Dissolves the layer into another in the order of its brightness, contrast or difference, warping both along the slopes as they pass.", warpomatic );

	with_number ( warp, "completion", 50.0f, 0.0f, 100.0f, "How far the change has gone, in percent" );
	with_number ( warp, "layer_to_reveal", 0.0f, 0.0f, 100000.0f, "Id of the layer that shows through; 0 reveals nothing" );
	with_number ( warp, "reactor", 0.0f, 0.0f, 2.0f, "What sets the order: 0 brightness, 1 contrast, 2 difference from the revealed layer" );
	with_number ( warp, "smoothness", 8.0f, 0.0f, 500.0f, "How much the order map is softened, in pixels" );
	with_number ( warp, "warp_amount", 20.0f, -1000.0f, 1000.0f, "How far the pictures are pushed while they change, in pixels for a steep slope" );
	with_number ( warp, "warp_direction", 0.0f, 0.0f, 2.0f, "0 both pushed the same way, 1 opposing, 2 twisting" );
	with_number ( warp, "blend_span", 20.0f, 0.0f, 100.0f, "How gradual the change is at each point, in percent" );
	with_shade ( warp,
		"w = size.x; h = size.y; row = pos.y * w;"
		"level = item((row + pos.x) * 2).x;"
		"gx = (item((row + min(pos.x + 1, w - 1)) * 2).x - item((row + max(pos.x - 1, 0)) * 2).x) * 0.5;"
		"gy = (item((min(pos.y + 1, h - 1) * w + pos.x) * 2).x - item((max(pos.y - 1, 0) * w + pos.x) * 2).x) * 0.5;"
		"span = max(p6.x / 100, 0.001); done = clamp(p0.x / 100, 0, 1); edge = done * (1 + span) - span;"
		"a = clamp((level - edge) / span, 0, 1); k = p4.x * 10 * (1 - a); dx = gx * k; dy = gy * k;"
		"way = clamp(floor(p5.x + 0.5), 0, 2); tw = step(1.5, way);"
		"ox = mix(dx, -dy, tw); oy = mix(dy, dx, tw); sg = 1 - 2 * step(0.5, way); rx = ox * sg; ry = oy * sg;"
		"mine = sample(vec(pos.x + 0.5 + ox, pos.y + 0.5 + oy, 0, 0));"
		"qx = pos.x + rx; qy = pos.y + ry; ql = floor(qx); qt = floor(qy); qu = qx - ql; qv = qy - qt;"
		"x0 = clamp(ql, 0, w - 1); x1 = clamp(ql + 1, 0, w - 1); y0 = clamp(qt, 0, h - 1); y1 = clamp(qt + 1, 0, h - 1);"
		"t0 = item((y0 * w + x0) * 2 + 1) * step(0, ql) * step(0, qt) * step(ql, w - 1) * step(qt, h - 1);"
		"t1 = item((y0 * w + x1) * 2 + 1) * step(0, ql + 1) * step(0, qt) * step(ql + 1, w - 1) * step(qt, h - 1);"
		"t2 = item((y1 * w + x0) * 2 + 1) * step(0, ql) * step(0, qt + 1) * step(ql, w - 1) * step(qt + 1, h - 1);"
		"t3 = item((y1 * w + x1) * 2 + 1) * step(0, ql + 1) * step(0, qt + 1) * step(ql + 1, w - 1) * step(qt + 1, h - 1);"
		"theirs = t0 * ((1 - qu) * (1 - qv)) + t1 * (qu * (1 - qv)) + t2 * ((1 - qu) * qv) + t3 * (qu * qv);"
		"out = theirs * (1 - a) + mine * a;" );
	prepare_named ( "warpomatic", warpomatic_prepare );
}