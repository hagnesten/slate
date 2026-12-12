#include "media/video/h264/h264.h"
#include "base/math/math.h"

void media::h264_put ( h264_bits& into, uint32_t value, int32_t count ) {
	for ( int32_t i = count - 1; i >= 0; i-- ) {
		into.hold = into.hold << 1 | ( value >> i & 1 );
		into.held++;

		if ( into.held == 8 ) {
			into.bytes.push ( static_cast < uint8_t > ( into.hold ) );
			into.hold = 0;
			into.held = 0;
		}
	}
}

void media::h264_count ( h264_bits& into, uint32_t value ) {
	uint32_t coded = value + 1;
	int32_t size = 0;

	while ( coded >> size > 1 )
		size++;

	h264_put ( into, 0, size );
	h264_put ( into, coded, size + 1 );
}

void media::h264_signed ( h264_bits& into, int32_t value ) {
	h264_count ( into, value > 0 ? static_cast < uint32_t > ( value * 2 - 1 ) : static_cast < uint32_t > ( -value * 2 ) );
}

void media::h264_finish ( h264_bits& into ) {
	h264_put ( into, 1, 1 );

	while ( into.held != 0 )
		h264_put ( into, 0, 1 );
}

void media::h264_unit ( base::list < uint8_t >& out, uint8_t head, const h264_bits& body ) {
	int32_t zeros = 0;

	out.reserve ( out.count ( ) + body.bytes.count ( ) + body.bytes.count ( ) / 64 + 8 );
	out.push ( head );

	for ( uint8_t each : body.bytes ) {
		if ( zeros >= 2 && each <= 3 ) {
			out.push ( 3 );
			zeros = 0;
		}

		out.push ( each );
		zeros = each == 0 ? zeros + 1 : 0;
	}
}

void media::h264_begin ( h264_writer& into, int32_t width, int32_t height ) {
	into = h264_writer { };
	into.width = base::most ( width + ( width & 1 ), 2 );
	into.height = base::most ( height + ( height & 1 ), 2 );
	into.wide = ( into.width + 15 ) / 16;
	into.tall = ( into.height + 15 ) / 16;
	into.level = into.wide * into.tall <= 3600 ? 31 : into.wide * into.tall <= 8704 ? 42 : 51;
	into.luma.resize ( into.wide * into.tall * 256 );
	into.blue.resize ( into.wide * into.tall * 64 );
	into.red.resize ( into.wide * into.tall * 64 );
}

