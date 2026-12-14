#include "proof/viewer_proof/viewer_proof.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/viewer_display/viewer_display.h"
#include "workbench/preview/preview.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "base/writer/writer.h"
#include "base/math/math.h"
#include "comp/look/look.h"
#include "comp/snap/snap.h"
#include "studio/command/command.h"
#include "studio/stage/stage.h"
#include "studio/frame/frame.h"
#include "comp/layer/layer.h"
#include "comp/property/property.h"
#include "comp/mask_edit/mask_edit.h"
#include "actions/registry/registry.h"
#include "base/strings/strings.h"
#include "host/files/files.h"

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

int32_t proof::viewer_count_color ( const draw::canvas& frame, int32_t channel ) {
	int32_t count = 0;

	for ( int32_t i = 0; i < frame.width * frame.height; i++ ) {
		const float* pixel = frame.rgba.data ( ) + static_cast < int64_t > ( i ) * 4;

		count += pixel [ 3 ] > 0.5f && pixel [ channel ] > 0.3f && pixel [ ( channel + 1 ) % 3 ] < 0.1f && pixel [ ( channel + 2 ) % 3 ] < 0.1f ? 1 : 0;
	}

	return count;
}

bool proof::viewer_3d_views_look_around ( ) {
	base::writer out;
	draw::canvas camera;
	draw::canvas front;
	draw::canvas top;
	draw::canvas left;
	draw::canvas custom;
	draw::canvas after;
	workbench::viewer_state kept = workbench::viewer_now;
	comp::look_state kept_look = comp::look_now;
	workbench::viewer_state& now = workbench::viewer_now;

	comp::project_reset ( );
	now = workbench::viewer_state ( );
	comp::look_now = comp::look_state ( );

	comp::composition* open = actions::script_run ( "comp_create name=Deep width=320 height=180\nlayer_add_solid name=Near color=#ff0000 width=80 height=80\nlayer_3d\nproperty_set property=position value=110,90,0\nlayer_add_solid name=Far color=#0000ff width=80 height=80\nlayer_3d\nproperty_set property=position value=210,90,600", out ) == 0 ? comp::project_find ( "Deep" ) : nullptr;

	if ( !open )
		return false;

	open->background [ 3 ] = 0.0f;
	comp::compose_frame ( *open, 0.0, camera );

	bool chosen = actions::script_run ( "viewer_view3d view=front", out ) == 0 && now.views [ 0 ] == comp::look_kind::FRONT && comp::look_now.view == comp::look_kind::ACTIVE;

	comp::look_now.view = comp::look_kind::FRONT;
	comp::compose_frame ( *open, 0.0, front );
	comp::look_now.view = comp::look_kind::TOP;
	comp::compose_frame ( *open, 0.0, top );
	comp::look_now.view = comp::look_kind::LEFT;
	comp::compose_frame ( *open, 0.0, left );
	comp::look_now.view = comp::look_kind::CUSTOM_1;
	comp::compose_frame ( *open, 0.0, custom );
	comp::look_now.view = comp::look_kind::ACTIVE;
	comp::compose_frame ( *open, 0.0, after );

	int32_t near_camera = viewer_count_color ( camera, 0 );
	int32_t far_camera = viewer_count_color ( camera, 2 );
	int32_t near_front = viewer_count_color ( front, 0 );
	int32_t far_front = viewer_count_color ( front, 2 );
	bool flat_front = base::absolute ( near_front - 1600 ) < 100 && base::absolute ( far_front - 1600 ) < 100 && far_camera < near_camera && far_camera > 1000 && base::absolute ( near_camera - 6400 ) < 300;
	bool edge_on = viewer_count_color ( top, 0 ) + viewer_count_color ( top, 2 ) < 600 && viewer_count_color ( left, 0 ) + viewer_count_color ( left, 2 ) < 600;
	int32_t near_custom = viewer_count_color ( custom, 0 );
	bool orbited = near_custom > 300 && near_custom < 6000 && viewer_count_color ( custom, 2 ) > 100;
	bool untouched = after.rgba.count ( ) == camera.rgba.count ( );

	for ( int32_t i = 0; untouched && i < camera.rgba.count ( ); i++ )
		untouched = after.rgba [ i ] == camera.rgba [ i ];

	uint64_t plain_key = workbench::preview_key ( );

	comp::look_now.view = comp::look_kind::TOP;

	bool keyed = workbench::preview_key ( ) != plain_key;

	comp::look_now.view = comp::look_kind::ACTIVE;

	bool laid = actions::script_run ( "viewer_layout views=4\nviewer_view3d pane=3 view=left\nviewer_view3d pane=4 view=custom2 orbit_across=60 orbit_down=-10 distance=3", out ) == 0 && now.layout == 4 && now.pane == 3 && now.views [ 2 ] == comp::look_kind::LEFT && now.views [ 3 ] == comp::look_kind::CUSTOM_2 && comp::look_now.orbit_across [ 1 ] == 60.0f && comp::look_now.distance [ 1 ] == 3.0f;
	bool refused = actions::script_run ( "viewer_view3d view=diagonal", out ) == 1 && actions::script_run ( "viewer_view3d pane=5", out ) == 1 && actions::script_run ( "viewer_view3d pane=1 view=top orbit_across=10", out ) == 1 && actions::script_run ( "viewer_view3d view=custom1 orbit_down=95", out ) == 1 && actions::script_run ( "viewer_layout views=3", out ) == 1;
	bool narrowed = actions::script_run ( "viewer_layout views=2", out ) == 0 && now.layout == 2 && now.pane == 1;
	bool keys = actions::script_run ( "viewer_camera\nviewer_layout views=1", out ) == 0 && now.views [ 1 ] == comp::look_kind::ACTIVE && now.pane == 0 && studio::shortcut_parse ( "F11" ).code == static_cast < host::key > ( 122 ) && studio::shortcut_parse ( "Shift+F12" ).code == static_cast < host::key > ( 123 ) && studio::shortcut_parse ( "F13" ).code == host::key::NONE;
	bool front_key = actions::script_run ( "viewer_front", out ) == 0 && now.views [ 0 ] == comp::look_kind::FRONT && actions::script_run ( "viewer_custom", out ) == 0 && now.views [ 0 ] == comp::look_kind::CUSTOM_1;

	workbench::viewer_now = kept;
	comp::look_now = kept_look;
	comp::project_reset ( );

	return chosen && flat_front && edge_on && orbited && untouched && keyed && laid && refused && narrowed && keys && front_key;
}

