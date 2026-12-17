#pragma once

#include "script/vm/vm.h"

namespace script {
	constexpr int32_t py_base = 1000;

	enum class py : int32_t {
		PRINT,
		LEN,
		RANGE,
		STR,
		INT,
		FLOAT,
		BOOL,
		LIST,
		DICT,
		TUPLE,
		ABS,
		MIN,
		MAX,
		SUM,
		SORTED,
		REVERSED,
		ENUMERATE,
		ZIP,
		ANY,
		ALL,
		ROUND,
		REPR,
		MAP,
		FILTER,
		CHR,
		ORD,
		ISINSTANCE,
		POW,
		DIVMOD,
		EXCEPTION,
		LIST_APPEND,
		LIST_EXTEND,
		LIST_INSERT,
		LIST_POP,
		LIST_REMOVE,
		LIST_INDEX,
		LIST_COUNT,
		LIST_SORT,
		LIST_REVERSE,
		LIST_CLEAR,
		LIST_COPY,
		STR_UPPER,
		STR_LOWER,
		STR_STRIP,
		STR_LSTRIP,
		STR_RSTRIP,
		STR_SPLIT,
		STR_JOIN,
		STR_REPLACE,
		STR_STARTSWITH,
		STR_ENDSWITH,
		STR_FIND,
		STR_COUNT,
		STR_FORMAT,
		STR_TITLE,
		STR_CAPITALIZE,
		STR_ISDIGIT,
		STR_ISALPHA,
		STR_ZFILL,
		STR_CENTER,
		STR_LJUST,
		STR_RJUST,
		STR_PARTITION,
		STR_RPARTITION,
		STR_SPLITLINES,
		STR_RSPLIT,
		STR_RFIND,
		STR_INDEX,
		STR_RINDEX,
		STR_SWAPCASE,
		STR_CASEFOLD,
		STR_EXPANDTABS,
		STR_REMOVEPREFIX,
		STR_REMOVESUFFIX,
		STR_ISUPPER,
		STR_ISLOWER,
		STR_ISSPACE,
		STR_ISALNUM,
		STR_ISNUMERIC,
		STR_ISDECIMAL,
		STR_ISIDENTIFIER,
		STR_ISPRINTABLE,
		STR_ISTITLE,
		STR_ISASCII,
		STR_FORMAT_MAP,
		STR_TRANSLATE,
		STR_MAKETRANS,
		DICT_KEYS,
		DICT_VALUES,
		DICT_ITEMS,
		DICT_GET,
		DICT_UPDATE,
		DICT_POP,
		DICT_SETDEFAULT,
		DICT_CLEAR,
		DICT_COPY,
		DICT_POPITEM,
		DICT_FROMKEYS,
		MATH_SQRT,
		MATH_FLOOR,
		MATH_CEIL,
		MATH_SIN,
		MATH_COS,
		MATH_TAN,
		MATH_ATAN2,
		MATH_LOG,
		MATH_EXP,
		MATH_POW,
		MATH_FABS,
		MATH_RADIANS,
		MATH_DEGREES,
		MATH_HYPOT,
		MATH_ISCLOSE,
		MATH_ASIN,
		MATH_ACOS,
		MATH_ATAN,
		MATH_SINH,
		MATH_COSH,
		MATH_TANH,
		MATH_ASINH,
		MATH_ACOSH,
		MATH_ATANH,
		MATH_LOG2,
		MATH_LOG10,
		MATH_LOG1P,
		MATH_EXPM1,
		MATH_EXP2,
		MATH_CBRT,
		MATH_TRUNC,
		MATH_FACTORIAL,
		MATH_GCD,
		MATH_LCM,
		MATH_COMB,
		MATH_PERM,
		MATH_PROD,
		MATH_ISQRT,
		MATH_COPYSIGN,
		MATH_FMOD,
		MATH_MODF,
		MATH_FREXP,
		MATH_LDEXP,
		MATH_FSUM,
		MATH_ISFINITE,
		MATH_ISINF,
		MATH_ISNAN,
		MATH_DIST,
		MATH_ERF,
		MATH_ERFC,
		MATH_GAMMA,
		MATH_LGAMMA,
		MATH_REMAINDER,
		MATH_NEXTAFTER,
		MATH_ULP,
		MATH_SUMPROD,
		MATH_FMA,
		JSON_DUMPS,
		JSON_LOADS,
		SLATE_PROJECT,
		FORMAT_VALUE,
		SLICE,
		DELETE,
		TYPE,
		HASATTR,
		GETATTR,
		SETATTR,
		STATICMETHOD,
		CLASSMETHOD,
		PROPERTY,
		PYCLASS,
		PYSUPER,
		PYUNBOUND,
		PYNAMESPACE,
		ISSUBCLASS,
		PYMODULE,
		ASCII,
		BIN,
		HEX,
		OCT,
		CALLABLE,
		DELATTR,
		HASH,
		ID,
		VARS,
		DIR,
		GLOBALS,
		INPUT,
		SETSLICE,
		DELSLICE,
		BLANK_INSTANCE,
		FILE_READ,
		FILE_WRITE,
		FRAMES,
		HANDLED,
		UNPACK_STAR,
		FILE_EXISTS,
		MT_SEED,
		MT_BITS,
		MT_RANDOM,
		MT_ENTROPY,
		BYTES_TYPE,
		BYTEARRAY_TYPE,
		HASH_DIGEST,
		HASH_PBKDF2,
		STRUCT_CALL,
		BINASCII_CALL,
		SYSTEM_CALL,
		REGEX_CALL,
		UNICODEDATA_CALL,
		NOT_IMPLEMENTED,
		ELLIPSIS,
		PYANNOTATE,
		PYANNOTATED,
		NEXT_ITEM,
		TYPE_NEW,
		TYPE_DUNDER,
		SET,
		FROZENSET,
		SET_ADD,
		SET_REMOVE,
		SET_DISCARD,
		SET_POP,
		SET_CLEAR,
		SET_COPY,
		SET_UPDATE,
		SET_INTERSECTION_UPDATE,
		SET_DIFFERENCE_UPDATE,
		SET_SYMMETRIC_DIFFERENCE_UPDATE,
		SET_UNION,
		SET_INTERSECTION,
		SET_DIFFERENCE,
		SET_SYMMETRIC_DIFFERENCE,
		SET_ISSUBSET,
		SET_ISSUPERSET,
		SET_ISDISJOINT,
		GEN_SEND,
		GEN_THROW,
		GEN_CLOSE,
		NUM_TO_BYTES,
		NUM_FROM_BYTES,
		NUM_BIT_LENGTH,
		NUM_BIT_COUNT,
		NUM_AS_INTEGER_RATIO,
		NUM_IS_INTEGER,
		NUM_CONJUGATE,
		NUM_HEX,
		NUM_FROMHEX,
		STR_ENCODE,
		BYTES_DECODE,
		BYTES_HEX,
		BYTES_FROMHEX,
		BYTES_COUNT,
		BYTES_FIND,
		BYTES_RFIND,
		BYTES_INDEX,
		BYTES_RINDEX,
		BYTES_STARTSWITH,
		BYTES_ENDSWITH,
		BYTES_REPLACE,
		BYTES_SPLIT,
		BYTES_RSPLIT,
		BYTES_JOIN,
		BYTES_STRIP,
		BYTES_LSTRIP,
		BYTES_RSTRIP,
		BYTES_PARTITION,
		BYTES_RPARTITION,
		BYTES_UPPER,
		BYTES_LOWER,
		BYTES_SWAPCASE,
		BYTES_TITLE,
		BYTES_CAPITALIZE,
		BYTES_CENTER,
		BYTES_LJUST,
		BYTES_RJUST,
		BYTES_ZFILL,
		BYTES_EXPANDTABS,
		BYTES_SPLITLINES,
		BYTES_REMOVEPREFIX,
		BYTES_REMOVESUFFIX,
		BYTES_ISALNUM,
		BYTES_ISALPHA,
		BYTES_ISASCII,
		BYTES_ISDIGIT,
		BYTES_ISLOWER,
		BYTES_ISSPACE,
		BYTES_ISTITLE,
		BYTES_ISUPPER,
		BYTES_TRANSLATE,
		BYTES_MAKETRANS,
		BYTES_APPEND,
		BYTES_EXTEND,
		BYTES_INSERT,
		BYTES_POP,
		BYTES_REMOVE,
		BYTES_REVERSE,
		BYTES_CLEAR,
		BYTES_COPY,
		COUNT
	};

