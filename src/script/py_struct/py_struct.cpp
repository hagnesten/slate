#include "script/py_struct/py_struct.h"
#include "script/py_numbers/py_numbers.h"
#include "base/bigint/bigint.h"
#include "base/writer/writer.h"

bool script::py_struct_parse ( const char* text, int32_t length, py_struct_layout& out, const char*& problem ) {
	int32_t at = 0;
	int64_t offset = 0;

	out.little = true;
	out.native = true;
	out.items.clear ( );
	out.wanted = 0;

	if ( length > 0 && ( text [ 0 ] == '@' || text [ 0 ] == '=' || text [ 0 ] == '<' || text [ 0 ] == '>' || text [ 0 ] == '!' ) ) {
		out.native = text [ 0 ] == '@';
		out.little = text [ 0 ] != '>' && text [ 0 ] != '!';
		at = 1;
	}

	while ( at < length ) {
		char code = text [ at ];

		if ( code == ' ' || code == '\t' || code == '\n' || code == '\r' || code == 0x0B || code == 0x0C ) {
			at++;
			continue;
		}

		py_struct_item item;

		if ( code >= '0' && code <= '9' ) {
			item.count = 0;

			while ( at < length && text [ at ] >= '0' && text [ at ] <= '9' ) {
				item.count = item.count * 10 + ( text [ at ] - '0' );
				at++;
			}

			if ( at >= length ) {
				problem = "repeat count given without format specifier";

				return false;
			}

			code = text [ at ];
		}

		int32_t size = 0;

		switch ( code ) {
			case 'x':
			case 'c':
			case 'b':
			case 'B':
			case '?':
			case 's':
			case 'p':
				size = 1;
				break;
			case 'h':
			case 'H':
			case 'e':
				size = 2;
				break;
			case 'i':
			case 'I':
			case 'f':
				size = 4;
				break;
			case 'l':
			case 'L':
				size = out.native ? static_cast < int32_t > ( sizeof ( long ) ) : 4;
				break;
			case 'q':
			case 'Q':
			case 'd':
				size = 8;
				break;
			case 'n':
			case 'N':
			case 'P':
				size = out.native ? static_cast < int32_t > ( sizeof ( void* ) ) : 0;
				break;
			default:
				break;
		}

		if ( size == 0 ) {
			problem = "bad char in struct format";

			return false;
		}

		bool simple = code == 'x' || code == 'c' || code == 'b' || code == 'B' || code == '?' || code == 's' || code == 'p';

		item.code = code;
		item.size = size;
		item.align = out.native && !simple ? size : 1;

		if ( item.align > 1 )
			offset = ( offset + item.align - 1 ) / item.align * item.align;

		offset += code == 's' || code == 'p' ? item.count : item.count * size;
		out.wanted += code == 'x' ? 0 : code == 's' || code == 'p' ? 1 : item.count;
		out.items.push ( item );
		at++;
	}

	out.size = offset;

	return true;
}

bool script::py_struct_fail ( machine& m, const char* message, value& out ) {
	out = make_list ( *m.memory );
	out.ref->frozen = true;
	out.ref->items.push ( make_bool ( false ) );
	out.ref->items.push ( make_text ( *m.memory, message ) );

	return true;
}

void script::py_struct_put ( base::list < char >& out, int64_t at, uint64_t bits, int32_t size, bool little ) {
	for ( int32_t i = 0; i < size; i++ ) {
		int32_t shift = little ? i * 8 : ( size - 1 - i ) * 8;

		out [ static_cast < int32_t > ( at + i ) ] = static_cast < char > ( ( bits >> shift ) & 0xFF );
	}
}

uint64_t script::py_struct_get ( const char* data, int64_t at, int32_t size, bool little ) {
	uint64_t made = 0;

	for ( int32_t i = 0; i < size; i++ ) {
		int32_t shift = little ? i * 8 : ( size - 1 - i ) * 8;

		made |= static_cast < uint64_t > ( static_cast < uint8_t > ( data [ at + i ] ) ) << shift;
	}

	return made;
}

