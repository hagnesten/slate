#include "fx/spheres/spheres.h"
#include "fx/tools/tools.h"
#include "base/math/math.h"

base::writer fx::sphere_texts [ sphere_text_room ];

int32_t fx::sphere_text_count = 0;

base::writer& fx::sphere_text ( ) {
	base::writer& made = sphere_texts [ base::least ( sphere_text_count, sphere_text_room - 1 ) ];

	sphere_text_count = base::least ( sphere_text_count + 1, sphere_text_room );
	made.clear ( );

	return made;
}

void fx::sphere_direction ( float x, float y, float width, float height, float* out ) {
	float lon = ( x / width - 0.5f ) * 6.2831853f;
	float lat = ( 0.5f - y / height ) * 3.14159265f;
	float flat = base::cosine ( lat );

	out [ 0 ] = flat * base::sine ( lon );
	out [ 1 ] = base::sine ( lat );
	out [ 2 ] = flat * base::cosine ( lon );
}

void fx::sphere_coords ( const float* d, float width, float height, float* out ) {
	float lon = base::angle_of ( d [ 0 ], d [ 2 ] );
	float lat = base::angle_of ( d [ 1 ], base::root ( d [ 0 ] * d [ 0 ] + d [ 2 ] * d [ 2 ] ) );

	out [ 0 ] = ( lon / 6.2831853f + 0.5f ) * width;
	out [ 1 ] = ( 0.5f - lat / 3.14159265f ) * height;
}

void fx::sphere_sample ( const draw::canvas& from, float x, float y, float* out ) {
	float width = static_cast < float > ( from.width );
	float sx = x - 0.5f;
	float sy = base::clamp ( y - 0.5f, 0.0f, static_cast < float > ( from.height - 1 ) );
	float left = base::floor ( sx );
	float top = base::floor ( sy );
	float u = sx - left;
	float v = sy - top;

	left = base::clamp ( left - width * base::floor ( left / width ), 0.0f, width - 1.0f );

	float right = left + 1.0f - width * ( left >= width - 1.0f ? 1.0f : 0.0f );
	float bottom = base::least ( top + 1.0f, static_cast < float > ( from.height - 1 ) );
	const float* a = from.rgba.data ( ) + ( static_cast < int32_t > ( top ) * from.width + static_cast < int32_t > ( left ) ) * 4;
	const float* b = from.rgba.data ( ) + ( static_cast < int32_t > ( top ) * from.width + static_cast < int32_t > ( right ) ) * 4;
	const float* c = from.rgba.data ( ) + ( static_cast < int32_t > ( bottom ) * from.width + static_cast < int32_t > ( left ) ) * 4;
	const float* d = from.rgba.data ( ) + ( static_cast < int32_t > ( bottom ) * from.width + static_cast < int32_t > ( right ) ) * 4;

	for ( int32_t k = 0; k < 4; k++ )
		out [ k ] = a [ k ] * ( ( 1.0f - u ) * ( 1.0f - v ) ) + b [ k ] * ( u * ( 1.0f - v ) ) + c [ k ] * ( ( 1.0f - u ) * v ) + d [ k ] * ( u * v );
}

void fx::sphere_turn ( float pan, float tilt, float roll, bool inverse, float* out ) {
	float angles [ 3 ] = { pan * base::pi / 180.0f, tilt * base::pi / 180.0f, roll * base::pi / 180.0f };

	for ( float& each : angles )
		each -= 2.0f * base::pi * base::floor ( each / ( 2.0f * base::pi ) );

	float cy = base::cosine ( angles [ 0 ] );
	float sy = base::sine ( angles [ 0 ] );
	float cx = base::cosine ( angles [ 1 ] );
	float sx = base::sine ( angles [ 1 ] );
	float cz = base::cosine ( angles [ 2 ] );
	float sz = base::sine ( angles [ 2 ] );
	float ry [ 9 ] = { cy, 0.0f, sy, 0.0f, 1.0f, 0.0f, -sy, 0.0f, cy };
	float rx [ 9 ] = { 1.0f, 0.0f, 0.0f, 0.0f, cx, sx, 0.0f, -sx, cx };
	float rz [ 9 ] = { cz, -sz, 0.0f, sz, cz, 0.0f, 0.0f, 0.0f, 1.0f };
	float half [ 9 ];
	float whole [ 9 ];

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 3; c++ )
			half [ r * 3 + c ] = rx [ r * 3 ] * rz [ c ] + rx [ r * 3 + 1 ] * rz [ 3 + c ] + rx [ r * 3 + 2 ] * rz [ 6 + c ];

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 3; c++ )
			whole [ r * 3 + c ] = ry [ r * 3 ] * half [ c ] + ry [ r * 3 + 1 ] * half [ 3 + c ] + ry [ r * 3 + 2 ] * half [ 6 + c ];

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 3; c++ )
			out [ r * 3 + c ] = inverse ? whole [ c * 3 + r ] : whole [ r * 3 + c ];
}

