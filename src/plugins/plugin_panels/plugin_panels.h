#pragma once

#include "plugins/plugin_host/plugin_host.h"
#include "draw/surface/surface.h"
#include "base/json/json.h"

struct slate_ui {
	draw::rect area;
	float y = 0.0f;
	float row = 0.0f;
	int32_t columns = 1;
	int32_t column = 0;
	uint64_t id = 0;
	int32_t index = 0;
	bool drawing = true;
	const char* pressed = nullptr;
	bool hit = false;
};

namespace plugins {
	struct panel_entry {
		int32_t plugin = -1;
		int32_t part = -1;
		const char* name = "";
		const char* title = "";
		const char* about = "";
		bool script = false;
		bool missing = false;
		base::json items;
	};

	struct panel_state {
		base::list < panel_entry > entries;
		slate_ui_calls calls;
		bool calls_ready = false;
	};

	struct panel_job {
		const slate_panel* panel = nullptr;
		slate_ui* ui = nullptr;
	};

	extern panel_state panels_now;

	void panel_calls_fill ( );

	draw::rect panel_cell ( slate_ui* ui, float tall );

	void ui_heading ( slate_ui* ui, const char* text );

	void ui_text ( slate_ui* ui, const char* text );

	int ui_button ( slate_ui* ui, const char* label );

	int ui_toggle ( slate_ui* ui, const char* label, int on );

	float ui_slider ( slate_ui* ui, const char* label, float value, float least, float most );

	void ui_columns ( slate_ui* ui, int count );

	void panel_add_native ( int32_t plugin, int32_t part );

	void panel_add_script ( int32_t plugin, const base::json& entry );

	int32_t panel_find ( const char* name );

	void panel_job_call ( void* user );

	void panel_forget_script ( int32_t plugin );

	int32_t panel_count ( int32_t plugin );

	bool panel_script_item ( slate_ui& ui, const base::json& item, base::writer& answer );

	bool panel_run ( int32_t index, slate_ui& ui, base::writer& answer );
}