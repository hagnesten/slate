#include "workbench/views/viewer/viewer.h"
#include "workbench/timecode/timecode.h"
#include "workbench/playback/playback.h"
#include "workbench/preview/preview.h"
#include "studio/command/command.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/button/button.h"
#include "studio/widgets/tool/tool.h"
#include "studio/stage/stage.h"
#include "studio/tips/tips.h"
#include "studio/motion/motion.h"
#include "workbench/views/inspector/inspector.h"
#include "workbench/views/viewer_display/viewer_display.h"
#include "workbench/views/viewer_overlay/viewer_overlay.h"
#include "workbench/views/viewer_options/viewer_options.h"
#include "workbench/views/viewer_panes/viewer_panes.h"
#include "workbench/views/viewer_handles/viewer_handles.h"
#include "workbench/views/viewer_masks/viewer_masks.h"
#include "workbench/views/viewer_plugin_tool/viewer_plugin_tool.h"
#include "workbench/views/info_view/info_view.h"
#include "workbench/views/tracker/tracker.h"
#include "workbench/views/paint_view/paint_view.h"
#include "workbench/views/viewer_tools/viewer_tools.h"
#include "workbench/views/viewer_paths/viewer_paths.h"
#include "workbench/views/viewer_snap/viewer_snap.h"
#include "comp/footage/footage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/math/math.h"

workbench::viewer_state workbench::viewer_now;

const float workbench::viewer_zoom_levels [ viewer_zoom_count ] = { 1.5f, 3.1f, 6.25f, 12.5f, 25.0f, 33.3f, 50.0f, 66.7f, 100.0f, 200.0f, 400.0f, 800.0f, 1600.0f, 3200.0f };

const char* const workbench::viewer_channel_names [ static_cast < int32_t > ( viewer_channel::COUNT ) ] = { "rgb", "red", "green", "blue", "alpha", "straight" };

draw::rect workbench::viewer_fit ( draw::rect area, float width, float height, float margin ) {
	float room_w = area.w - margin * 2.0f;
	float room_h = area.h - margin * 2.0f;

	if ( room_w <= 0.0f || room_h <= 0.0f || width <= 0.0f || height <= 0.0f )
		return draw::rect { area.x, area.y, 0.0f, 0.0f };

	float scale = base::least ( room_w / width, room_h / height );

	return studio::center_in ( area, base::floor ( width * scale ), base::floor ( height * scale ) );
}

