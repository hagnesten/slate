#include "draw/type/type.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

draw::type_state draw::type_shared;

bool draw::type_load ( ) {
	if ( type_shared.loaded )
		return true;

#if defined ( _WIN32 )
	const char* regular [ 3 ] = { "C:\\Windows\\Fonts\\segoeui.ttf", "C:\\Windows\\Fonts\\arial.ttf", "C:\\Windows\\Fonts\\tahoma.ttf" };
	const char* strong [ 3 ] = { "C:\\Windows\\Fonts\\seguisb.ttf", "C:\\Windows\\Fonts\\segoeuib.ttf", "C:\\Windows\\Fonts\\arialbd.ttf" };
	const char* fixed [ 3 ] = { "C:\\Windows\\Fonts\\consola.ttf", "C:\\Windows\\Fonts\\lucon.ttf", "C:\\Windows\\Fonts\\cour.ttf" };
#elif defined ( __APPLE__ )
	const char* regular [ 3 ] = { "/System/Library/Fonts/Supplemental/Arial.ttf", "/Library/Fonts/Arial.ttf", "/System/Library/Fonts/Geneva.ttf" };
	const char* strong [ 3 ] = { "/System/Library/Fonts/Supplemental/Arial Bold.ttf", "/Library/Fonts/Arial Bold.ttf", "/System/Library/Fonts/Geneva.ttf" };
	const char* fixed [ 3 ] = { "/System/Library/Fonts/Monaco.ttf", "/System/Library/Fonts/Supplemental/Courier New.ttf", "/Library/Fonts/Courier New.ttf" };
#else
	const char* regular [ 3 ] = { "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf" };
	const char* strong [ 3 ] = { "/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf" };
	const char* fixed [ 3 ] = { "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", "/usr/share/fonts/truetype/noto/NotoSansMono-Regular.ttf", "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf" };
#endif

	for ( int32_t i = 0; i < 3 && !type_shared.faces [ 0 ].ready; i++ )
		if ( host::read_file ( regular [ i ], type_shared.faces [ 0 ].file ) )
			media::font_read ( type_shared.faces [ 0 ] );

	for ( int32_t i = 0; i < 3 && !type_shared.faces [ 1 ].ready; i++ )
		if ( host::read_file ( strong [ i ], type_shared.faces [ 1 ].file ) )
			media::font_read ( type_shared.faces [ 1 ] );

	for ( int32_t i = 0; i < 3 && !type_shared.faces [ 2 ].ready; i++ )
		if ( host::read_file ( fixed [ i ], type_shared.faces [ 2 ].file ) )
			media::font_read ( type_shared.faces [ 2 ] );

	type_shared.loaded = type_shared.faces [ 0 ].ready;

	return type_shared.loaded;
}

int32_t draw::type_face_of ( type_role role ) {
	if ( role == type_role::CODE )
		return type_shared.faces [ 2 ].ready ? 2 : 0;

	return ( role == type_role::STRONG || role == type_role::CAPTION ) && type_shared.faces [ 1 ].ready ? 1 : 0;
}

float draw::type_size_of ( type_role role ) {
	return role == type_role::CAPTION || role == type_role::SMALL ? 11.0f : role == type_role::STRONG ? 13.0f : 12.0f;
}

uint32_t draw::type_code_of ( type_role role, uint32_t code ) {
	return role == type_role::CAPTION && code >= 'a' && code <= 'z' ? code - 32 : code;
}

float draw::type_measure ( const char* text, type_role role, float scale ) {
	if ( !type_load ( ) || !text )
		return 0.0f;

	const media::font_face& face = type_shared.faces [ type_face_of ( role ) ];
	float size = type_size_of ( role ) * scale;
	float unit = size / static_cast < float > ( face.units );
	float tracking = role == type_role::CAPTION ? size * 0.06f : 0.0f;
	float width = 0.0f;

	while ( *text ) {
		uint32_t code = 0;

		text += base::next_code ( text, code );
		width += media::font_advance ( face, media::font_glyph ( face, type_code_of ( role, code ) ) ) * unit + tracking;
	}

	return width;
}

void draw::type_stamp ( surface& target, int32_t face_index, int32_t glyph, float size, float pen, float baseline, color tint ) {
	float whole = base::floor ( pen );
	media::glyph_key key;

	key.face = face_index;
	key.glyph = glyph;
	key.size = static_cast < int32_t > ( size * 4.0f + 0.5f );
	key.phase = static_cast < int32_t > ( ( pen - whole ) * static_cast < float > ( media::glyph_phases ) );

	const media::glyph_image& image = media::glyph_get ( type_shared.cache, type_shared.faces [ face_index ], key );
	int32_t left = static_cast < int32_t > ( whole ) + image.left;
	int32_t top = static_cast < int32_t > ( baseline ) + image.top;

	for ( int32_t gy = 0; gy < image.height; gy++ )
		for ( int32_t gx = 0; gx < image.width; gx++ ) {
			uint8_t cover = image.cover [ gy * image.width + gx ];

			if ( cover )
				blend ( target, left + gx, top + gy, tint, static_cast < float > ( cover ) / 255.0f );
		}
}

float draw::type_draw ( surface& target, const char* text, type_role role, float x, float middle_y, color tint, float scale, float max_width ) {
	if ( !type_load ( ) || !text )
		return 0.0f;

	int32_t face_index = type_face_of ( role );
	const media::font_face& face = type_shared.faces [ face_index ];
	float size = type_size_of ( role ) * scale;
	float unit = size / static_cast < float > ( face.units );
	float tracking = role == type_role::CAPTION ? size * 0.06f : 0.0f;
	float baseline = base::round ( middle_y + static_cast < float > ( face.cap_height ) * unit * 0.5f );
	float pen = base::round ( x );
	float start = pen;
	bool trimmed = max_width > 0.0f && type_measure ( text, role, scale ) > max_width;
	int32_t dot = media::font_glyph ( face, '.' );
	float dot_advance = media::font_advance ( face, dot ) * unit + tracking;
	float limit = trimmed ? start + max_width - dot_advance * 3.0f : 1.0e30f;

	while ( *text ) {
		uint32_t code = 0;

		text += base::next_code ( text, code );

		int32_t glyph = media::font_glyph ( face, type_code_of ( role, code ) );
		float advance = media::font_advance ( face, glyph ) * unit + tracking;

		if ( pen + advance > limit )
			break;

		type_stamp ( target, face_index, glyph, size, pen, baseline, tint );
		pen += advance;
	}

	for ( int32_t d = 0; trimmed && d < 3; d++ ) {
		type_stamp ( target, face_index, dot, size, pen, baseline, tint );
		pen += dot_advance;
	}

	return pen - start;
}