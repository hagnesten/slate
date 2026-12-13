#pragma once

#include "draw/path/path.h"

namespace proof {
	float cover_sum ( const draw::cover& from );

	bool blend_modes_match_their_formulas ( );

	bool unscaled_places_stay_sharp ( );

	bool paths_cover_the_right_area ( );

	bool strokes_have_their_width ( );

	bool shape_layers_draw_and_animate ( );

	bool text_layers_draw_words ( );

	bool blend_modes_change_the_frame ( );

	bool shapes_and_text_survive_saving ( );

	bool svg_pictures_draw_their_shapes ( );

	bool gpu_matches_the_processor ( );

	bool gpu_blends_match_the_processor ( );
}