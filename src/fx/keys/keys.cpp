#include "fx/keys/keys.h"
#include "fx/directed_blurs/directed_blurs.h"
#include "fx/channel_math/channel_math.h"
#include "fx/mask_warps/mask_warps.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

base::writer fx::keylight_shade_text;

float fx::linear_key_match ( const float* rgb, const float* key, int32_t mode, float tolerance, float softness ) {
	float far = 0.0f;

	if ( mode == 0 ) {
		float dr = rgb [ 0 ] - key [ 0 ];
		float dg = rgb [ 1 ] - key [ 1 ];
		float db = rgb [ 2 ] - key [ 2 ];

		far = base::root ( dr * dr + dg * dg + db * db ) * 0.57735027f;
	} else if ( mode == 1 ) {
		float own [ 3 ];
		float theirs [ 3 ];

		to_hsl ( rgb, own );
		to_hsl ( key, theirs );

		float turn = base::absolute ( own [ 0 ] - theirs [ 0 ] );

		far = base::least ( turn, 360.0f - turn ) / 180.0f;
	} else {
		float luma = rgb [ 0 ] * 0.2126f + rgb [ 1 ] * 0.7152f + rgb [ 2 ] * 0.0722f;
		float key_luma = key [ 0 ] * 0.2126f + key [ 1 ] * 0.7152f + key [ 2 ] * 0.0722f;
		float db = ( rgb [ 2 ] - luma ) / 1.8556f - ( key [ 2 ] - key_luma ) / 1.8556f;
		float dr = ( rgb [ 0 ] - luma ) / 1.5748f - ( key [ 0 ] - key_luma ) / 1.5748f;

		far = base::root ( db * db + dr * dr ) / 0.70710678f;
	}

	return 1.0f - base::clamp ( ( far - tolerance ) / base::most ( softness, 0.0001f ), 0.0f, 1.0f );
}

void fx::linear_color_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t mode = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ), 0.0f, 2.0f ) );
	float tolerance = values [ 2 ] [ 0 ] / 100.0f;
	float softness = values [ 3 ] [ 0 ] / 100.0f;
	bool keep = values [ 4 ] [ 0 ] >= 0.5f;

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float safe = base::most ( pixel [ 3 ], 0.00000001f );
		float rgb [ 3 ] = { draw::to_encoded ( pixel [ 0 ] / safe ), draw::to_encoded ( pixel [ 1 ] / safe ), draw::to_encoded ( pixel [ 2 ] / safe ) };
		float match = linear_key_match ( rgb, values [ 0 ], mode, tolerance, softness );
		float scale = keep ? match : 1.0f - match;

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= scale;
	}
}

void fx::spill_fix ( const float values [ param_room ] [ 4 ], float* rgb ) {
	const float* key = values [ 1 ];
	int32_t lead = key [ 1 ] >= key [ 0 ] && key [ 1 ] >= key [ 2 ] ? 1 : key [ 2 ] >= key [ 0 ] ? 2 : 0;
	int32_t first = lead == 0 ? 1 : 0;
	int32_t second = lead == 2 ? 1 : 2;
	bool ultra = values [ 0 ] [ 0 ] >= 0.5f;
	float range = base::clamp ( values [ 4 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float high = base::most ( rgb [ first ], rgb [ second ] );
	float middle = ( rgb [ first ] + rgb [ second ] ) * 0.5f;
	float limit = ultra ? base::mix ( high, middle, range ) : high;
	float own [ 3 ];
	float theirs [ 3 ];

	to_hsl ( rgb, own );
	to_hsl ( key, theirs );

	float turn = base::absolute ( own [ 0 ] - theirs [ 0 ] );
	float near = 1.0f - base::clamp ( base::least ( turn, 360.0f - turn ) / base::most ( values [ 2 ] [ 0 ] * 1.8f, 0.01f ), 0.0f, 1.0f );
	float weight = ultra ? near : 1.0f;
	float spill = base::most ( rgb [ lead ] - limit, 0.0f ) * weight;
	float before = rgb [ 0 ] * 0.2126f + rgb [ 1 ] * 0.7152f + rgb [ 2 ] * 0.0722f;

	rgb [ lead ] -= spill;
	rgb [ first ] += spill * base::clamp ( values [ 5 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) * 0.5f;
	rgb [ second ] += spill * base::clamp ( values [ 5 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) * 0.5f;

	float gray = rgb [ 0 ] * 0.2126f + rgb [ 1 ] * 0.7152f + rgb [ 2 ] * 0.0722f;
	float fade = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f ) * base::least ( spill * 4.0f, 1.0f );

	for ( int32_t c = 0; c < 3; c++ )
		rgb [ c ] = base::mix ( rgb [ c ], gray, fade );

	float after = rgb [ 0 ] * 0.2126f + rgb [ 1 ] * 0.7152f + rgb [ 2 ] * 0.0722f;

	for ( int32_t c = 0; c < 3; c++ )
		rgb [ c ] = base::clamp ( rgb [ c ] + ( before - after ) * base::clamp ( values [ 6 ] [ 0 ] / 100.0f, 0.0f, 1.0f ), 0.0f, 1.0f );
}

void fx::spill_suppressor ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float safe = base::most ( pixel [ 3 ], 0.00000001f );
		float rgb [ 3 ] = { draw::to_encoded ( pixel [ 0 ] / safe ), draw::to_encoded ( pixel [ 1 ] / safe ), draw::to_encoded ( pixel [ 2 ] / safe ) };

		spill_fix ( values, rgb );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = draw::to_linear ( rgb [ c ] ) * pixel [ 3 ];
	}
}

void fx::wire_frame ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, draw::canvas& out ) {
	double gap = static_cast < double > ( base::floor ( values [ 6 ] [ 0 ] + 0.5f ) ) / base::most ( when.rate, 1.0 );

	if ( !when.fetch || !when.fetch ( when.from, when.time + gap, out ) || out.width != picture.width || out.height != picture.height )
		copy_canvas ( picture, out );
}

