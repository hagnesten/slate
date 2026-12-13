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

	host::remove_file ( sound_path.get ( ) );
	host::remove_file ( data_path.get ( ) );
	host::remove_file ( frames_path.get ( ) );
	comp::project_reset ( );

	return fine && refuses;
}