#include "workbench/views/mixer/mixer.h"
#include "workbench/views/inspector/inspector.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "comp/mix/mix.h"
#include "comp/compose/compose.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/tool/tool.h"
#include "studio/widgets/button/button.h"
#include "studio/stage/stage.h"
#include "studio/audit/audit.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

workbench::mixer_state workbench::mixer_now;

void workbench::mixer_meter ( draw::rect bar, float level ) {
	draw::surface& target = *studio::stage_now.target;
	float decibels = media::sound_decibels ( level );
	float filled = base::round ( base::clamp ( ( decibels + 60.0f ) / 60.0f, 0.0f, 1.0f ) * bar.w );

	draw::fill ( target, bar, studio::ink ( studio::tone::SUNKEN ) );

	if ( filled >= 1.0f )
		draw::fill ( target, draw::rect { bar.x, bar.y, filled, bar.h }, studio::ink ( level > 1.0f ? studio::tone::RECORD : studio::tone::ACCENT ) );

	draw::fill ( target, draw::rect { base::round ( bar.x + bar.w * 0.8f ), bar.y, 1.0f, bar.h }, studio::ink ( studio::tone::LINE ) );
}

float workbench::mixer_place ( float decibels ) {
	return base::clamp ( ( decibels - mixer_low ) / ( mixer_high - mixer_low ), 0.0f, 1.0f );
}

bool workbench::mixer_fader ( uint64_t id, draw::rect track, float decibels, float& out ) {
	draw::surface& target = *studio::stage_now.target;
	float middle = base::round ( track.y + track.h * 0.5f );
	float knob_w = studio::px ( 8.0f );
	float knob_h = studio::px ( 16.0f );
	float reach = track.w - knob_w;
	bool dragging = studio::stage_drag ( id, track );
	float shown = decibels;

	out = decibels;
	studio::stage_mark ( id, track );

	if ( dragging && mixer_now.drag != id ) {
		mixer_now.drag = id;
		mixer_now.marked = false;
	}

	if ( !dragging && mixer_now.drag == id ) {
		mixer_now.drag = 0;
		mixer_now.marked = false;
	}

	if ( dragging && reach > 0.0f ) {
		float along = base::clamp ( ( studio::stage_now.mouse.x - track.x - knob_w * 0.5f ) / reach, 0.0f, 1.0f );

		shown = base::round ( ( mixer_low + along * ( mixer_high - mixer_low ) ) * 2.0f ) * 0.5f;
	}

	float knob_x = base::round ( track.x + mixer_place ( shown ) * reach );
	float unity = base::round ( track.x + knob_w * 0.5f + mixer_place ( 0.0f ) * reach );

	draw::fill_round ( target, draw::rect { track.x, middle - studio::px ( 2.0f ), track.w, studio::px ( 4.0f ) }, studio::px ( 2.0f ), studio::ink ( studio::tone::SUNKEN ) );
	draw::fill_round ( target, draw::rect { track.x, middle - studio::px ( 2.0f ), knob_x - track.x + knob_w * 0.5f, studio::px ( 4.0f ) }, studio::px ( 2.0f ), studio::ink ( studio::tone::INK_FAINT, 0.6f ) );
	draw::fill ( target, draw::rect { unity, middle - studio::px ( 6.0f ), 1.0f, studio::px ( 12.0f ) }, studio::ink ( studio::tone::INK_FAINT ) );
	draw::fill_round ( target, draw::rect { knob_x, middle - knob_h * 0.5f, knob_w, knob_h }, studio::px ( 2.0f ), studio::ink ( studio::tone::RAISED ) );
	draw::outline_round ( target, draw::rect { knob_x, middle - knob_h * 0.5f, knob_w, knob_h }, studio::px ( 2.0f ), 1.0f, studio::ink ( dragging ? studio::tone::ACCENT : studio::tone::LINE ) );

	if ( !dragging || shown == decibels )
		return false;

	if ( !mixer_now.marked )
		comp::history_mark ( "Change volume" );

	mixer_now.marked = true;
	out = shown;
	comp::project_stamp++;

	return true;
}

