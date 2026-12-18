#include "proof/fx_proof/fx_proof.h"
#include "proof/workbench_proof/workbench_proof.h"
#include "fx/catalog/catalog.h"
#include "draw/gpu_compose/gpu_compose.h"
#include "draw/gpu_mask/gpu_mask.h"
#include "fx/tools/tools.h"
#include "fx/shading/shading.h"
#include "fx/looks/looks.h"
#include "fx/maps/maps.h"
#include "templates/library/library.h"
#include "host/gpu/gpu.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "proof/matte_proof/matte_proof.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "actions/registry/registry.h"
#include "actions/script/script.h"
#include "studio/frame/frame.h"
#include "studio/stage/stage.h"
#include "studio/menus/menus.h"
#include "studio/finder/finder.h"
#include "studio/command/command.h"
#include "studio/widgets/label/label.h"
#include "studio/widgets/rail/rail.h"
#include "studio/scale/scale.h"
#include "base/strings/strings.h"
#include "base/memory/memory.h"
#include "base/math/math.h"

void proof::fx_picture ( draw::canvas& out ) {
	draw::canvas_size ( out, 64, 48 );

	for ( int32_t y = 0; y < 48; y++ ) {
		for ( int32_t x = 0; x < 64; x++ ) {
			float* pixel = out.rgba.data ( ) + ( y * 64 + x ) * 4;
			bool inside = x >= 16 && x < 48 && y >= 12 && y < 36;
			float alpha = inside ? 1.0f : 0.0f;

			pixel [ 0 ] = draw::to_linear ( static_cast < float > ( x - 16 ) / 32.0f ) * alpha;
			pixel [ 1 ] = draw::to_linear ( 0.5f ) * alpha;
			pixel [ 2 ] = draw::to_linear ( static_cast < float > ( y - 12 ) / 24.0f ) * alpha;
			pixel [ 3 ] = alpha;
		}
	}
}

bool proof::fx_run ( const char* name, draw::canvas& picture, const char* setting, float value, double time ) {
	const fx::kind* known = fx::catalog_find ( name );
	float values [ fx::param_room ] [ 4 ] = { };
	fx::context when;

	if ( !known )
		return false;

	for ( int32_t i = 0; i < known->param_count; i++ ) {
		for ( int32_t c = 0; c < 4; c++ )
			values [ i ] [ c ] = known->params [ i ].start [ c ];

		if ( setting && base::equal ( known->params [ i ].name, setting ) )
			values [ i ] [ 0 ] = value;
	}

	when.time = time;
	when.seed = 11;
	fx::tones_ready ( );
	known->apply ( picture, values, when );

	return true;
}

float proof::fx_alpha_total ( const draw::canvas& from ) {
	float total = 0.0f;

	for ( int32_t i = 3; i < from.rgba.count ( ); i += 4 )
		total += from.rgba [ i ];

	return total;
}

void proof::blur_reference ( draw::canvas& picture, int32_t reach ) {
	int32_t width = picture.width;
	int32_t height = picture.height;
	float scale = 1.0f / static_cast < float > ( reach * 2 + 1 );
	base::list < float > spare;

	spare.resize ( width * height * 4 );

	for ( int32_t pass = 0; pass < 3; pass++ ) {
		for ( int32_t y = 0; y < height; y++ ) {
			for ( int32_t x = 0; x < width; x++ ) {
				for ( int32_t c = 0; c < 4; c++ ) {
					float sum = 0.0f;

					for ( int32_t k = x - reach; k <= x + reach; k++ )
						sum += k >= 0 && k < width ? picture.rgba [ ( y * width + k ) * 4 + c ] : 0.0f;

					spare [ ( y * width + x ) * 4 + c ] = sum * scale;
				}
			}
		}

		for ( int32_t y = 0; y < height; y++ ) {
			for ( int32_t x = 0; x < width; x++ ) {
				for ( int32_t c = 0; c < 4; c++ ) {
					float sum = 0.0f;

					for ( int32_t k = y - reach; k <= y + reach; k++ )
						sum += k >= 0 && k < height ? spare [ ( k * width + x ) * 4 + c ] : 0.0f;

					picture.rgba [ ( y * width + x ) * 4 + c ] = sum * scale;
				}
			}
		}
	}
}

bool proof::blur_matches_full_frame ( ) {
	const int32_t spots [ 4 ] [ 2 ] = { { 100, 60 }, { 2, 3 }, { 197, 117 }, { 40, 110 } };
	bool fine = true;

	for ( int32_t round = 0; round < 4 && fine; round++ ) {
		draw::canvas made;
		draw::canvas expected;
		int32_t reach = 2 + round * 3;

		draw::canvas_size ( made, 200, 120 );

		for ( float& each : made.rgba )
			each = 0.0f;

		for ( int32_t y = spots [ round ] [ 1 ] - 2; y <= spots [ round ] [ 1 ] + 2; y++ ) {
			for ( int32_t x = spots [ round ] [ 0 ] - 3; x <= spots [ round ] [ 0 ] + 3; x++ ) {
				if ( x < 0 || y < 0 || x >= 200 || y >= 120 )
					continue;

				float* pixel = made.rgba.data ( ) + ( y * 200 + x ) * 4;

				pixel [ 0 ] = 0.25f + 0.01f * static_cast < float > ( x % 7 );
				pixel [ 1 ] = 0.5f;
				pixel [ 2 ] = 0.125f * static_cast < float > ( y % 5 );
				pixel [ 3 ] = 0.75f;
			}
		}

		expected = made;
		blur_reference ( expected, reach );
		fx::blur_canvas ( made, static_cast < float > ( reach ) / 0.6f, static_cast < float > ( reach ) / 0.6f );

		for ( int32_t i = 0; i < made.rgba.count ( ) && fine; i++ )
			fine = base::absolute ( made.rgba [ i ] - expected.rgba [ i ] ) < 0.00001f;
	}

	draw::canvas empty;

	draw::canvas_size ( empty, 64, 32 );

	for ( float& each : empty.rgba )
		each = 0.0f;

	fx::blur_canvas ( empty, 20.0f, 20.0f );

	for ( float each : empty.rgba )
		fine = fine && each == 0.0f;

	return fine;
}

bool proof::simulation_effects_move ( ) {
	const char* names [ 6 ] = { "particles", "star_burst", "shatter", "drizzle", "caustics", "ball_action" };
	draw::canvas plain;
	bool moving = true;

	fx_picture ( plain );

	for ( int32_t i = 0; i < 6; i++ ) {
		draw::canvas early = plain;
		draw::canvas late = plain;
		draw::canvas again = plain;
		bool changed = false;

		fx_run ( names [ i ], early, nullptr, 0.0f, 0.55 );
		fx_run ( names [ i ], again, nullptr, 0.0f, 0.55 );
		fx_run ( names [ i ], late, i == 5 ? "scatter" : nullptr, 6.0f, 0.6 );

		for ( int32_t k = 0; k < early.rgba.count ( ) && !changed; k++ )
			changed = base::absolute ( early.rgba [ k ] - late.rgba [ k ] ) > 0.001f;

		for ( int32_t k = 0; k < early.rgba.count ( ); k++ )
			if ( early.rgba [ k ] != again.rgba [ k ] || !base::finite ( early.rgba [ k ] ) || early.rgba [ k ] < -0.0001f || early.rgba [ k ] > 1.0001f )
				moving = false;

		if ( !changed )
			moving = false;
	}

	draw::canvas spray;
	draw::canvas whole = plain;

	draw::canvas_size ( spray, 64, 48 );
	fx_run ( "particles", spray, "velocity", 0.0f, 0.0 );
	fx_run ( "shatter", whole, nullptr, 0.0f, 0.4 );

	bool born = draw::canvas_pixel ( spray, 32, 19 ) != 0u && fx_alpha_total ( spray ) > 30.0f && fx_alpha_total ( spray ) < 70.0f;
	bool held = fx_alpha_total ( whole ) == fx_alpha_total ( plain );
	draw::canvas rippled = plain;

	fx_run ( "drizzle", rippled, "displacement", 30.0f, 1.0 );

	bool kept = base::absolute ( fx_alpha_total ( rippled ) - fx_alpha_total ( plain ) ) < fx_alpha_total ( plain ) * 0.1f;

	return moving && born && held && kept && fx::catalog_now.count ( ) >= 260;
}

float proof::pixel_channel ( const draw::canvas& from, int32_t x, int32_t y, int32_t channel ) {
	int32_t at = ( y * from.width + x ) * 4 + channel;

	return x >= 0 && y >= 0 && x < from.width && at >= 0 && at < from.rgba.count ( ) ? from.rgba [ at ] : -1.0f;
}

bool proof::puppet_pins_bend_layers ( ) {
	base::writer out;
	draw::canvas bent;
	draw::canvas slid;
	draw::canvas still;
	draw::canvas plain;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Stage width=200 height=100 rate=10 duration=4\nlayer_add_solid name=Rope width=200 height=100\npuppet_pin at=20,50\npuppet_pin at=180,50\npuppet_move pin=2 to=180,90 time=0\nlayer_add_solid name=Block width=200 height=100\npuppet_pin at=100,50\npuppet_move to=130,50 time=0\nlayer_add_solid name=Still width=200 height=100 color=#3080c0\npuppet_pin at=30,20\npuppet_pin at=170,80", out ) == 0;
	comp::composition* stage = comp::project_find ( "Stage" );

	if ( !built || !stage )
		return false;

	const comp::layer* rope = comp::composition_find ( *stage, "Rope" );
	const comp::layer* block = comp::composition_find ( *stage, "Block" );
	const comp::layer* calm = comp::composition_find ( *stage, "Still" );

	if ( !rope || !block || !calm || rope->pins.count ( ) != 2 )
		return false;

	comp::layer unpinned = *calm;

	unpinned.pins.clear ( );
	comp::layer_picture ( *stage, *rope, 0.0, bent, 0 );
	comp::layer_picture ( *stage, *block, 0.0, slid, 0 );
	comp::layer_picture ( *stage, *calm, 0.0, still, 0 );
	comp::layer_picture ( *stage, unpinned, 0.0, plain, 0 );

	bool bends = pixel_channel ( bent, 10, 10, 3 ) > 0.99f && pixel_channel ( bent, 190, 20, 3 ) < 0.01f && pixel_channel ( bent, 190, 95, 3 ) > 0.99f;
	bool slides = pixel_channel ( slid, 10, 50, 3 ) < 0.01f && pixel_channel ( slid, 40, 50, 3 ) > 0.99f;
	bool rests = true;

	for ( int32_t y = 2; y < 98; y++ )
		for ( int32_t x = 2; x < 198; x++ )
			for ( int32_t c = 0; c < 4; c++ )
				if ( base::absolute ( pixel_channel ( still, x, y, c ) - pixel_channel ( plain, x, y, c ) ) > 0.01f )
					rests = false;

	base::json saved;
	comp::layer again;

	comp::layer_write ( *rope, saved );

	bool kept = comp::layer_read ( saved, again ) && again.pins.count ( ) == 2 && again.pins [ 1 ].rest [ 0 ] == 180.0f && comp::layer_property ( again, "pin_2" ) && comp::layer_property ( again, "pin_2" )->keys.count ( ) == 1;

	actions::script_run ( "layer_select layer=Rope\npuppet_list\npuppet_remove pin=1", out );
	rope = comp::composition_find ( *stage, "Rope" );

	bool removed = rope && rope->pins.count ( ) == 1 && rope->pins [ 0 ].name.is ( "pin_2" ) && !comp::layer_property ( *rope, "pin_1" );
	int32_t refused = actions::script_run ( "puppet_move pin=9 to=1,1\npuppet_pin at=1\npuppet_remove pin=nope", out );

	actions::script_run ( "puppet_clear", out );
	rope = comp::composition_find ( *stage, "Rope" );

	bool cleared = rope && rope->pins.empty ( ) && !comp::layer_property ( *rope, "pin_2" );

	comp::project_reset ( );

	return bends && slides && rests && kept && removed && refused == 3 && cleared;
}