	constexpr int32_t py_global_count = 29;

	struct py_args {
		value* items = nullptr;
		int32_t count = 0;
		value* named = nullptr;
		bool unbound = false;
		const char* label = nullptr;
	};

	struct py_format_state {
		int32_t next = 0;
		int32_t mode = 0;
	};

	extern const char* const py_names [ static_cast < int32_t > ( py::COUNT ) ];

	value py_native ( heap& memory, py which, const char* text );

	bool py_type_code ( py which );

	value py_global ( machine& m, const char* name );

	py py_method_find ( const value& self, const char* name, bool& found );

	bool py_module_member ( machine& m, const char* module, const char* member, value& out );

	void py_str ( const value& one, base::writer& out );

	void py_repr ( const value& one, base::writer& out );

	void py_json ( const value& one, base::writer& out );

	bool py_iterate ( machine& m, const value& from, base::list < value >& out );

	bool py_call_value ( machine& m, const value& callee, const value* args, int32_t count, value& out );

	bool py_sequence_iter ( machine& m, const value& self, value& out, bool& found );

	bool py_format_spec ( machine& m, const value& one, const char* spec, base::writer& out );

	double py_round_even ( double value, int64_t places );

	uint64_t py_multiply_mod ( uint64_t a, uint64_t b, uint64_t modulus );

	value py_keyword ( const py_args& given, const char* name );

	bool py_need ( machine& m, const char* name, const py_args& given, int32_t least, int32_t most );

	value py_new_text ( machine& m, base::writer& text );

	bool py_object_call ( machine& m, py which, py_args& given, value& out );

	bool py_less ( machine& m, const value& a, const value& b, bool& out );

	bool py_sort ( machine& m, base::list < value >& items, base::list < value >& keys, bool reverse );

	bool py_text_method ( machine& m, py which, py_args& given, value& out );

	bool py_percent ( machine& m, const value& pattern, const value& given, value& out );

	void py_ascii_text ( const char* text, int32_t size, base::writer& out );

	void py_text_span ( const py_args& given, int32_t first, const char* text, int32_t size, int32_t& from, int32_t& to );

	bool py_text_is ( py which, const char* text, int32_t size );

	bool py_list_method ( machine& m, py which, py_args& given, value& out );

	bool py_dict_method ( machine& m, py which, py_args& given, value& out );

	bool py_format_method ( machine& m, py_args& given, value& out );

	bool py_format_field ( machine& m, py_args& given, const char* field, int32_t size, py_format_state& state, value& out );

	bool py_format_render ( machine& m, py_args& given, const char* pattern, int32_t size, py_format_state& state, int32_t depth, base::writer& text );

	bool py_slice_value ( machine& m, py_args& given, value& out );

	bool py_call ( machine& m, int32_t code, const char* text, value* args, int32_t count, value& out );
}