void workbench::mixer_route ( comp::composition& open, comp::layer& each ) {
	int32_t at = -1;
	base::json args;
	base::json result;
	base::writer error;
	base::writer key;

	for ( int32_t i = 0; i < open.buses.count ( ); i++ )
		if ( open.buses [ i ].id == each.bus )
			at = i;

	key.add ( "id:" ).number ( static_cast < int64_t > ( each.id ) );
	base::json_put ( args, "layer", key.get ( ) );
	base::json_put ( args, "bus", at + 1 < open.buses.count ( ) ? open.buses [ at + 1 ].name.get ( ) : "master" );
	actions::registry_call ( "audio_bus_route", args, result, error );
}

void workbench::mixer_output ( comp::composition& open, draw::rect& body ) {
	float tall = studio::px ( 28.0f );
	media::sound mixed;
	base::writer peak;
	base::writer value;
	float changed = 0.0f;

	comp::mix_range ( open, open.time, base::least ( open.time + 0.05, open.duration ), mixed );

	media::sound_level level = media::sound_measure ( mixed, 0, media::sound_frames ( mixed ) );

	inspector_caption ( studio::cut_top ( body, tall ), "Output" );

	draw::rect left = studio::cut_top ( body, studio::px ( 12.0f ) );

	studio::cut_top ( body, studio::px ( 4.0f ) );

	draw::rect right = studio::cut_top ( body, studio::px ( 12.0f ) );

	left.x += studio::px ( 12.0f );
	left.w -= studio::px ( 24.0f );
	right.x = left.x;
	right.w = left.w;
	mixer_meter ( left, level.peak_left );
	mixer_meter ( right, level.peak_right );

	if ( level.peak > 0.000001f )
		peak.fixed ( media::sound_decibels ( level.peak ), 1 ).add ( " dB" );
	else
		peak.add ( "Silent" );

	inspector_fact ( studio::cut_top ( body, tall ), "Peak", peak.get ( ) );

	draw::rect row = studio::cut_top ( body, tall );
	draw::rect number = studio::cut_right ( row, studio::px ( 76.0f ) );

	studio::cut_left ( row, studio::px ( 40.0f ) );
	value.fixed ( open.master, 1 ).add ( " dB" );
	studio::label ( row, "Master", draw::type_role::BODY, studio::ink ( studio::tone::INK ) );
	studio::label ( draw::rect { number.x, number.y, number.w - studio::px ( 12.0f ), number.h }, value.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_SOFT ), studio::align::RIGHT );

	draw::rect fader = studio::cut_top ( body, studio::px ( 20.0f ) );

	fader.x += studio::px ( 40.0f );
	fader.w -= studio::px ( 52.0f );

	if ( mixer_fader ( studio::stage_id ( "mixer_master" ), fader, open.master, changed ) )
		open.master = changed;

	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );
}

