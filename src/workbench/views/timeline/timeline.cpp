#include "workbench/views/timeline/timeline.h"
#include "workbench/timecode/timecode.h"
#include "workbench/views/graph/graph.h"
#include "workbench/views/timeline_tools/timeline_tools.h"
#include "workbench/preview/preview.h"
#include "studio/widgets/button/button.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/tool/tool.h"
#include "studio/audit/audit.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "draw/icons/icons.h"
#include "base/math/math.h"
#include "studio/widgets/scroller/scroller.h"
#include "comp/source_cuts/source_cuts.h"

workbench::timeline_state workbench::timeline_now;

void workbench::timeline_zoom ( draw::rect view, float fit ) {
	const studio::pointer& mouse = studio::stage_now.mouse;

	if ( !mouse.wheel_ctrl || mouse.wheel == 0.0f || !studio::stage_over ( view ) )
		return;

	float before = timeline_now.zoom;
	float after = base::clamp ( before * base::power ( 1.25f, mouse.wheel ), 1.0f, timeline_zoom_most );
	float under = mouse.x - view.x;
	float seconds = ( under + timeline_now.across ) / ( fit * before );

	timeline_now.zoom = after;
	timeline_now.across = base::most ( base::round ( seconds * fit * after - under ), 0.0f );
}

void workbench::timeline_ruler ( draw::rect area, float pixels_per_second, int32_t rate ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	float step = ruler_step ( pixels_per_second, studio::px ( 96.0f ) );
	float part = step / 4.0f;

	target.clip = draw::overlap ( kept, area );
	studio::audit_now.loose = true;

	int32_t skip = static_cast < int32_t > ( base::most ( ( target.clip.x - area.x - studio::px ( 96.0f ) ) / ( part * pixels_per_second ), 0.0f ) ) / 4 * 4;

	for ( int32_t i = skip; static_cast < float > ( i ) * part * pixels_per_second < area.w; i++ ) {
		float x = base::round ( area.x + static_cast < float > ( i ) * part * pixels_per_second );
		bool whole = i % 4 == 0;

		if ( x > target.clip.x + target.clip.w )
			break;
		float tall = whole ? studio::px ( 8.0f ) : studio::px ( 4.0f );

		draw::fill ( target, draw::rect { x, area.y + area.h - tall - 1.0f, 1.0f, tall }, studio::ink ( whole ? studio::tone::INK_FAINT : studio::tone::LINE ) );

		if ( whole ) {
			base::writer mark;

			timecode_write ( mark, static_cast < int64_t > ( static_cast < float > ( i / 4 ) * step ) * rate, rate );
			studio::label ( draw::rect { x + studio::px ( 4.0f ), area.y, studio::px ( 88.0f ), area.h - studio::px ( 4.0f ) }, mark.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT ) );
		}
	}

	studio::audit_now.loose = false;
	target.clip = kept;
}

void workbench::timeline_beats ( const comp::composition& open, draw::rect lined, draw::rect ruler, float pixels_per_second ) {
	draw::surface& target = *studio::stage_now.target;
	double beat = 60.0 / open.grid.tempo;
	float spacing = static_cast < float > ( beat ) * pixels_per_second;
	int32_t bar = base::most ( open.grid.bar, 1 );

	if ( spacing * static_cast < float > ( bar ) < studio::px ( 6.0f ) )
		return;

	int32_t first = base::most ( static_cast < int32_t > ( ( ( target.clip.x - lined.x ) / pixels_per_second - static_cast < float > ( open.grid.first ) ) / static_cast < float > ( beat ) ) - 1, 0 );

	for ( int32_t i = first; open.grid.first + i * beat <= open.duration; i++ ) {
		float x = base::round ( lined.x + static_cast < float > ( open.grid.first + i * beat ) * pixels_per_second );
		bool down = ( ( ( i - open.grid.downbeat ) % bar ) + bar ) % bar == 0;

		if ( x > target.clip.x + target.clip.w )
			break;

		if ( !down && spacing < studio::px ( 6.0f ) )
			continue;

		float tall = down ? ruler.h * 0.6f : studio::px ( 7.0f );

		draw::fill ( target, draw::rect { x, ruler.y + ruler.h - tall, 1.0f, tall }, studio::ink ( down ? studio::tone::ACCENT : studio::tone::INK_SOFT, down ? 0.85f : 0.6f ) );
	}
}

