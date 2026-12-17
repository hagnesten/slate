#include "proof/output_proof/output_proof.h"
#include "templates/library/library.h"
#include "base/memory/memory.h"
#include "proof/matte_proof/matte_proof.h"
#include "proof/studio_proof/studio_proof.h"
#include "proof/workbench_proof/workbench_proof.h"
#include "output/queue/queue.h"
#include "output/keep/keep.h"
#include "output/preset/preset.h"
#include "media/video/mkv/mkv.h"
#include "workbench/playback/playback.h"
#include "workbench/views/inspector/inspector.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "studio/menus/menus.h"
#include "studio/finder/finder.h"
#include "studio/command/command.h"
#include "media/images/png/png.h"
#include "media/images/jpeg/jpeg.h"
#include "media/images/tiff/tiff.h"
#include "media/images/exr/exr.h"
#include "media/sound/wav/wav.h"
#include "media/sound/listen/listen.h"
#include "proof/sound_proof/sound_proof.h"
#include "comp/compose/compose.h"
#include "host/files/files.h"
#include "host/process/process.h"
#include "host/clock/clock.h"
#include "output/handoff/handoff.h"
#include "output/parts/parts.h"
#include "fx/shading/shading.h"
#include "host/vdec/vdec.h"
#include "media/video/avi/avi.h"
#include "host/threads/threads.h"
#include "actions/registry/registry.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool proof::playback_advances_and_loops ( ) {
	base::writer out;

	comp::project_reset ( );
	actions::script_run ( "comp_create name=Play rate=25 duration=2", out );

	comp::composition* play = comp::project_find ( "Play" );
	bool idle = !workbench::playback_step ( 1.0 ) && play->time == 0.0;

	workbench::playback_set ( true );
	workbench::playback_step ( 10.0 );
	workbench::playback_step ( 10.5 );

	bool moved = workbench::playback_now.playing && base::absolute ( static_cast < float > ( play->time - 0.5 ) ) < 0.0001f;

	workbench::playback_step ( 10.9 );
	workbench::playback_step ( 11.3 );
	workbench::playback_step ( 11.7 );
	workbench::playback_step ( 12.1 );

	bool looped = base::absolute ( static_cast < float > ( play->time - 0.1 ) ) < 0.001f;

	workbench::playback_step ( 99.0 );

	bool guarded = base::absolute ( static_cast < float > ( play->time - 0.1 ) ) < 0.001f;

	workbench::playback_set ( false );

	bool stopped = !workbench::playback_step ( 100.0 );

	comp::project_reset ( );
	workbench::playback_set ( true );

	bool refused = !workbench::playback_now.playing;

	return idle && moved && looped && guarded && stopped && refused;
}

bool proof::transport_shortcuts_move_the_playhead ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	draw::surface_size ( page, 1440, 900 );
	actions::script_run ( "comp_create name=Keys rate=10 duration=3\ncomp_time time=1", out );

	comp::composition* keys = comp::project_find ( "Keys" );

	key_frame ( page, host::key::RIGHT, 0, true, false, 0.0 );
	key_frame ( page, host::key::RIGHT, 0, true, false, 0.1 );

	bool forward = base::absolute ( static_cast < float > ( keys->time - 1.2 ) ) < 0.0001f;

	key_frame ( page, host::key::LEFT, 0, true, false, 0.2 );

	bool back = base::absolute ( static_cast < float > ( keys->time - 1.1 ) ) < 0.0001f;

	key_frame ( page, host::key::END, 0, false, false, 0.3 );

	bool ended = base::absolute ( static_cast < float > ( keys->time - 2.9 ) ) < 0.0001f;

	key_frame ( page, host::key::HOME, 0, false, false, 0.4 );

	bool started = keys->time == 0.0;

	key_frame ( page, host::key::SPACE, 0, false, false, 0.5 );

	bool playing = workbench::playback_now.playing;

	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 0.75 );
	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 1.0 );

	bool ran = keys->time > 0.2 && keys->time < 0.3;

	pointer_click ( page, 744.0f, 506.0f, 1.05 );

	bool paused = !workbench::playback_now.playing;
	int32_t refused = actions::script_run ( "comp_step to=middle", out );

	workbench::playback_set ( false );
	comp::project_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return forward && back && ended && started && playing && ran && paused && refused == 1;
}

bool proof::frame_names_follow_the_pattern ( ) {
	base::writer a;
	base::writer b;
	base::writer c;
	base::writer d;

	output::frame_path ( "out/shot_####.png", 7, a );
	output::frame_path ( "shot.png", 12, b );
	output::frame_path ( "C:/a.b/shot", 3, c );
	output::frame_path ( "f##.png", 123, d );

	return base::equal ( a.get ( ), "out/shot_0007.png" ) && base::equal ( b.get ( ), "shot_0012.png" ) && base::equal ( c.get ( ), "C:/a.b/shot_0003" ) && base::equal ( d.get ( ), "f123.png" );
}

bool proof::scenes_found_in_a_movie ( ) {
	base::writer out;
	base::writer movie;
	base::writer script;
	base::json args;
	base::json result;
	base::writer error;

	temp_path ( "slate_proof_scenes.mp4", movie );
	host::remove_file ( movie.get ( ) );
	comp::project_reset ( );
	output::queue_reset ( );
	script.add ( "comp_create name=Cuts width=96 height=64 duration=3 rate=10\nlayer_add_solid name=A color=#e6c34a\nlayer_set layer=A in=0 out=1\nlayer_add_solid name=B color=#2050c0\nlayer_set layer=B in=1 out=2\nlayer_add_solid name=C color=#20a060\nlayer_set layer=C in=2 out=3\nlayer_add_shape name=Dot shape=ellipse width=12 color=#ffffff\nkey_add layer=Dot property=position time=0 value=10,32\nkey_add layer=Dot property=position time=3 value=86,32\nrender_add path=\"" ).add ( movie.get ( ) ).add ( "\"\nrender_start here=true\nfootage_import path=\"" ).add ( movie.get ( ) ).add ( "\"" );

	if ( actions::script_run ( script.get ( ), out ) != 0 ) {
		host::remove_file ( movie.get ( ) );

		return false;
	}

	base::json_put ( args, "footage", "slate_proof_scenes.mp4" );

	bool found = actions::registry_call ( "footage_scenes", args, result, error );
	const base::json* cuts = base::json_find ( result, "cuts" );
	bool right = found && cuts && cuts->items.count ( ) == 2 && base::absolute ( static_cast < float > ( cuts->items [ 0 ].number - 1.0 ) ) < 0.01f && base::absolute ( static_cast < float > ( cuts->items [ 1 ].number - 2.0 ) ) < 0.01f;
	base::json span_args;
	base::json span;

	base::json_put ( span_args, "footage", "slate_proof_scenes.mp4" );
	base::json_put ( span_args, "time", 0.5 );

	bool spanned = actions::registry_call ( "footage_span", span_args, span, error ) && base::absolute ( static_cast < float > ( base::json_number ( span, "shot_end", 0.0 ) - 1.0 ) ) < 0.01f && base::absolute ( static_cast < float > ( base::json_number ( span, "clean_after", 0.0 ) - 0.5 ) ) < 0.01f;
	bool layered = actions::script_run ( "comp_create name=Use width=96 height=64 duration=6 rate=10\nlayer_add_footage footage=slate_proof_scenes.mp4 name=Clip", out ) == 0;
	base::json layer_args;
	base::json plain;
	base::json stretched;
	base::json trimmed;

	base::json_put ( layer_args, "layer", "Clip" );

	bool listed = layered && actions::registry_call ( "layer_cuts", layer_args, plain, error );
	const base::json* plain_cuts = base::json_find ( plain, "cuts" );
	bool plain_right = listed && plain_cuts && plain_cuts->items.count ( ) == 2 && base::absolute ( static_cast < float > ( plain_cuts->items [ 0 ].number - 1.0 ) ) < 0.06f && base::absolute ( static_cast < float > ( plain_cuts->items [ 1 ].number - 2.0 ) ) < 0.06f && !base::json_flag ( plain, "clean", true );
	bool slowed = actions::script_run ( "layer_stretch layer=Clip stretch=200\nlayer_set layer=Clip in=0 out=6", out ) == 0 && actions::registry_call ( "layer_cuts", layer_args, stretched, error );
	const base::json* slow_cuts = base::json_find ( stretched, "cuts" );
	bool slow_right = slowed && slow_cuts && slow_cuts->items.count ( ) == 2 && base::absolute ( static_cast < float > ( slow_cuts->items [ 0 ].number - 2.0 ) ) < 0.11f && base::absolute ( static_cast < float > ( slow_cuts->items [ 1 ].number - 4.0 ) ) < 0.11f;
	bool clean = actions::script_run ( "layer_set layer=Clip in=2.2 out=3.8", out ) == 0 && actions::registry_call ( "layer_cuts", layer_args, trimmed, error ) && base::json_flag ( trimmed, "clean", false );
	bool refused = actions::script_run ( "footage_span footage=slate_proof_scenes.mp4 time=99", out ) != 0 && actions::script_run ( "layer_add_solid name=Flat\nlayer_cuts layer=Flat", out ) != 0;

	host::remove_file ( movie.get ( ) );
	output::queue_reset ( );
	comp::project_reset ( );

	return right && spanned && plain_right && slow_right && clean && refused;
}

