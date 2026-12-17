#include "script/js_typed/js_typed.h"
#include "script/js_builtins/js_builtins.h"
#include "script/js_bigint/js_bigint.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

int32_t script::js_typed_size ( int32_t kind ) {
	const int32_t sizes [ 11 ] = { 1, 1, 1, 2, 2, 4, 4, 4, 8, 8, 8 };

	return kind >= 0 && kind < 11 ? sizes [ kind ] : 1;
}

bool script::js_is_view ( const value& one ) {
	return one.type == kind::MAP && one.ref && one.ref->role == js_role_view;
}

bool script::js_is_buffer ( const value& one ) {
	return one.type == kind::MAP && one.ref && one.ref->role == js_role_buffer;
}

script::value script::js_buffer_make ( machine& m, int64_t size, const value& prototype ) {
	value made = make_map ( *m.memory );
	base::list < char > zeros;

	for ( int64_t i = 0; i < size; i++ )
		zeros.push ( 0 );

	made.ref->role = js_role_buffer;
	made.ref->text = base::text ( size > 0 ? zeros.data ( ) : "", static_cast < int32_t > ( size ) );

	if ( prototype.type == kind::MAP )
		made.ref->held = prototype;

	return made;
}

script::value script::js_view_make ( machine& m, int32_t kind, const value& buffer, int64_t offset, int64_t length, const value& prototype ) {
	value made = make_map ( *m.memory );

	made.ref->role = js_role_view;
	map_put ( *m.memory, *made.ref, "\x01#buffer", buffer );
	map_put ( *m.memory, *made.ref, "\x01#offset", make_int ( offset ) );
	map_put ( *m.memory, *made.ref, "\x01#length", make_int ( length ) );
	map_put ( *m.memory, *made.ref, "\x01#kind", make_int ( kind ) );

	if ( prototype.type == kind::MAP )
		made.ref->held = prototype;

	return made;
}

bool script::js_view_fields ( const value& view, value& buffer, int64_t& offset, int64_t& length, int32_t& kind ) {
	if ( !js_is_view ( view ) )
		return false;

	buffer = map_get ( *view.ref, "\x01#buffer" );
	offset = map_get ( *view.ref, "\x01#offset" ).whole;
	length = map_get ( *view.ref, "\x01#length" ).whole;
	kind = static_cast < int32_t > ( map_get ( *view.ref, "\x01#kind" ).whole );

	return js_is_buffer ( buffer );
}

script::value script::js_bytes_read ( heap& memory, const char* bytes, int32_t kind, bool little ) {
	int32_t size = js_typed_size ( kind );
	uint64_t bits = 0;

	for ( int32_t i = 0; i < size; i++ ) {
		uint64_t one = static_cast < uint8_t > ( bytes [ little ? size - 1 - i : i ] );

		bits = ( bits << 8 ) | one;
	}

	if ( kind == js_big_int64 || kind == js_big_uint64 )
		return js_big_from_bits ( memory, bits, kind == js_big_int64 );

	if ( kind == 7 ) {
		uint32_t narrow = static_cast < uint32_t > ( bits );
		float made = 0.0f;

		base::copy ( &made, &narrow, 4 );

		return js_number_value ( static_cast < double > ( made ) );
	}

	if ( kind == 8 ) {
		double made = 0.0;

		base::copy ( &made, &bits, 8 );

		return js_number_value ( made );
	}

	if ( kind == 0 )
		return make_int ( static_cast < int8_t > ( bits ) );

	if ( kind == 3 )
		return make_int ( static_cast < int16_t > ( bits ) );

	if ( kind == 5 )
		return make_int ( static_cast < int32_t > ( bits ) );

	return make_int ( static_cast < int64_t > ( bits ) );
}

void script::js_bytes_write ( char* bytes, int32_t kind, double number, bool little ) {
	int32_t size = js_typed_size ( kind );
	uint64_t bits = 0;

	if ( kind == 7 ) {
		float narrow = static_cast < float > ( number );
		uint32_t raw = 0;

		base::copy ( &raw, &narrow, 4 );
		bits = raw;
	} else if ( kind == 8 ) {
		base::copy ( &bits, &number, 8 );
	} else if ( kind == 2 ) {
		double made = number != number || number <= 0.0 ? 0.0 : number >= 255.0 ? 255.0 : number;
		double low = base::floor_wide ( made );
		double rest = made - low;

		if ( rest > 0.5 || ( rest == 0.5 && static_cast < int64_t > ( low ) % 2 == 1 ) )
			low += 1.0;

		bits = static_cast < uint64_t > ( low );
	} else {
		bool finite = number == number && number < 1.0e308 && number > -1.0e308;
		double whole = !finite ? 0.0 : number < 0.0 ? -base::floor_wide ( -number ) : base::floor_wide ( number );
		double span = 4294967296.0;
		double wrapped = whole - base::floor_wide ( whole / span ) * span;

		bits = static_cast < uint64_t > ( wrapped );
	}

	js_bytes_write_bits ( bytes, size, bits, little );
}

