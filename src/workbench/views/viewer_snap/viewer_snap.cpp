#include "workbench/views/viewer_snap/viewer_snap.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/viewer_display/viewer_display.h"
#include "studio/stage/stage.h"
#include "base/math/math.h"

void workbench::viewer_snap_draw ( draw::rect stage ) {
	draw::surface& target = *studio::stage_now.target;
	draw::color line = draw::from_hex ( 0x3FC8E8 );
	draw::rect kept = target.clip;

	target.clip = draw::overlap ( kept, stage );

	if ( viewer_now.snap_x >= 0.0f )
		draw::fill ( target, draw::rect { base::round ( viewer_screen_x ( viewer_now.snap_x ) ), stage.y, 1.0f, stage.h }, line );

	if ( viewer_now.snap_y >= 0.0f )
		draw::fill ( target, draw::rect { stage.x, base::round ( viewer_screen_y ( viewer_now.snap_y ) ), stage.w, 1.0f }, line );

	target.clip = kept;
}