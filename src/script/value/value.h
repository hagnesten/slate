#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"
#include "base/bigint/bigint.h"

namespace script {
	using limbs = base::limbs;

	enum class kind : uint8_t {
		NONE,
		BOOL,
		INT,
		REAL,
		TEXT,
		LIST,
		MAP,
		FUNCTION,
		NATIVE,
		CELL,
		ERROR,
		UNDEFINED,
		ACCESSOR,
		CLASS,
		INSTANCE,
		GENERATOR,
		BIG,
		BYTES
	};

	enum class style : int32_t {
		SSC,
		PYTHON,
		JAVASCRIPT
	};

	struct object;

	struct value {
		kind type = kind::NONE;
		bool flag = false;
		int64_t whole = 0;
		double real = 0.0;
		object* ref = nullptr;
	};

	struct object {
		kind type = kind::NONE;
		base::text text;
		base::list < value > items;
		base::list < value > keys;
		int32_t proto = -1;
		base::list < object* > ups;
		int32_t native = -1;
		value held;
		int32_t slot = -1;
		bool open = false;
		bool frozen = false;
		bool bound = false;
		bool keyed = false;
		bool showing = false;
		int32_t role = 0;
		int32_t lock = 0;
		limbs digits;
		uint32_t seen = 0;
	};

	struct heap {
		base::list < object* > all;
		int64_t bytes = 0;
		uint32_t epoch = 0;
	};

	constexpr int64_t heap_limit = 1024ll * 1024ll * 1024ll;

	constexpr int32_t value_role_set = 9;

	constexpr int32_t value_role_module = 10;

	constexpr int32_t value_role_type = 11;

	constexpr int32_t value_role_constant = 16;

	bool same_native ( const value& a, const value& b );

	void write_address ( const object* at, base::writer& out );

	bool value_is_set ( const value& one );

	void write_set_open ( const value& one, base::writer& out );

	void write_set_close ( const value& one, base::writer& out );

	value make_none ( );

	value make_undefined ( );

	bool nullish ( const value& one );

	value make_bool ( bool flag );

	value make_int ( int64_t whole );

	value make_real ( double real );

	value make_big ( heap& from, bool negative, const limbs& digits );

	bool whole_parts ( const value& one, bool& negative, limbs& out );

	object* heap_new ( heap& from, kind type );

	void heap_clear ( heap& from );

	value make_text ( heap& from, const char* text );

	value make_text ( heap& from, const char* text, int32_t size );

	value make_bytes ( heap& from, const char* data, int32_t size, bool frozen );

	void write_bytes ( const value& one, base::writer& out );

	value make_list ( heap& from );

	value make_map ( heap& from );

	bool truthy ( const value& one );

	bool numeric ( const value& one );

	double as_real ( const value& one );

	bool same ( const value& a, const value& b );

	const char* type_name ( const value& one );

	const char* type_name_in ( const value& one, style how );

	value make_error ( heap& from, const char* type, const char* message );

	void write_value ( const value& one, base::writer& out, bool quoted );

	void write_value_in ( const value& one, base::writer& out, bool quoted, style how );

	int32_t map_find ( const object& map, const value& key );

	int32_t map_find_text ( const object& map, const char* key );

	const char* class_module ( const value& one );

	value map_get ( const object& map, const char* key );

	void map_put ( object& map, const value& key, const value& item );

	bool value_holds_instance ( const value& one );

	void map_put ( heap& from, object& map, const char* key, const value& item );
}