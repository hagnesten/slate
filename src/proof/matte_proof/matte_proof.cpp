#include "proof/matte_proof/matte_proof.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "actions/script/script.h"
#include "host/environment/environment.h"
#include "host/files/files.h"
#include "host/window/window.h"
#include "studio/finder_paths/finder_paths.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void proof::temp_path ( const char* name, base::writer& out ) {
	char folder [ 512 ] = { };

	if ( !host::environment_read ( "TEMP", folder, 512 ) && !host::environment_read ( "TMPDIR", folder, 512 ) )
		base::copy ( folder, "/tmp", 5 );

	out.add ( folder ).add ( "/" ).add ( name );
}

bool proof::masks_cut_layers ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=M width=400 height=300\nlayer_add_solid name=Red color=#ff0000\nmask_add shape=rectangle x=200 y=150 width=200 height=100\nmask_add shape=ellipse x=200 y=150 width=60 height=60 mode=subtract", out );
	comp::composition* m = comp::project_find ( "M" );

	if ( failed != 0 || !m )
		return false;

	comp::compose_frame ( *m, 0.0, frame );

	bool cut = draw::canvas_pixel ( frame, 120, 150 ) == 0xFFFF0000u && draw::canvas_pixel ( frame, 200, 150 ) == 0xFF000000u && draw::canvas_pixel ( frame, 80, 150 ) == 0xFF000000u && draw::canvas_pixel ( frame, 200, 90 ) == 0xFF000000u && draw::canvas_pixel ( frame, 290, 195 ) == 0xFFFF0000u;

	failed = actions::script_run ( "mask_set mask=1 inverted=true\nmask_remove mask=\"Mask 2\"", out );
	comp::compose_frame ( *m, 0.0, frame );

	bool flipped = failed == 0 && draw::canvas_pixel ( frame, 120, 150 ) == 0xFF000000u && draw::canvas_pixel ( frame, 20, 20 ) == 0xFFFF0000u && m->layers [ 0 ].masks.count ( ) == 1;

	failed = actions::script_run ( "mask_set mode=none", out );
	comp::compose_frame ( *m, 0.0, frame );

	bool ignored = failed == 0 && draw::canvas_pixel ( frame, 120, 150 ) == 0xFFFF0000u && draw::canvas_pixel ( frame, 20, 20 ) == 0xFFFF0000u;
	int32_t refused = actions::script_run ( "mask_add shape=blob\nmask_add mode=melt\nmask_set mask=9 feather=4\nmask_add shape=path points=\"10,10\"", out );

	comp::project_reset ( );

	return cut && flipped && ignored && refused == 4;
}

bool proof::masks_feather_expand_and_animate ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=F width=400 height=300\nlayer_add_solid name=White color=#ffffff\nmask_add shape=rectangle x=200 y=150 width=100 height=100 feather=30", out );
	comp::composition* f = comp::project_find ( "F" );

	if ( failed != 0 || !f )
		return false;

	comp::compose_frame ( *f, 0.0, frame );

	uint32_t middle = draw::canvas_pixel ( frame, 200, 150 ) & 0xFF;
	uint32_t edge = draw::canvas_pixel ( frame, 150, 150 ) & 0xFF;
	uint32_t outside = draw::canvas_pixel ( frame, 120, 150 ) & 0xFF;
	uint32_t far = draw::canvas_pixel ( frame, 40, 150 ) & 0xFF;
	bool soft = middle > 235 && edge > 150 && edge < 215 && outside > 0 && outside < edge && far == 0;

	failed = actions::script_run ( "mask_set feather=0 expansion=20", out );
	comp::compose_frame ( *f, 0.0, frame );

	bool grown = failed == 0 && draw::canvas_pixel ( frame, 135, 150 ) == 0xFFFFFFFFu && draw::canvas_pixel ( frame, 125, 150 ) == 0xFF000000u;

	failed = actions::script_run ( "mask_set expansion=-20", out );
	comp::compose_frame ( *f, 0.0, frame );

	bool shrunk = failed == 0 && draw::canvas_pixel ( frame, 160, 150 ) == 0xFF000000u && draw::canvas_pixel ( frame, 175, 150 ) == 0xFFFFFFFFu;

	failed = actions::script_run ( "mask_set expansion=0\nkey_add property=mask1.size time=0 value=100,100\nkey_add property=mask1.size time=2 value=300,100\nmask_set opacity=50", out );
	comp::compose_frame ( *f, 2.0, frame );

	uint32_t wide = draw::canvas_pixel ( frame, 80, 150 ) & 0xFF;
	bool moved = failed == 0 && wide >= 186 && wide <= 189 && ( draw::canvas_pixel ( frame, 30, 150 ) & 0xFF ) == 0;

	comp::project_reset ( );

	return soft && grown && shrunk && moved;
}