void fx::wire_removal ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	draw::canvas other;
	float ax = static_cast < float > ( picture.width ) * values [ 0 ] [ 0 ] / 100.0f;
	float ay = static_cast < float > ( picture.height ) * values [ 0 ] [ 1 ] / 100.0f;
	float ex = static_cast < float > ( picture.width ) * values [ 1 ] [ 0 ] / 100.0f - ax;
	float ey = static_cast < float > ( picture.height ) * values [ 1 ] [ 1 ] / 100.0f - ay;
	float length = base::most ( base::root ( ex * ex + ey * ey ), 0.0001f );
	float tx = ex / length;
	float ty = ey / length;
	float nx = -ty;
	float ny = tx;
	int32_t style = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 2 ] [ 0 ] + 0.5f ), 0.0f, 3.0f ) );
	float half = base::most ( values [ 3 ] [ 0 ] * 0.5f, 0.25f );
	float soft = base::most ( half * values [ 4 ] [ 0 ] / 100.0f, 0.5f );
	float mirror = base::clamp ( values [ 5 ] [ 0 ] / 100.0f, 0.0f, 1.0f );

	copy_canvas ( picture, source );
	wire_frame ( picture, values, when, other );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float rx = px - ax;
			float ry = py - ay;
			float t = base::clamp ( rx * tx + ry * ty, 0.0f, length );
			float d = rx * nx + ry * ny;
			float qx = rx - tx * t;
			float qy = ry - ty * t;
			float far = base::root ( qx * qx + qy * qy );
			float w = base::clamp ( ( half + soft - far ) / soft, 0.0f, 1.0f );
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			if ( w <= 0.0f )
				continue;

			float side = d >= 0.0f ? 1.0f : -1.0f;
			float left [ 4 ];
			float right [ 4 ];
			float mirrored [ 4 ];
			float made [ 4 ];
			float bx = ax + tx * t;
			float by = ay + ty * t;

			draw::canvas_sample ( source, bx - nx * ( half + 1.0f ), by - ny * ( half + 1.0f ), left );
			draw::canvas_sample ( source, bx + nx * ( half + 1.0f ), by + ny * ( half + 1.0f ), right );
			draw::canvas_sample ( source, px - nx * 2.0f * d, py - ny * 2.0f * d, mirrored );

			float across = base::clamp ( ( d + half ) / ( 2.0f * half ), 0.0f, 1.0f );
			float pushed [ 4 ];

			if ( style == 3 )
				draw::canvas_sample ( source, px + side * ( half + 1.0f ), py, pushed );
			else
				draw::canvas_sample ( source, px + nx * side * ( half + 1.0f - base::absolute ( d ) ), py + ny * side * ( half + 1.0f - base::absolute ( d ) ), pushed );

			for ( int32_t c = 0; c < 4; c++ ) {
				float faded = base::mix ( left [ c ], right [ c ], across );
				float base_value = style == 0 ? faded : style == 1 ? other.rgba [ ( y * picture.width + x ) * 4 + c ] : pushed [ c ];

				made [ c ] = base::mix ( base_value, mirrored [ c ], style == 1 ? 0.0f : mirror );
			}

			for ( int32_t c = 0; c < 4; c++ )
				pixel [ c ] = base::mix ( pixel [ c ], made [ c ], w );
		}
	}
}

void fx::wire_removal_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	draw::canvas other;

	wire_frame ( picture, values, when, other );
	table = other.rgba;
}

void fx::difference_planes ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table ) {
	draw::canvas other;
	base::list < float > own = picture.rgba;
	int32_t reach = blur_reach ( values [ 4 ] [ 0 ] );
	int32_t count = picture.width * picture.height;
	bool fetched = values [ 0 ] [ 0 ] >= 0.5f && other_layer ( picture, values [ 0 ] [ 0 ], when, other );

	if ( !fetched ) {
		other.width = picture.width;
		other.height = picture.height;
		other.rgba.resize ( count * 4 );

		for ( int32_t i = 0; i < count * 4; i++ )
			other.rgba [ i ] = 0.0f;
	}

	blur_plane ( own.data ( ), picture.width, picture.height, 4, reach, reach, false );
	blur_plane ( other.rgba.data ( ), picture.width, picture.height, 4, reach, reach, false );
	table.resize ( count * 8 );

	for ( int32_t i = 0; i < count; i++ ) {
		for ( int32_t c = 0; c < 4; c++ ) {
			table [ i * 8 + c ] = own [ i * 4 + c ];
			table [ i * 8 + 4 + c ] = other.rgba [ i * 4 + c ];
		}
	}
}

void fx::difference_matte ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	float tolerance = values [ 2 ] [ 0 ] / 100.0f;
	float softness = base::most ( values [ 3 ] [ 0 ] / 100.0f, 0.0001f );
	bool matte = values [ 1 ] [ 0 ] >= 0.5f;

	difference_planes ( picture, values, when, table );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		const float* own = table.data ( ) + i * 8;
		const float* theirs = own + 4;
		float* pixel = picture.rgba.data ( ) + i * 4;
		float far = base::absolute ( own [ 3 ] - theirs [ 3 ] );

		for ( int32_t c = 0; c < 3; c++ )
			far = base::most ( far, base::absolute ( draw::to_encoded ( own [ c ] / base::most ( own [ 3 ], 0.00000001f ) ) * own [ 3 ] - draw::to_encoded ( theirs [ c ] / base::most ( theirs [ 3 ], 0.00000001f ) ) * theirs [ 3 ] ) );

		float keep = base::clamp ( ( far - tolerance ) / softness, 0.0f, 1.0f );

		if ( matte ) {
			pixel [ 0 ] = pixel [ 1 ] = pixel [ 2 ] = draw::to_linear ( keep );
			pixel [ 3 ] = 1.0f;

			continue;
		}

		for ( int32_t c = 0; c < 4; c++ )
			pixel [ c ] *= keep;
	}
}

