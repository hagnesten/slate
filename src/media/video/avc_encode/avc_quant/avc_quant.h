#pragma once

#include "media/video/avc/avc_state/avc_state.h"

namespace media {
	void avc_core4 ( const int32_t* residual, int32_t* out );

	int32_t avc_quant_scale ( int32_t qp, int32_t position );

	int32_t avc_quantize ( int32_t value, int32_t scale, int32_t shift, bool intra );

	int32_t avc_quant4 ( const int32_t* coefficients, int32_t qp, bool intra, int32_t scan, bool skip_dc, int32_t* levels );

	void avc_quiet_limits ( int32_t qp, bool intra, int32_t* limits );

	bool avc_quiet4 ( const int32_t* coefficients, const int32_t* limits );

	void avc_quant_luma_dc ( const int32_t* dc, int32_t qp, int32_t scan, int32_t* levels );

	void avc_quant_chroma_dc ( const int32_t* dc, int32_t qp, bool intra, int32_t* levels );

	int32_t avc_satd4 ( const int32_t* difference );

	void avc_core8_line ( const int32_t* in, int32_t step, int32_t* out, int32_t out_step );

	void avc_core8 ( const int32_t* residual, int32_t* out );

	int32_t avc_quant8_scale ( int32_t qp, int32_t position );

	int32_t avc_quant8 ( const int32_t* coefficients, int32_t qp, bool intra, int32_t* levels );

	int32_t avc_sa8d ( const int32_t* difference );

	int32_t avc_satd ( const int32_t* source, const int32_t* prediction, int32_t width, int32_t height );
}