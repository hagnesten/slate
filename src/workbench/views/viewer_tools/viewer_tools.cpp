#include "workbench/views/viewer_tools/viewer_tools.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/viewer_masks/viewer_masks.h"
#include "workbench/views/viewer_display/viewer_display.h"
#include "workbench/views/paint_view/paint_view.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "comp/handles/handles.h"
#include "actions/registry/registry.h"
#include "studio/command/command.h"
#include "studio/widgets/button/button.h"
#include "studio/stage/stage.h"
#include "studio/tips/tips.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

workbench::viewer_tools_state workbench::viewer_tools_now;

const workbench::viewer_tool_button workbench::viewer_tool_buttons [ viewer_tool_button_count ] = {
	{ "Select", "select", static_cast < int32_t > ( viewer_tool::SELECT ), -1, false, draw::icon::TOOL_SELECT },
	{ "Hand", "hand", static_cast < int32_t > ( viewer_tool::HAND ), -1, false, draw::icon::TOOL_HAND },
	{ "Zoom", "zoom", static_cast < int32_t > ( viewer_tool::ZOOM ), -1, false, draw::icon::TOOL_ZOOM },
	{ "Rotate", "rotate", static_cast < int32_t > ( viewer_tool::ROTATE ), -1, false, draw::icon::TOOL_ROTATE },
	{ "Anchor", "anchor", static_cast < int32_t > ( viewer_tool::ANCHOR ), -1, false, draw::icon::TOOL_ANCHOR },
	{ "Rectangle", "rectangle", static_cast < int32_t > ( viewer_tool::SHAPE ), -1, false, draw::icon::TOOL_RECTANGLE },
	{ "Ellipse", "ellipse", static_cast < int32_t > ( viewer_tool::SHAPE ), -1, true, draw::icon::TOOL_ELLIPSE },
	{ "Pen", "pen", static_cast < int32_t > ( viewer_tool::PEN ), -1, false, draw::icon::TOOL_PEN },
	{ "Type", "type", static_cast < int32_t > ( viewer_tool::TYPE ), -1, false, draw::icon::TEXT },
	{ "Brush", "brush", static_cast < int32_t > ( viewer_tool::PAINT ), 0, false, draw::icon::TOOL_BRUSH },
	{ "Clone", "clone", static_cast < int32_t > ( viewer_tool::PAINT ), 1, false, draw::icon::TOOL_CLONE },
	{ "Eraser", "eraser", static_cast < int32_t > ( viewer_tool::PAINT ), 2, false, draw::icon::TOOL_ERASER },
	{ "Puppet", "puppet", static_cast < int32_t > ( viewer_tool::PUPPET ), -1, false, draw::icon::TOOL_PUPPET }
};

bool workbench::viewer_tool_lit ( const viewer_tool_button& which ) {
	if ( viewer_now.tool != which.tool )
		return false;

	if ( which.paint >= 0 )
		return paint_now.tool == which.paint;

	if ( which.tool == static_cast < int32_t > ( viewer_tool::SHAPE ) )
		return viewer_tools_now.ellipse == which.ellipse;

	return true;
}

bool workbench::viewer_tool_choose ( const char* name ) {
	for ( const viewer_tool_button& each : viewer_tool_buttons ) {
		if ( !base::equal ( each.name, name ) )
			continue;

		viewer_now.tool = each.tool;

		if ( each.paint >= 0 )
			paint_now.tool = each.paint;

		if ( each.tool == static_cast < int32_t > ( viewer_tool::SHAPE ) )
			viewer_tools_now.ellipse = each.ellipse;

		viewer_tools_now.dragging = false;
		viewer_tools_now.pin = -1;

		return true;
	}

	return false;
}

bool workbench::viewer_tools_named ( float width ) {
	float total = studio::px ( 16.0f ) - studio::px ( 4.0f );

	for ( const viewer_tool_button& each : viewer_tool_buttons )
		total += studio::button_width ( each.label, each.mark ) + studio::px ( 4.0f );

	return total <= width;
}

