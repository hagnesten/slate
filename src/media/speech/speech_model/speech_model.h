#pragma once

#include "media/speech/speech_state/speech_state.h"
#include "base/json/json.h"
#include "base/writer/writer.h"

namespace media {
	bool speech_read_json ( const char* folder, const char* name, base::json& out );

	const float* speech_tensor ( const speech_model& model, const base::json& header, const char* name, int64_t count, bool& fine );

	void speech_linear_load ( const speech_model& model, const base::json& header, const char* name, bool biased, speech_linear& into, bool& fine );

	void speech_norm_load ( const speech_model& model, const base::json& header, const char* name, speech_norm& into, bool& fine );

	void speech_attention_load ( const speech_model& model, const base::json& header, const char* name, speech_attention& into, bool& fine );

	void speech_byte_table ( int16_t* byte_of );

	bool speech_vocabulary ( speech_model& model, const char* folder );

	double speech_hertz_to_mel ( double hertz );

	double speech_mel_to_hertz ( double mel );

	void speech_filter_bank ( speech_model& model );

	bool speech_load ( speech_model& model, const char* folder, base::writer& error );

	void speech_unload ( speech_model& model );

	void speech_token_text ( const speech_model& model, int32_t token, base::writer& out );

	extern speech_model speech_kept;

	speech_model* speech_shared ( const char* folder, base::writer& error );
}