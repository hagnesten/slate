#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"

namespace media {
	uint32_t names_u16 ( const uint8_t* data, uint32_t size, uint32_t at );

	bool names_find ( const uint8_t* data, uint32_t size, int32_t id, base::writer& out );

	bool names_family ( const uint8_t* data, uint32_t size, base::writer& family, base::writer& style );
}