void fx::sphere_apply ( const float* m, const float* d, float* out ) {
	for ( int32_t r = 0; r < 3; r++ )
		out [ r ] = m [ r * 3 ] * d [ 0 ] + m [ r * 3 + 1 ] * d [ 1 ] + m [ r * 3 + 2 ] * d [ 2 ];
}

void fx::sphere_dir_text ( base::writer& out, const char* name ) {
	out.add ( name ).add ( "lon = ((pos.x + 0.5) / size.x - 0.5) * 6.2831853; " );
	out.add ( name ).add ( "lat = (0.5 - (pos.y + 0.5) / size.y) * 3.14159265; " );
	out.add ( name ).add ( "flat = cos(" ).add ( name ).add ( "lat); " );
	out.add ( name ).add ( " = vec(" ).add ( name ).add ( "flat * sin(" ).add ( name ).add ( "lon), sin(" ).add ( name ).add ( "lat), " ).add ( name ).add ( "flat * cos(" ).add ( name ).add ( "lon), 0);" );
}

void fx::sphere_coords_text ( base::writer& out, const char* name, const char* dir ) {
	out.add ( name ).add ( "lon = angle(vec(" ).add ( dir ).add ( ".x, " ).add ( dir ).add ( ".z, 0, 0)); " );
	out.add ( name ).add ( "lat = angle(vec(" ).add ( dir ).add ( ".y, sqrt(" ).add ( dir ).add ( ".x * " ).add ( dir ).add ( ".x + " ).add ( dir ).add ( ".z * " ).add ( dir ).add ( ".z), 0, 0)); " );
	out.add ( name ).add ( "x = (" ).add ( name ).add ( "lon / 6.2831853 + 0.5) * size.x; " );
	out.add ( name ).add ( "y = (0.5 - " ).add ( name ).add ( "lat / 3.14159265) * size.y;" );
}

void fx::sphere_fetch_text ( base::writer& out, const char* name, const char* x, const char* y, const char* source ) {
	out.add ( name ).add ( "sx = (" ).add ( x ).add ( ") - 0.5; " );
	out.add ( name ).add ( "sy = clamp((" ).add ( y ).add ( ") - 0.5, 0, size.y - 1); " );
	out.add ( name ).add ( "l = floor(" ).add ( name ).add ( "sx); " ).add ( name ).add ( "t = floor(" ).add ( name ).add ( "sy); " );
	out.add ( name ).add ( "u = " ).add ( name ).add ( "sx - " ).add ( name ).add ( "l; " ).add ( name ).add ( "v = " ).add ( name ).add ( "sy - " ).add ( name ).add ( "t; " );
	out.add ( name ).add ( "l = " ).add ( name ).add ( "l - size.x * floor(" ).add ( name ).add ( "l / size.x); " );
	out.add ( name ).add ( "r = " ).add ( name ).add ( "l + 1 - size.x * step(size.x - 1, " ).add ( name ).add ( "l); " );
	out.add ( name ).add ( "b = min(" ).add ( name ).add ( "t + 1, size.y - 1); " );
	out.add ( name ).add ( " = fetch_edge(" ).add ( source ).add ( ", " ).add ( name ).add ( "l - pos.x, " ).add ( name ).add ( "t - pos.y) * ((1 - " ).add ( name ).add ( "u) * (1 - " ).add ( name ).add ( "v)) + " );
	out.add ( "fetch_edge(" ).add ( source ).add ( ", " ).add ( name ).add ( "r - pos.x, " ).add ( name ).add ( "t - pos.y) * (" ).add ( name ).add ( "u * (1 - " ).add ( name ).add ( "v)) + " );
	out.add ( "fetch_edge(" ).add ( source ).add ( ", " ).add ( name ).add ( "l - pos.x, " ).add ( name ).add ( "b - pos.y) * ((1 - " ).add ( name ).add ( "u) * " ).add ( name ).add ( "v) + " );
	out.add ( "fetch_edge(" ).add ( source ).add ( ", " ).add ( name ).add ( "r - pos.x, " ).add ( name ).add ( "b - pos.y) * (" ).add ( name ).add ( "u * " ).add ( name ).add ( "v);" );
}