bool proof::maps_push_pixels_by_layers_and_handles ( ) {
	base::writer out;
	draw::canvas pushed;
	draw::canvas bent;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Push width=100 height=50 rate=10 duration=1\nlayer_add_solid name=Map color=#ffffff width=100 height=50\nlayer_add_shape name=Bar shape=rectangle width=20 color=#ff0000\nproperty_set property=size value=20,50\nproperty_set property=position value=40,25\nfx_layer_displace map_layer=2 horizontal=10 vertical=0", out ) == 0;
	comp::composition* push = comp::project_find ( "Push" );
	const comp::layer* bar = push ? comp::composition_find ( *push, "Bar" ) : nullptr;

	if ( !built || !bar )
		return false;

	comp::layer_picture ( *push, *bar, 0.0, pushed, 0 );

	bool moved = pixel_channel ( pushed, 25, 25, 3 ) > 0.9f && pixel_channel ( pushed, 45, 25, 3 ) < 0.1f;

	fx_picture ( bent );
	fx_run ( "mesh_warp", bent, "right", 10.0f );

	bool warped = pixel_channel ( bent, 55, 24, 3 ) > 0.9f && pixel_channel ( bent, 20, 24, 3 ) > 0.9f && pixel_channel ( bent, 5, 24, 3 ) < 0.1f;
	draw::canvas shiny;

	comp::project_reset ( );
	actions::script_run ( "comp_create name=Shine width=100 height=50 rate=10 duration=1\nlayer_add_solid name=Room color=#ff0000 width=100 height=50\nlayer_add_solid name=Chrome color=#808080 width=100 height=50\nfx_environment environment_layer=2 strength=100", out );

	comp::composition* shine = comp::project_find ( "Shine" );
	const comp::layer* chrome = shine ? comp::composition_find ( *shine, "Chrome" ) : nullptr;
	const comp::layer* room = shine ? comp::composition_find ( *shine, "Room" ) : nullptr;

	if ( !chrome || !room || room->id != 2 )
		return false;

	comp::layer_picture ( *shine, *chrome, 0.0, shiny, 0 );

	bool reflected = pixel_channel ( shiny, 50, 25, 0 ) > 0.9f && pixel_channel ( shiny, 50, 25, 1 ) < 0.05f;
	draw::canvas noisy;
	draw::canvas matched;

	comp::project_reset ( );
	actions::script_run ( "comp_create name=Grain width=200 height=120 rate=10 duration=1\nlayer_add_solid name=Ref color=#808080 width=200 height=120\nfx_noise amount=30 colored=1 moving=0\nlayer_add_solid name=Clean color=#808080 width=200 height=120\nfx_match_grain reference_layer=2", out );

	comp::composition* grainy = comp::project_find ( "Grain" );
	const comp::layer* reference = grainy ? comp::composition_find ( *grainy, "Ref" ) : nullptr;
	const comp::layer* clean = grainy ? comp::composition_find ( *grainy, "Clean" ) : nullptr;

	if ( !reference || !clean || reference->id != 2 )
		return false;

	comp::layer_picture ( *grainy, *reference, 0.0, noisy, 0 );
	comp::layer_picture ( *grainy, *clean, 0.0, matched, 0 );

	bool grained = true;

	for ( int32_t c = 0; c < 3; c++ ) {
		float want = fx::grain_level ( noisy, c, 1 );
		float got = fx::grain_level ( matched, c, 1 );

		grained = grained && want > 0.01f && base::absolute ( got - want ) < want * 0.35f;
	}

	comp::project_reset ( );

	return moved && warped && reflected && grained && fx::catalog_now.count ( ) >= 267;
}

float proof::fx_ripple ( const draw::canvas& from, int32_t left, int32_t right, int32_t row ) {
	float total = 0.0f;

	for ( int32_t x = left; x + 1 < right; x++ )
		total += base::absolute ( pixel_channel ( from, x + 1, row, 0 ) - pixel_channel ( from, x, row, 0 ) );

	return total;
}

bool proof::brush_effects_blur_tile_and_paint ( ) {
	draw::canvas plain;
	draw::canvas smooth;
	draw::canvas tiled;
	draw::canvas relief;
	draw::canvas painted;
	draw::canvas mixed;
	base::writer out;

	fx_picture ( plain );
	smooth = plain;
	tiled = plain;
	relief = plain;
	painted = plain;
	fx_run ( "smart_blur", smooth, "radius", 3.0f );
	fx_run ( "motion_tile", tiled );
	fx_run ( "color_emboss", relief );
	fx_run ( "brush_strokes", painted );

	bool kept_edge = pixel_channel ( smooth, 16, 24, 3 ) > 0.99f && pixel_channel ( smooth, 15, 24, 3 ) < 0.01f;
	bool repeated = pixel_channel ( plain, 8, 24, 3 ) < 0.01f && pixel_channel ( tiled, 8, 24, 3 ) > 0.9f;
	bool raised = false;
	bool smeared = false;

	for ( int32_t i = 0; i < plain.rgba.count ( ); i++ ) {
		raised = raised || base::absolute ( relief.rgba [ i ] - plain.rgba [ i ] ) > 0.01f;
		smeared = smeared || base::absolute ( painted.rgba [ i ] - plain.rgba [ i ] ) > 0.01f;
	}

	comp::project_reset ( );
	actions::script_run ( "comp_create name=Depth width=100 height=50 rate=10 duration=1\nlayer_add_solid name=Map color=#ffffff width=50 height=50\nproperty_set property=position value=25,25\nlayer_add_solid name=Board width=100 height=50\nfx_checkerboard size=3\nfx_compound_blur blur_layer=2 maximum=6", out );

	comp::composition* depth = comp::project_find ( "Depth" );
	const comp::layer* board = depth ? comp::composition_find ( *depth, "Board" ) : nullptr;

	if ( !board )
		return false;

	comp::layer_picture ( *depth, *board, 0.0, mixed, 0 );

	bool focused = fx_ripple ( mixed, 5, 40, 25 ) < fx_ripple ( mixed, 60, 95, 25 ) * 0.3f;

	comp::project_reset ( );

	return kept_edge && repeated && raised && smeared && focused && fx::catalog_now.count ( ) >= 273;
}

bool proof::refine_matte_snaps_to_edges ( ) {
	draw::canvas picture;

	draw::canvas_size ( picture, 64, 48 );

	for ( int32_t y = 0; y < 48; y++ ) {
		for ( int32_t x = 0; x < 64; x++ ) {
			float* pixel = picture.rgba.data ( ) + ( y * 64 + x ) * 4;
			float alpha = x < 35 ? 1.0f : 0.0f;
			float tone = x < 32 ? 1.0f : 0.0f;

			pixel [ 0 ] = tone * alpha;
			pixel [ 1 ] = tone * alpha;
			pixel [ 2 ] = tone * alpha;
			pixel [ 3 ] = alpha;
		}
	}

	if ( !fx_run ( "refine_matte", picture, "radius", 4.0f ) )
		return false;

	return pixel_channel ( picture, 20, 24, 3 ) > 0.95f && pixel_channel ( picture, 33, 24, 3 ) < 0.5f && pixel_channel ( picture, 50, 24, 3 ) < 0.05f && fx::catalog_now.count ( ) >= 261;
}

bool proof::roto_brush_follows_a_subject ( ) {
	base::writer out;
	draw::canvas early;
	draw::canvas late;
	draw::canvas whole;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Scene width=200 height=100 rate=10 duration=2\nlayer_add_solid name=Sky color=#2050c0 width=200 height=100\nlayer_add_shape name=Ball shape=ellipse width=30 color=#e03020\nkey_add property=position time=0 value=50,50\nkey_add property=position time=1 value=110,50\ncomp_create name=Cut width=200 height=100 rate=10 duration=2\nlayer_add_comp source=Scene name=Clip\nroto_brush keep=\"45,50; 55,50\" size=10 reach=20 at=0 from=0 to=1", out ) == 0;
	comp::composition* cut = comp::project_find ( "Cut" );
	const comp::layer* clip = cut ? comp::composition_find ( *cut, "Clip" ) : nullptr;

	if ( !built || !clip || !clip->cutout.on )
		return false;

	comp::layer_picture ( *cut, *clip, 0.0, early, 0 );
	comp::layer_picture ( *cut, *clip, 1.0, late, 0 );

	float dx = 0.0f;
	float dy = 0.0f;

	comp::roto_offset ( clip->cutout, 1.0, 10.0, dx, dy );

	bool first = pixel_channel ( early, 50, 50, 3 ) > 0.9f && pixel_channel ( early, 150, 50, 3 ) < 0.05f && pixel_channel ( early, 50, 28, 3 ) < 0.1f;
	bool followed = base::absolute ( dx - 60.0f ) < 2.0f && base::absolute ( dy ) < 2.0f && pixel_channel ( late, 110, 50, 3 ) > 0.9f && pixel_channel ( late, 50, 50, 3 ) < 0.05f;
	base::json saved;
	comp::layer again;

	comp::layer_write ( *clip, saved );

	bool kept = comp::layer_read ( saved, again ) && again.cutout.on && again.cutout.keep_colors.count ( ) == clip->cutout.keep_colors.count ( ) && again.cutout.shift.count ( ) == 22;

	actions::script_run ( "roto_refine on=false", out );
	clip = comp::composition_find ( *cut, "Clip" );
	comp::layer_picture ( *cut, *clip, 0.0, whole, 0 );

	bool off = pixel_channel ( whole, 150, 50, 3 ) > 0.99f;

	actions::script_run ( "roto_clear", out );

	int32_t refused = actions::script_run ( "roto_brush keep=\"\"\nroto_brush keep=\"50,50\" at=5\nroto_refine feather=3", out );

	clip = comp::composition_find ( *cut, "Clip" );

	bool cleared = clip && clip->cutout.keep.empty ( );

	comp::project_reset ( );

	return first && followed && kept && off && refused == 3 && cleared;
}

