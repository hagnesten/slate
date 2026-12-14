#pragma once

#include "base/json/json.h"

namespace studio {
	bool reveal_with ( const char* what, base::json& result, base::writer& error );

	bool view_reveal ( const base::json& args, base::json& result, base::writer& error );

	bool reveal_position ( const base::json& args, base::json& result, base::writer& error );

	bool reveal_scale ( const base::json& args, base::json& result, base::writer& error );

	bool reveal_rotation ( const base::json& args, base::json& result, base::writer& error );

	bool reveal_opacity ( const base::json& args, base::json& result, base::writer& error );

	bool reveal_anchor ( const base::json& args, base::json& result, base::writer& error );

	bool reveal_keyed ( const base::json& args, base::json& result, base::writer& error );

	bool reveal_effects ( const base::json& args, base::json& result, base::writer& error );

	bool reveal_masks ( const base::json& args, base::json& result, base::writer& error );

	bool view_columns ( const base::json& args, base::json& result, base::writer& error );

	bool view_bin_search ( const base::json& args, base::json& result, base::writer& error );

	bool view_theme ( const base::json& args, base::json& result, base::writer& error );

	bool view_motion ( const base::json& args, base::json& result, base::writer& error );

	bool view_workspace ( const base::json& args, base::json& result, base::writer& error );

	bool view_finder ( const base::json& args, base::json& result, base::writer& error );

	bool play_toggle ( const base::json& args, base::json& result, base::writer& error );

	bool view_graph ( const base::json& args, base::json& result, base::writer& error );

	bool view_timeline ( const base::json& args, base::json& result, base::writer& error );

	bool view_angles ( const base::json& args, base::json& result, base::writer& error );

	bool scope_read ( const base::json& args, base::json& result, base::writer& error );

	bool scope_view ( const base::json& args, base::json& result, base::writer& error );

	bool timeline_tool_pick ( const base::json& args, base::json& result, base::writer& error );

	bool graph_mode ( const base::json& args, base::json& result, base::writer& error );

	bool inspector_open ( const base::json& args, base::json& result, base::writer& error );

	bool play_sound ( const base::json& args, base::json& result, base::writer& error );

	bool play_stop ( const base::json& args, base::json& result, base::writer& error );

	bool play_back ( const base::json& args, base::json& result, base::writer& error );

	bool play_start ( const base::json& args, base::json& result, base::writer& error );

	bool play_end ( const base::json& args, base::json& result, base::writer& error );

	bool view_help ( const base::json& args, base::json& result, base::writer& error );

	bool view_watch ( const base::json& args, base::json& result, base::writer& error );

	bool view_state ( const base::json& args, base::json& result, base::writer& error );

	bool node_graph ( const base::json& args, base::json& result, base::writer& error );

	bool node_view_show ( const base::json& args, base::json& result, base::writer& error );

	void view_actions_add ( );
}