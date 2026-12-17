#include "plugins/plugin_exports/plugin_exports.h"
#include "host/files/files.h"
#include "base/bytes/bytes.h"
#include "base/memory/memory.h"
#include "base/strings/strings.h"

bool plugins::exports_read ( const char* path, library_facts& out ) {
	base::list < uint8_t > head;

	out = library_facts { };

	if ( !path || !host::file_exists ( path ) )
		return false;

	host::read_part ( path, 0, exports_head_bytes, head );

	if ( head.empty ( ) )
		return false;

	out.known = true;

	if ( head.count ( ) < 64 )
		return true;

	if ( head [ 0 ] == 'M' && head [ 1 ] == 'Z' )
		return exports_pe ( path, head, out );

	if ( head [ 0 ] == 0x7F && head [ 1 ] == 'E' && head [ 2 ] == 'L' && head [ 3 ] == 'F' )
		return exports_elf ( path, head, out );

	uint32_t magic = base::bytes_le32 ( head.data ( ) );

	if ( magic == 0xFEEDFACFu || magic == 0xCAFEBABEu || magic == 0xBEBAFECAu ) {
		out.known = false;

		return false;
	}

	return true;
}

bool plugins::exports_part ( const char* path, int64_t at, int64_t size, base::list < uint8_t >& out ) {
	out.clear ( );

	if ( at < 0 || size <= 0 || size > exports_most_bytes )
		return false;

	host::read_part ( path, at, static_cast < int32_t > ( size ), out );

	return out.count ( ) == size;
}

bool plugins::exports_name_at ( const base::list < uint8_t >& names, int64_t at, const char* wanted ) {
	int32_t size = base::length ( wanted );

	if ( at < 0 || at + size >= names.count ( ) )
		return false;

	return base::same ( names.data ( ) + at, wanted, static_cast < size_t > ( size ) ) && names [ static_cast < int32_t > ( at + size ) ] == 0;
}

int64_t plugins::exports_pe_place ( const base::list < uint8_t >& head, uint32_t sections, uint32_t count, uint32_t address ) {
	for ( uint32_t i = 0; i < count; i++ ) {
		const uint8_t* one = head.data ( ) + sections + i * 40;
		uint32_t virtual_size = base::bytes_le32 ( one + 8 );
		uint32_t start = base::bytes_le32 ( one + 12 );
		uint32_t raw_size = base::bytes_le32 ( one + 16 );
		uint32_t raw = base::bytes_le32 ( one + 20 );
		uint32_t span = virtual_size > raw_size ? virtual_size : raw_size;

		if ( address >= start && address - start < span && address - start < raw_size )
			return static_cast < int64_t > ( raw ) + ( address - start );
	}

	return -1;
}

bool plugins::exports_pe ( const char* path, const base::list < uint8_t >& head, library_facts& out ) {
	uint32_t pe = base::bytes_le32 ( head.data ( ) + 60 );

	if ( pe < 64 || static_cast < int64_t > ( pe ) + 24 > head.count ( ) || !base::same ( head.data ( ) + pe, "PE\0\0", 4 ) )
		return true;

	const uint8_t* file = head.data ( ) + pe + 4;
	uint32_t count = base::bytes_le16 ( file + 2 );
	uint32_t optional = pe + 24;
	uint32_t optional_size = base::bytes_le16 ( file + 16 );
	uint32_t sections = optional + optional_size;
	int64_t needed = static_cast < int64_t > ( sections ) + static_cast < int64_t > ( count ) * 40;

	out.machine = base::bytes_le16 ( file );
	out.library = ( base::bytes_le16 ( file + 18 ) & 0x2000 ) != 0;
#if defined ( __aarch64__ ) || defined ( _M_ARM64 )
	out.fits = out.machine == 0xAA64;
#else
	out.fits = out.machine == 0x8664;
#endif

	if ( !out.library || !out.fits || optional_size < 2 )
		return true;

	base::list < uint8_t > headers;

	if ( needed <= head.count ( ) )
		headers = head;
	else if ( !exports_part ( path, 0, needed, headers ) )
		return true;

	uint16_t magic = base::bytes_le16 ( headers.data ( ) + optional );
	uint32_t directories = magic == 0x20B ? optional + 112 : optional + 96;

	if ( ( magic != 0x20B && magic != 0x10B ) || directories + 8 > sections || base::bytes_le32 ( headers.data ( ) + directories - 4 ) < 1 )
		return true;

	uint32_t address = base::bytes_le32 ( headers.data ( ) + directories );
	int64_t place = address ? exports_pe_place ( headers, sections, count, address ) : -1;
	base::list < uint8_t > directory;

	if ( place < 0 || base::bytes_le32 ( headers.data ( ) + directories + 4 ) < 40 || !exports_part ( path, place, 40, directory ) )
		return true;

	uint32_t name_count = base::bytes_le32 ( directory.data ( ) + 24 );
	int64_t table = exports_pe_place ( headers, sections, count, base::bytes_le32 ( directory.data ( ) + 32 ) );
	base::list < uint8_t > pointers;

	if ( name_count == 0 || name_count > ( 1u << 20 ) || table < 0 || !exports_part ( path, table, static_cast < int64_t > ( name_count ) * 4, pointers ) )
		return true;

	uint32_t lowest = 0xFFFFFFFFu;
	uint32_t highest = 0;

	for ( uint32_t i = 0; i < name_count; i++ ) {
		uint32_t one = base::bytes_le32 ( pointers.data ( ) + i * 4 );

		lowest = one < lowest ? one : lowest;
		highest = one > highest ? one : highest;
	}

	int64_t low = exports_pe_place ( headers, sections, count, lowest );
	int64_t high = exports_pe_place ( headers, sections, count, highest );
	base::list < uint8_t > names;

	if ( low < 0 || high < 0 || high - low != static_cast < int64_t > ( highest - lowest ) || high - low + 256 > exports_most_bytes ) {
		out.known = false;

		return false;
	}

	host::read_part ( path, low, static_cast < int32_t > ( high - low + 256 ), names );

	for ( uint32_t i = 0; i < name_count; i++ ) {
		int64_t at = static_cast < int64_t > ( base::bytes_le32 ( pointers.data ( ) + i * 4 ) - lowest );

		if ( exports_name_at ( names, at, exports_main_name ) )
			out.main = true;

		if ( exports_name_at ( names, at, exports_descriptor_name ) )
			out.descriptor = true;
	}

	return true;
}