void workbench::mixer_buses ( comp::composition& open, draw::rect& body ) {
	float tall = studio::px ( 28.0f );
	draw::rect head = studio::cut_top ( body, tall );
	draw::rect plus = studio::cut_right ( head, studio::px ( 36.0f ) );

	inspector_caption ( head, "Buses" );

	if ( studio::tool ( studio::stage_id ( "mixer_bus_add" ), draw::rect { plus.x, plus.y + studio::px ( 2.0f ), plus.w - studio::px ( 8.0f ), plus.h - studio::px ( 4.0f ) }, draw::icon::PLUS, studio::ink ( studio::tone::INK_SOFT ) ) ) {
		base::json args;
		base::json result;
		base::writer error;

		actions::registry_call ( "audio_bus_add", args, result, error );

		return;
	}

	for ( int32_t i = 0; i < open.buses.count ( ) && body.h >= tall * 3.0f; i++ ) {
		comp::bus& each = open.buses [ i ];
		uint64_t id = studio::stage_id ( static_cast < int64_t > ( each.id ), studio::stage_id ( "mixer_bus" ) );
		draw::rect row = studio::cut_top ( body, tall );
		draw::rect eye = studio::cut_left ( row, studio::px ( 40.0f ) );
		draw::rect number = studio::cut_right ( row, studio::px ( 76.0f ) );
		base::writer value;
		float changed = 0.0f;

		eye.x += studio::px ( 4.0f );
		eye.w -= studio::px ( 4.0f );

		if ( studio::tool ( studio::stage_id ( "mute", id ), eye, each.muted ? draw::icon::EYE_OFF : draw::icon::AUDIO, studio::ink ( each.muted ? studio::tone::INK_FAINT : studio::tone::INK_SOFT ) ) ) {
			base::json args;
			base::json result;
			base::writer error;
			base::writer key;

			key.add ( "id:" ).number ( static_cast < int64_t > ( each.id ) );
			base::json_put ( args, "bus", key.get ( ) );
			base::json_put ( args, "muted", !each.muted );
			actions::registry_call ( "audio_bus_set", args, result, error );

			return;
		}

		value.fixed ( each.volume, 1 ).add ( " dB" );
		studio::label ( row, each.name.get ( ), draw::type_role::BODY, studio::ink ( each.muted ? studio::tone::INK_FAINT : studio::tone::INK ) );
		studio::label ( draw::rect { number.x, number.y, number.w - studio::px ( 12.0f ), number.h }, value.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_SOFT ), studio::align::RIGHT );

		draw::rect fader = studio::cut_top ( body, studio::px ( 20.0f ) );

		fader.x += studio::px ( 40.0f );
		fader.w -= studio::px ( 52.0f );

		if ( mixer_fader ( studio::stage_id ( "fader", id ), fader, each.volume, changed ) )
			each.volume = changed;

		studio::cut_top ( body, studio::px ( 4.0f ) );
	}

	if ( open.buses.empty ( ) )
		studio::label ( draw::rect { body.x + studio::px ( 12.0f ), studio::cut_top ( body, tall ).y, body.w - studio::px ( 24.0f ), tall }, "Add a bus to group layers", draw::type_role::BODY, studio::ink ( studio::tone::INK_FAINT ) );

	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );
}

