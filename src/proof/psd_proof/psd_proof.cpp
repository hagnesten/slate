#include "proof/psd_proof/psd_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "media/images/psd/psd.h"
#include "media/images/psd_layers/psd_layers.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void proof::psd_layer_bytes ( base::list < uint8_t >& out, int32_t top, int32_t left, int32_t width, int32_t height, const char* blend, int32_t opacity, bool hidden, const char* name, bool packed, const uint8_t* rgba, base::list < uint8_t >& channels ) {
	const int16_t ids [ 4 ] = { -1, 0, 1, 2 };
	const int32_t picks [ 4 ] = { 3, 0, 1, 2 };
	int32_t size = base::length ( name );
	int32_t padded = ( size + 1 + 3 ) / 4 * 4;
	int32_t letters = 0;
	base::list < uint32_t > codes;

	for ( int32_t at = 0; name [ at ]; ) {
		uint32_t code = 0;

		at += base::next_code ( name + at, code );
		codes.push ( code );
		letters++;
	}

	int32_t channel_bytes = packed ? 2 + height * 2 + height * ( width + 1 ) : 2 + width * height;

	media::psd_put ( out, static_cast < uint32_t > ( top ), 4 );
	media::psd_put ( out, static_cast < uint32_t > ( left ), 4 );
	media::psd_put ( out, static_cast < uint32_t > ( top + height ), 4 );
	media::psd_put ( out, static_cast < uint32_t > ( left + width ), 4 );
	media::psd_put ( out, 4, 2 );

	for ( int32_t c = 0; c < 4; c++ ) {
		media::psd_put ( out, static_cast < uint32_t > ( static_cast < uint16_t > ( ids [ c ] ) ), 2 );
		media::psd_put ( out, static_cast < uint32_t > ( channel_bytes ), 4 );
	}

	media::psd_put ( out, 0x3842494Du, 4 );

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( blend [ i ] ) );

	out.push ( static_cast < uint8_t > ( opacity ) );
	out.push ( 0 );
	out.push ( hidden ? 2 : 0 );
	out.push ( 0 );
	media::psd_put ( out, static_cast < uint32_t > ( 8 + padded + 12 + 4 + letters * 2 ), 4 );
	media::psd_put ( out, 0, 4 );
	media::psd_put ( out, 0, 4 );
	out.push ( static_cast < uint8_t > ( size ) );

	for ( int32_t i = 0; i < size; i++ )
		out.push ( static_cast < uint8_t > ( name [ i ] ) );

	for ( int32_t i = size + 1; i < padded; i++ )
		out.push ( 0 );

	media::psd_put ( out, 0x3842494Du, 4 );
	media::psd_put ( out, 0x6C756E69u, 4 );
	media::psd_put ( out, static_cast < uint32_t > ( 4 + letters * 2 ), 4 );
	media::psd_put ( out, static_cast < uint32_t > ( letters ), 4 );

	for ( uint32_t code : codes )
		media::psd_put ( out, code, 2 );

	for ( int32_t c = 0; c < 4; c++ ) {
		media::psd_put ( channels, packed ? 1 : 0, 2 );

		if ( packed )
			for ( int32_t y = 0; y < height; y++ )
				media::psd_put ( channels, static_cast < uint32_t > ( width + 1 ), 2 );

		for ( int32_t y = 0; y < height; y++ ) {
			if ( packed )
				channels.push ( static_cast < uint8_t > ( width - 1 ) );

			for ( int32_t x = 0; x < width; x++ )
				channels.push ( rgba [ ( y * width + x ) * 4 + picks [ c ] ] );
		}
	}
}

