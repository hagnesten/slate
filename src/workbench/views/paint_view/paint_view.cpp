#include "workbench/views/paint_view/paint_view.h"
#include "workbench/views/inspector/inspector.h"
#include "workbench/views/viewer/viewer.h"
#include "workbench/views/viewer_masks/viewer_masks.h"
#include "workbench/views/viewer_display/viewer_display.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "comp/handles/handles.h"
#include "studio/command/command.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/label/label.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "draw/icons/icons.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/json/json.h"
#include "base/math/math.h"

workbench::paint_state workbench::paint_now;

const char* const workbench::paint_tool_names [ paint_tool_count ] = { "brush", "clone", "eraser" };

const char* const workbench::paint_duration_names [ paint_duration_count ] = { "constant", "single_frame", "write_on" };

const char* workbench::paint_color ( ) {
	return paint_now.color.empty ( ) ? "#ffffff" : paint_now.color.get ( );
}

comp::layer* workbench::paint_target ( comp::composition& open ) {
	for ( comp::layer& each : open.layers )
		if ( each.id == comp::project_now.selected && comp::handle_able ( each ) )
			return &each;

	return nullptr;
}

void workbench::paint_commit ( comp::composition& open ) {
	if ( paint_now.points.count ( ) < 2 )
		return;

	base::json args;
	base::writer points;
	base::writer layer;
	base::writer offset;

	for ( int32_t i = 0; i + 1 < paint_now.points.count ( ); i += 2 ) {
		points.add ( i ? ";" : "" ).fixed ( paint_now.points [ i ], 1 ).letter ( ',' ).fixed ( paint_now.points [ i + 1 ], 1 );
	}

	layer.add ( "id:" ).number ( static_cast < int64_t > ( paint_now.layer ) );
	offset.fixed ( paint_now.clone_x, 1 ).letter ( ',' ).fixed ( paint_now.clone_y, 1 );
	args.kind = base::json_kind::OBJECT;
	base::json_put ( args, "layer", layer.get ( ) );
	base::json_put ( args, "tool", paint_tool_names [ base::clamp ( paint_now.tool, 0, paint_tool_count - 1 ) ] );
	base::json_put ( args, "points", points.get ( ) );
	base::json_put ( args, "size", static_cast < double > ( paint_now.size ) );
	base::json_put ( args, "hardness", static_cast < double > ( paint_now.hardness ) );
	base::json_put ( args, "opacity", static_cast < double > ( paint_now.opacity ) );
	base::json_put ( args, "color", paint_color ( ) );
	base::json_put ( args, "from", open.time );

	if ( paint_now.tool == 1 )
		base::json_put ( args, "clone_offset", offset.get ( ) );

	if ( paint_now.duration == 1 )
		base::json_put ( args, "to", base::least ( open.time + 1.0 / base::most ( open.rate, 1.0 ), open.duration ) );

	if ( paint_now.duration == 2 )
		base::json_put ( args, "write_on", static_cast < double > ( paint_now.write_on ) );

	studio::command_run ( "paint_stroke", args );
}

void workbench::paint_brush ( draw::rect canvas, comp::composition& open ) {
	comp::layer* target = paint_target ( open );
	uint64_t id = studio::stage_id ( "paint_brush" );

	if ( !target || canvas.w <= 0.0f || canvas.h <= 0.0f ) {
		paint_now.painting = false;

		return;
	}

	studio::stage_mark ( id, canvas );

	float comp_x = ( studio::stage_now.mouse.x - canvas.x ) / canvas.w * static_cast < float > ( open.width );
	float comp_y = ( studio::stage_now.mouse.y - canvas.y ) / canvas.h * static_cast < float > ( open.height );
	bool held = studio::stage_drag ( id, canvas );

	if ( held && !paint_now.painting ) {
		paint_now.painting = true;
		paint_now.layer = target->id;
		paint_now.points.clear ( );
		paint_now.spots.clear ( );
	}

	if ( held ) {
		float x = 0.0f;
		float y = 0.0f;
		int32_t count = paint_now.spots.count ( );
		bool moved = count < 2 || base::absolute ( paint_now.spots [ count - 2 ] - comp_x ) + base::absolute ( paint_now.spots [ count - 1 ] - comp_y ) >= 1.0f;

		viewer_to_layer ( comp::layer_place ( open, *target, open.time ), comp_x, comp_y, x, y );

		if ( moved ) {
			paint_now.points.push ( x );
			paint_now.points.push ( y );
			paint_now.spots.push ( comp_x );
			paint_now.spots.push ( comp_y );
		}

		return;
	}

	if ( paint_now.painting ) {
		paint_now.painting = false;

		if ( paint_now.points.count ( ) == 2 ) {
			paint_now.points.push ( paint_now.points [ 0 ] + 0.1f );
			paint_now.points.push ( paint_now.points [ 1 ] );
		}

		paint_commit ( open );
		paint_now.points.clear ( );
		paint_now.spots.clear ( );
	}
}