bool plugins::exports_elf ( const char* path, const base::list < uint8_t >& head, library_facts& out ) {
	const uint8_t* data = head.data ( );
	bool wide = data [ 4 ] == 2 && data [ 5 ] == 1;

	out.machine = base::bytes_le16 ( data + 18 );
	out.library = base::bytes_le16 ( data + 16 ) == 3;
#if defined ( __aarch64__ ) || defined ( _M_ARM64 )
	out.fits = wide && out.machine == 183;
#else
	out.fits = wide && out.machine == 62;
#endif

	if ( !out.library || !out.fits )
		return true;

	uint64_t table = base::bytes_le64 ( data + 40 );
	uint32_t entry = base::bytes_le16 ( data + 58 );
	uint32_t count = base::bytes_le16 ( data + 60 );
	base::list < uint8_t > sections;

	if ( count == 0 || entry < 64 || !exports_part ( path, static_cast < int64_t > ( table ), static_cast < int64_t > ( count ) * entry, sections ) ) {
		out.known = false;

		return false;
	}

	for ( uint32_t i = 0; i < count; i++ ) {
		const uint8_t* one = sections.data ( ) + i * entry;
		uint32_t link = base::bytes_le32 ( one + 40 );

		if ( base::bytes_le32 ( one + 4 ) != 11 || link >= count )
			continue;

		const uint8_t* strings = sections.data ( ) + link * entry;
		uint64_t symbol_size = base::bytes_le64 ( one + 32 );
		uint64_t step = base::bytes_le64 ( one + 56 ) < 24 ? 24 : base::bytes_le64 ( one + 56 );
		base::list < uint8_t > symbols;
		base::list < uint8_t > names;

		if ( !exports_part ( path, static_cast < int64_t > ( base::bytes_le64 ( one + 24 ) ), static_cast < int64_t > ( symbol_size ), symbols ) || !exports_part ( path, static_cast < int64_t > ( base::bytes_le64 ( strings + 24 ) ), static_cast < int64_t > ( base::bytes_le64 ( strings + 32 ) ), names ) ) {
			out.known = false;

			return false;
		}

		for ( uint64_t at = 0; at + 24 <= symbol_size; at += step ) {
			const uint8_t* symbol = symbols.data ( ) + at;
			uint32_t binding = static_cast < uint32_t > ( symbol [ 4 ] >> 4 );

			if ( base::bytes_le16 ( symbol + 6 ) == 0 || ( binding != 1 && binding != 2 ) )
				continue;

			if ( exports_name_at ( names, base::bytes_le32 ( symbol ), exports_main_name ) )
				out.main = true;

			if ( exports_name_at ( names, base::bytes_le32 ( symbol ), exports_descriptor_name ) )
				out.descriptor = true;
		}
	}

	return true;
}

void plugins::exports_reason ( const library_facts& facts, base::writer& out ) {
	if ( !facts.library )
		out.add ( "not a Slate plugin: the file is not a shared library" );
	else if ( !facts.fits )
		out.add ( "not a Slate plugin for this system: the library is built for another processor" );
	else
		out.add ( "not a Slate plugin: the library exports neither slate_plugin_main nor slate_plugin_descriptor" );
}