int32_t workbench::viewer_tools_rows ( float width ) {
	bool named = viewer_tools_named ( width );
	float left = studio::px ( 8.0f );
	float gap = studio::px ( named ? 4.0f : 2.0f );
	float x = left;
	int32_t rows = 1;

	for ( const viewer_tool_button& each : viewer_tool_buttons ) {
		float wide = named ? studio::button_width ( each.label, each.mark ) : studio::px ( 28.0f );

		if ( x + wide > width - studio::px ( 8.0f ) && x > left ) {
			x = left;
			rows++;
		}

		x += wide + gap;
	}

	return rows;
}

void workbench::viewer_tools_bar ( draw::rect area ) {
	bool named = viewer_tools_named ( area.w );
	float left = area.x + studio::px ( 8.0f );
	float gap = studio::px ( named ? 4.0f : 2.0f );
	float x = left;
	float y = area.y;
	float row = studio::px ( viewer_tools_height );
	float tall = studio::px ( 24.0f );
	uint64_t id = studio::stage_id ( "viewer_tools" );

	for ( const viewer_tool_button& each : viewer_tool_buttons ) {
		float wide = named ? studio::button_width ( each.label, each.mark ) : studio::px ( 28.0f );
		uint64_t button_id = studio::stage_id ( each.name, id );
		bool lit = viewer_tool_lit ( each );

		if ( x + wide > area.x + area.w - studio::px ( 8.0f ) && x > left ) {
			x = left;
			y += row;
		}

		draw::rect box { x, y + base::floor ( ( row - tall ) * 0.5f ), wide, tall };

		studio::stage_mark ( button_id, box );

		if ( !named )
			studio::tip ( button_id, box, each.label );

		if ( studio::button ( button_id, box, named ? each.label : "", lit ? studio::button_kind::CHOSEN : studio::button_kind::QUIET, each.mark ) )
			viewer_tool_choose ( lit && each.tool != static_cast < int32_t > ( viewer_tool::SELECT ) ? "select" : each.name );

		x += wide + gap;
	}
}

void workbench::viewer_tools_add ( const char* action, base::json& args, const char* layer, float x, float y ) {
	base::json result;
	base::json place;
	base::json moved;
	base::writer error;
	base::writer value;

	comp::history_mark ( action );
	comp::history_now.holding++;

	bool made = actions::registry_call ( action, args, result, error );

	if ( made ) {
		value.fixed ( x, 1 ).letter ( ',' ).fixed ( y, 1 );
		place.kind = base::json_kind::OBJECT;
		base::json_put ( place, "layer", layer );
		base::json_put ( place, "property", "position" );
		base::json_put ( place, "value", value.get ( ) );
		actions::registry_call ( "property_set", place, moved, error );
		base::json_put ( place, "layer", layer );
		actions::registry_call ( "layer_select", place, moved, error );
	}

	comp::history_now.holding--;
	studio::command_say ( made ? "Added a layer" : error.get ( ), !made );
}

void workbench::viewer_tools_hand ( draw::rect stage, comp::composition& open ) {
	uint64_t id = studio::stage_id ( "viewer_tool_hand" );
	const studio::pointer& mouse = studio::stage_now.mouse;

	studio::stage_mark ( id, stage );

	if ( !studio::stage_drag ( id, stage ) )
		return;

	if ( mouse.pressed ) {
		if ( viewer_now.zoom <= 0.0f ) {
			viewer_now.zoom = base::most ( viewer_now.scale, 0.01f );
			viewer_now.center_x = static_cast < float > ( open.width ) * 0.5f;
			viewer_now.center_y = static_cast < float > ( open.height ) * 0.5f;
		}

		viewer_tools_now.pan_x = mouse.x;
		viewer_tools_now.pan_y = mouse.y;

		return;
	}

	viewer_now.center_x -= ( mouse.x - viewer_tools_now.pan_x ) / base::most ( viewer_now.scale, 0.0001f );
	viewer_now.center_y -= ( mouse.y - viewer_tools_now.pan_y ) / base::most ( viewer_now.scale, 0.0001f );
	viewer_tools_now.pan_x = mouse.x;
	viewer_tools_now.pan_y = mouse.y;
}

void workbench::viewer_tools_zoom ( draw::rect stage, comp::composition& open, float margin ) {
	uint64_t id = studio::stage_id ( "viewer_tool_zoom" );
	const studio::pointer& mouse = studio::stage_now.mouse;

	studio::stage_mark ( id, stage );

	if ( studio::stage_pressed ( id, stage ) )
		viewer_zoom_at ( stage, open, viewer_zoom_next ( base::most ( viewer_now.scale, 0.001f ), mouse.alt || mouse.shift ? -1 : 1 ), mouse.x, mouse.y, margin );
}