void media::h264_sequence ( const h264_writer& from, base::list < uint8_t >& out ) {
	h264_bits bits;
	int32_t right = ( from.wide * 16 - from.width ) / 2;
	int32_t bottom = ( from.tall * 16 - from.height ) / 2;

	h264_put ( bits, 66, 8 );
	h264_put ( bits, 0xC0, 8 );
	h264_put ( bits, static_cast < uint32_t > ( from.level ), 8 );
	h264_count ( bits, 0 );
	h264_count ( bits, 0 );
	h264_count ( bits, 2 );
	h264_count ( bits, 1 );
	h264_put ( bits, 0, 1 );
	h264_count ( bits, static_cast < uint32_t > ( from.wide - 1 ) );
	h264_count ( bits, static_cast < uint32_t > ( from.tall - 1 ) );
	h264_put ( bits, 1, 1 );
	h264_put ( bits, 1, 1 );
	h264_put ( bits, right > 0 || bottom > 0 ? 1 : 0, 1 );

	if ( right > 0 || bottom > 0 ) {
		h264_count ( bits, 0 );
		h264_count ( bits, static_cast < uint32_t > ( right ) );
		h264_count ( bits, 0 );
		h264_count ( bits, static_cast < uint32_t > ( bottom ) );
	}

	h264_put ( bits, 1, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 1, 1 );
	h264_put ( bits, 5, 3 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 1, 1 );
	h264_put ( bits, 1, 8 );
	h264_put ( bits, 1, 8 );
	h264_put ( bits, 1, 8 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_finish ( bits );
	h264_unit ( out, 0x67, bits );
}

void media::h264_choices ( const h264_writer& from, base::list < uint8_t >& out ) {
	h264_bits bits;

	h264_count ( bits, 0 );
	h264_count ( bits, 0 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_count ( bits, 0 );
	h264_count ( bits, 0 );
	h264_count ( bits, 0 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 2 );
	h264_signed ( bits, 0 );
	h264_signed ( bits, 0 );
	h264_signed ( bits, 0 );
	h264_put ( bits, 1, 1 );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_finish ( bits );
	h264_unit ( out, 0x68, bits );
	static_cast < void > ( from );
}

void media::h264_setup ( const h264_writer& from, base::list < uint8_t >& out ) {
	base::list < uint8_t > sequence;
	base::list < uint8_t > choices;

	h264_sequence ( from, sequence );
	h264_choices ( from, choices );
	out.clear ( );
	out.push ( 1 );
	out.push ( 66 );
	out.push ( 0xC0 );
	out.push ( static_cast < uint8_t > ( from.level ) );
	out.push ( 0xFF );
	out.push ( 0xE1 );
	out.push ( static_cast < uint8_t > ( sequence.count ( ) >> 8 ) );
	out.push ( static_cast < uint8_t > ( sequence.count ( ) ) );

	for ( uint8_t each : sequence )
		out.push ( each );

	out.push ( 1 );
	out.push ( static_cast < uint8_t > ( choices.count ( ) >> 8 ) );
	out.push ( static_cast < uint8_t > ( choices.count ( ) ) );

	for ( uint8_t each : choices )
		out.push ( each );
}

void media::h264_planes ( h264_writer& into, const picture& from ) {
	int32_t across = into.wide * 16;
	int32_t down = into.tall * 16;
	base::list < float > blue;
	base::list < float > red;

	blue.resize ( across * down );
	red.resize ( across * down );

	for ( int32_t y = 0; y < down; y++ ) {
		for ( int32_t x = 0; x < across; x++ ) {
			const uint8_t* pixel = from.rgba.data ( ) + ( base::least ( y, from.height - 1 ) * from.width + base::least ( x, from.width - 1 ) ) * 4;
			float r = static_cast < float > ( pixel [ 0 ] );
			float g = static_cast < float > ( pixel [ 1 ] );
			float b = static_cast < float > ( pixel [ 2 ] );
			float light = 0.2126f * r + 0.7152f * g + 0.0722f * b;

			into.luma [ y * across + x ] = static_cast < uint8_t > ( 16.0f + light * 219.0f / 255.0f + 0.5f );
			blue [ y * across + x ] = ( b - light ) / 1.8556f;
			red [ y * across + x ] = ( r - light ) / 1.5748f;
		}
	}

	for ( int32_t y = 0; y < down / 2; y++ ) {
		for ( int32_t x = 0; x < across / 2; x++ ) {
			int32_t at = y * 2 * across + x * 2;
			float b = ( blue [ at ] + blue [ at + 1 ] + blue [ at + across ] + blue [ at + across + 1 ] ) * 0.25f;
			float r = ( red [ at ] + red [ at + 1 ] + red [ at + across ] + red [ at + across + 1 ] ) * 0.25f;

			into.blue [ y * ( across / 2 ) + x ] = static_cast < uint8_t > ( base::clamp ( 128.0f + b * 224.0f / 255.0f + 0.5f, 16.0f, 240.0f ) );
			into.red [ y * ( across / 2 ) + x ] = static_cast < uint8_t > ( base::clamp ( 128.0f + r * 224.0f / 255.0f + 0.5f, 16.0f, 240.0f ) );
		}
	}
}

void media::h264_frame ( h264_writer& into, const picture& from, base::list < uint8_t >& out ) {
	h264_bits bits;
	base::list < uint8_t > unit;
	int32_t across = into.wide * 16;

	if ( from.width < 1 || from.height < 1 || from.rgba.count ( ) < from.width * from.height * 4 )
		return;

	h264_planes ( into, from );
	bits.bytes.reserve ( into.wide * into.tall * 386 + 64 );
	h264_count ( bits, 0 );
	h264_count ( bits, 7 );
	h264_count ( bits, 0 );
	h264_put ( bits, 0, 4 );
	h264_count ( bits, static_cast < uint32_t > ( into.made & 1 ) );
	h264_put ( bits, 0, 1 );
	h264_put ( bits, 0, 1 );
	h264_signed ( bits, 0 );
	h264_count ( bits, 1 );

	for ( int32_t row = 0; row < into.tall; row++ ) {
		for ( int32_t column = 0; column < into.wide; column++ ) {
			h264_count ( bits, 25 );

			while ( bits.held != 0 )
				h264_put ( bits, 0, 1 );

			for ( int32_t y = 0; y < 16; y++ )
				for ( int32_t x = 0; x < 16; x++ )
					bits.bytes.push ( into.luma [ ( row * 16 + y ) * across + column * 16 + x ] );

			for ( int32_t y = 0; y < 8; y++ )
				for ( int32_t x = 0; x < 8; x++ )
					bits.bytes.push ( into.blue [ ( row * 8 + y ) * ( across / 2 ) + column * 8 + x ] );

			for ( int32_t y = 0; y < 8; y++ )
				for ( int32_t x = 0; x < 8; x++ )
					bits.bytes.push ( into.red [ ( row * 8 + y ) * ( across / 2 ) + column * 8 + x ] );
		}
	}

	h264_finish ( bits );
	h264_unit ( unit, 0x65, bits );
	out.clear ( );
	out.reserve ( unit.count ( ) + 4 );

	for ( int32_t i = 3; i >= 0; i-- )
		out.push ( static_cast < uint8_t > ( static_cast < uint32_t > ( unit.count ( ) ) >> ( i * 8 ) ) );

	for ( uint8_t each : unit )
		out.push ( each );

	into.made++;
}