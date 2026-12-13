#include "proof/mxf_proof/mxf_proof.h"
#include "proof/sound_proof/sound_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "media/video/mxf/mxf.h"
#include "media/video/mxf_tables/mxf_tables.h"
#include "media/sound/wav/wav.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "host/files/files.h"
#include "base/memory/memory.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool proof::mxf_round_trips ( ) {
	media::sound tone;
	base::list < uint8_t > wav;
	base::writer tone_path;
	base::writer movie_path;
	base::writer script;
	base::writer out;
	media::film read;
	media::picture image;

	temp_path ( "slate_proof_steady.wav", tone_path );
	temp_path ( "slate_proof_package.mxf", movie_path );
	sound_tone ( tone, 48000, 2, 0.0f, 1.0f, 0.5f );
	comp::project_reset ( );

	if ( !media::wav_write ( tone, 32, wav ) || !host::write_file ( tone_path.get ( ), wav.data ( ), wav.count ( ) ) )
		return false;

	script.add ( "footage_import path=\"" ).add ( tone_path.get ( ) ).add ( "\"\ncomp_create name=Pack width=128 height=72 rate=24 duration=0.5\nlayer_add_solid name=Back color=#3e7bd6\nlayer_add_footage footage=slate_proof_steady.wav\nrender_add path=\"" ).add ( movie_path.get ( ) ).add ( "\"\nrender_start" );

	bool rendered = actions::script_run ( script.get ( ), out ) == 0;
	bool refused = actions::script_run ( "render_add path=nope.mxf codec=jpeg", out ) == 1 && actions::script_run ( "render_add path=nope.mxf codec=prores_hq", out ) == 1;

	host::remove_file ( tone_path.get ( ) );
	comp::project_reset ( );

	if ( !rendered || !host::read_file ( movie_path.get ( ), read.file ) ) {
		host::remove_file ( movie_path.get ( ) );

		return false;
	}

	host::remove_file ( movie_path.get ( ) );

	const uint8_t* data = read.file.data ( );
	int64_t size = read.file.count ( );
	int64_t partitions [ 3 ] = { -1, -1, -1 };
	int64_t at = 0;
	int32_t seen = 0;

	while ( at < size ) {
		int64_t value_at = 0;
		int64_t length = 0;

		if ( !media::mxf_klv ( data, size, at, value_at, length ) )
			break;

		if ( base::same ( data + at, media::mxf_partition_key, 13 ) && data [ at + 13 ] >= 2 && data [ at + 13 ] <= 4 )
			partitions [ data [ at + 13 ] - 2 ] = at;

		seen++;
		at = value_at + length;
	}

	uint32_t rip_size = static_cast < uint32_t > ( data [ size - 4 ] << 24 | data [ size - 3 ] << 16 | data [ size - 2 ] << 8 | data [ size - 1 ] );
	const uint8_t* rip = data + size - rip_size;
	bool walked = at == size && seen > 10 && partitions [ 0 ] == 0 && partitions [ 1 ] > 0 && partitions [ 2 ] > partitions [ 1 ];
	bool indexed = rip_size == 60 && base::same ( rip, media::mxf_rip_key, 16 ) && media::mxf_get_number ( rip + 20 + 12 + 4, 8 ) == static_cast < uint64_t > ( partitions [ 1 ] ) && media::mxf_get_number ( rip + 20 + 24 + 4, 8 ) == static_cast < uint64_t > ( partitions [ 2 ] );
	bool linked = media::mxf_get_number ( data + 44, 8 ) == static_cast < uint64_t > ( partitions [ 2 ] ) && media::mxf_get_number ( data + partitions [ 1 ] + 44, 8 ) == static_cast < uint64_t > ( partitions [ 2 ] );
	bool parsed = media::mxf_read ( read ) && read.vc3 && read.width == 128 && read.height == 72 && read.frames.count ( ) == 12 && base::absolute ( static_cast < float > ( read.rate - 24.0 ) ) < 0.0001f;
	bool heard = read.audio.samples.count ( ) == 24000 * 2 && base::absolute ( read.audio.samples [ 200 ] - 0.5f ) < 0.0002f && base::absolute ( read.audio.samples [ 201 ] - 0.25f ) < 0.0002f;
	bool pictured = parsed && media::film_picture ( read, 5, image ) && image.width == 128 && image.height == 72;
	media::film cut;

	cut.file.resize ( static_cast < int32_t > ( size * 3 / 5 ) );
	base::copy ( cut.file.data ( ), data, static_cast < size_t > ( cut.file.count ( ) ) );

	bool survived = !media::mxf_read ( cut ) || cut.frames.count ( ) < 12;

	return rendered && refused && walked && indexed && linked && parsed && heard && pictured && survived;
}