#include "host/places/places.h"
#include "host/environment/environment.h"
#include "host/files/files.h"
#include "host/clock/clock.h"
#include "host/syscalls/syscalls.h"
#include "host/win32/win32.h"
#include "base/strings/strings.h"
#include "base/memory/memory.h"

#if defined ( _WIN32 )

int64_t host::file_time_nanoseconds ( uint64_t stamp ) {
	return ( static_cast < int64_t > ( stamp ) - 116444736000000000ll ) * 100;
}

bool host::path_facts_of ( const char* path, bool follow, path_facts& out ) {
	wchar_t wide [ 1024 ];
	uint32_t data [ 9 ] = { };

	out = path_facts ( );
	base::widen ( path, wide, 1024 );

	if ( !GetFileAttributesExW ( wide, 0, data ) )
		return false;

	out.exists = true;
	out.folder = ( data [ 0 ] & 0x10 ) != 0;
	out.link = ( data [ 0 ] & 0x400 ) != 0 && !follow;
	out.read_only = ( data [ 0 ] & 1 ) != 0;
	out.size = out.folder ? 0 : static_cast < int64_t > ( static_cast < uint64_t > ( data [ 7 ] ) << 32 | data [ 8 ] );
	out.changed = file_time_nanoseconds ( static_cast < uint64_t > ( data [ 2 ] ) << 32 | data [ 1 ] );
	out.accessed = file_time_nanoseconds ( static_cast < uint64_t > ( data [ 4 ] ) << 32 | data [ 3 ] );
	out.modified = file_time_nanoseconds ( static_cast < uint64_t > ( data [ 6 ] ) << 32 | data [ 5 ] );
	out.links = 1;
	out.mode = out.folder ? 0040000u | 0111u : 0100000u;
	out.mode |= out.read_only ? 0444u : 0666u;

	if ( !out.folder && ( base::ends_loose ( path, ".exe" ) || base::ends_loose ( path, ".bat" ) || base::ends_loose ( path, ".cmd" ) || base::ends_loose ( path, ".com" ) ) )
		out.mode |= 0111u;

	return true;
}

bool host::current_folder ( base::writer& out ) {
	wchar_t wide [ 1024 ];
	char narrow [ 4096 ];
	uint32_t length = GetCurrentDirectoryW ( 1024, wide );

	if ( length == 0 || length >= 1024 )
		return false;

	base::narrow ( wide, narrow, 4096 );
	out.add ( narrow );

	return true;
}

bool host::change_folder ( const char* path ) {
	wchar_t wide [ 1024 ];

	base::widen ( path, wide, 1024 );

	return SetCurrentDirectoryW ( wide ) != 0;
}

bool host::rename_path ( const char* from, const char* to, bool replace ) {
	wchar_t wide_from [ 1024 ];
	wchar_t wide_to [ 1024 ];

	base::widen ( from, wide_from, 1024 );
	base::widen ( to, wide_to, 1024 );

	return MoveFileExW ( wide_from, wide_to, replace ? 1u : 0u ) != 0;
}

bool host::remove_folder ( const char* path ) {
	wchar_t wide [ 1024 ];

	base::widen ( path, wide, 1024 );

	return RemoveDirectoryW ( wide ) != 0;
}

int64_t host::process_id ( ) {
	return GetCurrentProcessId ( );
}

const char* host::platform_name ( ) {
	return "win32";
}

void host::environment_all ( base::list < base::text >& out ) {
	wchar_t* block = GetEnvironmentStringsW ( );

	out.clear ( );

	for ( wchar_t* at = block; at && *at; ) {
		int32_t length = 0;
		char narrow [ 8192 ];

		while ( at [ length ] )
			length++;

		base::narrow ( at, narrow, 8192 );

		if ( narrow [ 0 ] != '=' )
			out.push ( base::text ( narrow ) );

		at += length + 1;
	}

	if ( block )
		FreeEnvironmentStringsW ( block );
}

int64_t host::epoch_nanoseconds ( ) {
	uint64_t stamp = 0;

	GetSystemTimePreciseAsFileTime ( &stamp );

	return file_time_nanoseconds ( stamp );
}

