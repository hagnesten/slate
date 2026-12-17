#include "proof/sound_tool_proof/sound_tool_proof.h"
#include "proof/sound_proof/sound_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "fx/sounds/sounds.h"
#include "media/sound/wav/wav.h"
#include "comp/mix/mix.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float proof::sound_tool_peak ( const float* stereo, int32_t frames, int32_t channel ) {
	float peak = 0.0f;

	for ( int32_t i = 0; i < frames; i++ )
		peak = base::most ( peak, base::absolute ( stereo [ i * 2 + channel ] ) );

	return peak;
}

bool proof::sound_tool_values ( const char* name, const char* setting, float value, float values [ fx::param_room ] [ 4 ] ) {
	const fx::kind* known = fx::catalog_find ( name );

	for ( int32_t i = 0; i < fx::param_room; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			values [ i ] [ c ] = known && i < known->param_count ? known->params [ i ].start [ c ] : 0.0f;

	for ( int32_t i = 0; known && setting && i < known->param_count; i++ )
		if ( base::equal ( known->params [ i ].name, setting ) )
			values [ i ] [ 0 ] = value;

	return known != nullptr;
}

float proof::sound_tool_band ( const char* name, const char* setting, float value, float hertz ) {
	float values [ fx::param_room ] [ 4 ];
	fx::sound_apply apply = fx::sound_find ( name );
	fx::sound_memory memory;
	media::sound wave;

	if ( !apply || !sound_tool_values ( name, setting, value, values ) )
		return -1.0f;

	sound_tone ( wave, 48000, 2, hertz, 0.5f, 0.25f );
	apply ( memory, wave.samples.data ( ), 24000, 48000, values, 0.0 );

	return sound_tool_peak ( wave.samples.data ( ) + 12000 * 2, 12000, 0 ) / 0.25f;
}

bool proof::sound_tool_effects_shape_sound ( ) {
	bool shelved = sound_tool_band ( "bass_treble", "bass", 100.0f, 60.0f ) > 1.5f && sound_tool_band ( "bass_treble", "bass", 100.0f, 9000.0f ) < 1.25f && sound_tool_band ( "bass_treble", "bass", 100.0f, 9000.0f ) > 0.8f;

	shelved = shelved && sound_tool_band ( "bass_treble", "treble", 100.0f, 10000.0f ) > 1.5f && sound_tool_band ( "bass_treble", "treble", -100.0f, 10000.0f ) < 0.6f && sound_tool_band ( "bass_treble", "treble", 100.0f, 60.0f ) < 1.25f;

	float values [ fx::param_room ] [ 4 ];
	fx::sound_apply mixer = fx::sound_find ( "stereo_mixer" );
	fx::sound_memory memory;
	float pair [ 2 ] = { 0.5f, 0.25f };
	bool mixed = mixer && sound_tool_values ( "stereo_mixer", nullptr, 0.0f, values );

	if ( mixed ) {
		mixer ( memory, pair, 1, 48000, values, 0.0 );
		mixed = pair [ 0 ] == 0.5f && pair [ 1 ] == 0.25f;
		values [ 2 ] [ 0 ] = 100.0f;
		values [ 3 ] [ 0 ] = -100.0f;
		mixer ( memory, pair, 1, 48000, values, 0.0 );
		mixed = mixed && pair [ 0 ] == 0.25f && pair [ 1 ] == 0.5f;
		sound_tool_values ( "stereo_mixer", "invert_phase", 1.0f, values );
		mixer ( memory, pair, 1, 48000, values, 0.0 );
		mixed = mixed && pair [ 0 ] == -0.25f && pair [ 1 ] == -0.5f;
		sound_tool_values ( "stereo_mixer", "left_level", 0.0f, values );
		mixer ( memory, pair, 1, 48000, values, 0.0 );
		mixed = mixed && pair [ 0 ] == 0.0f && pair [ 1 ] == -0.5f;
	}

	fx::sound_apply beep = fx::sound_find ( "tone" );
	media::sound quiet;
	bool toned = beep && sound_tool_values ( "tone", nullptr, 0.0f, values );

	if ( toned ) {
		int32_t crossings = 0;

		sound_tone ( quiet, 48000, 2, 0.0f, 1.0f, 0.0f );
		beep ( memory, quiet.samples.data ( ), 48000, 48000, values, 0.0 );

		for ( int32_t i = 1; i < 48000; i++ )
			crossings += ( quiet.samples [ i * 2 ] >= 0.0f ) != ( quiet.samples [ i * 2 - 2 ] >= 0.0f ) ? 1 : 0;

		float peak = sound_tool_peak ( quiet.samples.data ( ), 48000, 1 );

		toned = peak > 0.19f && peak < 0.21f && crossings >= 876 && crossings <= 884;
	}

	media::sound ramp;
	base::list < uint8_t > file;
	base::writer path;
	base::writer script;
	base::writer out;

	temp_path ( "slate_proof_ramp.wav", path );
	ramp.rate = 48000;
	ramp.channels = 2;
	ramp.samples.resize ( 96000 );

	for ( int32_t i = 0; i < 48000; i++ ) {
		ramp.samples [ i * 2 ] = static_cast < float > ( i ) / 48000.0f;
		ramp.samples [ i * 2 + 1 ] = static_cast < float > ( i ) / 96000.0f;
	}

	comp::project_reset ( );

	if ( !media::wav_write ( ramp, 32, file ) || !host::write_file ( path.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	script.add ( "comp_create name=Back width=64 height=64 rate=10 duration=3\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_ramp.wav start=0" );

	bool built = actions::script_run ( script.get ( ), out ) == 0;
	float forward = sound_heard ( "Back", 0.25, 0 );

	actions::script_run ( "effect_add layer=1 effect=backwards", out );

	float reversed = sound_heard ( "Back", 0.25, 0 );
	float reversed_right = sound_heard ( "Back", 0.25, 1 );

	actions::script_run ( "effect_set layer=1 effect=1 swap_channels=1", out );

	float swapped = sound_heard ( "Back", 0.25, 0 );
	bool backward = built && base::absolute ( forward - 0.2521f ) < 0.002f && base::absolute ( reversed - 0.7479f ) < 0.002f && base::absolute ( reversed_right - 0.374f ) < 0.002f && base::absolute ( swapped - 0.374f ) < 0.002f;

	host::remove_file ( path.get ( ) );
	actions::script_run ( "comp_create name=Beep width=64 height=64 rate=10 duration=3\nlayer_add_solid name=Hum color=#000000\nlayer_set layer=Hum out=1\neffect_add layer=Hum effect=tone", out );

	const comp::composition* hum = comp::project_find ( "Beep" );
	media::sound heard;
	bool hummed = hum && comp::mix_heard ( *hum );

	if ( hum ) {
		comp::mix_range ( *hum, 0.2, 0.4, heard );
		hummed = hummed && sound_tool_peak ( heard.samples.data ( ), media::sound_frames ( heard ), 0 ) > 0.19f;
		comp::mix_range ( *hum, 1.5, 1.7, heard );
		hummed = hummed && sound_tool_peak ( heard.samples.data ( ), media::sound_frames ( heard ), 0 ) == 0.0f;
	}

	comp::project_reset ( );

	return shelved && mixed && toned && backward && hummed;
}