void proof::viewer_frame ( draw::surface& page, float x, float y, bool down, bool pressed, bool released, bool shift, double time ) {
	studio::pointer mouse;

	mouse.inside = true;
	mouse.x = x;
	mouse.y = y;
	mouse.down = down;
	mouse.pressed = pressed;
	mouse.released = released;
	mouse.shift = shift;
	studio::stage_begin ( page, mouse, time );
	studio::frame_draw ( );
	studio::stage_end ( );
}

void proof::viewer_drag ( draw::surface& page, float x, float y, float to_x, float to_y, bool shift, double time ) {
	viewer_frame ( page, x, y, true, true, false, shift, time );
	viewer_frame ( page, ( x + to_x ) * 0.5f, ( y + to_y ) * 0.5f, true, false, false, shift, time + 0.01 );
	viewer_frame ( page, to_x, to_y, true, false, false, shift, time + 0.02 );
	viewer_frame ( page, to_x, to_y, false, false, true, shift, time + 0.03 );
	viewer_frame ( page, to_x, to_y, false, false, false, shift, time + 0.04 );
}

bool proof::viewer_corner ( const comp::composition& open, const char* name, comp::handle_kind kind, float& x, float& y ) {
	const comp::layer* found = nullptr;
	float lx = 0.0f;

	for ( const comp::layer& each : open.layers )
		if ( base::equal ( each.name.get ( ), name ) )
			found = &each;
	float ly = 0.0f;

	if ( !found )
		return false;

	comp::handle_spot ( open, *found, open.time, kind, lx, ly );
	draw::affine_apply ( comp::layer_place ( open, *found, open.time ), lx, ly, x, y );

	return true;
}