bool proof::track_mattes_cut_layers ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=T width=400 height=300\nlayer_add_shape name=Hole shape=ellipse width=100 color=#808080\nlayer_add_solid name=Fill color=#00ff00\nlayer_set matte=Hole", out );
	comp::composition* t = comp::project_find ( "T" );

	if ( failed != 0 || !t )
		return false;

	comp::compose_frame ( *t, 0.0, frame );

	bool alpha = draw::canvas_pixel ( frame, 200, 150 ) == 0xFF00FF00u && draw::canvas_pixel ( frame, 300, 150 ) == 0xFF000000u && !comp::composition_find ( *t, "Hole" )->shown;

	failed = actions::script_run ( "layer_set layer=Fill matte_mode=alpha_inverted", out );
	comp::compose_frame ( *t, 0.0, frame );

	bool inverted = failed == 0 && draw::canvas_pixel ( frame, 200, 150 ) == 0xFF000000u && draw::canvas_pixel ( frame, 300, 150 ) == 0xFF00FF00u;

	failed = actions::script_run ( "layer_set layer=Fill matte_mode=luma", out );
	comp::compose_frame ( *t, 0.0, frame );

	uint32_t dim = ( draw::canvas_pixel ( frame, 200, 150 ) >> 8 ) & 0xFF;
	bool luma = failed == 0 && dim > 110 && dim < 140;

	failed = actions::script_run ( "layer_set layer=Fill matte=\"\"", out );
	comp::compose_frame ( *t, 0.0, frame );

	bool removed = failed == 0 && draw::canvas_pixel ( frame, 300, 150 ) == 0xFF00FF00u;
	int32_t refused = actions::script_run ( "layer_set layer=Fill matte=Fill\nlayer_set layer=Fill matte=Nobody\nlayer_set layer=Fill matte_mode=shiny", out );

	comp::project_reset ( );

	return alpha && inverted && luma && removed && refused == 3;
}

bool proof::paths_and_strokes_draw ( ) {
	base::writer out;
	draw::canvas frame;
	base::json first;
	base::json second;
	base::writer text;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=P width=400 height=300\nlayer_add_path name=Tri points=\"100,250 200,50 300,250\" color=#ff0000\ndraw_stroke name=Line points=\"20,20 380,20\" color=#00ff00 width=10\nlayer_add_path name=Arc points=\"50,280,0,0,0,-80 350,280,0,-80,0,0\" closed=false stroke=#0000ff stroke_width=6", out );
	comp::composition* p = comp::project_find ( "P" );

	if ( failed != 0 || !p )
		return false;

	comp::compose_frame ( *p, 0.0, frame );

	bool filled = draw::canvas_pixel ( frame, 200, 200 ) == 0xFFFF0000u && draw::canvas_pixel ( frame, 110, 100 ) == 0xFF000000u;
	bool stroked = draw::canvas_pixel ( frame, 200, 20 ) == 0xFF00FF00u && draw::canvas_pixel ( frame, 200, 30 ) == 0xFF000000u && draw::canvas_pixel ( frame, 18, 20 ) == 0xFF00FF00u;
	bool curved = draw::canvas_pixel ( frame, 200, 220 ) == 0xFF0000FFu && draw::canvas_pixel ( frame, 200, 270 ) == 0xFF000000u;

	comp::project_write ( first );
	base::json_write ( first, text );
	comp::project_reset ( );

	bool kept = base::json_parse ( text.get ( ), text.size ( ), second ) && comp::project_read ( second ) && comp::bezier_count ( comp::project_find ( "P" )->layers [ 0 ].path ) == 2 && !comp::project_find ( "P" )->layers [ 0 ].path.closed;
	int32_t refused = actions::script_run ( "draw_stroke points=\"5,5\"\nlayer_add_path points=\"1,2,3 4,5\"", out );

	comp::project_reset ( );

	return filled && stroked && curved && kept && refused == 2;
}

bool proof::compositions_nest ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=Inner width=100 height=100\ncomp_set background=#ff00ff\nlayer_add_solid name=Dot color=#ffff00 width=40 height=40\ncomp_create name=Outer width=400 height=300\nlayer_add_comp source=Inner\nproperty_set property=position value=100,100\nproperty_set property=scale value=200", out );
	comp::composition* outer = comp::project_find ( "Outer" );

	if ( failed != 0 || !outer )
		return false;

	comp::compose_frame ( *outer, 0.0, frame );

	bool shown = draw::canvas_pixel ( frame, 100, 100 ) == 0xFFFFFF00u && draw::canvas_pixel ( frame, 30, 30 ) == 0xFF000000u && draw::canvas_pixel ( frame, 150, 100 ) == 0xFF000000u && draw::canvas_pixel ( frame, 130, 130 ) == 0xFFFFFF00u && comp::project_now.active == outer->id;
	int32_t refused = actions::script_run ( "layer_add_comp source=Outer\nlayer_add_comp comp=Inner source=Outer\nlayer_add_comp source=Missing", out );

	comp::project_reset ( );

	return shown && refused == 3;
}

