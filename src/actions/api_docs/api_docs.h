#pragma once

#include "actions/registry/registry.h"
#include "base/writer/writer.h"

namespace actions {
	void api_docs_cell ( base::writer& out, const char* text );

	const char* api_docs_kind ( arg_kind kind );

	void api_docs_action ( base::writer& out, const action& one );

	void api_docs_actions ( base::writer& out );

	void api_docs_shortcuts ( base::writer& out );

	bool api_docs_write ( const char* folder );

	bool api_docs_same ( const char* path, const char* expected );
}