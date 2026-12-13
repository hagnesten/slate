#include "proof/shape_proof/shape_proof.h"
#include "comp/operators/operators.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "base/math/math.h"

float proof::outline_reach ( const draw::outline& from ) {
	float most = 0.0f;

	for ( int32_t i = 0; i < from.xs.count ( ); i++ )
		most = base::most ( most, base::root ( from.xs [ i ] * from.xs [ i ] + from.ys [ i ] * from.ys [ i ] ) );

	return most;
}

bool proof::shapes_merge_operate_and_morph ( ) {
	draw::outline square;
	draw::outline grown;
	draw::outline turned;
	base::writer out;
	draw::canvas frame;

	draw::outline_rect ( square, -50.0f, -50.0f, 100.0f, 100.0f, 0.0f );
	grown = square;
	comp::path_offset ( grown, 10.0f );

	float before = outline_reach ( square );
	float after = outline_reach ( grown );
	bool offset = base::absolute ( after - before - 10.0f * 1.4142f ) < 1.0f;

	turned = square;
	comp::path_twist ( turned, 90.0f );

	bool twisted = base::absolute ( outline_reach ( turned ) - before ) < 0.01f && base::absolute ( turned.xs [ 0 ] - square.xs [ 0 ] ) > 1.0f;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=S width=200 height=100 duration=4\ncomp_set background=#000000\nlayer_add_shape name=Ring shape=ellipse width=80 height=80 color=#ffffff\nproperty_set property=position value=50,50\nshape_part_add shape=ellipse width=40 merge=subtract\nlayer_add_path name=Morph points=\"-20,-20 20,-20 20,20 -20,20\" color=#ffffff\nproperty_set property=position value=150,50\nshape_path_key time=0 points=\"-20,-20 20,-20 20,20 -20,20\"\nshape_path_key time=2 points=\"-40,-40 40,-40 40,40 -40,40\"", out ) == 0;
	comp::composition* s = comp::project_find ( "S" );

	if ( !built || !s )
		return false;

	comp::compose_frame ( *s, 0.0, frame );

	bool holed = ( draw::canvas_pixel ( frame, 50, 50 ) & 0xFFFFFF ) == 0 && ( draw::canvas_pixel ( frame, 80, 50 ) & 0xFFFFFF ) == 0xFFFFFFu && ( draw::canvas_pixel ( frame, 150, 50 ) & 0xFFFFFF ) == 0xFFFFFFu && ( draw::canvas_pixel ( frame, 180, 50 ) & 0xFFFFFF ) == 0;

	comp::compose_frame ( *s, 2.0, frame );

	bool morphed = ( draw::canvas_pixel ( frame, 185, 50 ) & 0xFFFFFF ) == 0xFFFFFFu;

	comp::compose_frame ( *s, 1.0, frame );
	morphed = morphed && ( draw::canvas_pixel ( frame, 177, 50 ) & 0xFFFFFF ) == 0xFFFFFFu && ( draw::canvas_pixel ( frame, 183, 50 ) & 0xFFFFFF ) == 0;

	bool operated = actions::script_run ( "shape_operator layer=Ring offset=8", out ) == 0;

	comp::compose_frame ( *s, 0.0, frame );
	operated = operated && ( draw::canvas_pixel ( frame, 50, 5 ) & 0xFFFFFF ) == 0xFFFFFFu;

	comp::layer* ring = comp::composition_find ( *s, "Ring" );
	comp::layer* morph = comp::composition_find ( *s, "Morph" );
	base::json saved;
	comp::layer again;
	comp::layer again_morph;

	if ( !ring || !morph )
		return false;

	comp::layer_write ( *ring, saved );

	bool kept = comp::layer_read ( saved, again ) && again.parts.count ( ) == 1 && again.parts [ 0 ].merge.is ( "subtract" );

	saved = base::json { };
	comp::layer_write ( *morph, saved );
	kept = kept && comp::layer_read ( saved, again_morph ) && again_morph.path_keys.count ( ) == 2;

	int32_t refused = actions::script_run ( "shape_part_add layer=Ring shape=blob\nshape_part_add layer=Ring merge=melt\nshape_operator layer=Ring\nshape_path_key layer=Ring points=\"0,0 1,1\"\nlayer_add_solid name=Plain\nshape_part_add layer=Plain", out );

	comp::project_reset ( );

	return offset && twisted && holed && morphed && operated && kept && refused == 5;
}