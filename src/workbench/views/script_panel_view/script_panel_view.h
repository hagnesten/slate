#pragma once

#include "studio/script_ui/script_ui.h"
#include "studio/widgets/field/field.h"
#include "draw/surface/surface.h"

namespace workbench {
	struct script_panel_record {
		int32_t id = 0;
		base::text type;
		float x = 0.0f;
		float y = 0.0f;
		float w = 0.0f;
		float h = 0.0f;
		base::text text;
		double value = 0.0;
		bool enabled = true;
		base::list < base::text > items;
		double least = 0.0;
		double most = 0.0;
		int32_t flags = 0;
		base::text name;
	};

	struct script_panel_scroll {
		script::object* root = nullptr;
		int32_t control = -1;
		float offset = 0.0f;
	};

	struct script_panel_spot {
		script::object* root = nullptr;
		int32_t control = -1;
		draw::rect area;
	};

	struct script_panel_view_state {
		int32_t chosen = 0;
		script::object* shown = nullptr;
		uint64_t editing = 0;
		studio::field_text field;
		script::object* open_root = nullptr;
		int32_t open_list = -1;
		int32_t sliding = -1;
		base::list < script_panel_scroll > scrolls;
		base::list < script_panel_spot > spots;
	};

	extern script_panel_view_state script_panel_view_now;

	bool script_panel_records ( const studio::script_ui_window& window, base::list < script_panel_record >& out );

	draw::rect script_panel_place ( const script_panel_record& one, float left, float top );

	float& script_panel_offset ( script::object* root, int32_t control );

	void script_panel_pick ( const studio::script_ui_window& window, int32_t control );

	bool script_panel_control ( const studio::script_ui_window& window, const script_panel_record& one, draw::rect area, uint64_t parent );

	void script_panel_open_list ( const studio::script_ui_window& window, const script_panel_record& one, draw::rect area );

	void script_panel_view ( draw::rect area );

	bool script_panel_inspector ( draw::rect body );
}