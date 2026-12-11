#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace base {
	enum class json_kind : int32_t {
		NOTHING,
		FLAG,
		NUMBER,
		STRING,
		ARRAY,
		OBJECT
	};

	struct json {
		json_kind kind = json_kind::NOTHING;
		bool flag = false;
		double number = 0.0;
		text string;
		list < json > items;
		list < text > keys;
	};

	struct json_reader {
		const char* at = nullptr;
		const char* end = nullptr;
		int32_t depth = 0;
		bool failed = false;
	};

	void json_blank ( json_reader& r );

	bool json_word ( json_reader& r, const char* word );

	uint32_t json_hex4 ( json_reader& r );

	void json_read_string ( json_reader& r, text& out );

	void json_read_value ( json_reader& r, json& out );

	bool json_parse ( const char* from, int32_t size, json& out );

	void json_write_string ( const char* from, writer& out );

	void json_write ( const json& value, writer& out );

	const json* json_find ( const json& object, const char* key );

	json& json_set ( json& object, const char* key );

	json& json_add ( json& array );

	json& json_put ( json& object, const char* key, const char* value );

	json& json_put ( json& object, const char* key, double value );

	json& json_put ( json& object, const char* key, bool value );

	const char* json_text ( const json& object, const char* key, const char* otherwise );

	double json_number ( const json& object, const char* key, double otherwise );

	bool json_flag ( const json& object, const char* key, bool otherwise );
}