void proof::psd_layered_file ( base::list < uint8_t >& out ) {
	base::list < uint8_t > records;
	base::list < uint8_t > channels;
	base::list < uint8_t > back;
	base::list < uint8_t > ring;
	base::list < uint8_t > ghost;

	back.resize ( 40 * 30 * 4 );
	ring.resize ( 10 * 10 * 4 );
	ghost.resize ( 10 * 10 * 4 );

	for ( int32_t i = 0; i < 40 * 30; i++ ) {
		back [ i * 4 ] = 255;
		back [ i * 4 + 3 ] = 255;
	}

	for ( int32_t i = 0; i < 10 * 10; i++ ) {
		ring [ i * 4 + 1 ] = 255;
		ring [ i * 4 + 3 ] = 255;
		ghost [ i * 4 ] = 255;
		ghost [ i * 4 + 1 ] = 255;
		ghost [ i * 4 + 2 ] = 255;
		ghost [ i * 4 + 3 ] = 255;
	}

	psd_layer_bytes ( records, 0, 0, 40, 30, "norm", 255, false, "Back", false, back.data ( ), channels );
	psd_layer_bytes ( records, 5, 20, 10, 10, "mul ", 128, false, "R\xC3\xADng", true, ring.data ( ), channels );
	psd_layer_bytes ( records, 0, 0, 10, 10, "norm", 255, true, "Ghost", true, ghost.data ( ), channels );

	int32_t info = 2 + records.count ( ) + channels.count ( );

	info += info & 1;
	out.clear ( );
	media::psd_put ( out, 0x38425053u, 4 );
	media::psd_put ( out, 1, 2 );
	media::psd_put ( out, 0, 4 );
	media::psd_put ( out, 0, 2 );
	media::psd_put ( out, 4, 2 );
	media::psd_put ( out, 30, 4 );
	media::psd_put ( out, 40, 4 );
	media::psd_put ( out, 8, 2 );
	media::psd_put ( out, 3, 2 );
	media::psd_put ( out, 0, 4 );
	media::psd_put ( out, 0, 4 );
	media::psd_put ( out, static_cast < uint32_t > ( 4 + info + 4 ), 4 );
	media::psd_put ( out, static_cast < uint32_t > ( info ), 4 );
	media::psd_put ( out, static_cast < uint32_t > ( static_cast < uint16_t > ( -3 ) ), 2 );

	for ( uint8_t each : records )
		out.push ( each );

	for ( uint8_t each : channels )
		out.push ( each );

	if ( ( 2 + records.count ( ) + channels.count ( ) ) & 1 )
		out.push ( 0 );

	media::psd_put ( out, 0, 4 );
	media::psd_put ( out, 0, 2 );

	for ( int32_t part = 0; part < 4; part++ )
		for ( int32_t i = 0; i < 40 * 30; i++ )
			out.push ( back [ i * 4 + ( part == 3 ? 3 : part ) ] );
}

bool proof::psd_layers_become_a_composition ( ) {
	base::list < uint8_t > file;
	base::writer path;
	base::writer script;
	base::writer said;
	media::psd_document document;
	media::picture flat;
	draw::canvas frame;

	psd_layered_file ( file );

	bool parsed = media::psd_layers_read ( file.data ( ), file.count ( ), document, true ) && document.layers.count ( ) == 3 && document.layers [ 1 ].name.is ( "R\xC3\xADng" ) && document.layers [ 1 ].blend == 0x6D756C20u && document.layers [ 2 ].hidden && document.layers [ 1 ].pixels.width == 10 && document.layers [ 1 ].pixels.rgba [ 1 ] == 255 && document.layers [ 2 ].pixels.rgba [ 2 ] == 255;
	bool merged = media::psd_read ( file.data ( ), file.count ( ), flat ) && flat.width == 40 && flat.rgba [ 0 ] == 255 && flat.rgba [ 1 ] == 0;

	temp_path ( "slate_proof_layers.psd", path );

	if ( !host::write_file ( path.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	comp::project_reset ( );
	script.add ( "psd_import path=\"" ).add ( path.get ( ) ).add ( "\" name=Layered" );

	bool imported = actions::script_run ( script.get ( ), said ) == 0;
	comp::composition* open = comp::project_find ( "Layered" );
	bool built = imported && open && open->width == 40 && open->height == 30 && open->layers.count ( ) == 3;
	bool kept = false;
	bool drawn = false;

	if ( built ) {
		const comp::layer& ghost = open->layers [ 0 ];
		const comp::layer& ring = open->layers [ 1 ];
		float place [ 4 ] = { };
		float opacity [ 4 ] = { };

		comp::layer_value ( *open, ring, "position", 0.0, place );
		comp::layer_value ( *open, ring, "opacity", 0.0, opacity );
		kept = !ghost.shown && ring.name.is ( "R\xC3\xADng" ) && ring.blend == draw::blend_from ( "multiply" ) && base::absolute ( place [ 0 ] - 25.0f ) < 0.01f && base::absolute ( place [ 1 ] - 10.0f ) < 0.01f && base::absolute ( opacity [ 0 ] - 50.2f ) < 0.1f;
		comp::compose_frame ( *open, 0.0, frame );

		const float* mixed = frame.rgba.data ( ) + ( 10 * 40 + 25 ) * 4;
		const float* plain = frame.rgba.data ( ) + ( 2 * 40 + 2 ) * 4;

		drawn = mixed [ 0 ] > 0.3f && mixed [ 0 ] < 0.7f && mixed [ 1 ] < 0.05f && plain [ 0 ] > 0.99f && plain [ 1 ] < 0.01f;
	}

	base::json saved;
	bool reloaded = false;

	if ( built ) {
		comp::project_write ( saved );
		comp::project_reset ( );
		reloaded = comp::project_read ( saved ) && comp::project_find ( "Layered" ) && comp::project_find_footage ( "slate_proof_layers.psd / R\xC3\xADng" ) && comp::project_find_footage ( "slate_proof_layers.psd / R\xC3\xADng" )->pixels.width == 10;
	}

	bool refused = actions::script_run ( "psd_import path=nowhere.psd", said ) == 1;

	host::remove_file ( path.get ( ) );
	comp::project_reset ( );

	return parsed && merged && built && kept && drawn && reloaded && refused;
}