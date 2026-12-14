#include "workbench/views/viewer_plugin_tool/viewer_plugin_tool.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/viewer_masks/viewer_masks.h"
#include "plugins/plugin_tools/plugin_tools.h"
#include "studio/stage/stage.h"
#include "base/math/math.h"

workbench::viewer_plugin_tool_state workbench::viewer_plugin_tool_now;

void workbench::viewer_plugin_tool_send ( int32_t index, int32_t step, float x, float y, const comp::composition& open ) {
	slate_tool_event event;
	base::writer answer;

	event.step = step;
	event.x = x;
	event.y = y;
	event.start_x = viewer_plugin_tool_now.start_x;
	event.start_y = viewer_plugin_tool_now.start_y;
	event.time = open.time;
	event.shift = studio::stage_now.mouse.shift ? 1 : 0;
	event.width = open.width;
	event.height = open.height;

	if ( !plugins::tool_step ( index, event, answer ) ) {
		viewer_plugin_tool_now.message = base::text ( answer.get ( ) );
		viewer_plugin_tool_now.dragging = false;
	}
}

void workbench::viewer_plugin_tool ( draw::rect canvas, comp::composition& open ) {
	int32_t index = viewer_now.tool - viewer_tool_plugin_first;

	if ( !plugins::tool_usable ( index ) ) {
		viewer_now.tool = static_cast < int32_t > ( viewer_tool::SELECT );
		viewer_plugin_tool_now.dragging = false;

		return;
	}

	float x = ( studio::stage_now.mouse.x - canvas.x ) / base::most ( canvas.w, 1.0f ) * static_cast < float > ( open.width );
	float y = ( studio::stage_now.mouse.y - canvas.y ) / base::most ( canvas.h, 1.0f ) * static_cast < float > ( open.height );
	bool held = studio::stage_drag ( studio::stage_id ( "viewer_plugin_tool" ), canvas );

	if ( held && !viewer_plugin_tool_now.dragging ) {
		viewer_plugin_tool_now.dragging = true;
		viewer_plugin_tool_now.start_x = x;
		viewer_plugin_tool_now.start_y = y;
		viewer_plugin_tool_now.last_x = x;
		viewer_plugin_tool_now.last_y = y;
		viewer_plugin_tool_now.message = base::text ( "" );
		viewer_plugin_tool_send ( index, SLATE_TOOL_PRESS, x, y, open );

		return;
	}

	if ( held && ( x != viewer_plugin_tool_now.last_x || y != viewer_plugin_tool_now.last_y ) ) {
		viewer_plugin_tool_now.last_x = x;
		viewer_plugin_tool_now.last_y = y;
		viewer_plugin_tool_send ( index, SLATE_TOOL_DRAG, x, y, open );

		return;
	}

	if ( !held && viewer_plugin_tool_now.dragging ) {
		viewer_plugin_tool_now.dragging = false;
		viewer_plugin_tool_send ( index, SLATE_TOOL_RELEASE, viewer_plugin_tool_now.last_x, viewer_plugin_tool_now.last_y, open );
	}
}