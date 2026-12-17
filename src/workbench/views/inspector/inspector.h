#pragma once

#include "draw/surface/surface.h"
#include "comp/composition/composition.h"
#include "studio/widgets/field/field.h"

namespace workbench {
	struct inspector_state {
		uint64_t drag = 0;
		float start_x = 0.0f;
		float start_value = 0.0f;
		bool marked = false;
		float scroll = 0.0f;
		bool helping = false;
		uint64_t picking = 0;
		uint64_t editing = 0;
		studio::field_text draft;
		base::text note;
		draw::rect language_anchor;
		uint64_t language_field = 0;
	};

	extern inspector_state inspector_now;

	void inspector_caption ( draw::rect row, const char* text );

	void inspector_value ( draw::rect cell, const char* text );

	void inspector_property ( comp::composition& in, comp::layer& on, comp::property& which, const char* path, draw::rect row, const char* label = nullptr );

	void inspector_choice ( uint64_t id, draw::rect row, const char* name, const char* value, const char* command );

	uint64_t inspector_property_id ( const comp::layer& on, const char* path );

	void inspector_expression ( comp::layer& on, const char* path, draw::rect& column, float tall );

	void inspector_insert ( const char* text );

	void inspector_language_open ( uint64_t field_id, draw::rect anchor );

	void inspector_language ( uint64_t field_id, draw::rect area );

	int32_t inspector_pick ( uint64_t id, draw::rect& column, float tall, const char* name, const char* value, const char* const* options, int32_t count, int32_t chosen );

	bool inspector_scene ( comp::composition& in, comp::layer& on, draw::rect& column, float tall, uint64_t id );

	void inspector_fact ( draw::rect row, const char* name, const char* value );

	void inspector_fact_flush ( draw::rect row, const char* name, const char* value );

	void inspector_layer ( comp::composition& in, comp::layer& on, draw::rect body );

	void inspector_controls ( comp::composition& in, draw::rect body );

	void inspector_help ( comp::composition* open, comp::layer* chosen, draw::rect body );

	void inspector_view ( draw::rect area );
}