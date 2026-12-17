#pragma once

#include "script/py_builtins/py_builtins.h"

namespace script {
	value py_meta_of ( const value& cls );

	bool py_is_metaclass ( const value& cls );

	bool py_super_start ( const value& target, const value& after, value& out );

	bool py_class_finish ( machine& m, const value& cls, const value& keywords );

	bool py_type_new_class ( machine& m, const value& meta, const value* args, int32_t count, bool named, value& out );

	bool py_class_build ( machine& m, const value* args, int32_t count, value& out );

	bool py_class_dunder ( machine& m, const value& cls, const char* name, const value* args, int32_t count, value& out, bool& found );

	bool py_meta_ready ( const value& one );

	bool py_annotate ( machine& m, bool attach, py_args& given, value& out );

	bool py_own_annotations ( machine& m, const value& owner, value& out );
}