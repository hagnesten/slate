#include "proof/sound_proof/sound_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "media/sound/wav/wav.h"
#include "comp/mix/mix.h"
#include "templates/library/library.h"
#include "templates/custom/custom.h"
#include "media/sound/listen/listen.h"
#include "fx/voices/voices.h"
#include "fx/sounds/sounds.h"
#include "media/color/cube/cube.h"
#include "proof/fx_proof/fx_proof.h"
#include "draw/path/path.h"
#include "media/text/captions/captions.h"
#include "workbench/playback/playback.h"
#include "output/queue/queue.h"
#include "host/speaker/speaker.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void proof::sound_tone ( media::sound& out, int32_t rate, int32_t channels, float hertz, float seconds, float level ) {
	int32_t frames = static_cast < int32_t > ( static_cast < float > ( rate ) * seconds + 0.5f );

	out.rate = rate;
	out.channels = channels;
	out.samples.clear ( );
	out.samples.resize ( frames * channels );

	for ( int32_t i = 0; i < frames; i++ ) {
		double turns = static_cast < double > ( i ) * static_cast < double > ( hertz ) / static_cast < double > ( rate );
		float value = hertz > 0.0f ? level * base::sine ( static_cast < float > ( turns - static_cast < double > ( static_cast < int64_t > ( turns ) ) ) * 2.0f * base::pi ) : level;

		for ( int32_t c = 0; c < channels; c++ )
			out.samples [ i * channels + c ] = c == 0 ? value : value * 0.5f;
	}
}

float proof::sound_heard ( const char* name, double time, int32_t channel ) {
	const comp::composition* in = comp::project_find ( name );
	media::sound mixed;

	if ( !in )
		return -100.0f;

	comp::mix_range ( *in, time, time + 0.01, mixed );

	return mixed.samples.count ( ) > 200 ? mixed.samples [ 100 * 2 + channel ] : -100.0f;
}

bool proof::wav_round_trips ( ) {
	media::sound made;
	media::sound read;
	base::list < uint8_t > file;
	bool fine = true;
	const int32_t depths [ 3 ] = { 16, 24, 32 };
	const float limits [ 3 ] = { 0.0001f, 0.000001f, 0.0f };

	sound_tone ( made, 44100, 2, 440.0f, 0.1f, 0.8f );

	for ( int32_t round = 0; round < 3 && fine; round++ ) {
		fine = media::wav_write ( made, depths [ round ], file ) && media::wav_is ( file.data ( ), file.count ( ) ) && file.count ( ) == 44 + made.samples.count ( ) * depths [ round ] / 8;
		fine = fine && media::wav_read ( file.data ( ), file.count ( ), read ) && read.rate == 44100 && read.channels == 2 && read.samples.count ( ) == made.samples.count ( );

		for ( int32_t i = 0; fine && i < made.samples.count ( ); i++ )
			fine = base::absolute ( read.samples [ i ] - made.samples [ i ] ) <= limits [ round ];
	}

	const uint8_t small [ 48 ] = { 'R', 'I', 'F', 'F', 40, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 1, 0, 0x40, 0x1F, 0, 0, 0x40, 0x1F, 0, 0, 1, 0, 8, 0, 'd', 'a', 't', 'a', 4, 0, 0, 0, 0, 128, 255, 192 };
	media::sound paired;
	bool bytes = media::wav_read ( small, 48, read ) && read.rate == 8000 && read.channels == 1 && read.samples.count ( ) == 4 && read.samples [ 0 ] == -1.0f && read.samples [ 1 ] == 0.0f && read.samples [ 3 ] == 0.5f;

	media::sound_stereo ( read, paired );

	bool doubled = paired.channels == 2 && paired.samples.count ( ) == 8 && paired.samples [ 6 ] == 0.5f && paired.samples [ 7 ] == 0.5f && media::sound_length ( paired ) == 0.0005;
	bool refused = !media::wav_read ( small, 30, read ) && !media::wav_write ( made, 12, file ) && !media::wav_is ( small + 1, 47 );

	return fine && bytes && doubled && refused;
}

bool proof::resampling_keeps_tones ( ) {
	media::sound low;
	media::sound raised;
	media::sound high;
	media::sound halved;
	media::sound same;
	float worst = 0.0f;

	sound_tone ( low, 44100, 1, 1000.0f, 0.2f, 0.5f );
	media::sound_resample ( low, 48000, raised );

	for ( int32_t i = 2000; i < 7000; i++ ) {
		double turns = static_cast < double > ( i ) * 1000.0 / 48000.0;
		float ideal = 0.5f * base::sine ( static_cast < float > ( turns - static_cast < double > ( static_cast < int64_t > ( turns ) ) ) * 2.0f * base::pi );

		worst = base::most ( worst, base::absolute ( raised.samples [ i ] - ideal ) );
	}

	bool exact = raised.rate == 48000 && media::sound_frames ( raised ) == 9600 && worst < 0.003f;

	sound_tone ( high, 96000, 1, 30000.0f, 0.1f, 0.5f );
	media::sound_resample ( high, 48000, halved );

	bool removed = media::sound_frames ( halved ) == 4800 && media::sound_measure ( halved, 500, 4300 ).peak < 0.01f;

	sound_tone ( high, 96000, 2, 2000.0f, 0.1f, 0.5f );
	media::sound_resample ( high, 48000, halved );

	media::sound_level kept = media::sound_measure ( halved, 500, 4300 );
	bool passed = kept.peak_left > 0.49f && kept.peak_left < 0.51f && kept.peak_right > 0.24f && kept.peak_right < 0.26f && kept.average > 0.27f && kept.average < 0.29f;

	media::sound_resample ( low, 44100, same );

	bool untouched = same.samples.count ( ) == low.samples.count ( ) && same.samples [ 500 ] == low.samples [ 500 ];
	bool scales = base::absolute ( media::sound_decibels ( 0.5f ) + 6.0206f ) < 0.001f && base::absolute ( media::sound_gain ( -20.0f ) - 0.1f ) < 0.0001f && media::sound_gain ( -200.0f ) == 0.0f;

	return exact && removed && passed && untouched && scales;
}

