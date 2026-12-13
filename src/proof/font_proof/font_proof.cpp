#include "proof/font_proof/font_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "media/fonts/truetype/truetype.h"
#include "media/fonts/kerning/kerning.h"
#include "media/fonts/compact/compact.h"
#include "media/fonts/names/names.h"
#include "media/fonts/library/library.h"
#include "comp/letters/letters.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "draw/type/type.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void proof::font_put16 ( base::list < uint8_t >& out, uint32_t value ) {
	out.push ( static_cast < uint8_t > ( value >> 8 ) );
	out.push ( static_cast < uint8_t > ( value ) );
}

void proof::font_put32 ( base::list < uint8_t >& out, uint32_t value ) {
	font_put16 ( out, value >> 16 );
	font_put16 ( out, value & 0xFFFF );
}

void proof::font_put_bytes ( base::list < uint8_t >& out, const uint8_t* bytes, int32_t count ) {
	for ( int32_t i = 0; i < count; i++ )
		out.push ( bytes [ i ] );
}

void proof::font_put_name ( base::list < uint8_t >& out, const char* text ) {
	for ( int32_t i = 0; text [ i ]; i++ )
		font_put16 ( out, static_cast < uint8_t > ( text [ i ] ) );
}

void proof::font_proof_compact ( base::list < uint8_t >& out ) {
	const uint8_t header [ 4 ] = { 1, 0, 4, 1 };
	const uint8_t names [ 10 ] = { 0, 1, 1, 1, 6, 'P', 'r', 'o', 'o', 'f' };
	const uint8_t top [ 22 ] = { 0, 1, 1, 1, 18, 29, 0, 0, 0, 40, 17, 29, 0, 0, 0, 6, 29, 0, 0, 0, 65, 18 };
	const uint8_t empty [ 4 ] = { 0, 0, 0, 0 };
	const uint8_t glyphs [ 25 ] = { 0, 2, 1, 1, 2, 20, 14, 239, 239, 21, 32, 10, 252, 36, 139, 5, 139, 39, 139, 251, 92, 139, 39, 8, 14 };
	const uint8_t secret [ 6 ] = { 29, 0, 0, 0, 6, 19 };
	const uint8_t subrs [ 14 ] = { 0, 1, 1, 1, 10, 248, 36, 139, 5, 139, 248, 36, 5, 11 };

	font_put_bytes ( out, header, 4 );
	font_put_bytes ( out, names, 10 );
	font_put_bytes ( out, top, 22 );
	font_put_bytes ( out, empty, 4 );
	font_put_bytes ( out, glyphs, 25 );
	font_put_bytes ( out, secret, 6 );
	font_put_bytes ( out, subrs, 14 );
}