bool proof::finder_completes_paths ( ) {
	base::writer root;
	base::writer inner;
	base::writer one;
	base::writer two;
	base::writer typed;
	base::writer filled;
	base::writer walked;
	base::list < host::folder_entry > places;
	studio::finder_path_query asked;

	temp_path ( "slate_paths", root );
	host::make_folder ( root.get ( ) );
	inner.add ( root.get ( ) ).add ( "/slate_shots" );
	host::make_folder ( inner.get ( ) );
	one.add ( root.get ( ) ).add ( "/slate_a.png" );
	two.add ( root.get ( ) ).add ( "/other.wav" );
	host::write_file ( one.get ( ), "x", 1 );
	host::write_file ( two.get ( ), "x", 1 );
	typed.add ( "footage_import path=" ).add ( root.get ( ) ).add ( "/SL" );

	bool read = studio::finder_path_read ( typed.get ( ), asked );

	studio::finder_path_list ( asked, places, 10 );

	bool listed = read && places.count ( ) == 2 && places [ 0 ].folder && base::equal ( places [ 0 ].name.get ( ), "slate_shots" ) && base::equal ( places [ 1 ].name.get ( ), "slate_a.png" );

	if ( listed ) {
		studio::finder_path_complete ( typed.get ( ), asked, places [ 1 ], filled );
		studio::finder_path_complete ( typed.get ( ), asked, places [ 0 ], walked );
	}

	bool completed = listed && base::ends ( filled.get ( ), "/slate_a.png" ) && base::starts ( filled.get ( ), "footage_import path=" ) && base::ends ( walked.get ( ), "/slate_shots/" );
	studio::finder_path_query other;
	bool ignored = !studio::finder_path_read ( "layer_set name=Box", other ) && !studio::finder_path_read ( "footage_import path=a b", other );
	studio::finder_path_query home;
	bool homed = studio::finder_path_read ( "footage_import path=", home ) && home.folder.get ( ) [ 0 ] != 0 && base::ends ( home.folder.get ( ), "/" );

	host::remove_file ( one.get ( ) );
	host::remove_file ( two.get ( ) );

	return listed && completed && ignored && homed;
}

bool proof::import_dialog_waits_for_the_window ( ) {
	base::writer out;

	if ( host::window_now.handle )
		return true;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "footage_browse", out );
	bool refused = failed == 1 && base::find ( out.get ( ), "needs the Slate window" ) >= 0 && comp::project_now.media.empty ( );

	comp::project_reset ( );

	return refused;
}

bool proof::footage_imports_and_draws ( ) {
	base::writer out;
	base::writer picture;
	base::writer project;
	base::writer script;
	draw::canvas frame;

	temp_path ( "slate_proof_picture.png", picture );
	temp_path ( "slate_proof_project.slate", project );
	comp::project_reset ( );
	script.add ( "comp_create name=Source width=64 height=32\ncomp_set background=#3366cc\nlayer_add_solid name=Half color=#ffcc00 width=32 height=32\nproperty_set property=position value=16,16\nrender_frame path=\"" ).add ( picture.get ( ) ).add ( "\" inline=false\ncomp_create name=Use width=200 height=100\nfootage_import path=\"" ).add ( picture.get ( ) ).add ( "\"\nlayer_add_footage footage=slate_proof_picture.png\nproperty_set property=scale value=200" );

	int32_t failed = actions::script_run ( script.get ( ), out );
	comp::composition* use = comp::project_find ( "Use" );

	if ( failed != 0 || !use || comp::project_now.media.count ( ) != 1 )
		return false;

	comp::compose_frame ( *use, 0.0, frame );

	bool drawn = draw::canvas_pixel ( frame, 60, 50 ) == 0xFFFFCC00u && draw::canvas_pixel ( frame, 140, 50 ) == 0xFF3366CCu && draw::canvas_pixel ( frame, 20, 50 ) == 0xFF000000u && draw::canvas_pixel ( frame, 100, 10 ) == 0xFF000000u;

	script.clear ( );
	script.add ( "project_save path=\"" ).add ( project.get ( ) ).add ( "\"\nproject_new\nproject_open path=\"" ).add ( project.get ( ) ).add ( "\"" );
	failed = actions::script_run ( script.get ( ), out );
	use = comp::project_find ( "Use" );

	bool reopened = failed == 0 && use && comp::project_now.media.count ( ) == 1 && !comp::project_now.media [ 0 ].missing;

	if ( reopened )
		comp::compose_frame ( *use, 0.0, frame );

	reopened = reopened && draw::canvas_pixel ( frame, 60, 50 ) == 0xFFFFCC00u;

	int32_t refused = actions::script_run ( "footage_import path=/no/such/file.png\nlayer_add_footage footage=ghost.png", out );

	host::remove_file ( picture.get ( ) );
	host::remove_file ( project.get ( ) );
	comp::project_reset ( );

	return drawn && reopened && refused == 2;
}