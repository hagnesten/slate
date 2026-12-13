#include "proof/panel_proof/panel_proof.h"
#include "proof/workbench_proof/workbench_proof.h"
#include "actions/script/script.h"
#include "comp/project/project.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "studio/workspaces/workspaces.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void proof::pointer_carry ( draw::surface& page, float x, float y, float to_x, float to_y, double time ) {
	pointer_frame ( page, x, y, true, true, false, time );
	pointer_frame ( page, ( x + to_x ) * 0.5f, ( y + to_y ) * 0.5f, true, false, false, time + 0.01 );
	pointer_frame ( page, to_x, to_y, true, false, false, time + 0.02 );
	pointer_frame ( page, to_x, to_y, false, false, true, time + 0.03 );
	pointer_frame ( page, to_x, to_y, false, false, false, time + 0.04 );
}

bool proof::panels_move_and_resize ( ) {
	studio::frame_state kept = studio::frame_now;
	studio::workspace_plan& edit = studio::workspace_layouts [ 0 ];
	uint64_t spots = studio::stage_id ( "spot_view" );
	uint64_t bin_spot = studio::stage_id ( static_cast < int64_t > ( studio::view_kind::BIN ), spots );
	uint64_t inspector_spot = studio::stage_id ( static_cast < int64_t > ( studio::view_kind::INSPECTOR ), spots );
	draw::surface page;
	base::writer out;
	draw::rect bin;
	draw::rect inspector;
	draw::rect wider;

	comp::project_reset ( );
	actions::script_run ( "panel_reset workspace=all", out );
	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1920, 1080 );
	pointer_frame ( page, 4.0f, 1070.0f, false, false, false, 0.0 );
	pointer_frame ( page, 4.0f, 1070.0f, false, false, false, 2.0 );

	bool found = pick_spot ( bin_spot, bin ) && pick_spot ( inspector_spot, inspector );
	float started = edit.left_width;

	pointer_carry ( page, bin.x + bin.w - 1.0f, bin.y + bin.h * 0.5f, bin.x + bin.w + 95.0f, bin.y + bin.h * 0.5f, 2.1 );
	pointer_frame ( page, 4.0f, 1070.0f, false, false, false, 4.0 );

	bool widened = edit.left_width >= started + 92.0f && edit.left_width <= started + 100.0f && pick_spot ( bin_spot, wider ) && wider.w >= bin.w + 92.0f;

	pointer_carry ( page, wider.x + 40.0f, wider.y + 16.0f, inspector.x + inspector.w * 0.5f, inspector.y + inspector.h * 0.5f, 4.1 );

	bool swapped = edit.left == studio::view_kind::INSPECTOR && edit.right == studio::view_kind::BIN;
	bool placed = actions::script_run ( "panel_place slot=bottom panel=bin", out ) == 0 && edit.bottom == studio::view_kind::BIN && edit.right == studio::view_kind::TIMELINE;
	bool sized = actions::script_run ( "panel_size left=400 bottom=0.5 workspace=edit", out ) == 0 && edit.left_width == 400.0f && edit.bottom_share == 0.5f;
	bool refused = actions::script_run ( "panel_place slot=middle panel=bin", out ) == 1 && actions::script_run ( "panel_place slot=left panel=viewer", out ) == 1 && actions::script_run ( "panel_size left=20", out ) == 1;
	bool hidden = actions::script_run ( "panel_place slot=right panel=none workspace=edit", out ) == 0 && edit.right == studio::view_kind::NONE;

	pointer_frame ( page, 4.0f, 1070.0f, false, false, false, 6.0 );
	pointer_frame ( page, 4.0f, 1070.0f, false, false, false, 6.1 );

	draw::rect gone;
	bool closed = !pick_spot ( studio::stage_id ( static_cast < int64_t > ( studio::view_kind::TIMELINE ), spots ), gone ) || gone.w < 1.0f;

	actions::script_run ( "panel_reset", out );

	bool reset = edit.left == studio::view_kind::BIN && edit.right == studio::view_kind::INSPECTOR && edit.bottom == studio::view_kind::TIMELINE && edit.left_width == studio::workspace_plans [ 0 ].left_width;

	actions::script_run ( "panel_reset workspace=all", out );
	studio::stage_forget ( );
	studio::frame_now = kept;

	return found && widened && swapped && placed && sized && refused && hidden && closed && reset;
}