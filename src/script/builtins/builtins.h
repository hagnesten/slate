#pragma once

#include "script/vm/vm.h"
#include "base/json/json.h"

namespace script {
	enum class builtin : int32_t {
		PRINT,
		LEN,
		PUSH,
		POP,
		INSERT,
		REMOVE,
		KEYS,
		VALUES,
		HAS,
		TEXT,
		INT,
		FLOAT,
		BOOL,
		TYPE,
		RANGE,
		ABS,
		MIN,
		MAX,
		FLOOR,
		CEIL,
		ROUND,
		SQRT,
		POW,
		SIN,
		COS,
		TAN,
		ATAN2,
		LOG,
		EXP,
		SPLIT,
		JOIN,
		UPPER,
		LOWER,
		TRIM,
		STARTS,
		ENDS,
		FIND,
		REPLACE,
		SLICE,
		SORT,
		REVERSE,
		CONTAINS,
		JSON,
		PARSE_JSON,
		SLATE,
		PROJECT,
		ERROR,
		FORMAT,
		COUNT
	};

	extern const char* const builtin_names [ static_cast < int32_t > ( builtin::COUNT ) ];

	int32_t builtin_find ( const char* name );

	value builtin_value ( heap& memory, int32_t index );

	value action_value ( heap& memory, const char* name );

	void text_of ( const value& one, base::writer& out );

	double real_mod ( double a, double b );

	double real_round ( double a );

	double real_atan2 ( double y, double x );

	int32_t value_order ( const value& a, const value& b );

	void sort_values ( base::list < value >& items, int32_t low, int32_t high );

	void json_from_value ( const value& one, base::json& out );

	value value_from_json ( heap& memory, const base::json& from );

	bool call_action ( machine& m, const char* name, const value* args, int32_t count, value& out );

	bool builtin_call ( machine& m, int32_t index, value* args, int32_t count, value& out );
}