bool proof::object_removal_fills_from_time_and_edges ( ) {
	base::writer out;
	draw::canvas moving;
	draw::canvas still;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Scene width=200 height=100 rate=10 duration=2\nlayer_add_solid name=Sky color=#2050c0 width=200 height=100\nlayer_add_shape name=Ball shape=ellipse width=30 color=#e03020\nkey_add property=position time=0 value=50,50\nkey_add property=position time=1 value=110,50\ncomp_create name=Dot width=200 height=100 rate=10 duration=2\nlayer_add_solid name=Grass color=#30a040 width=200 height=100\nlayer_add_shape name=Spot shape=ellipse width=16 color=#ffffff\nproperty_set property=position value=100,50\ncomp_create name=Clean width=200 height=100 rate=10 duration=2\nlayer_add_comp source=Scene name=Plate\nfill_remove box=60,30,40,40 soften=0\nlayer_add_comp source=Dot name=Field\nfill_remove method=edge region=\"85,35; 115,35; 115,65; 85,65\" soften=0", out ) == 0;
	comp::composition* clean = comp::project_find ( "Clean" );
	const comp::layer* plate = clean ? comp::composition_find ( *clean, "Plate" ) : nullptr;
	const comp::layer* field = clean ? comp::composition_find ( *clean, "Field" ) : nullptr;

	if ( !built || !plate || !field )
		return false;

	comp::layer_picture ( *clean, *plate, 0.5, moving, 0 );
	comp::layer_picture ( *clean, *field, 0.0, still, 0 );

	bool borrowed = pixel_channel ( moving, 80, 50, 2 ) > pixel_channel ( moving, 80, 50, 0 ) * 3.0f && base::absolute ( pixel_channel ( moving, 80, 50, 2 ) - pixel_channel ( moving, 150, 50, 2 ) ) < 0.01f;
	bool blended = base::absolute ( pixel_channel ( still, 100, 50, 1 ) - pixel_channel ( still, 20, 20, 1 ) ) < 0.01f && base::absolute ( pixel_channel ( still, 100, 50, 0 ) - pixel_channel ( still, 20, 20, 0 ) ) < 0.01f;
	base::json saved;
	comp::layer again;

	comp::layer_write ( *field, saved );

	bool kept = comp::layer_read ( saved, again ) && again.fills.count ( ) == 1 && again.fills [ 0 ].method == comp::fill_method::EDGE && again.fills [ 0 ].region.count ( ) == 8;
	int32_t refused = actions::script_run ( "fill_remove box=1,1,0,5\nfill_remove region=\"1,1; 2,2\"\nfill_remove box=1,1,5,5 method=magic\nfill_remove box=1,1,5,5 samples=99", out );

	actions::script_run ( "fill_list\nfill_clear", out );
	field = comp::composition_find ( *clean, "Field" );

	bool cleared = field && field->fills.empty ( );

	comp::project_reset ( );

	return borrowed && blended && kept && refused == 4 && cleared;
}

bool proof::paint_strokes_brush_clone_and_erase ( ) {
	base::writer out;
	draw::canvas early;
	draw::canvas late;

	comp::project_reset ( );

	bool built = actions::script_run ( "comp_create name=Wall width=200 height=100 rate=10 duration=4\nlayer_add_solid name=Plaster color=#000000 width=200 height=100\npaint_stroke points=\"20,50; 80,50\" size=10 hardness=100 color=#ffffff\npaint_stroke tool=eraser points=\"150,20\" size=10 hardness=100\npaint_stroke points=\"120,80\" size=8 hardness=100 color=#ff0000\npaint_stroke tool=clone points=\"160,80\" clone_offset=-40,0 size=8 hardness=100\npaint_stroke points=\"20,20; 120,20\" size=6 hardness=100 color=#00ff00 write_on=2\npaint_stroke points=\"180,50\" size=10 hardness=100 color=#ffffff to=1", out ) == 0;
	comp::composition* wall = comp::project_find ( "Wall" );
	comp::layer* plaster = wall ? comp::composition_find ( *wall, "Plaster" ) : nullptr;

	if ( !built || !plaster || plaster->strokes.count ( ) != 6 )
		return false;

	comp::layer_picture ( *wall, *plaster, 0.5, early, 0 );
	comp::layer_picture ( *wall, *plaster, 1.0, late, 0 );

	const float* brushed = early.rgba.data ( ) + ( 50 * 200 + 50 ) * 4;
	const float* beside = early.rgba.data ( ) + ( 62 * 200 + 50 ) * 4;
	const float* erased = early.rgba.data ( ) + ( 20 * 200 + 150 ) * 4;
	const float* cloned = early.rgba.data ( ) + ( 80 * 200 + 160 ) * 4;
	const float* drawn = late.rgba.data ( ) + ( 20 * 200 + 50 ) * 4;
	const float* undrawn = late.rgba.data ( ) + ( 20 * 200 + 100 ) * 4;
	const float* shown = early.rgba.data ( ) + ( 50 * 200 + 180 ) * 4;
	const float* gone = late.rgba.data ( ) + ( 50 * 200 + 180 ) * 4;
	bool painted = brushed [ 0 ] > 0.99f && brushed [ 3 ] > 0.99f && beside [ 0 ] < 0.01f && beside [ 3 ] > 0.99f;
	bool rubbed = erased [ 3 ] < 0.01f;
	bool copied = cloned [ 0 ] > 0.99f && cloned [ 1 ] < 0.01f;
	bool written = drawn [ 1 ] > 0.99f && undrawn [ 1 ] < 0.01f;
	bool timed = shown [ 0 ] > 0.99f && gone [ 0 ] < 0.01f;
	base::json saved;
	comp::layer again;

	comp::layer_write ( *plaster, saved );

	bool kept = comp::layer_read ( saved, again ) && again.strokes.count ( ) == 6 && again.strokes [ 3 ].tool == comp::stroke_tool::CLONE && again.strokes [ 3 ].clone_offset [ 0 ] == -40.0f && again.strokes [ 4 ].write_on == 2.0 && again.strokes [ 0 ].points.count ( ) == 4;

	actions::script_run ( "paint_remove stroke=6\npaint_list", out );
	plaster = comp::composition_find ( *wall, "Plaster" );

	bool trimmed = plaster && plaster->strokes.count ( ) == 5;
	int32_t refused = actions::script_run ( "paint_stroke tool=spray points=\"1,1\"\npaint_stroke tool=clone points=\"1,1\"\npaint_stroke points=\"1\"\npaint_remove stroke=9", out );

	actions::script_run ( "paint_clear", out );
	plaster = comp::composition_find ( *wall, "Plaster" );

	bool cleared = plaster && plaster->strokes.empty ( );

	comp::project_reset ( );

	return painted && rubbed && copied && written && timed && kept && trimmed && refused == 4 && cleared;
}

media::lut proof::proof_look;

const media::lut* proof::proof_look_find ( uint64_t id ) {
	return &proof_look;
}

draw::canvas proof::proof_frames;

bool proof::proof_mask ( const void* from, int32_t index, double time, draw::outline& out ) {
	float turn = static_cast < float > ( index % 7 ) * 0.4f + static_cast < float > ( time );

	out = draw::outline { };

	for ( int32_t i = 0; i < 7; i++ ) {
		float angle = turn + static_cast < float > ( i ) * 2.0f * base::pi / 7.0f;
		float reach = i % 2 == 0 ? 9.0f : 5.5f;

		draw::outline_point ( out, 20.3f + base::cosine ( angle ) * reach * 1.6f, 11.7f + base::sine ( angle ) * reach );
	}

	draw::outline_close ( out );

	return true;
}

bool proof::proof_sound ( const void* from, double start, double end, base::list < float >& out ) {
	int32_t count = static_cast < int32_t > ( ( end - start ) * 48000.0 + 0.5 );

	out.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {
		float t = static_cast < float > ( i ) / 48000.0f;

		out.push ( 0.4f * base::sine ( 2.0f * base::pi * 440.0f * t ) + 0.2f * base::sine ( 2.0f * base::pi * 2500.0f * t ) + 0.05f * base::sine ( 2.0f * base::pi * 90.0f * t ) );
	}

	return true;
}

bool proof::proof_words ( const void* from, int32_t id, double time, char* out, int32_t room ) {
	const char* words = "Slate 42";
	int32_t at = 0;

	for ( ; words [ at ] && at + 1 < room; at++ )
		out [ at ] = words [ at ];

	out [ at ] = 0;

	return room > 0;
}

float proof::proof_settings [ 8 ] [ 4 ];

bool proof::proof_setting ( const void* from, int32_t setting, double time, float* out ) {
	float turn = static_cast < float > ( time * 5.0 );

	if ( setting < 0 || setting >= 8 )
		return false;

	turn -= 2.0f * base::pi * base::floor ( turn / ( 2.0f * base::pi ) );

	for ( int32_t c = 0; c < 4; c++ )
		out [ c ] = proof_settings [ setting ] [ c ] * ( 0.6f + 0.4f * base::sine ( turn ) ) + 10.0f * base::sine ( turn );

	return true;
}

bool proof::proof_moment ( const void* from, double time, draw::canvas& out ) {
	return proof_layer ( from, 0, time, out );
}

bool proof::proof_layer ( const void* from, int32_t index, double time, draw::canvas& out ) {
	int32_t pixels = proof_frames.width * proof_frames.height;
	int32_t shift = ( index % 97 ) * 5 + static_cast < int32_t > ( base::floor ( static_cast < float > ( time * 13.0 ) ) ) + 1;

	if ( pixels <= 0 )
		return false;

	draw::canvas_size ( out, proof_frames.width, proof_frames.height );

	for ( int32_t i = 0; i < pixels; i++ ) {
		int32_t at = ( ( i + shift ) % pixels + pixels ) % pixels;

		for ( int32_t c = 0; c < 4; c++ )
			out.rgba [ i * 4 + c ] = proof_frames.rgba [ at * 4 + c ];
	}

	return true;
}