uint16_t script::py_half_from ( double value, bool& overflow ) {
	uint16_t sign = value < 0.0 || ( value == 0.0 && 1.0 / value < 0.0 ) ? 1 : 0;
	double size = value < 0.0 ? -value : value;

	overflow = false;

	if ( value != value )
		return static_cast < uint16_t > ( sign << 15 | 0x7E00 );

	if ( !py_finite ( value ) )
		return static_cast < uint16_t > ( sign << 15 | 0x7C00 );

	if ( size == 0.0 )
		return static_cast < uint16_t > ( sign << 15 );

	int64_t exponent = 0;
	double part = py_frexp ( size, exponent ) * 2.0;

	exponent--;

	if ( exponent >= 16 ) {
		overflow = true;

		return 0;
	}

	if ( exponent < -25 ) {
		part = 0.0;
		exponent = 0;
	} else if ( exponent < -14 ) {
		part = part * py_power_of_two ( 14 + exponent );
		exponent = 0;
	} else {
		exponent += 15;
		part -= 1.0;
	}

	part *= 1024.0;

	uint32_t bits = static_cast < uint32_t > ( part );
	double rest = part - static_cast < double > ( bits );

	if ( rest > 0.5 || ( rest == 0.5 && ( bits & 1 ) ) ) {
		bits++;

		if ( bits == 1024 ) {
			bits = 0;
			exponent++;

			if ( exponent == 31 ) {
				overflow = true;

				return 0;
			}
		}
	}

	return static_cast < uint16_t > ( sign << 15 | static_cast < uint32_t > ( exponent ) << 10 | bits );
}

double script::py_half_to ( uint16_t bits ) {
	double sign = ( bits >> 15 ) ? -1.0 : 1.0;
	int32_t exponent = ( bits >> 10 ) & 0x1F;
	int32_t fraction = bits & 0x3FF;

	if ( exponent == 0 )
		return sign * static_cast < double > ( fraction ) * py_power_of_two ( -24 );

	if ( exponent == 31 ) {
		double zero = 0.0;

		return fraction ? zero / zero : sign * 1.0e308 * 10.0;
	}

	return sign * ( 1.0 + static_cast < double > ( fraction ) / 1024.0 ) * py_power_of_two ( exponent - 15 );
}

