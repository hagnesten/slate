#include "script/ast/ast.h"

int32_t script::tree_add ( tree& into, node_kind kind, int32_t line, int32_t column ) {
	node& made = into.nodes.emplace ( );

	made.kind = kind;
	made.line = line;
	made.column = column;

	return into.nodes.count ( ) - 1;
}

void script::tree_kid ( tree& into, int32_t parent, int32_t kid ) {
	into.nodes [ parent ].kids.push ( kid );
}