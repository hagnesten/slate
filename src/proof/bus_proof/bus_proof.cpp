#include "proof/bus_proof/bus_proof.h"
#include "proof/sound_proof/sound_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "proof/panel_proof/panel_proof.h"
#include "proof/workbench_proof/workbench_proof.h"
#include "media/sound/wav/wav.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "host/files/files.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool proof::buses_group_pan_and_master ( ) {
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

	script.add ( "footage_import path=\"" ).add ( path.get ( ) ).add ( "\"\ncomp_create name=Bus width=64 height=64 duration=2\nlayer_add_footage footage=slate_proof_steady.wav\nlayer_add_footage footage=slate_proof_steady.wav" );

	bool built = actions::script_run ( script.get ( ), out ) == 0;

	host::remove_file ( path.get ( ) );

	comp::composition* in = comp::project_find ( "Bus" );

	if ( !built || !in || in->layers.count ( ) != 2 )
		return false;

	bool summed = base::absolute ( sound_heard ( "Bus", 0.5, 0 ) - 1.0f ) < 0.001f;
	bool routed = actions::script_run ( "audio_bus_add name=Music volume=-6.0206\naudio_bus_route layer=1 bus=Music", out ) == 0 && in->layers [ 0 ].bus == in->buses [ 0 ].id && base::absolute ( sound_heard ( "Bus", 0.5, 0 ) - 0.75f ) < 0.001f;
	bool panned = actions::script_run ( "audio_bus_set bus=Music pan=100", out ) == 0 && base::absolute ( sound_heard ( "Bus", 0.5, 0 ) - 0.5f ) < 0.001f && base::absolute ( sound_heard ( "Bus", 0.5, 1 ) - 0.375f ) < 0.001f;
	bool muted = actions::script_run ( "audio_bus_set bus=Music muted=true", out ) == 0 && base::absolute ( sound_heard ( "Bus", 0.5, 1 ) - 0.25f ) < 0.001f;
	bool mastered = actions::script_run ( "audio_master volume=-6.0206", out ) == 0 && base::absolute ( sound_heard ( "Bus", 0.5, 0 ) - 0.25f ) < 0.001f;
	base::json saved;
	comp::composition back;

	comp::composition_write ( *in, saved );

	bool kept = comp::composition_read ( saved, back ) && back.buses.count ( ) == 1 && back.buses [ 0 ].name.is ( "Music" ) && back.buses [ 0 ].muted && back.buses [ 0 ].pan == 100.0f && back.layers [ 0 ].bus == back.buses [ 0 ].id && base::absolute ( back.master + 6.0206f ) < 0.001f;
	bool refused = actions::script_run ( "audio_bus_route layer=1 bus=Nope", out ) == 1 && actions::script_run ( "audio_bus_add name=master", out ) == 1 && actions::script_run ( "audio_bus_add name=Music", out ) == 1 && actions::script_run ( "audio_master volume=50", out ) == 1 && actions::script_run ( "audio_bus_set bus=Music pan=300", out ) == 1;
	bool removed = actions::script_run ( "audio_bus_remove bus=Music", out ) == 0 && in->buses.empty ( ) && in->layers [ 0 ].bus == 0;

	comp::history_undo ( );
	in = comp::project_find ( "Bus" );

	bool undone = in && in->buses.count ( ) == 1 && in->layers [ 0 ].bus == in->buses [ 0 ].id;

	comp::project_reset ( );

	return summed && routed && panned && muted && mastered && kept && refused && removed && undone;
}

bool proof::mixer_faders_drag ( ) {
	studio::frame_state kept = studio::frame_now;
	media::sound made;
	base::list < uint8_t > file;
	base::writer path;
	base::writer script;
	base::writer out;
	draw::surface page;
	draw::rect master;
	draw::rect bus;

	temp_path ( "slate_proof_steady.wav", path );
	sound_tone ( made, 48000, 2, 0.0f, 1.0f, 0.5f );
	comp::project_reset ( );

	if ( !media::wav_write ( made, 32, file ) || !host::write_file ( path.get ( ), file.data ( ), file.count ( ) ) )
		return false;

	script.add ( "footage_import path=\"" ).add ( path.get ( ) ).add ( "\"\ncomp_create name=Faders width=64 height=64 duration=2\nlayer_add_footage footage=slate_proof_steady.wav\naudio_bus_add name=Voice" );

	bool built = actions::script_run ( script.get ( ), out ) == 0;

	host::remove_file ( path.get ( ) );

	comp::composition* in = comp::project_find ( "Faders" );

	if ( !built || !in )
		return false;

	studio::stage_forget ( );
	studio::frame_now.active = studio::workspace::AUDIO;
	draw::surface_size ( page, 1920, 1080 );
	pointer_frame ( page, 4.0f, 1070.0f, false, false, false, 0.0 );
	pointer_frame ( page, 4.0f, 1070.0f, false, false, false, 2.0 );

	bool found = pick_spot ( studio::stage_id ( "mixer_master" ), master ) && pick_spot ( studio::stage_id ( "fader", studio::stage_id ( static_cast < int64_t > ( in->buses [ 0 ].id ), studio::stage_id ( "mixer_bus" ) ) ), bus );
	float middle = master.y + master.h * 0.5f;

	pointer_carry ( page, master.x + master.w * 0.5f, middle, master.x + master.w + 20.0f, middle, 2.1 );

	bool loud = in->master == 12.0f;

	pointer_carry ( page, bus.x + bus.w * 0.5f, bus.y + bus.h * 0.5f, bus.x - 20.0f, bus.y + bus.h * 0.5f, 2.2 );

	bool quiet = in->buses [ 0 ].volume == -60.0f;

	comp::history_undo ( );
	in = comp::project_find ( "Faders" );

	bool undone = in && in->buses [ 0 ].volume == 0.0f && in->master == 12.0f;

	pointer_frame ( page, 4.0f, 1070.0f, false, false, false, 2.5 );

	draw::rect chip;
	bool clicked = in && pick_spot ( studio::stage_id ( "bus", studio::stage_id ( static_cast < int64_t > ( in->layers [ 0 ].id ), studio::stage_id ( "mixer_row" ) ) ), chip );

	if ( clicked )
		pointer_click ( page, chip.x + chip.w * 0.5f, chip.y + chip.h * 0.5f, 2.6 );

	in = comp::project_find ( "Faders" );

	bool sent = clicked && in && in->layers [ 0 ].bus == in->buses [ 0 ].id;

	studio::stage_forget ( );
	studio::frame_now = kept;
	comp::project_reset ( );

	return found && loud && quiet && undone && sent;
}