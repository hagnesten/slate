#include "workbench/views/plugin_panel_view/plugin_panel_view.h"
#include "plugins/plugin_panels/plugin_panels.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/tabs/tabs.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/icons/icons.h"
#include "base/math/math.h"

workbench::plugin_panel_view_state workbench::plugin_panel_view_now;

void workbench::plugin_panel_view ( draw::rect area ) {
	const char* names [ 16 ];
	int32_t places [ 16 ];
	int32_t count = 0;

	for ( int32_t i = 0; i < plugins::panels_now.entries.count ( ) && count < 16; i++ ) {
		const plugins::panel_entry& each = plugins::panels_now.entries [ i ];

		if ( each.missing || each.plugin < 0 || each.plugin >= plugins::plugins_now.loaded.count ( ) || !plugins::plugins_now.loaded [ each.plugin ].enabled )
			continue;

		names [ count ] = each.title;
		places [ count ] = i;
		count++;
	}

	draw::rect body = studio::pane ( area, "Plugin panels", nullptr, draw::icon::INSPECTOR );

	if ( count == 0 ) {
		studio::pane_hint ( body, "No plugin panels", "Plugins that add panels show them here" );

		return;
	}

	float tall = studio::px ( studio::row_default );
	float gap = studio::px ( studio::gap );
	draw::rect bar = studio::cut_top ( body, tall + gap * 2.0f );

	plugin_panel_view_now.chosen = base::clamp ( plugin_panel_view_now.chosen, 0, count - 1 );
	plugin_panel_view_now.chosen = studio::tabs ( studio::stage_id ( "plugin_panel_tabs" ), draw::rect { bar.x + gap, bar.y + gap, bar.w - gap * 2.0f, tall }, names, count, plugin_panel_view_now.chosen );
	studio::divider_across ( body.x, body.y, body.w );

	const plugins::panel_entry& shown = plugins::panels_now.entries [ places [ plugin_panel_view_now.chosen ] ];
	float pad = studio::px ( 12.0f );

	if ( shown.about [ 0 ] ) {
		draw::rect note = studio::cut_top ( body, tall );

		studio::label ( draw::rect { note.x + pad, note.y, note.w - pad * 2.0f, note.h }, shown.about, draw::type_role::SMALL, studio::ink ( studio::tone::INK_FAINT ) );
	}

	if ( !plugin_panel_view_now.message.empty ( ) ) {
		draw::rect note = studio::cut_bottom ( body, tall );

		studio::label ( draw::rect { note.x + pad, note.y, note.w - pad * 2.0f, note.h }, plugin_panel_view_now.message.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::RECORD ) );
	}

	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	slate_ui ui;
	base::writer answer;

	ui.area = draw::rect { body.x + pad, body.y + pad * 0.5f, body.w - pad * 2.0f, body.h - pad };
	ui.y = ui.area.y;
	ui.id = studio::stage_id ( static_cast < int64_t > ( places [ plugin_panel_view_now.chosen ] ), studio::stage_id ( "plugin_panel" ) );
	target.clip = draw::overlap ( kept, body );

	if ( !plugins::panel_run ( places [ plugin_panel_view_now.chosen ], ui, answer ) )
		plugin_panel_view_now.message = base::text ( answer.get ( ) );
	else if ( answer.size ( ) > 0 && answer.get ( ) [ 0 ] != '{' )
		plugin_panel_view_now.message = base::text ( answer.get ( ) );

	target.clip = kept;
}