void fx::sphere_turn_prepare ( const float values [ param_room ] [ 4 ], int32_t first, bool inverse, float* extra ) {
	sphere_turn_pack ( values [ first ] [ 0 ], values [ first + 1 ] [ 0 ], values [ first + 2 ] [ 0 ], inverse, extra );
}

void fx::sphere_turn_pack ( float pan, float tilt, float roll, bool inverse, float* extra ) {
	float m [ 9 ];

	sphere_turn ( pan, tilt, roll, inverse, m );

	for ( int32_t r = 0; r < 3; r++ ) {
		extra [ r * 4 ] = m [ r * 3 ];
		extra [ r * 4 + 1 ] = m [ r * 3 + 1 ];
		extra [ r * 4 + 2 ] = m [ r * 3 + 2 ];
		extra [ r * 4 + 3 ] = 0.0f;
	}
}

void fx::rotate_sphere ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float m [ 9 ];
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );

	sphere_turn ( values [ 1 ] [ 0 ], values [ 0 ] [ 0 ], values [ 2 ] [ 0 ], true, m );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float d [ 3 ];
			float turned [ 3 ];
			float spot [ 2 ];

			sphere_direction ( static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, width, height, d );
			sphere_apply ( m, d, turned );
			sphere_coords ( turned, width, height, spot );
			sphere_sample ( source, spot [ 0 ], spot [ 1 ], picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::rotate_sphere_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	sphere_turn_pack ( values [ 1 ] [ 0 ], values [ 0 ] [ 0 ], values [ 2 ] [ 0 ], true, extra );
}

void fx::sphere_to_plane ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float m [ 9 ];
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	float half = base::clamp ( values [ 0 ] [ 0 ], 1.0f, 179.0f ) * base::pi / 360.0f;
	float focal = width * 0.5f * base::cosine ( half ) / base::sine ( half );

	sphere_turn ( values [ 1 ] [ 0 ], values [ 2 ] [ 0 ], values [ 3 ] [ 0 ], false, m );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float ray [ 3 ] = { static_cast < float > ( x ) + 0.5f - width * 0.5f, height * 0.5f - static_cast < float > ( y ) - 0.5f, focal };
			float size = base::root ( ray [ 0 ] * ray [ 0 ] + ray [ 1 ] * ray [ 1 ] + ray [ 2 ] * ray [ 2 ] );
			float d [ 3 ];
			float spot [ 2 ];

			for ( float& each : ray )
				each /= size;

			sphere_apply ( m, ray, d );
			sphere_coords ( d, width, height, spot );
			sphere_sample ( source, spot [ 0 ], spot [ 1 ], picture.rgba.data ( ) + ( y * picture.width + x ) * 4 );
		}
	}
}

void fx::sphere_to_plane_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float half = base::clamp ( values [ 0 ] [ 0 ], 1.0f, 179.0f ) * base::pi / 360.0f;

	sphere_turn_prepare ( values, 1, false, extra );
	extra [ 12 ] = static_cast < float > ( picture.width ) * 0.5f * base::cosine ( half ) / base::sine ( half );
}

void fx::plane_to_sphere ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float m [ 9 ];
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	float half = base::clamp ( values [ 0 ] [ 0 ], 1.0f, 179.0f ) * base::pi / 360.0f;
	float focal = width * 0.5f * base::cosine ( half ) / base::sine ( half );

	sphere_turn ( values [ 1 ] [ 0 ], values [ 2 ] [ 0 ], values [ 3 ] [ 0 ], true, m );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float d [ 3 ];
			float local [ 3 ];
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;

			sphere_direction ( static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, width, height, d );
			sphere_apply ( m, d, local );

			float depth = base::most ( local [ 2 ], 0.000001f );

			draw::canvas_sample ( source, width * 0.5f + local [ 0 ] / depth * focal, height * 0.5f - local [ 1 ] / depth * focal, out );

			for ( int32_t c = 0; c < 4; c++ )
				out [ c ] *= local [ 2 ] > 0.000001f ? 1.0f : 0.0f;
		}
	}
}