void script::js_bytes_write_bits ( char* bytes, int32_t size, uint64_t bits, bool little ) {
	for ( int32_t i = 0; i < size; i++ ) {
		int32_t shift = 8 * ( little ? i : size - 1 - i );

		bytes [ i ] = static_cast < char > ( ( bits >> shift ) & 0xffu );
	}
}

bool script::js_typed_store ( machine& m, char* bytes, int32_t kind, const value& item, bool little ) {
	bool bigint = item.type == kind::BIG || ( item.type == kind::INT && item.flag );

	if ( kind != js_big_int64 && kind != js_big_uint64 ) {
		if ( bigint )
			return vm_raise ( m, "TypeError", "Cannot convert a BigInt value to a number" );

		js_bytes_write ( bytes, kind, js_number ( item ), little );

		return true;
	}

	value big = item;

	if ( !bigint ) {
		if ( item.type != kind::TEXT && item.type != kind::BOOL ) {
			base::writer text;

			text.add ( "Cannot convert " );
			js_string ( m, item, text );
			text.add ( " to a BigInt" );

			return vm_raise ( m, "TypeError", text.get ( ) );
		}

		if ( !js_big_from ( m, item, big ) )
			return false;
	}

	js_bytes_write_bits ( bytes, 8, js_big_bits ( big ), little );

	return true;
}

bool script::js_view_index ( const value& key, int64_t& index ) {
	index = -1;

	if ( key.type == kind::INT ) {
		index = key.whole;

		return true;
	}

	if ( key.type == kind::REAL ) {
		if ( key.real == base::floor_wide ( key.real ) && key.real >= 0.0 && key.real < 9.0e15 )
			index = static_cast < int64_t > ( key.real );

		return true;
	}

	if ( key.type != kind::TEXT || !key.ref->text.get ( ) || key.ref->text.size == 0 )
		return false;

	const char* text = key.ref->text.get ( );
	int64_t place = 0;

	if ( !base::parse_whole ( text, place ) )
		return false;

	if ( ( text [ 0 ] == '0' && key.ref->text.size > 1 ) || text [ 0 ] == '+' || ( text [ 0 ] == '-' && text [ 1 ] == '0' ) )
		return false;

	index = place;

	return true;
}

bool script::js_view_get ( machine& m, const value& view, int64_t index, value& out ) {
	value buffer;
	int64_t offset = 0;
	int64_t length = 0;
	int32_t kind = 0;

	out = make_undefined ( );

	if ( !js_view_fields ( view, buffer, offset, length, kind ) || kind == js_data_view || index < 0 || index >= length )
		return true;

	int64_t at = offset + index * js_typed_size ( kind );

	if ( at + js_typed_size ( kind ) > buffer.ref->text.size )
		return true;

	out = js_bytes_read ( *m.memory, buffer.ref->text.chars + at, kind, true );

	return true;
}

bool script::js_view_set ( machine& m, const value& view, int64_t index, const value& item ) {
	value buffer;
	int64_t offset = 0;
	int64_t length = 0;
	int32_t kind = 0;

	if ( !js_view_fields ( view, buffer, offset, length, kind ) || kind == js_data_view || index < 0 || index >= length )
		return true;

	int64_t at = offset + index * js_typed_size ( kind );

	if ( at + js_typed_size ( kind ) > buffer.ref->text.size )
		return true;

	return js_typed_store ( m, buffer.ref->text.chars + at, kind, item, true );
}

