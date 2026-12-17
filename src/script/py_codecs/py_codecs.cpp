#include "script/py_codecs/py_codecs.h"
#include "script/py_text/py_text.h"
#include "script/py_lexer/py_lexer.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const uint16_t script::py_cp1252_high [ 32 ] = { 0x20AC, 0, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017D, 0, 0, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0, 0x017E, 0x0178 };

script::py_codec script::py_codec_find ( const char* name ) {
	const char* names [ 44 ] = { "utf_8", "utf8", "u8", "utf", "cp65001", "utf_8_sig", "utf8_sig", "ascii", "us_ascii", "646", "us", "ansi_x3.4_1968", "iso646_us", "latin_1", "latin1", "latin", "l1", "iso8859_1", "iso_8859_1", "8859", "cp819", "iso_ir_100", "cp1252", "windows_1252", "1252", "utf_16", "utf16", "u16", "utf_16_le", "utf_16le", "utf16le", "utf_16_be", "utf_16be", "utf16be", "utf_32", "utf32", "u32", "utf_32_le", "utf_32le", "utf32le", "utf_32_be", "utf_32be", "utf32be", "" };
	const py_codec codecs [ 44 ] = { py_codec::UTF8, py_codec::UTF8, py_codec::UTF8, py_codec::UTF8, py_codec::UTF8, py_codec::UTF8_SIG, py_codec::UTF8_SIG, py_codec::ASCII, py_codec::ASCII, py_codec::ASCII, py_codec::ASCII, py_codec::ASCII, py_codec::ASCII, py_codec::LATIN1, py_codec::LATIN1, py_codec::LATIN1, py_codec::LATIN1, py_codec::LATIN1, py_codec::LATIN1, py_codec::LATIN1, py_codec::LATIN1, py_codec::LATIN1, py_codec::CP1252, py_codec::CP1252, py_codec::CP1252, py_codec::UTF16, py_codec::UTF16, py_codec::UTF16, py_codec::UTF16_LE, py_codec::UTF16_LE, py_codec::UTF16_LE, py_codec::UTF16_BE, py_codec::UTF16_BE, py_codec::UTF16_BE, py_codec::UTF32, py_codec::UTF32, py_codec::UTF32, py_codec::UTF32_LE, py_codec::UTF32_LE, py_codec::UTF32_LE, py_codec::UTF32_BE, py_codec::UTF32_BE, py_codec::UTF32_BE, py_codec::UNKNOWN };
	base::writer clean;

	for ( const char* at = name; at && *at; at++ )
		clean.letter ( *at == '-' || *at == ' ' ? '_' : base::lower ( *at ) );

	for ( int32_t i = 0; i < 43; i++ )
		if ( base::equal ( clean.size ( ) ? clean.get ( ) : "", names [ i ] ) )
			return codecs [ i ];

	return py_codec::UNKNOWN;
}

const char* script::py_codec_label ( py_codec codec ) {
	switch ( codec ) {
		case py_codec::ASCII:
			return "ascii";
		case py_codec::LATIN1:
			return "latin-1";
		case py_codec::CP1252:
			return "charmap";
		case py_codec::UTF16:
			return "utf-16";
		case py_codec::UTF16_LE:
			return "utf-16-le";
		case py_codec::UTF16_BE:
			return "utf-16-be";
		case py_codec::UTF32:
			return "utf-32";
		case py_codec::UTF32_LE:
			return "utf-32-le";
		case py_codec::UTF32_BE:
			return "utf-32-be";
		default:
			return "utf-8";
	}
}

script::py_handler script::py_handler_find ( const char* name ) {
	const char* names [ 5 ] = { "strict", "ignore", "replace", "backslashreplace", "xmlcharrefreplace" };
	const py_handler handlers [ 5 ] = { py_handler::STRICT, py_handler::IGNORE, py_handler::REPLACE, py_handler::BACKSLASH, py_handler::XML };

	for ( int32_t i = 0; i < 5; i++ )
		if ( base::equal ( name ? name : "strict", names [ i ] ) )
			return handlers [ i ];

	return py_handler::UNKNOWN;
}