void workbench::viewer_transport ( draw::rect bar ) {
	draw::surface& target = *studio::stage_now.target;
	base::writer time;
	float cell = studio::px ( 28.0f );
	draw::rect keys = studio::center_in ( bar, cell * 5.0f, cell );
	draw::rect words { bar.x + studio::px ( 12.0f ), bar.y, bar.w - studio::px ( 24.0f ), bar.h };
	draw::color mark = studio::ink ( studio::tone::INK_SOFT );
	uint64_t id = studio::stage_id ( "viewer_transport" );

	const comp::composition* open = comp::project_comp ( comp::project_now.active );
	int32_t rate = open ? static_cast < int32_t > ( open->rate + 0.5 ) : 24;

	timecode_write ( time, open ? static_cast < int64_t > ( open->time * open->rate + 0.5 ) : 0, rate );
	studio::label ( words, time.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK ) );
	float right = bar.x + bar.w - studio::px ( 8.0f );
	float floor_x = keys.x + keys.w + studio::px ( 12.0f );
	const char* const sizes [ 2 ] = { "Full", "Fit" };
	bool sized [ 2 ] = { preview_now.resolution == 1, viewer_now.zoom <= 0.0f };
	float needed = studio::button_width ( "Proxy", draw::icon::NONE ) + studio::button_width ( "Region", draw::icon::NONE ) + studio::button_width ( "Draft", draw::icon::NONE ) + studio::button_width ( "Full", draw::icon::NONE ) + studio::button_width ( "Fit", draw::icon::NONE ) + studio::px ( 24.0f );
	bool roomy = right - floor_x >= needed;

	for ( int32_t i = 0; i < 2 && open && roomy; i++ ) {
		float wide = studio::button_width ( sizes [ i ], draw::icon::NONE );
		draw::rect size { right - wide, bar.y + ( bar.h - cell ) * 0.5f, wide, cell };

		if ( size.x < floor_x )
			break;

		right = size.x - studio::px ( 4.0f );

		if ( !studio::button ( studio::stage_id ( sizes [ i ], id ), size, sizes [ i ], sized [ i ] ? studio::button_kind::CHOSEN : studio::button_kind::PLAIN ) )
			continue;

		if ( i == 0 )
			viewer_option_call ( "viewer_set", "resolution", sized [ 0 ] ? "auto" : "full" );
		else
			viewer_option_call ( "viewer_set", "zoom", "fit" );
	}

	right -= roomy ? studio::px ( 8.0f ) : 0.0f;
	const char* const names [ 4 ] = { "Proxy", "Region", "Draft", "Angles" };
	const char* const actions_named [ 3 ] = { "preview_proxies", "viewer_region", "preview_drafts" };
	bool lit [ 4 ] = { preview_now.proxies, preview_now.region, preview_now.drafts, viewer_now.angles };

	for ( int32_t i = 0; i < 4 && open; i++ ) {
		float wide = studio::button_width ( names [ i ], draw::icon::NONE );
		draw::rect toggle { right - wide, bar.y + ( bar.h - cell ) * 0.5f, wide, cell };

		if ( i == 3 && open->angles.count ( ) < 2 )
			continue;

		if ( toggle.x < floor_x )
			break;

		right = toggle.x - studio::px ( 4.0f );

		if ( !studio::button ( studio::stage_id ( names [ i ], id ), toggle, names [ i ], lit [ i ] ? studio::button_kind::CHOSEN : studio::button_kind::PLAIN ) )
			continue;

		if ( i == 3 ) {
			viewer_now.angles = !viewer_now.angles;

			continue;
		}

		base::json args;
		base::json result;
		base::writer error;

		base::json_put ( args, "on", !lit [ i ] );
		actions::registry_call ( actions_named [ i ], args, result, error );
	}

	for ( int32_t i = 0; i < 5; i++ ) {
		draw::rect key { keys.x + cell * static_cast < float > ( i ), keys.y, cell, cell };
		float cx = key.x + key.w * 0.5f;
		float cy = key.y + key.h * 0.5f;
		float half = studio::px ( 5.0f );

		const char* const commands [ 5 ] = { "play_start", "play_back", "play_toggle", "comp_step", "play_end" };
		const char* const hints [ 5 ] = { "Go to the start", "Step back", playback_now.playing ? "Pause" : "Play", "Step forward", "Go to the end" };

		studio::tip ( studio::stage_id ( i, id ), key, hints [ i ] );

		if ( studio::button ( studio::stage_id ( i, id ), key, "", studio::button_kind::QUIET ) ) {
			base::json none;

			none.kind = base::json_kind::OBJECT;
			studio::command_run ( commands [ i ], none );
		}

		if ( i == 0 || i == 4 ) {
			float side = i == 0 ? -1.0f : 1.0f;

			draw::fill ( target, draw::rect { base::round ( cx + side * half - ( side > 0.0f ? 2.0f : 0.0f ) ), cy - half, 2.0f, half * 2.0f }, mark );
			draw::triangle ( target, cx + side * ( half - 3.0f ), cy, cx - side * half, cy - half, cx - side * half, cy + half, mark );
		}

		if ( i == 1 || i == 3 ) {
			float side = i == 1 ? -1.0f : 1.0f;

			draw::fill ( target, draw::rect { base::round ( cx - side * half - ( side < 0.0f ? 2.0f : 0.0f ) ), cy - half, 2.0f, half * 2.0f }, mark );
			draw::triangle ( target, cx + side * half, cy, cx - side * ( half - 3.0f ), cy - half, cx - side * ( half - 3.0f ), cy + half, mark );
		}

		if ( i == 2 && playback_now.playing ) {
			draw::fill ( target, draw::rect { base::round ( cx - half ), cy - half, studio::px ( 3.0f ), half * 2.0f }, studio::ink ( studio::tone::INK ) );
			draw::fill ( target, draw::rect { base::round ( cx + half - studio::px ( 3.0f ) ), cy - half, studio::px ( 3.0f ), half * 2.0f }, studio::ink ( studio::tone::INK ) );
		} else if ( i == 2 ) {
			draw::triangle ( target, cx + half + 1.0f, cy, cx - half + 1.0f, cy - half - 1.0f, cx - half + 1.0f, cy + half + 1.0f, studio::ink ( studio::tone::INK ) );
		}
	}
}