bool script::py_struct_pack ( machine& m, const py_struct_layout& layout, const value& args, base::list < char >& out, value& failure ) {
	int32_t given = args.ref->items.count ( );
	int64_t offset = 0;
	int32_t next = 0;

	failure = make_none ( );

	if ( given != layout.wanted ) {
		base::writer text;

		text.add ( "pack expected " ).number ( layout.wanted ).add ( " items for packing (got " ).number ( given ).add ( ")" );

		return py_struct_fail ( m, text.get ( ), failure );
	}

	out.clear ( );

	for ( int64_t i = 0; i < layout.size; i++ )
		out.push ( 0 );

	for ( const py_struct_item& item : layout.items ) {
		if ( item.align > 1 )
			offset = ( offset + item.align - 1 ) / item.align * item.align;

		if ( item.code == 'x' ) {
			offset += item.count;
			continue;
		}

		if ( item.code == 's' || item.code == 'p' ) {
			const value& one = args.ref->items [ next++ ];

			if ( one.type != kind::BYTES ) {
				base::writer text;

				text.add ( "argument for '" ).letter ( item.code ).add ( "' must be a bytes object" );

				return py_struct_fail ( m, text.get ( ), failure );
			}

			int64_t room = item.code == 'p' ? ( item.count > 0 ? item.count - 1 : 0 ) : item.count;
			int64_t used = one.ref->text.size < room ? one.ref->text.size : room;

			if ( item.code == 'p' && used > 255 )
				used = 255;

			if ( item.code == 'p' && item.count > 0 )
				out [ static_cast < int32_t > ( offset ) ] = static_cast < char > ( used );

			for ( int64_t k = 0; k < used; k++ )
				out [ static_cast < int32_t > ( offset + ( item.code == 'p' ? 1 : 0 ) + k ) ] = one.ref->text.chars [ k ];

			offset += item.count;
			continue;
		}

		for ( int64_t k = 0; k < item.count; k++ ) {
			const value& one = args.ref->items [ next++ ];

			if ( item.code == 'c' ) {
				if ( one.type != kind::BYTES || one.ref->text.size != 1 )
					return py_struct_fail ( m, "char format requires a bytes object of length 1", failure );

				out [ static_cast < int32_t > ( offset ) ] = one.ref->text.chars [ 0 ];
			} else if ( item.code == '?' ) {
				out [ static_cast < int32_t > ( offset ) ] = truthy ( one ) ? 1 : 0;
			} else if ( item.code == 'e' || item.code == 'f' || item.code == 'd' ) {
				double real = 0.0;

				if ( one.type != kind::REAL && one.type != kind::INT && one.type != kind::BOOL && one.type != kind::BIG && one.type != kind::INSTANCE )
					return py_struct_fail ( m, "required argument is not a float", failure );

				if ( !py_real_arg ( m, one, real ) )
					return false;

				uint64_t bits = 0;

				if ( item.code == 'd' ) {
					__builtin_memcpy ( &bits, &real, 8 );
				} else if ( item.code == 'f' ) {
					float narrow = static_cast < float > ( real );
					uint32_t small = 0;

					if ( py_finite ( real ) && !py_finite ( static_cast < double > ( narrow ) ) )
						return vm_raise ( m, "OverflowError", "float too large to pack with f format" );

					__builtin_memcpy ( &small, &narrow, 4 );
					bits = small;
				} else {
					bool overflow = false;

					bits = py_half_from ( real, overflow );

					if ( overflow )
						return vm_raise ( m, "OverflowError", "float too large to pack with e format" );
				}

				py_struct_put ( out, offset, bits, item.size, layout.little );
			} else {
				value whole;

				if ( one.type == kind::BOOL ) {
					whole = make_int ( one.flag ? 1 : 0 );
				} else if ( one.type == kind::INT || one.type == kind::BIG ) {
					whole = one;
				} else if ( one.type == kind::INSTANCE ) {
					if ( !py_whole_arg ( m, one, whole ) ) {
						m.failed = false;

						return py_struct_fail ( m, "required argument is not an integer", failure );
					}
				} else {
					return py_struct_fail ( m, "required argument is not an integer", failure );
				}

				bool signed_kind = item.code == 'b' || item.code == 'h' || item.code == 'i' || item.code == 'l' || item.code == 'q' || item.code == 'n';
				int32_t bits_count = item.size * 8;
				bool fits = false;
				uint64_t bits = 0;

				if ( whole.type == kind::INT ) {
					int64_t number = whole.whole;

					if ( signed_kind )
						fits = bits_count == 64 || ( number >= -( 1ll << ( bits_count - 1 ) ) && number < ( 1ll << ( bits_count - 1 ) ) );
					else
						fits = number >= 0 && ( bits_count == 64 || number < ( 1ll << bits_count ) );

					bits = static_cast < uint64_t > ( number );
				} else if ( !signed_kind && !whole.flag && base::big_bit_length ( whole.ref->digits ) <= bits_count ) {
					fits = true;
					bits = ( whole.ref->digits.count ( ) > 0 ? whole.ref->digits [ 0 ] : 0u ) | static_cast < uint64_t > ( whole.ref->digits.count ( ) > 1 ? whole.ref->digits [ 1 ] : 0u ) << 32;
				}

				if ( !fits ) {
					base::writer text;

					text.add ( "'" ).letter ( item.code ).add ( "' format requires " );

					if ( signed_kind ) {
						if ( bits_count == 64 )
							text.add ( "-9223372036854775808 <= number <= 9223372036854775807" );
						else
							text.number ( -( 1ll << ( bits_count - 1 ) ) ).add ( " <= number <= " ).number ( ( 1ll << ( bits_count - 1 ) ) - 1 );
					} else {
						text.add ( "0 <= number <= " );

						if ( bits_count == 64 )
							text.add ( "18446744073709551615" );
						else
							text.number ( ( 1ll << bits_count ) - 1 );
					}

					return py_struct_fail ( m, text.get ( ), failure );
				}

				py_struct_put ( out, offset, bits, item.size, layout.little );
			}

			offset += item.size;
		}
	}

	return true;
}

