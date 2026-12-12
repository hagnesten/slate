#pragma once

#include "comp/project/project.h"

namespace actions {
	void edit_move ( comp::layer& which, double by );

	int32_t edit_push ( comp::composition& in, uint64_t skip, double from, double by );

	comp::layer* edit_neighbor ( comp::composition& in, const comp::layer& of, bool after );

	bool edit_ripple ( const base::json& args, base::json& result, base::writer& error );

	bool edit_roll ( const base::json& args, base::json& result, base::writer& error );

	bool edit_slip ( const base::json& args, base::json& result, base::writer& error );

	bool edit_slide ( const base::json& args, base::json& result, base::writer& error );

	bool edit_ripple_delete ( const base::json& args, base::json& result, base::writer& error );

	bool edit_gap ( const base::json& args, base::json& result, base::writer& error );

	comp::layer* edit_sound_of ( comp::composition& in, uint64_t id, base::writer& error );

	bool audio_detach ( const base::json& args, base::json& result, base::writer& error );

	bool edit_split_cut ( const base::json& args, base::json& result, base::writer& error, bool early );

	bool edit_j_cut ( const base::json& args, base::json& result, base::writer& error );

	bool edit_l_cut ( const base::json& args, base::json& result, base::writer& error );

	bool edit_place ( const base::json& args, base::json& result, base::writer& error, bool insert );

	bool edit_insert ( const base::json& args, base::json& result, base::writer& error );

	bool edit_overwrite ( const base::json& args, base::json& result, base::writer& error );

	void edit_actions_add ( );
}