bool proof::audio_layers_mix_into_sound ( ) {
	media::sound made;
	base::list < uint8_t > file;
	base::writer path;
	base::writer script;
	base::writer out;
	draw::canvas frame;

	temp_path ( "slate_proof_tone.wav", path );
	sound_tone ( made, 48000, 2, 0.0f, 1.0f, 0.5f );
	comp::project_reset ( );

	if ( !media::wav_write ( made, 32, file ) || !host::write_file ( path.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	script.add ( "comp_create name=Mix width=64 height=64 rate=10 duration=3\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_tone.wav start=1" );

	bool built = actions::script_run ( script.get ( ), out ) == 0 && base::find ( out.get ( ), "\"kind\":\"sound\"" ) >= 0 && base::find ( out.get ( ), "\"seconds\":1" ) >= 0;
	comp::composition* mix = comp::project_find ( "Mix" );

	host::remove_file ( path.get ( ) );

	if ( !built || !mix || mix->layers.count ( ) != 1 )
		return false;

	const comp::layer& sound = mix->layers [ 0 ];
	bool placed = sound.kind == comp::layer_kind::AUDIO && sound.in_point == 1.0 && sound.out_point == 2.0 && comp::layer_property ( sound, "volume" ) && comp::mix_heard ( *mix );
	bool timed = sound_heard ( "Mix", 0.5, 0 ) == 0.0f && sound_heard ( "Mix", 1.5, 0 ) == 0.5f && sound_heard ( "Mix", 1.5, 1 ) == 0.25f && sound_heard ( "Mix", 2.5, 0 ) == 0.0f;

	comp::compose_frame ( *mix, 1.5, frame );

	bool unseen = frame.width == 64 && frame.rgba [ 3 ] == 1.0f && frame.rgba [ 0 ] == mix->background [ 0 ];

	actions::script_run ( "property_set property=volume value=-6.0206", out );

	bool quieter = base::absolute ( sound_heard ( "Mix", 1.5, 0 ) - 0.25f ) < 0.0005f && base::absolute ( sound_heard ( "Mix", 1.5, 1 ) - 0.125f ) < 0.0005f;

	actions::script_run ( "property_set property=pan value=100", out );

	bool panned = sound_heard ( "Mix", 1.5, 0 ) == 0.0f && base::absolute ( sound_heard ( "Mix", 1.5, 1 ) - 0.125f ) < 0.0005f;

	actions::script_run ( "property_set property=pan value=0\nproperty_set property=volume value=0\nlayer_set shown=false", out );

	bool muted = sound_heard ( "Mix", 1.5, 0 ) == 0.0f;

	actions::script_run ( "layer_set shown=true\ncomp_create name=Outer width=64 height=64 duration=4\nlayer_add_comp source=Mix\nlayer_set start=0.5 out=3.5", out );

	bool nested = sound_heard ( "Outer", 1.25, 0 ) == 0.0f && sound_heard ( "Outer", 2.25, 0 ) == 0.5f && sound_heard ( "Outer", 2.75, 0 ) == 0.0f;

	actions::script_run ( "comp_open comp=Mix\nlayer_select layer=1\nkey_add property=volume time=1 value=0\nkey_add property=volume time=2 value=-40", out );

	float early = sound_heard ( "Mix", 1.02, 0 );
	float middle = sound_heard ( "Mix", 1.5, 0 );
	float late = sound_heard ( "Mix", 1.95, 0 );
	bool faded = early > 0.4f && early < 0.5f && middle > 0.045f && middle < 0.055f && late > 0.005f && late < 0.007f;

	out.clear ( );

	int32_t measured = actions::script_run ( "audio_level from=1 to=1.1\naudio_level from=0 to=0.5", out );
	bool levels = measured == 0 && base::find ( out.get ( ), "\"silent\":false" ) >= 0 && base::find ( out.get ( ), "\"silent\":true" ) >= 0 && base::find ( out.get ( ), "\"clipping\":false" ) >= 0;
	int32_t refused = actions::script_run ( "audio_export path=x.mp3\naudio_export path=x.wav bits=12\naudio_level from=5 to=1", out );

	workbench::playback_set ( true );
	workbench::playback_step ( 50.0 );
	workbench::playback_step ( 50.1 );

	bool quiet = workbench::playback_now.playing && !host::speaker_now.device && !host::speaker_now.allowed && workbench::playback_now.fed < 0.0;

	workbench::playback_set ( false );
	comp::project_reset ( );

	return placed && timed && unseen && quieter && panned && muted && nested && faded && levels && refused == 3 && quiet;
}

bool proof::dot_at ( const char* name, double time, int32_t x ) {
	const comp::composition* in = comp::project_find ( name );
	draw::canvas frame;

	if ( !in )
		return false;

	comp::compose_frame ( *in, time, frame );

	uint32_t here = draw::canvas_pixel ( frame, x, 32 );
	uint32_t away = draw::canvas_pixel ( frame, x > 48 ? x - 30 : x + 30, 32 );

	return ( ( here >> 16 ) & 255 ) > 200 && ( ( here >> 8 ) & 255 ) < 60 && ( ( away >> 16 ) & 255 ) < 60;
}

bool proof::layers_stretch_reverse_and_remap ( ) {
	media::sound ramp;
	base::list < uint8_t > file;
	base::writer path;
	base::writer saved;
	base::writer script;
	base::writer out;

	temp_path ( "slate_proof_ramp.wav", path );
	temp_path ( "slate_proof_time.slate", saved );
	ramp.rate = 48000;
	ramp.channels = 2;
	ramp.samples.resize ( 96000 );

	for ( int32_t i = 0; i < 48000; i++ ) {
		ramp.samples [ i * 2 ] = static_cast < float > ( i ) / 48000.0f;
		ramp.samples [ i * 2 + 1 ] = 0.5f;
	}

	comp::project_reset ( );

	if ( !media::wav_write ( ramp, 32, file ) || !host::write_file ( path.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	script.add ( "comp_create name=Src width=96 height=64 rate=10 duration=1\nlayer_add_solid name=Dot color=#ff0000 width=20 height=20\nkey_add property=position time=0 value=10,32\nkey_add property=position time=1 value=86,32\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_ramp.wav\ncomp_create name=Top width=96 height=64 rate=10 duration=4\nlayer_add_comp source=Src" );

	if ( actions::script_run ( script.get ( ), out ) != 0 ) {
		host::remove_file ( path.get ( ) );

		return false;
	}

	bool plain = dot_at ( "Top", 0.5, 48 ) && base::absolute ( sound_heard ( "Top", 0.5, 0 ) - 0.5f ) < 0.01f;

	actions::script_run ( "layer_stretch stretch=200", out );

	comp::composition* top = comp::project_find ( "Top" );
	bool slowed = top->layers [ 0 ].out_point == 2.0 && dot_at ( "Top", 1.0, 48 ) && dot_at ( "Top", 1.5, 67 ) && base::absolute ( sound_heard ( "Top", 1.0, 0 ) - 0.5f ) < 0.01f && base::absolute ( sound_heard ( "Top", 0.5, 0 ) - 0.25f ) < 0.01f && base::absolute ( sound_heard ( "Top", 0.5, 1 ) - 0.5f ) < 0.001f;

	actions::script_run ( "layer_reverse", out );

	bool backward = dot_at ( "Top", 0.2, 78 ) && base::absolute ( sound_heard ( "Top", 0.5, 0 ) - 0.75f ) < 0.01f;

	script.clear ( );
	script.add ( "project_save path=\"" ).add ( saved.get ( ) ).add ( "\"\nproject_new\nproject_open path=\"" ).add ( saved.get ( ) ).add ( "\"" );

	bool reopened = actions::script_run ( script.get ( ), out ) == 0;

	top = comp::project_find ( "Top" );
	host::remove_file ( saved.get ( ) );
	host::remove_file ( path.get ( ) );

	bool kept = reopened && top && top->layers.count ( ) == 1 && top->layers [ 0 ].stretch == 200.0 && top->layers [ 0 ].reversed;

	actions::script_run ( "comp_open comp=Top\nlayer_select layer=1\nlayer_reverse on=false\nlayer_stretch stretch=100\nlayer_freeze time=0.25", out );

	bool frozen = dot_at ( "Top", 0.05, 29 ) && dot_at ( "Top", 0.9, 29 );

	actions::script_run ( "layer_remap on=false\nlayer_remap on=true", out );

	bool same = dot_at ( "Top", 0.5, 48 ) && base::find ( out.get ( ), "\"remapped\":true" ) >= 0;

	actions::script_run ( "key_add property=time_remap time=0.5 value=1", out );

	bool keyed = dot_at ( "Top", 0.25, 48 ) && base::absolute ( sound_heard ( "Top", 0.25, 0 ) - 0.5f ) < 0.02f;
	int32_t refused = actions::script_run ( "layer_stretch stretch=0\ncomp_open comp=Src\nlayer_reverse layer=Dot\nlayer_freeze layer=Dot\nlayer_remap layer=Dot on=true", out );

	comp::project_reset ( );

	return plain && slowed && backward && kept && frozen && same && keyed && refused == 4;
}

void proof::voice_tone ( media::sound& out, float pitch, float level ) {
	out.rate = 48000;
	out.channels = 2;
	out.samples.resize ( 48000 * 2 );

	for ( int32_t i = 0; i < 48000; i++ ) {
		float turns = static_cast < float > ( i ) * pitch / 48000.0f;

		out.samples [ i * 2 ] = out.samples [ i * 2 + 1 ] = base::sine ( ( turns - base::floor ( turns ) ) * base::pi * 2.0f ) * level;
	}
}

float proof::voice_run ( const char* name, int32_t setting, float value, media::sound& io ) {
	const fx::kind* known = fx::catalog_find ( name );
	fx::sound_apply apply = fx::sound_find ( name );
	fx::sound_memory memory;
	float values [ fx::param_room ] [ 4 ] = { };
	float peak = 0.0f;

	if ( !known || !apply )
		return -1.0f;

	for ( int32_t i = 0; i < known->param_count; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			values [ i ] [ c ] = known->params [ i ].start [ c ];

	if ( setting >= 0 )
		values [ setting ] [ 0 ] = value;

	apply ( memory, io.samples.data ( ), media::sound_frames ( io ), io.rate, values, 0.0 );

	for ( int32_t i = io.samples.count ( ) / 2; i < io.samples.count ( ); i++ )
		peak = base::most ( peak, base::absolute ( io.samples [ i ] ) );

	return peak;
}

bool proof::more_audio_effects_shape_sound ( ) {
	const char* const moving [ 9 ] = { "chorus", "flanger", "phaser", "bit_crusher", "pitch_shift", "telephone", "auto_pan", "ring_modulator", "vibrato" };
	media::sound tone;
	media::sound kept;
	bool sound_ok = true;

	fx::catalog_fill ( );

	for ( const char* name : moving ) {
		float gap = 0.0f;

		voice_tone ( tone, 440.0f, 0.5f );
		kept = tone;

		float peak = voice_run ( name, -1, 0.0f, tone );

		for ( int32_t i = 0; i < tone.samples.count ( ); i++ )
			gap += base::absolute ( tone.samples [ i ] - kept.samples [ i ] );

		sound_ok = sound_ok && peak > 0.05f && peak < 2.0f && gap > 100.0f;
	}

	voice_tone ( tone, 1000.0f, 0.1f );

	float lifted = voice_run ( "equalizer", 1, 12.0f, tone );

	voice_tone ( tone, 100.0f, 0.1f );

	float spared = voice_run ( "equalizer", 1, 12.0f, tone );
	bool tuned = lifted > 0.35f && lifted < 0.45f && spared > 0.09f && spared < 0.115f;

	voice_tone ( tone, 440.0f, 0.001f );

	float hushed = voice_run ( "noise_gate", -1, 0.0f, tone );

	voice_tone ( tone, 440.0f, 0.5f );

	float passed = voice_run ( "noise_gate", -1, 0.0f, tone );
	bool gated = hushed >= 0.0f && hushed < 0.0002f && passed > 0.45f;

	voice_tone ( tone, 440.0f, 0.9f );

	float capped = voice_run ( "limiter", 0, -6.0f, tone );
	bool held = capped > 0.4f && capped < 0.51f;

	voice_tone ( tone, 440.0f, 0.5f );
	voice_run ( "pitch_shift", 0, 12.0f, tone );

	int32_t crossings = 0;

	for ( int32_t i = 24000; i + 1 < 48000; i++ )
		crossings += ( tone.samples [ i * 2 ] < 0.0f ) != ( tone.samples [ i * 2 + 2 ] < 0.0f ) ? 1 : 0;

	bool raised = crossings > 780 && crossings < 980;

	voice_tone ( tone, 60.0f, 0.1f );

	float deep = voice_run ( "bass_boost", -1, 0.0f, tone );

	voice_tone ( tone, 2000.0f, 0.1f );

	float thin = voice_run ( "bass_boost", -1, 0.0f, tone );
	bool boosted = deep > 0.17f && deep < 0.21f && thin > 0.095f && thin < 0.105f;

	voice_tone ( tone, 440.0f, 0.5f );
	voice_run ( "bit_crusher", 0, 2.0f, tone );

	bool stepped = true;

	for ( int32_t i = 0; i < tone.samples.count ( ); i += 97 )
		stepped = stepped && base::absolute ( tone.samples [ i ] * 2.0f - base::round ( tone.samples [ i ] * 2.0f ) ) < 0.001f;

	return sound_ok && tuned && gated && held && raised && boosted && stepped;
}

bool proof::insert_and_overwrite_place_clips ( ) {
	media::sound tone;
	base::list < uint8_t > file;
	base::writer path;
	base::writer script;
	base::writer out;

	voice_tone ( tone, 440.0f, 0.5f );
	temp_path ( "slate_proof_clip.wav", path );
	comp::project_reset ( );

	if ( !media::wav_write ( tone, 16, file ) || !host::write_file ( path.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	script.add ( "comp_create name=Cut width=64 height=64 rate=10 duration=4\nlayer_add_solid name=Back\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_clip.wav\nlayer_rename name=First\nlayer_add_footage footage=slate_proof_clip.wav\nlayer_rename name=Second\nlayer_slide by=1\nedit_insert footage=slate_proof_clip.wav time=0.5 seconds=0.4" );

	bool ran = actions::script_run ( script.get ( ), out ) == 0;
	comp::composition* cut = comp::project_find ( "Cut" );

	host::remove_file ( path.get ( ) );

	if ( !ran || !cut )
		return false;

	const comp::layer* back = comp::composition_find ( *cut, "Back" );
	const comp::layer* first = comp::composition_find ( *cut, "First" );
	const comp::layer* rest = comp::composition_find ( *cut, "First 2" );
	const comp::layer* second = comp::composition_find ( *cut, "Second" );
	const comp::layer* fresh = &cut->layers [ 0 ];
	bool inserted = cut->layers.count ( ) == 5 && cut->duration == 4.4 && back && back->out_point == 4.4 && first && first->out_point == 0.5 && rest && base::absolute ( static_cast < float > ( rest->in_point - 0.9 ) ) < 0.0001f && base::absolute ( static_cast < float > ( rest->out_point - 1.4 ) ) < 0.0001f && base::absolute ( static_cast < float > ( rest->start - 0.4 ) ) < 0.0001f && second && base::absolute ( static_cast < float > ( second->in_point - 1.4 ) ) < 0.0001f && fresh->in_point == 0.5 && base::absolute ( static_cast < float > ( fresh->out_point - 0.9 ) ) < 0.0001f;

	actions::script_run ( "edit_overwrite footage=slate_proof_clip.wav time=1.2 seconds=0.5", out );
	back = comp::composition_find ( *cut, "Back" );
	rest = comp::composition_find ( *cut, "First 2" );
	second = comp::composition_find ( *cut, "Second" );

	bool placed = cut->layers.count ( ) == 6 && cut->duration == 4.4 && back && back->out_point == 4.4 && rest && base::absolute ( static_cast < float > ( rest->out_point - 1.2 ) ) < 0.0001f && second && base::absolute ( static_cast < float > ( second->in_point - 1.7 ) ) < 0.0001f && base::absolute ( static_cast < float > ( second->out_point - 2.4 ) ) < 0.0001f && base::absolute ( static_cast < float > ( cut->layers [ 0 ].in_point - 1.2 ) ) < 0.0001f;

	actions::script_run ( "edit_overwrite footage=slate_proof_clip.wav time=0 seconds=1.2", out );

	bool swallowed = cut->layers.count ( ) == 4 && !comp::composition_find ( *cut, "First" ) && !comp::composition_find ( *cut, "First 2" ) && comp::composition_find ( *cut, "Second" ) && comp::composition_find ( *cut, "Back" );
	int32_t refused = actions::script_run ( "edit_insert footage=nothing\nedit_insert footage=slate_proof_clip.wav time=99\nedit_overwrite footage=slate_proof_clip.wav seconds=0", out );

	comp::project_reset ( );

	return inserted && placed && swallowed && refused == 3;
}

bool proof::tidy_tools_arrange_and_key ( ) {
	base::writer out;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Tidy width=400 height=200 rate=10 duration=10\nlayer_add_solid name=A width=40 height=20\nproperty_set property=position value=50,50\nlayer_add_solid name=B width=40 height=20\nproperty_set property=position value=90,120\nlayer_add_solid name=C width=40 height=20\nproperty_set property=position value=350,60", out ) == 0;
	comp::composition* tidy = comp::project_find ( "Tidy" );

	if ( !built || !tidy )
		return false;

	actions::script_run ( "layer_distribute\nlayer_align layer=A edge=left\nlayer_align layer=A edge=bottom\nlayer_rename layer=C name=Last\nlayer_flip layer=Last\nlayer_solo_only layer=B", out );

	comp::layer* a = comp::composition_find ( *tidy, "A" );
	comp::layer* b = comp::composition_find ( *tidy, "B" );
	comp::layer* last = comp::composition_find ( *tidy, "Last" );
	bool arranged = a && b && last && comp::layer_property ( *b, "position" )->value [ 0 ] == 200.0f && comp::layer_property ( *b, "position" )->value [ 1 ] == 120.0f && comp::layer_property ( *a, "position" )->value [ 0 ] == 20.0f && comp::layer_property ( *a, "position" )->value [ 1 ] == 190.0f && comp::layer_property ( *last, "scale" )->value [ 0 ] == -100.0f && b->solo && !a->solo;

	actions::script_run ( "layer_solo_only layer=B\nlayer_set layer=A locked=true\nlayer_unlock_all\nlayer_select layer=A\nlayer_select_step to=previous", out );

	bool stepped = !b->solo && !a->locked && comp::project_now.selected == b->id;

	actions::script_run ( "key_add layer=B property=position time=1.03 value=0,0\nkey_add layer=B property=position time=2 value=100,0\nkey_snap layer=B\nkey_copy layer=B property=position\nkey_paste layer=A property=position time=5\nkey_repeat layer=B property=position times=2\nkey_wiggle layer=Last property=opacity amount=10 per_second=2 from=0 to=2 seed=3", out );

	const comp::property* a_place = comp::layer_property ( *a, "position" );
	const comp::property* b_place = comp::layer_property ( *b, "position" );
	const comp::property* fade = comp::layer_property ( *last, "opacity" );
	bool keyed = b_place->keys.count ( ) == 4 && b_place->keys [ 0 ].time == 1.0 && b_place->keys [ 3 ].time == 4.0 && b_place->keys [ 3 ].value [ 0 ] == 100.0f && a_place->keys.count ( ) == 2 && a_place->keys [ 0 ].time == 5.0 && a_place->keys [ 1 ].time == 6.0 && a_place->keys [ 1 ].value [ 0 ] == 100.0f && fade->keys.count ( ) == 5 && fade->keys [ 1 ].value [ 0 ] != fade->keys [ 2 ].value [ 0 ] && base::absolute ( fade->keys [ 1 ].value [ 0 ] - 100.0f ) <= 10.0f;

	actions::script_run ( "expression_set layer=Last property=rotation expression=\"time * 10\"\nlayer_set layer=Last in=0 out=1\nexpression_bake layer=Last property=rotation\nmarker_add time=3 text=Here\nmarker_add time=1\nmarker_move from=3 to=0.5", out );

	const comp::property* turn = comp::layer_property ( *last, "rotation" );
	bool baked = turn && turn->expression.empty ( ) && turn->keys.count ( ) == 11 && base::absolute ( turn->keys [ 5 ].value [ 0 ] - 5.0f ) < 0.001f && tidy->markers.count ( ) == 2 && tidy->markers [ 0 ].time == 0.5 && tidy->markers [ 0 ].words.is ( "Here" );

	actions::script_run ( "layer_reset layer=A\nlayer_fill_time layer=Last\ncomp_resize width=600 height=200\nlayer_reverse_order", out );
	a = comp::composition_find ( *tidy, "A" );
	b = comp::composition_find ( *tidy, "B" );
	last = comp::composition_find ( *tidy, "Last" );

	bool reset = a && comp::layer_property ( *a, "position" )->keys.empty ( ) && comp::layer_property ( *a, "position" )->value [ 0 ] == 300.0f && last->out_point == 10.0 && tidy->width == 600 && comp::layer_property ( *b, "position" )->keys [ 0 ].value [ 0 ] == 100.0f && tidy->layers [ 0 ].name.is ( "A" );

	actions::script_run ( "layer_set layer=B in=2 out=6\nlayer_set layer=A in=0 out=1\nlayer_set layer=Last in=7 out=8\ncomp_trim from=1.5 to=6.5", out );
	b = comp::composition_find ( *tidy, "B" );

	bool trimmed = tidy->duration == 5.0 && tidy->layers.count ( ) == 1 && b && b->in_point == 0.5 && b->out_point == 4.5 && comp::layer_property ( *b, "position" )->keys [ 1 ].time == 0.5 && tidy->markers.empty ( );

	actions::script_run ( "comp_fit", out );

	bool fitted = tidy->duration == 4.5;
	int32_t refused = actions::script_run ( "layer_align edge=sideways\nlayer_distribute\nlayer_rename name=\"\"\nkey_copy property=scale\nkey_paste property=opacity\nexpression_bake property=opacity\nmarker_move from=9 to=1\ncomp_trim from=3 to=2\nkey_repeat property=opacity", out );

	comp::project_reset ( );

	return arranged && stepped && keyed && baked && reset && trimmed && fitted && refused == 9;
}

bool proof::keyframe_assistants_shape_motion ( ) {
	base::writer out;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Assist width=400 height=200 rate=10 duration=10\nlayer_add_solid name=Box width=40 height=20\nkey_add property=position time=2.5 value=9,9\nkey_add property=position time=6 value=300,100", out ) == 0;
	comp::composition* assist = comp::project_find ( "Assist" );
	comp::layer* box = assist ? comp::composition_find ( *assist, "Box" ) : nullptr;

	if ( !built || !box )
		return false;

	actions::script_run ( "motion_sketch points=\"0,0,0; 100,40,0.5; 50,80,1; 200,10,1.5\" start=1 speed=0.5", out );
	box = comp::composition_find ( *assist, "Box" );

	const comp::property* place = comp::layer_property ( *box, "position" );
	bool sketched = place->keys.count ( ) == 5 && place->keys [ 1 ].time == 2.0 && place->keys [ 1 ].value [ 0 ] == 100.0f && place->keys [ 1 ].value [ 1 ] == 40.0f && place->keys [ 3 ].time == 4.0 && place->keys [ 4 ].value [ 0 ] == 300.0f;

	actions::script_run ( "key_add property=opacity time=0 value=0\nkey_add property=opacity time=1 value=100\nkey_add property=opacity time=2 value=0\nkey_add property=opacity time=3 value=100\nkey_add property=opacity time=4 value=0\nkey_smooth property=opacity strength=0.5 tolerance=1", out );
	box = comp::composition_find ( *assist, "Box" );

	const comp::property* fade = comp::layer_property ( *box, "opacity" );
	bool smoothed = fade->keys.count ( ) == 4 && fade->keys [ 1 ].value [ 0 ] == 50.0f && fade->keys [ 2 ].time == 3.0 && fade->keys [ 2 ].value [ 0 ] == 50.0f && fade->keys [ 3 ].value [ 0 ] == 0.0f;

	actions::script_run ( "key_add property=scale time=0 value=10,10\nkey_add property=scale time=2 value=1000,1000\nkey_exponential property=scale", out );
	box = comp::composition_find ( *assist, "Box" );

	const comp::property* size = comp::layer_property ( *box, "scale" );
	bool grown = size->keys.count ( ) == 21 && base::absolute ( size->keys [ 10 ].value [ 0 ] - 100.0f ) < 0.05f && base::absolute ( size->keys [ 5 ].value [ 1 ] - 31.6228f ) < 0.05f && size->keys [ 20 ].value [ 0 ] == 1000.0f;
	int32_t refused = actions::script_run ( "key_smooth property=rotation\nkey_add property=rotation time=0 value=0\nkey_add property=rotation time=1 value=5\nkey_exponential property=rotation\nmotion_sketch points=\"0,0,1; 5,5,0.5\"\nmotion_sketch points=\"0,0,0\"\nmotion_sketch points=\"0,0,0; 1,1,30\"", out );

	comp::project_reset ( );

	return sketched && smoothed && grown && refused == 5;
}

float proof::denoise_tone ( const base::list < float >& stereo, int32_t from, int32_t count, float& rest ) {
	double sine_sum = 0.0;
	double cosine_sum = 0.0;
	double power = 0.0;

	for ( int32_t i = 0; i < count; i++ ) {
		float sample = stereo [ ( from + i ) * 2 ];
		float angle = 2.0f * base::pi * 440.0f * static_cast < float > ( i ) / 48000.0f;

		sine_sum += static_cast < double > ( sample * base::sine ( angle ) );
		cosine_sum += static_cast < double > ( sample * base::cosine ( angle ) );
		power += static_cast < double > ( sample * sample );
	}

	float a = static_cast < float > ( sine_sum * 2.0 / count );
	float b = static_cast < float > ( cosine_sum * 2.0 / count );
	float amplitude = base::root ( a * a + b * b );

	rest = static_cast < float > ( power / count ) - amplitude * amplitude * 0.5f;

	return amplitude;
}

bool proof::noise_reduction_keeps_the_tone ( ) {
	base::list < float > stereo;
	float values [ fx::param_room ] [ 4 ] = { { 150.0f }, { 24.0f } };
	fx::sound_memory memory;
	fx::sound_apply clean = fx::sound_find ( "noise_reduction" );
	uint32_t mixed = 99u;
	int32_t frames = 48000 * 3;

	if ( !clean )
		return false;

	stereo.resize ( frames * 2 );

	for ( int32_t i = 0; i < frames; i++ ) {
		mixed = mixed * 1664525u + 1013904223u;

		float hiss = ( static_cast < float > ( mixed >> 8 ) / 16777216.0f - 0.5f ) * 0.1f;
		float tone = i < 24000 ? 0.0f : 0.3f * base::sine ( 2.0f * base::pi * 440.0f * static_cast < float > ( i ) / 48000.0f );

		stereo [ i * 2 ] = tone + hiss;
		stereo [ i * 2 + 1 ] = tone + hiss;
	}

	float noise_before = 0.0f;
	float tone_before = denoise_tone ( stereo, frames - 24000, 24000, noise_before );

	for ( int32_t at = 0; at < frames; at += 777 )
		clean ( memory, stereo.data ( ) + at * 2, base::least ( 777, frames - at ), 48000, values, 0.0 );

	float noise_after = 0.0f;
	float tone_after = denoise_tone ( stereo, frames - 24000, 24000, noise_after );

	return base::absolute ( tone_after - tone_before ) < tone_before * 0.2f && noise_after < noise_before * 0.25f && noise_before > 0.0005f;
}

float proof::tone_at ( const base::list < float >& stereo, int32_t from, int32_t count, float hertz ) {
	double sine_sum = 0.0;
	double cosine_sum = 0.0;

	for ( int32_t i = 0; i < count; i++ ) {
		float angle = 2.0f * base::pi * hertz * static_cast < float > ( i ) / 48000.0f;

		sine_sum += static_cast < double > ( stereo [ ( from + i ) * 2 ] * base::sine ( angle ) );
		cosine_sum += static_cast < double > ( stereo [ ( from + i ) * 2 ] * base::cosine ( angle ) );
	}

	float a = static_cast < float > ( sine_sum * 2.0 / count );
	float b = static_cast < float > ( cosine_sum * 2.0 / count );

	return base::root ( a * a + b * b );
}

bool proof::pitch_shift_holds_steady ( ) {
	base::list < float > stereo;
	float values [ fx::param_room ] [ 4 ] = { { 12.0f } };
	fx::sound_memory memory;
	fx::sound_apply shift = fx::sound_find ( "pitch_shift" );
	int32_t frames = 48000 * 2;

	if ( !shift )
		return false;

	stereo.resize ( frames * 2 );

	for ( int32_t i = 0; i < frames; i++ ) {
		float tone = 0.4f * base::sine ( 2.0f * base::pi * 440.0f * static_cast < float > ( i ) / 48000.0f );

		stereo [ i * 2 ] = tone;
		stereo [ i * 2 + 1 ] = tone;
	}

	for ( int32_t at = 0; at < frames; at += 1000 )
		shift ( memory, stereo.data ( ) + at * 2, base::least ( 1000, frames - at ), 48000, values, 0.0 );

	float lowest = 1.0f;
	float highest = 0.0f;

	for ( int32_t w = 0; w < 8; w++ ) {
		float level = tone_at ( stereo, 24000 + w * 4800, 4800, 880.0f );

		lowest = base::least ( lowest, level );
		highest = base::most ( highest, level );
	}

	float left = tone_at ( stereo, 24000, 38400, 440.0f );

	return lowest > 0.2f && highest - lowest < lowest * 0.05f && left < 0.02f;
}

bool proof::strokes_and_spectrum_draw ( ) {
	media::sound made;
	base::list < uint8_t > file;
	base::writer path;
	base::writer script;
	base::writer out;
	draw::canvas full;
	draw::canvas half;
	draw::canvas bars;

	temp_path ( "slate_proof_khz.wav", path );
	sound_tone ( made, 48000, 2, 1000.0f, 2.0f, 0.5f );
	comp::project_reset ( );

	if ( !media::wav_write ( made, 16, file ) || !host::write_file ( path.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	script.add ( "comp_create name=Draw width=320 height=180 rate=10 duration=2\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_khz.wav\nlayer_add_solid name=Bars color=#000000 width=320 height=180\nfx_audio_spectrum bands=16 height=100 top_frequency=8000 start=0,90 end=100,90 color=#ffffff\nlayer_add_solid name=Full color=#000000 width=320 height=180\nmask_add shape=rectangle x=160 y=90 width=120 height=120 mode=none\nfx_stroke width=4 color=#ffffff\nlayer_add_solid name=Half color=#000000 width=320 height=180\nmask_add shape=rectangle x=160 y=90 width=120 height=120 mode=none\nfx_stroke width=4 color=#ffffff end=50" );

	bool built = actions::script_run ( script.get ( ), out ) == 0;
	comp::composition* sketch = comp::project_find ( "Draw" );
	const comp::layer* whole = sketch ? comp::composition_find ( *sketch, "Full" ) : nullptr;
	const comp::layer* part = sketch ? comp::composition_find ( *sketch, "Half" ) : nullptr;
	const comp::layer* spectrum = sketch ? comp::composition_find ( *sketch, "Bars" ) : nullptr;

	if ( !built || !whole || !part || !spectrum )
		return false;

	comp::layer_picture ( *sketch, *whole, 1.0, full, 0 );
	comp::layer_picture ( *sketch, *part, 1.0, half, 0 );
	comp::layer_picture ( *sketch, *spectrum, 1.0, bars, 0 );

	int32_t lit_full = 0;
	int32_t lit_half = 0;

	for ( int32_t i = 0; i < full.width * full.height; i++ ) {
		lit_full += full.rgba [ i * 4 ] > 0.5f ? 1 : 0;
		lit_half += half.rgba [ i * 4 ] > 0.5f ? 1 : 0;
	}

	const float* center = full.rgba.data ( ) + ( 90 * 320 + 160 ) * 4;
	const float* edge = full.rgba.data ( ) + ( 30 * 320 + 160 ) * 4;
	const float* loud = bars.rgba.data ( ) + ( 130 * 320 + 190 ) * 4;
	const float* quiet = bars.rgba.data ( ) + ( 130 * 320 + 50 ) * 4;
	bool stroked = edge [ 0 ] > 0.5f && center [ 0 ] < 0.1f && lit_full > 400 && base::absolute ( static_cast < float > ( lit_half ) * 2.0f - static_cast < float > ( lit_full ) ) < static_cast < float > ( lit_full ) * 0.15f;
	bool heard = loud [ 0 ] > 0.5f && quiet [ 0 ] < 0.1f;

	comp::project_reset ( );

	return stroked && heard;
}

bool proof::auto_reframe_follows_the_action ( ) {
	base::writer out;
	draw::canvas middle;
	draw::canvas start;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Wide width=400 height=200 rate=10 duration=2\nlayer_add_shape name=Ball shape=ellipse width=40 color=#ffffff\nkey_add property=position time=0 value=60,100\nkey_add property=position time=2 value=340,100\nreframe_auto aspect=1:1 smooth=0", out ) == 0;
	comp::composition* square = comp::project_find ( "Wide 1:1" );

	if ( !built || !square || square->width != 200 || square->height != 200 || comp::project_now.active != square->id )
		return false;

	comp::compose_frame ( *square, 1.0, middle );
	comp::compose_frame ( *square, 0.0, start );

	bool centered = time_sample ( middle, 100, 0 ) > 0.9f && time_sample ( middle, 30, 0 ) < 0.1f;
	bool clamped = time_sample ( start, 60, 0 ) > 0.9f && time_sample ( start, 100, 0 ) < 0.1f;
	int32_t refused = actions::script_run ( "reframe_auto comp=Wide aspect=0:1\nreframe_auto comp=Wide aspect=tall", out );

	comp::project_reset ( );

	return centered && clamped && refused == 2;
}

bool proof::roving_keys_even_the_speed ( ) {
	base::writer out;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Rove width=200 height=100 rate=10 duration=4\nlayer_add_solid name=Dot width=10 height=10\nkey_add property=position time=0 value=0,0\nkey_add property=position time=1 value=10,0\nkey_add property=position time=3 value=110,0\nkey_rove property=position", out ) == 0;
	comp::composition* rove = comp::project_find ( "Rove" );
	comp::layer* dot = rove ? comp::composition_find ( *rove, "Dot" ) : nullptr;

	if ( !built || !dot )
		return false;

	const comp::property* place = comp::layer_property ( *dot, "position" );
	bool evened = place->keys.count ( ) == 3 && place->keys [ 1 ].roving && !place->keys [ 0 ].roving && !place->keys [ 2 ].roving && base::absolute ( static_cast < float > ( place->keys [ 1 ].time - 3.0 * 10.0 / 110.0 ) ) < 0.001f;

	actions::script_run ( "key_add property=position time=3 value=210,0", out );
	dot = comp::composition_find ( *rove, "Dot" );
	place = comp::layer_property ( *dot, "position" );

	bool followed = base::absolute ( static_cast < float > ( place->keys [ 1 ].time - 3.0 * 10.0 / 210.0 ) ) < 0.001f;
	base::json saved;
	comp::property again;

	comp::property_write ( *place, saved );

	bool kept = comp::property_read ( saved, again ) && again.keys.count ( ) == 3 && again.keys [ 1 ].roving;

	actions::script_run ( "key_rove property=position on=false", out );
	dot = comp::composition_find ( *rove, "Dot" );

	bool pinned = !comp::layer_property ( *dot, "position" )->keys [ 1 ].roving;
	int32_t refused = actions::script_run ( "key_remove property=position time=3\nkey_rove property=position", out );

	comp::project_reset ( );

	return evened && followed && kept && pinned && refused == 1;
}

bool proof::work_area_bounds_playback_and_renders ( ) {
	base::writer out;

	comp::project_reset ( );
	output::queue_now = output::queue_state { };

	bool built = actions::script_run ( "comp_create name=Span width=64 height=48 rate=10 duration=4\nlayer_add_solid name=Fill\ncomp_work_area from=1 to=2\nrender_add path=span.png", out ) == 0;
	comp::composition* span = comp::project_find ( "Span" );

	if ( !built || !span || output::queue_now.jobs.empty ( ) )
		return false;

	bool queued = output::queue_now.jobs.back ( ).from == 1.0 && output::queue_now.jobs.back ( ).to == 2.0;

	span->time = 0.0;
	workbench::playback_set ( true );

	bool started = span->time == 1.0;

	for ( int32_t i = 0; i <= 5; i++ )
		workbench::playback_step ( 10.0 + static_cast < double > ( i ) * 0.3 );

	bool wrapped = base::absolute ( static_cast < float > ( span->time - 1.5 ) ) < 0.001f;

	workbench::playback_set ( false );

	base::json saved;
	comp::composition again;

	comp::composition_write ( *span, saved );

	bool kept = comp::composition_read ( saved, again ) && again.work_from == 1.0 && again.work_to == 2.0;
	int32_t refused = actions::script_run ( "comp_work_area from=3 to=2\ncomp_work_area from=0 to=9", out );

	actions::script_run ( "comp_work_area clear=true", out );

	bool whole = comp::composition_work_start ( *span ) == 0.0 && comp::composition_work_end ( *span ) == 4.0;

	output::queue_now = output::queue_state { };
	comp::project_reset ( );

	return queued && started && wrapped && kept && refused == 2 && whole;
}

float proof::time_sample ( const draw::canvas& from, int32_t x, int32_t channel ) {
	int32_t at = ( 100 * from.width + x ) * 4 + channel;

	return at >= 0 && at < from.rgba.count ( ) ? from.rgba [ at ] : -1.0f;
}

bool proof::time_effects_reach_other_frames ( ) {
	base::writer out;
	base::writer script;
	const char* names [ 4 ] = { "P", "E", "D", "T" };
	const char* effects [ 4 ] = { "fx_posterize_time frame_rate=2", "fx_time_echo echo_time=-0.1 echoes=3 decay=50 operator=4", "fx_time_difference offset=-0.1", "fx_time_displacement max_shift=0.5 slices=12" };
	draw::canvas pictures [ 4 ];

	comp::project_reset ( );
	script.add ( "comp_create name=Time width=400 height=200 rate=10 duration=4" );

	for ( int32_t i = 0; i < 4; i++ )
		script.add ( "\nlayer_add_solid name=" ).add ( names [ i ] ).add ( i == 3 ? " width=200 height=20 color=#ffffff" : " width=20 height=20 color=#ff0000" ).add ( "\nkey_add property=position time=0 value=50,100\nkey_add property=position time=3 value=350,100\n" ).add ( effects [ i ] );

	bool built = actions::script_run ( script.get ( ), out ) == 0;
	comp::composition* timed = comp::project_find ( "Time" );

	if ( !built || !timed )
		return false;

	for ( int32_t i = 0; i < 4; i++ ) {
		const comp::layer* each = comp::composition_find ( *timed, names [ i ] );

		if ( !each )
			return false;

		comp::layer_picture ( *timed, *each, i == 0 ? 0.7 : 1.0, pictures [ i ], 0 );
	}

	bool held = time_sample ( pictures [ 0 ], 95, 3 ) > 0.99f && time_sample ( pictures [ 0 ], 125, 3 ) < 0.01f;
	bool echoed = time_sample ( pictures [ 1 ], 155, 3 ) > 0.99f && base::absolute ( time_sample ( pictures [ 1 ], 135, 3 ) - 0.625f ) < 0.01f && base::absolute ( time_sample ( pictures [ 1 ], 125, 3 ) - 0.34375f ) < 0.01f && time_sample ( pictures [ 1 ], 100, 3 ) < 0.01f;
	bool differed = time_sample ( pictures [ 2 ], 135, 0 ) > 0.99f && time_sample ( pictures [ 2 ], 145, 0 ) < 0.01f && time_sample ( pictures [ 2 ], 145, 3 ) > 0.99f && time_sample ( pictures [ 2 ], 155, 0 ) > 0.99f;
	bool displaced = time_sample ( pictures [ 3 ], 75, 3 ) < 0.01f && time_sample ( pictures [ 3 ], 125, 3 ) > 0.99f && time_sample ( pictures [ 3 ], 245, 3 ) > 0.99f && time_sample ( pictures [ 3 ], 260, 3 ) < 0.01f;

	comp::project_reset ( );

	return held && echoed && differed && displaced;
}

bool proof::timeline_edits_keep_cuts_closed ( ) {
	base::writer out;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Cut width=64 height=64 rate=10 duration=20\nlayer_add_solid name=C\nlayer_set in=6 out=9\nlayer_add_solid name=B\nlayer_set in=3 out=6\nkey_add property=opacity time=4 value=50\nlayer_add_solid name=A\nlayer_set in=0 out=3", out ) == 0;
	comp::composition* cut = comp::project_find ( "Cut" );

	if ( !built || !cut )
		return false;

	actions::script_run ( "edit_ripple layer=A side=out time=2", out );

	const comp::layer* a = comp::composition_find ( *cut, "A" );
	const comp::layer* b = comp::composition_find ( *cut, "B" );
	const comp::layer* c = comp::composition_find ( *cut, "C" );
	bool rippled = a->out_point == 2.0 && b->in_point == 2.0 && b->out_point == 5.0 && c->in_point == 5.0 && c->out_point == 8.0 && b->start == -1.0 && comp::layer_property ( *b, "opacity" )->keys [ 0 ].time == 3.0;

	actions::script_run ( "edit_ripple layer=B side=in by=1", out );

	bool headed = b->in_point == 2.0 && b->out_point == 4.0 && b->start == -2.0 && c->in_point == 4.0 && comp::layer_property ( *b, "opacity" )->keys [ 0 ].time == 2.0;

	actions::script_run ( "edit_roll layer=A by=0.5", out );

	bool rolled = a->out_point == 2.5 && b->in_point == 2.5 && b->start == -2.0 && c->in_point == 4.0;

	actions::script_run ( "edit_slip layer=B by=0.25", out );

	bool slipped = b->start == -2.25 && b->in_point == 2.5 && b->out_point == 4.0;

	actions::script_run ( "edit_slide layer=B by=-0.5", out );

	bool slid = a->out_point == 2.0 && b->in_point == 2.0 && b->out_point == 3.5 && c->in_point == 3.5 && c->out_point == 7.0 && b->start == -2.75;

	actions::script_run ( "edit_gap time=3.5 seconds=2", out );

	bool opened = c->in_point == 5.5 && c->out_point == 9.0 && b->out_point == 3.5;
	int32_t refused = actions::script_run ( "edit_roll layer=B by=0.1\nedit_ripple layer=A side=out time=0\nedit_slide layer=A by=-1\nedit_gap time=3.5 seconds=-3\nedit_ripple layer=A side=up", out );

	actions::script_run ( "edit_gap time=3.5 seconds=-2\nedit_ripple_delete layer=B", out );
	a = comp::composition_find ( *cut, "A" );
	c = comp::composition_find ( *cut, "C" );

	bool lifted = cut->layers.count ( ) == 2 && !comp::composition_find ( *cut, "B" ) && a && c && a->out_point == 2.0 && c->in_point == 2.0 && c->out_point == 5.5;

	actions::script_run ( "edit_undo", out );

	bool back = comp::project_find ( "Cut" ) && comp::project_find ( "Cut" )->layers.count ( ) == 3;

	comp::project_reset ( );

	return rippled && headed && rolled && slipped && slid && opened && refused == 5 && lifted && back;
}

bool proof::speech_and_beats_are_found ( ) {
	media::sound talk;
	media::sound drum;
	base::list < media::span > spans;
	base::list < double > beats;
	base::list < uint8_t > file;
	base::writer talk_path;
	base::writer drum_path;
	base::writer script;
	base::writer out;
	uint32_t seed = 99;
	bool timed = true;

	talk.rate = 48000;
	talk.channels = 2;
	talk.samples.resize ( 48000 * 4 * 2 );
	drum = talk;

	for ( int32_t i = 0; i < 48000 * 4; i++ ) {
		float time = static_cast < float > ( i ) / 48000.0f;
		bool spoken = ( time >= 0.5f && time < 1.5f ) || ( time >= 2.4f && time < 3.4f );
		float since = time - base::floor ( time * 2.0f ) * 0.5f;

		seed = seed * 1664525u + 1013904223u;

		float hiss = ( static_cast < float > ( seed >> 16 & 1023 ) - 512.0f ) / 512.0f;
		float voice = spoken ? base::sine ( time * 200.0f * base::pi * 2.0f ) * 0.3f * ( 0.6f + 0.4f * base::sine ( time * 6.0f * base::pi * 2.0f ) ) : hiss * 0.001f;
		float hit = time >= 0.45f ? hiss * 0.8f * base::exponent ( -since * 40.0f ) : 0.0f;

		talk.samples [ i * 2 ] = talk.samples [ i * 2 + 1 ] = voice;
		drum.samples [ i * 2 ] = drum.samples [ i * 2 + 1 ] = hit;
	}

	media::speech_spans ( talk, 0.35, 0.25, spans );
	media::beat_times ( drum, 50.0, beats );

	bool heard = spans.count ( ) == 2 && base::absolute ( static_cast < float > ( spans [ 0 ].from - 0.47 ) ) < 0.08f && base::absolute ( static_cast < float > ( spans [ 0 ].to - 1.55 ) ) < 0.08f && base::absolute ( static_cast < float > ( spans [ 1 ].from - 2.37 ) ) < 0.08f;

	for ( int32_t i = 0; i < beats.count ( ); i++ )
		timed = timed && base::absolute ( static_cast < float > ( beats [ i ] - 0.5 - 0.5 * i ) ) < 0.03f;

	timed = timed && beats.count ( ) == 7;
	media::speech_spans ( drum, 0.35, 0.25, spans );
	temp_path ( "slate_proof_talk.wav", talk_path );
	temp_path ( "slate_proof_drum.wav", drum_path );
	comp::project_reset ( );

	if ( !media::wav_write ( talk, 16, file ) || !host::write_file ( talk_path.get ( ), file.data ( ), file.count ( ) ) || !media::wav_write ( drum, 16, file ) || !host::write_file ( drum_path.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	script.add ( "comp_create name=Talk width=320 height=180 duration=4\nfootage_import path=\"" ).add ( talk_path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_talk.wav\nspeech_find\ncaption_detect words=\"one two three four five six seven eight nine ten\" per=3\ncomp_create name=Drum width=320 height=180 duration=4\nfootage_import path=\"" ).add ( drum_path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_drum.wav\nbeat_markers" );

	bool ran = actions::script_run ( script.get ( ), out ) == 0 && base::find ( out.get ( ), "\"count\":2" ) > 0 && base::find ( out.get ( ), "\"captions\":4" ) > 0 && base::find ( out.get ( ), "\"words\":10" ) > 0 && base::find ( out.get ( ), "\"beats\":7" ) > 0;
	comp::composition* said = comp::project_find ( "Talk" );
	comp::composition* hits = comp::project_find ( "Drum" );
	const comp::layer* opening = said ? comp::composition_find ( *said, "Caption 1" ) : nullptr;
	const comp::layer* closing = said ? comp::composition_find ( *said, "Caption 4" ) : nullptr;
	bool placed = ran && opening && closing && opening->words.is ( "one two three" ) && closing->words.is ( "nine ten" ) && base::absolute ( static_cast < float > ( opening->in_point - 0.47 ) ) < 0.08f && closing->out_point > 3.3 && closing->out_point < 3.6 && hits && hits->markers.count ( ) == 7 && base::absolute ( static_cast < float > ( hits->markers [ 2 ].time - 1.5 ) ) < 0.03f && hits->markers [ 0 ].words.is ( "Beat" );

	actions::script_run ( "comp_open comp=Talk\ncaption_detect", out );

	bool plain = said && comp::composition_find ( *comp::project_find ( "Talk" ), "Caption 6" ) && comp::composition_find ( *comp::project_find ( "Talk" ), "Caption 6" )->words.is ( "Caption 2" );
	out.clear ( );

	bool cut = actions::script_run ( "silence_remove layer=slate_proof_talk.wav padding=0", out ) == 0 && base::find ( out.get ( ), "\"pieces\":2" ) > 0;
	const comp::layer* head = comp::composition_find ( *comp::project_find ( "Talk" ), "slate_proof_talk.wav" );
	const comp::layer* tail = comp::composition_find ( *comp::project_find ( "Talk" ), "slate_proof_talk.wav 2" );

	cut = cut && head && tail && head->in_point == 0.0 && base::absolute ( static_cast < float > ( head->out_point - 1.08 ) ) < 0.1f && tail->in_point == head->out_point && base::absolute ( static_cast < float > ( tail->out_point - 2.2 ) ) < 0.2f && base::absolute ( static_cast < float > ( head->start + 0.47 ) ) < 0.08f && base::absolute ( sound_heard ( "Talk", 0.3, 0 ) ) > 0.02f && sound_heard ( "Talk", 3.0, 0 ) == 0.0f;

	int32_t refused = actions::script_run ( "comp_create name=Mute width=64 height=64\nspeech_find\ncaption_detect\nbeat_markers\ncomp_open comp=Talk\nbeat_markers sensitivity=200\nsilence_remove layer=nothing", out );

	host::remove_file ( talk_path.get ( ) );
	host::remove_file ( drum_path.get ( ) );
	comp::project_reset ( );

	return heard && timed && spans.count ( ) <= 7 && placed && plain && cut && refused == 5;
}

bool proof::own_templates_save_and_return ( ) {
	base::writer folder;
	base::writer file;
	base::writer out;
	base::list < uint8_t > read;

	temp_path ( "slate_proof_templates", folder );
	file.add ( folder.get ( ) ).add ( "/templates.json" );
	host::remove_file ( file.get ( ) );
	comp::project_reset ( );
	templates::custom_close ( );

	bool closed = actions::script_run ( "comp_create name=Mine width=320 height=180 duration=2\ntemplate_save title=\"My wipe\"", out ) == 1;

	templates::custom_open ( folder.get ( ) );

	bool empty = templates::custom_now.open && templates::custom_now.items.empty ( );
	bool saved = actions::script_run ( "comp_set background=#102030\nlayer_add_solid name=Panel color=#ff0000 width=100 height=100\nkey_add property=position time=0 value=0,90\nkey_add property=position time=2 value=320,90\nlayer_add_text text=Old name=Title size=30\nlayer_set parent=Panel\ntemplate_save title=\"My wipe\" group=Transitions about=\"A red square crossing\"", out ) == 0 && templates::custom_now.items.count ( ) == 1 && templates::custom_now.items [ 0 ].name.is ( "my_wipe" ) && host::read_file ( file.get ( ), read ) && read.count ( ) > 200;

	out.clear ( );
	actions::script_run ( "template_list group=Transitions", out );

	bool listed = base::find ( out.get ( ), "\"name\":\"my_wipe\"" ) > 0 && base::find ( out.get ( ), "\"own\":true" ) > 0 && base::find ( out.get ( ), "\"name\":\"clock_wipe\"" ) > 0;

	templates::custom_close ( );
	comp::project_reset ( );
	templates::custom_open ( folder.get ( ) );

	bool kept = templates::custom_now.items.count ( ) == 1 && templates::custom_now.items [ 0 ].group.is ( "Transitions" );
	bool built = actions::script_run ( "comp_create name=Other width=64 height=64\nlayer_add_solid name=Filler\ntemplate_apply name=\"My wipe\" title=New\ntemplate_apply name=my_wipe", out ) == 0 && comp::project_now.comps.count ( ) == 3;
	comp::composition* first = comp::project_find ( "My wipe" );
	comp::composition* second = comp::project_find ( "My wipe 2" );
	bool same = first && second && first->layers.count ( ) == 2 && first->width == 320 && first->id != second->id;
	const comp::layer* title = same ? comp::composition_find ( *first, "Title" ) : nullptr;
	const comp::layer* panel = same ? comp::composition_find ( *first, "Panel" ) : nullptr;
	const comp::layer* plain = same ? comp::composition_find ( *second, "Title" ) : nullptr;

	same = same && title && panel && plain && title->words.is ( "New" ) && plain->words.is ( "Old" ) && title->parent == panel->id && title->id != plain->id && red_at ( "My wipe", 30, 60 ) && !red_at ( "My wipe", 200, 60 );

	int32_t refused = actions::script_run ( "template_remove name=clock_wipe\ntemplate_remove name=nothing\ncomp_open comp=Other\ntemplate_save title=\"Clock wipe\"", out );
	bool removed = actions::script_run ( "template_remove name=my_wipe", out ) == 0 && templates::custom_now.items.empty ( );

	templates::custom_close ( );
	templates::custom_open ( folder.get ( ) );

	bool gone = templates::custom_now.items.empty ( );

	host::remove_file ( file.get ( ) );
	templates::custom_close ( );
	comp::project_reset ( );

	return closed && empty && saved && listed && kept && built && same && refused == 3 && removed && gone;
}

bool proof::every_template_builds_and_draws ( ) {
	base::writer out;
	bool fine = templates::design_count >= 113;

	comp::project_reset ( );

	for ( int32_t i = 0; i < templates::design_count && fine; i++ ) {
		const templates::design& each = templates::designs [ i ];
		base::writer line;
		draw::canvas frame;
		int32_t changed = 0;

		for ( int32_t k = i + 1; k < templates::design_count; k++ )
			fine = fine && !base::equal ( each.name, templates::designs [ k ].name );

		line.add ( "template_apply name=" ).add ( each.name ).add ( " title=\"Slate rocks\" subtitle=\"Made here\"" );
		fine = fine && each.title && each.group && base::length ( each.about ) > 20 && actions::script_run ( line.get ( ), out ) == 0;

		const comp::composition* made = fine ? comp::project_comp ( comp::project_now.active ) : nullptr;

		if ( !made || !made->name.is ( each.title ) || made->layers.empty ( ) || made->controls.count ( ) < 2 ) {
			fine = false;

			break;
		}

		for ( int32_t moment = 1; moment <= 2; moment++ ) {
			comp::compose_frame ( *made, made->duration * 0.3 * static_cast < double > ( moment ), frame, 0, false );

			for ( int32_t p = 0; p < frame.width * frame.height; p += 7 )
				if ( frame.rgba [ p * 4 + 3 ] > 0.02f )
					changed++;
		}

		fine = changed > 200;
	}

	int32_t before = comp::project_now.comps.count ( );
	bool again = actions::script_run ( "template_apply name=lower_third\ntemplate_list group=Titles", out ) == 0 && comp::project_now.comps.count ( ) == before + 1 && comp::project_find ( "Lower third 2" ) != nullptr && base::find ( out.get ( ), "\"name\":\"quote_card\"" ) >= 0;
	int32_t refused = actions::script_run ( "template_apply name=nothing", out );

	comp::project_reset ( );

	return fine && again && refused == 1;
}

bool proof::layers_split_fit_and_precompose ( ) {
	base::writer out;
	float value [ 4 ] = { };

	comp::project_reset ( );

	if ( actions::script_run ( "comp_create name=Arr width=200 height=100 rate=10 duration=8\nlayer_add_solid name=Card width=50 height=50 color=#ff0000\nkey_add property=opacity time=1 value=0\nkey_add property=opacity time=3 value=100\nlayer_split time=2", out ) != 0 )
		return false;

	comp::composition* arr = comp::project_find ( "Arr" );
	bool split = arr->layers.count ( ) == 2 && arr->layers [ 0 ].name.is ( "Card 2" ) && arr->layers [ 0 ].in_point == 2.0 && arr->layers [ 1 ].out_point == 2.0 && arr->layers [ 0 ].id != arr->layers [ 1 ].id;

	actions::script_run ( "layer_trim layer=Card side=in time=0.5\nlayer_slide layer=Card by=1\nlayer_fit layer=Card mode=cover\nlayer_center layer=\"Card 2\" axis=across", out );
	arr = comp::project_find ( "Arr" );

	comp::layer* card = comp::composition_find ( *arr, "Card" );

	comp::property_at ( *comp::layer_property ( *card, "scale" ), 0.0, value );

	bool moved = card->in_point == 1.5 && card->out_point == 3.0 && card->start == 1.0 && comp::layer_property ( *card, "opacity" )->keys [ 0 ].time == 2.0 && value [ 0 ] == 400.0f && value [ 1 ] == 400.0f;

	actions::script_run ( "key_shift layer=Card property=opacity by=0.5\nkey_scale layer=Card property=opacity factor=2\nkey_reverse layer=Card property=opacity\nkey_ease layer=Card property=opacity ease=hold", out );
	card = comp::composition_find ( *comp::project_find ( "Arr" ), "Card" );

	const comp::property* fade = comp::layer_property ( *card, "opacity" );
	bool keyed = fade->keys.count ( ) == 2 && fade->keys [ 0 ].time == 2.5 && fade->keys [ 1 ].time == 6.5 && fade->keys [ 0 ].value [ 0 ] == 100.0f && fade->keys [ 1 ].value [ 0 ] == 0.0f && fade->keys [ 0 ].mode_out == comp::key_mode::HOLD;

	actions::script_run ( "layer_sequence overlap=0.5", out );
	arr = comp::project_find ( "Arr" );

	bool lined = arr->layers [ 1 ].in_point == 0.0 && arr->layers [ 1 ].out_point == 1.5 && arr->layers [ 0 ].in_point == 1.0 && arr->layers [ 0 ].out_point == 7.0;

	actions::script_run ( "layer_precompose layer=Card name=Inside\ncomp_duplicate comp=Arr name=Twin", out );
	arr = comp::project_find ( "Arr" );

	comp::composition* inside = comp::project_find ( "Inside" );
	comp::composition* twin = comp::project_find ( "Twin" );
	bool nested = inside && inside->layers.count ( ) == 1 && inside->layers [ 0 ].name.is ( "Card" ) && inside->layers [ 0 ].id != arr->layers [ 1 ].id && inside->width == 200 && arr->layers [ 1 ].kind == comp::layer_kind::NESTED && arr->layers [ 1 ].source == inside->id && arr->layers [ 1 ].out_point == 1.5;
	bool copied = twin && twin->layers.count ( ) == 2 && twin->layers [ 0 ].id != arr->layers [ 0 ].id && comp::project_now.active == twin->id && twin->layers [ 1 ].source == inside->id;
	bool shown = dot_at ( "Arr", 1.2, 100 ) == false;
	int32_t refused = actions::script_run ( "comp_open comp=Arr\nlayer_split layer=1 time=99\nlayer_trim layer=1 side=middle\nlayer_fit layer=1 mode=diagonal\nkey_shift layer=1 property=rotation by=1\nkey_ease layer=1 property=opacity ease=wobbly\nlayer_slide layer=1 by=500", out );

	comp::project_reset ( );

	return split && moved && keyed && lined && nested && copied && shown && refused == 6;
}

bool proof::luts_bake_apply_and_curves_bend ( ) {
	const char* small = "# a tiny table\nTITLE \"Flip\"\nDOMAIN_MIN 0.0 0.0 0.0\nDOMAIN_MAX 1.0 1.0 1.0\nLUT_3D_SIZE 2\n1 1 1\n0 1 1\n1 0 1\n0 0 1\n1 1 0\n0 1 0\n1.0e0 0 0\n0 0 0\n";
	const char* flat = "LUT_1D_SIZE 4\n0\n1\n";
	const char* short_one = "LUT_3D_SIZE 2\n0 0 0\n1 1 1\n";
	media::lut table;
	float in [ 3 ] = { 0.25f, 0.5f, 1.0f };
	float got [ 3 ] = { };
	base::writer path;
	base::writer script;
	base::writer out;
	draw::canvas frame;

	bool parsed = media::cube_read ( reinterpret_cast < const uint8_t* > ( small ), base::length ( small ), table ) && table.size == 2;

	media::lut_sample ( table, in, got );

	bool flipped = parsed && base::absolute ( got [ 0 ] - 0.75f ) < 0.0001f && base::absolute ( got [ 1 ] - 0.5f ) < 0.0001f && base::absolute ( got [ 2 ] ) < 0.0001f;
	bool refused_text = !media::cube_read ( reinterpret_cast < const uint8_t* > ( flat ), base::length ( flat ), table ) && !media::cube_read ( reinterpret_cast < const uint8_t* > ( short_one ), base::length ( short_one ), table );

	temp_path ( "slate_proof_look.cube", path );
	comp::project_reset ( );
	script.add ( "comp_create name=Grade width=64 height=48 duration=1\nlayer_add_solid name=Src color=#4080c0\nfx_invert\nfx_gamma gamma=2\nlut_export path=\"" ).add ( path.get ( ) ).add ( "\" size=17" );

	if ( actions::script_run ( script.get ( ), out ) != 0 )
		return false;

	comp::compose_frame ( *comp::project_find ( "Grade" ), 0.0, frame );

	uint32_t wanted = draw::canvas_pixel ( frame, 32, 24 );

	script.clear ( );
	script.add ( "layer_add_solid name=Dst color=#4080c0\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\nlut_apply lut=slate_proof_look.cube" );

	bool applied = actions::script_run ( script.get ( ), out ) == 0 && base::find ( out.get ( ), "\"kind\":\"lut\"" ) >= 0 && base::find ( out.get ( ), "\"size\":17" ) >= 0;

	comp::compose_frame ( *comp::project_find ( "Grade" ), 0.0, frame );

	uint32_t graded = draw::canvas_pixel ( frame, 32, 24 );
	bool matched = applied && ( wanted & 0xFFFFFF ) != 0x4080C0;

	for ( int32_t shift = 0; shift < 24; shift += 8 )
		matched = matched && base::absolute ( static_cast < float > ( ( wanted >> shift ) & 255 ) - static_cast < float > ( ( graded >> shift ) & 255 ) ) <= 3.0f;

	int32_t refused = actions::script_run ( "lut_apply lut=nothing\nlut_export path=x.txt\nlayer_add_footage footage=slate_proof_look.cube", out );

	actions::script_run ( "layer_add_solid name=Gray color=#808080\nfx_curves midtones=75 channel=1", out );
	comp::compose_frame ( *comp::project_find ( "Grade" ), 0.0, frame );

	uint32_t bent = draw::canvas_pixel ( frame, 32, 24 );
	bool curved = base::absolute ( static_cast < float > ( ( bent >> 16 ) & 255 ) - 191.0f ) <= 4.0f && ( ( bent >> 8 ) & 255 ) == 128 && ( bent & 255 ) == 128;

	host::remove_file ( path.get ( ) );
	comp::project_reset ( );

	return flipped && refused_text && matched && refused == 3 && curved;
}

bool proof::captions_and_markers_round_trip ( ) {
	const char* film = "\xEF\xBB\xBF" "1\r\n00:00:00,500 --> 00:00:01,750\r\nHello there\r\nsecond line\r\n\r\n2\r\n00:00:02,000 --> 00:00:03,000\r\nGoodbye\r\n";
	const char* web = "WEBVTT\n\nNOTE made here\n\n00:01.000 --> 00:02.500 align:center\nShort stamp\n";
	base::list < media::cue > cues;
	base::list < uint8_t > file;
	base::writer path;
	base::writer saved;
	base::writer script;
	base::writer out;

	bool parsed = media::captions_read ( reinterpret_cast < const uint8_t* > ( film ), base::length ( film ), cues ) && cues.count ( ) == 2 && cues [ 0 ].from == 0.5 && cues [ 0 ].to == 1.75 && cues [ 0 ].words.is ( "Hello there\nsecond line" ) && cues [ 1 ].words.is ( "Goodbye" );
	bool webbed = media::captions_read ( reinterpret_cast < const uint8_t* > ( web ), base::length ( web ), cues ) && cues.count ( ) == 1 && cues [ 0 ].from == 1.0 && cues [ 0 ].to == 2.5 && cues [ 0 ].words.is ( "Short stamp" );
	bool empty = !media::captions_read ( reinterpret_cast < const uint8_t* > ( "nothing here" ), 12, cues );

	temp_path ( "slate_proof_words.srt", path );
	temp_path ( "slate_proof_words.vtt", saved );
	comp::project_reset ( );

	if ( !host::write_file ( path.get ( ), film, base::length ( film ) ) )
		return false;

	script.add ( "comp_create name=Talk width=320 height=180 rate=10 duration=4\ncaption_import path=\"" ).add ( path.get ( ) ).add ( "\"\ncaption_add text=\"In between\" time=1.8 seconds=0.2\ncaption_export path=\"" ).add ( saved.get ( ) ).add ( "\"\nmarker_add time=2 text=Beat\nmarker_add time=1\nmarker_add time=3 text=End\nmarker_remove time=3\ncomp_time time=0\nmarker_go\nmarker_go\nmarker_list" );

	bool ran = actions::script_run ( script.get ( ), out ) == 0;
	comp::composition* talk = comp::project_find ( "Talk" );
	bool placed = ran && talk && talk->layers.count ( ) == 3 && talk->layers [ 2 ].caption && talk->layers [ 2 ].in_point == 0.5 && talk->layers [ 2 ].out_point == 1.75 && talk->layers [ 0 ].words.is ( "In between" ) && talk->layers [ 1 ].name.is ( "Caption 2" );
	bool marked = placed && talk->markers.count ( ) == 2 && talk->markers [ 0 ].time == 1.0 && talk->markers [ 1 ].words.is ( "Beat" ) && talk->time == 2.0 && base::find ( out.get ( ), "\"text\":\"Beat\"" ) >= 0;
	bool written = host::read_file ( saved.get ( ), file ) && media::captions_read ( file.data ( ), file.count ( ), cues ) && cues.count ( ) == 3 && cues [ 1 ].words.is ( "In between" ) && cues [ 1 ].from == 1.8 && cues [ 2 ].to == 3.0 && file [ 0 ] == 'W';
	draw::canvas shown;
	draw::canvas hidden;
	int32_t lit = 0;
	int32_t dark = 0;

	if ( placed ) {
		comp::compose_frame ( *talk, 1.0, shown, 0, false );
		comp::compose_frame ( *talk, 3.5, hidden, 0, false );
	}

	for ( int32_t i = 0; placed && i < 320 * 180; i++ ) {
		lit += shown.rgba [ i * 4 + 3 ] > 0.5f ? 1 : 0;
		dark += hidden.rgba [ i * 4 + 3 ] > 0.5f ? 1 : 0;
	}

	int32_t refused = actions::script_run ( "caption_import path=missing.srt\ncaption_export path=x.txt\ncaption_add text=Late time=99\nmarker_add time=99\nmarker_remove time=3.5\nmarker_go to=sideways\ncomp_time time=3.9\nmarker_go", out );

	host::remove_file ( path.get ( ) );
	host::remove_file ( saved.get ( ) );
	comp::project_reset ( );

	return parsed && webbed && empty && placed && marked && written && lit > 100 && dark == 0 && refused == 7;
}

bool proof::tracking_follows_and_steadies ( ) {
	base::writer out;
	float early [ 4 ] = { };
	float late [ 4 ] = { };

	comp::project_reset ( );

	if ( actions::script_run ( "comp_create name=Shot width=96 height=64 rate=10 duration=1\ncomp_set background=#102030\nlayer_add_solid name=Dot color=#ff0000 width=20 height=20\nkey_add property=position time=0 value=14,32\nkey_add property=position time=1 value=80,36\ntrack_point x=14 y=32 from=0 to=1 size=28 search=12", out ) != 0 )
		return false;

	comp::composition* shot = comp::project_find ( "Shot" );
	comp::layer* track = comp::composition_find ( *shot, "Track 1" );
	const comp::property* path = track ? comp::layer_property ( *track, "position" ) : nullptr;
	bool made = track && track->kind == comp::layer_kind::EMPTY && path && path->keys.count ( ) == 10 && base::find ( out.get ( ), "\"frames\":10" ) >= 0;

	if ( !made )
		return false;

	comp::property_at ( *path, 0.5, early );
	comp::property_at ( *path, 0.9, late );

	bool followed = base::absolute ( early [ 0 ] - 47.0f ) < 1.0f && base::absolute ( early [ 1 ] - 34.0f ) < 1.0f && base::absolute ( late [ 0 ] - 73.4f ) < 1.0f && base::absolute ( late [ 1 ] - 35.6f ) < 1.0f;

	actions::script_run ( "layer_add_solid name=Tag color=#00ff00 width=6 height=6\nproperty_set property=position value=14,12\ntrack_attach layer=Tag track=\"Track 1\"", out );
	shot = comp::project_find ( "Shot" );

	draw::canvas frame;

	comp::compose_frame ( *shot, 0.9, frame );

	uint32_t tag = draw::canvas_pixel ( frame, 73, 15 );
	bool attached = ( ( tag >> 8 ) & 255 ) > 200 && ( ( tag >> 16 ) & 255 ) < 60;

	actions::script_run ( "track_stabilize layer=Dot track=\"Track 1\"", out );

	bool steady = dot_at ( "Shot", 0.0, 14 ) && dot_at ( "Shot", 0.5, 14 ) && dot_at ( "Shot", 0.9, 14 );
	int32_t refused = actions::script_run ( "track_point x=500 y=10\ntrack_stabilize layer=Dot track=Nothing\ntrack_attach layer=Tag track=Tag", out );

	comp::project_reset ( );

	return followed && attached && steady && refused == 3;
}

bool proof::red_at ( const char* name, int32_t x, int32_t y ) {
	const comp::composition* in = comp::project_find ( name );
	draw::canvas frame;

	if ( !in )
		return false;

	comp::compose_frame ( *in, 0.0, frame );

	uint32_t pixel = draw::canvas_pixel ( frame, x, y );

	return ( ( pixel >> 16 ) & 255 ) > 200 && ( ( pixel >> 8 ) & 255 ) < 60;
}

bool proof::layers_have_depth_and_cameras ( ) {
	base::writer out;

	comp::project_reset ( );

	if ( actions::script_run ( "comp_create name=Room width=200 height=200 duration=1\nlayer_add_solid name=Wall color=#ff0000 width=100 height=100\nlayer_3d", out ) != 0 )
		return false;

	bool flat = red_at ( "Room", 100, 100 ) && red_at ( "Room", 145, 100 ) && !red_at ( "Room", 155, 100 );

	actions::script_run ( "property_set property=position value=100,100,277.78", out );

	bool far = red_at ( "Room", 100, 100 ) && red_at ( "Room", 122, 100 ) && !red_at ( "Room", 128, 100 ) && red_at ( "Room", 100, 122 ) && !red_at ( "Room", 100, 128 );

	actions::script_run ( "property_set property=position value=100,100,0\nproperty_set property=rotation_y value=60", out );

	bool turned = red_at ( "Room", 100, 100 ) && red_at ( "Room", 100, 140 ) && !red_at ( "Room", 132, 100 ) && !red_at ( "Room", 68, 100 ) && red_at ( "Room", 115, 100 );

	actions::script_run ( "property_set property=rotation_y value=0\nlayer_add_camera name=Lens\nproperty_set property=position value=150,100,-277.78", out );

	bool panned = red_at ( "Room", 50, 100 ) && red_at ( "Room", 95, 100 ) && !red_at ( "Room", 105, 100 );

	actions::script_run ( "property_set property=position value=100,100,-138.89", out );

	bool closer = red_at ( "Room", 190, 100 ) && red_at ( "Room", 10, 190 );

	actions::script_run ( "property_set property=position value=100,100,-277.78\nproperty_set property=zoom value=555.56", out );

	bool zoomed = red_at ( "Room", 190, 100 ) && red_at ( "Room", 100, 10 );
	const comp::composition* room = comp::project_find ( "Room" );
	bool listed = room && room->layers.count ( ) == 2 && room->layers [ 0 ].kind == comp::layer_kind::CAMERA && comp::layer_property ( room->layers [ 1 ], "rotation_x" ) && room->layers [ 1 ].deep;
	int32_t refused = actions::script_run ( "layer_3d layer=Lens\nlayer_add_camera zoom=0", out );

	actions::script_run ( "layer_3d layer=Wall on=false", out );

	bool back = red_at ( "Room", 145, 100 ) && !red_at ( "Room", 155, 100 );

	comp::project_reset ( );

	return flat && far && turned && panned && closer && zoomed && listed && refused == 2 && back;
}

bool proof::lights_shade_3d_layers ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );

	if ( actions::script_run ( "comp_create name=Lit width=200 height=200 duration=1\nlayer_add_solid name=Wall color=#ffffff width=120 height=120\nlayer_3d\nlayer_add_solid name=Flat color=#ffffff width=20 height=20\nproperty_set property=position value=20,20\nlayer_add_light ambient=0\nproperty_set property=position value=100,100,-300", out ) != 0 )
		return false;

	const comp::composition* lit = comp::project_find ( "Lit" );

	comp::compose_frame ( *lit, 0.0, frame );

	float center = frame.rgba [ ( 100 * 200 + 100 ) * 4 ];
	float corner = frame.rgba [ ( 45 * 200 + 45 ) * 4 ];
	bool falls = center > 0.98f && corner < center - 0.01f && corner > 0.8f && frame.rgba [ ( 20 * 200 + 20 ) * 4 ] == 1.0f;

	actions::script_run ( "property_set layer=Wall property=rotation_y value=60", out );
	comp::compose_frame ( *lit, 0.0, frame );

	float turned = frame.rgba [ ( 100 * 200 + 100 ) * 4 ];
	bool dimmer = base::absolute ( turned - 0.5f ) < 0.03f;

	actions::script_run ( "property_set layer=1 property=ambient value=100\nproperty_set layer=1 property=color value=#ff0000", out );
	comp::compose_frame ( *lit, 0.0, frame );

	bool tinted = frame.rgba [ ( 100 * 200 + 100 ) * 4 ] > 0.98f && frame.rgba [ ( 100 * 200 + 100 ) * 4 + 1 ] < 0.01f && frame.rgba [ ( 100 * 200 + 100 ) * 4 + 3 ] == 1.0f;
	int32_t refused = actions::script_run ( "layer_add_light intensity=-5\nlayer_3d layer=1", out );
	bool kind = lit->layers [ 0 ].kind == comp::layer_kind::LIGHT;

	comp::project_reset ( );

	return falls && dimmer && tinted && kind && refused == 2;
}

float proof::sound_with ( const char* name, const char* effect, double time, int32_t channel ) {
	base::writer script;
	base::writer out;

	script.add ( "comp_create name=" ).add ( name ).add ( " width=64 height=64 duration=3\nlayer_add_footage footage=slate_proof_steady.wav\n" ).add ( effect );

	if ( actions::script_run ( script.get ( ), out ) != 0 )
		return -100.0f;

	return sound_heard ( name, time, channel );
}

bool proof::audio_effects_shape_sound ( ) {
	media::sound made;
	base::list < uint8_t > file;
	base::writer path;
	base::writer script;
	base::writer out;

	temp_path ( "slate_proof_steady.wav", path );
	sound_tone ( made, 48000, 2, 0.0f, 1.0f, 0.5f );
	comp::project_reset ( );

	if ( !media::wav_write ( made, 32, file ) || !host::write_file ( path.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	script.add ( "footage_import path=\"" ).add ( path.get ( ) ).add ( "\"" );
	actions::script_run ( script.get ( ), out );
	host::remove_file ( path.get ( ) );

	bool pulsing = base::absolute ( sound_with ( "A", "fx_tremolo rate=1 depth=100", 0.25, 0 ) ) < 0.02f && base::absolute ( sound_heard ( "A", 0.75, 0 ) - 0.5f ) < 0.02f;
	bool filtered = base::absolute ( sound_with ( "B", "fx_low_cut cutoff=200", 0.6, 0 ) ) < 0.005f && base::absolute ( sound_with ( "C", "fx_high_cut cutoff=1000", 0.6, 0 ) - 0.5f ) < 0.005f;
	bool repeated = base::absolute ( sound_with ( "D", "fx_echo delay=1.5 feedback=0 mix=100", 2.0, 0 ) - 0.5f ) < 0.005f && base::absolute ( sound_heard ( "D", 2.7, 0 ) ) < 0.005f && base::absolute ( sound_heard ( "D", 0.5, 0 ) - 0.5f ) < 0.005f;
	bool narrowed = base::absolute ( sound_with ( "E", "fx_stereo_width width=0", 0.5, 0 ) - 0.375f ) < 0.001f && base::absolute ( sound_heard ( "E", 0.5, 1 ) - 0.375f ) < 0.001f;
	bool driven = base::absolute ( sound_with ( "F", "fx_distortion drive=0", 0.5, 0 ) - 0.33333f ) < 0.001f;
	bool squeezed = base::absolute ( sound_with ( "G", "fx_compressor threshold=-20 ratio=4", 0.9, 0 ) - 0.1495f ) < 0.003f;
	bool roomy = base::absolute ( sound_with ( "H", "fx_reverb size=80 mix=60", 1.2, 0 ) ) > 0.001f && base::absolute ( sound_heard ( "H", 2.9, 0 ) ) < base::absolute ( sound_heard ( "H", 1.2, 0 ) );
	bool plain = sound_with ( "I", "layer_set shown=true", 1.2, 0 ) == 0.0f;
	bool stacked = base::absolute ( sound_with ( "J", "fx_stereo_width width=0\nfx_tremolo rate=1 depth=100", 0.75, 1 ) - 0.375f ) < 0.02f;
	draw::canvas frame;

	comp::compose_frame ( *comp::project_find ( "J" ), 0.5, frame );
	comp::project_reset ( );

	return pulsing && filtered && repeated && narrowed && driven && squeezed && roomy && plain && stacked && frame.width == 64;
}

int32_t proof::ink_in ( const char* name, double time, int32_t from_x, int32_t to_x ) {
	const comp::composition* in = comp::project_find ( name );
	draw::canvas frame;
	int32_t lit = 0;

	if ( !in )
		return -1;

	comp::compose_frame ( *in, time, frame, 0, false );

	for ( int32_t y = 0; y < frame.height; y++ )
		for ( int32_t x = from_x; x < to_x && x < frame.width; x++ )
			lit += frame.rgba [ ( y * frame.width + x ) * 4 + 3 ] > 0.5f ? 1 : 0;

	return lit;
}

bool proof::text_animates_letter_by_letter ( ) {
	base::writer out;

	comp::project_reset ( );

	if ( actions::script_run ( "comp_create name=Type width=400 height=120 rate=20 duration=4\nlayer_add_text text=HHHHHHHH size=60 bold=true", out ) != 0 )
		return false;

	int32_t whole = ink_in ( "Type", 2.0, 0, 400 );
	int32_t left = ink_in ( "Type", 2.0, 0, 200 );

	actions::script_run ( "text_animate preset=type seconds=2", out );

	bool typed = whole > 1500 && ink_in ( "Type", 0.0, 0, 400 ) == 0 && ink_in ( "Type", 1.0, 0, 200 ) == left && ink_in ( "Type", 1.0, 200, 400 ) == 0 && ink_in ( "Type", 2.5, 0, 400 ) == whole;

	actions::script_run ( "text_animate preset=pop seconds=2", out );

	int32_t growing = ink_in ( "Type", 1.0, 0, 400 );
	bool popped = ink_in ( "Type", 0.0, 0, 400 ) == 0 && growing > whole / 5 && growing < whole * 4 / 5 && ink_in ( "Type", 2.0, 0, 400 ) == whole;

	actions::script_run ( "text_animate preset=spin at=out seconds=1", out );

	bool leaving = ink_in ( "Type", 2.5, 0, 400 ) == whole && ink_in ( "Type", 4.0, 0, 400 ) == 0 && ink_in ( "Type", 3.5, 0, 400 ) < whole;

	actions::script_run ( "text_animate preset=none", out );

	const comp::composition* type = comp::project_find ( "Type" );
	bool cleared = !comp::layer_property ( type->layers [ 0 ], "range_start" ) && !comp::layer_property ( type->layers [ 0 ], "char_scale" ) && ink_in ( "Type", 0.0, 0, 400 ) == whole;
	int32_t refused = actions::script_run ( "text_animate preset=wobble\ntext_animate seconds=99\nlayer_add_solid name=Card\ntext_animate layer=Card", out );

	comp::project_reset ( );

	return typed && popped && leaving && cleared && refused == 3;
}

bool proof::shapes_trim_and_draw_on ( ) {
	base::writer out;
	draw::outline square;
	draw::outline part;

	draw::outline_rect ( square, 0.0f, 0.0f, 100.0f, 100.0f, 0.0f );
	draw::outline_trim ( square, 0.0f, 25.0f, 0.0f, part );

	bool quarter = part.ends.count ( ) == 1 && part.open [ 0 ] && part.xs.count ( ) >= 2;
	float length = 0.0f;

	for ( int32_t i = 1; i < part.xs.count ( ); i++ )
		length += base::absolute ( part.xs [ i ] - part.xs [ i - 1 ] ) + base::absolute ( part.ys [ i ] - part.ys [ i - 1 ] );

	draw::outline_trim ( square, 0.0f, 100.0f, 0.0f, part );

	bool whole = part.xs.count ( ) == square.xs.count ( ) && !part.open [ 0 ];

	draw::outline_trim ( square, 40.0f, 40.0f, 0.0f, part );

	bool nothing = part.xs.empty ( );

	comp::project_reset ( );

	if ( actions::script_run ( "comp_create name=Line width=300 height=100 rate=10 duration=4\nlayer_add_path name=Rule points=\"50,50 250,50\" closed=false stroke=#ffffff stroke_width=10\nshape_trim draw_seconds=2", out ) != 0 )
		return false;

	int32_t full = ink_in ( "Line", 3.0, 0, 300 );
	bool drawing = full > 1500 && ink_in ( "Line", 0.0, 0, 300 ) == 0 && ink_in ( "Line", 3.0, 0, 150 ) > full * 4 / 10 && ink_in ( "Line", 3.0, 150, 300 ) > full * 4 / 10;
	int32_t early = ink_in ( "Line", 1.0, 0, 300 );
	bool halfway = early > full / 5 && early < full * 4 / 5 && ink_in ( "Line", 1.0, 0, 150 ) > ink_in ( "Line", 1.0, 150, 300 );

	actions::script_run ( "shape_trim remove=true", out );

	bool restored = ink_in ( "Line", 0.0, 0, 300 ) == full && !comp::layer_property ( comp::project_find ( "Line" )->layers [ 0 ], "trim_end" );

	actions::script_run ( "shape_trim start=50 end=100", out );

	bool second_half = ink_in ( "Line", 0.0, 0, 140 ) == 0 && ink_in ( "Line", 0.0, 160, 300 ) > full * 4 / 10;
	int32_t refused = actions::script_run ( "layer_add_solid name=Card\nshape_trim layer=Card\nshape_trim layer=Rule draw_seconds=99", out );

	actions::script_run ( "comp_create name=Row width=400 height=100 duration=1\nlayer_add_shape name=Dot shape=rectangle width=20 height=20 color=#ffffff\nproperty_set property=position value=40,50", out );

	int32_t single = ink_in ( "Row", 0.0, 0, 400 );

	actions::script_run ( "shape_repeat copies=4 offset=100,0", out );

	bool copied = single == 400 && ink_in ( "Row", 0.0, 0, 400 ) == single * 4 && ink_in ( "Row", 0.0, 320, 360 ) == single && ink_in ( "Row", 0.0, 60, 120 ) == 0;

	actions::script_run ( "shape_repeat copies=2 offset=100,0 scale=50", out );

	bool shrunk = ink_in ( "Row", 0.0, 100, 200 ) == 100;

	actions::script_run ( "shape_repeat remove=true", out );

	bool alone = ink_in ( "Row", 0.0, 0, 400 ) == single;

	refused += actions::script_run ( "shape_repeat copies=0\nshape_repeat offset=1,2,3", out );
	comp::project_reset ( );

	return copied && shrunk && alone && refused == 4 && quarter && base::absolute ( length - 100.0f ) < 0.01f && whole && nothing && drawing && halfway && restored && second_half;
}

bool proof::transitions_bring_layers_in_and_out ( ) {
	base::writer out;

	comp::project_reset ( );

	if ( actions::script_run ( "comp_create name=Cut width=200 height=200 rate=10 duration=4\nlayer_add_solid name=Wall color=#ff0000\nlayer_set in=1 out=3\ntransition_add kind=linear_wipe at=in seconds=1\ntransition_add kind=iris_wipe at=out seconds=0.5", out ) != 0 )
		return false;

	const comp::composition* cut = comp::project_find ( "Cut" );
	draw::canvas frame;
	bool keyed = cut->layers [ 0 ].effects.count ( ) == 2 && cut->layers [ 0 ].effects [ 0 ].properties [ 0 ].keys.count ( ) == 2 && cut->layers [ 0 ].effects [ 1 ].properties [ 0 ].keys [ 0 ].time == 2.5;

	comp::compose_frame ( *cut, 1.5, frame, 0, false );

	bool half = frame.rgba [ ( 100 * 200 + 150 ) * 4 + 3 ] > 0.99f && frame.rgba [ ( 100 * 200 + 50 ) * 4 + 3 ] < 0.01f;

	comp::compose_frame ( *cut, 2.2, frame, 0, false );

	bool whole = frame.rgba [ ( 100 * 200 + 5 ) * 4 + 3 ] > 0.99f && frame.rgba [ ( 5 * 200 + 195 ) * 4 + 3 ] > 0.99f;

	comp::compose_frame ( *cut, 2.9, frame, 0, false );

	bool closing = frame.rgba [ ( 100 * 200 + 100 ) * 4 + 3 ] > 0.99f && frame.rgba [ ( 20 * 200 + 20 ) * 4 + 3 ] < 0.01f;
	const char* const kinds [ 9 ] = { "linear_wipe", "radial_wipe", "iris_wipe", "blinds", "checker_wipe", "dissolve", "gradient_wipe", "slide", "barn_doors" };
	bool ends = true;

	for ( const char* kind : kinds ) {
		draw::canvas shown;
		draw::canvas gone;
		float covered = 0.0f;
		float left = 0.0f;

		fx_picture ( shown );
		fx_picture ( gone );
		ends = ends && fx_run ( kind, shown, "progress", 0.0f ) && fx_run ( kind, gone, "progress", 100.0f );

		for ( int32_t i = 0; i < 64 * 48; i++ ) {
			covered += shown.rgba [ i * 4 + 3 ];
			left += gone.rgba [ i * 4 + 3 ];
		}

		ends = ends && covered > 32.0f * 24.0f * 0.97f && left < 32.0f * 24.0f * 0.03f;
	}

	int32_t refused = actions::script_run ( "transition_add kind=gaussian_blur\ntransition_add kind=slide at=sideways\ntransition_add kind=slide seconds=9", out );

	comp::project_reset ( );

	return keyed && half && whole && closing && ends && refused == 3;
}

bool proof::audio_survives_saving_and_export ( ) {
	media::sound made;
	media::sound read;
	base::list < uint8_t > file;
	base::writer path;
	base::writer saved;
	base::writer mixed;
	base::writer script;
	base::writer out;

	temp_path ( "slate_proof_beep.wav", path );
	temp_path ( "slate_proof_sound.slate", saved );
	temp_path ( "slate_proof_mix.wav", mixed );
	sound_tone ( made, 22050, 1, 500.0f, 0.5f, 0.6f );
	comp::project_reset ( );

	if ( !media::wav_write ( made, 16, file ) || !host::write_file ( path.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	script.add ( "comp_create name=Song width=64 height=64 duration=1\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_beep.wav\nproject_save path=\"" ).add ( saved.get ( ) ).add ( "\"\nproject_new\nproject_open path=\"" ).add ( saved.get ( ) ).add ( "\"\naudio_export path=\"" ).add ( mixed.get ( ) ).add ( "\" bits=16 rate=44100" );

	bool ran = actions::script_run ( script.get ( ), out ) == 0;
	comp::composition* song = comp::project_find ( "Song" );
	bool kept = song && song->layers.count ( ) == 1 && song->layers [ 0 ].kind == comp::layer_kind::AUDIO && song->layers [ 0 ].out_point == 0.5 && comp::project_now.media.count ( ) == 1 && comp::project_now.media [ 0 ].heard_rate == 22050 && comp::project_now.media [ 0 ].heard_channels == 1;
	bool written = host::read_file ( mixed.get ( ), file ) && media::wav_read ( file.data ( ), file.count ( ), read ) && read.rate == 44100 && read.channels == 2 && media::sound_frames ( read ) == 44100;
	media::sound_level loud = media::sound_measure ( read, 2000, 20000 );
	media::sound_level quiet = media::sound_measure ( read, 24000, 44000 );
	bool right = written && loud.peak > 0.58f && loud.peak < 0.62f && loud.peak_right > 0.58f && quiet.peak < 0.001f;

	host::remove_file ( path.get ( ) );
	host::remove_file ( saved.get ( ) );
	host::remove_file ( mixed.get ( ) );
	comp::project_reset ( );

	return ran && kept && right;
}