#pragma once

#include "comp/layer/layer.h"

namespace comp {
	struct marker {
		double time = 0.0;
		base::text words;
	};

	struct angle {
		uint64_t source = 0;
		double offset = 0.0;
	};

	struct exposed {
		base::text label;
		uint64_t layer = 0;
		base::text property;
	};

	struct bus {
		uint64_t id = 0;
		base::text name;
		float volume = 0.0f;
		float pan = 0.0f;
		bool muted = false;
	};

	struct tempo_grid {
		double tempo = 0.0;
		double first = 0.0;
		int32_t bar = 4;
		int32_t downbeat = 0;
	};

	struct composition {
		uint64_t id = 0;
		base::text name;
		int32_t width = 1920;
		int32_t height = 1080;
		double rate = 24.0;
		double duration = 10.0;
		double time = 0.0;
		float background [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		double shutter = 180.0;
		int32_t blur_samples = 8;
		bool hide_shy = false;
		bool blur_on = true;
		bool blend_on = true;
		double work_from = 0.0;
		double work_to = -1.0;
		base::list < marker > markers;
		base::list < exposed > controls;
		base::list < angle > angles;
		base::list < bus > buses;
		float master = 0.0f;
		tempo_grid grid;
		base::list < layer > layers;
	};

	bus* composition_bus ( composition& in, uint64_t id );

	const bus* composition_bus ( const composition& in, uint64_t id );

	layer* composition_layer ( composition& in, uint64_t id );

	layer* composition_find ( composition& in, const char* key );

	int32_t composition_index ( const composition& in, uint64_t id );

	bool composition_move ( composition& in, uint64_t id, int32_t to );

	double composition_work_start ( const composition& in );

	double composition_work_end ( const composition& in );

	void composition_write ( const composition& from, base::json& out );

	bool composition_read ( const base::json& from, composition& out );
}