void fx::difference_matte_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	difference_planes ( picture, values, when, table );
}

void fx::outline_nearest ( const base::list < float >& points, float px, float py, float* out ) {
	int32_t count = points.count ( ) / 2;
	float best = 1.0e30f;
	float crossings = 0.0f;

	out [ 0 ] = px;
	out [ 1 ] = py;

	for ( int32_t k = 0; k < count; k++ ) {
		int32_t next = ( k + 1 ) % count;
		float ax = points [ k * 2 ];
		float ay = points [ k * 2 + 1 ];
		float ex = points [ next * 2 ] - ax;
		float ey = points [ next * 2 + 1 ] - ay;
		float t = base::clamp ( ( ( px - ax ) * ex + ( py - ay ) * ey ) / base::most ( ex * ex + ey * ey, 0.000000001f ), 0.0f, 1.0f );
		float qx = ax + ex * t;
		float qy = ay + ey * t;
		float far = ( px - qx ) * ( px - qx ) + ( py - qy ) * ( py - qy );

		if ( far < best ) {
			best = far;
			out [ 0 ] = qx;
			out [ 1 ] = qy;
		}

		if ( ( ay > py ) != ( points [ next * 2 + 1 ] > py ) && px < ax + ( py - ay ) * ex / ey )
			crossings += 1.0f;
	}

	out [ 2 ] = base::root ( best );
	out [ 3 ] = crossings * 0.5f - base::floor ( crossings * 0.5f ) > 0.25f ? 1.0f : 0.0f;
}

void fx::inner_outer_alpha ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table ) {
	draw::outline inner;
	draw::outline outer;
	base::list < float > inside;
	base::list < float > outside;
	int32_t width = picture.width;
	int32_t height = picture.height;
	float radius = base::most ( values [ 2 ] [ 0 ], 0.5f );
	float threshold = base::clamp ( values [ 5 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	bool invert = values [ 6 ] [ 0 ] >= 0.5f;
	float blend = base::clamp ( values [ 7 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	base::list < float > alpha;

	table.resize ( width * height * 4 );
	alpha.resize ( width * height );

	for ( int32_t i = 0; i < width * height; i++ ) {
		alpha [ i ] = picture.rgba [ i * 4 + 3 ];
		table [ i * 4 ] = 1.0f;
		table [ i * 4 + 1 ] = 0.0f;
		table [ i * 4 + 2 ] = 0.0f;
		table [ i * 4 + 3 ] = 0.0f;
	}

	if ( !when.fetch_mask || !when.fetch_mask ( when.from, static_cast < int32_t > ( values [ 0 ] [ 0 ] + 0.5f ), when.time, inner ) )
		return;

	bool single = values [ 1 ] [ 0 ] < 0.5f || !when.fetch_mask ( when.from, static_cast < int32_t > ( values [ 1 ] [ 0 ] + 0.5f ), when.time, outer );

	outline_resample ( inner, inner_outer_points, inside );

	if ( !single )
		outline_resample ( outer, inner_outer_points, outside );

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float near_in [ 4 ];
			float near_out [ 4 ];
			float fg [ 4 ];
			float bg [ 4 ];
			float value = 0.0f;
			const float* own = picture.rgba.data ( ) + ( y * width + x ) * 4;

			outline_nearest ( inside, px, py, near_in );

			if ( single ) {
				float sign = near_in [ 3 ] > 0.5f ? -1.0f : 1.0f;
				float signed_far = near_in [ 2 ] * sign;
				float dx = near_in [ 2 ] > 0.000001f ? ( px - near_in [ 0 ] ) / near_in [ 2 ] * sign : 0.0f;
				float dy = near_in [ 2 ] > 0.000001f ? ( py - near_in [ 1 ] ) / near_in [ 2 ] * sign : 0.0f;

				if ( signed_far <= -radius ) {
					value = 1.0f;
				} else if ( signed_far >= radius ) {
					value = 0.0f;
				} else {
					draw::canvas_sample ( picture, near_in [ 0 ] - dx * radius, near_in [ 1 ] - dy * radius, fg );
					draw::canvas_sample ( picture, near_in [ 0 ] + dx * radius, near_in [ 1 ] + dy * radius, bg );

					float span = 0.0f;
					float dot = 0.0f;

					for ( int32_t c = 0; c < 4; c++ ) {
						span += ( fg [ c ] - bg [ c ] ) * ( fg [ c ] - bg [ c ] );
						dot += ( own [ c ] - bg [ c ] ) * ( fg [ c ] - bg [ c ] );
					}

					value = span > 0.0001f ? base::clamp ( dot / span, 0.0f, 1.0f ) : base::clamp ( 0.5f - signed_far / ( 2.0f * radius ), 0.0f, 1.0f );
				}
			} else {
				outline_nearest ( outside, px, py, near_out );

				if ( near_in [ 3 ] > 0.5f ) {
					value = 1.0f;
				} else if ( near_out [ 3 ] < 0.5f ) {
					value = 0.0f;
				} else {
					draw::canvas_sample ( picture, near_in [ 0 ], near_in [ 1 ], fg );
					draw::canvas_sample ( picture, near_out [ 0 ], near_out [ 1 ], bg );

					float span = 0.0f;
					float dot = 0.0f;

					for ( int32_t c = 0; c < 4; c++ ) {
						span += ( fg [ c ] - bg [ c ] ) * ( fg [ c ] - bg [ c ] );
						dot += ( own [ c ] - bg [ c ] ) * ( fg [ c ] - bg [ c ] );
					}

					value = span > 0.0001f ? base::clamp ( dot / span, 0.0f, 1.0f ) : near_out [ 2 ] / base::most ( near_in [ 2 ] + near_out [ 2 ], 0.0001f );
				}
			}

			value = value < threshold ? 0.0f : value;
			alpha [ y * width + x ] = invert ? 1.0f - value : value;
		}
	}

	int32_t thin = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 3 ] [ 0 ] + 0.5f ), 0.0f, 100.0f ) );

	if ( thin > 0 ) {
		plane_extreme ( alpha, width, height, thin, true, false );
		plane_extreme ( alpha, width, height, thin, false, false );
	}

	int32_t feather = blur_reach ( values [ 4 ] [ 0 ] );

	if ( feather > 0 )
		blur_plane ( alpha.data ( ), width, height, 1, feather, feather, true );

	for ( int32_t i = 0; i < width * height; i++ )
		table [ i * 4 ] = base::mix ( base::clamp ( alpha [ i ], 0.0f, 1.0f ), 1.0f, blend );
}