bool script::py_codec_check ( machine& m, const char* encoding, const char* errors, py_codec& codec, py_handler& handler ) {
	codec = py_codec_find ( encoding );
	handler = py_handler_find ( errors );

	if ( codec == py_codec::UNKNOWN ) {
		base::writer text;

		text.add ( "unknown encoding: " ).add ( encoding );

		return vm_raise ( m, "LookupError", text.get ( ) );
	}

	return true;
}

void script::py_char_label ( uint32_t code, base::writer& out ) {
	if ( code < 0x100 )
		out.add ( "\\x" ).hex ( code, 2 );
	else if ( code < 0x10000 )
		out.add ( "\\u" ).hex ( code, 4 );
	else
		out.add ( "\\U" ).hex ( code, 8 );
}

bool script::py_encode_fail ( machine& m, py_codec codec, const value& source, int32_t first, int32_t last, uint32_t code, const char* reason ) {
	base::writer text;

	text.add ( "'" ).add ( py_codec_label ( codec ) ).add ( "' codec can't encode " );

	if ( last - first == 1 ) {
		text.add ( "character '" );
		py_char_label ( code, text );
		text.add ( "' in position " ).number ( first );
	} else {
		text.add ( "characters in position " ).number ( first ).letter ( '-' ).number ( last - 1 );
	}

	text.add ( ": " ).add ( reason );
	vm_raise ( m, "UnicodeEncodeError", text.get ( ) );

	if ( m.thrown.ref ) {
		map_put ( *m.memory, *m.thrown.ref, "encoding", make_text ( *m.memory, py_codec_label ( codec ) ) );
		map_put ( *m.memory, *m.thrown.ref, "object", source );
		map_put ( *m.memory, *m.thrown.ref, "start", make_int ( first ) );
		map_put ( *m.memory, *m.thrown.ref, "end", make_int ( last ) );
		map_put ( *m.memory, *m.thrown.ref, "reason", make_text ( *m.memory, reason ) );
	}

	return false;
}

bool script::py_decode_fail ( machine& m, py_codec codec, const char* data, int32_t size, int32_t first, int32_t last, const char* reason ) {
	base::writer text;

	text.add ( "'" ).add ( py_codec_label ( codec ) ).add ( "' codec can't decode " );

	if ( last - first == 1 )
		text.add ( "byte 0x" ).hex ( static_cast < uint8_t > ( data [ first ] ), 2 ).add ( " in position " ).number ( first );
	else
		text.add ( "bytes in position " ).number ( first ).letter ( '-' ).number ( last - 1 );

	text.add ( ": " ).add ( reason );
	vm_raise ( m, "UnicodeDecodeError", text.get ( ) );

	if ( m.thrown.ref ) {
		map_put ( *m.memory, *m.thrown.ref, "encoding", make_text ( *m.memory, py_codec_label ( codec ) ) );
		map_put ( *m.memory, *m.thrown.ref, "object", make_bytes ( *m.memory, data, size, true ) );
		map_put ( *m.memory, *m.thrown.ref, "start", make_int ( first ) );
		map_put ( *m.memory, *m.thrown.ref, "end", make_int ( last ) );
		map_put ( *m.memory, *m.thrown.ref, "reason", make_text ( *m.memory, reason ) );
	}

	return false;
}

void script::py_put_wide ( base::list < char >& out, uint32_t unit, int32_t size, bool big ) {
	for ( int32_t i = 0; i < size; i++ ) {
		int32_t shift = big ? ( size - 1 - i ) * 8 : i * 8;

		out.push ( static_cast < char > ( ( unit >> shift ) & 0xFF ) );
	}
}

