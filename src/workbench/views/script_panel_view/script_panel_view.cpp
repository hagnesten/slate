#include "workbench/views/script_panel_view/script_panel_view.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/tabs/tabs.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/scroller/scroller.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "comp/project/project.h"
#include "script/js_builtins/js_builtins.h"
#include "draw/icons/icons.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

workbench::script_panel_view_state workbench::script_panel_view_now;

bool workbench::script_panel_records ( const studio::script_ui_window& window, base::list < script_panel_record >& out ) {
	script::value list;

	out.clear ( );

	if ( !studio::script_ui_draw_list ( window, list ) )
		return false;

	studio::script_ui_run& run = studio::script_ui_now.runs [ window.run ];

	for ( const script::value& row : list.ref->items ) {
		if ( row.type != script::kind::LIST || !row.ref || row.ref->items.count ( ) < 12 )
			continue;

		const base::list < script::value >& cell = row.ref->items;
		script_panel_record& made = out.emplace ( );
		base::writer kind;
		base::writer words;
		base::writer name;

		studio::script_ui_text ( run, cell [ 1 ], kind );
		studio::script_ui_text ( run, cell [ 6 ], words );
		studio::script_ui_text ( run, cell [ 11 ], name );
		made.id = static_cast < int32_t > ( script::as_real ( cell [ 0 ] ) );
		made.type = base::text ( kind.size ( ) ? kind.get ( ) : "" );
		made.x = static_cast < float > ( script::as_real ( cell [ 2 ] ) );
		made.y = static_cast < float > ( script::as_real ( cell [ 3 ] ) );
		made.w = static_cast < float > ( script::as_real ( cell [ 4 ] ) );
		made.h = static_cast < float > ( script::as_real ( cell [ 5 ] ) );
		made.text = base::text ( words.size ( ) ? words.get ( ) : "" );
		made.value = script::numeric ( cell [ 7 ] ) ? script::as_real ( cell [ 7 ] ) : script::truthy ( cell [ 7 ] ) ? 1.0 : 0.0;
		made.enabled = script::truthy ( cell [ 8 ] );
		made.flags = script::numeric ( cell [ 10 ] ) ? static_cast < int32_t > ( script::as_real ( cell [ 10 ] ) ) : 0;
		made.name = base::text ( name.size ( ) ? name.get ( ) : "" );

		if ( cell [ 9 ].type != script::kind::LIST || !cell [ 9 ].ref )
			continue;

		const base::list < script::value >& extra = cell [ 9 ].ref->items;

		if ( made.type.is ( "slider" ) || made.type.is ( "progressbar" ) ) {
			made.least = extra.count ( ) > 0 ? script::as_real ( extra [ 0 ] ) : 0.0;
			made.most = extra.count ( ) > 1 ? script::as_real ( extra [ 1 ] ) : 0.0;

			continue;
		}

		for ( const script::value& each : extra ) {
			base::writer item;

			studio::script_ui_text ( run, each, item );
			made.items.push ( base::text ( item.size ( ) ? item.get ( ) : "" ) );
		}
	}

	return !out.empty ( );
}

draw::rect workbench::script_panel_place ( const script_panel_record& one, float left, float top ) {
	return draw::rect { base::round ( left + studio::px ( one.x ) ), base::round ( top + studio::px ( one.y ) ), base::round ( studio::px ( one.w ) ), base::round ( studio::px ( one.h ) ) };
}

float& workbench::script_panel_offset ( script::object* root, int32_t control ) {
	for ( script_panel_scroll& each : script_panel_view_now.scrolls )
		if ( each.root == root && each.control == control )
			return each.offset;

	script_panel_scroll& made = script_panel_view_now.scrolls.emplace ( );

	made.root = root;
	made.control = control;

	return made.offset;
}

void workbench::script_panel_pick ( const studio::script_ui_window& window, int32_t control ) {
	studio::script_ui_now.picked_root = window.root.ref;
	studio::script_ui_now.picked_control = control;
	studio::script_ui_now.picked_selected = comp::project_now.selected;
}

