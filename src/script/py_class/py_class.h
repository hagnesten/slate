#pragma once

#include "script/vm/vm.h"

namespace script {
	constexpr int32_t py_role_plain = 0;

	constexpr int32_t py_role_static = 1;

	constexpr int32_t py_role_class = 2;

	constexpr int32_t py_role_property = 3;

	constexpr int32_t py_role_super = 1;

	bool py_class_make ( machine& m, const value* args, int32_t count, value& out );

	bool py_class_linearize ( machine& m, object* made, const base::list < value >& bases );

	bool py_class_find_after ( const value& cls, const value& after, const char* name, value& out );

	bool py_stop_iteration ( const value& one );

	bool py_property_with ( machine& m, const value& property, const char* part, const value& function, value& out );

	bool py_iter_check ( machine& m, const value& iterator );

	bool py_iter_step ( machine& m, const value& iterator, value& item, bool& done );

	void py_absorb ( machine& m, int32_t depth, int32_t height, int32_t guards );

	bool py_is_exception ( const value& one );

	bool py_exception_matches ( const value& error, const char* wanted );

	bool py_exception_class_matches ( const value& kind_value, const char* wanted, int32_t depth );

	void py_exception_text ( const value& error, bool repr, base::writer& out );

	value py_exception_args ( machine& m, const value* args, int32_t count, bool named );

	bool py_super_make ( machine& m, const value* args, int32_t count, value& out );

	bool py_role_make ( machine& m, const value& function, int32_t role, value& out );

	bool py_class_find ( const value& start, const char* name, value& out );

	bool py_is_subclass ( const value& cls, const value& wanted );

	value py_bind ( machine& m, const value& function, const value& self );

	bool py_attribute ( machine& m, const value& owner, const char* name, value& out, bool& found );

	bool py_attribute_set ( machine& m, const value& owner, const char* name, const value& item );

	bool py_attribute_store ( machine& m, const value& owner, const char* name, const value& item );

	bool py_method ( machine& m, int32_t self, const char* name, int32_t count, bool named );

	bool py_instantiate ( machine& m, int32_t base, int32_t count, bool named );

	bool py_dunder ( machine& m, const value& self, const char* name, const value* args, int32_t count, value& out, bool& found );

	bool py_is_not_implemented ( const value& one );

	bool py_binary_dunder ( machine& m, op how, const value& a, const value& b, value& out, bool& handled );

	bool py_has_objects ( const value& one, int32_t depth );

	bool py_show ( machine& m, const value& one, base::writer& out, bool repr );
}