void workbench::viewer_tools_shape ( draw::rect canvas, comp::composition& open ) {
	uint64_t id = studio::stage_id ( "viewer_tool_shape" );
	float x = 0.0f;
	float y = 0.0f;

	viewer_comp_point ( studio::stage_now.mouse.x, studio::stage_now.mouse.y, x, y );
	studio::stage_mark ( id, canvas );

	if ( studio::stage_drag ( id, canvas ) ) {
		if ( !viewer_tools_now.dragging ) {
			viewer_tools_now.dragging = true;
			viewer_tools_now.from_x = x;
			viewer_tools_now.from_y = y;
		}

		viewer_tools_now.to_x = x;
		viewer_tools_now.to_y = y;

		return;
	}

	if ( !viewer_tools_now.dragging )
		return;

	viewer_tools_now.dragging = false;

	float wide = base::round ( base::absolute ( viewer_tools_now.to_x - viewer_tools_now.from_x ) );
	float tall = base::round ( base::absolute ( viewer_tools_now.to_y - viewer_tools_now.from_y ) );

	if ( studio::stage_now.mouse.shift ) {
		wide = base::most ( wide, tall );
		tall = wide;
	}

	if ( wide < 2.0f || tall < 2.0f )
		return;

	int32_t count = 1;

	for ( const comp::layer& each : open.layers )
		count += base::starts ( each.name.get ( ), viewer_tools_now.ellipse ? "Ellipse" : "Rectangle" ) ? 1 : 0;

	base::writer name;
	base::json args;
	float sign_x = viewer_tools_now.to_x >= viewer_tools_now.from_x ? 1.0f : -1.0f;
	float sign_y = viewer_tools_now.to_y >= viewer_tools_now.from_y ? 1.0f : -1.0f;

	name.add ( viewer_tools_now.ellipse ? "Ellipse " : "Rectangle " ).number ( count );
	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "name", name.get ( ) );
	base::json_put ( args, "shape", viewer_tools_now.ellipse ? "ellipse" : "rectangle" );
	base::json_put ( args, "width", static_cast < double > ( wide ) );
	base::json_put ( args, "height", static_cast < double > ( tall ) );
	base::json_put ( args, "color", paint_color ( ) );
	viewer_tools_add ( "layer_add_shape", args, name.get ( ), viewer_tools_now.from_x + sign_x * wide * 0.5f, viewer_tools_now.from_y + sign_y * tall * 0.5f );
}

void workbench::viewer_tools_type ( draw::rect canvas, comp::composition& open ) {
	uint64_t id = studio::stage_id ( "viewer_tool_type" );
	float x = 0.0f;
	float y = 0.0f;

	viewer_comp_point ( studio::stage_now.mouse.x, studio::stage_now.mouse.y, x, y );
	studio::stage_mark ( id, canvas );

	if ( !studio::stage_pressed ( id, canvas ) )
		return;

	int32_t count = 1;

	for ( const comp::layer& each : open.layers )
		count += base::starts ( each.name.get ( ), "Text " ) ? 1 : 0;

	base::writer name;
	base::json args;

	name.add ( "Text " ).number ( count );
	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "name", name.get ( ) );
	base::json_put ( args, "text", "Text" );
	base::json_put ( args, "size", static_cast < double > ( base::round ( static_cast < float > ( open.height ) * 0.08f ) ) );
	base::json_put ( args, "color", "#ffffff" );
	viewer_tools_add ( "layer_add_text", args, name.get ( ), base::round ( x ), base::round ( y ) );
}