bool script::js_typed_call ( machine& m, js which, value* args, int32_t count, value& out ) {
	value first = count > 0 ? args [ 0 ] : make_undefined ( );
	value second = count > 1 ? args [ 1 ] : make_undefined ( );
	value third = count > 2 ? args [ 2 ] : make_undefined ( );
	value fourth = count > 3 ? args [ 3 ] : make_undefined ( );
	value fifth = count > 4 ? args [ 4 ] : make_undefined ( );
	value buffer;
	int64_t offset = 0;
	int64_t length = 0;
	int32_t kind = 0;

	out = make_undefined ( );

	switch ( which ) {
		case js::BUFFER_MAKE: {
			double size = js_number ( first );

			if ( size != size )
				size = 0.0;

			if ( size < 0.0 || size > 1.0e9 )
				return vm_raise ( m, "RangeError", "Array buffer allocation failed" );

			out = js_buffer_make ( m, static_cast < int64_t > ( size ), second );
			return true;
		}
		case js::BUFFER_SIZE:
			out = make_int ( js_is_buffer ( first ) ? first.ref->text.size : 0 );
			return true;
		case js::BUFFER_COPY: {
			if ( !js_is_buffer ( first ) || !js_is_buffer ( third ) )
				return true;

			int64_t from = static_cast < int64_t > ( js_number ( second ) );
			int64_t to = static_cast < int64_t > ( js_number ( fourth ) );
			int64_t moved = static_cast < int64_t > ( js_number ( fifth ) );
			base::list < char > held;

			for ( int64_t i = 0; i < moved && from + i < first.ref->text.size; i++ )
				held.push ( first.ref->text.chars [ from + i ] );

			for ( int32_t i = 0; i < held.count ( ) && to + i < third.ref->text.size; i++ )
				third.ref->text.chars [ to + i ] = held [ i ];

			return true;
		}
		case js::VIEW_MAKE:
			out = js_view_make ( m, js_int32 ( first ), second, static_cast < int64_t > ( js_number ( third ) ), static_cast < int64_t > ( js_number ( fourth ) ), fifth );
			return true;
		case js::VIEW_INFO:
			out = make_none ( );

			if ( js_view_fields ( first, buffer, offset, length, kind ) ) {
				out = make_list ( *m.memory );
				out.ref->items.push ( make_int ( kind ) );
				out.ref->items.push ( buffer );
				out.ref->items.push ( make_int ( offset ) );
				out.ref->items.push ( make_int ( length ) );
			}

			return true;
		case js::TYPED_READ:
		case js::TYPED_WRITE: {
			if ( !js_view_fields ( first, buffer, offset, length, kind ) )
				return vm_raise ( m, "TypeError", "Receiver is not a DataView" );

			double place = js_number ( second );
			int32_t wanted = js_int32 ( third );
			int64_t at = place != place ? 0 : static_cast < int64_t > ( place );
			int64_t span = kind == js_data_view ? length : length * js_typed_size ( kind );

			if ( at < 0 || at + js_typed_size ( wanted ) > span || offset + at + js_typed_size ( wanted ) > buffer.ref->text.size )
				return vm_raise ( m, "RangeError", "Offset is outside the bounds of the DataView" );

			char* bytes = buffer.ref->text.chars + offset + at;

			if ( which == js::TYPED_READ ) {
				out = js_bytes_read ( *m.memory, bytes, wanted, js_truthy ( fourth ) );

				return true;
			}

			return js_typed_store ( m, bytes, wanted, fourth, js_truthy ( fifth ) );
		}
		case js::TEXT_BUFFER: {
			value text = js_text ( m, first );

			out = js_buffer_make ( m, text.ref->text.size, second );

			for ( int32_t i = 0; i < text.ref->text.size; i++ )
				out.ref->text.chars [ i ] = text.ref->text.chars [ i ];

			return true;
		}
		case js::BYTES_TEXT: {
			const char* bytes = nullptr;
			int64_t size = 0;

			if ( js_is_buffer ( first ) ) {
				bytes = first.ref->text.chars;
				size = first.ref->text.size;
			} else if ( js_view_fields ( first, buffer, offset, length, kind ) ) {
				bytes = buffer.ref->text.chars + offset;
				size = kind == js_data_view ? length : length * js_typed_size ( kind );
			}

			base::writer made;
			int64_t start = size >= 3 && static_cast < uint8_t > ( bytes [ 0 ] ) == 0xef && static_cast < uint8_t > ( bytes [ 1 ] ) == 0xbb && static_cast < uint8_t > ( bytes [ 2 ] ) == 0xbf ? 3 : 0;

			for ( int64_t i = start; i < size; ) {
				uint8_t lead = static_cast < uint8_t > ( bytes [ i ] );
				int32_t more = lead < 0x80 ? 0 : ( lead & 0xe0 ) == 0xc0 && lead >= 0xc2 ? 1 : ( lead & 0xf0 ) == 0xe0 ? 2 : ( lead & 0xf8 ) == 0xf0 && lead <= 0xf4 ? 3 : -1;
				bool good = more >= 0 && i + more < size;

				for ( int32_t k = 1; good && k <= more; k++ )
					good = ( static_cast < uint8_t > ( bytes [ i + k ] ) & 0xc0 ) == 0x80;

				if ( good && more == 2 && lead == 0xed && static_cast < uint8_t > ( bytes [ i + 1 ] ) >= 0xa0 )
					good = false;

				if ( good ) {
					made.add ( bytes + i, more + 1 );
					i += more + 1;
				} else {
					made.add ( "\xef\xbf\xbd" );
					i++;
				}
			}

			out = make_text ( *m.memory, made.size ( ) ? made.get ( ) : "", made.size ( ) );
			return true;
		}
		default:
			return true;
	}
}

void script::js_buffer_write_contents ( const value& buffer, base::writer& out ) {
	const char* digits = "0123456789abcdef";

	out.letter ( '<' );

	for ( int32_t i = 0; i < buffer.ref->text.size && i < 50; i++ ) {
		uint8_t one = static_cast < uint8_t > ( buffer.ref->text.chars [ i ] );

		if ( i > 0 )
			out.letter ( ' ' );

		out.letter ( digits [ one >> 4 ] ).letter ( digits [ one & 15 ] );
	}

	if ( buffer.ref->text.size > 50 )
		out.add ( " ... " ).number ( buffer.ref->text.size - 50 ).add ( " more bytes" );

	out.letter ( '>' );
}