void fx::plane_to_sphere_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	float half = base::clamp ( values [ 0 ] [ 0 ], 1.0f, 179.0f ) * base::pi / 360.0f;

	sphere_turn_prepare ( values, 1, true, extra );
	extra [ 12 ] = static_cast < float > ( picture.width ) * 0.5f * base::cosine ( half ) / base::sine ( half );
}

bool fx::projection_ray ( int32_t kind, float fov, float sx, float sy, float* out ) {
	float r = base::root ( sx * sx + sy * sy );
	float half = base::clamp ( fov, 1.0f, 359.0f ) * base::pi / 360.0f;
	float nx = r > 0.000001f ? sx / r : 0.0f;
	float ny = r > 0.000001f ? sy / r : 0.0f;
	float theta = 0.0f;

	if ( kind == 0 ) {
		float focal = base::cosine ( base::least ( half, 1.5533430f ) ) / base::sine ( base::least ( half, 1.5533430f ) );
		float size = base::root ( sx * sx + sy * sy + focal * focal );

		out [ 0 ] = sx / size;
		out [ 1 ] = sy / size;
		out [ 2 ] = focal / size;

		return true;
	}

	if ( kind == 1 )
		theta = base::least ( r * half, 3.14159265f );
	else if ( kind == 2 )
		theta = 2.0f * base::angle_of ( r * base::sine ( half * 0.5f ) / base::cosine ( half * 0.5f ), 1.0f );
	else
		theta = 2.0f * base::angle_of ( base::least ( r, 1.0f ), base::root ( base::most ( 1.0f - r * r, 0.0f ) ) );

	out [ 0 ] = base::sine ( theta ) * nx;
	out [ 1 ] = base::sine ( theta ) * ny;
	out [ 2 ] = base::cosine ( theta );

	return kind != 3 || r <= 1.0f;
}

void fx::vr_projection ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	draw::canvas source;
	float m [ 9 ];
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	int32_t kind = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ), 0.0f, 3.0f ) );

	sphere_turn ( values [ 2 ] [ 0 ], values [ 3 ] [ 0 ], values [ 4 ] [ 0 ], false, m );
	copy_canvas ( picture, source );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float sx = ( static_cast < float > ( x ) + 0.5f - width * 0.5f ) / ( height * 0.5f );
			float sy = ( height * 0.5f - static_cast < float > ( y ) - 0.5f ) / ( height * 0.5f );
			float ray [ 3 ];
			float d [ 3 ];
			float spot [ 2 ];
			float* out = picture.rgba.data ( ) + ( y * picture.width + x ) * 4;
			bool seen = projection_ray ( kind, values [ 1 ] [ 0 ], sx, sy, ray );

			sphere_apply ( m, ray, d );
			sphere_coords ( d, width, height, spot );
			sphere_sample ( source, spot [ 0 ], spot [ 1 ], out );

			for ( int32_t c = 0; c < 4; c++ )
				out [ c ] *= seen ? 1.0f : 0.0f;
		}
	}
}

void fx::vr_projection_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	sphere_turn_prepare ( values, 2, false, extra );
}

void fx::cube_direction ( int32_t layout, float x, float y, float width, float height, float* out ) {
	float across = x * ( layout == 1 ? 3.0f : 4.0f ) / width;
	float down = y * ( layout == 1 ? 2.0f : 3.0f ) / height;
	float col = base::floor ( across + 0.001f );
	float row = base::floor ( down + 0.001f );
	float u = ( across - col ) * 2.0f - 1.0f;
	float v = ( down - row ) * 2.0f - 1.0f;
	int32_t face = -1;

	if ( layout == 1 ) {
		face = static_cast < int32_t > ( row * 3.0f + col );
	} else {
		int32_t cell = static_cast < int32_t > ( row * 4.0f + col );

		face = cell == 1 ? 2 : cell == 4 ? 1 : cell == 5 ? 4 : cell == 6 ? 0 : cell == 7 ? 5 : cell == 9 ? 3 : -1;
	}

	const float faces [ 6 ] [ 3 ] = { { 1.0f, -v, -u }, { -1.0f, -v, u }, { u, 1.0f, v }, { u, -1.0f, -v }, { u, -v, 1.0f }, { -u, -v, -1.0f } };

	if ( face < 0 || face > 5 ) {
		out [ 0 ] = out [ 1 ] = out [ 2 ] = 0.0f;

		return;
	}

	float size = base::root ( faces [ face ] [ 0 ] * faces [ face ] [ 0 ] + faces [ face ] [ 1 ] * faces [ face ] [ 1 ] + faces [ face ] [ 2 ] * faces [ face ] [ 2 ] );

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = faces [ face ] [ k ] / size;
}

