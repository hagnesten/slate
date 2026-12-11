#include "host/environment/environment.h"
#include "host/win32/win32.h"
#include "base/strings/strings.h"

const char* const* host::environment_list = nullptr;

#if defined ( _WIN32 )

bool host::environment_read ( const char* name, char* out, int32_t room ) {
	wchar_t wide_name [ 256 ];
	wchar_t wide_value [ 2048 ];

	if ( room <= 0 )
		return false;

	out [ 0 ] = 0;
	base::widen ( name, wide_name, 256 );

	uint32_t got = GetEnvironmentVariableW ( wide_name, wide_value, 2048 );

	if ( got == 0 || got >= 2048 )
		return false;

	base::narrow ( wide_value, out, room );

	return true;
}

#else

bool host::environment_read ( const char* name, char* out, int32_t room ) {
	int32_t name_size = base::length ( name );

	if ( room <= 0 )
		return false;

	out [ 0 ] = 0;

	for ( int32_t i = 0; environment_list && environment_list [ i ]; i++ ) {
		const char* entry = environment_list [ i ];

		if ( !base::starts ( entry, name ) || entry [ name_size ] != '=' )
			continue;

		const char* value = entry + name_size + 1;
		int32_t n = 0;

		while ( value [ n ] && n < room - 1 ) {
			out [ n ] = value [ n ];
			n++;
		}

		out [ n ] = 0;

		return true;
	}

	return false;
}

#endif