void workbench::paint_preview ( ) {
	if ( !paint_now.painting || paint_now.spots.count ( ) < 2 )
		return;

	draw::surface& target = *studio::stage_now.target;
	draw::color tint = studio::ink ( studio::tone::ACCENT );

	for ( int32_t i = 2; i + 1 < paint_now.spots.count ( ); i += 2 )
		draw::line ( target, viewer_screen_x ( paint_now.spots [ i - 2 ] ), viewer_screen_y ( paint_now.spots [ i - 1 ] ), viewer_screen_x ( paint_now.spots [ i ] ), viewer_screen_y ( paint_now.spots [ i + 1 ] ), 2.0f, tint );
}

void workbench::paint_stepper ( draw::rect& area, const char* name, float& value, float least, float most, float step, const char* unit, uint64_t id ) {
	float tall = studio::px ( 28.0f );
	float pad = studio::px ( 12.0f );

	if ( area.h < tall )
		return;

	draw::rect row = studio::cut_top ( area, tall );
	float button_wide = studio::px ( 28.0f );
	draw::rect plus { row.x + row.w - pad - button_wide, row.y + studio::px ( 2.0f ), button_wide, tall - studio::px ( 4.0f ) };
	draw::rect minus { plus.x - button_wide - studio::px ( 64.0f ), plus.y, button_wide, plus.h };
	base::writer shown;

	shown.fixed ( value, value == base::floor ( value ) ? 0 : 1 ).add ( unit );
	studio::label ( draw::rect { row.x + pad, row.y, minus.x - row.x - pad, row.h }, name, draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );
	studio::label ( draw::rect { minus.x + button_wide, row.y, studio::px ( 64.0f ), row.h }, shown.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ), studio::align::CENTER );
	studio::stage_mark ( studio::stage_id ( "minus", id ), minus );
	studio::stage_mark ( studio::stage_id ( "plus", id ), plus );

	if ( studio::button ( studio::stage_id ( "minus", id ), minus, "-", studio::button_kind::PLAIN ) )
		value = base::clamp ( value - step, least, most );

	if ( studio::button ( studio::stage_id ( "plus", id ), plus, "+", studio::button_kind::PLAIN ) )
		value = base::clamp ( value + step, least, most );
}

void workbench::paint_choices ( draw::rect& area, const char* const* labels, int32_t count, int32_t& chosen, uint64_t id ) {
	float tall = studio::px ( 28.0f );
	float pad = studio::px ( 12.0f );
	float gap = studio::px ( 4.0f );

	if ( area.h < tall )
		return;

	draw::rect row = studio::cut_top ( area, tall );
	float wide = base::floor ( ( row.w - pad * 2.0f - gap * static_cast < float > ( count - 1 ) ) / static_cast < float > ( count ) );

	for ( int32_t i = 0; i < count; i++ ) {
		draw::rect box { row.x + pad + ( wide + gap ) * static_cast < float > ( i ), row.y + studio::px ( 2.0f ), wide, row.h - studio::px ( 4.0f ) };
		uint64_t button_id = studio::stage_id ( static_cast < int64_t > ( i ), id );

		studio::stage_mark ( button_id, box );

		if ( studio::button ( button_id, box, labels [ i ], chosen == i ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) )
			chosen = i;
	}
}

