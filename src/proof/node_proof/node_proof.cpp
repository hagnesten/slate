#include "proof/node_proof/node_proof.h"
#include "proof/workbench_proof/workbench_proof.h"
#include "workbench/views/node_view/node_view.h"
#include "comp/nodes/nodes.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "studio/workspaces/workspaces.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool proof::node_view_links_a_composition ( ) {
	studio::frame_state kept = studio::frame_now;
	base::writer out;
	draw::surface page;
	draw::rect card;

	comp::project_reset ( );

	const char* script = "comp_create name=Badge width=64 height=64 duration=2\nlayer_add_solid name=Dot color=#e6c34a width=20 height=20\ncomp_create name=Card width=160 height=90 duration=2\nlayer_add_solid name=Back color=#202840 width=160 height=90\nlayer_add_comp source=Badge\nlayer_add_null name=Rig\nlayer_add_text text=Slate name=Title\nlayer_set parent=Rig\nlayer_add_shape name=Wipe shape=rectangle width=80\nlayer_select layer=Title\nlayer_set matte=Wipe\nnode_graph";
	bool built = actions::script_run ( script, out ) == 0;
	const char* said = out.get ( );
	bool listed = built && base::find ( said, "\"count\":7" ) >= 0 && base::find ( said, "{\"from\":\"Wipe\",\"to\":\"Title\",\"kind\":\"matte\"}" ) >= 0 && base::find ( said, "{\"from\":\"Rig\",\"to\":\"Title\",\"kind\":\"parent\"}" ) >= 0 && base::find ( said, "{\"from\":\"Badge\",\"to\":\"Badge\",\"kind\":\"source\"}" ) >= 0 && base::find ( said, "{\"from\":\"Back\",\"to\":\"Card\",\"kind\":\"feeds\"}" ) >= 0;
	comp::composition* in = comp::project_find ( "Card" );
	base::writer refused;
	bool refuses = actions::script_run ( "node_view slot=middle\nnode_graph comp=Nowhere", refused ) == 2;

	out.clear ( );

	bool shown = in && actions::script_run ( "node_view", out ) == 0 && studio::workspace_layouts [ static_cast < int32_t > ( studio::frame_now.active ) ].bottom == studio::view_kind::NODES;

	studio::stage_forget ( );
	draw::surface_size ( page, 1920, 1080 );
	pointer_frame ( page, 4.0f, 1070.0f, false, false, false, 0.0 );
	pointer_frame ( page, 4.0f, 1070.0f, false, false, false, 2.0 );

	bool drawn = workbench::node_view_now.drawn == 7;
	const comp::layer* back = in ? comp::composition_find ( *in, "Back" ) : nullptr;
	bool found = back && pick_spot ( studio::stage_id ( static_cast < int64_t > ( back->id ) * 4 + static_cast < int64_t > ( comp::node_kind::LAYER ), studio::stage_id ( "node_view" ) ), card );

	if ( found )
		pointer_click ( page, card.x + card.w * 0.5f, card.y + card.h * 0.5f, 2.1 );

	bool selected = found && comp::project_now.selected == back->id;

	studio::workspace_reset ( studio::frame_now.active );
	studio::stage_forget ( );
	studio::frame_now = kept;
	comp::project_reset ( );

	return listed && refuses && shown && drawn && selected;
}