bool script::py_encode ( machine& m, const value& source, const char* encoding, const char* errors, base::list < char >& out ) {
	py_codec codec = py_codec::UNKNOWN;
	py_handler handler = py_handler::UNKNOWN;

	if ( !py_codec_check ( m, encoding, errors, codec, handler ) )
		return false;

	const char* text = source.ref->text.get ( );
	int32_t size = source.ref->text.size;
	bool wide = codec == py_codec::UTF16 || codec == py_codec::UTF16_LE || codec == py_codec::UTF16_BE;
	bool widest = codec == py_codec::UTF32 || codec == py_codec::UTF32_LE || codec == py_codec::UTF32_BE;
	bool big = codec == py_codec::UTF16_BE || codec == py_codec::UTF32_BE;

	out.clear ( );

	if ( codec == py_codec::UTF8_SIG ) {
		out.push ( static_cast < char > ( 0xEF ) );
		out.push ( static_cast < char > ( 0xBB ) );
		out.push ( static_cast < char > ( 0xBF ) );
	}

	if ( codec == py_codec::UTF16 )
		py_put_wide ( out, 0xFEFF, 2, false );

	if ( codec == py_codec::UTF32 )
		py_put_wide ( out, 0xFEFF, 4, false );

	int32_t index = 0;

	for ( int32_t at = 0; at < size; index++ ) {
		int32_t used = py_point_length ( text, size, at );
		uint32_t code = py_point_at ( text, size, at );

		if ( codec == py_codec::UTF8 || codec == py_codec::UTF8_SIG ) {
			for ( int32_t i = 0; i < used; i++ )
				out.push ( text [ at + i ] );
		} else if ( wide ) {
			if ( code >= 0x10000 ) {
				py_put_wide ( out, 0xD800 + ( ( code - 0x10000 ) >> 10 ), 2, big );
				py_put_wide ( out, 0xDC00 + ( ( code - 0x10000 ) & 0x3FF ), 2, big );
			} else {
				py_put_wide ( out, code, 2, big );
			}
		} else if ( widest ) {
			py_put_wide ( out, code, 4, big );
		} else {
			uint32_t limit = codec == py_codec::ASCII ? 0x80 : 0x100;
			int32_t mapped = -1;

			if ( code < limit && !( codec == py_codec::CP1252 && code >= 0x80 && code < 0xA0 ) )
				mapped = static_cast < int32_t > ( code );

			for ( int32_t k = 0; codec == py_codec::CP1252 && mapped < 0 && k < 32; k++ )
				if ( py_cp1252_high [ k ] != 0 && py_cp1252_high [ k ] == code )
					mapped = 0x80 + k;

			if ( mapped >= 0 ) {
				out.push ( static_cast < char > ( mapped ) );
			} else {
				int32_t last = index + 1;
				int32_t ahead = at + used;

				while ( ahead < size ) {
					uint32_t next = py_point_at ( text, size, ahead );
					bool fits = next < limit && !( codec == py_codec::CP1252 && next >= 0x80 && next < 0xA0 );

					for ( int32_t k = 0; codec == py_codec::CP1252 && !fits && k < 32; k++ )
						fits = py_cp1252_high [ k ] != 0 && py_cp1252_high [ k ] == next;

					if ( fits )
						break;

					ahead += py_point_length ( text, size, ahead );
					last++;
				}

				if ( handler == py_handler::UNKNOWN ) {
					base::writer message;

					message.add ( "unknown error handler name '" ).add ( errors ).add ( "'" );

					return vm_raise ( m, "LookupError", message.get ( ) );
				}

				if ( handler == py_handler::STRICT )
					return py_encode_fail ( m, codec, source, index, codec == py_codec::CP1252 ? index + 1 : last, code, codec == py_codec::CP1252 ? "character maps to <undefined>" : codec == py_codec::ASCII ? "ordinal not in range(128)" : "ordinal not in range(256)" );

				if ( handler == py_handler::REPLACE ) {
					out.push ( '?' );
				} else if ( handler == py_handler::BACKSLASH || handler == py_handler::XML ) {
					base::writer escape;

					if ( handler == py_handler::XML )
						escape.add ( "&#" ).number ( code ).letter ( ';' );
					else
						py_char_label ( code, escape );

					for ( int32_t i = 0; i < escape.size ( ); i++ )
						out.push ( escape.get ( ) [ i ] );
				}
			}
		}

		at += used;
	}

	return true;
}