void workbench::timeline_bar_lines ( const comp::composition& open, draw::rect lined, draw::rect lanes, float pixels_per_second ) {
	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	double bar_length = 60.0 / open.grid.tempo * static_cast < double > ( base::most ( open.grid.bar, 1 ) );
	double start = open.grid.first + 60.0 / open.grid.tempo * static_cast < double > ( open.grid.downbeat );

	if ( static_cast < float > ( bar_length ) * pixels_per_second < studio::px ( 6.0f ) )
		return;

	target.clip = draw::overlap ( kept, lanes );

	for ( double at = start; at <= open.duration; at += bar_length ) {
		float x = base::round ( lined.x + static_cast < float > ( at ) * pixels_per_second );

		if ( x < target.clip.x )
			continue;

		if ( x > target.clip.x + target.clip.w )
			break;

		draw::fill ( target, draw::rect { x, lanes.y, 1.0f, lanes.h }, studio::ink ( studio::tone::ACCENT, 0.22f ) );
	}

	target.clip = kept;
}

void workbench::timeline_cached ( const comp::composition& open, draw::rect ruler, float pixels_per_second ) {
	draw::surface& target = *studio::stage_now.target;
	uint64_t key = preview_key ( );
	float wide = base::most ( pixels_per_second / static_cast < float > ( open.rate ), 1.0f );
	float y = ruler.y + ruler.h - studio::px ( 7.0f );

	for ( const preview_frame& each : preview_now.frames ) {
		if ( each.comp != open.id || each.key != key || each.width != preview_now.view_w || each.height != preview_now.view_h )
			continue;

		float x = base::floor ( ruler.x + static_cast < float > ( static_cast < double > ( each.frame ) / open.rate ) * pixels_per_second );

		if ( x + wide < ruler.x || x > ruler.x + ruler.w )
			continue;

		draw::fill ( target, draw::overlap ( draw::rect { x, y, base::ceil ( wide ), studio::px ( 2.0f ) }, ruler ), studio::ink ( studio::tone::GOOD ) );
	}
}

void workbench::timeline_playhead ( draw::rect ruler, draw::rect lanes, float x ) {
	draw::surface& target = *studio::stage_now.target;
	draw::color red = studio::ink ( studio::tone::RECORD );
	float half = studio::px ( 5.0f );
	float top = ruler.y + ruler.h - studio::px ( 12.0f );

	x = base::round ( x );
	draw::fill ( target, draw::rect { x - half, top, half * 2.0f + 1.0f, studio::px ( 6.0f ) }, red );
	draw::triangle ( target, x - half, top + studio::px ( 6.0f ), x + half + 1.0f, top + studio::px ( 6.0f ), x + 0.5f, top + studio::px ( 11.0f ), red );
	draw::fill ( target, draw::rect { x, top + studio::px ( 6.0f ), 1.0f, lanes.y + lanes.h - top - studio::px ( 6.0f ) }, red );
}

draw::icon workbench::timeline_icon ( comp::layer_kind kind ) {
	if ( kind == comp::layer_kind::SOLID )
		return draw::icon::SOLID;

	if ( kind == comp::layer_kind::EMPTY )
		return draw::icon::EMPTY;

	if ( kind == comp::layer_kind::ADJUSTMENT )
		return draw::icon::EFFECTS;

	if ( kind == comp::layer_kind::TEXT )
		return draw::icon::TEXT;

	if ( kind == comp::layer_kind::SHAPE )
		return draw::icon::SHAPE;

	if ( kind == comp::layer_kind::AUDIO )
		return draw::icon::AUDIO;

	if ( kind == comp::layer_kind::FOOTAGE )
		return draw::icon::VIEWER;

	return draw::icon::COMP;
}