void fx::inner_outer_key ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;

	inner_outer_alpha ( picture, values, when, table );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			picture.rgba [ i * 4 + c ] *= table [ i * 4 ];
}

void fx::inner_outer_key_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	inner_outer_alpha ( picture, values, when, table );
}

void fx::cleaner_table ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, base::list < float >& table ) {
	draw::canvas before;
	draw::canvas after;
	int32_t count = picture.width * picture.height;
	double gap = 1.0 / base::most ( when.rate, 1.0 );
	bool calm = values [ 1 ] [ 0 ] >= 0.5f && when.fetch && when.fetch ( when.from, when.time - gap, before ) && when.fetch ( when.from, when.time + gap, after ) && before.width == picture.width && after.width == picture.width && before.height == picture.height && after.height == picture.height;

	table.resize ( count * 4 );

	for ( int32_t i = 0; i < count; i++ ) {
		table [ i * 4 ] = calm ? ( before.rgba [ i * 4 + 3 ] + after.rgba [ i * 4 + 3 ] ) * 0.5f : picture.rgba [ i * 4 + 3 ];
		table [ i * 4 + 1 ] = calm ? 1.0f : 0.0f;
		table [ i * 4 + 2 ] = 0.0f;
		table [ i * 4 + 3 ] = 0.0f;
	}
}

void fx::key_cleaner ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > table;
	draw::canvas source;
	int32_t reach = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ), 0.0f, 12.0f ) );
	float contrast = values [ 2 ] [ 0 ] / 100.0f;
	float strength = base::clamp ( values [ 3 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float spread = base::most ( static_cast < float > ( reach ), 0.5f );

	cleaner_table ( picture, values, when, table );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			const float* own = source.rgba.data ( ) + ( y * picture.width + x ) * 4;
			float own_safe = base::most ( own [ 3 ], 0.00000001f );
			float sum = 0.0f;
			float weights = 0.0f;

			for ( int32_t j = -reach; j <= reach; j++ ) {
				for ( int32_t i = -reach; i <= reach; i++ ) {
					int32_t qx = base::clamp ( x + i, 0, picture.width - 1 );
					int32_t qy = base::clamp ( y + j, 0, picture.height - 1 );
					const float* other = source.rgba.data ( ) + ( qy * picture.width + qx ) * 4;
					float other_safe = base::most ( other [ 3 ], 0.00000001f );
					float dr = other [ 0 ] / other_safe - own [ 0 ] / own_safe;
					float dg = other [ 1 ] / other_safe - own [ 1 ] / own_safe;
					float db = other [ 2 ] / other_safe - own [ 2 ] / own_safe;
					float w = base::exponent ( -( dr * dr + dg * dg + db * db ) * 50.0f - static_cast < float > ( i * i + j * j ) / ( 2.0f * spread * spread ) );

					sum += other [ 3 ] * w;
					weights += w;
				}
			}

			float smooth = sum / base::most ( weights, 0.000001f );
			float steady = table [ ( y * picture.width + x ) * 4 + 1 ] > 0.5f ? ( smooth + table [ ( y * picture.width + x ) * 4 ] ) * 0.5f : smooth;
			float sharp = base::clamp ( ( steady - 0.5f ) * contrast + 0.5f, 0.0f, 1.0f );
			float alpha = base::mix ( own [ 3 ], sharp, strength );
			float scale = own [ 3 ] >= 0.00001f ? alpha / own [ 3 ] : 0.0f;

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = own [ c ] * scale;

			pixel [ 3 ] = own [ 3 ] >= 0.00001f ? alpha : 0.0f;
		}
	}
}

void fx::key_cleaner_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	cleaner_table ( picture, values, when, table );
}

