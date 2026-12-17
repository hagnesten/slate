#pragma once

#include "script/vm/vm.h"

namespace script {
	constexpr int32_t js_base = 2000;

	constexpr int32_t js_array_shown = 100;

	enum class js : int32_t {
		LOG,
		STRING,
		NUMBER,
		BOOLEAN,
		PARSE_INT,
		PARSE_FLOAT,
		IS_NAN,
		IS_FINITE,
		ERROR,
		ALERT,
		KEYS_OF,
		CLASS,
		SUPER,
		SUPER_GET,
		MATH_ABS,
		MATH_FLOOR,
		MATH_CEIL,
		MATH_ROUND,
		MATH_TRUNC,
		MATH_SIGN,
		MATH_SQRT,
		MATH_POW,
		MATH_MIN,
		MATH_MAX,
		MATH_SIN,
		MATH_COS,
		MATH_TAN,
		MATH_ASIN,
		MATH_ACOS,
		MATH_ATAN,
		MATH_ATAN2,
		MATH_LOG,
		MATH_EXP,
		MATH_HYPOT,
		MATH_CBRT,
		MATH_LOG2,
		MATH_LOG10,
		MATH_LOG1P,
		MATH_EXPM1,
		MATH_SINH,
		MATH_COSH,
		MATH_TANH,
		MATH_ASINH,
		MATH_ACOSH,
		MATH_ATANH,
		MATH_CLZ32,
		MATH_IMUL,
		MATH_FROUND,
		MATH_RANDOM,
		JSON_STRINGIFY,
		JSON_PARSE,
		OBJECT_KEYS,
		OBJECT_VALUES,
		OBJECT_ENTRIES,
		OBJECT_ASSIGN,
		OBJECT_FREEZE,
		ARRAY_IS_ARRAY,
		ARRAY_FROM,
		NUMBER_IS_INTEGER,
		ARRAY_PUSH,
		ARRAY_POP,
		ARRAY_SHIFT,
		ARRAY_UNSHIFT,
		ARRAY_SLICE,
		ARRAY_SPLICE,
		ARRAY_CONCAT,
		ARRAY_JOIN,
		ARRAY_INDEX_OF,
		ARRAY_LAST_INDEX_OF,
		ARRAY_INCLUDES,
		ARRAY_REVERSE,
		ARRAY_SORT,
		ARRAY_MAP,
		ARRAY_FILTER,
		ARRAY_FOR_EACH,
		ARRAY_REDUCE,
		ARRAY_FIND,
		ARRAY_FIND_INDEX,
		ARRAY_SOME,
		ARRAY_EVERY,
		ARRAY_FILL,
		ARRAY_FLAT,
		TEXT_UPPER,
		TEXT_LOWER,
		TEXT_TRIM,
		TEXT_TRIM_START,
		TEXT_TRIM_END,
		TEXT_SPLIT,
		TEXT_INDEX_OF,
		TEXT_LAST_INDEX_OF,
		TEXT_INCLUDES,
		TEXT_STARTS_WITH,
		TEXT_ENDS_WITH,
		TEXT_SLICE,
		TEXT_SUBSTRING,
		TEXT_CHAR_AT,
		TEXT_CHAR_CODE_AT,
		TEXT_REPLACE,
		TEXT_REPLACE_ALL,
		TEXT_PAD_START,
		TEXT_PAD_END,
		TEXT_REPEAT,
		NUMBER_TO_FIXED,
		NUMBER_TO_PRECISION,
		NUMBER_TO_EXPONENTIAL,
		NUMBER_TO_STRING,
		FUNCTION_CALL,
		FUNCTION_APPLY,
		OBJECT_HAS_OWN,
		REGEXP,
		REGEXP_TEST,
		REGEXP_EXEC,
		TEXT_MATCH,
		TEXT_MATCH_ALL,
		TEXT_SEARCH,
		DATE_NOW,
		DATE_ZONE,
		GENERATOR_NEXT,
		GENERATOR_RETURN,
		GENERATOR_THROW,
		NEW_TARGET,
		SYMBOL_MAKE,
		INVOKE,
		PROTO_OF,
		SET_PROTO,
		MAKE_OBJECT,
		DEFINE,
		OWN,
		LOCK,
		LOCKED,
		FROM_CODES,
		CODE_POINT,
		URI_CODE,
		BASE64,
		CLOSE_ITERATOR,
		NORMALIZE,
		COLLATE,
		BUFFER_MAKE,
		BUFFER_SIZE,
		BUFFER_COPY,
		VIEW_MAKE,
		VIEW_INFO,
		TYPED_READ,
		TYPED_WRITE,
		TEXT_BUFFER,
		BYTES_TEXT,
		TO_BIG,
		BIG_TEXT,
		PROXY_MAKE,
		PROXY_PARTS,
		PROXY_REVOKE,
		CONSTRUCT,
		FILE_READ,
		FILE_WRITE,
		FILE_INFO,
		FILE_LIST,
		FILE_REMOVE,
		FOLDER_MAKE,
		COUNT
	};