void workbench::viewer_tools_puppet ( draw::rect canvas, comp::composition& open ) {
	uint64_t id = studio::stage_id ( "viewer_tool_puppet" );
	comp::layer* target = nullptr;
	float x = 0.0f;
	float y = 0.0f;

	for ( comp::layer& each : open.layers )
		if ( each.id == comp::project_now.selected && comp::handle_able ( each ) )
			target = &each;

	studio::stage_mark ( id, canvas );

	if ( !target )
		return;

	draw::affine place = comp::layer_place ( open, *target, open.time );

	viewer_comp_point ( studio::stage_now.mouse.x, studio::stage_now.mouse.y, x, y );

	float lx = 0.0f;
	float ly = 0.0f;

	viewer_to_layer ( place, x, y, lx, ly );

	bool held = studio::stage_drag ( id, canvas );

	if ( held && studio::stage_now.mouse.pressed ) {
		float reach = studio::px ( 10.0f ) / base::most ( viewer_now.scale, 0.0001f );

		viewer_tools_now.pin = -1;

		for ( int32_t i = 0; i < target->pins.count ( ); i++ ) {
			float now [ 4 ] = { target->pins [ i ].rest [ 0 ], target->pins [ i ].rest [ 1 ], 0.0f, 0.0f };
			float px = 0.0f;
			float py = 0.0f;

			comp::layer_value ( open, *target, target->pins [ i ].name.get ( ), open.time, now );
			draw::affine_apply ( place, now [ 0 ], now [ 1 ], px, py );

			if ( base::absolute ( px - x ) <= reach && base::absolute ( py - y ) <= reach )
				viewer_tools_now.pin = i;
		}

		viewer_tools_now.dragging = true;
		viewer_tools_now.from_x = lx;
		viewer_tools_now.from_y = ly;
	}

	if ( held ) {
		viewer_tools_now.to_x = lx;
		viewer_tools_now.to_y = ly;

		return;
	}

	if ( !viewer_tools_now.dragging )
		return;

	viewer_tools_now.dragging = false;

	base::json args;
	base::writer at;
	base::writer layer;

	layer.add ( "id:" ).number ( static_cast < int64_t > ( target->id ) );
	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "layer", layer.get ( ) );

	if ( viewer_tools_now.pin < 0 ) {
		at.fixed ( viewer_tools_now.from_x, 1 ).letter ( ',' ).fixed ( viewer_tools_now.from_y, 1 );
		base::json_put ( args, "at", at.get ( ) );
		studio::command_run ( "puppet_pin", args );

		return;
	}

	at.fixed ( viewer_tools_now.to_x, 1 ).letter ( ',' ).fixed ( viewer_tools_now.to_y, 1 );
	base::json_put ( args, "pin", static_cast < double > ( viewer_tools_now.pin + 1 ) );
	base::json_put ( args, "to", at.get ( ) );
	studio::command_run ( "puppet_move", args );
	viewer_tools_now.pin = -1;
}

void workbench::viewer_tools_use ( draw::rect stage, draw::rect canvas, comp::composition& open, float margin ) {
	int32_t tool = viewer_now.tool;

	if ( tool == static_cast < int32_t > ( viewer_tool::HAND ) )
		viewer_tools_hand ( stage, open );
	else if ( tool == static_cast < int32_t > ( viewer_tool::ZOOM ) )
		viewer_tools_zoom ( stage, open, margin );
	else if ( tool == static_cast < int32_t > ( viewer_tool::SHAPE ) )
		viewer_tools_shape ( canvas, open );
	else if ( tool == static_cast < int32_t > ( viewer_tool::TYPE ) )
		viewer_tools_type ( canvas, open );
	else if ( tool == static_cast < int32_t > ( viewer_tool::PUPPET ) )
		viewer_tools_puppet ( canvas, open );
}

void workbench::viewer_tools_preview ( const comp::composition& open ) {
	if ( !viewer_tools_now.dragging || viewer_now.tool != static_cast < int32_t > ( viewer_tool::SHAPE ) )
		return;

	draw::surface& target = *studio::stage_now.target;
	draw::color tint = studio::ink ( studio::tone::ACCENT );
	float left = viewer_screen_x ( viewer_tools_now.from_x );
	float top = viewer_screen_y ( viewer_tools_now.from_y );
	float right = viewer_screen_x ( viewer_tools_now.to_x );
	float bottom = viewer_screen_y ( viewer_tools_now.to_y );

	draw::line ( target, left, top, right, top, 1.0f, tint );
	draw::line ( target, right, top, right, bottom, 1.0f, tint );
	draw::line ( target, right, bottom, left, bottom, 1.0f, tint );
	draw::line ( target, left, bottom, left, top, 1.0f, tint );
}