void workbench::timeline_row ( comp::composition& in, int32_t index, draw::rect names, draw::rect lane, float pixels_per_second ) {
	draw::surface& target = *studio::stage_now.target;
	comp::layer& each = in.layers [ index ];
	uint64_t id = studio::stage_id ( static_cast < int64_t > ( each.id ), studio::stage_id ( "timeline_row" ) );
	bool chosen = comp::project_now.selected == each.id;
	draw::rect whole { names.x, names.y, names.w + lane.w, names.h };
	draw::rect cells = names;
	draw::rect eye = studio::cut_left ( cells, studio::px ( 32.0f ) );
	draw::rect kind = studio::cut_left ( cells, studio::px ( 24.0f ) );
	draw::rect number = studio::cut_left ( cells, studio::px ( 24.0f ) );
	draw::color tint = studio::label_color ( each.label ? each.label : ( static_cast < int32_t > ( each.kind ) + 5 ) % 8 );
	base::writer count;
	float glow = studio::stage_glow ( id, whole );
	float picked = studio::stage_fade ( studio::stage_id ( "picked", id ), chosen );
	float seen = studio::stage_fade ( studio::stage_id ( "seen", id ), each.shown, studio::motion_normal );
	float born = studio::stage_arrive ( studio::stage_id ( "born", id ) );

	studio::stage_mark ( studio::stage_id ( static_cast < int64_t > ( each.id ), studio::stage_id ( "spot_layer" ) ), whole );
	draw::fill ( target, whole, studio::ink ( studio::tone::HOVER, glow * 0.6f * ( 1.0f - picked ) ) );
	draw::fill ( target, whole, studio::ink ( studio::tone::RAISED, picked ) );
	draw::fill ( target, draw::rect { names.x, names.y, studio::px ( 2.0f ), names.h }, studio::ink ( studio::tone::ACCENT, picked ) );

	if ( studio::tool ( studio::stage_id ( "eye", id ), eye, each.shown ? draw::icon::EYE : draw::icon::EYE_OFF, studio::ink ( each.shown ? studio::tone::INK_SOFT : studio::tone::INK_FAINT ) ) ) {
		base::json args;
		base::json result;
		base::writer error;
		base::writer key;

		key.add ( "id:" ).number ( static_cast < int64_t > ( each.id ) );
		base::json_put ( args, "layer", key.get ( ) );
		base::json_put ( args, "shown", !each.shown );
		actions::registry_call ( "layer_set", args, result, error );

		return;
	}

	draw::rect guide = studio::cut_right ( cells, studio::px ( 32.0f ) );

	if ( studio::tool ( studio::stage_id ( "guide", id ), guide, draw::icon::GUIDE, studio::ink ( each.guide ? studio::tone::ACCENT : studio::tone::INK_FAINT, each.guide ? 1.0f : glow * 0.8f ) ) ) {
		base::json args;
		base::json result;
		base::writer error;
		base::writer key;

		key.add ( "id:" ).number ( static_cast < int64_t > ( each.id ) );
		base::json_put ( args, "layer", key.get ( ) );
		base::json_put ( args, "on", !each.guide );
		actions::registry_call ( "layer_guide", args, result, error );

		return;
	}

	draw::icon_draw ( target, timeline_icon ( each.kind ), kind.x, kind.y + base::floor ( ( kind.h - studio::px ( 16.0f ) ) * 0.5f ), studio::px ( 16.0f ), tint );
	count.number ( index + 1 );
	studio::label ( number, count.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT ) );
	studio::label ( draw::rect { cells.x, cells.y, cells.w - studio::px ( 12.0f ), cells.h }, each.name.get ( ), draw::type_role::BODY, studio::ink ( studio::tone::INK, ( 0.45f + 0.55f * seen ) * born ) );

	if ( studio::stage_pressed ( id, whole ) )
		comp::project_now.selected = each.id;

	draw::rect kept = target.clip;
	float left = base::round ( lane.x + static_cast < float > ( each.in_point ) * pixels_per_second );
	float right = base::round ( lane.x + static_cast < float > ( each.out_point ) * pixels_per_second );
	draw::rect bar { left, lane.y + studio::px ( 4.0f ), base::most ( right - left, studio::px ( 4.0f ) ), lane.h - studio::px ( 8.0f ) };

	target.clip = draw::overlap ( draw::overlap ( kept, lane ), draw::rect { names.x + names.w, lane.y, base::most ( lane.x + lane.w - names.x - names.w, 0.0f ), lane.h } );
	tint.a = ( 0.35f + 0.5f * seen ) * born;
	draw::fill_round ( target, bar, studio::px ( studio::radius_control ), tint );

	base::list < double > hidden;

	comp::source_cuts_in_layer ( in, each, hidden );

	for ( double at : hidden )
		draw::fill ( target, draw::rect { base::round ( lane.x + static_cast < float > ( at ) * pixels_per_second ) - 1.0f, bar.y - studio::px ( 2.0f ), 2.0f, bar.h + studio::px ( 4.0f ) }, studio::ink ( studio::tone::INK, born ) );

	if ( timeline_tools_drag ( in, each, bar, lane, pixels_per_second ) ) {
		target.clip = kept;

		return;
	}

	const comp::footage* heard = each.kind == comp::layer_kind::AUDIO || each.kind == comp::layer_kind::FOOTAGE ? comp::project_footage ( each.source ) : nullptr;

	for ( float x = base::most ( bar.x, base::floor ( target.clip.x ) ); heard && !heard->peaks.empty ( ) && x < bar.x + bar.w && x < target.clip.x + target.clip.w; x += 1.0f ) {
		double from = static_cast < double > ( ( x - lane.x ) / pixels_per_second ) - each.start;
		float tall = base::round ( base::clamp ( comp::footage_peak ( *heard, from, from + static_cast < double > ( 1.0f / pixels_per_second ) ), 0.0f, 1.0f ) * ( bar.h - studio::px ( 4.0f ) ) );

		draw::fill ( target, draw::rect { x, base::round ( bar.y + ( bar.h - tall ) * 0.5f ), 1.0f, base::most ( tall, 1.0f ) }, studio::ink ( studio::tone::INK, ( 0.3f + 0.4f * seen ) * born ) );
	}

	for ( const comp::property& property : each.properties ) {
		for ( const comp::keyframe& key : property.keys ) {
			float x = base::round ( lane.x + static_cast < float > ( key.time ) * pixels_per_second ) + 0.5f;
			float y = lane.y + lane.h * 0.5f;
			float r = studio::px ( 4.0f );

			draw::triangle ( target, x - r, y, x + r, y, x, y - r, studio::ink ( studio::tone::INK, born ) );
			draw::triangle ( target, x - r, y, x + r, y, x, y + r, studio::ink ( studio::tone::INK, born ) );
		}
	}

	target.clip = kept;
}