bool host::zone_at ( int64_t seconds, int32_t& offset, bool& daylight, base::writer& name ) {
	uint64_t stamp = static_cast < uint64_t > ( seconds * 10000000ll + 116444736000000000ll );
	uint16_t universal [ 8 ] = { };
	uint16_t local [ 8 ] = { };
	uint64_t back = 0;
	win32::zone_information zone;
	char narrow [ 256 ];

	GetTimeZoneInformation ( &zone );

	if ( !FileTimeToSystemTime ( &stamp, universal ) || !SystemTimeToTzSpecificLocalTime ( nullptr, universal, local ) || !SystemTimeToFileTime ( local, &back ) ) {
		offset = -zone.bias * 60;
		daylight = false;

		return false;
	}

	offset = static_cast < int32_t > ( ( static_cast < int64_t > ( back ) - static_cast < int64_t > ( stamp ) ) / 10000000ll );
	daylight = offset != -( zone.bias + zone.standard_bias ) * 60;
	base::narrow ( daylight ? zone.daylight_name : zone.standard_name, narrow, 256 );
	name.add ( narrow );

	return true;
}

#else

int64_t host::file_time_nanoseconds ( uint64_t stamp ) {
	return static_cast < int64_t > ( stamp );
}

bool host::path_facts_of ( const char* path, bool follow, path_facts& out ) {
	uint8_t data [ 256 ] = { };
	int64_t seconds = 0;
	int64_t nanos = 0;
	uint32_t mode = 0;

	out = path_facts ( );

	if ( system_call ( call_stat, open_at_here, reinterpret_cast < long > ( path ), reinterpret_cast < long > ( data ), follow ? 0 : 0x100 ) < 0 )
		return false;

	base::copy ( &mode, data + stat_mode_at, 4 );
	base::copy ( &out.device, data, 8 );
	base::copy ( &out.node, data + 8, 8 );
	base::copy ( &out.size, data + 48, 8 );
	base::copy ( &seconds, data + 72, 8 );
	base::copy ( &nanos, data + 80, 8 );
	out.accessed = seconds * 1000000000ll + nanos;
	base::copy ( &seconds, data + 88, 8 );
	base::copy ( &nanos, data + 96, 8 );
	out.modified = seconds * 1000000000ll + nanos;
	base::copy ( &seconds, data + 104, 8 );
	base::copy ( &nanos, data + 112, 8 );
	out.changed = seconds * 1000000000ll + nanos;
	out.links = stat_links_wide ? static_cast < int64_t > ( *reinterpret_cast < uint64_t* > ( data + stat_links_at ) ) : static_cast < int64_t > ( *reinterpret_cast < uint32_t* > ( data + stat_links_at ) );
	out.mode = mode;
	out.exists = true;
	out.folder = ( mode & 0170000u ) == 0040000u;
	out.link = ( mode & 0170000u ) == 0120000u;
	out.read_only = ( mode & 0200u ) == 0;

	return true;
}

bool host::current_folder ( base::writer& out ) {
	char made [ 4096 ];
	long got = system_call ( call_current_folder, reinterpret_cast < long > ( made ), 4096 );

	if ( got <= 0 )
		return false;

	out.add ( made );

	return true;
}

bool host::change_folder ( const char* path ) {
	return system_call ( call_change_folder, reinterpret_cast < long > ( path ) ) == 0;
}

bool host::rename_path ( const char* from, const char* to, bool replace ) {
	if ( !replace && file_exists ( to ) )
		return false;

	return system_call ( call_rename_at, open_at_here, reinterpret_cast < long > ( from ), open_at_here, reinterpret_cast < long > ( to ) ) == 0;
}

bool host::remove_folder ( const char* path ) {
	return system_call ( call_unlink_at, open_at_here, reinterpret_cast < long > ( path ), 0x200 ) == 0;
}

int64_t host::process_id ( ) {
	return system_call ( call_process_id );
}

const char* host::platform_name ( ) {
	return apple_system ? "darwin" : "linux";
}

void host::environment_all ( base::list < base::text >& out ) {
	out.clear ( );

	for ( int32_t i = 0; environment_list && environment_list [ i ]; i++ )
		out.push ( base::text ( environment_list [ i ] ) );
}

int64_t host::epoch_nanoseconds ( ) {
	clock_spec now;

	system_call ( call_clock, 0, reinterpret_cast < long > ( &now ) );

	return now.seconds * 1000000000ll + now.nanos;
}

int64_t host::civil_days ( int64_t year, int64_t month, int64_t day ) {
	year -= month <= 2 ? 1 : 0;

	int64_t era = ( year >= 0 ? year : year - 399 ) / 400;
	int64_t of_era = year - era * 400;
	int64_t of_year = ( 153 * ( month + ( month > 2 ? -3 : 9 ) ) + 2 ) / 5 + day - 1;
	int64_t of_cycle = of_era * 365 + of_era / 4 - of_era / 100 + of_year;

	return era * 146097 + of_cycle - 719468;
}