void workbench::paint_view ( draw::rect area ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	comp::layer* target = open ? paint_target ( *open ) : nullptr;
	draw::rect body = studio::pane ( area, "Paint", target ? target->name.get ( ) : nullptr, draw::icon::INSPECTOR );
	float tall = studio::px ( 28.0f );
	float pad = studio::px ( 12.0f );
	uint64_t id = studio::stage_id ( "paint" );

	if ( !open ) {
		studio::pane_hint ( body, "Paint", "Opens with a composition" );

		return;
	}

	const char* tool_labels [ paint_tool_count ] = { "Brush", "Clone", "Eraser" };
	const char* time_labels [ paint_duration_count ] = { "Constant", "One frame", "Write on" };
	bool painting = viewer_now.tool == static_cast < int32_t > ( viewer_tool::PAINT );
	draw::rect top = studio::cut_top ( body, tall + studio::px ( 8.0f ) );
	const char* toggle = painting ? "Stop painting" : "Paint in the viewer";
	float toggle_wide = studio::button_width ( toggle );
	draw::rect toggle_box { top.x + pad, top.y + studio::px ( 6.0f ), toggle_wide, tall - studio::px ( 4.0f ) };

	studio::stage_mark ( studio::stage_id ( "toggle", id ), toggle_box );

	if ( studio::button ( studio::stage_id ( "toggle", id ), toggle_box, toggle, painting ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) )
		viewer_now.tool = static_cast < int32_t > ( painting ? viewer_tool::SELECT : viewer_tool::PAINT );

	if ( !target )
		studio::label ( draw::rect { toggle_box.x + toggle_wide + pad, top.y, body.w - toggle_wide - pad * 3.0f, top.h }, "Select a layer to paint on", draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT ) );

	inspector_caption ( studio::cut_top ( body, tall ), "Tool" );
	paint_choices ( body, tool_labels, paint_tool_count, paint_now.tool, studio::stage_id ( "tool", id ) );

	const char* swatches [ 6 ] = { "#ffffff", "#101010", "#e5484d", "#e6c34a", "#2f9d8f", "#3e7bd6" };
	const uint32_t swatch_values [ 6 ] = { 0xFFFFFF, 0x101010, 0xE5484D, 0xE6C34A, 0x2F9D8F, 0x3E7BD6 };

	if ( body.h >= tall ) {
		draw::rect row = studio::cut_top ( body, tall );
		float chip = studio::px ( 22.0f );

		studio::label ( draw::rect { row.x + pad, row.y, studio::px ( 80.0f ), row.h }, "Color", draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ) );

		for ( int32_t i = 0; i < 6; i++ ) {
			draw::rect box { row.x + pad + studio::px ( 80.0f ) + ( chip + studio::px ( 6.0f ) ) * static_cast < float > ( i ), row.y + ( row.h - chip ) * 0.5f, chip, chip };
			uint64_t chip_id = studio::stage_id ( static_cast < int64_t > ( i ), studio::stage_id ( "swatch", id ) );
			bool chosen = base::equal_loose ( paint_color ( ), swatches [ i ] );

			draw::fill_round ( *studio::stage_now.target, box, studio::px ( 4.0f ), draw::from_hex ( swatch_values [ i ] ) );
			draw::outline_round ( *studio::stage_now.target, box, studio::px ( 4.0f ), chosen ? 2.0f : 1.0f, studio::ink ( chosen ? studio::tone::ACCENT : studio::tone::LINE ) );
			studio::stage_mark ( chip_id, box );

			if ( studio::stage_pressed ( chip_id, box ) )
				paint_now.color = base::text ( swatches [ i ] );
		}

		studio::label ( draw::rect { row.x, row.y, row.w - pad, row.h }, paint_color ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ), studio::align::RIGHT );
	}

	paint_stepper ( body, "Size", paint_now.size, 1.0f, 500.0f, 5.0f, " px", studio::stage_id ( "size", id ) );
	paint_stepper ( body, "Hardness", paint_now.hardness, 0.0f, 100.0f, 10.0f, "%", studio::stage_id ( "hardness", id ) );
	paint_stepper ( body, "Opacity", paint_now.opacity, 0.0f, 100.0f, 10.0f, "%", studio::stage_id ( "opacity", id ) );
	inspector_caption ( studio::cut_top ( body, tall ), "Duration" );
	paint_choices ( body, time_labels, paint_duration_count, paint_now.duration, studio::stage_id ( "duration", id ) );

	if ( paint_now.duration == 2 )
		paint_stepper ( body, "Write on over", paint_now.write_on, 0.1f, 60.0f, 0.5f, " s", studio::stage_id ( "write_on", id ) );

	if ( paint_now.tool == 1 ) {
		inspector_caption ( studio::cut_top ( body, tall ), "Clone from" );
		paint_stepper ( body, "Offset across", paint_now.clone_x, -4000.0f, 4000.0f, 10.0f, " px", studio::stage_id ( "clone_x", id ) );
		paint_stepper ( body, "Offset down", paint_now.clone_y, -4000.0f, 4000.0f, 10.0f, " px", studio::stage_id ( "clone_y", id ) );
	}

	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );

	if ( !target )
		return;

	draw::rect head = studio::cut_top ( body, tall );
	float clear_wide = studio::button_width ( "Clear" );
	draw::rect clear { head.x + head.w - pad - clear_wide, head.y + studio::px ( 2.0f ), clear_wide, tall - studio::px ( 4.0f ) };

	inspector_caption ( head, "Strokes" );

	if ( !target->strokes.empty ( ) ) {
		studio::stage_mark ( studio::stage_id ( "clear", id ), clear );

		if ( studio::button ( studio::stage_id ( "clear", id ), clear, "Clear", studio::button_kind::QUIET ) ) {
			base::json args;
			base::writer layer;

			layer.add ( "id:" ).number ( static_cast < int64_t > ( target->id ) );
			args.kind = base::json_kind::OBJECT;
			base::json_put ( args, "layer", layer.get ( ) );
			studio::command_run ( "paint_clear", args );

			return;
		}
	}

	if ( target->strokes.empty ( ) && body.h >= tall ) {
		studio::label ( draw::rect { body.x + pad, studio::cut_top ( body, tall ).y, body.w - pad * 2.0f, tall }, "No strokes on this layer", draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT ) );

		return;
	}

	for ( int32_t i = 0; i < target->strokes.count ( ) && body.h >= tall; i++ ) {
		const comp::stroke& each = target->strokes [ i ];
		draw::rect row = studio::cut_top ( body, tall );
		float remove_wide = studio::button_width ( "Remove" );
		draw::rect remove { row.x + row.w - pad - remove_wide, row.y + studio::px ( 2.0f ), remove_wide, tall - studio::px ( 4.0f ) };
		uint64_t row_id = studio::stage_id ( static_cast < int64_t > ( i ), studio::stage_id ( "stroke", id ) );
		base::writer said;

		said.number ( i + 1 ).add ( "  " ).add ( comp::stroke_tool_names [ static_cast < int32_t > ( each.tool ) ] ).add ( ", " ).number ( each.points.count ( ) / 2 ).add ( " points, " ).fixed ( each.size, 0 ).add ( " px" );

		if ( each.write_on > 0.0 )
			said.add ( ", writes on" );

		studio::label ( draw::rect { row.x + pad, row.y, remove.x - row.x - pad * 2.0f, row.h }, said.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
		studio::stage_mark ( studio::stage_id ( "remove", row_id ), remove );

		if ( studio::button ( studio::stage_id ( "remove", row_id ), remove, "Remove", studio::button_kind::QUIET ) ) {
			base::json args;
			base::writer layer;

			layer.add ( "id:" ).number ( static_cast < int64_t > ( target->id ) );
			args.kind = base::json_kind::OBJECT;
			base::json_put ( args, "layer", layer.get ( ) );
			base::json_put ( args, "stroke", static_cast < double > ( i + 1 ) );
			studio::command_run ( "paint_remove", args );

			return;
		}
	}
}