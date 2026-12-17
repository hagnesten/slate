#include "comp/mix/mix.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "fx/sounds/sounds.h"
#include "base/math/math.h"

bool comp::mix_toned ( const layer& each ) {
	for ( const effect& made : each.effects )
		if ( made.on && made.kind.is ( "tone" ) )
			return true;

	return false;
}

bool comp::mix_heard ( const composition& in, int32_t depth ) {
	for ( const layer& each : in.layers ) {
		if ( mix_toned ( each ) )
			return true;

		const footage* heard = each.kind == layer_kind::AUDIO || each.kind == layer_kind::FOOTAGE ? project_footage ( each.source ) : nullptr;

		if ( heard && !heard->audio.samples.empty ( ) )
			return true;

		const composition* inner = each.kind == layer_kind::NESTED ? project_comp ( each.source ) : nullptr;

		if ( inner && inner != &in && depth < mix_depth && mix_heard ( *inner, depth + 1 ) )
			return true;
	}

	return false;
}

void comp::mix_gains ( const composition& in, const layer& which, double time, float& left, float& right ) {
	float volume [ 4 ] = { };
	float pan [ 4 ] = { };

	layer_value ( in, which, "volume", time, volume );
	layer_value ( in, which, "pan", time, pan );
	mix_pan ( volume [ 0 ], pan [ 0 ], left, right );
}

void comp::mix_pan ( float volume, float pan, float& left, float& right ) {
	float gain = media::sound_gain ( volume );
	float side = base::clamp ( pan / 100.0f, -1.0f, 1.0f );

	left = gain * base::least ( 1.0f, 1.0f - side );
	right = gain * base::least ( 1.0f, 1.0f + side );
}

bool comp::mix_skips ( const layer& each, bool solo, int32_t depth ) {
	return !each.shown || each.muted || ( solo && !each.solo ) || ( each.guide && ( !layer_guides_now || depth > 0 ) ) || ( each.kind != layer_kind::AUDIO && each.kind != layer_kind::NESTED && each.kind != layer_kind::FOOTAGE && !mix_toned ( each ) );
}

void comp::mix_range ( const composition& in, double from, double to, media::sound& out, int32_t depth ) {
	double rate = static_cast < double > ( footage_rate );
	int32_t frames = base::most ( static_cast < int32_t > ( ( to - from ) * rate + 0.5 ), 0 );
	bool solo = false;

	out.rate = footage_rate;
	out.channels = 2;
	out.samples.clear ( );
	out.samples.resize ( frames * 2 );

	for ( const layer& each : in.layers )
		solo = solo || each.solo;

	for ( const layer& each : in.layers )
		if ( !mix_skips ( each, solo, depth ) && ( each.bus == 0 || !composition_bus ( in, each.bus ) ) )
			mix_layer ( in, each, from, to, out, depth );

	for ( const bus& group : in.buses )
		mix_bus ( in, group, from, to, solo, out, depth );

	if ( in.master == 0.0f )
		return;

	float gain = media::sound_gain ( in.master );

	for ( float& sample : out.samples )
		sample *= gain;
}

void comp::mix_bus ( const composition& in, const bus& group, double from, double to, bool solo, media::sound& out, int32_t depth ) {
	media::sound held;
	bool any = false;
	float left = 0.0f;
	float right = 0.0f;

	if ( group.muted )
		return;

	held.rate = out.rate;
	held.channels = 2;
	held.samples.resize ( out.samples.count ( ) );

	for ( const layer& each : in.layers ) {
		if ( each.bus != group.id || mix_skips ( each, solo, depth ) )
			continue;

		mix_layer ( in, each, from, to, held, depth );
		any = true;
	}

	if ( !any )
		return;

	mix_pan ( group.volume, group.pan, left, right );

	for ( int32_t i = 0; i + 1 < out.samples.count ( ); i += 2 ) {
		out.samples [ i ] += held.samples [ i ] * left;
		out.samples [ i + 1 ] += held.samples [ i + 1 ] * right;
	}
}