bool proof::gpu_effects_match_the_processor ( ) {
	draw::canvas start;
	uint32_t seed = 77;
	int32_t shaded = 0;
	bool fine = true;
	fx::look_find kept_looks = fx::looks_source;

	fx::catalog_fill ( );
	fx::tones_ready ( );
	media::lut_identity ( proof_look, 5 );

	for ( int32_t i = 0; i < 125; i++ ) {
		float red = proof_look.rgb [ i * 3 ];

		proof_look.rgb [ i * 3 ] = proof_look.rgb [ i * 3 + 2 ] * 0.8f + 0.1f;
		proof_look.rgb [ i * 3 + 1 ] = proof_look.rgb [ i * 3 + 1 ] * proof_look.rgb [ i * 3 + 1 ];
		proof_look.rgb [ i * 3 + 2 ] = red;
	}

	fx::looks_source = proof_look_find;
	draw::canvas_size ( start, 41, 23 );

	for ( int32_t i = 0; i < 41 * 23; i++ ) {
		seed = seed * 1664525u + 1013904223u;

		float alpha = i % 7 == 0 ? 0.0f : static_cast < float > ( seed >> 24 ) / 255.0f;

		for ( int32_t c = 0; c < 3; c++ ) {
			seed = seed * 1664525u + 1013904223u;
			start.rgba [ i * 4 + c ] = static_cast < float > ( seed >> 20 ) / 4096.0f * alpha;
		}

		start.rgba [ i * 4 + 3 ] = alpha;
	}

	fx::shading_now.software = true;

	if ( !fx::shading_ready ( ) ) {
		fx::shading_forget ( );
		fx::shading_now = fx::shading_state { };
		fx::looks_source = kept_looks;

		return !host::gpu_now.ready;
	}

	char picked [ 1024 ] = { };
	bool chosen = host::environment_read ( "SLATE_GOLDEN_EFFECTS", picked, 1024 ) && picked [ 0 ];

	for ( const fx::kind& each : fx::catalog_now ) {
		if ( !each.shade || ( chosen && !golden_picked ( picked, each.name ) ) )
			continue;

		for ( int32_t pass = 0; pass < 3 && fine; pass++ ) {
			float values [ fx::param_room ] [ 4 ] = { };
			fx::context when;
			draw::canvas processor = start;
			draw::canvas graphics = start;

			for ( int32_t i = 0; i < each.param_count; i++ ) {
				const fx::param& wanted = each.params [ i ];

				for ( int32_t c = 0; c < 4; c++ )
					values [ i ] [ c ] = wanted.start [ c ];

				if ( pass > 0 && wanted.size == 1 ) {
					seed = seed * 1664525u + 1013904223u;
					values [ i ] [ 0 ] = base::mix ( wanted.low, wanted.high, static_cast < float > ( seed >> 8 ) / 16777216.0f );
				}

				for ( int32_t c = 0; pass > 0 && wanted.size == 2 && c < 2; c++ ) {
					seed = seed * 1664525u + 1013904223u;
					values [ i ] [ c ] = base::mix ( -10.0f, 50.0f, static_cast < float > ( seed >> 8 ) / 16777216.0f );
				}
			}

			when.time = 0.5;
			when.seed = 11;
			when.length = 2.0;
			when.fetch = proof_moment;
			when.fetch_layer = proof_layer;
			when.fetch_mask = proof_mask;
			when.fetch_sound = proof_sound;
			when.fetch_source = proof_moment;
			when.fetch_setting = proof_setting;
			when.fetch_words = proof_words;

			for ( int32_t i = 0; i < 8; i++ )
				for ( int32_t c = 0; c < 4; c++ )
					proof_settings [ i ] [ c ] = values [ i ] [ c ];

			proof_frames = start;
			each.apply ( processor, values, when );
			fine = fx::shade_apply ( each, graphics, values, when );

			for ( int32_t i = 0; fine && i < processor.rgba.count ( ); i++ ) {
				fine = base::absolute ( processor.rgba [ i ] - graphics.rgba [ i ] ) < 0.003f;

				if ( !fine ) {
					base::writer why;
					base::writer where;

					why.add ( each.name ).add ( " pass " ).number ( pass ).add ( " at " ).number ( i ).add ( " cpu " ).number ( static_cast < int32_t > ( processor.rgba [ i ] * 100000.0f ) ).add ( " gpu " ).number ( static_cast < int32_t > ( graphics.rgba [ i ] * 100000.0f ) );

					for ( int32_t k = 0; k < each.param_count; k++ )
						why.add ( " p" ).number ( k ).add ( "=" ).number ( static_cast < int32_t > ( values [ k ] [ 0 ] * 1000.0f ) );

					temp_path ( "slate_gpu_mismatch.txt", where );
					host::write_file ( where.get ( ), reinterpret_cast < const uint8_t* > ( why.get ( ) ), base::length ( why.get ( ) ) );
				}
			}
		}

		shaded++;
	}

	fx::shading_forget ( );
	fx::shading_now = fx::shading_state { };
	fx::looks_source = kept_looks;

	return fine && ( chosen ? shaded > 0 : shaded >= 288 );
}

bool proof::golden_picked ( const char* list, const char* name ) {
	int32_t size = base::length ( name );

	for ( const char* at = list; *at; ) {
		const char* end = at;

		while ( *end && *end != ',' )
			end++;

		if ( end - at == size && base::starts ( at, name ) )
			return true;

		at = *end ? end + 1 : end;
	}

	return false;
}

bool proof::channel_effects_do_their_math ( ) {
	const fx::kind* math = fx::catalog_find ( "arithmetic" );
	const fx::kind* matte = fx::catalog_find ( "set_matte" );
	const fx::kind* matting = fx::catalog_find ( "remove_color_matting" );
	const fx::kind* combiner = fx::catalog_find ( "channel_combiner" );
	float values [ fx::param_room ] [ 4 ] = { };
	fx::context when;
	draw::canvas picture;
	float rgb [ 3 ];

	if ( !math || !matte || !matting || !combiner )
		return false;

	fx::tones_ready ( );
	draw::canvas_size ( picture, 2, 1 );

	float lit = fx::linear ( 200.0f / 255.0f );

	for ( int32_t c = 0; c < 3; c++ ) {
		picture.rgba [ c ] = lit;
		picture.rgba [ 4 + c ] = 0.0f;
	}

	picture.rgba [ 3 ] = 1.0f;
	picture.rgba [ 7 ] = 1.0f;
	values [ 0 ] [ 0 ] = 2.0f;
	values [ 1 ] [ 0 ] = 255.0f;
	values [ 2 ] [ 0 ] = 15.0f;
	values [ 3 ] [ 0 ] = 0.0f;
	values [ 4 ] [ 0 ] = 1.0f;
	math->apply ( picture, values, when );
	fx::color_get ( picture.rgba.data ( ), rgb );

	bool xored = base::absolute ( rgb [ 0 ] * 255.0f - 55.0f ) < 0.6f && base::absolute ( rgb [ 1 ] * 255.0f - 199.0f ) < 0.6f && base::absolute ( rgb [ 2 ] * 255.0f - 200.0f ) < 0.6f;

	values [ 0 ] [ 0 ] = 4.0f;
	values [ 1 ] [ 0 ] = 250.0f;
	values [ 4 ] [ 0 ] = 0.0f;
	math->apply ( picture, values, when );
	fx::color_get ( picture.rgba.data ( ), rgb );

	bool wrapped = base::absolute ( rgb [ 0 ] * 255.0f - 61.0f ) < 0.6f;

	for ( int32_t k = 0; k < 4; k++ )
		values [ 0 ] [ k ] = 0.0f;

	values [ 1 ] [ 0 ] = 4.0f;
	values [ 2 ] [ 0 ] = 1.0f;
	values [ 3 ] [ 0 ] = 0.0f;
	matte->apply ( picture, values, when );

	bool matted = picture.rgba [ 3 ] < 0.9f && picture.rgba [ 7 ] > 0.99f;

	draw::canvas_size ( picture, 1, 1 );
	picture.rgba [ 0 ] = picture.rgba [ 1 ] = picture.rgba [ 2 ] = 0.25f;
	picture.rgba [ 3 ] = 0.5f;
	values [ 0 ] [ 0 ] = values [ 0 ] [ 1 ] = values [ 0 ] [ 2 ] = 1.0f;
	matting->apply ( picture, values, when );

	bool cleaned = picture.rgba [ 0 ] < 0.001f && picture.rgba [ 3 ] == 0.5f;

	picture.rgba [ 0 ] = 0.5f;
	picture.rgba [ 1 ] = 0.0f;
	picture.rgba [ 2 ] = 0.0f;
	picture.rgba [ 3 ] = 1.0f;
	values [ 0 ] [ 0 ] = 0.0f;
	combiner->apply ( picture, values, when );
	fx::color_get ( picture.rgba.data ( ), rgb );

	bool split = rgb [ 0 ] < 0.01f && rgb [ 2 ] > 0.99f && base::absolute ( rgb [ 1 ] - fx::encoded ( 0.5f ) * 0.5f ) < 0.01f;

	return xored && wrapped && matted && cleaned && split;
}

bool proof::noise_effects_behave ( ) {
	const fx::kind* dust = fx::catalog_find ( "dust_and_scratches" );
	const fx::kind* changing = fx::catalog_find ( "noise_hls_auto" );
	const fx::kind* holes = fx::catalog_find ( "noise_alpha" );
	float values [ fx::param_room ] [ 4 ] = { };
	fx::context when;
	draw::canvas picture;

	if ( !dust || !changing || !holes )
		return false;

	fx::tones_ready ( );
	draw::canvas_size ( picture, 9, 9 );

	for ( int32_t i = 0; i < 81; i++ ) {
		picture.rgba [ i * 4 ] = picture.rgba [ i * 4 + 1 ] = picture.rgba [ i * 4 + 2 ] = 0.2f;
		picture.rgba [ i * 4 + 3 ] = 1.0f;
	}

	picture.rgba [ 40 * 4 ] = 1.0f;
	values [ 0 ] [ 0 ] = 1.0f;
	values [ 1 ] [ 0 ] = 20.0f;
	dust->apply ( picture, values, when );

	bool cleaned = base::absolute ( picture.rgba [ 40 * 4 ] - 0.2f ) < 0.0001f && picture.rgba [ 0 ] == 0.2f;

	draw::canvas first;
	draw::canvas later;

	values [ 0 ] [ 0 ] = 0.0f;
	values [ 1 ] [ 0 ] = 40.0f;
	values [ 2 ] [ 0 ] = 0.0f;
	values [ 3 ] [ 0 ] = 1.0f;
	values [ 4 ] [ 0 ] = 10.0f;
	first = picture;
	later = picture;
	when.time = 0.0;
	changing->apply ( first, values, when );
	when.time = 0.05;

	draw::canvas same = picture;

	changing->apply ( same, values, when );
	when.time = 0.15;
	changing->apply ( later, values, when );

	int32_t moved = 0;
	int32_t held = 0;

	for ( int32_t i = 0; i < 81 * 4; i++ ) {
		moved += first.rgba [ i ] != later.rgba [ i ] ? 1 : 0;
		held += first.rgba [ i ] != same.rgba [ i ] ? 1 : 0;
	}

	values [ 0 ] [ 0 ] = 200.0f;
	values [ 1 ] [ 0 ] = 0.0f;
	values [ 2 ] [ 0 ] = 0.0f;
	holes->apply ( picture, values, when );

	bool bounded = true;
	int32_t opened = 0;

	for ( int32_t i = 0; i < 81; i++ ) {
		float alpha = picture.rgba [ i * 4 + 3 ];

		bounded = bounded && alpha >= 0.0f && alpha <= 1.0f && picture.rgba [ i * 4 ] <= alpha + 0.000001f;
		opened += alpha < 0.99f ? 1 : 0;
	}

	return cleaned && moved > 20 && held == 0 && bounded && opened > 10;
}