bool proof::text_handles_fit_the_words ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );

	bool made = actions::script_run ( "comp_create name=Words width=640 height=360 duration=1 rate=24\nlayer_add_text name=Wide text=\"WIDE TEXT\" size=80 color=#ffffff", out ) == 0;
	comp::composition* open = comp::project_find ( "Words" );
	float left = 0.0f;
	float top = 0.0f;
	float right = 0.0f;
	float bottom = 0.0f;
	bool found = made && open && viewer_corner ( *open, "Wide", comp::handle_kind::TOP_LEFT, left, top ) && viewer_corner ( *open, "Wide", comp::handle_kind::BOTTOM_RIGHT, right, bottom );
	int32_t ink_left = 100000;
	int32_t ink_top = 100000;
	int32_t ink_right = -1;
	int32_t ink_bottom = -1;

	if ( found ) {
		comp::layer_guides_now = false;
		comp::compose_frame ( *open, 0.0, frame );
		comp::layer_guides_now = true;
	}

	for ( int32_t y = 0; found && y < frame.height; y++ ) {
		for ( int32_t x = 0; x < frame.width; x++ ) {
			if ( frame.rgba [ ( static_cast < int64_t > ( y ) * frame.width + x ) * 4 ] < 0.5f )
				continue;

			ink_left = base::least ( ink_left, x );
			ink_top = base::least ( ink_top, y );
			ink_right = base::most ( ink_right, x + 1 );
			ink_bottom = base::most ( ink_bottom, y + 1 );
		}
	}

	bool fits = found && ink_right > 0 && base::absolute ( left - static_cast < float > ( ink_left ) ) < 4.0f && base::absolute ( right - static_cast < float > ( ink_right ) ) < 4.0f && base::absolute ( top - static_cast < float > ( ink_top ) ) < 4.0f && base::absolute ( bottom - static_cast < float > ( ink_bottom ) ) < 4.0f;
	base::json args;
	base::json result;
	base::writer error;

	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "x", static_cast < double > ( ( left + right ) * 0.5f ) );
	base::json_put ( args, "y", static_cast < double > ( ( top + bottom ) * 0.5f ) );

	bool picked = fits && actions::registry_call ( "layer_handle_at", args, result, error ) && base::equal ( base::json_text ( result, "layer", "" ), "Wide" );

	base::json_put ( args, "x", static_cast < double > ( left - 20.0f ) );

	bool missed = picked && actions::registry_call ( "layer_handle_at", args, result, error ) && base::equal ( base::json_text ( result, "layer", "" ), "" );

	if ( !fits || !missed ) {
		base::writer said;

		said.add ( "text box " ).fixed ( left, 1 ).letter ( ' ' ).fixed ( top, 1 ).letter ( ' ' ).fixed ( right, 1 ).letter ( ' ' ).fixed ( bottom, 1 ).add ( " ink " ).number ( ink_left ).letter ( ' ' ).number ( ink_top ).letter ( ' ' ).number ( ink_right ).letter ( ' ' ).number ( ink_bottom ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	comp::project_reset ( );

	return fits && picked && missed;
}

bool proof::align_uses_what_is_drawn ( ) {
	base::writer out;
	float box [ 4 ] = { };

	comp::project_reset ( );

	bool made = actions::script_run ( "comp_create name=Line width=400 height=200 duration=1 rate=24\nlayer_add_text name=Word text=HELLO size=60 color=#ffffff\nproperty_set property=position value=300,100\nlayer_add_shape name=Tilt shape=rectangle width=100 height=40 color=#ff0000\nproperty_set property=position value=100,60\nproperty_set property=rotation value=45\nlayer_add_null name=Holder\nproperty_set property=position value=50,30\nlayer_add_solid name=Kid width=40 height=20\nlayer_set layer=Kid parent=Holder", out ) == 0;
	comp::composition* line = comp::project_find ( "Line" );

	if ( !made || !line )
		return false;

	bool word = actions::script_run ( "layer_align layer=Word edge=left\nlayer_align layer=Word edge=bottom", out ) == 0;

	comp::layer_bounds ( *line, *comp::composition_find ( *line, "Word" ), line->time, box );
	word = word && base::absolute ( box [ 0 ] ) < 0.05f && base::absolute ( box [ 3 ] - 200.0f ) < 0.05f;

	bool tilt = actions::script_run ( "layer_align layer=Tilt edge=right\nlayer_align layer=Tilt edge=top", out ) == 0;

	comp::layer_bounds ( *line, *comp::composition_find ( *line, "Tilt" ), line->time, box );
	tilt = tilt && base::absolute ( box [ 2 ] - 400.0f ) < 0.05f && base::absolute ( box [ 1 ] ) < 0.05f;

	bool kid = actions::script_run ( "layer_align layer=Kid edge=center\nlayer_align layer=Kid edge=middle", out ) == 0;

	comp::layer_bounds ( *line, *comp::composition_find ( *line, "Kid" ), line->time, box );
	kid = kid && base::absolute ( ( box [ 0 ] + box [ 2 ] ) * 0.5f - 200.0f ) < 0.05f && base::absolute ( ( box [ 1 ] + box [ 3 ] ) * 0.5f - 100.0f ) < 0.05f;

	if ( !word || !tilt || !kid ) {
		base::writer said;

		said.add ( "align: word " ).add ( word ? "ok" : "no" ).add ( ", tilt " ).add ( tilt ? "ok" : "no" ).add ( ", parented " ).add ( kid ? "ok" : "no" ).add ( "\n" ).add ( out.get ( ) );
		host::print ( said.get ( ) );
	}

	comp::project_reset ( );

	return word && tilt && kid;
}

bool proof::viewer_handles_drag_layers ( ) {
	base::writer out;
	studio::frame_state kept_frame = studio::frame_now;
	workbench::viewer_state kept = workbench::viewer_now;

	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::viewer_now = workbench::viewer_state ( );

	comp::composition* open = actions::script_run ( "comp_create name=Hand width=400 height=300\nlayer_add_solid name=Box color=#c04848 width=100 height=50\nproperty_set property=position value=200,150", out ) == 0 ? comp::project_find ( "Hand" ) : nullptr;
	comp::layer* box = open ? comp::composition_find ( *open, "Box" ) : nullptr;

	if ( !open || !box )
		return false;

	comp::grip now;
	float x = 0.0f;
	float y = 0.0f;
	int32_t steps = comp::history_now.past.count ( );
	bool moved = actions::script_run ( "layer_handle layer=Box handle=move from_x=200 from_y=150 to_x=230 to_y=170", out ) == 0;

	comp::grip_read ( *open, *box, open->time, now );
	moved = moved && now.position [ 0 ] == 230.0f && now.position [ 1 ] == 170.0f && comp::history_now.past.count ( ) == steps + 1;

	bool stretched = actions::script_run ( "layer_handle layer=Box handle=right from_x=280 from_y=170 to_x=330 to_y=170", out ) == 0;

	comp::grip_read ( *open, *box, open->time, now );
	stretched = stretched && base::absolute ( now.scale [ 0 ] - 200.0f ) < 0.01f && now.scale [ 1 ] == 100.0f;

	bool turned = actions::script_run ( "layer_handle layer=Box handle=rotate from_x=330 from_y=170 to_x=230 to_y=270", out ) == 0;

	comp::grip_read ( *open, *box, open->time, now );
	turned = turned && base::absolute ( now.rotation [ 0 ] - 90.0f ) < 0.01f;
	viewer_corner ( *open, "Box", comp::handle_kind::RIGHT, x, y );

	base::writer line;

	line.add ( "layer_handle layer=Box handle=right from_x=" ).fixed ( x, 4 ).add ( " from_y=" ).fixed ( y, 4 ).add ( " to_x=" ).fixed ( x + ( x - now.position [ 0 ] ) * 0.5f, 4 ).add ( " to_y=" ).fixed ( y + ( y - now.position [ 1 ] ) * 0.5f, 4 );

	bool rotated_scale = actions::script_run ( line.get ( ), out ) == 0;

	comp::grip_read ( *open, *box, open->time, now );
	rotated_scale = rotated_scale && base::absolute ( now.scale [ 0 ] - 300.0f ) < 0.05f && base::absolute ( now.scale [ 1 ] - 100.0f ) < 0.05f;
	viewer_corner ( *open, "Box", comp::handle_kind::BOTTOM_RIGHT, x, y );
	line.clear ( );
	line.add ( "layer_handle layer=Box handle=bottom_right even=true from_x=" ).fixed ( x, 4 ).add ( " from_y=" ).fixed ( y, 4 ).add ( " to_x=" ).fixed ( now.position [ 0 ] + ( x - now.position [ 0 ] ) * 1.2f + 5.0f, 4 ).add ( " to_y=" ).fixed ( now.position [ 1 ] + ( y - now.position [ 1 ] ) * 1.2f - 3.0f, 4 );

	bool even = actions::script_run ( line.get ( ), out ) == 0;

	comp::grip_read ( *open, *box, open->time, now );
	even = even && base::absolute ( now.scale [ 0 ] / now.scale [ 1 ] - 3.0f ) < 0.001f && now.scale [ 0 ] > 300.0f;

	float corner_x = 0.0f;
	float corner_y = 0.0f;
	float before_x = now.position [ 0 ];
	float before_y = now.position [ 1 ];

	viewer_corner ( *open, "Box", comp::handle_kind::TOP_LEFT, corner_x, corner_y );
	line.clear ( );
	line.add ( "layer_handle layer=Box handle=anchor from_x=" ).fixed ( before_x, 4 ).add ( " from_y=" ).fixed ( before_y, 4 ).add ( " to_x=" ).fixed ( before_x + 10.0f, 4 ).add ( " to_y=" ).fixed ( before_y + 4.0f, 4 );

	bool anchored = actions::script_run ( line.get ( ), out ) == 0;

	comp::grip_read ( *open, *box, open->time, now );
	viewer_corner ( *open, "Box", comp::handle_kind::TOP_LEFT, x, y );
	anchored = anchored && base::absolute ( x - corner_x ) < 0.01f && base::absolute ( y - corner_y ) < 0.01f && base::absolute ( now.position [ 0 ] - before_x - 10.0f ) < 0.001f && base::absolute ( now.position [ 1 ] - before_y - 4.0f ) < 0.001f;

	comp::grip_read ( *open, *box, open->time, now );

	float undo_x = now.position [ 0 ];
	bool undone = actions::script_run ( "layer_handle layer=Box to_x=0 to_y=0 from_x=10 from_y=0", out ) == 0 && comp::history_undo ( );

	box = comp::composition_find ( *open, "Box" );
	comp::grip_read ( *open, *box, open->time, now );
	undone = undone && now.position [ 0 ] == undo_x;

	bool keyed = actions::script_run ( "key_add layer=Box property=position time=0\ncomp_time time=0.5\nlayer_handle layer=Box from_x=0 from_y=0 to_x=20 to_y=0", out ) == 0;

	box = comp::composition_find ( *open, "Box" );

	const comp::property* place = box ? comp::layer_property ( *box, "position" ) : nullptr;

	keyed = keyed && place && place->keys.count ( ) == 2 && place->keys [ 1 ].time == 0.5;
	actions::script_run ( "comp_time time=0", out );

	bool parented = actions::script_run ( "layer_add_solid name=Parent width=40 height=40\nproperty_set property=position value=100,100\nproperty_set property=scale value=200,200\nlayer_add_solid name=Kid width=20 height=20\nlayer_set layer=Kid parent=Parent\nlayer_handle layer=Kid from_x=0 from_y=0 to_x=20 to_y=10", out ) == 0;
	comp::layer* kid = comp::composition_find ( *open, "Kid" );

	if ( kid ) {
		comp::grip start;
		float kid_before [ 4 ] = { };

		comp::grip_read ( *open, *kid, open->time, start );
		comp::layer_value ( *open, *kid, "position", open->time, kid_before );
		actions::script_run ( "layer_handle layer=Kid from_x=0 from_y=0 to_x=20 to_y=10", out );
		kid = comp::composition_find ( *open, "Kid" );
		comp::grip_read ( *open, *kid, open->time, now );
		parented = parented && base::absolute ( now.position [ 0 ] - start.position [ 0 ] - 10.0f ) < 0.001f && base::absolute ( now.position [ 1 ] - start.position [ 1 ] - 5.0f ) < 0.001f;
	} else {
		parented = false;
	}

	bool refused = actions::script_run ( "layer_handle layer=Box handle=spin to_x=1 to_y=1", out ) == 1 && actions::script_run ( "layer_add_camera name=Eye\nlayer_handle layer=Eye to_x=1 to_y=1", out ) == 1 && actions::script_run ( "layer_set layer=Kid locked=true\nlayer_handle layer=Kid to_x=1 to_y=1", out ) == 1 && actions::script_run ( "layer_handle layer=Box", out ) == 1;

	actions::script_run ( "layer_select layer=Box", out );
	box = comp::composition_find ( *open, "Box" );
	viewer_corner ( *open, "Box", comp::handle_kind::TOP_LEFT, x, y );
	line.clear ( );
	line.add ( "layer_handle_at x=" ).fixed ( x, 3 ).add ( " y=" ).fixed ( y, 3 );

	base::json report;
	base::writer error;
	base::json args;

	base::json_put ( args, "x", static_cast < double > ( x ) );
	base::json_put ( args, "y", static_cast < double > ( y ) );

	bool found = actions::registry_call ( "layer_handle_at", args, report, error ) && base::equal ( base::json_text ( report, "handle", "" ), "top_left" );

	viewer_corner ( *open, "Box", comp::handle_kind::MOVE, x, y );
	args = base::json ( );
	base::json_put ( args, "x", static_cast < double > ( x ) );
	base::json_put ( args, "y", static_cast < double > ( y ) );
	found = found && actions::registry_call ( "layer_handle_at", args, report, error ) && base::equal ( base::json_text ( report, "layer", "" ), "Box" ) && base::equal ( base::json_text ( report, "handle", "" ), "move" );

	draw::surface page;

	actions::script_run ( "layer_set layer=Kid locked=false\nproperty_set layer=Box property=rotation value=0\nproperty_set layer=Box property=scale value=100,100\nproperty_set layer=Box property=anchor value=50,25\nlayer_select layer=Box", out );
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1920, 1080 );
	viewer_frame ( page, 10.0f, 10.0f, false, false, false, false, 0.0 );
	box = comp::composition_find ( *open, "Box" );
	comp::grip_read ( *open, *box, open->time, now );

	float start_x = now.position [ 0 ];
	float start_y = now.position [ 1 ];
	float scale = workbench::viewer_now.scale;
	float sx = workbench::viewer_screen_x ( start_x );
	float sy = workbench::viewer_screen_y ( start_y );
	int32_t before_drag = comp::history_now.past.count ( );

	viewer_drag ( page, sx, sy, sx + 40.0f, sy + 20.0f, false, 0.1 );
	box = comp::composition_find ( *open, "Box" );
	comp::grip_read ( *open, *box, open->time, now );

	bool dragged = scale > 0.0f && base::absolute ( now.position [ 0 ] - start_x - 40.0f / scale ) < 0.01f && base::absolute ( now.position [ 1 ] - start_y - 20.0f / scale ) < 0.01f && comp::history_now.past.count ( ) == before_drag + 1 && comp::history_now.holding == 0;

	start_x = now.position [ 0 ];
	start_y = now.position [ 1 ];
	sx = workbench::viewer_screen_x ( start_x );
	sy = workbench::viewer_screen_y ( start_y );
	viewer_drag ( page, sx, sy, sx + 30.0f, sy + 6.0f, true, 0.2 );
	box = comp::composition_find ( *open, "Box" );
	comp::grip_read ( *open, *box, open->time, now );

	bool shifted = base::absolute ( now.position [ 0 ] - start_x - 30.0f / scale ) < 0.01f && now.position [ 1 ] == start_y;

	viewer_corner ( *open, "Box", comp::handle_kind::RIGHT, x, y );
	sx = workbench::viewer_screen_x ( x );
	sy = workbench::viewer_screen_y ( y );
	viewer_drag ( page, sx, sy, sx + 50.0f * scale, sy, false, 0.3 );
	box = comp::composition_find ( *open, "Box" );
	comp::grip_read ( *open, *box, open->time, now );

	bool hand_scaled = base::absolute ( now.scale [ 0 ] - 200.0f ) < 1.0f && now.scale [ 1 ] == 100.0f;
	float empty_x = workbench::viewer_screen_x ( 390.0f );
	float empty_y = workbench::viewer_screen_y ( 290.0f );

	viewer_frame ( page, empty_x, empty_y, true, true, false, false, 0.4 );
	viewer_frame ( page, empty_x, empty_y, false, false, true, false, 0.41 );

	bool cleared = comp::project_now.selected == 0;

	viewer_corner ( *open, "Box", comp::handle_kind::MOVE, x, y );
	viewer_frame ( page, workbench::viewer_screen_x ( x ), workbench::viewer_screen_y ( y ), true, true, false, false, 0.5 );
	viewer_frame ( page, workbench::viewer_screen_x ( x ), workbench::viewer_screen_y ( y ), false, false, true, false, 0.51 );

	bool picked = box && comp::project_now.selected == box->id;

	studio::frame_now = kept_frame;
	workbench::viewer_now = kept;
	studio::stage_forget ( );
	comp::project_reset ( );

	return moved && stretched && turned && rotated_scale && even && anchored && undone && keyed && parented && refused && found && dragged && shifted && hand_scaled && cleared && picked;
}

