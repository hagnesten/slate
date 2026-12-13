#include "proof/look_proof/look_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "media/color/cube/cube.h"
#include "media/text/captions/captions.h"
#include "media/color/spaces/spaces.h"
#include "draw/working/working.h"
#include "base/matrix/matrix.h"
#include "comp/letters/letters.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool proof::curves_and_shapers_grade ( ) {
	const char* curve = "TITLE \"Curve\"\nLUT_1D_SIZE 3\n0 0 0\n0.25 0.5 1\n1 1 1\n";
	const char* shaped = "LUT_1D_SIZE 2\nLUT_1D_INPUT_RANGE 0 2\nLUT_3D_SIZE 2\n0 0 0\n1 1 1\n1 1 1\n0 1 1\n1 0 1\n0 0 1\n1 1 0\n0 1 0\n1 0 0\n0 0 0\n";
	const char* half = "LUT_1D_SIZE 2\n0 0 0\n0.5 0.5 0.5\n";
	media::lut table;
	media::lut again;
	media::lut baked;
	float middle [ 3 ] = { 0.5f, 0.5f, 0.5f };
	float quarter [ 3 ] = { 0.25f, 0.25f, 0.25f };
	float wide [ 3 ] = { 1.0f, 0.0f, 2.0f };
	float odd [ 3 ] = { 0.3f, 0.6f, 0.9f };
	float got [ 3 ] = { };
	float other [ 3 ] = { };
	base::writer text;
	base::writer path;
	base::writer script;
	base::writer out;
	draw::canvas frame;

	bool lined = media::cube_read ( reinterpret_cast < const uint8_t* > ( curve ), base::length ( curve ), table ) && table.line == 3 && table.size == 0 && media::lut_ready ( table );

	media::lut_sample ( table, middle, got );

	bool bent = lined && base::absolute ( got [ 0 ] - 0.25f ) < 0.0001f && base::absolute ( got [ 1 ] - 0.5f ) < 0.0001f && base::absolute ( got [ 2 ] - 1.0f ) < 0.0001f;

	media::lut_sample ( table, quarter, got );
	bent = bent && base::absolute ( got [ 0 ] - 0.125f ) < 0.0001f;
	media::lut_bake ( table, media::lut_bake_size, baked );
	media::lut_sample ( table, odd, got );
	media::lut_sample ( baked, odd, other );

	bool bakes = base::absolute ( got [ 0 ] - other [ 0 ] ) < 0.01f && base::absolute ( got [ 1 ] - other [ 1 ] ) < 0.01f && base::absolute ( got [ 2 ] - other [ 2 ] ) < 0.01f;
	bool both = media::cube_read ( reinterpret_cast < const uint8_t* > ( shaped ), base::length ( shaped ), table ) && table.line == 2 && table.size == 2 && table.line_high [ 0 ] == 2.0f;

	media::lut_sample ( table, wide, got );
	both = both && base::absolute ( got [ 0 ] - 0.5f ) < 0.0001f && base::absolute ( got [ 1 ] - 1.0f ) < 0.0001f && base::absolute ( got [ 2 ] ) < 0.0001f;
	media::cube_write ( table, "Shaped", text );

	bool written = media::cube_read ( reinterpret_cast < const uint8_t* > ( text.get ( ) ), text.size ( ), again ) && again.line == 2 && again.size == 2 && again.line_high [ 0 ] == 2.0f;

	media::lut_sample ( again, wide, other );
	written = written && base::absolute ( other [ 0 ] - got [ 0 ] ) < 0.0001f && base::absolute ( other [ 1 ] - got [ 1 ] ) < 0.0001f;

	temp_path ( "slate_proof_half.cube", path );

	if ( !host::write_file ( path.get ( ), half, base::length ( half ) ) )
		return false;

	comp::project_reset ( );
	script.add ( "comp_create name=Half width=32 height=32 duration=1\nlayer_add_solid name=Gray color=#808080\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\nlut_apply lut=slate_proof_half.cube" );

	bool applied = actions::script_run ( script.get ( ), out ) == 0 && base::find ( out.get ( ), "\"curve\":2" ) >= 0;
	comp::composition* graded = comp::project_find ( "Half" );

	if ( !applied || !graded )
		return false;

	comp::compose_frame ( *graded, 0.0, frame );

	uint32_t pixel = draw::canvas_pixel ( frame, 16, 16 );
	int32_t red = static_cast < int32_t > ( ( pixel >> 16 ) & 255 );
	bool halved = red >= 60 && red <= 68 && ( pixel & 255 ) == ( ( pixel >> 16 ) & 255 );

	host::remove_file ( path.get ( ) );
	comp::project_reset ( );

	return bent && bakes && both && written && halved;
}