void proof::font_proof_file ( base::list < uint8_t >& out, uint32_t shift ) {
	const char* const tags [ 8 ] = { "CFF ", "cmap", "head", "hhea", "hmtx", "kern", "maxp", "name" };
	base::list < uint8_t > tables [ 8 ];

	font_proof_compact ( tables [ 0 ] );

	font_put16 ( tables [ 1 ], 0 );
	font_put16 ( tables [ 1 ], 1 );
	font_put16 ( tables [ 1 ], 3 );
	font_put16 ( tables [ 1 ], 1 );
	font_put32 ( tables [ 1 ], 12 );
	font_put16 ( tables [ 1 ], 4 );
	font_put16 ( tables [ 1 ], 32 );
	font_put16 ( tables [ 1 ], 0 );
	font_put16 ( tables [ 1 ], 4 );
	font_put16 ( tables [ 1 ], 4 );
	font_put16 ( tables [ 1 ], 1 );
	font_put16 ( tables [ 1 ], 0 );
	font_put16 ( tables [ 1 ], 65 );
	font_put16 ( tables [ 1 ], 0xFFFF );
	font_put16 ( tables [ 1 ], 0 );
	font_put16 ( tables [ 1 ], 65 );
	font_put16 ( tables [ 1 ], 0xFFFF );
	font_put16 ( tables [ 1 ], 0xFFC0 );
	font_put16 ( tables [ 1 ], 1 );
	font_put16 ( tables [ 1 ], 0 );
	font_put16 ( tables [ 1 ], 0 );

	tables [ 2 ].resize ( 54 );

	for ( uint8_t& each : tables [ 2 ] )
		each = 0;

	tables [ 2 ] [ 18 ] = 1000 >> 8;
	tables [ 2 ] [ 19 ] = 1000 & 255;

	tables [ 3 ].resize ( 36 );

	for ( uint8_t& each : tables [ 3 ] )
		each = 0;

	tables [ 3 ] [ 4 ] = 800 >> 8;
	tables [ 3 ] [ 5 ] = 800 & 255;
	tables [ 3 ] [ 6 ] = 0xFF;
	tables [ 3 ] [ 7 ] = 0x38;
	tables [ 3 ] [ 35 ] = 2;

	font_put16 ( tables [ 4 ], 500 );
	font_put16 ( tables [ 4 ], 0 );
	font_put16 ( tables [ 4 ], 600 );
	font_put16 ( tables [ 4 ], 100 );

	font_put16 ( tables [ 5 ], 0 );
	font_put16 ( tables [ 5 ], 1 );
	font_put16 ( tables [ 5 ], 0 );
	font_put16 ( tables [ 5 ], 20 );
	font_put16 ( tables [ 5 ], 1 );
	font_put16 ( tables [ 5 ], 1 );
	font_put16 ( tables [ 5 ], 6 );
	font_put16 ( tables [ 5 ], 0 );
	font_put16 ( tables [ 5 ], 0 );
	font_put16 ( tables [ 5 ], 1 );
	font_put16 ( tables [ 5 ], 1 );
	font_put16 ( tables [ 5 ], 0xFFCE );

	font_put32 ( tables [ 6 ], 0x00005000u );
	font_put16 ( tables [ 6 ], 2 );

	font_put16 ( tables [ 7 ], 0 );
	font_put16 ( tables [ 7 ], 2 );
	font_put16 ( tables [ 7 ], 30 );

	const uint32_t records [ 2 ] [ 3 ] = { { 1, 20, 0 }, { 2, 14, 20 } };

	for ( const uint32_t* each : records ) {
		font_put16 ( tables [ 7 ], 3 );
		font_put16 ( tables [ 7 ], 1 );
		font_put16 ( tables [ 7 ], 0x409 );
		font_put16 ( tables [ 7 ], each [ 0 ] );
		font_put16 ( tables [ 7 ], each [ 1 ] );
		font_put16 ( tables [ 7 ], each [ 2 ] );
	}

	font_put_name ( tables [ 7 ], "Proof Sans" );
	font_put_name ( tables [ 7 ], "Regular" );

	uint32_t at = shift + 12 + 8 * 16;

	font_put32 ( out, 0x4F54544Fu );
	font_put16 ( out, 8 );
	font_put16 ( out, 128 );
	font_put16 ( out, 3 );
	font_put16 ( out, 0 );

	for ( int32_t i = 0; i < 8; i++ ) {
		for ( int32_t k = 0; k < 4; k++ )
			out.push ( static_cast < uint8_t > ( tags [ i ] [ k ] ) );

		font_put32 ( out, 0 );
		font_put32 ( out, at );
		font_put32 ( out, static_cast < uint32_t > ( tables [ i ].count ( ) ) );
		at += static_cast < uint32_t > ( ( tables [ i ].count ( ) + 3 ) & ~3 );
	}

	for ( int32_t i = 0; i < 8; i++ ) {
		font_put_bytes ( out, tables [ i ].data ( ), tables [ i ].count ( ) );

		while ( out.count ( ) & 3 )
			out.push ( 0 );
	}
}

void proof::font_proof_collection ( base::list < uint8_t >& out ) {
	font_put32 ( out, 0x74746366u );
	font_put32 ( out, 0x00010000u );
	font_put32 ( out, 2 );
	font_put32 ( out, 20 );
	font_put32 ( out, 20 );
	font_proof_file ( out, 20 );
}

