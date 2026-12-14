#include "proof/viewer_proof/viewer_proof.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/viewer_display/viewer_display.h"
#include "workbench/preview/preview.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "base/writer/writer.h"
#include "base/math/math.h"
bool proof::viewer_controls_change_the_view ( ) {
	base::writer out;
	draw::canvas frame;
	draw::canvas small;
	workbench::viewer_state kept = workbench::viewer_now;
	workbench::preview_state kept_preview = workbench::preview_now;
	workbench::viewer_state& now = workbench::viewer_now;

	comp::project_reset ( );
	now = workbench::viewer_state ( );

	comp::composition* open = actions::script_run ( "comp_create name=View width=200 height=100\nlayer_add_shape name=Box shape=rectangle width=80 color=#804020\nproperty_set property=opacity value=60", out ) == 0 ? comp::project_find ( "View" ) : nullptr;

	if ( !open )
		return false;

	open->background [ 3 ] = 0.0f;

	bool stepped = workbench::viewer_zoom_next ( 1.0f, 1 ) == 200.0f && workbench::viewer_zoom_next ( 1.0f, -1 ) == 66.7f && workbench::viewer_zoom_next ( 32.0f, 1 ) == 3200.0f;
	bool zoomed = actions::script_run ( "viewer_set zoom=200 center_x=50 center_y=25", out ) == 0 && now.zoom == 200.0f;
	draw::rect placed = workbench::viewer_place ( draw::rect { 0.0f, 0.0f, 600.0f, 400.0f }, *open, 16.0f );
	bool placed_right = placed.w == 400.0f && placed.h == 200.0f && placed.x == 200.0f && placed.y == 150.0f;
	float comp_x = 0.0f;
	float comp_y = 0.0f;

	workbench::viewer_comp_point ( 300.0f, 200.0f, comp_x, comp_y );

	bool mapped = comp_x == 50.0f && comp_y == 25.0f && workbench::viewer_screen_x ( 50.0f ) == 300.0f;

	workbench::viewer_zoom_at ( draw::rect { 0.0f, 0.0f, 600.0f, 400.0f }, *open, 400.0f, 300.0f, 200.0f, 16.0f );
	workbench::viewer_place ( draw::rect { 0.0f, 0.0f, 600.0f, 400.0f }, *open, 16.0f );
	workbench::viewer_comp_point ( 300.0f, 200.0f, comp_x, comp_y );

	bool anchored = base::absolute ( comp_x - 50.0f ) < 0.01f && base::absolute ( comp_y - 25.0f ) < 0.01f && now.zoom == 400.0f;
	bool fitted = actions::script_run ( "viewer_set zoom=fit", out ) == 0 && now.zoom == 0.0f;
	bool refused = actions::script_run ( "viewer_set zoom=9000", out ) == 1 && actions::script_run ( "viewer_set channel=purple", out ) == 1 && actions::script_run ( "viewer_set exposure=12", out ) == 1 && actions::script_run ( "viewer_set resolution=eighth", out ) == 1;

	comp::compose_frame ( *open, 0.0, frame );

	const float* inside = frame.rgba.data ( ) + ( 50 * 200 + 100 ) * 4;
	bool red = actions::script_run ( "viewer_set channel=red exposure=1", out ) == 0 && now.channel == workbench::viewer_channel::RED;

	workbench::viewer_display_build ( frame );

	const float* shown = now.display.rgba.data ( ) + ( 50 * 200 + 100 ) * 4;
	bool red_right = red && base::absolute ( shown [ 0 ] - inside [ 0 ] * 2.0f ) < 0.0001f && shown [ 1 ] == shown [ 0 ] && shown [ 2 ] == shown [ 0 ] && shown [ 3 ] == 1.0f;

	actions::script_run ( "viewer_set channel=straight exposure=0", out );
	workbench::viewer_display_build ( frame );

	bool straight = base::absolute ( shown [ 0 ] - inside [ 0 ] / inside [ 3 ] ) < 0.0001f && inside [ 3 ] < 0.65f && inside [ 3 ] > 0.55f;

	actions::script_run ( "viewer_set channel=alpha", out );
	workbench::viewer_display_build ( frame );

	bool alpha = base::absolute ( shown [ 0 ] - draw::to_linear ( inside [ 3 ] ) ) < 0.0001f && now.display.rgba [ 3 ] == 1.0f && now.display.rgba [ 0 ] == 0.0f;

	actions::script_run ( "viewer_set channel=rgb boundary=true", out );
	workbench::viewer_display_build ( frame );

	int32_t marked = 0;

	for ( int32_t x = 0; x < 200; x++ )
		marked += now.display.rgba [ ( 50 * 200 + x ) * 4 + 3 ] != frame.rgba [ ( 50 * 200 + x ) * 4 + 3 ] ? 1 : 0;

	bool bounded = !workbench::viewer_plain ( ) && marked >= 2 && marked <= 4 && base::absolute ( shown [ 0 ] - inside [ 0 ] ) < 0.0001f;
	bool guided = actions::script_run ( "viewer_guide axis=x at=50\nviewer_guide axis=y at=20\nviewer_guide axis=y at=80", out ) == 0 && now.guides_x.count ( ) == 1 && now.guides_y.count ( ) == 2 && now.guides_y [ 1 ] == 80.0f;
	bool unguided = actions::script_run ( "viewer_guide change=remove axis=y index=1", out ) == 0 && now.guides_y.count ( ) == 1 && now.guides_y [ 0 ] == 80.0f && actions::script_run ( "viewer_guide change=remove axis=y index=4", out ) == 1 && actions::script_run ( "viewer_guide axis=z at=1", out ) == 1;
	bool cleared = actions::script_run ( "viewer_guide change=clear", out ) == 0 && now.guides_x.empty ( ) && now.guides_y.empty ( );
	bool unshown = actions::script_run ( "viewer_snapshot_show", out ) == 1;
	bool snapped = actions::script_run ( "viewer_snapshot\nviewer_snapshot_show on=true", out ) == 0 && now.snapshot.width == 200 && now.snapshot_shown && !workbench::viewer_plain ( );
	bool toggled = actions::script_run ( "viewer_snapshot_show\nviewer_set boundary=false\nviewer_rulers\nviewer_set grid=true grid_step=25 thirds=true safe=true", out ) == 0 && !now.snapshot_shown && workbench::viewer_plain ( ) && now.rulers && now.grid && now.grid_step == 25.0f && now.thirds && now.safe;

	workbench::preview_now.view_w = 200;
	workbench::preview_now.view_h = 100;
	workbench::preview_now.region = false;

	uint64_t full_key = workbench::preview_key ( );
	bool halved = actions::script_run ( "viewer_set resolution=half", out ) == 0 && workbench::preview_now.resolution == 2 && workbench::preview_key ( ) != full_key;

	workbench::preview_compose ( *open, 0.0, small );
	halved = halved && small.width == 100 && small.height == 50;
	actions::script_run ( "viewer_set resolution=quarter", out );
	workbench::preview_compose ( *open, 0.0, small );
	halved = halved && small.width == 50 && small.height == 25;

	workbench::viewer_now = kept;
	workbench::preview_now = kept_preview;
	comp::project_reset ( );

	return stepped && zoomed && placed_right && mapped && anchored && fitted && refused && red_right && straight && alpha && bounded && guided && unguided && cleared && unshown && snapped && toggled && halved;
}