bool proof::color_spaces_convert_and_manage ( ) {
	float matrix [ 9 ];
	float red [ 3 ] = { 1.0f, 0.0f, 0.0f };
	float wide [ 3 ];
	float cg [ 3 ];
	base::writer path;
	base::writer script;
	base::writer out;
	draw::canvas frame;

	media::gamut_convert ( media::gamut::REC709, media::gamut::REC2020, matrix );
	base::matrix_apply ( matrix, red, wide );
	media::gamut_convert ( media::gamut::REC709, media::gamut::AP1, matrix );
	base::matrix_apply ( matrix, red, cg );

	bool matrices = base::absolute ( wide [ 0 ] - 0.6274f ) < 0.002f && base::absolute ( wide [ 1 ] - 0.0691f ) < 0.002f && base::absolute ( wide [ 2 ] - 0.0164f ) < 0.002f && base::absolute ( cg [ 0 ] - 0.6131f ) < 0.003f && base::absolute ( cg [ 1 ] - 0.0702f ) < 0.003f && base::absolute ( cg [ 2 ] - 0.0206f ) < 0.003f;
	bool curves = base::absolute ( media::curve_encode ( media::curve::LOGC3, 0.18f ) - 0.3910f ) < 0.001f && base::absolute ( media::curve_encode ( media::curve::SLOG3, 0.18f ) - 0.4106f ) < 0.001f && base::absolute ( media::curve_encode ( media::curve::VLOG, 0.18f ) - 0.4233f ) < 0.002f && base::absolute ( media::curve_encode ( media::curve::ACESCCT, 0.18f ) - 0.4136f ) < 0.001f && base::absolute ( media::curve_encode ( media::curve::PQ, 1.0f ) - 0.5081f ) < 0.002f;

	for ( int32_t c = 1; c < static_cast < int32_t > ( media::curve::COUNT ); c++ ) {
		float probes [ 2 ] = { 0.05f, 0.5f };

		for ( float probe : probes )
			curves = curves && base::absolute ( media::curve_decode ( static_cast < media::curve > ( c ), media::curve_encode ( static_cast < media::curve > ( c ), probe ) ) - probe ) < 0.001f;
	}

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Mix width=16 height=16 duration=1\nlayer_add_solid name=Green color=#40c0ff\nlayer_add_solid name=Red color=#ff8020\nlayer_set blend=multiply", out ) == 0;
	comp::composition* mix = comp::project_find ( "Mix" );

	if ( !built || !mix )
		return false;

	comp::compose_frame ( *mix, 0.0, frame );

	uint32_t plain = draw::canvas_pixel ( frame, 8, 8 );
	bool switched = actions::script_run ( "color_working space=acescg", out ) == 0 && comp::project_now.working == media::space_find ( "acescg" ) && !draw::working_now.plain;

	comp::compose_frame ( *mix, 0.0, frame );

	uint32_t graded = draw::canvas_pixel ( frame, 8, 8 );
	int32_t solo = actions::script_run ( "layer_set layer=Red blend=normal color=#ff0000", out );

	comp::compose_frame ( *mix, 0.0, frame );

	uint32_t pure = draw::canvas_pixel ( frame, 8, 8 );
	bool managed = switched && solo == 0 && graded != plain && ( pure & 0xFFFFFF ) == 0xFF0000u;

	bool output = actions::script_run ( "color_working space=srgb_linear\nlayer_set layer=Red color=#808080", out ) == 0;

	comp::compose_frame ( *mix, 0.0, frame );

	base::list < uint8_t > packed;

	draw::canvas_pack_space ( frame, media::space_find ( "rec709" ), packed );
	output = output && packed.count ( ) > 4 && packed [ 0 ] >= 133 && packed [ 0 ] <= 135;

	temp_path ( "slate_proof_gray.png", path );
	script.clear ( );
	script.add ( "render_frame comp=Mix path=\"" ).add ( path.get ( ) ).add ( "\" inline=false\ncomp_create name=Read width=16 height=16 duration=1\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_gray.png\nfootage_interpret footage=slate_proof_gray.png space=slog3" );

	bool interpreted = actions::script_run ( script.get ( ), out ) == 0;
	comp::composition* read = comp::project_find ( "Read" );

	if ( !interpreted || !read )
		return false;

	comp::compose_frame ( *read, 0.0, frame );

	uint32_t logged = draw::canvas_pixel ( frame, 8, 8 );
	int32_t level = static_cast < int32_t > ( ( logged >> 16 ) & 255 );

	interpreted = level >= 171 && level <= 177 && comp::project_find_footage ( "slate_proof_gray.png" )->space == media::space_find ( "slog3" );

	base::json saved;

	actions::script_run ( "color_working space=p3_linear", out );
	comp::project_write ( saved );
	comp::project_reset ( );

	bool kept = comp::project_read ( saved ) && comp::project_now.working == media::space_find ( "p3_linear" ) && draw::working_now.space == comp::project_now.working && comp::project_find_footage ( "slate_proof_gray.png" ) && comp::project_find_footage ( "slate_proof_gray.png" )->space == media::space_find ( "slog3" );
	int32_t refused = actions::script_run ( "color_working space=slog3\nfootage_interpret footage=slate_proof_gray.png space=nowhere\nrender_frame comp=Mix space=nowhere", out );

	host::remove_file ( path.get ( ) );
	comp::project_reset ( );

	return matrices && curves && managed && output && interpreted && kept && refused == 3 && draw::working_now.plain;
}