uint64_t workbench::viewer_live_angle ( const comp::composition& open ) {
	double tiny = 0.5 / open.rate;

	for ( const comp::layer& each : open.layers )
		if ( each.kind == comp::layer_kind::FOOTAGE && each.shown && each.in_point <= open.time + tiny && open.time < each.out_point - tiny )
			return each.source;

	return 0;
}

void workbench::viewer_cut ( comp::composition& open, int32_t index ) {
	const comp::footage* source = index >= 0 && index < open.angles.count ( ) ? comp::project_footage ( open.angles [ index ].source ) : nullptr;
	base::json args;
	base::json result;
	base::writer error;

	if ( !source || source->id == viewer_live_angle ( open ) )
		return;

	base::json_put ( args, "footage", source->name.get ( ) );
	base::json_put ( args, "time", open.time );
	actions::registry_call ( "multicam_switch", args, result, error );
}

draw::rect workbench::viewer_angles ( draw::rect body, comp::composition& open ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect grid = studio::cut_left ( body, base::floor ( body.w * 0.5f ) );
	int32_t count = open.angles.count ( );
	int32_t columns = count <= 4 ? 2 : count <= 9 ? 3 : 4;
	int32_t rows = ( count + columns - 1 ) / columns;
	float gap = studio::px ( 8.0f );
	float tile_w = base::floor ( ( grid.w - gap * static_cast < float > ( columns + 1 ) ) / static_cast < float > ( columns ) );
	float tile_h = base::floor ( tile_w * static_cast < float > ( open.height ) / static_cast < float > ( base::most ( open.width, 1 ) ) );
	float room = grid.h - gap * static_cast < float > ( rows + 1 );
	uint64_t live = viewer_live_angle ( open );
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( open.id ), studio::stage_id ( "angles" ) );

	if ( tile_h * static_cast < float > ( rows ) > room && rows > 0 ) {
		tile_h = base::floor ( room / static_cast < float > ( rows ) );
		tile_w = base::floor ( tile_h * static_cast < float > ( open.width ) / static_cast < float > ( base::most ( open.height, 1 ) ) );
	}

	float top = grid.y + base::floor ( ( grid.h - tile_h * static_cast < float > ( rows ) - gap * static_cast < float > ( rows - 1 ) ) * 0.5f );

	for ( int32_t i = 0; i < count; i++ ) {
		const comp::footage* source = comp::project_footage ( open.angles [ i ].source );
		draw::rect tile { grid.x + gap + ( tile_w + gap ) * static_cast < float > ( i % columns ), top + ( tile_h + gap ) * static_cast < float > ( i / columns ), tile_w, tile_h };
		uint64_t tile_id = studio::stage_id ( i, id );
		base::writer label;

		draw::fill ( target, tile, draw::from_hex ( 0x000000 ) );
		studio::stage_mark ( tile_id, tile );

		if ( source && !source->missing )
			draw::canvas_show ( comp::footage_frame ( *source, open.time - open.angles [ i ].offset ), target, tile );

		label.number ( i + 1 ).add ( "  " ).add ( source ? source->name.get ( ) : "Missing" );
		draw::fill ( target, draw::rect { tile.x, tile.y + tile.h - studio::px ( 20.0f ), tile.w, studio::px ( 20.0f ) }, draw::color { 0.0f, 0.0f, 0.0f, 0.55f } );
		studio::label ( draw::rect { tile.x + studio::px ( 8.0f ), tile.y + tile.h - studio::px ( 20.0f ), tile.w - studio::px ( 16.0f ), studio::px ( 20.0f ) }, label.get ( ), draw::type_role::SMALL, draw::from_hex ( 0xF2F2F2 ) );
		draw::outline_round ( target, draw::inset ( tile, -1.0f ), 0.0f, source && source->id == live ? 2.0f : 1.0f, source && source->id == live ? studio::ink ( studio::tone::ACCENT ) : studio::ink ( studio::tone::LINE ) );

		if ( studio::stage_pressed ( tile_id, tile ) )
			viewer_cut ( open, i );
	}

	for ( int32_t k = 1; k <= count && k <= 9; k++ )
		if ( studio::stage_key ( static_cast < host::key > ( '0' + k ) ) )
			viewer_cut ( open, k - 1 );

	return body;
}