bool workbench::script_panel_control ( const studio::script_ui_window& window, const script_panel_record& one, draw::rect area, uint64_t parent ) {
	draw::surface& target = *studio::stage_now.target;
	script_panel_view_state& view = script_panel_view_now;
	studio::script_ui_run& run = studio::script_ui_now.runs [ window.run ];
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( one.id ), parent );
	const char* words = one.text.get ( ) ? one.text.get ( ) : "";
	draw::color writing = studio::ink ( one.enabled ? studio::tone::INK : studio::tone::INK_FAINT );
	float radius = studio::px ( studio::radius_control );

	if ( one.type.is ( "panel" ) ) {
		draw::outline_round ( target, area, radius, 1.0f, studio::ink ( studio::tone::LINE ) );

		if ( words [ 0 ] )
			studio::label ( draw::rect { area.x + studio::px ( 10.0f ), area.y + studio::px ( 4.0f ), area.w - studio::px ( 20.0f ), studio::px ( 18.0f ) }, words, draw::type_role::CAPTION, studio::ink ( studio::tone::INK_SOFT ) );

		return false;
	}

	if ( one.type.is ( "statictext" ) ) {
		float line = studio::px ( 20.0f );
		int32_t row = 0;
		int32_t start = 0;

		for ( int32_t i = 0; ; i++ ) {
			if ( words [ i ] && words [ i ] != '\n' )
				continue;

			base::text piece ( words + start, i - start );

			studio::label ( draw::rect { area.x, area.y + line * static_cast < float > ( row ), area.w, line }, piece.get ( ) ? piece.get ( ) : "", draw::type_role::BODY, writing );
			row++;
			start = i + 1;

			if ( !words [ i ] )
				break;
		}

		return false;
	}

	if ( one.type.is ( "button" ) ) {
		if ( !one.enabled ) {
			draw::fill_round ( target, area, radius, studio::ink ( studio::tone::SUNKEN ) );
			studio::label ( area, words, draw::type_role::BODY, writing, studio::align::CENTER );

			return false;
		}

		if ( !studio::button ( id, area, words, ( one.flags & 8 ) ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) )
			return false;

		script_panel_pick ( window, one.id );
		studio::script_ui_event ( window, one.id, "press", script::make_undefined ( ) );

		return true;
	}

	if ( one.type.is ( "checkbox" ) || one.type.is ( "radiobutton" ) ) {
		bool on = one.value != 0.0;
		bool round = one.type.is ( "radiobutton" );
		float box = studio::px ( 16.0f );
		draw::rect mark { area.x, area.y + base::floor ( ( area.h - box ) * 0.5f ), box, box };

		if ( one.enabled )
			draw::fill ( target, area, studio::ink ( studio::tone::HOVER, studio::stage_glow ( id, area ) * 0.6f ) );

		draw::fill_round ( target, mark, round ? box * 0.5f : radius, studio::ink ( on ? studio::tone::ACCENT : studio::tone::SUNKEN ) );
		draw::outline_round ( target, mark, round ? box * 0.5f : radius, 1.0f, studio::ink ( on ? studio::tone::ACCENT : studio::tone::LINE ) );

		if ( on && round )
			draw::fill_round ( target, draw::inset ( mark, studio::px ( 5.0f ) ), studio::px ( 3.0f ), studio::ink ( studio::tone::ACCENT_INK ) );

		studio::label ( draw::rect { area.x + box + studio::px ( 8.0f ), area.y, area.w - box - studio::px ( 8.0f ), area.h }, words, draw::type_role::BODY, writing );

		if ( !one.enabled || !studio::stage_pressed ( id, area ) )
			return false;

		script_panel_pick ( window, one.id );
		studio::script_ui_event ( window, one.id, "press", script::make_undefined ( ) );

		return true;
	}

	if ( one.type.is ( "edittext" ) ) {
		if ( !one.enabled || ( one.flags & 2 ) ) {
			draw::fill_round ( target, area, radius, studio::ink ( studio::tone::SUNKEN ) );
			draw::outline_round ( target, area, radius, 1.0f, studio::ink ( studio::tone::LINE ) );
			studio::label ( draw::rect { area.x + studio::px ( 8.0f ), area.y, area.w - studio::px ( 16.0f ), base::least ( area.h, studio::px ( 28.0f ) ) }, words, draw::type_role::BODY, writing );

			return false;
		}

		studio::field_text temp;
		bool owned = studio::stage_now.focus == id && view.editing == id;
		studio::field_text& use = owned ? view.field : temp;

		if ( !owned )
			studio::field_set ( temp, words );

		bool changed = studio::field ( id, area, use, "" );

		if ( studio::stage_now.focus == id && view.editing != id ) {
			view.editing = id;
			studio::field_set ( view.field, studio::field_get ( use ) );
			script_panel_pick ( window, one.id );
		}

		if ( studio::stage_now.focus == id && studio::stage_key ( host::key::ENTER ) ) {
			studio::stage_now.focus = 0;
			view.editing = 0;
			studio::script_ui_event ( window, one.id, "commit", script::make_text ( run.memory, studio::field_get ( use ) ) );

			return true;
		}

		if ( !changed )
			return false;

		studio::script_ui_event ( window, one.id, "text", script::make_text ( run.memory, studio::field_get ( use ) ) );

		return true;
	}

	if ( one.type.is ( "slider" ) || one.type.is ( "progressbar" ) ) {
		double low = base::least ( one.least, one.most );
		double high = base::most ( one.least, one.most );
		float share = high > low ? static_cast < float > ( ( base::clamp ( one.value, low, high ) - low ) / ( high - low ) ) : 0.0f;
		bool slider = one.type.is ( "slider" );
		float thick = slider ? studio::px ( 4.0f ) : base::least ( area.h, studio::px ( 8.0f ) );
		draw::rect track { area.x, base::round ( area.y + ( area.h - thick ) * 0.5f ), area.w, thick };

		draw::fill_round ( target, track, thick * 0.5f, studio::ink ( studio::tone::SUNKEN ) );
		draw::fill_round ( target, draw::rect { track.x, track.y, base::round ( track.w * share ), track.h }, thick * 0.5f, studio::ink ( one.enabled ? studio::tone::ACCENT : studio::tone::INK_FAINT ) );

		if ( !slider )
			return false;

		draw::fill_round ( target, draw::rect { base::round ( track.x + track.w * share - studio::px ( 6.0f ) ), track.y - studio::px ( 4.0f ), studio::px ( 12.0f ), studio::px ( 12.0f ) }, studio::px ( 6.0f ), studio::ink ( one.enabled ? studio::tone::INK : studio::tone::INK_FAINT ) );

		if ( !one.enabled )
			return false;

		if ( studio::stage_drag ( id, area ) ) {
			float at = base::clamp ( ( studio::stage_now.mouse.x - track.x ) / base::most ( track.w, 1.0f ), 0.0f, 1.0f );
			double wanted = low + static_cast < double > ( at ) * ( high - low );

			if ( view.sliding != one.id )
				script_panel_pick ( window, one.id );

			view.sliding = one.id;

			if ( base::absolute ( wanted - one.value ) < 0.0001 )
				return false;

			studio::script_ui_event ( window, one.id, "value", script::js_number_value ( wanted ) );

			return true;
		}

		if ( view.sliding != one.id )
			return false;

		view.sliding = -1;
		studio::script_ui_event ( window, one.id, "release", script::make_undefined ( ) );

		return true;
	}

	if ( one.type.is ( "dropdownlist" ) ) {
		int32_t chosen = static_cast < int32_t > ( one.value );
		const char* shown = chosen >= 0 && chosen < one.items.count ( ) ? one.items [ chosen ].get ( ) : "";
		float mark = studio::px ( 16.0f );
		bool open = view.open_root == window.root.ref && view.open_list == one.id;

		draw::fill_round ( target, area, radius, studio::ink ( studio::tone::SUNKEN ) );
		draw::fill_round ( target, area, radius, studio::ink ( studio::tone::HOVER, one.enabled ? studio::stage_glow ( id, area ) * 0.6f : 0.0f ) );
		draw::outline_round ( target, area, radius, 1.0f, studio::ink ( open ? studio::tone::ACCENT : studio::tone::LINE ) );
		studio::label ( draw::rect { area.x + studio::px ( 8.0f ), area.y, area.w - mark - studio::px ( 16.0f ), area.h }, shown ? shown : "", draw::type_role::BODY, writing );
		draw::icon_draw ( target, draw::icon::TWIRL_OPEN, area.x + area.w - mark - studio::px ( 6.0f ), area.y + base::floor ( ( area.h - mark ) * 0.5f ), mark, studio::ink ( studio::tone::INK_SOFT ) );

		if ( !one.enabled || !studio::stage_pressed ( id, area ) )
			return false;

		script_panel_pick ( window, one.id );
		view.open_root = open ? nullptr : window.root.ref;
		view.open_list = open ? -1 : one.id;

		return false;
	}

	if ( one.type.is ( "listbox" ) ) {
		float row = studio::px ( 24.0f );
		float& offset = script_panel_offset ( window.root.ref, one.id );
		float content = row * static_cast < float > ( one.items.count ( ) ) + studio::px ( 8.0f );
		draw::rect kept = target.clip;
		int32_t chosen = static_cast < int32_t > ( one.value );

		draw::fill_round ( target, area, radius, studio::ink ( studio::tone::SUNKEN ) );
		draw::outline_round ( target, area, radius, 1.0f, studio::ink ( studio::tone::LINE ) );

		if ( studio::stage_over ( area ) )
			offset -= studio::stage_now.mouse.wheel * row * 3.0f;

		offset = base::clamp ( offset, 0.0f, base::most ( 0.0f, content - area.h ) );
		target.clip = draw::overlap ( kept, draw::inset ( area, 1.0f ) );

		bool acted = false;

		for ( int32_t i = 0; i < one.items.count ( ) && !acted; i++ ) {
			draw::rect line { area.x + studio::px ( 4.0f ), base::round ( area.y + studio::px ( 4.0f ) + row * static_cast < float > ( i ) - offset ), area.w - studio::px ( 8.0f ), row };
			uint64_t item_id = studio::stage_id ( static_cast < int64_t > ( i ), id );

			if ( line.y + line.h < area.y || line.y > area.y + area.h )
				continue;

			if ( i == chosen )
				draw::fill_round ( target, line, radius, studio::ink ( studio::tone::ACCENT, 0.25f ) );
			else if ( one.enabled )
				draw::fill_round ( target, line, radius, studio::ink ( studio::tone::HOVER, studio::stage_glow ( item_id, line ) * 0.6f ) );

			studio::label ( draw::rect { line.x + studio::px ( 6.0f ), line.y, line.w - studio::px ( 12.0f ), line.h }, one.items [ i ].get ( ) ? one.items [ i ].get ( ) : "", draw::type_role::BODY, writing );

			if ( !one.enabled || !studio::stage_pressed ( item_id, draw::overlap ( line, area ) ) )
				continue;

			script_panel_pick ( window, one.id );
			studio::script_ui_event ( window, one.id, "pick", script::make_int ( i ) );
			acted = true;
		}

		target.clip = kept;

		return acted;
	}

	return false;
}