void fx::keylight_matte ( const float values [ param_room ] [ 4 ], const float* pixel, float* out ) {
	const float* screen = values [ 0 ];
	int32_t lead = screen [ 1 ] >= screen [ 0 ] && screen [ 1 ] >= screen [ 2 ] ? 1 : screen [ 2 ] >= screen [ 0 ] ? 2 : 0;
	int32_t first = lead == 0 ? 1 : 0;
	int32_t second = lead == 2 ? 1 : 2;
	float gain = values [ 1 ] [ 0 ] / 100.0f;
	float balance = base::clamp ( values [ 2 ] [ 0 ] / 100.0f, 0.0f, 1.0f );
	float black = values [ 3 ] [ 0 ] / 100.0f;
	float white = base::most ( values [ 3 ] [ 1 ] / 100.0f, black + 0.001f );
	float full = base::most ( screen [ lead ] - ( screen [ first ] * balance + screen [ second ] * ( 1.0f - balance ) ), 0.02f );
	float safe = base::most ( pixel [ 3 ], 0.00000001f );
	float rgb [ 3 ] = { draw::to_encoded ( pixel [ 0 ] / safe ), draw::to_encoded ( pixel [ 1 ] / safe ), draw::to_encoded ( pixel [ 2 ] / safe ) };
	float others = rgb [ first ] * balance + rgb [ second ] * ( 1.0f - balance );
	float matte = base::clamp ( ( 1.0f - base::most ( rgb [ lead ] - others, 0.0f ) / full * gain - black ) / ( white - black ), 0.0f, 1.0f );

	rgb [ lead ] = base::least ( rgb [ lead ], others );
	out [ 0 ] = rgb [ 0 ];
	out [ 1 ] = rgb [ 1 ];
	out [ 2 ] = rgb [ 2 ];
	out [ 3 ] = matte;
}

void fx::plane_extreme ( base::list < float >& plane, int32_t width, int32_t height, int32_t reach, bool across, bool most ) {
	base::list < float > kept = plane;

	if ( reach < 1 )
		return;

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			float made = kept [ y * width + x ];

			for ( int32_t k = -reach; k <= reach; k++ ) {
				int32_t sx = across ? base::clamp ( x + k, 0, width - 1 ) : x;
				int32_t sy = across ? y : base::clamp ( y + k, 0, height - 1 );
				float seen = kept [ sy * width + sx ];

				made = most ? base::most ( made, seen ) : base::least ( made, seen );
			}

			plane [ y * width + x ] = made;
		}
	}
}

void fx::keylight ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	int32_t count = picture.width * picture.height;
	base::list < float > colors;
	base::list < float > matte;
	int32_t spot = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 6 ] [ 0 ] + 0.5f ), 0.0f, 50.0f ) );
	int32_t grow = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 4 ] [ 0 ] + 0.5f ), -50.0f, 50.0f ) );
	int32_t soft = blur_reach ( values [ 5 ] [ 0 ] );
	int32_t view = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 7 ] [ 0 ] + 0.5f ), 0.0f, 2.0f ) );

	colors.resize ( count * 4 );
	matte.resize ( count );

	for ( int32_t i = 0; i < count; i++ ) {
		float made [ 4 ];

		keylight_matte ( values, picture.rgba.data ( ) + i * 4, made );

		for ( int32_t c = 0; c < 4; c++ )
			colors [ i * 4 + c ] = made [ c ];

		matte [ i ] = made [ 3 ];
	}

	const bool order [ 8 ] = { false, false, true, true, true, true, false, false };

	for ( int32_t k = 0; k < 8; k++ )
		plane_extreme ( matte, picture.width, picture.height, spot, k % 2 == 0, order [ k ] );

	plane_extreme ( matte, picture.width, picture.height, base::magnitude ( grow ), true, grow > 0 );
	plane_extreme ( matte, picture.width, picture.height, base::magnitude ( grow ), false, grow > 0 );

	if ( soft > 0 )
		blur_plane ( matte.data ( ), picture.width, picture.height, 1, soft, soft, true );

	for ( int32_t i = 0; i < count; i++ ) {
		float* pixel = picture.rgba.data ( ) + i * 4;
		float m = base::clamp ( matte [ i ], 0.0f, 1.0f );

		if ( view == 1 ) {
			pixel [ 0 ] = pixel [ 1 ] = pixel [ 2 ] = draw::to_linear ( m );
			pixel [ 3 ] = 1.0f;
		} else if ( view == 2 ) {
			float state = m >= 1.0f ? 1.0f : m < 0.0000001f ? 0.0f : 0.5f;

			pixel [ 0 ] = pixel [ 1 ] = pixel [ 2 ] = draw::to_linear ( state );
			pixel [ 3 ] = 1.0f;
		} else {
			float alpha = m * pixel [ 3 ];

			for ( int32_t c = 0; c < 3; c++ )
				pixel [ c ] = draw::to_linear ( colors [ i * 4 + c ] ) * alpha;

			pixel [ 3 ] = alpha;
		}
	}
}