int32_t workbench::viewer_fault_count ( const comp::composition& open, const anim::expression_fault*& first, const comp::layer*& owner ) {
	int32_t count = 0;

	first = nullptr;
	owner = nullptr;

	for ( const anim::expression_fault& each : anim::faults_now.faults ) {
		for ( const comp::layer& layer : open.layers ) {
			if ( layer.id != each.layer )
				continue;

			if ( !first ) {
				first = &each;
				owner = &layer;
			}

			count++;
		}
	}

	return count;
}

const anim::expression_fault* workbench::viewer_fault_at ( const comp::composition& open, int32_t index, const comp::layer*& owner ) {
	int32_t seen = 0;

	owner = nullptr;

	for ( const anim::expression_fault& each : anim::faults_now.faults ) {
		for ( const comp::layer& layer : open.layers ) {
			if ( layer.id != each.layer )
				continue;

			if ( seen++ == index ) {
				owner = &layer;

				return &each;
			}
		}
	}

	return nullptr;
}

bool workbench::viewer_fault_reveal ( comp::composition& open, int32_t index ) {
	const comp::layer* owner = nullptr;
	const anim::expression_fault* fault = viewer_fault_at ( open, index, owner );

	if ( !fault || !owner )
		return false;

	viewer_now.fault_index = index;
	comp::project_now.active = open.id;
	comp::project_now.selected = owner->id;

	const comp::property* which = comp::layer_property ( *owner, fault->property.get ( ) );

	if ( !which )
		return true;

	inspector_now.editing = inspector_property_id ( *owner, fault->property.get ( ) );
	studio::field_set ( inspector_now.draft, which->expression.get ( ) );
	inspector_now.note = fault->message;
	studio::stage_now.focus = studio::stage_id ( "expression", inspector_now.editing );

	return true;
}

void workbench::viewer_faults ( draw::rect strip, const comp::composition& open ) {
	draw::surface& target = *studio::stage_now.target;
	const anim::expression_fault* first = nullptr;
	const comp::layer* owner = nullptr;
	int32_t count = viewer_fault_count ( open, first, owner );
	base::writer line;
	base::writer place;
	uint64_t id = studio::stage_id ( "viewer_faults" );

	if ( count == 0 || !first || !owner )
		return;

	int32_t index = base::clamp ( viewer_now.fault_index, 0, count - 1 );
	const anim::expression_fault* shown = viewer_fault_at ( open, index, owner );

	if ( !shown || !owner )
		return;

	draw::fill ( target, strip, studio::ink ( studio::tone::RAISED ) );
	studio::divider_across ( strip.x, strip.y, strip.w );
	line.add ( "Expression error  " ).add ( owner->name.get ( ) ).add ( "  " ).add ( shown->property.get ( ) ).add ( "  " ).add ( shown->message.get ( ) );

	draw::rect inner { strip.x + studio::px ( 8.0f ), strip.y + studio::px ( 2.0f ), strip.w - studio::px ( 16.0f ), strip.h - studio::px ( 4.0f ) };
	draw::rect reveal = studio::cut_right ( inner, studio::button_width ( "Show" ) );

	if ( studio::button ( studio::stage_id ( "show", id ), reveal, "Show", studio::button_kind::QUIET ) )
		viewer_fault_reveal ( const_cast < comp::composition& > ( open ), index );

	if ( count > 1 ) {
		studio::cut_right ( inner, studio::px ( 4.0f ) );

		draw::rect ahead = studio::cut_right ( inner, studio::px ( 24.0f ) );
		draw::rect back = studio::cut_right ( inner, studio::px ( 24.0f ) );

		place.number ( index + 1 ).add ( " of " ).number ( count );

		draw::rect counted = studio::cut_right ( inner, studio::label_width ( place.get ( ), draw::type_role::BODY ) + studio::px ( 12.0f ) );

		studio::label ( counted, place.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK_SOFT ), studio::align::RIGHT );

		if ( studio::tool ( studio::stage_id ( "back", id ), back, draw::icon::KEY_PREV, studio::ink ( studio::tone::INK_SOFT ) ) )
			viewer_now.fault_index = ( index + count - 1 ) % count;

		if ( studio::tool ( studio::stage_id ( "ahead", id ), ahead, draw::icon::KEY_NEXT, studio::ink ( studio::tone::INK_SOFT ) ) )
			viewer_now.fault_index = ( index + 1 ) % count;
	}

	studio::cut_left ( inner, studio::px ( 4.0f ) );
	studio::cut_right ( inner, studio::px ( 8.0f ) );
	studio::label ( inner, line.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::WARN ) );
	studio::stage_mark ( id, strip );
}