bool script::py_struct_unpack ( machine& m, const py_struct_layout& layout, const char* data, value& out ) {
	int64_t offset = 0;

	out = make_list ( *m.memory );
	out.ref->frozen = true;

	for ( const py_struct_item& item : layout.items ) {
		if ( item.align > 1 )
			offset = ( offset + item.align - 1 ) / item.align * item.align;

		if ( item.code == 'x' ) {
			offset += item.count;
			continue;
		}

		if ( item.code == 's' || item.code == 'p' ) {
			int64_t used = item.count;
			int64_t start = offset;

			if ( item.code == 'p' ) {
				used = item.count > 0 ? static_cast < uint8_t > ( data [ offset ] ) : 0;
				used = used < item.count - 1 ? used : item.count - 1;
				used = used < 0 ? 0 : used;
				start = offset + 1;
			}

			out.ref->items.push ( make_bytes ( *m.memory, data + start, static_cast < int32_t > ( used ), true ) );
			offset += item.count;
			continue;
		}

		for ( int64_t k = 0; k < item.count; k++ ) {
			uint64_t bits = py_struct_get ( data, offset, item.size, layout.little );

			if ( item.code == 'c' ) {
				out.ref->items.push ( make_bytes ( *m.memory, data + offset, 1, true ) );
			} else if ( item.code == '?' ) {
				out.ref->items.push ( make_bool ( bits != 0 ) );
			} else if ( item.code == 'd' ) {
				double real = 0.0;

				__builtin_memcpy ( &real, &bits, 8 );
				out.ref->items.push ( make_real ( real ) );
			} else if ( item.code == 'f' ) {
				uint32_t small = static_cast < uint32_t > ( bits );
				float narrow = 0.0f;

				__builtin_memcpy ( &narrow, &small, 4 );
				out.ref->items.push ( make_real ( static_cast < double > ( narrow ) ) );
			} else if ( item.code == 'e' ) {
				out.ref->items.push ( make_real ( py_half_to ( static_cast < uint16_t > ( bits ) ) ) );
			} else {
				bool signed_kind = item.code == 'b' || item.code == 'h' || item.code == 'i' || item.code == 'l' || item.code == 'q' || item.code == 'n';
				int32_t bits_count = item.size * 8;

				if ( signed_kind && bits_count < 64 && ( bits >> ( bits_count - 1 ) ) & 1 ) {
					out.ref->items.push ( make_int ( static_cast < int64_t > ( bits ) - ( 1ll << bits_count ) ) );
				} else if ( !signed_kind && bits_count == 64 && ( bits >> 63 ) ) {
					base::limbs digits;

					digits.push ( static_cast < uint32_t > ( bits ) );
					digits.push ( static_cast < uint32_t > ( bits >> 32 ) );
					out.ref->items.push ( make_big ( *m.memory, false, digits ) );
				} else {
					out.ref->items.push ( make_int ( static_cast < int64_t > ( bits ) ) );
				}
			}

			offset += item.size;
		}
	}

	return true;
}

