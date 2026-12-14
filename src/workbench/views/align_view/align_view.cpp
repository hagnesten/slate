#include "workbench/views/align_view/align_view.h"
#include "workbench/views/inspector/inspector.h"
#include "studio/command/command.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "comp/project/project.h"
#include "draw/icons/icons.h"
#include "base/json/json.h"
#include "base/math/math.h"

void workbench::align_buttons ( draw::rect& area, const char* const* labels, const char* const* values, int32_t count, const char* action, const char* key, bool usable, uint64_t id ) {
	float tall = studio::px ( 28.0f );
	float pad = studio::px ( 12.0f );
	float gap = studio::px ( 6.0f );

	if ( area.h < tall + gap )
		return;

	draw::rect row = studio::cut_top ( area, tall + gap );
	float wide = ( row.w - pad * 2.0f - gap * static_cast < float > ( count - 1 ) ) / static_cast < float > ( count );

	for ( int32_t i = 0; i < count; i++ ) {
		draw::rect cell { base::round ( row.x + pad + static_cast < float > ( i ) * ( wide + gap ) ), row.y, base::round ( wide ), tall };

		studio::stage_mark ( studio::stage_id ( static_cast < int64_t > ( i ), id ), cell );

		if ( !studio::button ( studio::stage_id ( static_cast < int64_t > ( i ), id ), cell, labels [ i ], usable ? studio::button_kind::PLAIN : studio::button_kind::QUIET ) || !usable )
			continue;

		base::json args;

		args.kind = base::json_kind::OBJECT;
		base::json_put ( args, key, values [ i ] );
		studio::command_run ( action, args );
	}
}

void workbench::align_view ( draw::rect area ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	draw::rect body = studio::pane ( area, "Align", nullptr, draw::icon::INSPECTOR );

	if ( !open ) {
		studio::pane_hint ( body, "No composition open", "Open a composition to line up its layers" );

		return;
	}

	const comp::layer* chosen = nullptr;
	int32_t visible = 0;

	for ( const comp::layer& each : open->layers ) {
		if ( each.id == comp::project_now.selected )
			chosen = &each;

		if ( each.shown && !each.locked )
			visible++;
	}

	const char* across_labels [ 3 ] = { "Left", "Center", "Right" };
	const char* across_values [ 3 ] = { "left", "center", "right" };
	const char* down_labels [ 3 ] = { "Top", "Middle", "Bottom" };
	const char* down_values [ 3 ] = { "top", "middle", "bottom" };
	const char* spread_labels [ 2 ] = { "Across", "Down" };
	const char* spread_values [ 2 ] = { "across", "down" };
	float pad = studio::px ( 12.0f );
	float tall = studio::px ( 24.0f );

	inspector_caption ( studio::cut_top ( body, studio::px ( studio::row_default ) ), "Align to composition" );

	if ( body.h >= tall ) {
		draw::rect note = studio::cut_top ( body, tall );

		studio::label ( draw::rect { note.x + pad, note.y, note.w - pad * 2.0f, note.h }, chosen ? chosen->name.get ( ) : "Select a layer to align", draw::type_role::BODY, studio::ink ( chosen ? studio::tone::INK : studio::tone::INK_FAINT ) );
	}

	align_buttons ( body, across_labels, across_values, 3, "layer_align", "edge", chosen != nullptr, studio::stage_id ( "align_across" ) );
	align_buttons ( body, down_labels, down_values, 3, "layer_align", "edge", chosen != nullptr, studio::stage_id ( "align_down" ) );
	inspector_caption ( studio::cut_top ( body, studio::px ( studio::row_default ) ), "Distribute layers" );

	if ( body.h >= tall ) {
		draw::rect note = studio::cut_top ( body, tall );
		const char* said = visible >= 3 ? "Spaces the visible layers evenly between the outermost two" : "Needs three or more visible, unlocked layers";

		studio::label ( draw::rect { note.x + pad, note.y, note.w - pad * 2.0f, note.h }, said, draw::type_role::BODY, studio::ink ( visible >= 3 ? studio::tone::INK_SOFT : studio::tone::INK_FAINT ) );
	}

	align_buttons ( body, spread_labels, spread_values, 2, "layer_distribute", "axis", visible >= 3, studio::stage_id ( "align_spread" ) );
}