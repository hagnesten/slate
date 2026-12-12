#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	int32_t avc_entry_order ( const avc_decoder& decoder, int32_t slot );

	int32_t avc_sort_key ( const avc_decoder& decoder, int32_t slot, int32_t key );

	void avc_sort ( const avc_decoder& decoder, int32_t* slots, int32_t count, int32_t key, bool ascending );

	void avc_append ( avc_decoder& decoder, int32_t list, int32_t slot, int32_t parity );

	void avc_split_fields ( avc_decoder& decoder, const int32_t* frames, int32_t count, int32_t kind, int32_t list );

	void avc_fill_list ( avc_decoder& decoder, int32_t list, const int32_t* frames, int32_t count, int32_t kind );

	void avc_build_lists ( avc_decoder& decoder );

	bool avc_find_long ( const avc_decoder& decoder, int32_t number, int32_t& slot, int32_t& parity );

	void avc_modify_lists ( avc_decoder& decoder );
}