bool proof::renders_run_in_another_process ( ) {
	base::writer out;
	base::writer movie;
	base::writer script;
	base::json none;
	base::json result;
	base::writer error;

	if ( !host::process_available ( ) )
		return true;

	temp_path ( "slate_proof_handoff.mp4", movie );
	host::remove_file ( movie.get ( ) );
	comp::project_reset ( );
	output::queue_reset ( );
	script.add ( "comp_create name=Away width=96 height=64 duration=1 rate=10\nlayer_add_shape name=Disc shape=ellipse width=40 color=#e6c34a\nrender_add path=\"" ).add ( movie.get ( ) ).add ( "\"" );

	if ( actions::script_run ( script.get ( ), out ) != 0 )
		return false;

	output::handoff_allowed = true;
	none.kind = base::json_kind::OBJECT;

	bool handed = actions::registry_call ( "render_start", none, result, error ) && base::json_flag ( result, "background", false );
	bool returned_at_once = handed && output::handoff_now.active && output::queue_now.jobs [ 0 ].state == output::job_state::RENDERING;
	int32_t most = 0;
	double began = host::seconds_now ( );

	while ( output::handoff_now.active && host::seconds_now ( ) - began < 60.0 ) {
		output::handoff_step ( );
		most = base::most ( most, output::queue_now.jobs [ 0 ].done );
		host::sleep_for ( 0.02 );
	}

	output::handoff_allowed = false;

	if ( output::handoff_now.active )
		output::handoff_stop ( );

	bool finished = output::queue_now.jobs [ 0 ].state == output::job_state::DONE && most == 10;
	bool written = host::file_exists ( movie.get ( ) );

	host::remove_file ( movie.get ( ) );
	output::queue_reset ( );
	comp::project_reset ( );

	return returned_at_once && finished && written;
}

