#include "script/code/code.h"

int32_t script::code_emit ( proto& into, code_op what, int32_t line, int32_t column ) {
	into.code.push ( static_cast < int32_t > ( what ) );
	into.lines.push ( line );
	into.columns.push ( column );
	into.file_marks.push ( into.file );

	return into.code.count ( ) - 1;
}

void script::code_arg ( proto& into, int32_t argument ) {
	into.code.push ( argument );
	into.lines.push ( into.lines.empty ( ) ? 0 : into.lines.back ( ) );
	into.columns.push ( into.columns.empty ( ) ? 0 : into.columns.back ( ) );
	into.file_marks.push ( into.file );
}

int32_t script::code_constant ( proto& into, const value& item ) {
	for ( int32_t i = 0; i < into.constants.count ( ); i++ ) {
		const value& each = into.constants [ i ];

		if ( each.type == item.type && ( ( item.type == kind::INT && each.whole == item.whole && each.flag == item.flag ) || ( item.type == kind::REAL && each.real == item.real ) || ( ( item.type == kind::TEXT || item.type == kind::BYTES ) && same ( each, item ) ) ) )
			return i;
	}

	into.constants.push ( item );

	return into.constants.count ( ) - 1;
}

const char* script::code_name ( code_op what ) {
	const char* names [ 57 ] = { "constant", "none", "true", "false", "pop", "dup", "get_local", "set_local", "get_up", "set_up", "get_global", "set_global", "unary", "binary", "jump", "jump_false", "jump_false_keep", "jump_true_keep", "call", "method", "return", "closure", "close", "list", "map", "index", "set_index", "member", "set_member", "next", "swap", "try", "untry", "raise", "match", "default", "tuple", "module", "append", "unpack", "new", "jump_nullish", "jump_present_keep", "push_into", "extend", "merge", "apply", "delete_member", "delete_index", "define", "get_global_soft", "yield", "keep_defaults", "default_kept", "delegate_start", "delegate_step", "match_types" };
	int32_t at = static_cast < int32_t > ( what );

	return at >= 0 && at < 57 ? names [ at ] : "?";
}

int32_t script::code_operands ( code_op what ) {
	const int8_t counts [ 57 ] = { 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 3, 0, 1, 1, 1, 1, 0, 0, 1, 1, 3, 0, 1, 0, 0, 1, 2, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 2, 0, 0, 0 };
	int32_t at = static_cast < int32_t > ( what );

	return at >= 0 && at < 57 ? counts [ at ] : -1;
}