bool proof::golden_frames_agree ( ) {
	base::writer out;
	int32_t compared = 0;
	bool fine = true;

	fx::shading_now.software = true;

	if ( !fx::shading_ready ( ) ) {
		fx::shading_forget ( );
		fx::shading_now = fx::shading_state { };

		return !host::gpu_now.ready;
	}

	for ( int32_t i = 0; i < templates::design_count && fine; i += 20 ) {
		base::writer script;
		draw::canvas processor;
		draw::canvas graphics;

		comp::project_reset ( );
		script.add ( "template_apply name=" ).add ( templates::designs [ i ].name ).add ( " title=Slate subtitle=Golden" );

		if ( actions::script_run ( script.get ( ), out ) != 0 || comp::project_now.comps.empty ( ) )
			continue;

		const comp::composition& made = comp::project_now.comps.back ( );
		double time = made.duration * 0.45;

		fx::shading_now.device = fx::render_device::PROCESSOR;
		comp::compose_frame ( made, time, processor );
		fx::shading_now.device = fx::render_device::GPU;
		comp::compose_frame ( made, time, graphics );
		fx::shading_now.device = fx::render_device::PROCESSOR;

		for ( int32_t p = 0; fine && p < processor.rgba.count ( ); p++ )
			fine = base::absolute ( processor.rgba [ p ] - graphics.rgba [ p ] ) < 0.004f;

		compared++;
	}

	const char* scenes [ 5 ] = {
		"comp_create name=Masked width=200 height=150 duration=1\nlayer_add_solid name=Card color=#60c0a0 width=170 height=130\nproperty_set property=rotation value=17\nmask_add shape=ellipse width=150 height=96\nmask_add shape=rectangle x=110 y=70 width=40 height=50 mode=subtract roundness=8\nmask_add shape=path points=\"20,20 150,30 120,120 30,100\" mode=intersect\nmask_add shape=ellipse x=40 y=40 width=30 height=30 mode=difference inverted=true\nlayer_add_solid name=Back color=#202840 width=200 height=150\nlayer_move layer=Back to=2",
		"comp_create name=Lit width=200 height=150 duration=1\nlayer_add_solid name=Wall color=#d08040 width=120 height=90\nlayer_3d\nproperty_set property=rotation_y value=35\nproperty_set property=rotation_x value=-20\nlayer_add_light ambient=15\nproperty_set property=position value=60,40,-260\nlayer_add_camera name=Lens\nproperty_set property=position value=130,70,-300\nproperty_set property=rotation_y value=6\nproperty_set property=rotation_x value=-4\nproperty_set property=rotation value=3",
		"comp_create name=Inner width=60 height=40\nlayer_add_solid name=Dot color=#40a0ff width=30 height=20\ncomp_create name=Outer width=200 height=150\nlayer_add_comp source=Inner\nproperty_set property=rotation value=33\nproperty_set property=scale value=170,60\nlayer_add_comp source=Inner\nproperty_set property=scale value=35\nproperty_set property=position value=150,40\nlayer_set blend=screen",
		"comp_create name=Mixed width=200 height=150 duration=1\nlayer_add_solid name=Back color=#405060 width=200 height=150\nlayer_add_solid name=One color=#e0a040 width=120 height=80\nproperty_set property=rotation value=20\nlayer_set blend=screen\nlayer_add_shape name=Two shape=ellipse width=110 color=#40a0e0\nproperty_set property=position value=120,90\nproperty_set property=opacity value=70\nlayer_set blend=multiply\nlayer_add_text text=Mix name=Three size=60 color=#ffffff\nlayer_set blend=overlay\nlayer_add_solid name=Four color=#ff4060 width=60 height=60\nproperty_set property=position value=50,110\nlayer_set blend=difference",
		"comp_create name=Glowing width=200 height=150 duration=1\nlayer_add_solid name=Back color=#203040 width=200 height=150\nlayer_add_solid name=Lamp color=#ffd080 width=60 height=60\nmask_add layer=Lamp shape=ellipse width=56 height=40\neffect_add layer=Lamp effect=glow threshold=40 radius=12 intensity=100\neffect_add layer=Lamp effect=drop_shadow opacity=90 distance=4 softness=6"
	};

	int32_t masked = draw::gpu_mask_now.applied;
	int32_t blended = draw::gpu_mask_now.blended;

	for ( int32_t i = 0; i < 5 && fine; i++ ) {
		draw::canvas processor;
		draw::canvas graphics;

		comp::project_reset ( );

		if ( actions::script_run ( scenes [ i ], out ) != 0 || comp::project_now.comps.empty ( ) ) {
			fine = false;

			break;
		}

		const comp::composition& made = comp::project_now.comps.back ( );

		fx::shading_now.device = fx::render_device::PROCESSOR;
		comp::compose_frame ( made, 0.0, processor );
		fx::shading_now.device = fx::render_device::GPU;

		int32_t uploads = draw::gpu_hold_now.uploads;
		int32_t fetches = draw::gpu_hold_now.fetches;
		int32_t layer_uploads = draw::gpu_layer_now.uploads;
		int32_t layer_fetches = draw::gpu_layer_now.fetches;

		comp::compose_frame ( made, 0.0, graphics );
		fx::shading_now.device = fx::render_device::PROCESSOR;

		if ( i == 0 )
			fine = draw::gpu_mask_now.applied > masked;

		if ( i == 2 )
			fine = draw::gpu_hold_now.uploads - uploads == 0 && draw::gpu_hold_now.fetches - fetches == 1 && !draw::gpu_hold_now.owner;

		if ( i == 4 )
			fine = draw::gpu_layer_now.uploads - layer_uploads == 1 && draw::gpu_layer_now.fetches - layer_fetches == 0 && draw::gpu_hold_now.fetches - fetches == 1 && !draw::gpu_layer_now.owner;

		if ( i == 3 )
			fine =draw::gpu_mask_now.blended - blended == 4 && draw::gpu_hold_now.uploads - uploads == 0 && draw::gpu_hold_now.fetches - fetches == 1;

		for ( int32_t p = 0; fine && p < processor.rgba.count ( ); p++ )
			fine = base::absolute ( processor.rgba [ p ] - graphics.rgba [ p ] ) < 0.004f;

		compared++;
	}

	comp::project_reset ( );
	fx::shading_forget ( );
	fx::shading_now = fx::shading_state { };

	return fine && compared >= 12;
}

bool proof::effect_catalog_is_complete ( ) {
	fx::catalog_fill ( );
	actions::registry_fill ( );

	for ( int32_t i = 0; i < fx::catalog_now.count ( ); i++ ) {
		const fx::kind& each = fx::catalog_now [ i ];
		base::writer tool;

		if ( !each.name || !each.title || !each.group || !each.about || !each.apply || base::length ( each.about ) < 20 )
			return false;

		for ( int32_t k = 0; k < each.param_count; k++ )
			if ( !each.params [ k ].name || !each.params [ k ].about || ( each.params [ k ].size == 1 && ( each.params [ k ].start [ 0 ] < each.params [ k ].low || each.params [ k ].start [ 0 ] > each.params [ k ].high ) ) )
				return false;

		for ( int32_t k = i + 1; k < fx::catalog_now.count ( ); k++ )
			if ( base::equal ( each.name, fx::catalog_now [ k ].name ) )
				return false;

		const actions::action* found = actions::registry_find ( tool.add ( "fx_" ).add ( each.name ).get ( ) );

		if ( !found || !found->group || !base::equal ( found->menu, "Effect" ) )
			return false;
	}

	return fx::catalog_now.count ( ) >= 40;
}

bool proof::every_effect_gives_clean_pixels ( ) {
	fx::catalog_fill ( );

	for ( const fx::kind& each : fx::catalog_now ) {
		draw::canvas picture;
		draw::canvas again;

		fx_picture ( picture );
		fx_picture ( again );

		if ( !fx_run ( each.name, picture ) || !fx_run ( each.name, again ) )
			return false;

		for ( int32_t i = 0; i < 64 * 48 * 4; i++ ) {
			float value = picture.rgba [ i ];

			if ( value != value || value < -0.0001f || value > 1.0001f || value != again.rgba [ i ] )
				return false;
		}

		for ( int32_t i = 0; i < 64 * 48; i++ )
			for ( int32_t c = 0; c < 3; c++ )
				if ( picture.rgba [ i * 4 + c ] > picture.rgba [ i * 4 + 3 ] + 0.0001f )
					return false;
	}

	return true;
}

bool proof::grade_effects_do_their_math ( ) {
	draw::canvas picture;
	draw::canvas plain;

	fx_picture ( plain );
	fx_picture ( picture );
	fx_run ( "gamma", picture, "gamma", 2.0f );

	bool bent = base::absolute ( static_cast < float > ( ( draw::canvas_pixel ( picture, 30, 20 ) >> 8 ) & 255 ) - 180.0f ) <= 1.0f;

	fx_picture ( picture );
	fx_run ( "channel_mixer", picture );

	bool same = true;

	for ( int32_t i = 0; i < 64 * 48 * 4 && same; i++ )
		same = base::absolute ( picture.rgba [ i ] - plain.rgba [ i ] ) < 0.004f;

	fx_picture ( picture );
	fx_run ( "lift_gamma_gain", picture, "gain", 200.0f );

	bool gained = ( ( draw::canvas_pixel ( picture, 30, 20 ) >> 8 ) & 255 ) == 255;

	fx_picture ( picture );
	fx_run ( "fade", picture, "amount", 100.0f );

	bool lifted = base::absolute ( static_cast < float > ( ( draw::canvas_pixel ( picture, 16, 12 ) >> 16 ) & 255 ) - 51.0f ) <= 1.0f;

	fx_picture ( picture );
	fx_run ( "spill_suppress", picture );

	bool cleaned = ( ( draw::canvas_pixel ( picture, 16, 12 ) >> 8 ) & 255 ) == 0 && ( ( draw::canvas_pixel ( picture, 47, 35 ) >> 8 ) & 255 ) >= 127;

	fx_picture ( picture );
	fx_run ( "invert_alpha", picture );

	bool swapped = draw::canvas_pixel ( picture, 2, 2 ) == 0xFF000000u && draw::canvas_pixel ( picture, 30, 20 ) == 0;

	fx_picture ( picture );
	fx_run ( "unmultiply", picture );

	uint32_t thin = draw::canvas_pixel ( picture, 16, 12 ) >> 24;
	bool keyed = thin > 30 && thin < 80 && ( draw::canvas_pixel ( picture, 47, 35 ) >> 24 ) > 200;

	fx_picture ( picture );
	fx_run ( "matte_choke", picture, "amount", 4.0f );

	bool shrunk = ( draw::canvas_pixel ( picture, 16, 24 ) >> 24 ) == 0 && ( draw::canvas_pixel ( picture, 32, 24 ) >> 24 ) == 255;

	fx_picture ( picture );
	fx_run ( "matte_choke", picture, "amount", -4.0f );

	bool grown = ( draw::canvas_pixel ( picture, 14, 24 ) >> 24 ) > 128 && ( draw::canvas_pixel ( picture, 4, 24 ) >> 24 ) == 0 && ( draw::canvas_pixel ( picture, 32, 24 ) >> 24 ) == 255;

	fx_picture ( picture );
	fx_run ( "leave_color", picture, "tolerance", 0.0f );

	uint32_t gray = draw::canvas_pixel ( picture, 40, 20 );
	bool drained = ( ( gray >> 16 ) & 255 ) == ( gray & 255 ) && ( ( gray >> 8 ) & 255 ) == ( gray & 255 );

	fx_picture ( picture );
	fx_run ( "black_white", picture );
	fx_run ( "fade", picture, "amount", 100.0f );
	fx_run ( "auto_levels", picture, "clip", 0.0f );

	float darkest = 1.0f;
	float brightest = 0.0f;

	for ( int32_t i = 0; i < 64 * 48; i++ ) {
		float rgb [ 3 ];

		if ( !fx::color_get ( picture.rgba.data ( ) + i * 4, rgb ) )
			continue;

		darkest = base::least ( darkest, fx::luma_of ( rgb ) );
		brightest = base::most ( brightest, fx::luma_of ( rgb ) );
	}

	bool stretched = darkest < 0.02f && brightest > 0.98f;

	return bent && same && gained && lifted && cleaned && swapped && keyed && shrunk && grown && drained && stretched && fx::catalog_now.count ( ) >= 59;
}