bool proof::captions_keep_their_style ( ) {
	const char* srt = "1\n00:00:01,000 --> 00:00:02,000\n{\\an8}<font color=\"#ff0000\"><b><i>Hot &amp; red</i></b></font>\n\n2\n00:00:02,500 --> 00:00:03,000\n<u>Under</u>\n";
	const char* vtt = "WEBVTT\n\nNOTE a comment\n\n00:01.000 --> 00:02.000 align:left line:20%\n<v Ann><c.yellow>Hello</c></v>\n";
	base::list < media::cue > cues;
	base::list < media::cue > back;
	base::writer text;
	base::writer path;
	base::writer saved;
	base::writer script;
	base::writer out;
	base::list < uint8_t > file;

	bool tagged = media::captions_read ( reinterpret_cast < const uint8_t* > ( srt ), base::length ( srt ), cues ) && cues.count ( ) == 2 && cues [ 0 ].words.is ( "Hot & red" ) && cues [ 0 ].bold && cues [ 0 ].italic && cues [ 0 ].colored && cues [ 0 ].color [ 0 ] == 1.0f && cues [ 0 ].color [ 1 ] == 0.0f && cues [ 0 ].line == 10.0f && cues [ 1 ].underline && cues [ 1 ].words.is ( "Under" ) && !cues [ 1 ].bold;
	bool voiced = media::captions_read ( reinterpret_cast < const uint8_t* > ( vtt ), base::length ( vtt ), back ) && back.count ( ) == 1 && back [ 0 ].voice.is ( "Ann" ) && back [ 0 ].align.is ( "left" ) && back [ 0 ].line == 20.0f && back [ 0 ].colored && back [ 0 ].color [ 2 ] == 0.0f && back [ 0 ].words.is ( "Hello" );

	media::captions_write ( back, true, text );
	back.clear ( );

	bool web = media::captions_read ( reinterpret_cast < const uint8_t* > ( text.get ( ) ), text.size ( ), back ) && back.count ( ) == 1 && back [ 0 ].voice.is ( "Ann" ) && back [ 0 ].align.is ( "left" ) && back [ 0 ].line == 20.0f && back [ 0 ].colored;

	temp_path ( "slate_proof_styled.srt", path );
	temp_path ( "slate_proof_back.srt", saved );

	if ( !host::write_file ( path.get ( ), srt, base::length ( srt ) ) )
		return false;

	comp::project_reset ( );
	script.add ( "comp_create name=Talk width=400 height=200 duration=4\ncaption_import path=\"" ).add ( path.get ( ) ).add ( "\" size=20\ncaption_export path=\"" ).add ( saved.get ( ) ).add ( "\"" );

	int32_t failed = actions::script_run ( script.get ( ), out );
	comp::composition* talk = comp::project_find ( "Talk" );
	comp::layer* hot = talk ? comp::composition_find ( *talk, "Caption 1" ) : nullptr;
	comp::layer* under = talk ? comp::composition_find ( *talk, "Caption 2" ) : nullptr;

	if ( failed != 0 || !hot || !under )
		return false;

	float fill [ 4 ] = { };
	float place [ 4 ] = { };

	comp::property_at ( *comp::layer_property ( *hot, "fill" ), 1.0, fill );
	comp::property_at ( *comp::layer_property ( *hot, "position" ), 1.0, place );

	bool placed = hot->words.is ( "Hot & red" ) && hot->bold && hot->font_style.is ( "Bold Italic" ) && fill [ 0 ] == 1.0f && fill [ 1 ] == 0.0f && base::absolute ( place [ 1 ] - 40.0f ) < 0.01f && under->underline && !under->bold;

	back.clear ( );

	bool exported = host::read_file ( saved.get ( ), file ) && media::captions_read ( file.data ( ), file.count ( ), back ) && back.count ( ) == 2 && back [ 0 ].bold && back [ 0 ].italic && back [ 0 ].colored && back [ 0 ].line >= 0.0f && back [ 0 ].line < 33.0f && back [ 1 ].underline && back [ 0 ].words.is ( "Hot & red" );
	comp::letters_style plain;
	comp::letters_style lined;
	draw::outline bare;
	draw::outline marked;

	plain.size = 40.0f;
	lined.size = 40.0f;
	lined.underline = true;
	comp::letters_outline ( "Hi", plain, bare );
	comp::letters_outline ( "Hi", lined, marked );

	bool underlined = marked.xs.count ( ) > bare.xs.count ( ) && actions::script_run ( "layer_set layer=\"Caption 1\" underline=true", out ) == 0;

	hot = comp::composition_find ( *talk, "Caption 1" );
	underlined = underlined && hot && hot->underline;

	host::remove_file ( path.get ( ) );
	host::remove_file ( saved.get ( ) );
	comp::project_reset ( );

	return tagged && voiced && web && placed && exported && underlined;
}