void fx::cube_coords ( int32_t layout, const float* d, float width, float height, float* out ) {
	float ax = base::absolute ( d [ 0 ] );
	float ay = base::absolute ( d [ 1 ] );
	float az = base::absolute ( d [ 2 ] );
	int32_t face = 0;
	float u = 0.0f;
	float v = 0.0f;

	if ( ax >= ay && ax >= az ) {
		float size = base::most ( ax, 0.000001f );

		face = d [ 0 ] > 0.0f ? 0 : 1;
		u = d [ 0 ] > 0.0f ? -d [ 2 ] / size : d [ 2 ] / size;
		v = -d [ 1 ] / size;
	} else if ( ay >= az ) {
		float size = base::most ( ay, 0.000001f );

		face = d [ 1 ] > 0.0f ? 2 : 3;
		u = d [ 0 ] / size;
		v = d [ 1 ] > 0.0f ? d [ 2 ] / size : -d [ 2 ] / size;
	} else {
		float size = base::most ( az, 0.000001f );

		face = d [ 2 ] > 0.0f ? 4 : 5;
		u = d [ 2 ] > 0.0f ? d [ 0 ] / size : -d [ 0 ] / size;
		v = -d [ 1 ] / size;
	}

	const float spots [ 6 ] [ 2 ] = { { 2.0f, 1.0f }, { 0.0f, 1.0f }, { 1.0f, 0.0f }, { 1.0f, 2.0f }, { 1.0f, 1.0f }, { 3.0f, 1.0f } };
	float fw = layout == 1 ? width / 3.0f : width / 4.0f;
	float fh = layout == 1 ? height / 2.0f : height / 3.0f;
	float col = layout == 1 ? static_cast < float > ( face % 3 ) : spots [ face ] [ 0 ];
	float row = layout == 1 ? static_cast < float > ( face / 3 ) : spots [ face ] [ 1 ];

	out [ 0 ] = ( col + ( u + 1.0f ) * 0.5f ) * fw;
	out [ 1 ] = ( row + ( v + 1.0f ) * 0.5f ) * fh;
}

void fx::converter_map ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], base::list < float >& map ) {
	float width = static_cast < float > ( picture.width );
	float height = static_cast < float > ( picture.height );
	int32_t from = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 0 ] [ 0 ] + 0.5f ), 0.0f, 2.0f ) );
	int32_t to = static_cast < int32_t > ( base::clamp ( base::floor ( values [ 1 ] [ 0 ] + 0.5f ), 0.0f, 2.0f ) );

	map.resize ( picture.width * picture.height * 4 );

	for ( int32_t y = 0; y < picture.height; y++ ) {
		for ( int32_t x = 0; x < picture.width; x++ ) {
			float px = static_cast < float > ( x ) + 0.5f;
			float py = static_cast < float > ( y ) + 0.5f;
			float d [ 3 ];
			float* spot = map.data ( ) + ( y * picture.width + x ) * 4;

			if ( to == 0 )
				sphere_direction ( px, py, width, height, d );
			else
				cube_direction ( to, px, py, width, height, d );

			if ( from == 0 )
				sphere_coords ( d, width, height, spot );
			else
				cube_coords ( from, d, width, height, spot );

			spot [ 2 ] = from == 0 ? 0.0f : 1.0f;
			spot [ 3 ] = d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] > 0.5f ? 1.0f : 0.0f;
		}
	}
}