void workbench::mixer_layers ( comp::composition& open, draw::rect& body ) {
	float tall = studio::px ( 28.0f );

	inspector_caption ( studio::cut_top ( body, tall ), "Layers" );

	for ( int32_t i = 0; i < open.layers.count ( ) && body.h >= tall * 2.0f; i++ ) {
		comp::layer& each = open.layers [ i ];
		const comp::footage* source = each.kind == comp::layer_kind::AUDIO || each.kind == comp::layer_kind::FOOTAGE ? comp::project_footage ( each.source ) : nullptr;

		if ( !source || source->audio.samples.empty ( ) )
			continue;

		draw::rect row = studio::cut_top ( body, tall );
		draw::rect eye = studio::cut_left ( row, studio::px ( 40.0f ) );
		draw::rect meter = studio::cut_top ( body, studio::px ( 8.0f ) );
		uint64_t id = studio::stage_id ( static_cast < int64_t > ( each.id ), studio::stage_id ( "mixer_row" ) );
		const comp::bus* routed = comp::composition_bus ( open, each.bus );
		const char* bus_name = routed ? routed->name.get ( ) : "Master";
		float gain_left = 0.0f;
		float gain_right = 0.0f;
		float volume [ 4 ] = { };
		float changed = 0.0f;
		base::writer value;
		double at = comp::layer_time ( open, each, open.time );
		bool live = each.shown && open.time >= each.in_point && open.time < each.out_point;

		comp::mix_gains ( open, each, open.time, gain_left, gain_right );
		comp::layer_value ( open, each, "volume", open.time, volume );
		value.fixed ( volume [ 0 ], 1 ).add ( " dB" );
		eye.x += studio::px ( 4.0f );
		eye.w -= studio::px ( 4.0f );

		if ( studio::tool ( studio::stage_id ( "mute", id ), eye, each.shown ? draw::icon::AUDIO : draw::icon::EYE_OFF, studio::ink ( each.shown ? studio::tone::INK_SOFT : studio::tone::INK_FAINT ) ) ) {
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

		draw::rect number = studio::cut_right ( row, studio::px ( 76.0f ) );
		float chip_w = base::least ( studio::button_width ( bus_name ), row.w * 0.4f );
		draw::rect chip = studio::cut_right ( row, chip_w );

		draw::rect face { chip.x, chip.y + studio::px ( 2.0f ), chip.w, chip.h - studio::px ( 4.0f ) };

		studio::stage_mark ( studio::stage_id ( "bus", id ), face );

		if ( studio::button ( studio::stage_id ( "bus", id ), face, bus_name, studio::button_kind::QUIET ) ) {
			mixer_route ( open, each );

			return;
		}

		studio::label ( draw::rect { row.x, row.y, row.w - studio::px ( 8.0f ), row.h }, each.name.get ( ), draw::type_role::BODY, studio::ink ( each.shown ? studio::tone::INK : studio::tone::INK_FAINT ) );
		studio::label ( draw::rect { number.x, number.y, number.w - studio::px ( 12.0f ), number.h }, value.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_SOFT ), studio::align::RIGHT );
		meter.x += studio::px ( 40.0f );
		meter.w -= studio::px ( 52.0f );
		mixer_meter ( meter, live ? comp::footage_peak ( *source, at, at + 0.05 ) * base::most ( gain_left, gain_right ) : 0.0f );

		draw::rect fader = studio::cut_top ( body, studio::px ( 20.0f ) );
		comp::property* held = comp::layer_property ( each, "volume" );

		fader.x += studio::px ( 40.0f );
		fader.w -= studio::px ( 52.0f );

		if ( held && mixer_fader ( studio::stage_id ( "fader", id ), fader, volume [ 0 ], changed ) ) {
			float values [ 4 ] = { changed, 0.0f, 0.0f, 0.0f };

			if ( held->keys.empty ( ) )
				comp::property_set ( *held, values );
			else
				comp::property_set_key ( *held, open.time, values );
		}

		studio::cut_top ( body, studio::px ( 8.0f ) );
	}
}

void workbench::mixer_view ( draw::rect area ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	draw::rect body = studio::pane ( area, "Mixer", open ? open->name.get ( ) : nullptr, draw::icon::MIXER );

	if ( !open || !comp::mix_heard ( *open ) ) {
		studio::pane_hint ( body, "Mixer", open ? "Add a sound or a movie with sound" : "Opens with a composition" );

		return;
	}

	draw::surface& target = *studio::stage_now.target;
	draw::rect kept = target.clip;
	draw::rect inner { body.x, body.y - mixer_now.scroll, body.w, body.h + studio::px ( 4000.0f ) };
	float start = inner.y;

	target.clip = draw::overlap ( kept, body );
	studio::audit_now.loose = mixer_now.overflow;
	mixer_output ( *open, inner );
	mixer_buses ( *open, inner );
	mixer_layers ( *open, inner );
	studio::audit_now.loose = false;

	float total = inner.y - start + studio::px ( 8.0f );
	float most = base::most ( total - body.h, 0.0f );

	if ( studio::stage_over ( body ) && studio::stage_now.mouse.wheel != 0.0f )
		mixer_now.scroll -= studio::stage_now.mouse.wheel * studio::px ( 56.0f );

	mixer_now.scroll = base::clamp ( mixer_now.scroll, 0.0f, most );
	mixer_now.overflow = most > 0.0f;

	if ( most > 0.0f ) {
		float bar_tall = base::most ( body.h * body.h / total, studio::px ( 24.0f ) );
		float bar_y = body.y + ( body.h - bar_tall ) * mixer_now.scroll / most;

		draw::fill_round ( target, draw::rect { body.x + body.w - studio::px ( 6.0f ), bar_y, studio::px ( 4.0f ), bar_tall }, studio::px ( 2.0f ), studio::ink ( studio::tone::INK_FAINT, 0.6f ) );
	}

	target.clip = kept;
}