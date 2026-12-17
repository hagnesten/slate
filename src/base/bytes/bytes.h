#pragma once

#include "base/list/list.h"

namespace base {
	void bytes_put32 ( list < uint8_t >& into, uint32_t value );

	void bytes_put ( list < uint8_t >& into, const uint8_t* data, int32_t size );

	bool bytes_get32 ( const list < uint8_t >& from, int32_t& at, uint32_t& value );

	uint16_t bytes_le16 ( const uint8_t* at );

	uint32_t bytes_le32 ( const uint8_t* at );

	uint64_t bytes_le64 ( const uint8_t* at );
}