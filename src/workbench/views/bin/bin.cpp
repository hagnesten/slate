#include "workbench/views/bin/bin.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/button/button.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"

void workbench::bin_view ( draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect body = studio::pane ( area, "Bin", "0 items", draw::icon::BIN );
	draw::rect tools = studio::cut_top ( body, studio::px ( 44.0f ) );
	draw::rect row = draw::inset ( tools, studio::px ( 8.0f ) );
	draw::rect add = studio::cut_right ( row, studio::button_width ( "Import", draw::icon::IMPORT ) );
	uint64_t id = studio::stage_id ( "bin" );

	studio::cut_right ( row, studio::px ( 8.0f ) );
	draw::fill_round ( target, row, studio::px ( studio::radius_control ), studio::ink ( studio::tone::SUNKEN ) );
	draw::outline_round ( target, row, studio::px ( studio::radius_control ), 1.0f, studio::ink ( studio::tone::LINE ) );
	draw::icon_draw ( target, draw::icon::SEARCH, row.x + studio::px ( 8.0f ), row.y + ( row.h - studio::px ( 16.0f ) ) * 0.5f, studio::px ( 16.0f ), studio::ink ( studio::tone::INK_FAINT ) );
	studio::label ( draw::rect { row.x + studio::px ( 32.0f ), row.y, row.w - studio::px ( 40.0f ), row.h }, "Search", draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT ) );
	studio::button ( studio::stage_id ( "import", id ), add, "Import", studio::button_kind::PLAIN, draw::icon::IMPORT );
	studio::divider_across ( tools.x, tools.y + tools.h - 1.0f, tools.w );
	studio::pane_hint ( body, "No media yet", "Import files or drop them here" );
}