bool proof::warps_and_patterns_work ( ) {
	draw::canvas picture;
	draw::canvas plain;
	draw::canvas other;
	bool still = true;

	fx_picture ( plain );
	fx_picture ( picture );
	fx_run ( "transform", picture );
	fx_run ( "lens_distortion", picture, "amount", 0.0f );

	for ( int32_t i = 0; i < 64 * 48 * 4 && still; i++ )
		still = base::absolute ( picture.rgba [ i ] - plain.rgba [ i ] ) < 0.004f;

	fx_picture ( picture );
	fx_run ( "transform", picture, "position", 75.0f );

	bool moved = ( draw::canvas_pixel ( picture, 20, 24 ) >> 24 ) == 0 && ( draw::canvas_pixel ( picture, 60, 24 ) >> 24 ) == 255;

	fx_picture ( picture );
	fx_run ( "tile", picture, "columns", 2.0f );

	bool repeated = ( draw::canvas_pixel ( picture, 12, 12 ) >> 24 ) == 255 && ( draw::canvas_pixel ( picture, 44, 12 ) >> 24 ) == 255 && ( draw::canvas_pixel ( picture, 30, 12 ) >> 24 ) == 0;

	fx_picture ( picture );
	fx_run ( "rgb_split", picture, "distance", 4.0f );

	uint32_t fringe = draw::canvas_pixel ( picture, 13, 24 );
	bool split = ( fringe >> 24 ) == 255 && ( ( fringe >> 8 ) & 255 ) == 0 && ( draw::canvas_pixel ( picture, 8, 24 ) >> 24 ) == 0;

	fx_picture ( picture );
	fx_run ( "dots", picture, "size", 0.0f );

	uint32_t ground = draw::canvas_pixel ( picture, 30, 20 );
	bool cleared = base::absolute ( static_cast < float > ( ( ground >> 16 ) & 255 ) - 20.0f ) <= 1.0f && base::absolute ( static_cast < float > ( ground & 255 ) - 29.0f ) <= 1.0f;

	fx_picture ( picture );
	fx_run ( "circle", picture, "radius", 1000.0f );

	uint32_t gold = draw::canvas_pixel ( picture, 30, 20 );
	bool covered = base::absolute ( static_cast < float > ( ( gold >> 16 ) & 255 ) - 230.0f ) <= 1.0f && base::absolute ( static_cast < float > ( gold & 255 ) - 74.0f ) <= 1.0f && draw::canvas_pixel ( picture, 2, 2 ) == 0;

	fx_picture ( picture );
	fx_picture ( other );
	fx_run ( "fractal_noise", picture, "size", 8.0f );
	fx_run ( "fractal_noise", other, "evolution", 180.0f );

	float low = 1.0f;
	float high = 0.0f;
	bool drifted = false;

	for ( int32_t y = 12; y < 36; y++ )
		for ( int32_t x = 16; x < 48; x++ ) {
			low = base::least ( low, picture.rgba [ ( y * 64 + x ) * 4 ] );
			high = base::most ( high, picture.rgba [ ( y * 64 + x ) * 4 ] );
		}

	fx_picture ( picture );
	fx_run ( "fractal_noise", picture );

	for ( int32_t i = 0; i < 64 * 48 * 4 && !drifted; i++ )
		drifted = base::absolute ( picture.rgba [ i ] - other.rgba [ i ] ) > 0.02f;

	fx_picture ( picture );
	fx_run ( "kaleidoscope", picture );

	bool mirrored = draw::canvas_pixel ( picture, 40, 20 ) == draw::canvas_pixel ( picture, 40, 27 );
	bool angles = base::absolute ( base::angle_of ( 1.0f, 1.0f ) - base::pi * 0.25f ) < 0.0001f && base::absolute ( base::angle_of ( 0.0f, -1.0f ) - base::pi ) < 0.0001f && base::absolute ( base::angle_of ( -1.0f, 0.0f ) + base::pi * 0.5f ) < 0.0001f && base::absolute ( base::angle_of ( 1.0f, 3.0f ) - 0.3217506f ) < 0.0001f;

	return still && moved && repeated && split && cleared && covered && high - low > 0.2f && drifted && mirrored && angles && fx::catalog_now.count ( ) >= 74;
}

bool proof::finish_effects_work ( ) {
	draw::canvas picture;
	draw::canvas plain;
	bool still = true;
	bool flat = true;

	fx_picture ( plain );
	fx_picture ( picture );
	fx_run ( "zoom_blur", picture, "amount", 0.0f );
	fx_run ( "tilt_shift", picture, "blur", 0.0f );
	fx_run ( "spin_blur", picture, "angle", 0.0f );

	for ( int32_t i = 0; i < 64 * 48 * 4 && still; i++ )
		still = base::absolute ( picture.rgba [ i ] - plain.rgba [ i ] ) < 0.004f;

	fx_picture ( picture );
	fx_run ( "tilt_shift", picture );

	bool banded = base::same ( picture.rgba.data ( ) + 24 * 64 * 4, plain.rgba.data ( ) + 24 * 64 * 4, 64 * 4 * sizeof ( float ) ) && picture.rgba [ ( 13 * 64 + 30 ) * 4 + 3 ] < 0.99f;

	fx_picture ( picture );
	fx_run ( "spin_blur", picture, "angle", 90.0f );

	bool smeared = picture.rgba [ ( 8 * 64 + 32 ) * 4 + 3 ] > 0.02f && picture.rgba [ ( 24 * 64 + 32 ) * 4 + 3 ] > 0.99f;

	fx_picture ( picture );
	fx_run ( "long_shadow", picture, "angle", 0.0f );

	bool cast = base::absolute ( static_cast < float > ( draw::canvas_pixel ( picture, 52, 24 ) >> 24 ) - 102.0f ) <= 1.0f && ( draw::canvas_pixel ( picture, 10, 24 ) >> 24 ) == 0 && draw::canvas_pixel ( picture, 30, 20 ) == draw::canvas_pixel ( plain, 30, 20 );

	fx_picture ( picture );
	fx_run ( "inner_shadow", picture, "softness", 0.0f );

	bool shaded = picture.rgba [ ( 13 * 64 + 17 ) * 4 + 1 ] < plain.rgba [ ( 13 * 64 + 17 ) * 4 + 1 ] * 0.8f && base::absolute ( picture.rgba [ ( 30 * 64 + 42 ) * 4 + 1 ] - plain.rgba [ ( 30 * 64 + 42 ) * 4 + 1 ] ) < 0.01f && picture.rgba [ ( 13 * 64 + 17 ) * 4 + 3 ] == 1.0f;

	fx_picture ( picture );
	fx_run ( "strobe", picture, "rate", 3.0f );

	bool flashed = draw::canvas_pixel ( picture, 30, 20 ) == 0xFFFFFFFFu && draw::canvas_pixel ( picture, 2, 2 ) == 0;

	fx_picture ( picture );
	fx_run ( "strobe", picture );

	bool steady = draw::canvas_pixel ( picture, 30, 20 ) == draw::canvas_pixel ( plain, 30, 20 );

	fx_picture ( picture );
	fx_run ( "dither", picture );

	for ( int32_t y = 12; y < 36 && flat; y++ )
		for ( int32_t x = 16; x < 48 && flat; x++ ) {
			uint32_t pixel = draw::canvas_pixel ( picture, x, y );

			for ( int32_t shift = 0; shift < 24; shift += 8 )
				flat = flat && ( ( ( pixel >> shift ) & 255 ) == 0 || ( ( pixel >> shift ) & 255 ) == 255 );
		}

	fx_picture ( picture );
	fx_run ( "roughen_edges", picture );

	bool worn = picture.rgba [ ( 12 * 64 + 16 ) * 4 + 3 ] < 0.5f && picture.rgba [ ( 24 * 64 + 32 ) * 4 + 3 ] == 1.0f;

	fx_picture ( picture );
	fx_run ( "median", picture );

	bool kept = base::absolute ( picture.rgba [ ( 24 * 64 + 32 ) * 4 ] - plain.rgba [ ( 24 * 64 + 32 ) * 4 ] ) < 0.001f && picture.rgba [ ( 24 * 64 + 32 ) * 4 + 3 ] == 1.0f;

	fx_picture ( picture );
	fx_run ( "bevel", picture );

	bool raised = picture.rgba [ ( 24 * 64 + 16 ) * 4 + 1 ] != plain.rgba [ ( 24 * 64 + 16 ) * 4 + 1 ] && picture.rgba [ ( 24 * 64 + 47 ) * 4 + 1 ] != plain.rgba [ ( 24 * 64 + 47 ) * 4 + 1 ] && ( picture.rgba [ ( 24 * 64 + 16 ) * 4 + 1 ] > plain.rgba [ ( 24 * 64 + 16 ) * 4 + 1 ] ) != ( picture.rgba [ ( 24 * 64 + 47 ) * 4 + 1 ] > plain.rgba [ ( 24 * 64 + 47 ) * 4 + 1 ] );

	return still && banded && smeared && cast && shaded && flashed && steady && flat && worn && kept && raised && fx::catalog_now.count ( ) >= 87;
}

bool proof::color_effects_do_their_math ( ) {
	draw::canvas picture;

	fx_picture ( picture );
	fx_run ( "invert", picture );

	uint32_t flipped = draw::canvas_pixel ( picture, 16, 12 );
	bool inverted = ( ( flipped >> 16 ) & 255 ) == 255 && ( flipped & 255 ) == 255 && ( flipped >> 24 ) == 255 && draw::canvas_pixel ( picture, 2, 2 ) == 0;

	fx_picture ( picture );
	fx_run ( "threshold", picture );

	bool split = draw::canvas_pixel ( picture, 17, 13 ) == 0xFF000000u && draw::canvas_pixel ( picture, 46, 34 ) == 0xFFFFFFFFu;

	fx_picture ( picture );
	fx_run ( "fill", picture );

	uint32_t gold = draw::canvas_pixel ( picture, 30, 20 );
	bool filled = base::absolute ( static_cast < float > ( ( gold >> 16 ) & 255 ) - 230.0f ) <= 1.0f && base::absolute ( static_cast < float > ( ( gold >> 8 ) & 255 ) - 195.0f ) <= 1.0f && base::absolute ( static_cast < float > ( gold & 255 ) - 74.0f ) <= 1.0f;

	fx_picture ( picture );
	fx_run ( "black_white", picture );

	uint32_t gray = draw::canvas_pixel ( picture, 40, 20 );
	bool drained = ( ( gray >> 16 ) & 255 ) == ( gray & 255 ) && ( ( gray >> 8 ) & 255 ) == ( gray & 255 );

	fx_picture ( picture );
	fx_run ( "posterize", picture, "levels", 2.0f );

	uint32_t flat = draw::canvas_pixel ( picture, 20, 20 );
	bool stepped = ( ( flat >> 16 ) & 255 ) == 0 && ( ( ( flat >> 8 ) & 255 ) == 0 || ( ( flat >> 8 ) & 255 ) == 255 );

	fx_picture ( picture );
	fx_run ( "brightness_contrast", picture, "brightness", 50.0f );

	bool brighter = ( ( draw::canvas_pixel ( picture, 30, 20 ) >> 8 ) & 255 ) == 255;

	fx_picture ( picture );
	fx_run ( "luma_key", picture, "level", 50.0f );

	bool keyed = ( draw::canvas_pixel ( picture, 17, 13 ) >> 24 ) == 0 && ( draw::canvas_pixel ( picture, 46, 34 ) >> 24 ) == 255;

	fx_picture ( picture );
	fx_run ( "gradient", picture, "angle", 0.0f );

	bool ramped = ( ( draw::canvas_pixel ( picture, 46, 20 ) >> 16 ) & 255 ) > ( ( draw::canvas_pixel ( picture, 17, 20 ) >> 16 ) & 255 ) + 40;
	float hsl [ 3 ] = { };
	float back [ 3 ] = { };
	float tone [ 3 ] = { 0.9f, 0.3f, 0.2f };

	fx::to_hsl ( tone, hsl );
	fx::from_hsl ( hsl, back );

	bool round_trip = base::absolute ( back [ 0 ] - 0.9f ) < 0.002f && base::absolute ( back [ 1 ] - 0.3f ) < 0.002f && base::absolute ( back [ 2 ] - 0.2f ) < 0.002f;

	return inverted && split && filled && drained && stepped && brighter && keyed && ramped && round_trip;
}

