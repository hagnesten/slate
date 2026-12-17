#pragma once

#include "script/js_builtins/js_builtins.h"

namespace script {
	constexpr int32_t js_role_buffer = 13;

	constexpr int32_t js_role_view = 14;

	constexpr int32_t js_data_view = -1;

	int32_t js_typed_size ( int32_t kind );

	bool js_is_view ( const value& one );

	bool js_is_buffer ( const value& one );

	value js_buffer_make ( machine& m, int64_t size, const value& prototype );

	value js_view_make ( machine& m, int32_t kind, const value& buffer, int64_t offset, int64_t length, const value& prototype );

	bool js_view_fields ( const value& view, value& buffer, int64_t& offset, int64_t& length, int32_t& kind );

	constexpr int32_t js_big_int64 = 9;

	constexpr int32_t js_big_uint64 = 10;

	value js_bytes_read ( heap& memory, const char* bytes, int32_t kind, bool little );

	void js_bytes_write ( char* bytes, int32_t kind, double number, bool little );

	void js_bytes_write_bits ( char* bytes, int32_t size, uint64_t bits, bool little );

	bool js_typed_store ( machine& m, char* bytes, int32_t kind, const value& item, bool little );

	bool js_view_index ( const value& key, int64_t& index );

	bool js_view_get ( machine& m, const value& view, int64_t index, value& out );

	bool js_view_set ( machine& m, const value& view, int64_t index, const value& item );

	void js_buffer_write_contents ( const value& buffer, base::writer& out );

	bool js_typed_call ( machine& m, js which, value* args, int32_t count, value& out );
}