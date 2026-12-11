#include "workbench/views/inspector/inspector.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"

void workbench::inspector_view ( draw::rect area ) {
	draw::rect body = studio::pane ( area, "Inspector", nullptr, draw::icon::INSPECTOR );
	draw::rect foot = studio::cut_bottom ( body, studio::px ( 44.0f ) );
	draw::rect ask = draw::inset ( foot, studio::px ( 8.0f ) );

	studio::pane_hint ( body, "Nothing selected", "Select a clip, layer or keyframe" );
	studio::divider_across ( foot.x, foot.y, foot.w );
	studio::button ( studio::stage_id ( "inspector_ask" ), ask, "What can I do here?", studio::button_kind::PLAIN, draw::icon::INFO );
}