bool proof::viewer_point_is ( const comp::composition& open, const char* layer, int32_t mask, int32_t index, float x, float y ) {
	for ( const comp::layer& each : open.layers ) {
		if ( !base::equal ( each.name.get ( ), layer ) || mask >= each.masks.count ( ) )
			continue;

		comp::bezier path;

		comp::mask_points ( each.masks [ mask ], open.time, path );

		return index < comp::bezier_count ( path ) && base::absolute ( path.values [ index * 6 ] - x ) < 0.01f && base::absolute ( path.values [ index * 6 + 1 ] - y ) < 0.01f;
	}

	return false;
}

bool proof::viewer_masks_edit_by_hand ( ) {
	base::writer out;
	studio::frame_state kept_frame = studio::frame_now;
	workbench::viewer_state kept = workbench::viewer_now;

	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::viewer_now = workbench::viewer_state ( );

	comp::composition* open = actions::script_run ( "comp_create name=Cut width=400 height=300\nlayer_add_solid name=Plate color=#ffffff width=200 height=100\nproperty_set property=position value=200,150\nmask_add layer=Plate shape=rectangle x=100 y=50 width=100 height=60", out ) == 0 ? comp::project_find ( "Cut" ) : nullptr;

	if ( !open )
		return false;

	open->background [ 3 ] = 0.0f;

	comp::layer* plate = comp::composition_find ( *open, "Plate" );
	bool converted = actions::script_run ( "mask_point_move layer=Plate index=2 x=170 y=10", out ) == 0 && plate->masks [ 0 ].form.is ( "path" ) && viewer_point_is ( *open, "Plate", 0, 0, 50.0f, 20.0f ) && viewer_point_is ( *open, "Plate", 0, 1, 170.0f, 10.0f ) && viewer_point_is ( *open, "Plate", 0, 2, 150.0f, 80.0f );
	bool split = actions::script_run ( "mask_point_add layer=Plate segment=1 t=0.5", out ) == 0 && viewer_point_is ( *open, "Plate", 0, 1, 110.0f, 15.0f ) && viewer_point_is ( *open, "Plate", 0, 2, 170.0f, 10.0f );
	bool handled = actions::script_run ( "mask_point_move layer=Plate index=2 part=out x=130 y=15", out ) == 0;
	comp::bezier path;

	plate = comp::composition_find ( *open, "Plate" );
	comp::mask_points ( plate->masks [ 0 ], open->time, path );
	handled = handled && path.values [ 6 + 4 ] == 20.0f && path.values [ 6 + 5 ] == 0.0f && path.values [ 6 + 2 ] == -20.0f && path.values [ 6 + 3 ] == 0.0f;

	bool near = actions::script_run ( "mask_point_add layer=Plate x=160 y=50", out ) == 0;

	plate = comp::composition_find ( *open, "Plate" );
	comp::mask_points ( plate->masks [ 0 ], open->time, path );
	near = near && comp::bezier_count ( path ) == 6;

	bool removed = actions::script_run ( "mask_point_remove layer=Plate index=6\nmask_point_remove layer=Plate index=2\nmask_point_remove layer=Plate index=1", out ) == 0;

	plate = comp::composition_find ( *open, "Plate" );
	comp::mask_points ( plate->masks [ 0 ], open->time, path );
	removed = removed && comp::bezier_count ( path ) == 3 && actions::script_run ( "mask_point_remove layer=Plate index=1", out ) == 1;

	bool penned = actions::script_run ( "mask_pen layer=Plate x=10 y=10\nmask_pen layer=Plate x=60 y=10\nmask_pen layer=Plate x=60 y=60 out_x=80 out_y=60\nmask_pen layer=Plate x=11 y=11", out ) == 0;

	plate = comp::composition_find ( *open, "Plate" );
	penned = penned && plate->masks.count ( ) == 2 && plate->masks [ 1 ].path.closed;

	if ( penned ) {
		comp::mask_points ( plate->masks [ 1 ], open->time, path );
		penned = comp::bezier_count ( path ) == 3 && path.closed && path.values [ 12 + 4 ] == 20.0f && path.values [ 12 + 2 ] == -20.0f;
	}

	draw::canvas frame;

	comp::compose_frame ( *open, 0.0, frame );

	bool cut = frame.width == 400 && frame.rgba [ ( ( 100 + 15 ) * 400 + 100 + 35 ) * 4 + 3 ] > 0.5f && frame.rgba [ ( ( 100 + 50 ) * 400 + 100 + 15 ) * 4 + 3 ] < 0.01f;
	bool keyed = actions::script_run ( "mask_path_key layer=Plate mask=1 time=0 points=\"50,20 170,10 150,80\"\ncomp_time time=1\nmask_point_move layer=Plate mask=1 index=1 x=40 y=30", out ) == 0;

	plate = comp::composition_find ( *open, "Plate" );
	keyed = keyed && plate->masks [ 0 ].shapes.count ( ) == 2 && viewer_point_is ( *open, "Plate", 0, 0, 40.0f, 30.0f );
	actions::script_run ( "comp_time time=0", out );
	keyed = keyed && viewer_point_is ( *open, "Plate", 0, 0, 50.0f, 20.0f );

	bool refused = actions::script_run ( "mask_point_move layer=Plate mask=1 index=99 x=0 y=0", out ) == 1 && actions::script_run ( "mask_point_move layer=Plate mask=1 index=1 part=side x=0 y=0", out ) == 1 && actions::script_run ( "mask_point_add layer=Plate mask=1 segment=9", out ) == 1 && actions::script_run ( "mask_point_add layer=Plate mask=1 x=390 y=290", out ) == 1 && actions::script_run ( "mask_point_move layer=Plate mask=7 index=1 x=0 y=0", out ) == 1 && actions::script_run ( "viewer_tool tool=brush", out ) == 1;

	draw::surface page;

	actions::script_run ( "layer_select layer=Plate\nviewer_tool tool=pen", out );
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1920, 1080 );
	viewer_frame ( page, 10.0f, 10.0f, false, false, false, false, 0.0 );

	const float points [ 6 ] = { 182.0f, 30.0f, 196.0f, 30.0f, 196.0f, 90.0f };

	for ( int32_t i = 0; i < 3; i++ ) {
		float sx = workbench::viewer_screen_x ( points [ i * 2 ] + 100.0f );
		float sy = workbench::viewer_screen_y ( points [ i * 2 + 1 ] + 100.0f );

		viewer_frame ( page, sx, sy, true, true, false, false, 0.1 + i * 0.1 );
		viewer_frame ( page, sx, sy, false, false, true, false, 0.15 + i * 0.1 );
	}

	viewer_frame ( page, workbench::viewer_screen_x ( 282.0f ), workbench::viewer_screen_y ( 130.0f ), true, true, false, false, 0.5 );
	viewer_frame ( page, workbench::viewer_screen_x ( 282.0f ), workbench::viewer_screen_y ( 130.0f ), false, false, true, false, 0.55 );
	plate = comp::composition_find ( *open, "Plate" );

	bool hand_pen = plate->masks.count ( ) == 3 && plate->masks [ 2 ].path.closed && viewer_point_is ( *open, "Plate", 2, 1, 196.0f, 30.0f ) && comp::history_now.holding == 0;
	int32_t before_drag = comp::history_now.past.count ( );
	float scale = workbench::viewer_now.scale;

	actions::script_run ( "viewer_tool tool=select", out );

	float vx = workbench::viewer_screen_x ( 296.0f );
	float vy = workbench::viewer_screen_y ( 130.0f );

	viewer_drag ( page, vx, vy, vx + 30.0f, vy + 15.0f, false, 0.7 );

	bool hand_drag = viewer_point_is ( *open, "Plate", 2, 1, 196.0f + 30.0f / scale, 30.0f + 15.0f / scale ) && comp::history_now.past.count ( ) == before_drag + 1 && comp::history_now.holding == 0;
	bool undone = comp::history_undo ( ) && viewer_point_is ( *open, "Plate", 2, 1, 196.0f, 30.0f );

	studio::frame_now = kept_frame;
	workbench::viewer_now = kept;
	studio::stage_forget ( );
	comp::project_reset ( );

	return converted && split && handled && near && removed && penned && cut && keyed && refused && hand_pen && hand_drag && undone;
}