	extern const char* const js_names [ static_cast < int32_t > ( js::COUNT ) ];

	constexpr int32_t js_host_first = 1000;

	using js_host_function = bool ( * ) ( machine& m, int32_t code, value* args, int32_t count, value& out );

	struct js_host_table {
		const char* const* names = nullptr;
		int32_t count = 0;
		js_host_function call = nullptr;
	};

	extern js_host_table js_host_now;

	constexpr int32_t js_ui_first = 1500;

	extern js_host_table js_ui_now;

	value js_native ( heap& memory, js which, const char* text );

	value js_number_value ( double number );

	double js_number ( const value& one );

	bool js_truthy ( const value& one );

	bool js_is_object ( const value& one );

	int32_t js_int32 ( const value& one );

	void js_string ( machine& m, const value& one, base::writer& out );

	value js_text ( machine& m, const value& one );

	void js_quote ( const char* text, base::writer& out );

	void js_inspect ( machine& m, const value& one, base::writer& out, int32_t depth );

	const char* js_class_name ( const value& one );

	const char* js_error_kind ( const value& one );

	value js_error_base ( machine& m, const value& parent );

	value js_inherited ( const value& one, const char* key );

	void js_error_write ( machine& m, const value& one, base::writer& out );

	bool js_unhandled ( machine& m, const value& reason );

	value js_shared_prototype ( machine& m, const value& owner );

	bool js_listed ( const value& owner, const char* list, const value& key );

	void js_list_add ( machine& m, const value& owner, const char* list, const value& key );

	bool js_enumerable ( const value& owner, const value& key );

	bool js_object_call ( machine& m, js which, value* args, int32_t count, value& out );

	bool js_codec_call ( machine& m, js which, value* args, int32_t count, value& out );

	bool js_utf8_valid ( const char* text, int32_t size );

	bool js_in_set ( char one, const char* set );

	int32_t js_hex_digit ( char one );

	bool js_generator_step ( machine& m, js which, const value& generator, const value& given, value& item, bool& done );

	bool js_symbol ( const value& one );

	bool js_private ( const value& one );

	void js_symbol_write ( const value& one, base::writer& out );

	value js_bind ( machine& m, const value& function, const value& self );

	value js_global_value ( machine& m, const char* name );

	bool js_iterator_of ( machine& m, value& from );

	void js_inspect_group ( const value& one, base::list < base::text >& parts, int32_t indent );

	void js_inspect_at ( machine& m, const value& one, base::writer& out, int32_t level, int32_t& current );

	void js_json_break ( base::writer& out, const char* gap, int32_t level );

	void js_json ( machine& m, const value& one, base::writer& out, const char* gap = "", int32_t level = 0 );

	bool js_loose_equal ( machine& m, const value& a, const value& b );

	bool js_strict_equal ( const value& a, const value& b );

	bool js_unary ( machine& m, op how, const value& one, value& out );

	bool js_binary ( machine& m, op how, const value& a, const value& b, value& out );

	value js_key ( machine& m, const value& key );

	value js_prototype ( machine& m, const value& function );

	bool js_lookup ( machine& m, const value& owner, const value& key, value& found, bool& present );

	bool js_get ( machine& m, const value& owner, const value& key, value& out );

	bool js_set ( machine& m, const value& owner, const value& key, const value& item );

	bool js_invoke ( machine& m, const value& callee, const value* receiver, const value* args, int32_t count, value& out );

	js js_method_find ( const value& self, const char* name, bool& found );

	bool js_method ( machine& m, int32_t self, const value& name, int32_t count );

	void js_globals ( machine& m );

	value js_global ( machine& m, const char* name );

	bool js_callback ( machine& m, const value& callee, const value* args, int32_t count, value& out );

	bool js_iterable ( machine& m, value& from );

	bool js_primitive ( machine& m, const value& one, bool prefer_text, value& out );

	int64_t js_place ( const value& one, int64_t size, int64_t otherwise );

	bool js_sort ( machine& m, base::list < value >& items, const value& compare );

	bool js_array_method ( machine& m, js which, value* args, int32_t count, value& out );

	bool js_text_method ( machine& m, js which, value* args, int32_t count, value& out );

	bool js_math ( machine& m, js which, value* args, int32_t count, value& out );

	bool js_call ( machine& m, int32_t code, const char* text, value* args, int32_t count, value& out );
}