#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace host {
	struct child_process {
		intptr_t process = 0;
		intptr_t output = -1;
		bool running = false;
		int32_t code = -1;
		base::list < char > pending;
	};

	bool process_available ( );

	bool process_self ( base::writer& out );

	bool process_start ( const base::list < base::text >& arguments, child_process& into );

	bool process_detach ( const base::list < base::text >& arguments );

	void process_command ( const base::list < base::text >& arguments, base::writer& line );

	void process_lines ( child_process& from, base::list < base::text >& out );

	bool process_running ( child_process& from );

	void process_stop ( child_process& from );
}