int64_t host::civil_year ( int64_t days ) {
	days += 719468;

	int64_t era = ( days >= 0 ? days : days - 146096 ) / 146097;
	int64_t of_era = days - era * 146097;
	int64_t of_cycle = ( of_era - of_era / 1460 + of_era / 36524 - of_era / 146096 ) / 365;
	int64_t of_year = of_era - ( 365 * of_cycle + of_cycle / 4 - of_cycle / 100 );
	int64_t month = ( 5 * of_year + 2 ) / 153;

	month = month + ( month < 10 ? 3 : -9 );

	return of_cycle + era * 400 + ( month <= 2 ? 1 : 0 );
}

int32_t host::zone_read_offset ( const char*& at, int32_t sign ) {
	int32_t made = 0;
	int32_t direction = 1;
	int32_t parts [ 3 ] = { 0, 0, 0 };

	if ( *at == '+' || *at == '-' ) {
		direction = *at == '-' ? -1 : 1;
		at++;
	}

	for ( int32_t part = 0; part < 3; part++ ) {
		while ( *at >= '0' && *at <= '9' ) {
			parts [ part ] = parts [ part ] * 10 + ( *at - '0' );
			at++;
		}

		if ( *at != ':' || part == 2 )
			break;

		at++;
	}

	made = parts [ 0 ] * 3600 + parts [ 1 ] * 60 + parts [ 2 ];

	return made * direction * sign;
}

int64_t host::zone_rule_time ( const char*& at, int64_t year ) {
	int64_t day = 0;

	if ( *at == 'M' ) {
		int32_t month = 0;
		int32_t week = 0;
		int32_t weekday = 0;

		at++;

		while ( *at >= '0' && *at <= '9' )
			month = month * 10 + ( *at++ - '0' );

		if ( *at == '.' )
			at++;

		while ( *at >= '0' && *at <= '9' )
			week = week * 10 + ( *at++ - '0' );

		if ( *at == '.' )
			at++;

		while ( *at >= '0' && *at <= '9' )
			weekday = weekday * 10 + ( *at++ - '0' );

		int64_t first = civil_days ( year, month, 1 );
		int64_t first_weekday = ( ( first + 4 ) % 7 + 7 ) % 7;
		int64_t next_month = civil_days ( month == 12 ? year + 1 : year, month == 12 ? 1 : month + 1, 1 );

		day = first + ( weekday - first_weekday + 7 ) % 7 + ( week - 1 ) * 7;

		while ( day >= next_month )
			day -= 7;
	} else {
		bool julian = *at == 'J';
		int64_t number = 0;

		if ( julian )
			at++;

		while ( *at >= '0' && *at <= '9' )
			number = number * 10 + ( *at++ - '0' );

		bool leap = ( year % 4 == 0 && year % 100 != 0 ) || year % 400 == 0;

		day = civil_days ( year, 1, 1 ) + ( julian && leap && number >= 60 ? number : julian ? number - 1 : number );
	}

	int64_t clock = 7200;

	if ( *at == '/' ) {
		at++;
		clock = zone_read_offset ( at, 1 );
	}

	return day * 86400 + clock;
}

bool host::zone_rule ( const char* rule, int64_t seconds, int32_t& offset, bool& daylight, base::writer& name ) {
	const char* at = rule;
	base::writer standard_name;
	base::writer daylight_name;

	for ( int32_t pass = 0; pass < 2; pass++ ) {
		base::writer& into = pass == 0 ? standard_name : daylight_name;

		if ( *at == '<' ) {
			at++;

			while ( *at && *at != '>' )
				into.letter ( *at++ );

			if ( *at == '>' )
				at++;
		} else {
			while ( ( *at >= 'a' && *at <= 'z' ) || ( *at >= 'A' && *at <= 'Z' ) )
				into.letter ( *at++ );
		}

		if ( pass == 0 ) {
			offset = zone_read_offset ( at, -1 );

			if ( !*at || *at == ',' || *at == '\n' ) {
				daylight = false;
				name.add ( standard_name.size ( ) ? standard_name.get ( ) : "UTC" );

				return true;
			}
		}
	}

	int32_t standard = offset;
	int32_t summer = standard + 3600;

	if ( *at != ',' && *at && *at != '\n' )
		summer = zone_read_offset ( at, -1 );

	if ( *at != ',' ) {
		daylight = false;
		name.add ( standard_name.size ( ) ? standard_name.get ( ) : "UTC" );

		return true;
	}

	at++;

	int64_t year = civil_year ( ( seconds + standard ) / 86400 - ( ( seconds + standard ) % 86400 < 0 ? 1 : 0 ) );
	int64_t start = zone_rule_time ( at, year ) - standard;

	if ( *at == ',' )
		at++;

	int64_t end = zone_rule_time ( at, year ) - summer;
	bool inside = start < end ? seconds >= start && seconds < end : !( seconds >= end && seconds < start );

	daylight = inside;
	offset = inside ? summer : standard;
	name.add ( inside ? ( daylight_name.size ( ) ? daylight_name.get ( ) : "" ) : ( standard_name.size ( ) ? standard_name.get ( ) : "" ) );

	return true;
}

