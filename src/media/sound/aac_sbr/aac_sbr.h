#pragma once

#include "media/sound/aac_sbr_qmf/aac_sbr_qmf.h"

namespace media {
	void sbr_prepare ( sbr_state& sbr );

	void sbr_apply ( const sbr_transform& with, sbr_state& sbr, int32_t element, float* left, float* right );
}