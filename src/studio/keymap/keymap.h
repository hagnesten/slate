#pragma once

#include "studio/command/command.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace studio {
	struct keymap_entry {
		const char* name = nullptr;
		const char* keys = nullptr;
	};

	struct keymap_state {
		base::list < keymap_entry > defaults;
		base::text folder;
		bool open = false;
		bool captured = false;
		bool capturing = false;
	};

	extern keymap_state keymap_now;

	const char* keymap_keep ( const char* text );

	void keymap_capture_defaults ( );

	const char* keymap_default ( const char* name );

	void keymap_name ( const shortcut& keys, base::writer& out );

	bool keymap_normal ( const char* given, base::writer& out );

	const actions::action* keymap_holder ( const char* keys, const char* except );

	void keymap_file ( base::writer& out );

	void keymap_open ( const char* folder );

	void keymap_apply ( const char* only );

	void keymap_adopt ( actions::action& one );

	void keymap_keep_absent ( base::json& list );

	bool keymap_store ( );
}