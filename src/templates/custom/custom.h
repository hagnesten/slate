#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace templates {
	struct custom {
		base::text name;
		base::text title;
		base::text group;
		base::text about;
		base::text body;
	};

	struct custom_state {
		base::list < custom > items;
		base::text folder;
		bool open = false;
	};

	extern custom_state custom_now;

	void custom_default_folder ( base::writer& out );

	void custom_file ( base::writer& out );

	void custom_slug ( const char* title, base::writer& out );

	void custom_open ( const char* folder );

	void custom_close ( );

	bool custom_store ( );

	custom* custom_find ( const char* name );

	bool custom_remove ( const char* name );
}