void fx::vr_converter ( draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when ) {
	base::list < float > map;
	draw::canvas source;

	converter_map ( picture, values, map );
	copy_canvas ( picture, source );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {
		const float* spot = map.data ( ) + i * 4;
		float* out = picture.rgba.data ( ) + i * 4;

		if ( spot [ 2 ] < 0.5f )
			sphere_sample ( source, spot [ 0 ], spot [ 1 ], out );
		else
			draw::canvas_sample ( source, spot [ 0 ], spot [ 1 ], out );

		for ( int32_t c = 0; c < 4; c++ )
			out [ c ] *= spot [ 3 ];
	}
}

void fx::vr_converter_prepare ( const draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when, float* extra, base::list < float >& table ) {
	converter_map ( picture, values, table );
}

void fx::spheres_add ( ) {
	base::writer& turn = sphere_text ( );

	sphere_dir_text ( turn, "d" );
	turn.add ( "e = vec(dot3(p8, d), dot3(p9, d), dot3(p10, d), 0);" );
	sphere_coords_text ( turn, "c", "e" );
	sphere_fetch_text ( turn, "s", "cx", "cy", "in1" );
	turn.add ( "out = s;" );

	kind& rotate = catalog_add ( "rotate_sphere", "VR rotate sphere", "Immersive Video", "Turns a 360 degree equirectangular picture by tilt, pan and roll, wrapping cleanly across the seam and the poles.", rotate_sphere );

	with_number ( rotate, "tilt", 0.0f, -3600.0f, 3600.0f, "Rotation around the side axis, in degrees" );
	with_number ( rotate, "pan", 30.0f, -3600.0f, 3600.0f, "Rotation around the up axis, in degrees" );
	with_number ( rotate, "roll", 0.0f, -3600.0f, 3600.0f, "Rotation around the view axis, in degrees" );
	with_shade ( rotate, turn.get ( ) );
	prepare_named ( "rotate_sphere", rotate_sphere_prepare );

	base::writer& flat = sphere_text ( );

	flat.add ( "r = vec(pos.x + 0.5 - size.x * 0.5, size.y * 0.5 - pos.y - 0.5, p11.x, 0); r = r * rsqrt(dot3(r, r));" );
	flat.add ( "e = vec(dot3(p8, r), dot3(p9, r), dot3(p10, r), 0);" );
	sphere_coords_text ( flat, "c", "e" );
	sphere_fetch_text ( flat, "s", "cx", "cy", "in1" );
	flat.add ( "out = s;" );

	kind& view = catalog_add ( "sphere_to_plane", "VR sphere to plane", "Immersive Video", "Pulls an ordinary flat view out of a 360 degree picture, aimed by pan, tilt and roll with a field of view.", sphere_to_plane );

	with_number ( view, "field_of_view", 90.0f, 1.0f, 179.0f, "Width of the view, in degrees" );
	with_number ( view, "pan", 0.0f, -3600.0f, 3600.0f, "Where the view looks around, in degrees" );
	with_number ( view, "tilt", 0.0f, -3600.0f, 3600.0f, "Where the view looks up or down, in degrees" );
	with_number ( view, "roll", 0.0f, -3600.0f, 3600.0f, "Turn of the view, in degrees" );
	with_shade ( view, flat.get ( ) );
	prepare_named ( "sphere_to_plane", sphere_to_plane_prepare );

	base::writer& place = sphere_text ( );

	sphere_dir_text ( place, "d" );
	place.add ( "e = vec(dot3(p8, d), dot3(p9, d), dot3(p10, d), 0); depth = max(e.z, 0.000001);" );
	place.add ( "out = sample1(vec(size.x * 0.5 + e.x / depth * p11.x, size.y * 0.5 - e.y / depth * p11.x, 0, 0)) * (1 - step(e.z, 0.000001));" );

	kind& plane = catalog_add ( "plane_to_sphere", "VR plane to sphere", "Immersive Video", "Places the flat layer onto a 360 degree picture at a pan, tilt and roll with a field of view, so it sits right in a headset.", plane_to_sphere );

	with_number ( plane, "field_of_view", 60.0f, 1.0f, 179.0f, "How wide the layer appears, in degrees" );
	with_number ( plane, "pan", 0.0f, -3600.0f, 3600.0f, "Where around the viewer the layer sits, in degrees" );
	with_number ( plane, "tilt", 0.0f, -3600.0f, 3600.0f, "How high or low the layer sits, in degrees" );
	with_number ( plane, "roll", 0.0f, -3600.0f, 3600.0f, "Turn of the layer, in degrees" );
	with_shade ( plane, place.get ( ) );
	prepare_named ( "plane_to_sphere", plane_to_sphere_prepare );

	base::writer& lens = sphere_text ( );

	lens.add ( "sx = (pos.x + 0.5 - size.x * 0.5) / (size.y * 0.5); sy = (size.y * 0.5 - pos.y - 0.5) / (size.y * 0.5);" );
	lens.add ( "r = sqrt(sx * sx + sy * sy); half = clamp(p1.x, 1, 359) * 3.14159265 / 360; kind = clamp(floor(p0.x + 0.5), 0, 3);" );
	lens.add ( "nx = sx / max(r, 0.000001) * step(0.000001, r); ny = sy / max(r, 0.000001) * step(0.000001, r);" );
	lens.add ( "hc = min(half, 1.5533430); focal = cos(hc) / sin(hc); rs = sqrt(sx * sx + sy * sy + focal * focal);" );
	lens.add ( "t1 = min(r * half, 3.14159265);" );
	lens.add ( "t2 = 2 * angle(vec(r * sin(half * 0.5) / cos(half * 0.5), 1, 0, 0));" );
	lens.add ( "rr = min(r, 1); t3 = 2 * angle(vec(rr, sqrt(max(1 - r * r, 0)), 0, 0));" );
	lens.add ( "theta = mix(mix(t1, t2, step(1.5, kind)), t3, step(2.5, kind));" );
	lens.add ( "bent = vec(sin(theta) * nx, sin(theta) * ny, cos(theta), 0);" );
	lens.add ( "ray = mix(bent, vec(sx / rs, sy / rs, focal / rs, 0), 1 - step(0.5, kind));" );
	lens.add ( "seen = 1 - step(2.5, kind) * (1 - step(r, 1));" );
	lens.add ( "e = vec(dot3(p8, ray), dot3(p9, ray), dot3(p10, ray), 0);" );
	sphere_coords_text ( lens, "c", "e" );
	sphere_fetch_text ( lens, "s", "cx", "cy", "in1" );
	lens.add ( "out = s * seen;" );

	kind& projection = catalog_add ( "vr_projection", "VR projection", "Immersive Video", "Shows a 360 degree picture through a rectilinear, fisheye, little planet or mirror ball lens, aimed anywhere.", vr_projection );

	with_number ( projection, "projection", 2.0f, 0.0f, 3.0f, "0 rectilinear, 1 fisheye, 2 little planet, 3 mirror ball" );
	with_number ( projection, "field_of_view", 220.0f, 1.0f, 359.0f, "How much of the sphere the lens takes in, in degrees" );
	with_number ( projection, "pan", 0.0f, -3600.0f, 3600.0f, "Where the lens looks around, in degrees" );
	with_number ( projection, "tilt", -90.0f, -3600.0f, 3600.0f, "Where the lens looks up or down, in degrees; -90 looks straight down" );
	with_number ( projection, "roll", 0.0f, -3600.0f, 3600.0f, "Turn of the lens, in degrees" );
	with_shade ( projection, lens.get ( ) );
	prepare_named ( "vr_projection", vr_projection_prepare );

	base::writer& convert = sphere_text ( );

	convert.add ( "h = item(pos.y * size.x + pos.x);" );
	sphere_fetch_text ( convert, "s", "h.x", "h.y", "in1" );
	convert.add ( "cube = sample(vec(h.x, h.y, 0, 0));" );
	convert.add ( "out = mix(s, cube, h.z) * h.w;" );

	kind& converter = catalog_add ( "vr_converter", "VR converter", "Immersive Video", "Converts a 360 degree picture between equirectangular, a 3 by 2 cube map and a 4 by 3 cube map cross.", vr_converter );

	with_number ( converter, "input", 0.0f, 0.0f, 2.0f, "Layout of the layer: 0 equirectangular, 1 cube map 3 by 2, 2 cube map 4 by 3 cross" );
	with_number ( converter, "output", 1.0f, 0.0f, 2.0f, "Layout to make, numbered as for input" );
	with_shade ( converter, convert.get ( ) );
	prepare_named ( "vr_converter", vr_converter_prepare );
}