bool script::py_decode_utf8 ( machine& m, py_codec codec, py_handler handler, const char* data, int32_t size, base::list < char >& out ) {
	int32_t at = 0;

	if ( codec == py_codec::UTF8_SIG && size >= 3 && static_cast < uint8_t > ( data [ 0 ] ) == 0xEF && static_cast < uint8_t > ( data [ 1 ] ) == 0xBB && static_cast < uint8_t > ( data [ 2 ] ) == 0xBF )
		at = 3;

	while ( at < size ) {
		uint8_t lead = static_cast < uint8_t > ( data [ at ] );

		if ( lead < 0x80 ) {
			out.push ( static_cast < char > ( lead ) );
			at++;
			continue;
		}

		int32_t need = lead >= 0xC2 && lead <= 0xDF ? 1 : lead >= 0xE0 && lead <= 0xEF ? 2 : lead >= 0xF0 && lead <= 0xF4 ? 3 : -1;
		const char* reason = "invalid start byte";
		int32_t good = 0;

		if ( need > 0 ) {
			for ( int32_t k = 1; k <= need; k++ ) {
				if ( at + k >= size ) {
					reason = "unexpected end of data";
					break;
				}

				uint8_t next = static_cast < uint8_t > ( data [ at + k ] );
				uint8_t low = 0x80;
				uint8_t high = 0xBF;

				if ( k == 1 && lead == 0xE0 )
					low = 0xA0;
				else if ( k == 1 && lead == 0xED )
					high = 0x9F;
				else if ( k == 1 && lead == 0xF0 )
					low = 0x90;
				else if ( k == 1 && lead == 0xF4 )
					high = 0x8F;

				if ( next < low || next > high ) {
					reason = "invalid continuation byte";
					break;
				}

				good = k;
			}

			if ( good == need ) {
				for ( int32_t k = 0; k <= need; k++ )
					out.push ( data [ at + k ] );

				at += need + 1;
				continue;
			}
		}

		int32_t last = at + 1 + good;

		if ( handler == py_handler::STRICT || handler == py_handler::UNKNOWN || handler == py_handler::XML ) {
			if ( handler != py_handler::STRICT ) {
				base::writer message;

				message.add ( handler == py_handler::XML ? "don't know how to handle UnicodeDecodeError in error callback" : "unknown error handler" );

				return vm_raise ( m, handler == py_handler::XML ? "TypeError" : "LookupError", message.get ( ) );
			}

			return py_decode_fail ( m, codec, data, size, at, last, reason );
		}

		if ( handler == py_handler::REPLACE ) {
			py_push_code ( 0xFFFD, out );
		} else if ( handler == py_handler::BACKSLASH ) {
			for ( int32_t k = at; k < last; k++ ) {
				base::writer escape;

				py_char_label ( static_cast < uint8_t > ( data [ k ] ), escape );

				for ( int32_t i = 0; i < escape.size ( ); i++ )
					out.push ( escape.get ( ) [ i ] );
			}
		}

		at = last;
	}

	return true;
}