bool proof::blur_and_shadow_spread_light ( ) {
	draw::canvas picture;
	draw::canvas sharp;
	float before = 0.0f;
	float after = 0.0f;

	draw::canvas_size ( picture, 200, 100 );

	for ( int32_t y = 40; y < 60; y++ )
		for ( int32_t x = 90; x < 110; x++ )
			for ( int32_t c = 0; c < 4; c++ )
				picture.rgba [ ( y * 200 + x ) * 4 + c ] = 1.0f;

	sharp.width = 200;
	sharp.height = 100;
	sharp.rgba = picture.rgba;

	for ( int32_t i = 0; i < 200 * 100; i++ )
		before += picture.rgba [ i * 4 + 3 ];

	fx_run ( "gaussian_blur", picture, "radius", 8.0f );

	for ( int32_t i = 0; i < 200 * 100; i++ )
		after += picture.rgba [ i * 4 + 3 ];

	float middle = picture.rgba [ ( 50 * 200 + 100 ) * 4 + 3 ];
	float edge = picture.rgba [ ( 50 * 200 + 89 ) * 4 + 3 ];
	float away = picture.rgba [ ( 50 * 200 + 60 ) * 4 + 3 ];
	bool soft = base::absolute ( after - before ) < before * 0.01f && middle > 0.6f && edge > 0.2f && edge < 0.8f && away == 0.0f;

	fx_run ( "drop_shadow", sharp, "distance", 20.0f );

	bool shadowed = sharp.rgba [ ( 50 * 200 + 100 ) * 4 ] == 1.0f && sharp.rgba [ ( 70 * 200 + 82 ) * 4 + 3 ] > 0.2f && sharp.rgba [ ( 70 * 200 + 82 ) * 4 ] < 0.01f && sharp.rgba [ ( 20 * 200 + 130 ) * 4 + 3 ] == 0.0f;

	return soft && shadowed;
}

bool proof::distort_effects_move_pixels ( ) {
	draw::canvas picture;

	fx_picture ( picture );

	uint32_t left = draw::canvas_pixel ( picture, 16, 20 );
	uint32_t right = draw::canvas_pixel ( picture, 47, 20 );

	fx_run ( "flip", picture );

	bool flipped = draw::canvas_pixel ( picture, 47, 20 ) == left && draw::canvas_pixel ( picture, 16, 20 ) == right;

	fx_picture ( picture );

	const fx::kind* shift = fx::catalog_find ( "offset" );
	float values [ fx::param_room ] [ 4 ] = { };
	fx::context when;

	values [ 0 ] [ 0 ] = 40.0f;
	values [ 0 ] [ 1 ] = 0.0f;
	shift->apply ( picture, values, when );

	bool wrapped = draw::canvas_pixel ( picture, 56, 20 ) == left && draw::canvas_pixel ( picture, 23, 20 ) == right && ( draw::canvas_pixel ( picture, 40, 20 ) >> 24 ) == 0;

	fx_picture ( picture );
	fx_run ( "mosaic", picture, "size", 8.0f );

	bool blocky = draw::canvas_pixel ( picture, 16, 16 ) == draw::canvas_pixel ( picture, 23, 23 ) && draw::canvas_pixel ( picture, 24, 16 ) != draw::canvas_pixel ( picture, 23, 16 );

	fx_picture ( picture );
	fx_run ( "mirror", picture );

	bool mirrored = draw::canvas_pixel ( picture, 40, 20 ) == draw::canvas_pixel ( picture, 23, 20 );

	return flipped && wrapped && blocky && mirrored;
}

bool proof::effect_actions_edit_layers ( ) {
	base::writer out;
	draw::canvas frame;
	base::json first;
	base::json second;
	base::writer text;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=E width=200 height=100\nlayer_add_solid name=Card color=#808080\nfx_invert\nfx_fill color=#ff0000 amount=100\neffect_add effect=gaussian_blur radius=0\neffect_set effect=2 on=false", out );
	comp::composition* e = comp::project_find ( "E" );

	if ( failed != 0 || !e || e->layers [ 0 ].effects.count ( ) != 3 )
		return false;

	comp::compose_frame ( *e, 0.0, frame );

	uint32_t value = draw::canvas_pixel ( frame, 100, 50 ) & 255;
	bool skipped = value >= 126 && value <= 128 && ( ( draw::canvas_pixel ( frame, 100, 50 ) >> 16 ) & 255 ) == value;

	failed = actions::script_run ( "effect_set effect=fill on=true\neffect_move effect=fill to=1\nkey_add property=fx1.amount time=0 value=0\nkey_add property=fx1.amount time=2 value=100", out );
	comp::compose_frame ( *e, 2.0, frame );

	bool ordered = failed == 0 && e->layers [ 0 ].effects [ 0 ].kind.is ( "fill" ) && draw::canvas_pixel ( frame, 100, 50 ) == 0xFF00FFFFu;

	comp::compose_frame ( *e, 0.0, frame );

	bool animated = ( draw::canvas_pixel ( frame, 100, 50 ) & 255 ) == value;

	comp::project_write ( first );
	base::json_write ( first, text );
	failed = actions::script_run ( "effect_remove effect=invert\neffect_list", out );

	bool removed = failed == 0 && e->layers [ 0 ].effects.count ( ) == 2 && base::find ( out.get ( ), "\"effect\":\"gaussian_blur\"" ) >= 0;
	int32_t refused = actions::script_run ( "effect_add effect=sparkle\nfx_gaussian_blur radius=wide\neffect_set effect=fill glitter=3\neffect_set effect=9 on=false\nfx_fill color=notacolor\neffect_move effect=fill to=7", out );
	bool worded = base::find ( out.get ( ), "no effect named 'sparkle'" ) >= 0 && base::find ( out.get ( ), "has no setting 'glitter'" ) >= 0;

	comp::project_reset ( );

	bool kept = base::json_parse ( text.get ( ), text.size ( ), second ) && comp::project_read ( second ) && comp::project_find ( "E" )->layers [ 0 ].effects.count ( ) == 3 && comp::layer_property ( comp::project_find ( "E" )->layers [ 0 ], "fx1.amount" )->keys.count ( ) == 2;

	comp::project_reset ( );

	return skipped && ordered && animated && removed && refused == 6 && worded && kept;
}

bool proof::adjustment_layers_change_what_is_below ( ) {
	base::writer out;
	draw::canvas frame;

	comp::project_reset ( );

	int32_t failed = actions::script_run ( "comp_create name=A width=200 height=100\ncomp_set background=#ffffff\nlayer_add_solid name=Under color=#ff0000 width=100 height=100\nproperty_set property=position value=50,50\nlayer_add_adjustment name=Grade\nfx_invert\nmask_add shape=rectangle x=100 y=25 width=200 height=50\nlayer_add_solid name=Over color=#00ff00 width=20 height=20\nproperty_set property=position value=20,20", out );
	comp::composition* a = comp::project_find ( "A" );

	if ( failed != 0 || !a )
		return false;

	comp::compose_frame ( *a, 0.0, frame );

	bool changed = draw::canvas_pixel ( frame, 60, 20 ) == 0xFF00FFFFu && draw::canvas_pixel ( frame, 150, 20 ) == 0xFF000000u;
	bool masked = draw::canvas_pixel ( frame, 60, 80 ) == 0xFFFF0000u && draw::canvas_pixel ( frame, 150, 80 ) == 0xFFFFFFFFu;
	bool above = draw::canvas_pixel ( frame, 20, 20 ) == 0xFF00FF00u;

	comp::project_reset ( );

	return changed && masked && above;
}

void proof::fx_two_colors ( draw::canvas& out, const float* left, const float* right ) {
	draw::canvas_size ( out, 64, 48 );

	for ( int32_t y = 0; y < 48; y++ )
		for ( int32_t x = 0; x < 64; x++ )
			for ( int32_t c = 0; c < 4; c++ )
				out.rgba [ ( y * 64 + x ) * 4 + c ] = x < 32 ? left [ c ] : right [ c ];
}

