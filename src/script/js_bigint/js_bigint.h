#pragma once

#include "script/vm/vm.h"

namespace script {
	value js_big_make ( heap& memory, bool negative, const limbs& digits );

	value js_big_value ( heap& memory, const value& one );

	bool js_big_from ( machine& m, const value& one, value& out );

	bool js_big_binary ( machine& m, op how, const value& a, const value& b, value& out );

	bool js_big_unary ( machine& m, op how, const value& one, value& out );

	bool js_big_order ( const value& a, const value& b, int32_t& order );

	void js_big_text ( const value& one, int32_t radix, base::writer& out );

	value js_big_from_bits ( heap& memory, uint64_t bits, bool is_signed );

	uint64_t js_big_bits ( const value& one );
}