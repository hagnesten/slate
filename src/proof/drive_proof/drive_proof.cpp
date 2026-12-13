#include "proof/drive_proof/drive_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "media/sound/wav/wav.h"
#include "comp/project/project.h"
#include "comp/composition/composition.h"
#include "actions/script/script.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool proof::properties_follow_sound_and_data ( ) {
	media::sound made;
	base::list < uint8_t > file;
	base::writer sound_path;
	base::writer data_path;
	base::writer frames_path;
	base::writer script;
	base::writer out;

	temp_path ( "slate_proof_pulse.wav", sound_path );
	temp_path ( "slate_proof_values.csv", data_path );
	temp_path ( "slate_proof_frames.txt", frames_path );
	comp::project_reset ( );
	made.rate = 48000;
	made.channels = 1;
	made.samples.resize ( 96000 );

	for ( int32_t i = 0; i < 96000; i++ )
		made.samples [ i ] = i < 48000 ? 0.0f : 0.5f * base::sine ( static_cast < float > ( i ) * 0.0523f );

	const char* table = "time,value,note\n0,10,start\n1,\"50\",middle\n2,90,end\n";
	const char* rows = "12\t0\n24\t0\n36\t0\n";

	if ( !media::wav_write ( made, 16, file ) || !host::write_file ( sound_path.get ( ), file.data ( ), file.count ( ) ) || !host::write_file ( data_path.get ( ), table, base::length ( table ) ) || !host::write_file ( frames_path.get ( ), rows, base::length ( rows ) ) )
		return false;

	script.add ( "comp_create name=Drive width=64 height=64 duration=3 rate=24\nfootage_import path=\"" ).add ( sound_path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_pulse.wav\nlayer_add_solid name=Card color=#ffffff width=32 height=32\nkey_from_audio property=opacity low=10 high=90 from=0 to=2\nkey_from_data path=\"" ).add ( data_path.get ( ) ).add ( "\" property=rotation time=time column=value\nkey_from_data path=\"" ).add ( frames_path.get ( ) ).add ( "\" property=scale column=1 part=0 start=2" );

	bool ran = actions::script_run ( script.get ( ), out ) == 0;
	comp::composition* in = comp::project_find ( "Drive" );
	const comp::layer* card = in ? comp::composition_find ( *in, "Card" ) : nullptr;
	float quiet [ 4 ] = { };
	float loud [ 4 ] = { };
	float turned [ 4 ] = { };
	float sized [ 4 ] = { };
	bool fine = ran && card;

	if ( fine ) {
		comp::property_at ( *comp::layer_property ( *card, "opacity" ), 0.5, quiet );
		comp::property_at ( *comp::layer_property ( *card, "opacity" ), 1.5, loud );
		comp::property_at ( *comp::layer_property ( *card, "rotation" ), 1.5, turned );
		comp::property_at ( *comp::layer_property ( *card, "scale" ), 2.0 + 1.0 / 24.0, sized );
		fine = base::absolute ( quiet [ 0 ] - 10.0f ) < 0.5f && loud [ 0 ] > 70.0f && loud [ 0 ] <= 90.01f && comp::layer_property ( *card, "opacity" )->keys.count ( ) == 49;
		fine = fine && base::absolute ( turned [ 0 ] - 70.0f ) < 0.01f && comp::layer_property ( *card, "rotation" )->keys.count ( ) == 3;
		fine = fine && base::absolute ( sized [ 0 ] - 24.0f ) < 0.01f && base::absolute ( sized [ 1 ] - 100.0f ) < 0.01f;
	}

	base::writer refused;
	bool refuses = actions::script_run ( "comp_create name=Mute width=8 height=8\nlayer_add_solid name=A color=#000000 width=8 height=8\nkey_from_audio property=opacity\nkey_from_data path=nowhere.csv property=opacity\nkey_from_audio property=opacity part=7", refused ) == 3;

	media::sound music;
	base::list < uint8_t > music_file;
	base::writer music_path;
	base::writer duck_script;

	temp_path ( "slate_proof_bed.wav", music_path );
	music.rate = 48000;
	music.channels = 1;
	music.samples.resize ( 144000 );

	for ( int32_t i = 0; i < 144000; i++ )
		music.samples [ i ] = 0.2f * base::sine ( static_cast < float > ( i ) * 0.031f );

	bool ducked = false;

	if ( media::wav_write ( music, 16, music_file ) && host::write_file ( music_path.get ( ), music_file.data ( ), music_file.count ( ) ) ) {
		comp::project_reset ( );
		duck_script.add ( "comp_create name=Duck width=32 height=32 duration=3 rate=24\nfootage_import path=\"" ).add ( sound_path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_pulse.wav name=Voice\nfootage_import path=\"" ).add ( music_path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_bed.wav name=Music\naudio_duck layer=Music voice=Voice amount=-15 fade=0.2" );
		out.clear ( );

		comp::composition* duck = actions::script_run ( duck_script.get ( ), out ) == 0 ? comp::project_find ( "Duck" ) : nullptr;
		const comp::layer* bed = duck ? comp::composition_find ( *duck, "Music" ) : nullptr;
		float early [ 4 ] = { };
		float under [ 4 ] = { };

		if ( bed ) {
			comp::property_at ( *comp::layer_property ( *bed, "volume" ), 0.3, early );
			comp::property_at ( *comp::layer_property ( *bed, "volume" ), 1.6, under );
			ducked = base::absolute ( early [ 0 ] ) < 0.01f && base::absolute ( under [ 0 ] + 15.0f ) < 0.01f;
		}
	}

	host::remove_file ( music_path.get ( ) );

	base::writer sketch;

	comp::project_reset ( );

	bool drew = actions::script_run ( "comp_create name=Sketch width=200 height=120 duration=1\ndraw_shape shape=rectangle x=10 y=10 width=50 height=40 color=#e6c34a\ndraw_shape shape=arrow x=80 y=20 width=60 height=40 name=Pointer\ndraw_shape shape=ellipse x=20 y=60 width=40 height=40 filled=true\nlayer_add_solid name=Board color=#ffffff width=200 height=120\npaint_stroke layer=Board points=\"10,10;50,50\" color=#ff0000\ndraw_erase layer=Board points=\"20,20;40,40\"\ndraw_clear layer=Board\npaint_list layer=Board", sketch ) == 0;
	comp::composition* board = comp::project_find ( "Sketch" );
	const comp::layer* pointer = board ? comp::composition_find ( *board, "Pointer" ) : nullptr;

	drew = drew && board && board->layers.count ( ) == 4 && pointer && comp::bezier_count ( pointer->path ) == 5 && !pointer->path.closed && base::find ( sketch.get ( ), "\"strokes\":[]" ) >= 0;

	host::remove_file ( sound_path.get ( ) );
	host::remove_file ( data_path.get ( ) );
	host::remove_file ( frames_path.get ( ) );
	comp::project_reset ( );

	return fine && refuses && ducked && drew;
}