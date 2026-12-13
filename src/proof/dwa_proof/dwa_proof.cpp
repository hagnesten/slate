#include "proof/dwa_proof/dwa_proof.h"
#include "proof/dwa_samples/dwa_samples.h"
#include "media/images/exr/exr.h"
#include "media/images/exr_dwa/exr_dwa.h"
#include "base/digest/digest.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"

int32_t proof::dwa_compare_folder ( const char* folder ) {
	base::list < host::folder_entry > entries;
	int32_t failed = 0;

	if ( !host::list_folder ( folder, entries ) )
		return 1;

	for ( const host::folder_entry& each : entries ) {
		if ( !base::ends ( each.name.get ( ), ".exr" ) )
			continue;

		base::writer path;
		base::writer reference;
		base::list < uint8_t > file;
		base::list < uint8_t > expected;
		base::list < float > rgba;
		int32_t width = 0;
		int32_t height = 0;
		int32_t wrong = 0;
		int32_t length = base::length ( each.name.get ( ) );

		path.add ( folder ).letter ( '/' ).add ( each.name.get ( ) );
		reference.add ( folder ).letter ( '/' );

		for ( int32_t i = 0; i < length - 4; i++ )
			reference.letter ( each.name.get ( ) [ i ] );

		reference.add ( ".raw" );

		bool read = host::read_file ( path.get ( ), file ) && host::read_file ( reference.get ( ), expected ) && media::exr_read ( file.data ( ), file.count ( ), width, height, rgba );

		if ( read ) {
			for ( int32_t i = 0; i < rgba.count ( ) && ( i + 1 ) * 4 <= expected.count ( ); i++ )
				wrong += base::same ( &rgba [ i ], expected.data ( ) + i * 4, 4 ) ? 0 : 1;

			wrong += rgba.count ( ) * 4 != expected.count ( ) ? 1000000 : 0;
		}

		base::writer said;

		said.add ( each.name.get ( ) ).add ( read ? " decoded, " : " failed, " ).number ( wrong ).add ( " values differ\n" );
		host::print ( said.get ( ) );
		failed += !read || wrong ? 1 : 0;
	}

	return failed;
}

bool proof::dwa_matches ( const uint8_t* data, int32_t size, const uint8_t* pixels ) {
	base::list < float > rgba;
	int32_t width = 0;
	int32_t height = 0;
	uint8_t sum [ 16 ];

	if ( !media::exr_read ( data, size, width, height, rgba ) )
		return false;

	base::md5 ( reinterpret_cast < const uint8_t* > ( rgba.data ( ) ), rgba.count ( ) * 4, sum );

	return base::same ( sum, pixels, 16 );
}

bool proof::exr_reads_dwa_like_openexr ( ) {
	char folder [ 512 ] = { };
	base::list < uint16_t > table;
	base::list < uint8_t > bytes;
	base::list < float > rgba;
	int32_t width = 0;
	int32_t height = 0;
	uint8_t sum [ 16 ];

	if ( host::environment_read ( "SLATE_DWA_DIR", folder, 512 ) && folder [ 0 ] && dwa_compare_folder ( folder ) != 0 )
		return false;

	media::exr_dwa_table ( table );

	for ( uint16_t each : table ) {
		bytes.push ( static_cast < uint8_t > ( each ) );
		bytes.push ( static_cast < uint8_t > ( each >> 8 ) );
	}

	base::md5 ( bytes.data ( ), bytes.count ( ), sum );

	bool curve = base::same ( sum, dwa_linear_table, 16 );
	bool color = dwa_matches ( dwa_sample_rgba, dwa_sample_rgba_size, dwa_sample_rgba_pixels );
	bool gray = dwa_matches ( dwa_sample_gray, dwa_sample_gray_size, dwa_sample_gray_pixels );
	bool rounded = media::exr_dwa_half ( 1.00048828125f ) == 0x3C00 && media::exr_dwa_half ( 1.00146484375f ) == 0x3C02 && media::exr_dwa_half ( 65520.0f ) == 0x7C00 && media::exr_dwa_half ( 2.98023224e-08f ) == 0;
	bool refused = !media::exr_read ( dwa_sample_rgba, dwa_sample_rgba_size - 200, width, height, rgba );

	return curve && color && gray && rounded && refused;
}