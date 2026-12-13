#include "workbench/views/node_view/node_view.h"
#include "comp/project/project.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/command/command.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/json/json.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

workbench::node_view_state workbench::node_view_now;

draw::rect workbench::node_box ( const comp::node_graph& graph, int32_t index, draw::rect body ) {
	const comp::node_item& item = graph.items [ index ];
	float gap = studio::px ( 24.0f );
	float column = ( body.w - gap * 2.0f ) / 3.0f;
	float wide = base::least ( column - gap, studio::px ( 240.0f ) );
	float tall = studio::px ( 40.0f );
	float step = studio::px ( 52.0f );
	float x = body.x + gap + column * static_cast < float > ( item.column ) + ( column - wide ) * 0.5f;
	float y = body.y + studio::px ( 16.0f ) + step * static_cast < float > ( item.row ) - node_view_now.scroll;

	return draw::rect { base::round ( x ), base::round ( y ), base::round ( wide ), tall };
}

void workbench::node_link_draw ( draw::rect from, draw::rect to, comp::link_kind kind ) {
	draw::surface& target = *studio::stage_now.target;
	draw::color tint = studio::ink ( kind == comp::link_kind::FEEDS ? studio::tone::INK_FAINT : studio::tone::INK_SOFT );
	float width = studio::px ( 1.0f );

	if ( kind == comp::link_kind::MATTE || kind == comp::link_kind::PARENT ) {
		float side = kind == comp::link_kind::MATTE ? from.x - studio::px ( 12.0f ) : from.x + from.w + studio::px ( 12.0f );
		float start = kind == comp::link_kind::MATTE ? from.x : from.x + from.w;
		float a = from.y + from.h * 0.5f;
		float b = to.y + to.h * 0.5f;

		draw::line ( target, start, a, side, a, width, tint );
		draw::line ( target, side, a, side, b, width, tint );
		draw::line ( target, side, b, start, b, width, tint );

		return;
	}

	float x0 = from.x + from.w;
	float y0 = from.y + from.h * 0.5f;
	float x1 = to.x;
	float y1 = to.y + to.h * 0.5f;
	float middle = base::round ( ( x0 + x1 ) * 0.5f );

	draw::line ( target, x0, y0, middle, y0, width, tint );
	draw::line ( target, middle, y0, middle, y1, width, tint );
	draw::line ( target, middle, y1, x1, y1, width, tint );
}

void workbench::node_card ( const comp::node_item& item, draw::rect box, bool chosen, uint64_t id ) {
	draw::surface& target = *studio::stage_now.target;
	float radius = studio::px ( 4.0f );
	draw::rect words { box.x + studio::px ( 12.0f ), box.y + studio::px ( 3.0f ), box.w - studio::px ( 24.0f ), studio::px ( 18.0f ) };

	draw::fill_round ( target, box, radius, studio::ink ( item.kind == comp::node_kind::OUTPUT ? studio::tone::RAISED : studio::tone::SUNKEN ) );
	draw::fill_round ( target, box, radius, studio::ink ( studio::tone::HOVER, studio::stage_glow ( id, box ) ) );
	draw::outline_round ( target, box, radius, 1.0f, studio::ink ( chosen ? studio::tone::ACCENT : studio::tone::LINE ) );
	studio::label ( words, item.name.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
	studio::label ( draw::rect { words.x, words.y + studio::px ( 17.0f ), words.w, studio::px ( 16.0f ) }, item.detail.get ( ), draw::type_role::SMALL, studio::ink ( studio::tone::INK_FAINT ) );
}

void workbench::node_view ( draw::rect area ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	draw::rect body = studio::pane ( area, "Node view", open ? open->name.get ( ) : nullptr, draw::icon::COMP );
	comp::node_graph graph;

	node_view_now.drawn = 0;

	if ( !open ) {
		studio::pane_hint ( body, "Node view", "Opens with a composition" );

		return;
	}

	comp::node_build ( *open, graph );

	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	uint64_t id = studio::stage_id ( "node_view" );
	float total = studio::px ( 32.0f ) + studio::px ( 52.0f ) * static_cast < float > ( graph.rows );
	float most = base::most ( total - body.h, 0.0f );

	if ( studio::stage_over ( body ) && studio::stage_now.mouse.wheel != 0.0f )
		node_view_now.scroll -= studio::stage_now.mouse.wheel * studio::px ( 52.0f );

	node_view_now.scroll = base::clamp ( node_view_now.scroll, 0.0f, most );
	node_view_now.overflow = most > 0.0f;
	target.clip = draw::overlap ( kept, body );

	for ( const comp::node_link& each : graph.links )
		node_link_draw ( node_box ( graph, each.from, body ), node_box ( graph, each.to, body ), each.kind );

	for ( int32_t i = 0; i < graph.items.count ( ); i++ ) {
		const comp::node_item& item = graph.items [ i ];
		draw::rect box = node_box ( graph, i, body );
		uint64_t card = studio::stage_id ( static_cast < int64_t > ( item.id ) * 4 + static_cast < int64_t > ( item.kind ), id );
		bool chosen = item.kind == comp::node_kind::LAYER && item.id == comp::project_now.selected;

		studio::stage_mark ( card, box );
		node_card ( item, box, chosen, card );
		node_view_now.drawn++;

		if ( !studio::stage_pressed ( card, box ) )
			continue;

		base::json args;
		base::writer key;

		if ( item.kind == comp::node_kind::LAYER ) {
			key.add ( "id:" ).number ( static_cast < int64_t > ( item.id ) );
			base::json_put ( args, "layer", key.get ( ) );
			studio::command_run ( "layer_select", args );
		}
		else if ( item.kind == comp::node_kind::NESTED ) {
			const comp::composition* inner = comp::project_comp ( item.id );

			if ( inner ) {
				base::json_put ( args, "comp", inner->name.get ( ) );
				studio::command_run ( "comp_open", args );
			}
		}
	}

	if ( most > 0.0f ) {
		float bar_tall = base::most ( body.h * body.h / total, studio::px ( 24.0f ) );
		float bar_y = body.y + ( body.h - bar_tall ) * node_view_now.scroll / most;

		draw::fill_round ( target, draw::rect { body.x + body.w - studio::px ( 6.0f ), bar_y, studio::px ( 4.0f ), bar_tall }, studio::px ( 2.0f ), studio::ink ( studio::tone::INK_FAINT, 0.6f ) );
	}

	target.clip = kept;
}