bool proof::renders_split_across_processes ( ) {
	base::writer out;
	base::writer whole;
	base::writer split;
	base::writer script;
	base::json none;
	base::json result;
	base::writer error;
	media::film one;
	media::film two;

	if ( !host::process_available ( ) )
		return true;

	media::sound made;
	base::list < uint8_t > file;
	base::writer tone;

	temp_path ( "slate_proof_whole.mp4", whole );
	temp_path ( "slate_proof_split.mp4", split );
	temp_path ( "slate_proof_slices.wav", tone );
	host::remove_file ( whole.get ( ) );
	host::remove_file ( split.get ( ) );
	comp::project_reset ( );
	output::queue_reset ( );
	output::preset_reset ( );
	sound_tone ( made, 48000, 2, 440.0f, 4.0f, 0.5f );

	if ( !media::wav_write ( made, 16, file ) || !host::write_file ( tone.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	script.add ( "comp_create name=Slices width=96 height=64 duration=4 rate=30\nlayer_add_solid name=Ground color=#203040 width=96 height=64\nlayer_add_shape name=Disc shape=ellipse width=30 color=#e6c34a\nkey_add property=position time=0 value=10,32\nkey_add property=position time=4 value=86,32\nfootage_import path=\"" ).add ( tone.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_slices.wav\nrender_add path=\"" ).add ( whole.get ( ) ).add ( "\"\nrender_start here=true" );

	if ( actions::script_run ( script.get ( ), out ) != 0 )
		return false;

	output::queue_reset ( );
	script.clear ( );
	script.add ( "render_add path=\"" ).add ( split.get ( ) ).add ( "\"" );

	if ( actions::script_run ( script.get ( ), out ) != 0 )
		return false;

	output::handoff_allowed = true;
	none.kind = base::json_kind::OBJECT;

	bool handed = actions::registry_call ( "render_start", none, result, error ) && base::json_flag ( result, "background", false );
	bool sliced = handed && ( host::share_cores ( ) < 2 || output::handoff_now.tasks.count ( ) == output::parts_count ( output::queue_now.jobs [ 0 ], output::handoff_now.cores ) + 1 );
	double began = host::seconds_now ( );

	while ( output::handoff_now.active && host::seconds_now ( ) - began < 120.0 ) {
		output::handoff_step ( );
		host::sleep_for ( 0.02 );
	}

	output::handoff_allowed = false;

	if ( output::handoff_now.active )
		output::handoff_stop ( );

	bool finished = output::queue_now.jobs [ 0 ].state == output::job_state::DONE && output::queue_now.jobs [ 0 ].done == 120;
	bool read = host::read_file ( whole.get ( ), one.file ) && media::mov_read ( one ) && host::read_file ( split.get ( ), two.file ) && media::mov_read ( two );
	bool counted = read && one.frames.count ( ) == 120 && two.frames.count ( ) == 120 && two.width == 96 && two.height == 64;
	bool heard = read && two.audio.rate == 48000 && media::sound_frames ( two.audio ) > 0 && media::sound_frames ( two.audio ) == media::sound_frames ( one.audio );

	for ( int32_t i = 0; heard && i < one.audio.samples.count ( ); i += 997 )
		heard = base::absolute ( one.audio.samples [ i ] - two.audio.samples [ i ] ) < 0.001f;
	bool tidy = true;
	double worst = 0.0;
	for ( int32_t f = 0; counted && f < 120; f++ ) {
		media::picture a;
		media::picture b;
		double total = 0.0;

		if ( !media::film_picture ( one, f, a ) || !media::film_picture ( two, f, b ) || a.rgba.count ( ) != b.rgba.count ( ) ) {
			counted = false;

			break;
		}

		for ( int32_t i = 0; i < a.rgba.count ( ); i++ )
			total += base::magnitude ( static_cast < int32_t > ( a.rgba [ i ] ) - static_cast < int32_t > ( b.rgba [ i ] ) );

		worst = base::most ( worst, total / static_cast < double > ( a.rgba.count ( ) ) );
	}

	for ( int32_t k = 0; k < output::parts_most; k++ ) {
		base::writer path;

		output::parts_path ( output::queue_now.jobs [ 0 ], k, path );
		tidy = tidy && !host::file_exists ( path.get ( ) );
	}

	host::remove_file ( whole.get ( ) );
	host::remove_file ( split.get ( ) );
	host::remove_file ( tone.get ( ) );
	output::queue_reset ( );
	comp::project_reset ( );

	return sliced && finished && counted && heard && worst < 6.0 && tidy;
}

int32_t proof::part_files ( const output::job& which ) {
	int32_t found = 0;

	for ( int32_t k = 0; k < output::parts_most; k++ ) {
		base::writer path;

		output::parts_path ( which, k, path );
		found += host::file_exists ( path.get ( ) ) ? 1 : 0;
	}

	return found;
}

bool proof::handoff_until ( double seconds, int32_t job, int32_t finished_parts ) {
	double began = host::seconds_now ( );

	while ( output::handoff_now.active && host::seconds_now ( ) - began < seconds ) {
		int32_t done = 0;

		output::handoff_step ( );

		for ( const output::handoff_task& each : output::handoff_now.tasks )
			done += each.job == job && each.part >= 0 && each.state == output::task_state::DONE ? 1 : 0;

		if ( finished_parts > 0 && done >= finished_parts )
			return true;

		host::sleep_for ( 0.01 );
	}

	return !output::handoff_now.active;
}

bool proof::renders_pause_resume_and_cancel ( ) {
	base::writer out;
	base::writer movie;
	base::writer other;
	base::writer script;
	media::film read;

	if ( !host::process_available ( ) || host::share_cores ( ) < 2 )
		return true;

	temp_path ( "slate_proof_pause.mp4", movie );
	temp_path ( "slate_proof_cancel.mp4", other );
	host::remove_file ( movie.get ( ) );
	host::remove_file ( other.get ( ) );
	comp::project_reset ( );
	output::queue_reset ( );
	output::preset_reset ( );
	script.add ( "comp_create name=Long width=160 height=90 duration=8 rate=30\nlayer_add_solid name=Ground color=#203040 width=160 height=90\nlayer_add_shape name=Disc shape=ellipse width=30 color=#e6c34a\nkey_add layer=Disc property=position time=0 value=10,45\nkey_add layer=Disc property=position time=8 value=150,45\neffect_add layer=Disc effect=gaussian_blur radius=6\nrender_add path=\"" ).add ( movie.get ( ) ).add ( "\"" );

	if ( actions::script_run ( script.get ( ), out ) != 0 )
		return false;

	output::handoff_allowed = true;
	output::handoff_most = 1;

	bool started = actions::script_run ( "render_start wait=false", out ) == 0 && output::handoff_now.active;
	bool waited = started && handoff_until ( 120.0, 0, 1 );
	bool paused = waited && actions::script_run ( "render_pause", out ) == 0 && output::queue_now.jobs [ 0 ].state == output::job_state::PAUSED;

	handoff_until ( 30.0, 0, 0 );

	int32_t kept = part_files ( output::queue_now.jobs [ 0 ] );
	int32_t planned = output::queue_now.jobs [ 0 ].parts;
	bool held = paused && kept >= 1 && kept < planned && !host::file_exists ( movie.get ( ) );
	bool resumed = held && actions::script_run ( "render_resume wait=false", out ) == 0 && output::handoff_now.active;
	int32_t reused = 0;

	for ( const output::handoff_task& each : output::handoff_now.tasks )
		reused += each.part >= 0 && each.state == output::task_state::DONE ? 1 : 0;

	bool finished = resumed && reused == kept && handoff_until ( 180.0, 0, 0 ) && output::queue_now.jobs [ 0 ].state == output::job_state::DONE;
	bool whole = finished && host::read_file ( movie.get ( ), read.file ) && media::mov_read ( read ) && read.frames.count ( ) == 240 && part_files ( output::queue_now.jobs [ 0 ] ) == 0;

	script.clear ( );
	script.add ( "render_add path=\"" ).add ( other.get ( ) ).add ( "\"\nrender_start wait=false" );

	bool again = actions::script_run ( script.get ( ), out ) == 0 && output::handoff_now.active;
	uint64_t second = output::queue_now.jobs.count ( ) > 1 ? output::queue_now.jobs [ 1 ].id : 0;
	base::writer remove;
	base::writer cancel;

	remove.add ( "render_remove job=" ).number ( static_cast < int64_t > ( second ) );
	cancel.add ( "render_cancel job=" ).number ( static_cast < int64_t > ( second ) );

	bool busy = again && handoff_until ( 60.0, 1, 1 );
	bool refused = busy && actions::script_run ( remove.get ( ), out ) == 1;
	bool canceled = refused && actions::script_run ( cancel.get ( ), out ) == 0 && output::queue_now.jobs [ 1 ].state == output::job_state::CANCELED;

	handoff_until ( 30.0, 1, 0 );

	bool tidy = canceled && part_files ( output::queue_now.jobs [ 1 ] ) == 0 && !host::file_exists ( other.get ( ) );

	output::handoff_allowed = false;
	output::handoff_most = 0;

	if ( output::handoff_now.active )
		output::handoff_stop ( );

	host::remove_file ( movie.get ( ) );
	host::remove_file ( other.get ( ) );
	output::queue_reset ( );
	comp::project_reset ( );

	return started && waited && paused && held && resumed && finished && whole && again && busy && refused && canceled && tidy;
}

bool proof::background_renders_carry_settings ( ) {
	base::writer out;
	base::writer whole;
	base::writer split;
	base::writer script;
	base::writer error;
	media::film one;
	media::film two;
	base::list < uint8_t > text;

	if ( !host::process_available ( ) )
		return true;

	bool gpu = fx::shading_ready ( );
	bool hardware = host::vdec_now.enabled;

	temp_path ( "slate_proof_carry_whole.mp4", whole );
	temp_path ( "slate_proof_carry_split.mp4", split );
	comp::project_reset ( );
	output::queue_reset ( );
	output::preset_reset ( );
	script.add ( "comp_create name=Carry width=96 height=64 duration=2 rate=30\nlayer_add_solid name=Ground color=#203040 width=96 height=64\nlayer_add_shape name=Disc shape=ellipse width=30 color=#e6c34a\nkey_add layer=Disc property=position time=0 value=10,32\nkey_add layer=Disc property=position time=2 value=86,32\neffect_add layer=Disc effect=gaussian_blur radius=5\neffect_add layer=Disc effect=glow\n" );
	script.add ( gpu ? "render_device device=gpu\n" : "" ).add ( "render_add quality=100 path=\"" ).add ( whole.get ( ) ).add ( "\"\nrender_start here=true" );

	if ( actions::script_run ( script.get ( ), out ) != 0 )
		return false;

	host::vdec_now.enabled = false;
	output::queue_reset ( );
	script.clear ( );
	script.add ( "render_add quality=100 path=\"" ).add ( split.get ( ) ).add ( "\"" );
	actions::script_run ( script.get ( ), out );
	output::handoff_allowed = true;

	bool handed = output::handoff_start ( error ) == 1 && !output::handoff_now.tasks.empty ( );
	bool carried = handed && host::read_file ( output::handoff_now.tasks [ 0 ].script.get ( ), text );

	text.push ( 0 );
	carried = carried && base::find ( reinterpret_cast < const char* > ( text.data ( ) ), "video_hardware on=false" ) >= 0 && ( !gpu || base::find ( reinterpret_cast < const char* > ( text.data ( ) ), "render_device device=gpu" ) >= 0 );

	double began = host::seconds_now ( );

	while ( output::handoff_now.active && host::seconds_now ( ) - began < 120.0 ) {
		output::handoff_step ( );
		host::sleep_for ( 0.02 );
	}

	output::handoff_allowed = false;
	host::vdec_now.enabled = hardware;
	fx::shading_now.device = fx::render_device::PROCESSOR;

	bool read = host::read_file ( whole.get ( ), one.file ) && media::mov_read ( one ) && host::read_file ( split.get ( ), two.file ) && media::mov_read ( two ) && one.frames.count ( ) == 60 && two.frames.count ( ) == 60;
	double worst = 0.0;

	for ( int32_t f = 0; read && f < 60; f++ ) {
		media::picture a;
		media::picture b;
		double total = 0.0;

		if ( !media::film_picture ( one, f, a ) || !media::film_picture ( two, f, b ) || a.rgba.count ( ) != b.rgba.count ( ) ) {
			read = false;

			break;
		}

		for ( int32_t i = 0; i < a.rgba.count ( ); i++ )
			total += base::magnitude ( static_cast < int32_t > ( a.rgba [ i ] ) - static_cast < int32_t > ( b.rgba [ i ] ) );

		if ( f < 28 )
			worst = base::most ( worst, total / static_cast < double > ( a.rgba.count ( ) ) );
	}

	host::remove_file ( whole.get ( ) );
	host::remove_file ( split.get ( ) );
	output::queue_reset ( );
	comp::project_reset ( );

	return carried && read && worst == 0.0;
}

bool proof::split_renders_cover_formats ( ) {
	if ( !host::process_available ( ) || host::share_cores ( ) < 2 )
		return true;

	media::sound made;
	base::list < uint8_t > file;
	base::writer tone;
	base::writer out;
	bool good = true;

	temp_path ( "slate_proof_split_tone.wav", tone );
	sound_tone ( made, 48000, 2, 330.0f, 31.0f, 0.4f );

	if ( !media::wav_write ( made, 16, file ) || !host::write_file ( tone.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	const char* const names [ 7 ] = { "slate_proof_split_a.mp4", "slate_proof_split_b.mov", "slate_proof_split_c.mkv", "slate_proof_split_d.mp4", "slate_proof_split_e.mp4", "slate_proof_split_f.mov", "slate_proof_split_g.mp4" };
	const char* const extras [ 7 ] = { "", "", "", "", "width=64 height=36", "rate=24", "" };
	const double durations [ 7 ] = { 2.0333, 2.0333, 2.0333, 2.0, 2.0, 3.0, 30.0 };
	const bool loud [ 7 ] = { true, true, true, false, true, true, true };
	const int32_t frames [ 7 ] = { 61, 61, 61, 60, 60, 72, 900 };
	const int32_t widths [ 7 ] = { 96, 96, 96, 96, 64, 96, 96 };

	for ( int32_t c = 0; c < 7 && good; c++ ) {
		base::writer movie;
		base::writer script;
		media::film read;

		temp_path ( names [ c ], movie );
		host::remove_file ( movie.get ( ) );
		comp::project_reset ( );
		output::queue_reset ( );
		output::preset_reset ( );
		script.add ( "comp_create name=Cover width=96 height=64 rate=30 duration=" ).fixed ( durations [ c ], 4 ).add ( "\nlayer_add_shape name=Disc shape=ellipse width=30 color=#e6c34a\nkey_add layer=Disc property=position time=0 value=10,32\nkey_add layer=Disc property=position time=2 value=86,32\n" );

		if ( loud [ c ] )
			script.add ( "footage_import path=\"" ).add ( tone.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_split_tone.wav\n" );

		script.add ( "render_add path=\"" ).add ( movie.get ( ) ).add ( "\" " ).add ( extras [ c ] ).add ( "\nrender_start processes=true" );

		bool ran = actions::script_run ( script.get ( ), out ) == 0 && output::queue_now.jobs.count ( ) == 1 && output::queue_now.jobs [ 0 ].state == output::job_state::DONE;
		bool boxed = base::find ( names [ c ], ".mkv" ) >= 0;
		bool opened = ran && host::read_file ( movie.get ( ), read.file ) && ( boxed ? media::mkv_read ( read ) : media::mov_read ( read ) );
		bool counted = opened && read.frames.count ( ) == frames [ c ] && read.width == widths [ c ];
		bool heard = !loud [ c ] || ( opened && media::sound_frames ( read.audio ) > 0 && base::absolute ( static_cast < float > ( static_cast < double > ( media::sound_frames ( read.audio ) ) / 48000.0 - static_cast < double > ( frames [ c ] ) / ( c == 5 ? 24.0 : 30.0 ) ) ) < 0.05f );
		bool quiet = loud [ c ] || ( opened && media::sound_frames ( read.audio ) == 0 );
		bool tidy = output::queue_now.jobs.count ( ) == 1 && part_files ( output::queue_now.jobs [ 0 ] ) == 0;

		good = counted && heard && quiet && tidy;
		host::remove_file ( movie.get ( ) );
	}

	host::remove_file ( tone.get ( ) );
	output::queue_reset ( );
	comp::project_reset ( );

	return good;
}

bool proof::renders_finish_without_a_window ( ) {
	base::writer out;
	base::writer movie;
	base::writer project;
	base::writer marker;
	base::writer script;
	base::writer command;
	media::film read;

	if ( !host::process_available ( ) )
		return true;

	temp_path ( "slate_proof_headless.mp4", movie );
	temp_path ( "slate_proof_detach.slate", project );
	temp_path ( "slate_proof_detach.txt", script );
	temp_path ( "slate_proof_detached.slate", marker );
	host::remove_file ( movie.get ( ) );
	host::remove_file ( marker.get ( ) );
	comp::project_reset ( );
	output::queue_reset ( );
	command.add ( "comp_create name=Away width=96 height=64 duration=4 rate=30\nlayer_add_shape name=Disc shape=ellipse width=30 color=#e6c34a\nkey_add layer=Disc property=position time=0 value=10,32\nkey_add layer=Disc property=position time=4 value=86,32\nrender_add path=\"" ).add ( movie.get ( ) ).add ( "\"\nrender_start processes=true" );

	bool rendered = actions::script_run ( command.get ( ), out ) == 0 && !output::handoff_now.active && output::queue_now.jobs.count ( ) == 1 && output::queue_now.jobs [ 0 ].state == output::job_state::DONE;
	bool movie_ok = rendered && host::read_file ( movie.get ( ), read.file ) && media::mov_read ( read ) && read.frames.count ( ) == 120;
	base::writer self;
	base::list < base::text > arguments;

	command.clear ( );
	command.add ( "comp_create name=Later width=32 height=32\nproject_save path=\"" ).add ( marker.get ( ) ).add ( "\"\n" );

	bool written = host::process_self ( self ) && host::write_file ( script.get ( ), command.get ( ), command.size ( ) );

	arguments.push ( base::text ( self.get ( ) ) );
	arguments.push ( base::text ( "--script" ) );
	arguments.push ( base::text ( script.get ( ) ) );

	bool detached = written && host::process_detach ( arguments );
	double began = host::seconds_now ( );

	while ( detached && !host::file_exists ( marker.get ( ) ) && host::seconds_now ( ) - began < 60.0 )
		host::sleep_for ( 0.05 );

	bool outlived = detached && host::file_exists ( marker.get ( ) );

	host::sleep_for ( 0.2 );
	host::remove_file ( movie.get ( ) );
	host::remove_file ( script.get ( ) );
	host::remove_file ( marker.get ( ) );
	host::remove_file ( project.get ( ) );
	output::queue_reset ( );
	comp::project_reset ( );

	return rendered && movie_ok && outlived;
}

bool proof::exports_set_resolution_and_rate ( ) {
	base::writer out;
	base::writer pattern;
	base::writer movie;
	base::writer script;
	base::list < uint8_t > file;
	media::picture read;
	media::film film;
	base::json kept;
	bool framed = true;

	temp_path ( "slate_proof_shape_##.png", pattern );
	temp_path ( "slate_proof_shape.mkv", movie );
	comp::project_reset ( );
	output::queue_reset ( );
	output::preset_reset ( );
	script.add ( "comp_create name=Wide width=64 height=36 rate=10 duration=1\nlayer_add_solid name=Fill color=#ff0000 width=64 height=36\nrender_add path=\"" ).add ( pattern.get ( ) ).add ( "\" width=32 height=32 rate=20\nrender_add path=\"" ).add ( movie.get ( ) ).add ( "\" codec=jpeg resolution=720p fit=fill rate=5\nrender_start" );

	bool ran = actions::script_run ( script.get ( ), out ) == 0 && output::queue_now.jobs.count ( ) == 2;
	bool counted = ran && output::queue_now.jobs [ 0 ].total == 20 && output::queue_now.jobs [ 1 ].total == 5;

	for ( int32_t i = 0; counted && i < 20; i++ ) {
		base::writer name;

		output::frame_path ( pattern.get ( ), i, name );
		framed = framed && host::read_file ( name.get ( ), file ) && media::png_read ( file.data ( ), file.count ( ), read ) && read.width == 32 && read.height == 32;

		if ( framed && i == 0 )
			framed = read.rgba [ ( 2 * 32 + 16 ) * 4 + 3 ] == 0 && read.rgba [ ( 16 * 32 + 16 ) * 4 ] == 255 && read.rgba [ ( 16 * 32 + 16 ) * 4 + 3 ] == 255;

		host::remove_file ( name.get ( ) );
	}

	bool moved = counted && host::read_file ( movie.get ( ), film.file ) && media::mkv_read ( film ) && film.width == 1280 && film.height == 720 && film.frames.count ( ) == 5 && film.rate > 4.99 && film.rate < 5.01;

	host::remove_file ( movie.get ( ) );
	output::queue_keep_write ( kept );
	output::queue_keep_read ( kept );

	bool remembered = output::queue_now.jobs.count ( ) == 2 && output::queue_now.jobs [ 1 ].width == 1280 && output::queue_now.jobs [ 1 ].rate == 5.0 && output::queue_now.jobs [ 1 ].fit == 1;
	bool preset = actions::script_run ( "render_preset resolution=vertical rate=23.976 fit=fill", out ) == 0 && output::preset_now.width == 1080 && output::preset_now.height == 1920 && output::preset_now.fit == 1 && output::preset_now.rate > 23.97;
	int32_t refused = actions::script_run ( "render_add path=odd.mp4 width=101 height=100\nrender_add path=x.mp4 resolution=8k\nrender_add path=x.mp4 rate=500\nrender_add path=x.mp4 fit=squash\nrender_preset width=20", out );

	output::queue_reset ( );
	output::preset_reset ( );
	comp::project_reset ( );

	return ran && counted && framed && moved && remembered && preset && refused == 5;
}

bool proof::queue_writes_sequences_and_gifs ( ) {
	base::writer out;
	base::writer movie;
	base::writer pattern;
	base::writer script;
	base::list < uint8_t > file;
	media::picture read;
	bool frames = true;

	temp_path ( "slate_proof_movie.gif", movie );
	temp_path ( "slate_proof_frame_##.png", pattern );
	comp::project_reset ( );
	output::queue_reset ( );
	script.add ( "comp_create name=Out width=120 height=80 rate=10 duration=1\nlayer_add_solid name=Dot color=#ff0000 width=20 height=20\nkey_add property=position time=0 value=10,40\nkey_add property=position time=1 value=110,40\nrender_add path=\"" ).add ( movie.get ( ) ).add ( "\"\nrender_add path=\"" ).add ( pattern.get ( ) ).add ( "\" from=0 to=0.4 scale=50\nrender_start" );

	if ( actions::script_run ( script.get ( ), out ) != 0 || output::queue_now.jobs.count ( ) != 2 )
		return false;

	bool finished = output::queue_now.jobs [ 0 ].state == output::job_state::DONE && output::queue_now.jobs [ 0 ].done == 10 && output::queue_now.jobs [ 1 ].state == output::job_state::DONE && output::queue_now.jobs [ 1 ].done == 4;
	bool gif = host::read_file ( movie.get ( ), file ) && file.count ( ) > 200 && file [ 0 ] == 'G' && file [ 6 ] == 120 && file [ 8 ] == 80 && file [ file.count ( ) - 1 ] == 0x3B;
	int32_t pictures = 0;

	for ( int32_t i = 13; gif && i < file.count ( ) - 1; ) {
		if ( file [ i ] == 0x21 ) {
			i += 2;

			while ( file [ i ] != 0 )
				i += file [ i ] + 1;

			i++;
		} else if ( file [ i ] == 0x2C ) {
			pictures++;
			i += 10 + 768 + 1;

			while ( file [ i ] != 0 )
				i += file [ i ] + 1;

			i++;
		} else {
			gif = false;
		}
	}

	for ( int32_t i = 0; i < 4; i++ ) {
		base::writer name;

		output::frame_path ( pattern.get ( ), i, name );
		frames = frames && host::read_file ( name.get ( ), file ) && media::png_read ( file.data ( ), file.count ( ), read ) && read.width == 60 && read.height == 40;

		if ( frames && i == 0 )
			frames = read.rgba [ ( 20 * 60 + 5 ) * 4 ] == 255 && read.rgba [ ( 20 * 60 + 5 ) * 4 + 1 ] == 0 && read.rgba [ ( 20 * 60 + 40 ) * 4 ] == 0;

		host::remove_file ( name.get ( ) );
	}

	host::remove_file ( movie.get ( ) );

	int32_t refused = actions::script_run ( "render_add path=movie.flv format=flv\nrender_add path=x.gif from=2 to=1\nrender_add path=x.png format=gif\nrender_start\nrender_remove job=99", out );
	bool cleared = actions::script_run ( "render_remove", out ) == 0 && output::queue_now.jobs.empty ( );

	comp::project_reset ( );
	output::queue_reset ( );

	return finished && gif && pictures == 10 && frames && refused == 5 && cleared;
}

bool proof::queue_writes_h264_movies ( ) {
	base::writer out;
	base::writer plain;
	base::writer quick;
	base::writer script;
	base::list < uint8_t > file;
	base::list < uint8_t > other;

	temp_path ( "slate_proof_coded.mp4", plain );
	temp_path ( "slate_proof_coded.mov", quick );
	comp::project_reset ( );
	output::queue_reset ( );
	script.add ( "comp_create name=Out width=97 height=64 rate=10 duration=0.5\ncomp_set background=#102030\nlayer_add_solid name=Dot color=#ff0000 width=20 height=20\nrender_add path=\"" ).add ( plain.get ( ) ).add ( "\" quality=70\nrender_add path=\"" ).add ( quick.get ( ) ).add ( "\" codec=h264\nrender_start" );

	bool ran = actions::script_run ( script.get ( ), out ) == 0 && output::queue_now.jobs.count ( ) == 2 && output::queue_now.jobs [ 0 ].state == output::job_state::DONE && output::queue_now.jobs [ 1 ].state == output::job_state::DONE && output::queue_now.jobs [ 0 ].codec.is ( "h264" ) && output::queue_now.jobs [ 0 ].coder.machine.empty ( );
	bool boxed = ran && host::read_file ( plain.get ( ), file ) && file.count ( ) > 600 && file.count ( ) < 20000 && media::mov_number ( file.data ( ) + 8, 4 ) == media::mov_name ( "isom" ) && host::read_file ( quick.get ( ), other ) && other.count ( ) > 600 && media::mov_number ( other.data ( ) + 8, 4 ) == media::mov_name ( "qt  " );
	int32_t tracks = 0;
	int32_t sized = 0;

	for ( int32_t i = 0; boxed && i + 32 < file.count ( ); i++ ) {
		tracks += media::mov_number ( file.data ( ) + i, 4 ) == media::mov_name ( "avc1" ) && media::mov_number ( file.data ( ) + i + 28, 2 ) == 98 && media::mov_number ( file.data ( ) + i + 30, 2 ) == 64 ? 1 : 0;
		sized += media::mov_number ( file.data ( ) + i, 4 ) == media::mov_name ( "stsz" ) && media::mov_number ( file.data ( ) + i + 12, 4 ) == 5 ? 1 : 0;
	}

	base::writer again;
	draw::canvas seen;

	again.add ( "comp_create name=Back width=98 height=64 rate=10 duration=0.5\nfootage_import path=\"" ).add ( plain.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_coded.mp4\nfootage_import path=\"" ).add ( quick.get ( ) ).add ( "\"" );

	bool returned = actions::script_run ( again.get ( ), out ) == 0 && comp::project_find ( "Back" ) && comp::project_find ( "Back" )->layers.count ( ) == 1 && comp::project_find ( "Back" )->layers [ 0 ].width == 98.0f;

	if ( returned ) {
		comp::compose_frame ( *comp::project_find ( "Back" ), 0.25, seen );

		uint32_t middle = draw::canvas_pixel ( seen, 48, 32 );
		uint32_t corner = draw::canvas_pixel ( seen, 5, 5 );

		returned = ( middle >> 16 & 255 ) > 235 && ( middle >> 8 & 255 ) < 20 && ( middle & 255 ) < 20 && base::absolute ( static_cast < int32_t > ( corner >> 16 & 255 ) - 0x10 ) < 6 && base::absolute ( static_cast < int32_t > ( corner & 255 ) - 0x30 ) < 6;
	}

	host::remove_file ( plain.get ( ) );
	host::remove_file ( quick.get ( ) );

	int32_t refused = actions::script_run ( "render_add path=x.avi codec=h264\nrender_add path=x.mp4 codec=jpeg\nrender_add path=x.mov codec=vp9", out );

	comp::project_reset ( );
	output::queue_reset ( );

	return ran && boxed && tracks == 1 && sized == 1 && returned && refused == 3;
}

bool proof::queue_writes_jpeg_frames ( ) {
	base::writer out;
	base::writer pattern;
	base::writer single;
	base::writer script;
	base::list < uint8_t > file;
	media::picture read;
	bool frames = true;

	temp_path ( "slate_proof_lossy_##.jpg", pattern );
	temp_path ( "slate_proof_still.jpeg", single );
	comp::project_reset ( );
	output::queue_reset ( );
	script.add ( "comp_create name=Out width=120 height=80 rate=10 duration=1\ncomp_set background=#102030\nlayer_add_solid name=Dot color=#ff0000 width=40 height=40\nrender_add path=\"" ).add ( pattern.get ( ) ).add ( "\" from=0 to=0.2 quality=85\nrender_start\nrender_frame path=\"" ).add ( single.get ( ) ).add ( "\" inline=false" );

	if ( actions::script_run ( script.get ( ), out ) != 0 || output::queue_now.jobs.count ( ) != 1 )
		return false;

	bool finished = output::queue_now.jobs [ 0 ].state == output::job_state::DONE && output::queue_now.jobs [ 0 ].done == 2 && output::queue_now.jobs [ 0 ].format.is ( "jpg" );

	for ( int32_t i = 0; i < 2; i++ ) {
		base::writer name;

		output::frame_path ( pattern.get ( ), i, name );
		frames = frames && host::read_file ( name.get ( ), file ) && media::jpeg_read ( file.data ( ), file.count ( ), read ) && read.width == 120 && read.height == 80;
		frames = frames && read.rgba [ ( 40 * 120 + 60 ) * 4 ] > 235 && read.rgba [ ( 40 * 120 + 60 ) * 4 + 1 ] < 20 && read.rgba [ ( 5 * 120 + 5 ) * 4 + 2 ] > 36 && read.rgba [ ( 5 * 120 + 5 ) * 4 + 2 ] < 60;
		host::remove_file ( name.get ( ) );
	}

	base::writer again;

	again.add ( "footage_import path=\"" ).add ( single.get ( ) ).add ( "\"" );

	bool still = host::read_file ( single.get ( ), file ) && media::jpeg_is ( file.data ( ), file.count ( ) ) && actions::script_run ( again.get ( ), out ) == 0 && comp::project_now.media.count ( ) == 1 && comp::project_now.media [ 0 ].pixels.width == 120;
	int32_t refused = actions::script_run ( "render_add path=x.jpg quality=0\nrender_add path=x.png format=jpg", out );

	host::remove_file ( single.get ( ) );
	comp::project_reset ( );
	output::queue_reset ( );

	return finished && frames && still && refused == 2;
}

bool proof::queue_writes_float_frames ( ) {
	base::writer out;
	base::writer bright;
	base::writer plain;
	base::writer script;
	base::list < uint8_t > file;
	base::list < float > read;
	media::picture flat;
	int32_t width = 0;
	int32_t height = 0;
	bool frames = true;

	temp_path ( "slate_proof_deep_##.exr", bright );
	temp_path ( "slate_proof_deep_##.tif", plain );
	comp::project_reset ( );
	output::queue_reset ( );
	script.add ( "comp_create name=Out width=120 height=80 rate=10 duration=1\ncomp_set background=#102030\nlayer_add_solid name=Dot color=#ff0000 width=40 height=40\nrender_add path=\"" ).add ( bright.get ( ) ).add ( "\" from=0 to=0.2\nrender_add path=\"" ).add ( plain.get ( ) ).add ( "\" from=0 to=0.2\nrender_start" );

	if ( actions::script_run ( script.get ( ), out ) != 0 || output::queue_now.jobs.count ( ) != 2 )
		return false;

	bool finished = output::queue_now.jobs [ 0 ].state == output::job_state::DONE && output::queue_now.jobs [ 0 ].format.is ( "exr" ) && output::queue_now.jobs [ 1 ].state == output::job_state::DONE && output::queue_now.jobs [ 1 ].format.is ( "tif" );

	for ( int32_t i = 0; i < 2; i++ ) {
		base::writer name;
		base::writer other;

		output::frame_path ( bright.get ( ), i, name );
		output::frame_path ( plain.get ( ), i, other );
		frames = frames && host::read_file ( name.get ( ), file ) && media::exr_read ( file.data ( ), file.count ( ), width, height, read ) && width == 120 && height == 80;
		frames = frames && read [ ( 40 * 120 + 60 ) * 4 ] > 0.99f && read [ ( 40 * 120 + 60 ) * 4 + 1 ] < 0.01f && read [ ( 5 * 120 + 5 ) * 4 + 2 ] > 0.02f && read [ ( 5 * 120 + 5 ) * 4 + 2 ] < 0.04f;
		frames = frames && host::read_file ( other.get ( ), file ) && media::tiff_read ( file.data ( ), file.count ( ), flat ) && flat.width == 120 && flat.rgba [ ( 40 * 120 + 60 ) * 4 ] > 250 && flat.rgba [ ( 5 * 120 + 5 ) * 4 + 2 ] == 0x30;
	}

	base::writer again;

	comp::project_reset ( );
	again.add ( "footage_import rate=10 path=\"" ).add ( bright.get ( ) ).add ( "\"" );

	bool back = actions::script_run ( again.get ( ), out ) == 0 && comp::project_now.media.count ( ) == 1 && comp::project_now.media [ 0 ].film.stills && comp::project_now.media [ 0 ].film.frames.count ( ) == 2 && comp::project_now.media [ 0 ].film.rate == 10.0 && comp::footage_length ( comp::project_now.media [ 0 ] ) > 0.19;

	back = back && comp::footage_frame ( comp::project_now.media [ 0 ], 0.1 ).width == 120 && comp::footage_frame ( comp::project_now.media [ 0 ], 0.1 ).rgba [ ( 40 * 120 + 60 ) * 4 ] > 0.99f;
	frames = frames && back;

	for ( int32_t i = 0; i < 2; i++ ) {
		base::writer name;
		base::writer other;

		output::frame_path ( bright.get ( ), i, name );
		output::frame_path ( plain.get ( ), i, other );
		host::remove_file ( name.get ( ) );
		host::remove_file ( other.get ( ) );
	}

	comp::project_reset ( );
	output::queue_reset ( );

	return finished && frames;
}

bool proof::guides_stay_out_of_renders ( ) {
	base::writer out;
	draw::canvas seen;
	draw::canvas outer;
	draw::canvas final;
	int32_t middle = ( 40 * 120 + 60 ) * 4;

	comp::project_reset ( );

	if ( actions::script_run ( "comp_create name=Shot width=120 height=80 rate=10 duration=1\ncomp_set background=#000000\nlayer_add_solid name=Frame color=#ff0000 width=120 height=80\nlayer_guide layer=Frame\ncomp_create name=Outer width=120 height=80\nlayer_add_comp source=Shot\ncomp_open comp=Shot", out ) != 0 )
		return false;

	comp::composition* shot = comp::project_find ( "Shot" );
	comp::layer* frame = shot ? comp::composition_find ( *shot, "Frame" ) : nullptr;

	if ( !frame || !frame->guide )
		return false;

	comp::compose_frame ( *shot, 0.0, seen );
	comp::compose_frame ( *comp::project_find ( "Outer" ), 0.0, outer );
	comp::layer_guides_now = false;
	comp::compose_frame ( *shot, 0.0, final );
	comp::layer_guides_now = true;

	bool hidden = seen.rgba [ middle ] > 0.9f && outer.rgba [ middle ] < 0.1f && final.rgba [ middle ] < 0.1f;
	bool cleared = actions::script_run ( "layer_guide layer=Frame on=false\nlayer_set layer=Frame guide=true\nlayer_guide layer=Frame", out ) == 0 && !frame->guide && comp::layer_guides_now;

	comp::project_reset ( );

	return hidden && cleared;
}

bool proof::multicam_cuts_between_cameras ( ) {
	media::sound first;
	media::sound second;
	base::writer movie;
	base::writer script;
	base::writer out;
	uint32_t seed = 7;
	float level = 0.0f;
	float trust = 0.0f;

	first.rate = 8000;
	first.channels = 1;
	first.samples.resize ( 32000 );

	for ( int32_t i = 0; i < 32000; i++ ) {
		seed = seed * 1664525u + 1013904223u;

		if ( i % 400 == 0 )
			level = ( seed >> 28 ) < 6 ? 0.0f : static_cast < float > ( ( seed >> 20 ) & 255 ) / 255.0f;

		first.samples [ i ] = level * ( static_cast < float > ( ( seed >> 8 ) & 0xFFFF ) / 32768.0f - 1.0f );
	}

	second.rate = 8000;
	second.channels = 1;
	second.samples.resize ( 30000 );

	for ( int32_t i = 0; i < 30000; i++ )
		second.samples [ i ] = first.samples [ i + 2000 ] * 0.6f;

	double later = media::sound_offset ( first, second, 2.0, trust );
	bool lined = base::absolute ( static_cast < float > ( later - 0.25 ) ) < 0.002f && trust > 0.8f;
	double earlier = media::sound_offset ( second, first, 2.0, trust );

	lined = lined && base::absolute ( static_cast < float > ( earlier + 0.25 ) ) < 0.002f;
	temp_path ( "slate_proof_cam.avi", movie );
	comp::project_reset ( );
	output::queue_reset ( );
	script.add ( "comp_create name=Shot width=96 height=64 rate=10 duration=1\nlayer_add_solid name=Dot color=#ff0000 width=20 height=20\nrender_add path=\"" ).add ( movie.get ( ) ).add ( "\"\nrender_start\nfootage_import path=\"" ).add ( movie.get ( ) ).add ( "\"\nmulticam_create main=slate_proof_cam.avi name=Cams\nmulticam_switch comp=Cams footage=slate_proof_cam.avi time=0.5 offset=0.1\nmulticam_switch comp=Cams footage=slate_proof_cam.avi time=0.5 offset=0.2" );

	int32_t failed = actions::script_run ( script.get ( ), out );
	comp::composition* cams = comp::project_find ( "Cams" );

	host::remove_file ( movie.get ( ) );

	if ( failed != 0 || !cams || cams->width != 96 || cams->height != 64 || cams->layers.count ( ) < 2 )
		return false;

	int32_t views = 0;
	bool cut = true;

	for ( const comp::layer& each : cams->layers ) {
		if ( each.kind != comp::layer_kind::FOOTAGE )
			continue;

		bool late = each.in_point > 0.25;

		cut = cut && each.muted && base::absolute ( static_cast < float > ( ( late ? each.in_point : each.out_point ) - 0.5 ) ) < 0.001f && base::absolute ( static_cast < float > ( each.start - ( late ? 0.2 : 0.0 ) ) ) < 0.001f;
		views++;
	}

	const char* const bad [ 4 ] = { "multicam_switch comp=Cams footage=nope", "multicam_switch comp=Cams footage=slate_proof_cam.avi time=5", "multicam_create main=slate_proof_cam.avi name=Cams", "multicam_offset main=slate_proof_cam.avi other=nope" };
	int32_t refused = 0;

	for ( const char* line : bad )
		refused += actions::script_run ( line, out );

	comp::project_reset ( );
	output::queue_reset ( );

	return lined && cut && views == 2 && refused == 4;
}

bool proof::movies_export_and_import_back ( ) {
	media::sound made;
	base::list < uint8_t > file;
	base::writer tone;
	base::writer movie;
	base::writer script;
	base::writer out;
	draw::canvas early;
	draw::canvas late;

	temp_path ( "slate_proof_hum.wav", tone );
	temp_path ( "slate_proof_movie.avi", movie );
	sound_tone ( made, 48000, 2, 0.0f, 1.0f, 0.5f );
	comp::project_reset ( );
	output::queue_reset ( );

	if ( !media::wav_write ( made, 16, file ) || !host::write_file ( tone.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	script.add ( "comp_create name=Out width=96 height=64 rate=10 duration=1\ncomp_set background=#102030\nlayer_add_solid name=Dot color=#ff0000 width=20 height=20\nkey_add property=position time=0 value=10,32\nkey_add property=position time=1 value=86,32\nfootage_import path=\"" ).add ( tone.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_hum.wav\nrender_add path=\"" ).add ( movie.get ( ) ).add ( "\"\nrender_start\ncomp_create name=Back width=96 height=64 rate=10 duration=1\nfootage_import path=\"" ).add ( movie.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_movie.avi" );

	bool ran = actions::script_run ( script.get ( ), out ) == 0 && output::queue_now.jobs.count ( ) == 1 && output::queue_now.jobs [ 0 ].state == output::job_state::DONE && output::queue_now.jobs [ 0 ].format.is ( "avi" );
	bool described = base::find ( out.get ( ), "\"kind\":\"video\"" ) >= 0 && base::find ( out.get ( ), "\"frames\":10" ) >= 0 && base::find ( out.get ( ), "\"sound\":true" ) >= 0;
	comp::composition* back = comp::project_find ( "Back" );

	host::remove_file ( tone.get ( ) );
	host::remove_file ( movie.get ( ) );

	if ( !ran || !back || back->layers.count ( ) != 1 )
		return false;

	const comp::layer& clip = back->layers [ 0 ];
	bool placed = clip.kind == comp::layer_kind::FOOTAGE && clip.out_point == 1.0 && comp::layer_property ( clip, "volume" ) && clip.width == 96.0f;

	comp::compose_frame ( *back, 0.05, early );
	comp::compose_frame ( *back, 0.85, late );

	uint32_t before = draw::canvas_pixel ( early, 70, 32 );
	uint32_t after = draw::canvas_pixel ( late, 70, 32 );
	bool moved = ( ( before >> 16 ) & 255 ) < 60 && ( before & 255 ) > 30 && ( ( after >> 16 ) & 255 ) > 200 && ( ( after >> 8 ) & 255 ) < 60;
	bool heard = base::absolute ( sound_heard ( "Back", 0.5, 0 ) - 0.5f ) < 0.001f && base::absolute ( sound_heard ( "Back", 0.5, 1 ) - 0.25f ) < 0.001f;

	int32_t split = actions::script_run ( "layer_set layer=slate_proof_movie.avi in=0.3 out=0.7\nedit_j_cut layer=slate_proof_movie.avi seconds=0.2\nedit_l_cut layer=slate_proof_movie.avi seconds=0.2", out );
	comp::layer* sound = back->layers.count ( ) == 2 ? comp::composition_find ( *back, "slate_proof_movie.avi audio" ) : nullptr;
	comp::layer* film = comp::composition_find ( *back, "slate_proof_movie.avi" );
	bool cut = split == 0 && sound && film && sound->kind == comp::layer_kind::AUDIO && film->muted && base::absolute ( static_cast < float > ( sound->in_point - 0.1 ) ) < 0.001f && base::absolute ( static_cast < float > ( sound->out_point - 0.9 ) ) < 0.001f && base::absolute ( static_cast < float > ( film->in_point - 0.3 ) ) < 0.001f;

	cut = cut && base::absolute ( sound_heard ( "Back", 0.2, 0 ) - 0.5f ) < 0.001f && base::absolute ( sound_heard ( "Back", 0.5, 0 ) - 0.5f ) < 0.001f && sound_heard ( "Back", 0.95, 0 ) == 0.0f;

	int32_t refused = actions::script_run ( "edit_j_cut layer=slate_proof_movie.avi seconds=5\nedit_j_cut layer=slate_proof_movie.avi seconds=1\naudio_detach layer=\"slate_proof_movie.avi audio\"\nedit_l_cut layer=slate_proof_movie.avi seconds=0", out );

	cut = cut && refused == 3 && back->layers.count ( ) == 2 && comp::composition_find ( *back, "slate_proof_movie.avi audio" )->in_point == 0.0;
	actions::script_run ( "layer_remove layer=\"slate_proof_movie.avi audio\"\nlayer_set layer=slate_proof_movie.avi muted=false in=0 out=1\nlayer_select layer=slate_proof_movie.avi", out );
	actions::script_run ( "property_set property=volume value=-120", out );

	bool silenced = cut && back->layers.count ( ) == 1 && sound_heard ( "Back", 0.5, 0 ) == 0.0f;

	actions::script_run ( "layer_stretch stretch=200", out );
	comp::compose_frame ( *back, 0.15, early );
	actions::script_run ( "layer_set frame_blend=true", out );
	comp::compose_frame ( *back, 0.15, late );

	uint32_t held = ( draw::canvas_pixel ( early, 24, 32 ) >> 16 ) & 255;
	uint32_t between = ( draw::canvas_pixel ( late, 24, 32 ) >> 16 ) & 255;
	bool blended = held < 60 && between > 100 && between < 250;

	actions::script_run ( "comp_open comp=Out\ncomp_time time=0.5", out );

	comp::composition* source = comp::project_find ( "Out" );

	comp::compose_frame ( *source, 0.5, early );
	actions::script_run ( "comp_set shutter=360 blur_samples=16\nlayer_set layer=Dot motion_blur=true", out );
	comp::compose_frame ( *source, 0.5, late );

	uint32_t sharp = ( draw::canvas_pixel ( early, 60, 32 ) >> 16 ) & 255;
	uint32_t soft = ( draw::canvas_pixel ( late, 60, 32 ) >> 16 ) & 255;
	bool streaked = sharp < 40 && soft > 60 && soft < 240 && ( ( draw::canvas_pixel ( late, 48, 32 ) >> 16 ) & 255 ) > 240 && source->shutter == 360.0 && source->blur_samples == 16;

	comp::project_reset ( );
	output::queue_reset ( );

	return described && placed && moved && heard && silenced && blended && streaked;
}

bool proof::queue_renders_while_the_interface_runs ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;
	base::writer movie;
	base::writer script;

	temp_path ( "slate_proof_live.gif", movie );
	comp::project_reset ( );
	output::queue_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	studio::frame_now.active = studio::workspace::DELIVER;
	draw::surface_size ( page, 1440, 900 );
	script.add ( "comp_create name=Live width=64 height=48 rate=10 duration=1\nlayer_add_solid color=#00ff00\nrender_add path=\"" ).add ( movie.get ( ) ).add ( "\"" );
	actions::script_run ( script.get ( ), out );

	for ( int32_t i = 0; i < 3; i++ )
		pointer_frame ( page, 700.0f, 300.0f, false, false, false, static_cast < double > ( i ) );

	bool waiting = output::queue_now.jobs [ 0 ].state == output::job_state::WAITING;

	pointer_click ( page, 1388.0f, 854.0f, 3.0 );

	bool started = output::queue_now.jobs [ 0 ].state == output::job_state::RENDERING && output::queue_now.jobs [ 0 ].done < 10;

	for ( int32_t i = 0; i < 12; i++ )
		pointer_frame ( page, 700.0f, 300.0f, false, false, false, 3.1 + i * 0.05 );

	bool finished = output::queue_now.jobs [ 0 ].state == output::job_state::DONE && host::file_exists ( movie.get ( ) );

	host::remove_file ( movie.get ( ) );
	comp::project_reset ( );
	output::queue_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return waiting && started && finished;
}

bool proof::help_panel_lists_and_runs_actions ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	workbench::inspector_now = workbench::inspector_state { };
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1440, 900 );
	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 0.0 );
	pointer_click ( page, 1280.0f, 502.0f, 0.1 );

	bool opened = workbench::inspector_now.helping;

	pointer_frame ( page, 1280.0f, 136.0f, false, false, false, 0.5 );
	pointer_click ( page, 1280.0f, 136.0f, 0.6 );

	bool created = comp::project_now.comps.count ( ) == 1;

	actions::script_run ( "layer_add_solid name=Card", out );
	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 1.0 );
	pointer_click ( page, 1280.0f, 314.0f, 1.2 );

	comp::composition* open = comp::project_comp ( comp::project_now.active );
	bool duplicated = open && open->layers.count ( ) == 2;

	pointer_frame ( page, 700.0f, 300.0f, false, false, false, 1.3 );
	pointer_click ( page, 1280.0f, 358.0f, 1.35 );

	bool every_action = studio::finder_now.open;

	studio::finder_close ( );
	pointer_click ( page, 1280.0f, 502.0f, 1.5 );

	bool closed = !workbench::inspector_now.helping;

	key_frame ( page, host::key::F1, 0, false, false, 1.7 );

	bool keyed = workbench::inspector_now.helping;

	workbench::inspector_now = workbench::inspector_state { };
	comp::project_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return opened && created && duplicated && every_action && closed && keyed;
}

bool proof::renders_repeat_byte_for_byte ( ) {
	base::list < uint8_t > files [ 2 ];
	int32_t compared = 0;
	bool same = true;

	for ( int32_t i = 0; i < templates::design_count && same; i += 23 ) {
		for ( int32_t pass = 0; pass < 2; pass++ ) {
			base::writer path;
			base::writer script;
			base::writer out;

			temp_path ( pass ? "slate_proof_again.png" : "slate_proof_once.png", path );
			comp::project_reset ( );
			script.add ( "template_apply name=" ).add ( templates::designs [ i ].name ).add ( " title=Again subtitle=Twice\nrender_frame time=1.37 path=\"" ).add ( path.get ( ) ).add ( "\"" );

			if ( actions::script_run ( script.get ( ), out ) != 0 || !host::read_file ( path.get ( ), files [ pass ] ) )
				same = false;

			host::remove_file ( path.get ( ) );
		}

		same = same && files [ 0 ].count ( ) > 100 && files [ 0 ].count ( ) == files [ 1 ].count ( ) && base::same ( files [ 0 ].data ( ), files [ 1 ].data ( ), static_cast < size_t > ( files [ 0 ].count ( ) ) );
		compared++;
	}

	comp::project_reset ( );

	return same && compared >= 10;
}

void proof::budget_scene ( base::writer& script, int32_t scale, int32_t rate ) {
	script.add ( "comp_create name=Short width=" ).number ( 1080 * scale ).add ( " height=" ).number ( 1920 * scale ).add ( " duration=2 rate=" ).number ( rate );
	script.add ( "\ncomp_set background=#101820\nlayer_add_solid name=Sky color=#27496d width=" ).number ( 1080 * scale ).add ( " height=" ).number ( 1920 * scale );
	script.add ( "\nlayer_add_solid name=Sun color=#ffd27f width=" ).number ( 420 * scale ).add ( " height=" ).number ( 420 * scale );
	script.add ( "\nkey_add layer=Sun property=position time=0 value=\"" ).number ( 300 * scale ).add ( "," ).number ( 500 * scale ).add ( "\"\nkey_add layer=Sun property=position time=1 value=\"" ).number ( 780 * scale ).add ( "," ).number ( 900 * scale );
	script.add ( "\"\neffect_add layer=Sun effect=glow threshold=40 radius=" ).number ( 40 * scale ).add ( " intensity=100\nlayer_add_solid name=Card color=#e4572e width=" ).number ( 500 * scale ).add ( " height=" ).number ( 300 * scale );
	script.add ( "\nkey_add layer=Card property=position time=0 value=\"" ).number ( 540 * scale ).add ( "," ).number ( 1500 * scale ).add ( "\"\nkey_add layer=Card property=position time=1 value=\"" ).number ( 540 * scale ).add ( "," ).number ( 1300 * scale );
	script.add ( "\"\nkey_add layer=Card property=rotation time=0 value=0\nkey_add layer=Card property=rotation time=1 value=40\nlayer_add_text text=\"Speed budget\" name=Title size=" ).number ( 74 * scale ).add ( " color=#f4efe6 align=center\nproperty_set layer=Title property=position value=\"" ).number ( 540 * scale ).add ( "," ).number ( 360 * scale );
	script.add ( "\"\neffect_add layer=Title effect=drop_shadow opacity=100 distance=0 softness=" ).number ( 30 * scale ).add ( "\neffect_add layer=Title effect=drop_shadow opacity=90 distance=0 softness=" ).number ( 10 * scale ).add ( "\neffect_add layer=Title effect=drop_shadow opacity=70 distance=" ).number ( 3 * scale ).add ( " softness=" ).number ( 4 * scale ).add ( "\n" );
}

double proof::budget_render ( ) {
	int32_t frames = 0;
	double started = 0.0;

	if ( output::queue_start ( ) != 1 )
		return 0.0;

	while ( output::queue_step ( 1 ) ) {
		frames++;

		if ( frames == budget_warm )
			started = host::seconds_now ( );
	}

	double spent = host::seconds_now ( ) - started;

	if ( frames <= budget_warm || output::queue_now.jobs.empty ( ) || output::queue_now.jobs [ 0 ].state != output::job_state::DONE )
		return 0.0;

	return spent / static_cast < double > ( frames - budget_warm ) * 1000.0;
}

bool proof::speed_budget_export_large ( ) {
	base::list < uint8_t > file;
	base::writer path;
	base::writer script;
	base::writer out;
	base::writer said;

	temp_path ( "slate_proof_budget_large.mp4", path );
	comp::project_reset ( );
	output::queue_reset ( );
	budget_scene ( script, 2, 60 );
	script.add ( "render_device threads=0\nrender_add path=\"" ).add ( path.get ( ) ).add ( "\" quality=85 from=0 to=0.25\n" );

	bool made = actions::script_run ( script.get ( ), out ) == 0;
	double each = made ? budget_render ( ) : 0.0;

	made = made && each > 0.0 && host::read_file ( path.get ( ), file ) && file.count ( ) > 1000;
	host::remove_file ( path.get ( ) );
	output::queue_reset ( );
	comp::project_reset ( );
	said.add ( "2160 x 3840 H.264 export at 60 fps: " ).fixed ( each, 1 ).add ( " ms a frame after the first three, " ).fixed ( 1000.0 / base::most ( each, 0.001 ), 1 ).add ( " frames a second against the 6 a second budget" );
#if defined ( SLATE_RELEASE )
	said.add ( "\n" );
	host::print ( said.get ( ) );

	return made && each < export_large_budget;
#else
	said.add ( ", held in release builds\n" );
	host::print ( said.get ( ) );

	return made;
#endif
}

bool proof::speed_budget_export ( ) {
	base::list < uint8_t > files [ 2 ];
	base::writer path;
	base::writer said;
	double each = 0.0;
	bool made = true;

	temp_path ( "slate_proof_budget.mp4", path );

	for ( int32_t pass = 0; pass < 2 && made; pass++ ) {
		base::writer script;
		base::writer out;

		comp::project_reset ( );
		output::queue_reset ( );
		budget_scene ( script, 1, 30 );
		script.add ( "render_device threads=" ).number ( pass ).add ( "\nrender_add path=\"" ).add ( path.get ( ) ).add ( "\" quality=85 from=0 to=1.1\n" );
		made = actions::script_run ( script.get ( ), out ) == 0;

		if ( pass == 0 && made ) {
			each = budget_render ( );
			made = each > 0.0;
		}

		made = made && ( pass == 0 || actions::script_run ( "render_start", out ) == 0 ) && host::read_file ( path.get ( ), files [ pass ] );
		host::remove_file ( path.get ( ) );
	}

	bool same = made && files [ 0 ].count ( ) > 1000 && files [ 0 ].count ( ) == files [ 1 ].count ( ) && base::same ( files [ 0 ].data ( ), files [ 1 ].data ( ), static_cast < size_t > ( files [ 0 ].count ( ) ) );

	host::share_now.limit = 0;
	output::queue_reset ( );
	comp::project_reset ( );
	said.add ( "1080 x 1920 H.264 export at 30 fps: " ).fixed ( each, 1 ).add ( " ms a frame after the first three against the 33.3 ms of real time, " ).add ( same ? "one thread writes the same file" : "one thread writes a different file" );
#if defined ( SLATE_RELEASE )
	said.add ( "\n" );
	host::print ( said.get ( ) );

	return same && each < export_budget;
#else
	said.add ( ", held in release builds\n" );
	host::print ( said.get ( ) );

	return same;
#endif
}