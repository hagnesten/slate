#pragma once

#include "fx/catalog/catalog.h"

namespace fx {
	enum class render_device {
		PROCESSOR,
		GPU
	};

	struct shade_kernel {
		const kind* of = nullptr;
		base::list < void* > passes;
		bool failed = false;
	};

	struct shading_state {
		render_device device = render_device::PROCESSOR;
		bool software = false;
		base::list < shade_kernel > kernels;
	};

	extern shading_state shading_now;

	void shading_forget ( );

	bool shading_ready ( );

	const shade_kernel* shading_kernel ( const kind& of );

	bool shade_apply ( const kind& of, draw::canvas& picture, const float values [ param_room ] [ 4 ], const context& when );

	void shading_table ( const base::list < float >& entries, draw::canvas& table );
}