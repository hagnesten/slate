#include "proof/beat_proof/beat_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "media/sound/beat_grid/beat_grid.h"
#include "media/sound/wav/wav.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "actions/registry/registry.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void proof::beat_track ( media::sound& out, double tempo, double start, double seconds ) {
	int32_t rate = 48000;
	int32_t frames = static_cast < int32_t > ( seconds * rate );
	double beat = 60.0 / tempo;
	uint32_t noise = 12345u;

	out.rate = rate;
	out.channels = 2;
	out.samples.clear ( );
	out.samples.resize ( frames * 2 );

	for ( int32_t step = 0; start + step * beat / 4.0 < seconds; step++ ) {
		double at = start + step * beat / 4.0;
		int32_t first = static_cast < int32_t > ( at * rate );
		int32_t in_bar = step % 16;
		float kick = in_bar == 0 ? 0.9f : in_bar == 8 ? 0.6f : 0.0f;
		float snare = in_bar == 4 || in_bar == 12 ? 0.35f : 0.0f;

		for ( int32_t i = 0; i < rate / 4 && first + i < frames; i++ ) {
			float t = static_cast < float > ( i ) / static_cast < float > ( rate );
			float phase = 6.2831853f * ( 50.0f * t + 1.4f * ( 1.0f - base::exponent ( -t / 0.02f ) ) * 70.0f * 0.02f );
			float value = kick * base::sine ( phase ) * base::exponent ( -t / 0.06f );

			noise = noise * 1664525u + 1013904223u;

			float grain = static_cast < float > ( noise >> 8 ) / 8388608.0f - 1.0f;

			value += snare * grain * base::exponent ( -t / 0.05f );
			value += 0.08f * grain * base::exponent ( -t / 0.008f ) * ( i % 2 == 0 ? 1.0f : -1.0f );
			out.samples [ ( first + i ) * 2 ] += value;
			out.samples [ ( first + i ) * 2 + 1 ] += value;
		}
	}
}

bool proof::beat_grid_reads_known_tempos ( ) {
	const double tempos [ 5 ] = { 87.5, 97.9, 128.0, 140.0, 97.9 };
	const double starts [ 5 ] = { 0.137, 0.137, 0.25, 0.05, 0.9 };

	for ( int32_t k = 0; k < 5; k++ ) {
		media::sound track;
		media::beat_grid grid;
		double beat = 60.0 / tempos [ k ];
		double expected = starts [ k ];
		int32_t back = 0;

		beat_track ( track, tempos [ k ], starts [ k ], 14.0 );

		while ( expected - beat >= -0.0005 ) {
			expected -= beat;
			back++;
		}

		if ( !media::beat_grid_find ( track, grid ) )
			return false;

		bool tempo = base::absolute ( static_cast < float > ( grid.tempo - tempos [ k ] ) ) < 0.05f;
		bool phase = base::absolute ( static_cast < float > ( grid.first - expected ) ) < 0.005f;
		bool down = grid.downbeat == back % 4;

		if ( !tempo || !phase || !down )
			return false;
	}

	return true;
}

bool proof::beat_tools_cut_snap_and_keep ( ) {
	media::sound track;
	base::list < uint8_t > file;
	base::writer sound_path;
	base::writer project_path;
	base::writer script;
	base::writer out;
	base::json args;
	base::json result;
	base::writer error;

	temp_path ( "slate_proof_groove.wav", sound_path );
	temp_path ( "slate_proof_groove.slate", project_path );
	beat_track ( track, 97.9, 0.137, 12.0 );

	if ( !media::wav_write ( track, 16, file ) || !host::write_file ( sound_path.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	comp::project_reset ( );
	script.add ( "comp_create name=Groove width=64 height=64 rate=60 duration=12\nfootage_import path=\"" ).add ( sound_path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_groove.wav\nlayer_add_solid name=Clip color=#ff0000 width=64 height=64" );

	bool built = actions::script_run ( script.get ( ), out ) == 0;
	bool refused = actions::script_run ( "beat_snap layer=Clip", out ) != 0;
	bool found = built && actions::script_run ( "beat_grid markers=bars", out ) == 0;
	comp::composition* groove = comp::project_find ( "Groove" );
	double beat = groove ? 60.0 / groove->grid.tempo : 0.0;
	bool tempo = groove && base::absolute ( static_cast < float > ( groove->grid.tempo - 97.9 ) ) < 0.15f && groove->markers.count ( ) >= 4;
	bool cut = found && actions::script_run ( "beat_cut layer=Clip every=2", out ) == 0;
	bool on_grid = groove && groove->layers.count ( ) > 4;

	for ( int32_t i = 0; groove && on_grid && i < groove->layers.count ( ); i++ ) {
		const comp::layer& each = groove->layers [ i ];

		if ( !base::starts ( each.name.get ( ), "Clip" ) || each.in_point <= 0.0 )
			continue;

		double beats = ( each.in_point - groove->grid.first ) / beat;
		double nearest = static_cast < double > ( base::round ( static_cast < float > ( beats ) ) );

		on_grid = base::absolute ( static_cast < float > ( beats - nearest ) ) < 0.001f && static_cast < int32_t > ( nearest - groove->grid.downbeat ) % 2 == 0;
	}

	bool snapped = actions::script_run ( "layer_add_solid name=Loose color=#00ff00 width=64 height=64\nlayer_set layer=Loose in=1.0 out=3.3\nbeat_snap layer=Loose", out ) == 0;
	const comp::layer* loose = groove ? comp::composition_find ( *groove, "Loose" ) : nullptr;
	bool snap_ok = snapped && loose && base::absolute ( static_cast < float > ( loose->in_point - ( groove->grid.first + beat * base::round ( static_cast < float > ( ( 1.0 - groove->grid.first ) / beat ) ) ) ) ) < 0.0005f;
	bool bad = actions::script_run ( "beat_snap layer=Loose division=3", out ) != 0 && actions::script_run ( "beat_cut layer=Loose every=0", out ) != 0 && actions::script_run ( "beat_grid markers=sometimes", out ) != 0;

	base::json_put ( args, "count", 4.0 );

	bool accents = actions::registry_call ( "beat_accents", args, result, error );
	const base::json* listed = base::json_find ( result, "accents" );

	accents = accents && listed && listed->items.count ( ) == 4;
	script.clear ( );
	script.add ( "project_save path=\"" ).add ( project_path.get ( ) ).add ( "\"" );

	double kept_tempo = groove ? groove->grid.tempo : 0.0;
	bool saved = actions::script_run ( script.get ( ), out ) == 0;

	comp::project_reset ( );

	bool loaded = saved && comp::project_load ( project_path.get ( ) );
	comp::composition* back = comp::project_find ( "Groove" );
	bool kept = loaded && back && back->grid.tempo == kept_tempo;

	host::remove_file ( sound_path.get ( ) );
	host::remove_file ( project_path.get ( ) );
	comp::project_reset ( );

	return built && refused && found && tempo && cut && on_grid && snap_ok && bad && accents && kept;
}