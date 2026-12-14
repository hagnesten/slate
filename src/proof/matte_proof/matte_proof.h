#pragma once

#include "base/writer/writer.h"

namespace proof {
	void temp_path ( const char* name, base::writer& out );

	bool masks_cut_layers ( );

	bool masks_feather_expand_and_animate ( );

	bool track_mattes_cut_layers ( );

	bool paths_and_strokes_draw ( );

	bool compositions_nest ( );

	bool footage_imports_and_draws ( );

	bool import_dialog_waits_for_the_window ( );

	bool finder_completes_paths ( );
}