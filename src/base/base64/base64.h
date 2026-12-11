#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"

namespace base {
	void base64_write ( const uint8_t* data, int64_t size, writer& out );

	bool base64_read ( const char* text, list < uint8_t >& out );
}