void workbench::script_panel_open_list ( const studio::script_ui_window& window, const script_panel_record& one, draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	float row = studio::px ( 26.0f );
	float radius = studio::px ( studio::radius_control );
	draw::rect list { area.x, area.y + area.h + studio::px ( 2.0f ), area.w, row * static_cast < float > ( one.items.count ( ) ) + studio::px ( 8.0f ) };
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( one.id ), studio::stage_id ( "script_panel_list" ) );
	int32_t chosen = static_cast < int32_t > ( one.value );

	draw::fill_round ( target, list, radius, studio::ink ( studio::tone::RAISED ) );
	draw::outline_round ( target, list, radius, 1.0f, studio::ink ( studio::tone::LINE ) );

	for ( int32_t i = 0; i < one.items.count ( ); i++ ) {
		draw::rect line { list.x + studio::px ( 4.0f ), list.y + studio::px ( 4.0f ) + row * static_cast < float > ( i ), list.w - studio::px ( 8.0f ), row };
		uint64_t item_id = studio::stage_id ( static_cast < int64_t > ( i ), id );

		draw::fill_round ( target, line, radius, i == chosen ? studio::ink ( studio::tone::ACCENT, 0.25f ) : studio::ink ( studio::tone::HOVER, studio::stage_glow ( item_id, line ) * 0.6f ) );
		studio::label ( draw::rect { line.x + studio::px ( 6.0f ), line.y, line.w - studio::px ( 12.0f ), line.h }, one.items [ i ].get ( ) ? one.items [ i ].get ( ) : "", draw::type_role::BODY, studio::ink ( studio::tone::INK ) );

		if ( !studio::stage_pressed ( item_id, line ) )
			continue;

		script_panel_view_now.open_root = nullptr;
		script_panel_view_now.open_list = -1;
		studio::script_ui_event ( window, one.id, "pick", script::make_int ( i ) );

		return;
	}

	if ( studio::stage_now.mouse.pressed && !draw::inside ( list, studio::stage_now.mouse.x, studio::stage_now.mouse.y ) && !draw::inside ( area, studio::stage_now.mouse.x, studio::stage_now.mouse.y ) ) {
		script_panel_view_now.open_root = nullptr;
		script_panel_view_now.open_list = -1;
	}
}

