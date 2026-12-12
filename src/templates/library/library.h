#pragma once

#include "base/writer/writer.h"

namespace templates {
	struct design {
		const char* name = nullptr;
		const char* title = nullptr;
		const char* group = nullptr;
		const char* about = nullptr;
		const char* script = nullptr;
	};

	struct choices {
		const char* comp = "";
		const char* title = "";
		const char* subtitle = "";
		const char* color = "";
		const char* background = "";
	};

	extern const design designs [ ];

	extern const int32_t design_count;

	const design* library_find ( const char* name );

	void library_fill ( const design& from, const choices& with, base::writer& out );
}