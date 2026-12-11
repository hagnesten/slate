#pragma once

#include "base/list/list.h"

namespace base {
	struct writer {
		list < char > chars;

		writer& add ( const char* value );

		writer& add ( const char* value, int32_t count );

		writer& letter ( char value );

		writer& number ( int64_t value );

		writer& hex ( uint64_t value, int32_t digits );

		writer& fixed ( double value, int32_t decimals );

		writer& padded ( int64_t value, int32_t digits );

		void clear ( );

		int32_t size ( ) const;

		const char* get ( );
	};
}