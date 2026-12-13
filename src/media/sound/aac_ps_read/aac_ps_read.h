#pragma once

#include "media/sound/aac_sbr_read/aac_sbr_read.h"

namespace media {
	bool ps_read_parameters ( const sbr_books& books, aac_bits& from, ps_state& ps, int8_t ( *values ) [ ps_max_parameters ], int32_t table, int32_t envelope, bool time, int32_t count, int32_t mask, int32_t kind );

	int32_t ps_read_extension ( const sbr_books& books, aac_bits& from, ps_state& ps, int32_t id );

	void ps_clear ( ps_state& ps );

	int32_t ps_read ( const sbr_books& books, ps_state& ps, aac_bits& from, int32_t bits_left );
}