uint64_t host::zone_number ( const uint8_t* data, int32_t size ) {
	uint64_t made = 0;

	for ( int32_t i = 0; i < size; i++ )
		made = made << 8 | data [ i ];

	return made;
}

bool host::zone_at ( int64_t seconds, int32_t& offset, bool& daylight, base::writer& name ) {
	char setting [ 512 ] = { };
	base::writer place;
	base::list < uint8_t > data;

	offset = 0;
	daylight = false;

	if ( environment_read ( "TZ", setting, 512 ) && setting [ 0 ] ) {
		if ( setting [ 0 ] == ':' )
			place.add ( setting + 1 );
		else if ( setting [ 0 ] == '/' )
			place.add ( setting );
		else
			place.add ( "/usr/share/zoneinfo/" ).add ( setting );

		if ( !read_file ( place.get ( ), data ) )
			return zone_rule ( setting [ 0 ] == ':' ? setting + 1 : setting, seconds, offset, daylight, name );
	} else if ( !read_file ( "/etc/localtime", data ) ) {
		name.add ( "UTC" );

		return true;
	}

	if ( data.count ( ) < 44 || data [ 0 ] != 'T' || data [ 1 ] != 'Z' || data [ 2 ] != 'i' || data [ 3 ] != 'f' ) {
		name.add ( "UTC" );

		return true;
	}

	const uint8_t* bytes = data.data ( );
	int32_t at = 20;
	int64_t counts [ 6 ];

	for ( int32_t i = 0; i < 6; i++ )
		counts [ i ] = static_cast < int64_t > ( zone_number ( bytes + at + i * 4, 4 ) );

	int32_t wide = 4;

	at = 44;

	if ( data [ 4 ] >= '2' ) {
		at += static_cast < int32_t > ( counts [ 3 ] * 5 + counts [ 4 ] * 6 + counts [ 5 ] + counts [ 2 ] * 8 + counts [ 1 ] + counts [ 0 ] );

		if ( at + 44 > data.count ( ) ) {
			name.add ( "UTC" );

			return true;
		}

		for ( int32_t i = 0; i < 6; i++ )
			counts [ i ] = static_cast < int64_t > ( zone_number ( bytes + at + 20 + i * 4, 4 ) );

		at += 44;
		wide = 8;
	}

	int64_t transitions = counts [ 3 ];
	int64_t types = counts [ 4 ];
	int32_t times = at;
	int32_t indexes = times + static_cast < int32_t > ( transitions * wide );
	int32_t infos = indexes + static_cast < int32_t > ( transitions );
	int32_t letters = infos + static_cast < int32_t > ( types * 6 );
	int32_t footer = letters + static_cast < int32_t > ( counts [ 5 ] + counts [ 2 ] * ( wide + 4 ) + counts [ 1 ] + counts [ 0 ] );
	int64_t chosen = -1;

	if ( footer > data.count ( ) || types == 0 ) {
		name.add ( "UTC" );

		return true;
	}

	for ( int64_t i = 0; i < transitions; i++ ) {
		uint64_t raw = zone_number ( bytes + times + i * wide, wide );
		int64_t when = wide == 8 ? static_cast < int64_t > ( raw ) : static_cast < int64_t > ( static_cast < int32_t > ( raw ) );

		if ( when <= seconds )
			chosen = i;
	}

	if ( chosen == transitions - 1 && wide == 8 && footer + 1 < data.count ( ) && bytes [ footer ] == '\n' ) {
		base::writer rule;

		for ( int32_t i = footer + 1; i < data.count ( ) && bytes [ i ] != '\n'; i++ )
			rule.letter ( static_cast < char > ( bytes [ i ] ) );

		if ( rule.size ( ) )
			return zone_rule ( rule.get ( ), seconds, offset, daylight, name );
	}

	int64_t type = chosen >= 0 ? bytes [ indexes + chosen ] : 0;

	if ( type >= types )
		type = 0;

	const uint8_t* info = bytes + infos + type * 6;
	int32_t index = info [ 5 ];

	offset = static_cast < int32_t > ( zone_number ( info, 4 ) );
	daylight = info [ 4 ] != 0;

	for ( int32_t i = letters + index; i < footer && bytes [ i ]; i++ )
		name.letter ( static_cast < char > ( bytes [ i ] ) );

	return true;
}

#endif