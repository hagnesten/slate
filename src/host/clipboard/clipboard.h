#pragma once

#include "base/writer/writer.h"

namespace host {
	struct clipboard_state {
		base::writer kept;
	};

	extern clipboard_state clipboard_now;

	void clipboard_put ( const char* text );

	void clipboard_take ( base::writer& out );
}