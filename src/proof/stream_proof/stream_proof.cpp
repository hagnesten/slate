#include "proof/stream_proof/stream_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "media/video/mov/mov.h"
#include "media/video/mkv/mkv.h"
#include "media/images/gif_read/gif_read.h"
#include "media/spill/spill.h"
#include "output/queue/queue.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "host/files/files.h"
#include "base/writer/writer.h"

bool proof::stream_film_reads ( const char* path, int32_t kind, int32_t frames ) {
	media::film read;
	media::picture back;
	base::list < uint8_t > file;

	if ( !host::read_file ( path, file ) )
		return false;

	bool parsed = false;

	if ( kind == 3 ) {
		parsed = media::gif_read ( file.data ( ), file.count ( ), read );
	} else {
		read.file = static_cast < base::list < uint8_t >&& > ( file );
		parsed = kind == 0 ? media::mov_read ( read ) : kind == 1 ? media::mkv_read ( read ) : media::avi_read ( read );
	}

	return parsed && read.frames.count ( ) == frames && media::film_picture ( read, frames / 2, back ) && back.width == 64 && back.height == 48;
}

bool proof::queue_streams_to_disk_and_is_kept ( ) {
	const char* const names [ 4 ] = { "slate_proof_stream.mov", "slate_proof_stream.mkv", "slate_proof_stream.avi", "slate_proof_stream.gif" };
	base::writer paths [ 4 ];
	base::writer project;
	base::writer script;
	base::writer out;
	base::list < uint8_t > file;

	for ( int32_t i = 0; i < 4; i++ )
		temp_path ( names [ i ], paths [ i ] );

	temp_path ( "slate_proof_stream.slate", project );
	comp::project_reset ( );
	output::queue_reset ( );
	media::spill_threshold = 4096;
	script.add ( "comp_create name=Run width=64 height=48 rate=10 duration=2\nlayer_add_solid name=Dot color=#ff0000 width=16 height=16\nkey_add property=position time=0 value=8,24\nkey_add property=position time=2 value=56,24\n" );
	script.add ( "render_add path=\"" ).add ( paths [ 0 ].get ( ) ).add ( "\"\nrender_add path=\"" ).add ( paths [ 1 ].get ( ) ).add ( "\" codec=h264\nrender_add path=\"" ).add ( paths [ 2 ].get ( ) ).add ( "\"\nrender_add path=\"" ).add ( paths [ 3 ].get ( ) ).add ( "\"\nrender_start" );

	bool rendered = actions::script_run ( script.get ( ), out ) == 0;

	media::spill_threshold = media::spill_chunk;

	bool read = rendered;

	for ( int32_t i = 0; i < 4; i++ )
		read = read && stream_film_reads ( paths [ i ].get ( ), i, 20 );

	bool indexed = host::read_file ( paths [ 1 ].get ( ), file );
	int32_t cues = -1;

	for ( int32_t i = 0; indexed && i + 4 <= file.count ( ); i++ )
		if ( file [ i ] == 0x1C && file [ i + 1 ] == 0x53 && file [ i + 2 ] == 0xBB && file [ i + 3 ] == 0x6B )
			cues = i;

	indexed = indexed && cues > 64;
	script.clear ( );
	script.add ( "render_add path=\"" ).add ( paths [ 3 ].get ( ) ).add ( "\" from=0 to=1\nproject_save path=\"" ).add ( project.get ( ) ).add ( "\"" );

	bool saved = actions::script_run ( script.get ( ), out ) == 0;

	output::queue_reset ( );
	script.clear ( );
	script.add ( "project_open path=\"" ).add ( project.get ( ) ).add ( "\"" );

	bool kept = saved && actions::script_run ( script.get ( ), out ) == 0 && output::queue_now.jobs.count ( ) == 5 && output::queue_now.jobs [ 0 ].state == output::job_state::DONE && output::queue_now.jobs [ 1 ].codec.is ( "h264" ) && output::queue_now.jobs [ 4 ].state == output::job_state::WAITING && output::queue_now.jobs [ 4 ].total == 10;

	for ( int32_t i = 0; i < 4; i++ )
		host::remove_file ( paths [ i ].get ( ) );

	host::remove_file ( project.get ( ) );
	output::queue_reset ( );
	comp::project_reset ( );

	return rendered && read && indexed && kept;
}