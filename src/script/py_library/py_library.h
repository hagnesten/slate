#pragma once

#include "script/ast/ast.h"
#include "base/writer/writer.h"

namespace script {
	struct py_module_source {
		const char* name = nullptr;
		const char* needs = nullptr;
		const char* source = nullptr;
	};

	bool py_module_find ( const char* name, py_module_source& out );

	void py_library_add ( const char* name, base::list < base::text >& done, base::writer& out );

	bool py_library_build ( const tree& parsed, base::writer& out );
}