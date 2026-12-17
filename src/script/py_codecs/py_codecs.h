#pragma once

#include "script/vm/vm.h"

namespace script {
	enum class py_codec : int32_t {
		UNKNOWN,
		UTF8,
		UTF8_SIG,
		ASCII,
		LATIN1,
		CP1252,
		UTF16,
		UTF16_LE,
		UTF16_BE,
		UTF32,
		UTF32_LE,
		UTF32_BE
	};

	enum class py_handler : int32_t {
		UNKNOWN,
		STRICT,
		IGNORE,
		REPLACE,
		BACKSLASH,
		XML
	};

	extern const uint16_t py_cp1252_high [ 32 ];

	py_codec py_codec_find ( const char* name );

	const char* py_codec_label ( py_codec codec );

	py_handler py_handler_find ( const char* name );

	bool py_codec_check ( machine& m, const char* encoding, const char* errors, py_codec& codec, py_handler& handler );

	void py_char_label ( uint32_t code, base::writer& out );

	bool py_encode_fail ( machine& m, py_codec codec, const value& source, int32_t first, int32_t last, uint32_t code, const char* reason );

	bool py_decode_fail ( machine& m, py_codec codec, const char* data, int32_t size, int32_t first, int32_t last, const char* reason );

	void py_put_wide ( base::list < char >& out, uint32_t unit, int32_t size, bool big );

	bool py_encode ( machine& m, const value& source, const char* encoding, const char* errors, base::list < char >& out );

	bool py_decode_utf8 ( machine& m, py_codec codec, py_handler handler, const char* data, int32_t size, base::list < char >& out );

	bool py_decode ( machine& m, const char* data, int32_t size, const char* encoding, const char* errors, base::list < char >& out );
}