void workbench::viewer_view ( draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	base::writer note;

	if ( open )
		note.number ( open->width ).add ( " x " ).number ( open->height ).add ( "   " ).fixed ( open->rate, open->rate == static_cast < double > ( static_cast < int64_t > ( open->rate ) ) ? 0 : 2 ).add ( " fps" );

	draw::rect body = studio::pane ( area, open ? open->name.get ( ) : "Viewer", open ? note.get ( ) : nullptr, draw::icon::VIEWER );
	draw::rect bar = studio::cut_bottom ( body, studio::px ( 36.0f ) );
	const anim::expression_fault* first = nullptr;
	const comp::layer* owner = nullptr;
	draw::rect warning { };

	if ( open && viewer_fault_count ( *open, first, owner ) > 0 )
		warning = studio::cut_bottom ( body, studio::px ( 28.0f ) );

	draw::fill ( target, body, studio::ink ( studio::tone::SUNKEN ) );

	if ( open && warning.h > 0.0f )
		viewer_faults ( warning, *open );

	if ( open ) {
		draw::rect strip = studio::cut_top ( body, studio::px ( viewer_options_height ) * static_cast < float > ( viewer_options_rows ( body.w ) ) );

		viewer_options ( strip, *open );
		studio::divider_across ( strip.x, strip.y + strip.h - 1.0f, strip.w );

		draw::rect tools_row = studio::cut_top ( body, studio::px ( viewer_tools_height ) * static_cast < float > ( viewer_tools_rows ( body.w ) ) );

		viewer_tools_bar ( tools_row );
		studio::divider_across ( tools_row.x, tools_row.y + tools_row.h - 1.0f, tools_row.w );
	}

	draw::rect stage = open && viewer_now.angles && open->angles.count ( ) >= 2 ? viewer_angles ( body, *open ) : body;

	if ( open ) {
		stage = viewer_panes ( stage, *open );
		comp::look_now.view = viewer_now.views [ viewer_now.pane ];
	}

	bool orbiting = open && comp::look_now.view >= comp::look_kind::CUSTOM_1 && viewer_now.zoom <= 0.0f;
	draw::rect across { };
	draw::rect down { };

	if ( open && viewer_now.rulers ) {
		across = studio::cut_top ( stage, studio::px ( viewer_ruler_size ) );
		down = studio::cut_left ( stage, studio::px ( viewer_ruler_size ) );
		across.x = down.x + down.w;
		across.w = stage.w;
	}

	float margin = studio::px ( 16.0f );
	draw::rect canvas = open ? viewer_place ( stage, *open, margin ) : viewer_fit ( stage, 1920.0f, 1080.0f, margin );
	draw::rect kept_clip = target.clip;

	if ( open ) {
		info_point ( canvas, *open );
		studio::stage_mark ( studio::stage_id ( "viewer_canvas" ), canvas );
	}

	bool picking = open && canvas.w > 0.0f && tracker_pick ( canvas, *open );

	int32_t tool = viewer_now.tool;
	bool handled = tool == static_cast < int32_t > ( viewer_tool::SELECT ) || tool == static_cast < int32_t > ( viewer_tool::ROTATE ) || tool == static_cast < int32_t > ( viewer_tool::ANCHOR );
	bool own = tool == static_cast < int32_t > ( viewer_tool::HAND ) || tool == static_cast < int32_t > ( viewer_tool::ZOOM ) || tool == static_cast < int32_t > ( viewer_tool::SHAPE ) || tool == static_cast < int32_t > ( viewer_tool::TYPE ) || tool == static_cast < int32_t > ( viewer_tool::PUPPET );

	if ( !picking && open && canvas.w > 0.0f && tool == static_cast < int32_t > ( viewer_tool::PAINT ) )
		paint_brush ( canvas, *open );
	else if ( !picking && open && canvas.w > 0.0f && own )
		viewer_tools_use ( stage, canvas, *open, margin );
	else if ( !picking && open && canvas.w > 0.0f && tool >= viewer_tool_plugin_first )
		viewer_plugin_tool ( canvas, *open );
	else if ( !picking && open && canvas.w > 0.0f && !viewer_masks ( stage, *open ) && handled && !viewer_paths ( stage, *open ) )
		viewer_handles ( stage, *open );

	if ( open && tool == static_cast < int32_t > ( viewer_tool::HAND ) )
		canvas = viewer_place ( stage, *open, margin );

	if ( orbiting )
		viewer_orbit ( stage );

	if ( open && !orbiting && studio::stage_over ( stage ) && studio::stage_now.mouse.wheel != 0.0f && !studio::stage_now.mouse.wheel_shift ) {
		viewer_zoom_at ( stage, *open, viewer_zoom_next ( base::most ( viewer_now.scale, 0.001f ), studio::stage_now.mouse.wheel > 0.0f ? 1 : -1 ), studio::stage_now.mouse.x, studio::stage_now.mouse.y, margin );
		canvas = viewer_place ( stage, *open, margin );
	}

	uint64_t pan = studio::stage_id ( "viewer_pan" );

	if ( open && viewer_now.zoom > 0.0f && viewer_now.dragging_guide < 0 && studio::stage_drag ( pan, stage ) ) {
		if ( !studio::stage_now.mouse.pressed ) {
			viewer_now.center_x -= ( studio::stage_now.mouse.x - viewer_now.pan_from_x ) / base::most ( viewer_now.scale, 0.0001f );
			viewer_now.center_y -= ( studio::stage_now.mouse.y - viewer_now.pan_from_y ) / base::most ( viewer_now.scale, 0.0001f );
			canvas = viewer_place ( stage, *open, margin );
		}

		viewer_now.pan_from_x = studio::stage_now.mouse.x;
		viewer_now.pan_from_y = studio::stage_now.mouse.y;
	}

	target.clip = draw::overlap ( kept_clip, stage );

	if ( canvas.w > 0.0f ) {
		draw::fill ( target, canvas, draw::from_hex ( 0x000000 ) );
		draw::outline_round ( target, draw::inset ( canvas, -1.0f ), 0.0f, 1.0f, studio::ink ( studio::tone::LINE ) );

		if ( open ) {
			int32_t view_w = static_cast < int32_t > ( base::least ( canvas.w, static_cast < float > ( open->width ) ) );
			int32_t view_h = static_cast < int32_t > ( base::least ( canvas.h, static_cast < float > ( open->height ) ) );
			int64_t index = preview_index ( *open, open->time );
			bool plain = viewer_plain ( );
			preview_frame* cached = plain ? preview_find ( *open, index, view_w, view_h ) : nullptr;
			bool scrubbing = studio::stage_now.held == studio::stage_id ( "timeline_scrub" );

			preview_now.view_w = view_w;
			preview_now.view_h = view_h;
			preview_motion ( scrubbing || playback_now.playing, studio::motion_shared.time );

			if ( !cached ) {
				double moment = static_cast < double > ( index ) / open->rate;
				bool stale = viewer_now.shown != open->id || viewer_now.stamp != preview_key ( ) || viewer_now.time != moment || ( viewer_now.rough && !preview_now.moving );

				if ( stale && ( preview_slicing ( *open, false ) || preview_slicing ( *open, true ) ) ) {
					double finished = 0.0;

					comp::footage_scratch_now.quick = scrubbing;

					if ( preview_slice_run ( *open, moment, viewer_now.frame, finished ) ) {
						viewer_now.rough = !preview_now.slice.final;
						viewer_now.shown = open->id;
						viewer_now.stamp = preview_key ( );
						viewer_now.time = finished;
					}

					comp::footage_scratch_now.quick = false;
				} else if ( stale ) {
					comp::footage_scratch_now.quick = scrubbing;
					comp::footage_scratch_now.rough = false;
					preview_compose ( *open, moment, viewer_now.frame );
					comp::footage_scratch_now.quick = false;
					viewer_now.rough = comp::footage_scratch_now.rough;
					viewer_now.shown = open->id;
					viewer_now.stamp = preview_key ( );
					viewer_now.time = moment;
				}

				if ( plain && !viewer_now.rough && viewer_now.shown == open->id && viewer_now.time == moment && viewer_now.stamp == preview_key ( ) ) {
					preview_store ( *open, index, viewer_now.frame, view_w, view_h );
					cached = preview_find ( *open, index, view_w, view_h );
				}
			}

			const draw::canvas& source = viewer_now.snapshot_shown && viewer_now.snapshot.width > 0 ? viewer_now.snapshot : viewer_now.frame;

			if ( cached ) {
				preview_show ( *cached, target, canvas );
			} else if ( viewer_now.channel != viewer_channel::RGB || viewer_now.exposure != 0.0f || viewer_now.boundary ) {
				viewer_display_build ( source );
				draw::canvas_show ( viewer_now.display, target, canvas );
			} else {
				draw::canvas_show ( source, target, canvas );
			}

			if ( preview_now.region && open->width > 0 && open->height > 0 ) {
				float sx = canvas.w / static_cast < float > ( open->width );
				float sy = canvas.h / static_cast < float > ( open->height );
				draw::rect box { base::round ( canvas.x + static_cast < float > ( preview_now.region_x ) * sx ), base::round ( canvas.y + static_cast < float > ( preview_now.region_y ) * sy ), base::round ( static_cast < float > ( preview_now.region_w ) * sx ), base::round ( static_cast < float > ( preview_now.region_h ) * sy ) };

				studio::stage_mark ( studio::stage_id ( "viewer_region" ), box );
				draw::outline_round ( target, draw::overlap ( box, canvas ), 0.0f, 1.0f, studio::ink ( studio::tone::ACCENT ) );
			}

			comp::layer* chosen = viewer_now.snapshot_shown ? nullptr : viewer_selected ( *open );

			if ( chosen ) {
				if ( viewer_now.tool == static_cast < int32_t > ( viewer_tool::SELECT ) || viewer_now.tool == static_cast < int32_t > ( viewer_tool::ROTATE ) || viewer_now.tool == static_cast < int32_t > ( viewer_tool::ANCHOR ) )
					viewer_handles_draw ( *open, *chosen );

				viewer_paths_draw ( *open, *chosen );

				viewer_masks_draw ( *open, *chosen );
			}

			tracker_overlay ( *open );
			paint_preview ( );
			viewer_tools_preview ( *open );
		} else {
			studio::pane_hint_in ( canvas, "No composition open", "Create one from the Bin or drop media here", draw::from_hex ( 0xA3AAB2 ), draw::from_hex ( 0x6B737C ) );
		}
	}

	target.clip = kept_clip;

	if ( open ) {
		viewer_overlays ( stage, across, down, *open );
		viewer_snap_draw ( stage );

		if ( viewer_now.layout > 1 || comp::look_now.view != comp::look_kind::ACTIVE )
			viewer_pane_title ( stage, comp::look_now.view, viewer_now.layout > 1 );

		comp::look_now.view = comp::look_kind::ACTIVE;
	}

	studio::divider_across ( bar.x, bar.y, bar.w );
	viewer_transport ( bar );
}