bool proof::fonts_read_outlines_kerning_and_names ( ) {
	media::font_face face;
	media::font_face both;
	base::list < media::font_point > points;
	base::writer family;
	base::writer style;
	base::writer path;
	base::writer script;
	base::writer out;

	font_proof_file ( face.file, 0 );
	font_proof_collection ( both.file );

	bool read = media::font_read ( face ) && face.compact && media::font_glyph ( face, 'A' ) == 1 && media::font_advance ( face, 1 ) == 600.0f;
	float low_x = 1e9f;
	float high_x = -1e9f;
	float low_y = 1e9f;
	float high_y = -1e9f;
	int32_t rings = 0;
	int32_t bends = 0;

	if ( !read || !media::font_outline ( face, 1, points ) )
		return false;

	for ( const media::font_point& each : points ) {
		low_x = base::least ( low_x, each.x );
		high_x = base::most ( high_x, each.x );
		low_y = base::least ( low_y, each.y );
		high_y = base::most ( high_y, each.y );
		rings += each.last ? 1 : 0;
		bends += each.on ? 0 : 1;
	}

	bool shaped = low_x == 100.0f && high_x == 500.0f && low_y == 100.0f && high_y == 500.0f && rings == 1 && bends == media::compact_pieces;
	bool kerned = media::font_kern ( face, 1, 1 ) == -50.0f && media::font_kern ( face, 0, 1 ) == 0.0f;
	uint32_t name_at = media::font_table ( face, "name" );
	bool named = media::names_family ( face.file.data ( ) + name_at, media::font_table_size ( face, "name" ), family, style ) && base::equal ( family.get ( ), "Proof Sans" ) && base::equal ( style.get ( ), "Regular" );

	points.clear ( );

	bool collected = media::font_read ( both, 1 ) && both.faces == 2 && media::font_outline ( both, 1, points ) && points.count ( ) == 4 + media::compact_pieces * 2 && !media::font_read ( both, 2 );
	bool system_kerned = draw::type_load ( );
	const media::font_face& system = draw::type_shared.faces [ 0 ];

	system_kerned = system_kerned && media::font_kern ( system, media::font_glyph ( system, 'A' ), media::font_glyph ( system, 'V' ) ) < 0.0f;

	temp_path ( "slate_proof_font.otf", path );

	if ( !host::write_file ( path.get ( ), face.file.data ( ), face.file.count ( ) ) )
		return false;

	comp::project_reset ( );
	script.add ( "font_add path=\"" ).add ( path.get ( ) ).add ( "\"\ncomp_create name=Type width=300 height=200\nlayer_add_text text=AA name=Word size=100 color=#ffffff\ntext_font family=\"Proof Sans\"" );

	int32_t failed = actions::script_run ( script.get ( ), out );
	comp::composition* type = comp::project_find ( "Type" );
	comp::layer* word = type ? comp::composition_find ( *type, "Word" ) : nullptr;
	comp::letters_style chosen;

	if ( failed != 0 || !word )
		return false;

	chosen.size = 100.0f;
	chosen.font = "Proof Sans";

	float wide = comp::letters_width ( "AA", chosen );
	draw::canvas frame;
	int32_t lit = 0;

	comp::compose_frame ( *type, 0.0, frame );

	for ( int32_t y = 0; y < frame.height; y++ )
		for ( int32_t x = 0; x < frame.width; x++ )
			lit += ( ( draw::canvas_pixel ( frame, x, y ) >> 16 ) & 255 ) > 128 ? 1 : 0;

	base::json saved;
	comp::layer again;

	comp::layer_write ( *word, saved );

	bool drawn = base::absolute ( wide - 115.0f ) < 0.01f && lit > 2600 && lit < 3600;
	bool kept = comp::layer_read ( saved, again ) && again.font.is ( "Proof Sans" ) && again.font_style.empty ( );
	int32_t refused = actions::script_run ( "text_font family=\"No Such Family\"\ntext_font family=\"Proof Sans\" style=Black\nfont_add path=/no/such/font.otf\nlayer_add_solid name=Plain\ntext_font layer=Plain family=\"Proof Sans\"", out );

	for ( int32_t i = media::library_now.entries.count ( ) - 1; i >= 0; i-- )
		if ( media::library_now.entries [ i ].path.is ( path.get ( ) ) )
			media::library_now.entries.remove_at ( i );

	for ( media::font_slot& slot : media::library_now.slots )
		if ( slot.path.is ( path.get ( ) ) )
			slot = media::font_slot { };

	host::remove_file ( path.get ( ) );
	comp::project_reset ( );

	return read && shaped && kerned && named && collected && system_kerned && drawn && kept && refused == 4;
}