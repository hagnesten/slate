#include "workbench/views/tracker/tracker.h"
#include "workbench/views/inspector/inspector.h"
#include "comp/project/project.h"
#include "studio/finder/finder.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/icons/icons.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void workbench::tracker_view ( draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	draw::rect body = studio::pane ( area, "Tracker", open ? open->name.get ( ) : nullptr, draw::icon::TRACK );
	float tall = studio::px ( 28.0f );
	uint64_t id = studio::stage_id ( "tracker" );
	int32_t tracks = 0;

	if ( !open ) {
		studio::pane_hint ( body, "Tracker", "Opens with a composition" );

		return;
	}

	inspector_caption ( studio::cut_top ( body, tall ), "Tools" );
	inspector_choice ( studio::stage_id ( "point", id ), studio::cut_top ( body, tall ), "Follow a spot", "Track", "track_point x= y=" );
	inspector_choice ( studio::stage_id ( "steady", id ), studio::cut_top ( body, tall ), "Hold a layer still", "Stabilize", "track_stabilize track=" );
	inspector_choice ( studio::stage_id ( "attach", id ), studio::cut_top ( body, tall ), "Make a layer follow", "Attach", "track_attach track=" );
	inspector_choice ( studio::stage_id ( "plane", id ), studio::cut_top ( body, tall ), "Pin onto a surface", "Plane", "track_plane corners=" );
	inspector_choice ( studio::stage_id ( "warp", id ), studio::cut_top ( body, tall ), "Smooth a shaky shot", "Warp", "stabilize_warp smoothness=" );
	inspector_choice ( studio::stage_id ( "camera", id ), studio::cut_top ( body, tall ), "Solve the camera", "Camera", "camera_track points=" );
	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );
	inspector_caption ( studio::cut_top ( body, tall ), "Tracks" );

	for ( const comp::layer& each : open->layers ) {
		const comp::property* path = comp::layer_property ( each, "position" );
		base::writer note;

		if ( each.kind != comp::layer_kind::EMPTY || !base::starts ( each.name.get ( ), "Track" ) || !path || body.h < tall )
			continue;

		draw::rect row = studio::cut_top ( body, tall );
		uint64_t row_id = studio::stage_id ( static_cast < int64_t > ( each.id ), id );
		bool chosen = comp::project_now.selected == each.id;

		tracks++;
		note.number ( path->keys.count ( ) ).add ( " frames" );
		draw::fill ( target, row, studio::ink ( chosen ? studio::tone::RAISED : studio::tone::HOVER, chosen ? 1.0f : studio::stage_glow ( row_id, row ) * 0.6f ) );
		draw::icon_draw ( target, draw::icon::TRACK, row.x + studio::px ( 12.0f ), row.y + ( row.h - studio::px ( 16.0f ) ) * 0.5f, studio::px ( 16.0f ), studio::ink ( chosen ? studio::tone::ACCENT : studio::tone::INK_SOFT ) );

		float wide = studio::label_width ( note.get ( ), draw::type_role::NUMBERS );

		studio::label ( draw::rect { row.x + studio::px ( 40.0f ), row.y, row.w - studio::px ( 64.0f ) - wide, row.h }, each.name.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
		studio::label ( draw::rect { row.x, row.y, row.w - studio::px ( 12.0f ), row.h }, note.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );

		if ( studio::stage_pressed ( row_id, row ) )
			comp::project_now.selected = each.id;
	}

	if ( tracks == 0 && body.h >= tall )
		studio::label ( draw::rect { body.x + studio::px ( 12.0f ), body.y, body.w - studio::px ( 24.0f ), tall }, "No tracks yet", draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT ) );
}