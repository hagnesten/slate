#include "proof/exr_proof/exr_proof.h"
#include "proof/exr_samples/exr_samples.h"
#include "media/images/exr/exr.h"
#include "base/math/math.h"

void proof::exr_tiled_file ( base::list < uint8_t >& out ) {
	base::list < uint8_t > tiles [ 4 ];

	out.clear ( );
	media::exr_put ( out, 20000630u, 4 );
	media::exr_put ( out, 2u | 0x200u, 4 );
	media::exr_put_field ( out, "channels", "chlist", 18 + 1 );
	media::exr_put_text ( out, "R" );
	media::exr_put ( out, 1, 4 );
	media::exr_put ( out, 0, 4 );
	media::exr_put ( out, 1, 4 );
	media::exr_put ( out, 1, 4 );
	out.push ( 0 );
	media::exr_put_field ( out, "compression", "compression", 1 );
	out.push ( 0 );
	media::exr_put_field ( out, "dataWindow", "box2i", 16 );
	media::exr_put ( out, 0, 4 );
	media::exr_put ( out, 0, 4 );
	media::exr_put ( out, 5, 4 );
	media::exr_put ( out, 4, 4 );
	media::exr_put_field ( out, "displayWindow", "box2i", 16 );
	media::exr_put ( out, 0, 4 );
	media::exr_put ( out, 0, 4 );
	media::exr_put ( out, 5, 4 );
	media::exr_put ( out, 4, 4 );
	media::exr_put_field ( out, "lineOrder", "lineOrder", 1 );
	out.push ( 0 );
	media::exr_put_field ( out, "tiles", "tiledesc", 9 );
	media::exr_put ( out, 4, 4 );
	media::exr_put ( out, 4, 4 );
	out.push ( 0 );
	out.push ( 0 );

	int64_t table = out.count ( );
	int64_t at = table + 4 * 8;

	for ( int32_t t = 0; t < 4; t++ ) {
		int32_t tx = t % 2;
		int32_t ty = t / 2;
		int32_t wide = tx == 0 ? 4 : 2;
		int32_t tall = ty == 0 ? 4 : 1;

		media::exr_put ( tiles [ t ], static_cast < uint32_t > ( tx ), 4 );
		media::exr_put ( tiles [ t ], static_cast < uint32_t > ( ty ), 4 );
		media::exr_put ( tiles [ t ], 0, 4 );
		media::exr_put ( tiles [ t ], 0, 4 );
		media::exr_put ( tiles [ t ], static_cast < uint32_t > ( wide * tall * 2 ), 4 );

		for ( int32_t y = 0; y < tall; y++ )
			for ( int32_t x = 0; x < wide; x++ )
				media::exr_put ( tiles [ t ], media::exr_float_to_half ( static_cast < float > ( ( tx * 4 + x ) + ( ty * 4 + y ) * 6 ) / 64.0f ), 2 );
	}

	for ( int32_t t = 0; t < 4; t++ ) {
		media::exr_put ( out, static_cast < uint32_t > ( at ), 4 );
		media::exr_put ( out, 0, 4 );
		at += tiles [ t ].count ( );
	}

	for ( int32_t t = 0; t < 4; t++ )
		for ( uint8_t each : tiles [ t ] )
			out.push ( each );
}

bool proof::exr_reads_pxr24_b44_and_tiles ( ) {
	base::list < float > plain;
	base::list < float > read;
	base::list < uint8_t > tiled;
	int32_t width = 0;
	int32_t height = 0;

	if ( !media::exr_read ( exr_sample_zip, exr_sample_zip_size, width, height, plain ) || width != 8 || height != 8 )
		return false;

	bool lossless = media::exr_read ( exr_sample_pxr24, exr_sample_pxr24_size, width, height, read ) && read.count ( ) == plain.count ( );

	for ( int32_t i = 0; lossless && i < plain.count ( ); i++ )
		lossless = read [ i ] == plain [ i ];

	bool close = media::exr_read ( exr_sample_b44, exr_sample_b44_size, width, height, read ) && read.count ( ) == plain.count ( );
	bool changed = false;

	for ( int32_t i = 0; close && i < plain.count ( ); i++ ) {
		close = base::absolute ( read [ i ] - plain [ i ] ) < 0.02f;
		changed = changed || plain [ i ] > 0.1f;
	}

	const uint8_t flat_block [ 3 ] = { 0xBC, 0x00, 13 << 2 };
	uint16_t block [ 16 ];

	media::exr_b44_block ( flat_block, true, block );

	bool flat = block [ 0 ] == 0x3C00 && block [ 15 ] == 0x3C00;

	exr_tiled_file ( tiled );

	bool tiles = media::exr_read ( tiled.data ( ), tiled.count ( ), width, height, read ) && width == 6 && height == 5;

	for ( int32_t y = 0; tiles && y < 5; y++ )
		for ( int32_t x = 0; tiles && x < 6; x++ )
			tiles = base::absolute ( read [ ( y * 6 + x ) * 4 ] - static_cast < float > ( x + y * 6 ) / 64.0f ) < 0.001f && read [ ( y * 6 + x ) * 4 + 3 ] == 1.0f;

	bool broken = !media::exr_read ( exr_sample_b44, exr_sample_b44_size - 30, width, height, read ) && !media::exr_read ( exr_sample_pxr24, exr_sample_pxr24_size - 20, width, height, read );

	return lossless && close && changed && flat && tiles && broken;
}