bool script::py_struct_call ( machine& m, py_args& given, value& out ) {
	if ( given.count < 2 || given.items [ 0 ].type != kind::INT || given.items [ 1 ].type != kind::TEXT )
		return vm_raise ( m, "TypeError", "struct needs an operation and a format" );

	int64_t operation = given.items [ 0 ].whole;
	const value& format = given.items [ 1 ];
	py_struct_layout layout;
	const char* problem = nullptr;

	if ( !py_struct_parse ( format.ref->text.chars, format.ref->text.size, layout, problem ) )
		return py_struct_fail ( m, problem, out );

	value made;

	if ( operation == 0 ) {
		made = make_int ( layout.size );
	} else if ( operation == 1 || operation == 3 ) {
		base::list < char > data;
		value failure;
		const value& args = given.items [ operation == 1 ? 2 : 4 ];

		if ( !py_struct_pack ( m, layout, args, data, failure ) )
			return false;

		if ( failure.type != kind::NONE ) {
			out = failure;

			return true;
		}

		if ( operation == 3 ) {
			value& target = given.items [ 2 ];
			int64_t at = given.items [ 3 ].type == kind::INT ? given.items [ 3 ].whole : 0;
			int64_t room = target.ref->text.size;

			if ( target.type != kind::BYTES || target.ref->frozen )
				return vm_raise ( m, "TypeError", "argument must be read-write bytes-like object, not bytes" );

			if ( at < 0 )
				at += room;

			if ( at < 0 || at + layout.size > room ) {
				base::writer text;

				if ( at < 0 )
					text.add ( "offset " ).number ( given.items [ 3 ].whole ).add ( " out of range for " ).number ( room ).add ( "-byte buffer" );
				else
					text.add ( "pack_into requires a buffer of at least " ).number ( at + layout.size ).add ( " bytes for packing " ).number ( layout.size ).add ( " bytes at offset " ).number ( at ).add ( " (actual buffer size is " ).number ( room ).add ( ")" );

				return py_struct_fail ( m, text.get ( ), out );
			}

			for ( int32_t i = 0; i < data.count ( ); i++ )
				target.ref->text.chars [ at + i ] = data [ i ];

			made = make_none ( );
		} else {
			made = make_bytes ( *m.memory, data.data ( ), data.count ( ), true );
		}
	} else {
		const value& source = given.items [ 2 ];
		int64_t at = given.count > 3 && given.items [ 3 ].type == kind::INT ? given.items [ 3 ].whole : 0;
		bool exact = given.count > 4 && truthy ( given.items [ 4 ] );

		if ( source.type != kind::BYTES ) {
			base::writer text;

			text.add ( "a bytes-like object is required, not '" ).add ( type_name_in ( source, style::PYTHON ) ).add ( "'" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		int64_t room = source.ref->text.size;

		if ( at < 0 )
			at += room;

		if ( exact && room != layout.size ) {
			base::writer text;

			text.add ( "unpack requires a buffer of " ).number ( layout.size ).add ( " bytes" );

			return py_struct_fail ( m, text.get ( ), out );
		}

		if ( !exact && ( at < 0 || at + layout.size > room ) ) {
			base::writer text;

			if ( at < 0 )
				text.add ( "offset " ).number ( given.items [ 3 ].whole ).add ( " out of range for " ).number ( room ).add ( "-byte buffer" );
			else
				text.add ( "unpack_from requires a buffer of at least " ).number ( at + layout.size ).add ( " bytes for unpacking " ).number ( layout.size ).add ( " bytes at offset " ).number ( at ).add ( " (actual buffer size is " ).number ( room ).add ( ")" );

			return py_struct_fail ( m, text.get ( ), out );
		}

		if ( !py_struct_unpack ( m, layout, source.ref->text.chars + at, made ) )
			return false;
	}

	out = make_list ( *m.memory );
	out.ref->frozen = true;
	out.ref->items.push ( make_bool ( true ) );
	out.ref->items.push ( made );

	return true;
}