void comp::mix_values ( const effect& made, const fx::kind& known, double moment, float values [ fx::param_room ] [ 4 ] ) {
	for ( int32_t i = 0; i < fx::param_room; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			values [ i ] [ c ] = 0.0f;

	for ( int32_t i = 0; i < known.param_count; i++ ) {
		values [ i ] [ 0 ] = known.params [ i ].start [ 0 ];

		for ( const property& held : made.properties )
			if ( held.name.is ( known.params [ i ].name ) )
				property_at ( held, moment, values [ i ] );

		values [ i ] [ 0 ] = base::clamp ( values [ i ] [ 0 ], known.params [ i ].low, known.params [ i ].high );
	}
}

void comp::mix_effects ( const layer& each, int32_t first, int32_t last, media::sound& voice, double start ) {
	double rate = static_cast < double > ( footage_rate );
	int32_t frames = media::sound_frames ( voice );

	for ( int32_t k = first; k < last; k++ ) {
		const effect& made = each.effects [ k ];
		fx::sound_apply apply = made.on && !made.kind.is ( "backwards" ) ? fx::sound_find ( made.kind.get ( ) ) : nullptr;
		const fx::kind* known = fx::catalog_find ( made.kind.get ( ) );
		fx::sound_memory* memory = apply && known ? new ( base::allocate ( sizeof ( fx::sound_memory ) ) ) fx::sound_memory ( ) : nullptr;

		for ( int32_t at = 0; memory && at < frames; at += 1024 ) {
			float values [ fx::param_room ] [ 4 ];
			double moment = start + static_cast < double > ( at ) / rate;

			mix_values ( made, *known, moment, values );
			apply ( *memory, voice.samples.data ( ) + at * 2, base::least ( 1024, frames - at ), footage_rate, values, moment );
		}

		if ( memory ) {
			memory->~sound_memory ( );
			base::release ( memory );
		}
	}
}

void comp::mix_reverse ( media::sound& voice, bool swap ) {
	int32_t frames = media::sound_frames ( voice );

	for ( int32_t i = 0; i < frames / 2; i++ ) {
		int32_t j = frames - 1 - i;

		for ( int32_t c = 0; c < 2; c++ ) {
			float kept = voice.samples [ i * 2 + c ];

			voice.samples [ i * 2 + c ] = voice.samples [ j * 2 + c ];
			voice.samples [ j * 2 + c ] = kept;
		}
	}

	for ( int32_t i = 0; swap && i < frames; i++ ) {
		float kept = voice.samples [ i * 2 ];

		voice.samples [ i * 2 ] = voice.samples [ i * 2 + 1 ];
		voice.samples [ i * 2 + 1 ] = kept;
	}
}

void comp::mix_layer ( const composition& in, const layer& each, double from, double to, media::sound& out, int32_t depth ) {
	double rate = static_cast < double > ( footage_rate );
	int32_t frames = media::sound_frames ( out );
	bool treated = false;
	int32_t flip = -1;

	for ( int32_t k = 0; k < each.effects.count ( ); k++ ) {
		const effect& made = each.effects [ k ];

		treated = treated || ( made.on && fx::sound_find ( made.kind.get ( ) ) );
		flip = flip < 0 && made.on && made.kind.is ( "backwards" ) ? k : flip;
	}

	if ( !treated ) {
		mix_voice ( in, each, from, to, out, depth );

		return;
	}

	double start = base::most ( base::least ( each.in_point, from ), from - 3.0 );
	int32_t lead = base::most ( static_cast < int32_t > ( ( from - start ) * rate + 0.5 ), 0 );
	media::sound voice;

	start = from - static_cast < double > ( lead ) / rate;
	voice.rate = footage_rate;
	voice.channels = 2;
	voice.samples.clear ( );
	voice.samples.resize ( ( lead + frames ) * 2 );

	if ( flip < 0 ) {
		mix_voice ( in, each, start, to, voice, depth );
		mix_effects ( each, 0, each.effects.count ( ), voice, start );
	} else {
		double mirror = each.in_point + each.out_point;
		const fx::kind* known = fx::catalog_find ( "backwards" );
		float values [ fx::param_room ] [ 4 ] = { };

		if ( known )
			mix_values ( each.effects [ flip ], *known, from, values );

		mix_voice ( in, each, mirror - to, mirror - start, voice, depth );
		mix_effects ( each, 0, flip, voice, mirror - to );
		mix_reverse ( voice, values [ 0 ] [ 0 ] >= 0.5f );
		mix_effects ( each, flip + 1, each.effects.count ( ), voice, start );
	}

	if ( mix_toned ( each ) ) {
		for ( int32_t i = 0; i < lead + frames; i++ ) {
			double moment = start + static_cast < double > ( i ) / rate;

			if ( moment < each.in_point || moment >= each.out_point ) {
				voice.samples [ i * 2 ] = 0.0f;
				voice.samples [ i * 2 + 1 ] = 0.0f;
			}
		}
	}

	for ( int32_t i = 0; i < frames * 2; i++ )
		out.samples [ i ] += voice.samples [ lead * 2 + i ];
}

void comp::mix_voice ( const composition& in, const layer& each, double from, double to, media::sound& out, int32_t depth ) {
	double rate = static_cast < double > ( footage_rate );
	int32_t frames = media::sound_frames ( out );

	for ( int32_t once = 0; once < 1; once++ ) {
		double begin = base::most ( from, each.in_point );
		double end = base::least ( to, each.out_point );
		int32_t first = base::clamp ( static_cast < int32_t > ( ( begin - from ) * rate + 0.5 ), 0, frames );
		int32_t last = base::clamp ( static_cast < int32_t > ( ( end - from ) * rate + 0.5 ), 0, frames );

		if ( last <= first )
			continue;

		bool plain = layer_time_plain ( each );
		media::sound inside;

		if ( each.kind == layer_kind::NESTED ) {
			const composition* inner = project_comp ( each.source );

			if ( !inner || inner == &in || depth >= mix_depth || !mix_heard ( *inner, depth + 1 ) )
				continue;

			if ( plain ) {
				mix_range ( *inner, begin - each.start, end - each.start, inside, depth + 1 );

				for ( int32_t i = 0; i < ( last - first ) * 2 && i < inside.samples.count ( ); i++ )
					out.samples [ first * 2 + i ] += inside.samples [ i ];

				continue;
			}

			mix_range ( *inner, 0.0, inner->duration, inside, depth + 1 );
		}

		const footage* source = each.kind == layer_kind::NESTED ? nullptr : project_footage ( each.source );

		if ( each.kind != layer_kind::NESTED && ( !source || source->audio.samples.empty ( ) ) )
			continue;

		const float* clip = source ? source->audio.samples.data ( ) : inside.samples.data ( );
		int32_t clip_frames = source ? media::sound_frames ( source->audio ) : media::sound_frames ( inside );
		double shifted = ( from - each.start ) * rate;
		int64_t shift = static_cast < int64_t > ( shifted < 0.0 ? shifted - 0.5 : shifted + 0.5 );
		float left = 0.0f;
		float right = 0.0f;

		mix_gains ( in, each, from + static_cast < double > ( first ) / rate, left, right );

		if ( !plain ) {
			double place = layer_time ( in, each, from + static_cast < double > ( first ) / rate ) * rate;

			for ( int32_t at = first; at < last; at += mix_block ) {
				int32_t count = base::least ( mix_block, last - at );
				double next_place = layer_time ( in, each, from + static_cast < double > ( at + count ) / rate ) * rate;
				float next_left = 0.0f;
				float next_right = 0.0f;

				mix_gains ( in, each, from + static_cast < double > ( at + count ) / rate, next_left, next_right );

				for ( int32_t i = 0; i < count; i++ ) {
					double along = static_cast < double > ( i ) / static_cast < double > ( count );
					double exact = place + ( next_place - place ) * along;
					int64_t index = static_cast < int64_t > ( exact < 0.0 ? exact - 1.0 : exact );
					float part = static_cast < float > ( exact - static_cast < double > ( index ) );

					if ( index < 0 || index + 1 >= clip_frames )
						continue;

					out.samples [ ( at + i ) * 2 ] += base::mix ( clip [ index * 2 ], clip [ index * 2 + 2 ], part ) * base::mix ( left, next_left, static_cast < float > ( along ) );
					out.samples [ ( at + i ) * 2 + 1 ] += base::mix ( clip [ index * 2 + 1 ], clip [ index * 2 + 3 ], part ) * base::mix ( right, next_right, static_cast < float > ( along ) );
				}

				place = next_place;
				left = next_left;
				right = next_right;
			}

			continue;
		}

		for ( int32_t at = first; at < last; at += mix_block ) {
			int32_t count = base::least ( mix_block, last - at );
			float next_left = 0.0f;
			float next_right = 0.0f;

			mix_gains ( in, each, from + static_cast < double > ( at + count ) / rate, next_left, next_right );

			for ( int32_t i = 0; i < count; i++ ) {
				int64_t index = static_cast < int64_t > ( at + i ) + shift;

				if ( index < 0 || index >= clip_frames )
					continue;

				float along = static_cast < float > ( i ) / static_cast < float > ( count );

				out.samples [ ( at + i ) * 2 ] += clip [ index * 2 ] * base::mix ( left, next_left, along );
				out.samples [ ( at + i ) * 2 + 1 ] += clip [ index * 2 + 1 ] * base::mix ( right, next_right, along );
			}

			left = next_left;
			right = next_right;
		}
	}
}