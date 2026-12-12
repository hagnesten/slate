#include "workbench/views/mixer/mixer.h"
#include "workbench/views/inspector/inspector.h"
#include "actions/registry/registry.h"
#include "comp/project/project.h"
#include "comp/mix/mix.h"
#include "comp/compose/compose.h"
#include "studio/widgets/pane/pane.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/tool/tool.h"
#include "studio/stage/stage.h"
#include "studio/scale/scale.h"
#include "studio/layout/layout.h"
#include "studio/theme/theme.h"
#include "draw/strokes/strokes.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void workbench::mixer_meter ( draw::rect bar, float level ) {
	draw::surface& target = *studio::stage_now.target;
	float decibels = media::sound_decibels ( level );
	float filled = base::round ( base::clamp ( ( decibels + 60.0f ) / 60.0f, 0.0f, 1.0f ) * bar.w );

	draw::fill ( target, bar, studio::ink ( studio::tone::SUNKEN ) );

	if ( filled >= 1.0f )
		draw::fill ( target, draw::rect { bar.x, bar.y, filled, bar.h }, studio::ink ( level > 1.0f ? studio::tone::RECORD : studio::tone::ACCENT ) );

	draw::fill ( target, draw::rect { base::round ( bar.x + bar.w * 0.8f ), bar.y, 1.0f, bar.h }, studio::ink ( studio::tone::LINE ) );
}

void workbench::mixer_view ( draw::rect area ) {
	comp::composition* open = comp::project_comp ( comp::project_now.active );
	draw::rect body = studio::pane ( area, "Mixer", open ? open->name.get ( ) : nullptr, draw::icon::MIXER );
	float tall = studio::px ( 28.0f );

	if ( !open || !comp::mix_heard ( *open ) ) {
		studio::pane_hint ( body, "Mixer", open ? "Add a sound or a movie with sound" : "Opens with a composition" );

		return;
	}

	media::sound mixed;

	comp::mix_range ( *open, open->time, base::least ( open->time + 0.05, open->duration ), mixed );

	media::sound_level level = media::sound_measure ( mixed, 0, media::sound_frames ( mixed ) );
	base::writer peak;

	inspector_caption ( studio::cut_top ( body, tall ), "Output" );

	draw::rect left = studio::cut_top ( body, studio::px ( 12.0f ) );
	draw::rect gap = studio::cut_top ( body, studio::px ( 4.0f ) );
	draw::rect right = studio::cut_top ( body, studio::px ( 12.0f ) );

	left.x += studio::px ( 12.0f );
	left.w -= studio::px ( 24.0f );
	right.x = left.x;
	right.w = left.w;
	gap.w = 0.0f;
	mixer_meter ( left, level.peak_left );
	mixer_meter ( right, level.peak_right );

	if ( level.peak > 0.000001f )
		peak.fixed ( media::sound_decibels ( level.peak ), 1 ).add ( " dB" );
	else
		peak.add ( "Silent" );

	inspector_fact ( studio::cut_top ( body, tall ), "Peak", peak.get ( ) );
	studio::cut_top ( body, studio::px ( 8.0f ) );
	studio::divider_across ( body.x, body.y, body.w );
	inspector_caption ( studio::cut_top ( body, tall ), "Layers" );

	for ( int32_t i = 0; i < open->layers.count ( ) && body.h >= tall * 2.0f; i++ ) {
		comp::layer& each = open->layers [ i ];
		const comp::footage* source = each.kind == comp::layer_kind::AUDIO || each.kind == comp::layer_kind::FOOTAGE ? comp::project_footage ( each.source ) : nullptr;

		if ( !source || source->audio.samples.empty ( ) )
			continue;

		draw::rect row = studio::cut_top ( body, tall );
		draw::rect eye = studio::cut_left ( row, studio::px ( 40.0f ) );
		draw::rect meter = studio::cut_top ( body, studio::px ( 8.0f ) );
		uint64_t id = studio::stage_id ( static_cast < int64_t > ( each.id ), studio::stage_id ( "mixer_row" ) );
		float gain_left = 0.0f;
		float gain_right = 0.0f;
		float volume [ 4 ] = { };
		base::writer value;
		double at = comp::layer_time ( *open, each, open->time );
		bool live = each.shown && open->time >= each.in_point && open->time < each.out_point;

		comp::mix_gains ( *open, each, open->time, gain_left, gain_right );
		comp::layer_value ( *open, each, "volume", open->time, volume );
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

		float wide = studio::label_width ( value.get ( ), draw::type_role::NUMBERS );

		studio::label ( draw::rect { row.x, row.y, row.w - wide - studio::px ( 24.0f ), row.h }, each.name.get ( ), draw::type_role::BODY, studio::ink ( each.shown ? studio::tone::INK : studio::tone::INK_FAINT ) );
		studio::label ( draw::rect { row.x, row.y, row.w - studio::px ( 12.0f ), row.h }, value.get ( ), draw::type_role::NUMBERS, studio::ink ( studio::tone::INK_SOFT ), studio::align::RIGHT );
		meter.x += studio::px ( 40.0f );
		meter.w -= studio::px ( 52.0f );
		mixer_meter ( meter, live ? comp::footage_peak ( *source, at, at + 0.05 ) * base::most ( gain_left, gain_right ) : 0.0f );
		studio::cut_top ( body, studio::px ( 8.0f ) );
	}
}