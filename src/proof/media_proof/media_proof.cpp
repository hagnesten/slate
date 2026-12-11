#include "proof/media_proof/media_proof.h"
#include "media/pack/deflate/deflate.h"
#include "media/images/png/png.h"
#include "draw/type/type.h"
#include "base/memory/memory.h"

bool proof::checksums_match_published_values ( ) {
	const uint8_t* digits = reinterpret_cast < const uint8_t* > ( "123456789" );
	const uint8_t* word = reinterpret_cast < const uint8_t* > ( "Wikipedia" );

	return media::crc32 ( digits, 9 ) == 0xCBF43926u && media::adler32 ( word, 9 ) == 0x11E60398u;
}

bool proof::deflate_round_trips ( ) {
	base::list < uint8_t > plain;
	base::list < uint8_t > packed;
	base::list < uint8_t > back;
	uint32_t seed = 12345;

	for ( int32_t i = 0; i < 200000; i++ ) {
		seed = seed * 1664525u + 1013904223u;
		plain.push ( i % 97 < 60 ? static_cast < uint8_t > ( i % 13 ) : static_cast < uint8_t > ( seed >> 24 ) );
	}

	media::zlib_pack ( plain.data ( ), plain.count ( ), packed );

	if ( packed.count ( ) >= plain.count ( ) )
		return false;

	if ( !media::zlib_unpack ( packed.data ( ), packed.count ( ), back ) )
		return false;

	if ( back.count ( ) != plain.count ( ) || !base::same ( back.data ( ), plain.data ( ), static_cast < size_t > ( plain.count ( ) ) ) )
		return false;

	packed.clear ( );
	back.clear ( );
	media::zlib_pack ( plain.data ( ), 0, packed );

	return media::zlib_unpack ( packed.data ( ), packed.count ( ), back ) && back.count ( ) == 0;
}

bool proof::inflate_rejects_damage ( ) {
	base::list < uint8_t > plain;
	base::list < uint8_t > packed;
	base::list < uint8_t > back;

	for ( int32_t i = 0; i < 5000; i++ )
		plain.push ( static_cast < uint8_t > ( ( i * 7 ) ^ ( i >> 3 ) ) );

	media::zlib_pack ( plain.data ( ), plain.count ( ), packed );
	packed [ packed.count ( ) / 2 ] ^= 0x55;

	if ( media::zlib_unpack ( packed.data ( ), packed.count ( ), back ) )
		return false;

	back.clear ( );

	return !media::zlib_unpack ( packed.data ( ), 3, back );
}

bool proof::png_round_trips ( ) {
	media::picture made;
	media::picture read;
	base::list < uint8_t > file;

	made.width = 37;
	made.height = 19;
	made.rgba.resize ( 37 * 19 * 4 );

	for ( int32_t i = 0; i < 37 * 19 * 4; i++ )
		made.rgba [ i ] = static_cast < uint8_t > ( i * 31 + ( i >> 5 ) );

	if ( !media::png_write ( made, true, file ) || !media::png_read ( file.data ( ), file.count ( ), read ) )
		return false;

	if ( read.width != 37 || read.height != 19 || !base::same ( read.rgba.data ( ), made.rgba.data ( ), 37 * 19 * 4 ) )
		return false;

	file.clear ( );

	if ( !media::png_write ( made, false, file ) || !media::png_read ( file.data ( ), file.count ( ), read ) )
		return false;

	for ( int32_t i = 0; i < 37 * 19; i++ )
		if ( read.rgba [ i * 4 ] != made.rgba [ i * 4 ] || read.rgba [ i * 4 + 2 ] != made.rgba [ i * 4 + 2 ] || read.rgba [ i * 4 + 3 ] != 255 )
			return false;

	file [ 0 ] = 0;

	return !media::png_read ( file.data ( ), file.count ( ), read );
}

bool proof::fonts_load_and_rasterize ( ) {
	if ( !draw::type_load ( ) )
		return false;

	draw::surface page;

	draw::surface_size ( page, 200, 40 );
	draw::clear ( page, draw::from_hex ( 0x000000 ) );

	float wide = draw::type_measure ( "Slate", draw::type_role::BODY, 1.0f );
	float drawn = draw::type_draw ( page, "Slate", draw::type_role::BODY, 8.0f, 20.0f, draw::from_hex ( 0xFFFFFF ), 1.0f );
	int32_t lit = 0;

	for ( int32_t i = 0; i < 200 * 40; i++ )
		if ( ( page.pixels [ i ] & 0xFF ) > 128 )
			lit++;

	return wide > 10.0f && wide < 80.0f && drawn > 0.0f && lit > 40 && lit < 2000;
}