void workbench::script_panel_view ( draw::rect area ) {
	script_panel_view_state& view = script_panel_view_now;
	base::list < studio::script_ui_window > windows;
	draw::rect body = studio::pane ( area, "Script panels", nullptr, draw::icon::SCRIPT );

	view.spots.clear ( );
	studio::script_ui_tidy ( );
	studio::script_ui_windows ( windows );

	if ( windows.empty ( ) ) {
		view.shown = nullptr;
		view.editing = 0;
		studio::pane_hint ( body, "No script windows", "Windows, dialogs and panels that JavaScript scripts open with ScriptUI show here" );

		return;
	}

	int32_t chosen = windows.count ( ) - 1;
	const char* names [ 16 ];
	int32_t count = base::least ( windows.count ( ), 16 );

	for ( int32_t i = 0; i < windows.count ( ); i++ )
		if ( windows [ i ].root.ref == view.shown )
			chosen = i;

	for ( int32_t i = 0; i < count; i++ )
		names [ i ] = windows [ i ].title.get ( );

	chosen = base::least ( chosen, count - 1 );

	float tall = studio::px ( studio::row_default );
	float gap = studio::px ( studio::gap );
	float pad = studio::px ( 12.0f );
	draw::rect bar = studio::cut_top ( body, tall + gap * 2.0f );
	float close_wide = studio::button_width ( "Close" );
	draw::rect close_area { bar.x + bar.w - gap - close_wide, bar.y + gap, close_wide, tall };

	chosen = studio::tabs ( studio::stage_id ( "script_panel_tabs" ), draw::rect { bar.x + gap, bar.y + gap, base::most ( 0.0f, bar.w - close_wide - gap * 3.0f ), tall }, names, count, chosen );
	studio::divider_across ( body.x, body.y, body.w );

	const studio::script_ui_window window = windows [ chosen ];

	view.shown = window.root.ref;

	if ( studio::button ( studio::stage_id ( "script_panel_close" ), close_area, "Close", studio::button_kind::QUIET ) ) {
		studio::script_ui_close ( window, script::make_undefined ( ) );

		return;
	}

	draw::rect foot = studio::cut_bottom ( body, tall );
	const studio::script_ui_run& run = studio::script_ui_now.runs [ window.run ];
	base::writer note;

	if ( window.waiting ) {
		note.add ( "Waiting for an answer from this dialog" );
	} else if ( run.file.get ( ) ) {
		const char* file = run.file.get ( );
		int32_t cut = 0;

		for ( int32_t i = 0; file [ i ]; i++ )
			if ( file [ i ] == '/' || file [ i ] == '\\' )
				cut = i + 1;

		note.add ( file + cut );
	}

	studio::divider_across ( foot.x, foot.y, foot.w );
	studio::label ( draw::rect { foot.x + pad, foot.y, foot.w - pad * 2.0f, foot.h }, note.size ( ) ? note.get ( ) : "", draw::type_role::SMALL, studio::ink ( window.waiting ? studio::tone::WARN : studio::tone::INK_FAINT ) );

	draw::rect content = draw::inset ( body, pad );

	studio::script_ui_fit ( window, content.w / base::most ( studio::scale_now, 0.25f ), content.h / base::most ( studio::scale_now, 0.25f ) );

	base::list < script_panel_record > records;

	if ( !script_panel_records ( window, records ) )
		return;

	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	uint64_t parent = studio::stage_id ( reinterpret_cast < int64_t > ( window.root.ref ), studio::stage_id ( "script_panel" ) );
	bool acted = false;
	const script_panel_record* listed = nullptr;
	float down = script_panel_offset ( window.root.ref, -1 );
	float across = script_panel_offset ( window.root.ref, -2 );
	float left = content.x - across;
	float top = content.y - down;

	target.clip = draw::overlap ( kept, content );

	if ( view.editing != 0 && studio::stage_now.focus != view.editing )
		view.editing = 0;

	for ( int32_t i = 1; i < records.count ( ) && !acted; i++ ) {
		draw::rect place = script_panel_place ( records [ i ], left, top );
		script_panel_spot& spot = view.spots.emplace ( );

		spot.root = window.root.ref;
		spot.control = records [ i ].id;
		spot.area = place;
		acted = script_panel_control ( window, records [ i ], place, parent );

		if ( view.open_root == window.root.ref && view.open_list == records [ i ].id )
			listed = &records [ i ];
	}

	if ( !acted && listed )
		script_panel_open_list ( window, *listed, script_panel_place ( *listed, left, top ) );

	target.clip = kept;

	if ( acted )
		return;

	studio::scroll_bar ( studio::stage_id ( "script_panel_down", parent ), content, studio::px ( records [ 0 ].h ), down, studio::scroll_way::DOWN );
	studio::scroll_bar ( studio::stage_id ( "script_panel_across", parent ), content, studio::px ( records [ 0 ].w ), across, studio::scroll_way::ACROSS );
	script_panel_offset ( window.root.ref, -1 ) = down;
	script_panel_offset ( window.root.ref, -2 ) = across;

	if ( acted || !studio::stage_over ( content ) || view.editing != 0 )
		return;

	if ( studio::stage_key ( host::key::ENTER ) )
		studio::script_ui_key ( window, "enter" );
	else if ( studio::stage_key ( host::key::ESCAPE ) )
		studio::script_ui_key ( window, "escape" );
}