bool proof::utility_effects_do_their_jobs ( ) {
	const float green [ 4 ] = { 0.0f, 1.0f, 0.0f, 1.0f };
	const float red [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };
	const float bright [ 4 ] = { 2.0f, 2.0f, 2.0f, 1.0f };
	const float gray [ 4 ] = { 0.25f, 0.25f, 0.25f, 1.0f };
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	draw::canvas plain;
	draw::canvas work;

	fx_picture ( plain );
	work = plain;
	fx_run ( "magnify", work, nullptr, 0.0f, 0.0 );

	bool magnified = work.rgba [ ( 24 * 64 + 40 ) * 4 ] < plain.rgba [ ( 24 * 64 + 40 ) * 4 ] - 0.01f && base::absolute ( work.rgba [ ( 24 * 64 + 32 ) * 4 ] - plain.rgba [ ( 24 * 64 + 32 ) * 4 ] ) < 0.02f;

	fx_two_colors ( work, green, red );
	fx_run ( "color_range", work, nullptr, 0.0f, 0.0 );

	bool ranged = work.rgba [ ( 10 * 64 + 5 ) * 4 + 3 ] < 0.01f && work.rgba [ ( 10 * 64 + 50 ) * 4 + 3 ] > 0.99f;

	fx_two_colors ( work, green, red );
	fx_run ( "difference_key", work, nullptr, 0.0f, 0.0 );

	bool keyed = work.rgba [ ( 10 * 64 + 5 ) * 4 + 3 ] < 0.01f && work.rgba [ ( 10 * 64 + 50 ) * 4 + 3 ] > 0.99f;

	fx_run ( "difference_key", work, "screen", 2.0f, 0.0 );

	bool red_screen = work.rgba [ ( 10 * 64 + 50 ) * 4 + 3 ] < 0.01f;

	fx_two_colors ( work, bright, gray );
	fx_run ( "hdr_compander", work, nullptr, 0.0f, 0.0 );

	bool squeezed = base::absolute ( work.rgba [ ( 10 * 64 + 5 ) * 4 ] - 0.5f ) < 0.001f;

	fx_run ( "hdr_compander", work, "expand", 1.0f, 0.0 );

	bool restored = base::absolute ( work.rgba [ ( 10 * 64 + 5 ) * 4 ] - 2.0f ) < 0.001f && base::absolute ( work.rgba [ ( 10 * 64 + 50 ) * 4 ] - 0.25f ) < 0.001f;

	fx_two_colors ( work, bright, gray );
	fx_run ( "overbrights", work, nullptr, 0.0f, 0.0 );

	bool warned = work.rgba [ ( 10 * 64 + 5 ) * 4 ] > 0.99f && work.rgba [ ( 10 * 64 + 5 ) * 4 + 1 ] < 0.01f && work.rgba [ ( 10 * 64 + 50 ) * 4 ] == 0.25f;

	fx_two_colors ( work, clear, clear );

	for ( int32_t x = 0; x < 64; x++ )
		for ( int32_t c = 0; c < 4; c++ )
			work.rgba [ ( 20 * 64 + x ) * 4 + c ] = 1.0f;

	fx_run ( "flicker_filter", work, nullptr, 0.0f, 0.0 );

	bool softened = base::absolute ( work.rgba [ ( 20 * 64 + 9 ) * 4 + 3 ] - 0.75f ) < 0.001f && base::absolute ( work.rgba [ ( 19 * 64 + 9 ) * 4 + 3 ] - 0.125f ) < 0.001f && work.rgba [ ( 17 * 64 + 9 ) * 4 + 3 ] == 0.0f;

	fx_two_colors ( work, clear, clear );
	fx_run ( "ellipse", work, nullptr, 0.0f, 0.0 );

	bool ringed = work.rgba [ ( 24 * 64 + 32 ) * 4 + 3 ] < 0.01f && work.rgba [ ( 24 * 64 + 52 ) * 4 + 3 ] > 0.99f && work.rgba [ ( 2 * 64 + 2 ) * 4 + 3 ] < 0.01f;

	work = plain;
	fx_run ( "eyedropper_fill", work, nullptr, 0.0f, 0.0 );

	bool dropped = base::absolute ( work.rgba [ ( 14 * 64 + 18 ) * 4 ] - work.rgba [ ( 30 * 64 + 44 ) * 4 ] ) < 0.0001f && work.rgba [ ( 2 * 64 + 2 ) * 4 + 3 ] == 0.0f;
	float whole = fx_alpha_total ( plain );
	bool swept = true;
	bool bitten = true;

	work = plain;
	fx_run ( "line_sweep", work, "progress", 0.0f, 0.0 );
	swept = swept && base::absolute ( fx_alpha_total ( work ) - whole ) < 0.01f;
	work = plain;
	fx_run ( "line_sweep", work, "progress", 100.0f, 0.0 );
	swept = swept && fx_alpha_total ( work ) < 0.01f;
	work = plain;
	fx_run ( "line_sweep", work, nullptr, 0.0f, 0.0 );
	swept = swept && fx_alpha_total ( work ) > 0.1f * whole && fx_alpha_total ( work ) < 0.9f * whole;
	work = plain;
	fx_run ( "jaws_wipe", work, "progress", 0.0f, 0.0 );
	bitten = bitten && base::absolute ( fx_alpha_total ( work ) - whole ) < 0.01f;
	work = plain;
	fx_run ( "jaws_wipe", work, "progress", 100.0f, 0.0 );
	bitten = bitten && fx_alpha_total ( work ) < 0.01f;

	bool ok = magnified && ranged && keyed && red_screen && squeezed && restored && warned && softened && ringed && dropped && swept && bitten;

	if ( !ok ) {
		base::writer said;

		said.add ( "utility effects: magnify " ).number ( magnified ? 1 : 0 ).add ( " range " ).number ( ranged ? 1 : 0 ).add ( " key " ).number ( keyed ? 1 : 0 ).add ( " red " ).number ( red_screen ? 1 : 0 ).add ( " squeeze " ).number ( squeezed ? 1 : 0 ).add ( " restore " ).number ( restored ? 1 : 0 ).add ( " warn " ).number ( warned ? 1 : 0 ).add ( " soften " ).number ( softened ? 1 : 0 ).add ( " ring " ).number ( ringed ? 1 : 0 ).add ( " drop " ).number ( dropped ? 1 : 0 ).add ( " sweep " ).number ( swept ? 1 : 0 ).add ( " jaws " ).number ( bitten ? 1 : 0 ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	return ok;
}

bool proof::fx_wipe_ends ( const char* name, const draw::canvas& plain ) {
	draw::canvas work = plain;
	float whole = fx_alpha_total ( plain );

	fx_run ( name, work, "progress", 0.0f, 0.0 );

	bool start = base::absolute ( fx_alpha_total ( work ) - whole ) < 0.01f;

	work = plain;
	fx_run ( name, work, "progress", 100.0f, 0.0 );

	bool finish = fx_alpha_total ( work ) < 0.01f;

	work = plain;
	fx_run ( name, work, nullptr, 0.0f, 0.0 );

	bool middle = fx_alpha_total ( work ) > 0.05f * whole && fx_alpha_total ( work ) < 0.95f * whole;

	if ( !start || !finish || !middle ) {
		base::writer said;

		said.add ( "wipe " ).add ( name ).add ( ": start " ).number ( start ? 1 : 0 ).add ( " finish " ).number ( finish ? 1 : 0 ).add ( " middle " ).number ( middle ? 1 : 0 ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	return start && finish && middle;
}

bool proof::reveal_effects_do_their_jobs ( ) {
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	draw::canvas plain;
	draw::canvas full;
	draw::canvas work;

	fx_picture ( plain );
	fx_two_colors ( full, white, white );

	for ( int32_t y = 0; y < 48; y++ )
		for ( int32_t x = 0; x < 64; x++ )
			for ( int32_t c = 0; c < 3; c++ )
				full.rgba [ ( y * 64 + x ) * 4 + c ] = draw::to_linear ( static_cast < float > ( x ) / 63.0f * 0.5f + static_cast < float > ( y ) / 47.0f * 0.5f );

	bool wipes = fx_wipe_ends ( "light_wipe", full ) && fx_wipe_ends ( "radial_scale_wipe", full ) && fx_wipe_ends ( "burn_film", full );

	work = full;
	fx_run ( "glass_wipe", work, "progress", 0.0f, 0.0 );

	bool glass = base::absolute ( fx_alpha_total ( work ) - fx_alpha_total ( full ) ) < 0.01f;

	work = full;
	fx_run ( "glass_wipe", work, "progress", 100.0f, 0.0 );
	glass = glass && fx_alpha_total ( work ) < 0.01f;
	work = full;
	fx_run ( "split", work, nullptr, 0.0f, 0.0 );

	bool split = work.rgba [ ( 24 * 64 + 32 ) * 4 + 3 ] < 0.01f && work.rgba [ ( 24 * 64 + 5 ) * 4 + 3 ] > 0.99f && work.rgba [ ( 5 * 64 + 32 ) * 4 + 3 ] > 0.99f;

	work = full;
	fx_run ( "block_load", work, "progress", 100.0f, 0.0 );

	bool sharp = true;

	for ( int32_t i = 0; i < full.rgba.count ( ); i++ )
		sharp = sharp && base::absolute ( work.rgba [ i ] - full.rgba [ i ] ) < 0.0001f;

	work = full;
	fx_run ( "block_load", work, "progress", 0.0f, 0.0 );

	bool blocky = base::absolute ( work.rgba [ ( 3 * 64 + 3 ) * 4 ] - work.rgba [ ( 40 * 64 + 60 ) * 4 ] ) < 0.0001f;

	work = full;
	fx_run ( "scale_wipe", work, "progress", 0.0f, 0.0 );

	bool stretched = base::absolute ( work.rgba [ ( 10 * 64 + 60 ) * 4 ] - full.rgba [ ( 10 * 64 + 60 ) * 4 ] ) < 0.0001f;

	work = full;
	fx_run ( "scale_wipe", work, nullptr, 0.0f, 0.0 );
	stretched = stretched && base::absolute ( work.rgba [ ( 10 * 64 + 60 ) * 4 ] - work.rgba [ ( 10 * 64 + 40 ) * 4 ] ) < 0.0001f && work.rgba [ ( 10 * 64 + 60 ) * 4 ] < full.rgba [ ( 10 * 64 + 60 ) * 4 ];
	work = full;
	fx_run ( "smear", work, "amount", 0.0f, 0.0 );

	bool smeared = base::absolute ( work.rgba [ ( 24 * 64 + 38 ) * 4 ] - full.rgba [ ( 24 * 64 + 38 ) * 4 ] ) < 0.0001f;

	work = full;
	fx_run ( "smear", work, nullptr, 0.0f, 0.0 );
	smeared = smeared && work.rgba [ ( 24 * 64 + 38 ) * 4 ] < full.rgba [ ( 24 * 64 + 38 ) * 4 ] - 0.01f;
	work = full;
	fx_run ( "flow", work, "first_amount", 0.0f, 0.0 );

	bool flowed = work.rgba [ ( 24 * 64 + 50 ) * 4 ] != full.rgba [ ( 24 * 64 + 50 ) * 4 ];

	bool ok = wipes && glass && split && sharp && blocky && stretched && smeared && flowed;

	if ( !ok ) {
		base::writer said;

		said.add ( "reveal effects: wipes " ).number ( wipes ? 1 : 0 ).add ( " glass " ).number ( glass ? 1 : 0 ).add ( " split " ).number ( split ? 1 : 0 ).add ( " sharp " ).number ( sharp ? 1 : 0 ).add ( " blocky " ).number ( blocky ? 1 : 0 ).add ( " stretch " ).number ( stretched ? 1 : 0 ).add ( " smear " ).number ( smeared ? 1 : 0 ).add ( " flow " ).number ( flowed ? 1 : 0 ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	return ok;
}

bool proof::effect_menu_adds_from_a_submenu ( ) {
	studio::frame_state kept = studio::frame_now;
	draw::surface page;
	base::writer out;
	float x = studio::px ( studio::rail_width );

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::finder_close ( );
	studio::menus_now.open = -1;
	studio::menus_now.group = nullptr;
	studio::frame_now.active = studio::workspace::EDIT;
	draw::surface_size ( page, 1440, 1400 );
	actions::script_run ( "comp_create name=Menu\nlayer_add_solid name=Card", out );
	studio::menus_gather ( );

	for ( int32_t i = 0; i < studio::menus_now.count; i++ ) {
		float wide = studio::label_width ( studio::menus_now.names [ i ], draw::type_role::BODY ) + studio::px ( 16.0f );

		if ( base::equal ( studio::menus_now.names [ i ], "Effect" ) ) {
			x += wide * 0.5f;

			break;
		}

		x += wide;
	}

	pointer_frame ( page, 700.0f, 700.0f, false, false, false, 0.0 );
	pointer_click ( page, x, 20.0f, 0.1 );

	bool opened = studio::menus_now.open >= 0 && base::equal ( studio::menus_now.names [ studio::menus_now.open ], "Effect" );

	float row_y = 48.0f;
	double moment = 0.3;

	for ( ; row_y < 880.0f; row_y += 6.0f, moment += 0.4 ) {
		pointer_frame ( page, x, row_y, false, false, false, moment );
		pointer_frame ( page, x, row_y, false, false, false, moment + 0.2 );

		if ( studio::menus_now.group && base::equal ( studio::menus_now.group, "Blur" ) )
			break;
	}

	bool branched = studio::menus_now.group && base::equal ( studio::menus_now.group, "Blur" );

	pointer_frame ( page, x + 220.0f, row_y + 6.0f, false, false, false, moment + 0.3 );
	pointer_click ( page, x + 220.0f, row_y + 6.0f, moment + 0.4 );

	comp::composition* menu = comp::project_find ( "Menu" );
	bool added = menu && menu->layers [ 0 ].effects.count ( ) == 1 && menu->layers [ 0 ].effects [ 0 ].kind.is ( "gaussian_blur" ) && studio::menus_now.open < 0;

	comp::project_reset ( );
	studio::stage_forget ( );
	studio::command_now = studio::command_state { };
	studio::frame_now = kept;

	return opened && branched && added;
}