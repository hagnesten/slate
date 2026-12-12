#include "media/sound/wav/wav.h"
#include "base/math/math.h"

uint32_t media::wav_number ( const uint8_t* at, int32_t bytes ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < bytes; i++ )
		value |= static_cast < uint32_t > ( at [ i ] ) << ( i * 8 );

	return value;
}

void media::wav_put ( base::list < uint8_t >& out, uint32_t value, int32_t bytes ) {
	for ( int32_t i = 0; i < bytes; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );
}

bool media::wav_is ( const uint8_t* data, int64_t size ) {
	return size > 12 && data [ 0 ] == 'R' && data [ 1 ] == 'I' && data [ 2 ] == 'F' && data [ 3 ] == 'F' && data [ 8 ] == 'W' && data [ 9 ] == 'A' && data [ 10 ] == 'V' && data [ 11 ] == 'E';
}

bool media::wav_read ( const uint8_t* data, int64_t size, sound& out ) {
	int32_t kind = 0;
	int32_t bits = 0;
	int32_t block = 0;
	const uint8_t* body = nullptr;
	int64_t body_size = 0;

	out = sound ( );
	out.samples.clear ( );

	if ( !wav_is ( data, size ) )
		return false;

	for ( int64_t at = 12; at + 8 <= size; ) {
		const uint8_t* head = data + at;
		int64_t length = wav_number ( head + 4, 4 );
		int64_t room = base::least ( length, size - at - 8 );

		if ( head [ 0 ] == 'f' && head [ 1 ] == 'm' && head [ 2 ] == 't' && room >= 16 ) {
			kind = static_cast < int32_t > ( wav_number ( head + 8, 2 ) );
			out.channels = static_cast < int32_t > ( wav_number ( head + 10, 2 ) );
			out.rate = static_cast < int32_t > ( wav_number ( head + 12, 4 ) );
			block = static_cast < int32_t > ( wav_number ( head + 20, 2 ) );
			bits = static_cast < int32_t > ( wav_number ( head + 22, 2 ) );

			if ( kind == 0xFFFE && room >= 26 )
				kind = static_cast < int32_t > ( wav_number ( head + 32, 2 ) );
		}

		if ( head [ 0 ] == 'd' && head [ 1 ] == 'a' && head [ 2 ] == 't' && head [ 3 ] == 'a' && !body ) {
			body = head + 8;
			body_size = room;
		}

		at += 8 + length + ( length & 1 );
	}

	int32_t wide = bits / 8;
	bool whole = kind == 1 && ( bits == 8 || bits == 16 || bits == 24 || bits == 32 );
	bool real = kind == 3 && ( bits == 32 || bits == 64 );

	if ( !body || ( !whole && !real ) || out.channels < 1 || out.channels > 64 || out.rate < 1 || out.rate > 768000 )
		return false;

	if ( block < wide * out.channels )
		block = wide * out.channels;

	int64_t frames = body_size / block;

	if ( frames * out.channels > 0x7FFFFFF0 )
		return false;

	out.samples.resize ( static_cast < int32_t > ( frames ) * out.channels );

	for ( int64_t i = 0; i < frames; i++ )
		for ( int32_t c = 0; c < out.channels; c++ ) {
			const uint8_t* at = body + i * block + c * wide;
			float value = 0.0f;

			if ( real && bits == 32 ) {
				uint32_t raw = wav_number ( at, 4 );

				value = *reinterpret_cast < const float* > ( &raw );
			} else if ( real ) {
				uint64_t raw = static_cast < uint64_t > ( wav_number ( at, 4 ) ) | static_cast < uint64_t > ( wav_number ( at + 4, 4 ) ) << 32;

				value = static_cast < float > ( *reinterpret_cast < const double* > ( &raw ) );
			} else if ( bits == 8 ) {
				value = ( static_cast < float > ( at [ 0 ] ) - 128.0f ) / 128.0f;
			} else if ( bits == 16 ) {
				value = static_cast < float > ( static_cast < int16_t > ( wav_number ( at, 2 ) ) ) / 32768.0f;
			} else if ( bits == 24 ) {
				value = static_cast < float > ( static_cast < int32_t > ( wav_number ( at, 3 ) << 8 ) >> 8 ) / 8388608.0f;
			} else {
				value = static_cast < float > ( static_cast < double > ( static_cast < int32_t > ( wav_number ( at, 4 ) ) ) / 2147483648.0 );
			}

			out.samples [ static_cast < int32_t > ( i ) * out.channels + c ] = base::finite ( value ) ? value : 0.0f;
		}

	return true;
}

bool media::wav_write ( const sound& from, int32_t bits, base::list < uint8_t >& out ) {
	int32_t wide = bits / 8;
	int32_t count = from.samples.count ( );

	out.clear ( );

	if ( ( bits != 16 && bits != 24 && bits != 32 ) || from.channels < 1 || from.channels > 64 || from.rate < 1 || static_cast < int64_t > ( count ) * wide > 0x7FFFFF00 )
		return false;

	out.reserve ( 44 + count * wide );
	out.push ( 'R' );
	out.push ( 'I' );
	out.push ( 'F' );
	out.push ( 'F' );
	wav_put ( out, static_cast < uint32_t > ( 36 + count * wide ), 4 );

	for ( const char* word = "WAVEfmt "; *word; word++ )
		out.push ( static_cast < uint8_t > ( *word ) );

	wav_put ( out, 16, 4 );
	wav_put ( out, bits == 32 ? 3 : 1, 2 );
	wav_put ( out, static_cast < uint32_t > ( from.channels ), 2 );
	wav_put ( out, static_cast < uint32_t > ( from.rate ), 4 );
	wav_put ( out, static_cast < uint32_t > ( from.rate * from.channels * wide ), 4 );
	wav_put ( out, static_cast < uint32_t > ( from.channels * wide ), 2 );
	wav_put ( out, static_cast < uint32_t > ( bits ), 2 );

	for ( const char* word = "data"; *word; word++ )
		out.push ( static_cast < uint8_t > ( *word ) );

	wav_put ( out, static_cast < uint32_t > ( count * wide ), 4 );

	for ( int32_t i = 0; i < count; i++ ) {
		float value = base::clamp ( from.samples [ i ], -1.0f, 1.0f );

		if ( bits == 32 ) {
			wav_put ( out, *reinterpret_cast < const uint32_t* > ( &from.samples [ i ] ), 4 );
		} else if ( bits == 24 ) {
			float scaled = value * 8388607.0f;

			wav_put ( out, static_cast < uint32_t > ( static_cast < int32_t > ( scaled < 0.0f ? scaled - 0.5f : scaled + 0.5f ) ), 3 );
		} else {
			float scaled = value * 32767.0f;

			wav_put ( out, static_cast < uint32_t > ( static_cast < int32_t > ( scaled < 0.0f ? scaled - 0.5f : scaled + 0.5f ) ), 2 );
		}
	}

	return true;
}