void workbench::timeline_view ( draw::rect area ) {
	draw::surface& target = *studio::stage_now.target;
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	base::writer note;
	base::writer time;
	base::writer rate_text;
	int32_t rate = open ? static_cast < int32_t > ( open->rate + 0.5 ) : 24;

	timeline_now.shown = area;

	if ( open )
		note.number ( open->layers.count ( ) ).add ( open->layers.count ( ) == 1 ? " layer" : " layers" );

	draw::rect body = studio::pane ( area, "Timeline", open ? note.get ( ) : "No composition", draw::icon::TIMELINE );

	if ( open && !open->layers.empty ( ) )
		timeline_tools_bar ( draw::rect { area.x + studio::px ( 160.0f ), area.y + studio::px ( 4.0f ), studio::px ( 336.0f ), body.y - area.y - studio::px ( 8.0f ) } );

	draw::rect names = studio::cut_left ( body, studio::px ( 304.0f ) );
	draw::rect clock = studio::cut_top ( names, studio::px ( 28.0f ) );
	draw::rect ruler = studio::cut_top ( body, studio::px ( 28.0f ) );
	float fit = open ? base::most ( ( body.w - studio::px ( 24.0f ) ) / static_cast < float > ( open->duration ), 1.0f ) : studio::px ( 96.0f );
	draw::rect view { body.x, ruler.y, body.w, ruler.h + body.h };

	if ( open )
		timeline_zoom ( view, fit );
	else
		timeline_now.zoom = 1.0f;

	float pixels_per_second = fit * timeline_now.zoom;

	if ( timeline_now.start >= 0.0 ) {
		timeline_now.across = base::round ( static_cast < float > ( timeline_now.start ) * pixels_per_second );
		timeline_now.start = -1.0;
	}
	float tall = studio::px ( 28.0f );
	float thick = studio::px ( studio::scroll_thick );
	float wide = open ? base::round ( static_cast < float > ( open->duration ) * pixels_per_second + studio::px ( 24.0f ) ) : body.w;
	bool listing = open && !graph_now.on;
	float rows = listing ? tall * static_cast < float > ( open->layers.count ( ) ) + thick : 0.0f;
	bool spill_across = wide > body.w;
	bool spill_down = rows > body.h;
	draw::rect lanes_seen { body.x, body.y, body.w - ( spill_down ? thick : 0.0f ), body.h - ( spill_across ? thick : 0.0f ) };
	float across = timeline_now.across;
	float down = listing ? timeline_now.down : 0.0f;
	draw::rect lined { ruler.x - across, ruler.y, wide, ruler.h };
	draw::rect kept = target.clip;

	draw::fill ( target, body, studio::ink ( studio::tone::SUNKEN ) );
	draw::fill ( target, ruler, studio::ink ( studio::tone::PANEL ) );
	timecode_write ( time, open ? static_cast < int64_t > ( open->time * open->rate + 0.5 ) : 0, rate );
	rate_text.number ( rate ).add ( " fps" );
	studio::label ( draw::rect { clock.x + studio::px ( 12.0f ), clock.y, clock.w - studio::px ( 24.0f ), clock.h }, time.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::ACCENT ) );
	studio::label ( draw::rect { clock.x + studio::px ( 12.0f ), clock.y, clock.w - studio::px ( 24.0f ), clock.h }, rate_text.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_FAINT ), studio::align::RIGHT );
	target.clip = draw::overlap ( kept, ruler );
	timeline_ruler ( lined, pixels_per_second, rate );

	if ( open )
		timeline_cached ( *open, lined, pixels_per_second );

	if ( open && open->work_to > open->work_from ) {
		float start = base::round ( lined.x + static_cast < float > ( comp::composition_work_start ( *open ) ) * pixels_per_second );
		float end = base::round ( lined.x + static_cast < float > ( comp::composition_work_end ( *open ) ) * pixels_per_second );

		start = base::clamp ( start, ruler.x, ruler.x + ruler.w );
		end = base::clamp ( end, ruler.x, ruler.x + ruler.w );

		if ( end > start )
			draw::fill ( target, draw::rect { start, ruler.y + ruler.h - studio::px ( 4.0f ), end - start, studio::px ( 4.0f ) }, studio::ink ( studio::tone::ACCENT ) );
	}

	for ( int32_t i = 0; open && i < open->markers.count ( ); i++ ) {
		float x = base::round ( lined.x + static_cast < float > ( open->markers [ i ].time ) * pixels_per_second );

		if ( x < ruler.x + studio::px ( 6.0f ) || x > ruler.x + ruler.w )
			continue;

		draw::fill ( target, draw::rect { x - studio::px ( 6.0f ), ruler.y + studio::px ( 4.0f ), studio::px ( 6.0f ), studio::px ( 6.0f ) }, studio::ink ( studio::tone::ACCENT ) );
		draw::fill ( target, draw::rect { x, ruler.y + studio::px ( 4.0f ), 1.0f, ruler.h - studio::px ( 4.0f ) }, studio::ink ( studio::tone::ACCENT ) );
	}

	if ( open && open->grid.tempo > 0.0 )
		timeline_beats ( *open, lined, ruler, pixels_per_second );

	target.clip = kept;

	if ( open && studio::stage_drag ( studio::stage_id ( "timeline_scrub" ), ruler ) )
		open->time = base::clamp ( static_cast < double > ( ( studio::stage_now.mouse.x - lined.x ) / pixels_per_second ), 0.0, open->duration );

	if ( !open || open->layers.empty ( ) ) {
		studio::pane_hint ( names, open ? "No layers yet" : "No tracks", open ? "Add one from the Layer menu" : "Tracks appear with a sequence" );
		studio::pane_hint ( body, open ? "This composition is empty" : "Nothing on the timeline yet", open ? "Add a solid, text or footage layer" : "Drop clips here or press N for a new sequence" );
	}

	draw::rect swap { clock.x + studio::px ( 120.0f ), clock.y + studio::px ( 2.0f ), studio::px ( 72.0f ), clock.h - studio::px ( 4.0f ) };

	if ( open && !open->layers.empty ( ) && studio::button ( studio::stage_id ( "timeline_graph" ), swap, "Graph", graph_now.on ? studio::button_kind::PRIMARY : studio::button_kind::PLAIN ) )
		graph_now.on = !graph_now.on;

	target.clip = draw::overlap ( kept, draw::rect { names.x, names.y, names.w + lanes_seen.w, lanes_seen.h } );

	if ( open && graph_now.on && !open->layers.empty ( ) )
		graph_view ( *open, names, draw::rect { body.x - across, body.y, wide, body.h }, pixels_per_second );

	int32_t first = static_cast < int32_t > ( down / tall );

	for ( int32_t i = first; listing && i < open->layers.count ( ); i++ ) {
		float y = base::round ( names.y + tall * static_cast < float > ( i ) - down );

		if ( y >= names.y + lanes_seen.h )
			break;

		studio::audit_now.loose = y < names.y || y + tall > names.y + lanes_seen.h;
		timeline_row ( *open, i, draw::rect { names.x, y, names.w, tall }, draw::rect { lined.x, y, wide, tall }, pixels_per_second );
		studio::audit_now.loose = false;
	}

	target.clip = kept;
	studio::divider_across ( clock.x, clock.y + clock.h - 1.0f, clock.w );
	studio::divider_across ( ruler.x, ruler.y + ruler.h - 1.0f, ruler.w );
	studio::divider_down ( names.x + names.w - 1.0f, clock.y, clock.h + names.h );

	if ( listing && open->grid.tempo > 0.0 )
		timeline_bar_lines ( *open, lined, draw::rect { body.x, body.y, lanes_seen.w, lanes_seen.h }, pixels_per_second );

	float head = lined.x + ( open ? static_cast < float > ( open->time ) * pixels_per_second : 0.0f );

	if ( head >= ruler.x - 1.0f && head <= ruler.x + ruler.w ) {
		target.clip = draw::overlap ( kept, view );
		timeline_playhead ( ruler, lanes_seen, head );
		target.clip = kept;
	}

	studio::scroll_bar ( studio::stage_id ( "timeline_across" ), draw::rect { body.x, body.y, lanes_seen.w, body.h }, wide, timeline_now.across, studio::scroll_way::ACROSS );

	if ( listing )
		studio::scroll_bar ( studio::stage_id ( "timeline_down" ), draw::rect { names.x, names.y, names.w + body.w, body.h }, rows, timeline_now.down, studio::scroll_way::DOWN );
}