bool script::py_decode ( machine& m, const char* data, int32_t size, const char* encoding, const char* errors, base::list < char >& out ) {
	py_codec codec = py_codec::UNKNOWN;
	py_handler handler = py_handler::UNKNOWN;

	if ( !py_codec_check ( m, encoding, errors, codec, handler ) )
		return false;

	out.clear ( );

	if ( codec == py_codec::UTF8 || codec == py_codec::UTF8_SIG )
		return py_decode_utf8 ( m, codec, handler, data, size, out );

	if ( codec == py_codec::ASCII || codec == py_codec::LATIN1 || codec == py_codec::CP1252 ) {
		for ( int32_t at = 0; at < size; at++ ) {
			uint8_t byte = static_cast < uint8_t > ( data [ at ] );
			uint32_t code = byte;

			if ( codec == py_codec::CP1252 && byte >= 0x80 && byte < 0xA0 )
				code = py_cp1252_high [ byte - 0x80 ];

			if ( ( codec == py_codec::ASCII && byte >= 0x80 ) || code == 0 ) {
				if ( code == 0 && byte == 0 ) {
					out.push ( 0 );
					continue;
				}

				if ( handler == py_handler::STRICT || handler == py_handler::UNKNOWN )
					return handler == py_handler::STRICT ? py_decode_fail ( m, codec, data, size, at, at + 1, codec == py_codec::ASCII ? "ordinal not in range(128)" : "character maps to <undefined>" ) : vm_raise ( m, "LookupError", "unknown error handler" );

				if ( handler == py_handler::REPLACE )
					py_push_code ( 0xFFFD, out );
				else if ( handler == py_handler::BACKSLASH ) {
					base::writer escape;

					py_char_label ( byte, escape );

					for ( int32_t i = 0; i < escape.size ( ); i++ )
						out.push ( escape.get ( ) [ i ] );
				}

				continue;
			}

			py_push_code ( code, out );
		}

		return true;
	}

	int32_t unit = codec == py_codec::UTF16 || codec == py_codec::UTF16_LE || codec == py_codec::UTF16_BE ? 2 : 4;
	bool big = codec == py_codec::UTF16_BE || codec == py_codec::UTF32_BE;
	int32_t at = 0;

	if ( codec == py_codec::UTF16 && size >= 2 ) {
		uint8_t a = static_cast < uint8_t > ( data [ 0 ] );
		uint8_t b = static_cast < uint8_t > ( data [ 1 ] );

		if ( ( a == 0xFF && b == 0xFE ) || ( a == 0xFE && b == 0xFF ) ) {
			big = a == 0xFE;
			at = 2;
		}
	}

	if ( codec == py_codec::UTF32 && size >= 4 ) {
		uint32_t mark = static_cast < uint8_t > ( data [ 0 ] ) | static_cast < uint32_t > ( static_cast < uint8_t > ( data [ 1 ] ) ) << 8 | static_cast < uint32_t > ( static_cast < uint8_t > ( data [ 2 ] ) ) << 16 | static_cast < uint32_t > ( static_cast < uint8_t > ( data [ 3 ] ) ) << 24;

		if ( mark == 0xFEFF || mark == 0xFFFE0000u ) {
			big = mark == 0xFFFE0000u;
			at = 4;
		}
	}

	while ( at < size ) {
		const char* reason = nullptr;
		int32_t last = at + unit;
		uint32_t code = 0;

		if ( at + unit > size ) {
			reason = "truncated data";
			last = size;
		} else {
			for ( int32_t i = 0; i < unit; i++ )
				code |= static_cast < uint32_t > ( static_cast < uint8_t > ( data [ at + i ] ) ) << ( big ? ( unit - 1 - i ) * 8 : i * 8 );

			if ( unit == 2 && code >= 0xD800 && code < 0xDC00 ) {
				if ( at + 4 > size ) {
					reason = "unexpected end of data";
					last = size;
				} else {
					uint32_t low = 0;

					for ( int32_t i = 0; i < 2; i++ )
						low |= static_cast < uint32_t > ( static_cast < uint8_t > ( data [ at + 2 + i ] ) ) << ( big ? ( 1 - i ) * 8 : i * 8 );

					if ( low >= 0xDC00 && low < 0xE000 ) {
						code = 0x10000 + ( ( code - 0xD800 ) << 10 ) + ( low - 0xDC00 );
						last = at + 4;
					} else {
						reason = "illegal UTF-16 surrogate";
					}
				}
			} else if ( unit == 2 && code >= 0xDC00 && code < 0xE000 ) {
				reason = "illegal encoding";
			} else if ( unit == 4 && code > 0x10FFFF ) {
				reason = "code point not in range(0x110000)";
			} else if ( unit == 4 && code >= 0xD800 && code < 0xE000 ) {
				reason = "code point in surrogate code point range(0xd800, 0xe000)";
			}
		}

		if ( reason ) {
			if ( handler == py_handler::STRICT || handler == py_handler::UNKNOWN )
				return handler == py_handler::STRICT ? py_decode_fail ( m, codec, data, size, at, last, reason ) : vm_raise ( m, "LookupError", "unknown error handler" );

			if ( handler == py_handler::REPLACE )
				py_push_code ( 0xFFFD, out );

			at = last;
			continue;
		}

		py_push_code ( code, out );
		at = last;
	}

	return true;
}