float proof::viewer_gap ( const float* a, const float* b ) {
	return base::root ( ( a [ 0 ] - b [ 0 ] ) * ( a [ 0 ] - b [ 0 ] ) + ( a [ 1 ] - b [ 1 ] ) * ( a [ 1 ] - b [ 1 ] ) );
}

bool proof::motion_paths_and_snapping ( ) {
	base::writer out;
	studio::frame_state kept_frame = studio::frame_now;
	workbench::viewer_state kept = workbench::viewer_now;

	comp::project_reset ( );
	studio::stage_forget ( );
	workbench::viewer_now = workbench::viewer_state ( );

	comp::composition* open = actions::script_run ( "comp_create name=Path width=400 height=300 duration=4\nlayer_add_solid name=Box color=#c04848 width=100 height=50\nproperty_set property=position value=200,150\nlayer_add_solid name=Dot color=#e6c34a width=20 height=20\nkey_add layer=Dot property=position time=0 value=100,100\nkey_add layer=Dot property=position time=1 value=200,200\nkey_add layer=Dot property=position time=2 value=300,100", out ) == 0 ? comp::project_find ( "Path" ) : nullptr;
	comp::layer* dot = open ? comp::composition_find ( *open, "Dot" ) : nullptr;
	comp::property* place = dot ? comp::layer_property ( *dot, "position" ) : nullptr;

	if ( !place )
		return false;

	float straight [ 4 ] = { };
	float curved [ 4 ] = { };
	float at_key [ 4 ] = { };
	float before_far = comp::key_distance ( place->keys [ 0 ], place->keys [ 1 ], place->size );

	comp::property_at ( *place, 0.5, straight );

	bool smoothed = actions::script_run ( "key_path layer=Dot key=2 smooth=true", out ) == 0 && base::absolute ( place->keys [ 1 ].path_out [ 0 ] - 200.0f / 6.0f ) < 0.001f && base::absolute ( place->keys [ 1 ].path_in [ 0 ] + 200.0f / 6.0f ) < 0.001f;

	comp::property_at ( *place, 0.5, curved );
	comp::property_at ( *place, 1.0, at_key );

	bool bent = base::absolute ( straight [ 0 ] - 150.0f ) < 0.001f && base::absolute ( straight [ 1 ] - 150.0f ) < 0.001f && viewer_gap ( curved, straight ) > 1.0f && at_key [ 0 ] == 200.0f && at_key [ 1 ] == 200.0f && comp::key_distance ( place->keys [ 0 ], place->keys [ 1 ], place->size ) > before_far;
	float samples [ 5 ] [ 4 ] = { };

	for ( int32_t i = 0; i < 5; i++ )
		comp::property_at ( *place, static_cast < double > ( i ) * 0.25, samples [ i ] );

	float first_step = viewer_gap ( samples [ 0 ], samples [ 1 ] );
	bool steady = true;

	for ( int32_t i = 1; i < 4; i++ )
		steady = steady && base::absolute ( viewer_gap ( samples [ i ], samples [ i + 1 ] ) / first_step - 1.0f ) < 0.05f;

	base::json saved;
	comp::property back;

	comp::property_write ( *place, saved );

	bool kept_path = comp::property_read ( saved, back ) && back.keys.count ( ) == 3 && back.keys [ 1 ].path_out [ 0 ] == place->keys [ 1 ].path_out [ 0 ] && back.keys [ 1 ].path_in [ 0 ] == place->keys [ 1 ].path_in [ 0 ];
	bool linked = actions::script_run ( "key_path layer=Dot key=2 out_x=50 out_y=-10 linked=true", out ) == 0 && place->keys [ 1 ].path_in [ 0 ] == -50.0f && place->keys [ 1 ].path_in [ 1 ] == 10.0f;
	bool cornered = actions::script_run ( "key_path layer=Dot key=2 straight=true", out ) == 0 && place->keys [ 1 ].path_in [ 0 ] == 0.0f && place->keys [ 1 ].path_out [ 1 ] == 0.0f;
	bool refused = actions::script_run ( "key_path layer=Dot property=opacity key=1 smooth=true", out ) == 1 && actions::script_run ( "key_path layer=Dot key=9 smooth=true", out ) == 1 && actions::script_run ( "key_path layer=Dot key=1", out ) == 1 && actions::script_run ( "key_path layer=Box smooth=true", out ) == 1;

	base::json args;
	base::json report;
	base::writer error;

	base::json_put ( args, "layer", "Box" );
	base::json_put ( args, "from_x", 200.0 );
	base::json_put ( args, "from_y", 150.0 );
	base::json_put ( args, "to_x", 53.0 );
	base::json_put ( args, "to_y", 152.0 );
	base::json_put ( args, "snap", true );

	comp::layer* box = comp::composition_find ( *open, "Box" );
	comp::grip now;
	bool snapped = actions::registry_call ( "layer_handle", args, report, error ) && ( base::json_number ( report, "snapped_x", -1.0 ) == 0.0 || base::json_number ( report, "snapped_x", -1.0 ) == 100.0 ) && base::json_number ( report, "snapped_y", -1.0 ) == 150.0;

	comp::grip_read ( *open, *box, open->time, now );
	snapped = snapped && base::absolute ( now.position [ 0 ] - 50.0f ) < 0.001f && base::absolute ( now.position [ 1 ] - 150.0f ) < 0.001f;

	draw::surface page;

	actions::script_run ( "comp_time time=0\nkey_path layer=Dot key=2 smooth=true\nlayer_select layer=Dot", out );
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1920, 1080 );
	viewer_frame ( page, 10.0f, 10.0f, false, false, false, false, 0.0 );

	float scale = workbench::viewer_now.scale;
	float kx = workbench::viewer_screen_x ( 200.0f );
	float ky = workbench::viewer_screen_y ( 200.0f );
	int32_t steps = comp::history_now.past.count ( );

	viewer_drag ( page, kx, ky, kx + 30.0f, ky - 12.0f, false, 0.1 );
	dot = comp::composition_find ( *open, "Dot" );
	place = comp::layer_property ( *dot, "position" );

	bool dragged_key = base::absolute ( place->keys [ 1 ].value [ 0 ] - 200.0f - 30.0f / scale ) < 0.01f && base::absolute ( place->keys [ 1 ].value [ 1 ] - 200.0f + 12.0f / scale ) < 0.01f && comp::history_now.past.count ( ) == steps + 1 && comp::history_now.holding == 0 && place->keys [ 1 ].time == 1.0;

	actions::script_run ( "layer_select layer=Box\nviewer_set snap=true", out );
	box = comp::composition_find ( *open, "Box" );
	comp::grip_read ( *open, *box, open->time, now );

	float bx = workbench::viewer_screen_x ( now.position [ 0 ] + 10.0f );
	float by = workbench::viewer_screen_y ( now.position [ 1 ] + 10.0f );
	float aim_x = 200.0f - now.position [ 0 ] + 2.0f;

	viewer_drag ( page, bx, by, bx + aim_x * scale, by + 1.0f, false, 0.3 );
	box = comp::composition_find ( *open, "Box" );
	comp::grip_read ( *open, *box, open->time, now );

	bool hand_snap = base::absolute ( now.position [ 0 ] - 200.0f ) < 0.001f && base::absolute ( now.position [ 1 ] - 150.0f ) < 0.001f && workbench::viewer_now.snap_x < 0.0f;

	studio::frame_now = kept_frame;
	workbench::viewer_now = kept;
	studio::stage_forget ( );
	comp::project_reset ( );

	return smoothed && bent && steady && kept_path && linked && cornered && refused && snapped && dragged_key && hand_snap;
}