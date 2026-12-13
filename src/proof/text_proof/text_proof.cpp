#include "proof/text_proof/text_proof.h"
#include "comp/letters/letters.h"
#include "comp/compose/compose.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
#include "base/math/math.h"

int32_t proof::text_lit ( const draw::canvas& frame, int32_t x0, int32_t x1, uint32_t rgb ) {
	int32_t count = 0;

	for ( int32_t y = 0; y < frame.height; y++ )
		for ( int32_t x = x0; x < x1 && x < frame.width; x++ )
			count += ( draw::canvas_pixel ( frame, x, y ) & 0xFFFFFF ) == rgb ? 1 : 0;

	return count;
}

bool proof::text_selects_words_lines_and_boxes ( ) {
	base::writer out;
	draw::canvas frame;
	comp::letters_style plain;
	comp::letters_style boxed;
	draw::outline one;
	draw::outline wrapped;

	plain.size = 40.0f;
	plain.align = 0;
	boxed = plain;
	boxed.box_width = 120.0f;
	comp::letters_outline ( "one two three four", plain, one );
	comp::letters_outline ( "one two three four", boxed, wrapped );

	float low = 1e9f;
	float high = -1e9f;
	float right = -1e9f;

	for ( int32_t i = 0; i < wrapped.ys.count ( ); i++ ) {
		low = base::least ( low, wrapped.ys [ i ] );
		high = base::most ( high, wrapped.ys [ i ] );
		right = base::most ( right, wrapped.xs [ i ] );
	}

	bool wraps = high - low > 80.0f && right <= 121.0f && low >= 0.0f && comp::letters_units ( "one two  three", 1 ) == 3 && comp::letters_units ( "a\nb\nc", 2 ) == 3;

	boxed.box_height = 50.0f;
	wrapped = draw::outline { };
	comp::letters_outline ( "one two three four", boxed, wrapped );

	bool clipped = wrapped.ends.count ( ) < one.ends.count ( );

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Type width=400 height=100 duration=2\ncomp_set background=#000000\nlayer_add_text text=\"AAA BBB\" name=Words size=60 color=#ffffff align=left\nproperty_set property=position value=20,70\ntext_range unit=words start=0 end=50 soft=0 color=#ff0000", out ) == 0;
	comp::composition* type = comp::project_find ( "Type" );

	if ( !built || !type )
		return false;

	comp::compose_frame ( *type, 0.0, frame );

	int32_t red_left = text_lit ( frame, 0, 160, 0xFF0000u );
	int32_t white_left = text_lit ( frame, 0, 160, 0xFFFFFFu );
	int32_t red_right = text_lit ( frame, 160, 400, 0xFF0000u );
	int32_t white_right = text_lit ( frame, 160, 400, 0xFFFFFFu );
	bool colored = red_left > 200 && white_left * 10 < red_left && red_right * 10 < white_right && white_right > 200;
	bool faded = actions::script_run ( "text_range start=50 end=100 opacity=0", out ) == 0;

	comp::compose_frame ( *type, 0.0, frame );
	faded = faded && text_lit ( frame, 160, 400, 0xFFFFFFu ) == 0 && text_lit ( frame, 160, 400, 0xFF0000u ) == 0 && text_lit ( frame, 0, 160, 0xFFFFFFu ) > 200;

	bool animated = actions::script_run ( "layer_add_text text=Hello name=Hi size=40\ntext_animate layer=Hi preset=fade seconds=1", out ) == 0;
	comp::layer* hi = comp::composition_find ( *type, "Hi" );

	animated = animated && hi && comp::layer_property ( *hi, "char_opacity" ) && comp::text_pieced ( *hi );

	bool sized = actions::script_run ( "text_box layer=Words width=150 height=0", out ) == 0;
	comp::layer* words = comp::composition_find ( *type, "Words" );
	base::json saved;
	comp::layer again;

	if ( !words )
		return false;

	comp::layer_write ( *words, saved );

	bool kept = sized && comp::layer_read ( saved, again ) && again.box_width == 150.0f && again.range_unit.is ( "words" ) && comp::layer_property ( again, "char_fill" ) && comp::layer_property ( again, "char_opacity" );
	int32_t refused = actions::script_run ( "text_range layer=Words unit=pages\ntext_range layer=Words color=blue\ntext_box layer=Words width=-5\nlayer_add_solid name=Plate\ntext_range layer=Plate start=10", out );

	comp::project_reset ( );

	return wraps && clipped && colored && faded && animated && kept && refused == 4;
}