void fx::keys_add ( ) {
	kind& linear = catalog_add ( "linear_color_key", "Linear color key", "Keying", "Keys or keeps a color by how far each pixel is from it in RGB, in hue or in chroma, with a matching tolerance and softness.", linear_color_key );

	with_color ( linear, "key_color", 0x00FF00, "The color to match" );
	with_number ( linear, "match_colors", 0.0f, 0.0f, 2.0f, "0 using RGB, 1 using hue, 2 using chroma" );
	with_number ( linear, "matching_tolerance", 10.0f, 0.0f, 100.0f, "How far from the color still counts as a full match, in percent" );
	with_number ( linear, "matching_softness", 10.0f, 0.0f, 100.0f, "Width of the soft edge past the tolerance, in percent" );
	with_number ( linear, "key_operation", 0.0f, 0.0f, 1.0f, "0 makes the matching colors transparent, 1 keeps only them" );
	with_shade ( linear,
		"c = encode(under / max(under.w, 0.00000001)); k = p0; mode = clamp(floor(p1.x + 0.5), 0, 2);"
		"dd = c - k; f0 = sqrt(dot3(dd, dd)) * 0.57735027;"
		"h1 = to_hsl(c); h2 = to_hsl(k); turn = abs(h1.x - h2.x); f1 = min(turn, 360 - turn) / 180;"
		"l1 = dot3(c, vec(0.2126, 0.7152, 0.0722, 0)); l2 = dot3(k, vec(0.2126, 0.7152, 0.0722, 0));"
		"db = (c.z - l1) / 1.8556 - (k.z - l2) / 1.8556; dr = (c.x - l1) / 1.5748 - (k.x - l2) / 1.5748;"
		"f2 = sqrt(db * db + dr * dr) / 0.70710678;"
		"far = mix(mix(f0, f1, step(0.5, mode)), f2, step(1.5, mode));"
		"match = 1 - clamp((far - p2.x / 100) / max(p3.x / 100, 0.0001), 0, 1);"
		"out = under * mix(1 - match, match, step(0.5, p4.x));" );

	kind& spill = catalog_add ( "spill_suppressor", "Advanced spill suppressor", "Keying", "Takes screen spill out of a keyed subject: standard limits the screen color, ultra works only near the key hue and can desaturate, correct the color and restore lost brightness.", spill_suppressor );

	with_number ( spill, "method", 1.0f, 0.0f, 1.0f, "0 standard, 1 ultra" );
	with_color ( spill, "key_color", 0x00FF00, "The screen color whose spill is removed" );
	with_number ( spill, "tolerance", 50.0f, 0.0f, 100.0f, "How far from the key hue the ultra method still works, in percent" );
	with_number ( spill, "desaturate", 20.0f, 0.0f, 100.0f, "How much spilled areas lose their color, in percent" );
	with_number ( spill, "spill_range", 50.0f, 0.0f, 100.0f, "How hard the ultra method limits the screen color, in percent" );
	with_number ( spill, "spill_color_correction", 30.0f, 0.0f, 100.0f, "How much of the removed spill comes back as the opposite color, in percent" );
	with_number ( spill, "luma_correction", 50.0f, 0.0f, 100.0f, "How much of the lost brightness is restored, in percent" );
	with_shade ( spill,
		"c = encode(under / max(under.w, 0.00000001)); k = p1;"
		"lg = step(k.x, k.y) * step(k.z, k.y); lb = (1 - lg) * step(k.x, k.z); lr = 1 - lg - lb;"
		"lead = c.x * lr + c.y * lg + c.z * lb;"
		"o1 = mix(c.y, c.x, step(0.5, lg + lb)); o2 = mix(c.z, c.y, lb);"
		"ultra = step(0.5, p0.x); range = clamp(p4.x / 100, 0, 1);"
		"limit = mix(max(o1, o2), mix(max(o1, o2), (o1 + o2) * 0.5, range), ultra);"
		"h1 = to_hsl(c); h2 = to_hsl(k); turn = abs(h1.x - h2.x);"
		"near = 1 - clamp(min(turn, 360 - turn) / max(p2.x * 1.8, 0.01), 0, 1);"
		"spill = max(lead - limit, 0) * mix(1, near, ultra);"
		"before = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"give = spill * clamp(p5.x / 100, 0, 1) * 0.5;"
		"c = c + vec(lr, lg, lb, 0) * (-spill) + vec(1 - lr, 1 - lg, 1 - lb, 0) * give;"
		"gray = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"c = mix(c, vec(gray, gray, gray, 0), clamp(p3.x / 100, 0, 1) * min(spill * 4, 1));"
		"after = dot3(c, vec(0.2126, 0.7152, 0.0722, 0));"
		"c = clamp(c + (before - after) * clamp(p6.x / 100, 0, 1), 0, 1);"
		"rgb = decode(c) * under.w;"
		"out = vec(rgb.x, rgb.y, rgb.z, under.w);" );

	kind& wire = catalog_add ( "wire_removal", "Simple wire removal", "Keying", "Paints out a thin wire or rig between two points by filling it from either side, from another frame or by pushing the edges in, with a soft edge and mirror blending.", wire_removal );

	with_point ( wire, "point_a", 30.0f, 10.0f, "One end of the wire, in percent of width and height" );
	with_point ( wire, "point_b", 70.0f, 90.0f, "The other end, in percent of width and height" );
	with_number ( wire, "removal_style", 0.0f, 0.0f, 3.0f, "0 fade across, 1 frame offset, 2 displace, 3 displace horizontally" );
	with_number ( wire, "thickness", 6.0f, 0.0f, 500.0f, "Width of the wire in pixels" );
	with_number ( wire, "slope", 50.0f, 0.0f, 400.0f, "Softness of the edge, in percent of the half width" );
	with_number ( wire, "mirror_blend", 0.0f, 0.0f, 100.0f, "Mixes in the picture mirrored across the wire, in percent" );
	with_number ( wire, "frame_offset", 1.0f, -1000.0f, 1000.0f, "Frames away from which the frame offset style takes its fill" );
	with_shade ( wire,
		"spot = pos + 0.5; area = size;"
		"ax = area.x * p0.x / 100; ay = area.y * p0.y / 100; ex = area.x * p1.x / 100 - ax; ey = area.y * p1.y / 100 - ay;"
		"len = max(sqrt(ex * ex + ey * ey), 0.0001); tx = ex / len; ty = ey / len; nx = -ty; ny = tx;"
		"st = clamp(floor(p2.x + 0.5), 0, 3); half = max(p3.x * 0.5, 0.25); soft = max(half * p4.x / 100, 0.5); mir = clamp(p5.x / 100, 0, 1);"
		"rx = spot.x - ax; ry = spot.y - ay; t = clamp(rx * tx + ry * ty, 0, len); d = rx * nx + ry * ny;"
		"qx = rx - tx * t; qy = ry - ty * t; far = sqrt(qx * qx + qy * qy);"
		"w = clamp((half + soft - far) / soft, 0, 1);"
		"side = 1 - 2 * (1 - step(0, d)); bx = ax + tx * t; by = ay + ty * t;"
		"left = sample(vec(bx - nx * (half + 1), by - ny * (half + 1), 0, 0)); right = sample(vec(bx + nx * (half + 1), by + ny * (half + 1), 0, 0));"
		"mirrored = sample(vec(spot.x - nx * 2 * d, spot.y - ny * 2 * d, 0, 0));"
		"across = clamp((d + half) / (2 * half), 0, 1);"
		"pa = sample(vec(spot.x + nx * side * (half + 1 - abs(d)), spot.y + ny * side * (half + 1 - abs(d)), 0, 0));"
		"pb = sample(vec(spot.x + side * (half + 1), spot.y, 0, 0));"
		"pushed = mix(pa, pb, step(2.5, st));"
		"framed = item(pos.y * area.x + pos.x);"
		"base = mix(mix(left, right, across), framed, step(0.5, st) * (1 - step(1.5, st)));"
		"base = mix(base, pushed, step(1.5, st));"
		"made = mix(base, mirrored, mir * (1 - step(0.5, st) * (1 - step(1.5, st))));"
		"out = mix(under, made, w);" );
	prepare_named ( "wire_removal", wire_removal_prepare );

	kind& difference = catalog_add ( "difference_matte", "Difference matte", "Keying", "Makes transparent whatever matches a clean plate on another layer, with tolerance, softness and a blur before the comparison.", difference_matte );

	with_number ( difference, "difference_layer", 0.0f, 0.0f, 100000.0f, "Id of the clean plate layer; 0 for none" );
	with_number ( difference, "view", 0.0f, 0.0f, 1.0f, "0 the keyed result, 1 the matte alone" );
	with_number ( difference, "matching_tolerance", 15.0f, 0.0f, 100.0f, "How different a pixel must be to stay, in percent" );
	with_number ( difference, "matching_softness", 10.0f, 0.0f, 100.0f, "Width of the soft edge past the tolerance, in percent" );
	with_number ( difference, "blur_before_difference", 1.0f, 0.0f, 100.0f, "Blur on both layers before comparing, in pixels" );
	with_shade ( difference,
		"a = item(pos.y * size.x * 2 + pos.x * 2); b = item(pos.y * size.x * 2 + pos.x * 2 + 1);"
		"ea = encode(a / max(a.w, 0.00000001)) * a.w; eb = encode(b / max(b.w, 0.00000001)) * b.w;"
		"d = abs(ea - eb); far = max(abs(a.w - b.w), max(d.x, max(d.y, d.z)));"
		"keep = clamp((far - p2.x / 100) / max(p3.x / 100, 0.0001), 0, 1);"
		"g = decode(vec(keep, keep, keep, 0));"
		"out = mix(under * keep, vec(g.x, g.y, g.z, 1), step(0.5, p1.x));" );
	prepare_named ( "difference_matte", difference_matte_prepare );

	kind& inout = catalog_add ( "inner_outer_key", "Inner/outer key", "Keying", "Pulls a soft-edged subject from between a mask around its inside and a mask around its outside, or across the edge of a single mask, by comparing each edge pixel with the colors on either side.", inner_outer_key );

	with_number ( inout, "foreground", 1.0f, 1.0f, 100.0f, "Mask inside the subject, counting from 1" );
	with_number ( inout, "background", 0.0f, 0.0f, 100.0f, "Mask outside the subject; 0 uses the foreground mask alone" );
	with_number ( inout, "single_mask_highlight_radius", 20.0f, 0.5f, 1000.0f, "Half the width of the edge band around a single mask, in pixels" );
	with_number ( inout, "edge_thin", 0.0f, 0.0f, 100.0f, "Pulls the edge in, in pixels" );
	with_number ( inout, "edge_feather", 0.0f, 0.0f, 500.0f, "Softens the edge, in pixels" );
	with_number ( inout, "edge_threshold", 0.0f, 0.0f, 100.0f, "Edge values below this become transparent, in percent" );
	with_number ( inout, "invert_extraction", 0.0f, 0.0f, 1.0f, "1 keeps the outside instead" );
	with_number ( inout, "blend_with_original", 0.0f, 0.0f, 100.0f, "Mixes the result back with the untouched layer, in percent" );
	with_shade ( inout, "out = under * item(pos.y * size.x + pos.x).x;" );
	prepare_named ( "inner_outer_key", inner_outer_key_prepare );

	kind& cleaner = catalog_add ( "key_cleaner", "Key cleaner", "Keying", "Rebuilds detail in a keyed edge by smoothing the matte only between pixels of like color, steadies it against the neighboring frames, and sets its contrast.", key_cleaner );

	with_number ( cleaner, "edge_radius", 4.0f, 0.0f, 12.0f, "How far the edge is rebuilt, in pixels" );
	with_number ( cleaner, "reduce_chatter", 0.0f, 0.0f, 1.0f, "1 averages the edge with the frames before and after" );
	with_number ( cleaner, "alpha_contrast", 100.0f, 0.0f, 1000.0f, "Contrast of the cleaned edge, in percent" );
	with_number ( cleaner, "strength", 100.0f, 0.0f, 100.0f, "How much of the cleaning is used, in percent" );
	with_shade ( cleaner,
		"r = clamp(floor(p0.x + 0.5), 0, 12); spread = max(r, 0.5); own = in1; os = own / max(own.w, 0.00000001); sum = 0; total = 0;"
		"repeat j from -r to r {"
		"  repeat i from -r to r {"
		"    o = fetch_edge(in1, i, j); dd = o / max(o.w, 0.00000001) - os;"
		"    w = exp2((-(dd.x * dd.x + dd.y * dd.y + dd.z * dd.z) * 50 - (i * i + j * j) / (2 * spread * spread)) * 1.44269504);"
		"    sum = sum + o.w * w; total = total + w;"
		"  }"
		"}"
		"smooth = sum / max(total, 0.000001); t = item(pos.y * size.x + pos.x);"
		"steady = mix(smooth, (smooth + t.x) * 0.5, step(0.5, t.y));"
		"sharp = clamp((steady - 0.5) * (p2.x / 100) + 0.5, 0, 1);"
		"alpha = mix(own.w, sharp, clamp(p3.x / 100, 0, 1)); live = step(0.00001, own.w);"
		"rgb = own * (alpha / max(own.w, 0.00001)) * live;"
		"out = vec(rgb.x, rgb.y, rgb.z, alpha * live);" );
	prepare_named ( "key_cleaner", key_cleaner_prepare );

	kind& light = catalog_add ( "keylight", "Keylight", "Keying", "Screen keyer with screen gain and balance, clip black and white, despot, shrink or grow, softness and despill, viewed as the result, the screen matte or its status.", keylight );

	with_color ( light, "screen_color", 0x10C030, "Color of the screen" );
	with_number ( light, "screen_gain", 100.0f, 0.0f, 400.0f, "How strongly the screen color is taken out, in percent" );
	with_number ( light, "screen_balance", 50.0f, 0.0f, 100.0f, "Which of the other two colors the screen is measured against, in percent" );
	with_point ( light, "clip", 0.0f, 100.0f, "Clip black and clip white of the screen matte, in percent" );
	with_number ( light, "shrink_grow", 0.0f, -50.0f, 50.0f, "Pulls the matte in or pushes it out, in pixels" );
	with_number ( light, "softness", 0.0f, 0.0f, 200.0f, "Blurs the matte, in pixels" );
	with_number ( light, "despot", 0.0f, 0.0f, 50.0f, "Removes specks and holes up to this size from the matte, in pixels" );
	with_number ( light, "view", 0.0f, 0.0f, 2.0f, "0 final result, 1 screen matte, 2 status: black, white and gray for partly keyed" );

	base::writer& text = keylight_shade_text;
	const char* const sides [ 2 ] = { "fetch_edge(in0, k, 0).w", "fetch_edge(in0, 0, k).w" };
	const char* const picks [ 2 ] = { "min", "max" };
	const int32_t morph [ 8 ] = { 0, 0, 1, 1, 1, 1, 0, 0 };

	text.clear ( );
	text.add (
		"k = p0; lead = step(k.x, k.y) * step(k.z, k.y); blue = (1 - lead) * step(k.x, k.z); red = 1 - lead - blue;"
		"c = encode(under / max(under.w, 0.00000001));"
		"bal = clamp(p2.x / 100, 0, 1); black = p3.x / 100; white = max(p3.y / 100, black + 0.001);"
		"kl = k.x * red + k.y * lead + k.z * blue; k1 = mix(k.y, k.x, step(0.5, lead + blue)); k2 = mix(k.z, k.y, blue);"
		"full = max(kl - (k1 * bal + k2 * (1 - bal)), 0.02);"
		"cl = c.x * red + c.y * lead + c.z * blue; c1 = mix(c.y, c.x, step(0.5, lead + blue)); c2 = mix(c.z, c.y, blue);"
		"others = c1 * bal + c2 * (1 - bal);"
		"m = clamp((1 - max(cl - others, 0) / full * (p1.x / 100) - black) / (white - black), 0, 1);"
		"fixed = c - vec(red, lead, blue, 0) * max(cl - others, 0);"
		"out = vec(fixed.x, fixed.y, fixed.z, m);" );

	for ( int32_t pass = 0; pass < 8; pass++ ) {
		text.add ( "---r = clamp(floor(p6.x + 0.5), 0, 50); m = under.w; repeat k from -r to r { m = " ).add ( picks [ morph [ pass ] ] ).add ( "(m, " ).add ( sides [ pass % 2 ] ).add ( "); } out = vec(under.x, under.y, under.z, m);" );
	}

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		text.add ( "---g = clamp(floor(p4.x + 0.5), -50, 50); r = abs(g); grow = step(0.5, g); m = under.w; repeat k from -r to r { m = mix(min(m, " ).add ( sides [ pass ] ).add ( "), max(m, " ).add ( sides [ pass ] ).add ( "), grow); } out = vec(under.x, under.y, under.z, m);" );
	}

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		text.add ( "---r = clamp(floor(p5.x * 0.6 + 0.5), 0, 600); n = r * 2 + 1; sum = 0;"
			"repeat k from -3 * r to 3 * r {"
			"  s = k + 3 * r; a = s + 2; b = s - n + 2; c = s - 2 * n + 2; d = s - 3 * n + 2;"
			"  wt = a * (a - 1) * 0.5 * step(2, a) - 3 * b * (b - 1) * 0.5 * step(2, b) + 3 * c * (c - 1) * 0.5 * step(2, c) - d * (d - 1) * 0.5 * step(2, d);"
			"  sum = sum + " ).add ( sides [ pass ] ).add ( " * wt;"
			"}"
			"out = vec(under.x, under.y, under.z, sum / (n * n * n));" );
	}

	text.add ( "---m = clamp(under.w, 0, 1); v = clamp(floor(p7.x + 0.5), 0, 2);"
		"st = mix(0.5, 0, 1 - step(0.0000001, m)); st = mix(st, 1, step(1, m));"
		"g = decode(vec(m, m, m, 0)); s = decode(vec(st, st, st, 0));"
		"a = m * in1.w; rgb = decode(under) * a;"
		"made = mix(vec(rgb.x, rgb.y, rgb.z, a), vec(g.x, g.y, g.z, 1), step(0.5, v));"
		"out = mix(made, vec(s.x, s.y, s.z, 1), step(1.5, v));" );
	with_shade ( light, text.get ( ) );
}