bool workbench::script_panel_inspector ( draw::rect body ) {
	studio::script_ui_state& now = studio::script_ui_now;

	if ( !now.picked_root || now.picked_selected != comp::project_now.selected )
		return false;

	base::list < studio::script_ui_window > windows;
	const studio::script_ui_window* found = nullptr;

	studio::script_ui_windows ( windows );

	for ( const studio::script_ui_window& each : windows )
		if ( each.root.ref == now.picked_root )
			found = &each;

	base::list < script_panel_record > records;

	if ( !found || !script_panel_records ( *found, records ) )
		return false;

	const script_panel_record* chosen = nullptr;

	for ( const script_panel_record& each : records )
		if ( each.id == now.picked_control )
			chosen = &each;

	if ( !chosen )
		return false;

	float pad = studio::px ( 12.0f );
	float tall = studio::px ( studio::row_default );
	draw::rect head = studio::cut_top ( body, studio::px ( 36.0f ) );
	base::writer place;
	base::writer size;
	base::writer value;
	base::writer id;

	studio::label ( draw::rect { head.x + pad, head.y + studio::px ( 10.0f ), head.w - pad * 2.0f, studio::px ( 20.0f ) }, "SCRIPT CONTROL", draw::type_role::CAPTION, studio::ink ( studio::tone::INK_SOFT ) );
	place.number ( static_cast < int64_t > ( chosen->x ) ).add ( ", " ).number ( static_cast < int64_t > ( chosen->y ) );
	size.number ( static_cast < int64_t > ( chosen->w ) ).add ( " x " ).number ( static_cast < int64_t > ( chosen->h ) );
	id.add ( "#" ).number ( chosen->id );

	if ( chosen->type.is ( "dropdownlist" ) || chosen->type.is ( "listbox" ) ) {
		int32_t at = static_cast < int32_t > ( chosen->value );

		value.add ( at >= 0 && at < chosen->items.count ( ) && chosen->items [ at ].get ( ) ? chosen->items [ at ].get ( ) : "None" );
	} else if ( chosen->type.is ( "checkbox" ) || chosen->type.is ( "radiobutton" ) ) {
		value.add ( chosen->value != 0.0 ? "On" : "Off" );
	} else if ( chosen->type.is ( "slider" ) || chosen->type.is ( "progressbar" ) ) {
		value.fixed ( chosen->value, 2 );
	} else {
		value.add ( "None" );
	}

	const char* captions [ 8 ] = { "Window", "Kind", "Name", "Id", "Text", "Value", "Place", "Size" };
	const char* shown [ 8 ] = { found->title.get ( ), chosen->type.get ( ), chosen->name.empty ( ) ? "None" : chosen->name.get ( ), id.get ( ), chosen->text.empty ( ) ? "None" : chosen->text.get ( ), value.get ( ), place.get ( ), size.get ( ) };

	for ( int32_t i = 0; i < 8 && body.h >= tall; i++ ) {
		draw::rect row = studio::cut_top ( body, tall );

		studio::label ( draw::rect { row.x + pad, row.y, row.w * 0.4f - pad, row.h }, captions [ i ], draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
		studio::label ( draw::rect { row.x + row.w * 0.4f, row.y, row.w * 0.6f - pad, row.h }, shown [ i ] ? shown [ i ] : "", draw::type_role::BODY, studio::ink ( chosen->enabled ? studio::tone::INK : studio::tone::INK_FAINT ), studio::align::RIGHT );
	}

	return true;
}