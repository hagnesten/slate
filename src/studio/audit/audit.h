#pragma once

#include "draw/surface/surface.h"
#include "base/writer/writer.h"

namespace studio {
	struct audit_mark {
		draw::rect text;
		draw::rect room;
		const char* words = nullptr;
		bool trimmed = false;
	};

	struct audit_state {
		bool on = false;
		bool loose = false;
		base::list < audit_mark > marks;
		base::list < draw::rect > boxes;
	};

	extern audit_state audit_now;

	void audit_text ( draw::rect text, draw::rect room, const char* words, bool trimmed );

	void audit_box ( draw::rect box );

	int32_t audit_check ( int32_t width, int32_t height, base::writer& report );

	int32_t audit_all ( base::writer& report );
}