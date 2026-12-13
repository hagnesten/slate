#include "actions/roto_actions/roto_actions.h"
#include "actions/track_actions/track_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/compose/compose.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool actions::roto_points ( const comp::composition& in, const comp::layer& on, double time, const char* text, base::list < float >& out ) {
	base::list < float > given;
	draw::affine place = comp::layer_place ( in, on, time );

	out.clear ( );

	if ( !args_groups ( text, 2, 5000, given ) )
		return false;

	for ( int32_t i = 0; i < given.count ( ); i += 2 ) {
		float x = 0.0f;
		float y = 0.0f;

		draw::affine_apply ( place, given [ i ], given [ i + 1 ], x, y );
		out.push ( x );
		out.push ( y );
	}

	return true;
}

bool actions::roto_brush ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	comp::roto made;
	comp::layer plain = *on;
	double at = base::json_number ( args, "at", in->time );
	double from = base::json_number ( args, "from", base::most ( on->in_point, 0.0 ) );
	double to = base::json_number ( args, "to", base::least ( on->out_point, in->duration ) );
	const char* drop = base::json_text ( args, "drop", "" );
	bool follow = base::json_flag ( args, "track", true );
	draw::canvas picture;

	made.on = true;
	made.at = at;
	made.size = static_cast < float > ( base::json_number ( args, "size", 20.0 ) );
	made.reach = static_cast < float > ( base::json_number ( args, "reach", 60.0 ) );
	made.feather = static_cast < float > ( base::json_number ( args, "feather", 2.0 ) );
	made.choke = static_cast < float > ( base::json_number ( args, "choke", 0.0 ) );
	made.contrast = static_cast < float > ( base::json_number ( args, "contrast", 50.0 ) );
	plain.cutout = comp::roto { };

	if ( at < 0.0 || at > in->duration || from > at || to < at || ( to - from ) * in->rate > 1500.0 || made.size < 1.0f || made.size > 500.0f || made.reach < 0.0f || made.reach > 2000.0f || made.feather < 0.0f || made.feather > 200.0f || made.choke < -100.0f || made.choke > 100.0f || made.contrast < 0.0f || made.contrast > 100.0f ) {
		error.add ( "'at' must lie inside 'from' to 'to' (no more than 1500 frames), size 1 to 500, reach 0 to 2000, feather 0 to 200, choke -100 to 100 and contrast 0 to 100" );

		return false;
	}

	if ( !roto_points ( *in, *on, at, base::json_text ( args, "keep", "" ), made.keep ) || ( drop [ 0 ] && !roto_points ( *in, *on, at, drop, made.drop ) ) ) {
		error.add ( "'keep' and 'drop' take x,y pairs in the layer's own pixels, separated by semicolons" );

		return false;
	}

	comp::layer_picture ( *in, plain, at, picture, 0, 0 );

	if ( !comp::roto_learn ( picture, made ) ) {
		error.add ( "the 'keep' stroke does not cover any of the layer's picture at that time" );

		return false;
	}

	float center_x = 0.0f;
	float center_y = 0.0f;
	int32_t points = made.keep.count ( ) / 2;

	for ( int32_t i = 0; i < points; i++ ) {
		center_x += made.keep [ i * 2 ] / static_cast < float > ( points );
		center_y += made.keep [ i * 2 + 1 ] / static_cast < float > ( points );
	}

	int32_t base_frame = static_cast < int32_t > ( at * in->rate + 0.5 );
	int32_t first = follow ? static_cast < int32_t > ( from * in->rate + 0.5 ) : base_frame;
	int32_t last = follow ? base::least ( static_cast < int32_t > ( to * in->rate + 0.5 ), static_cast < int32_t > ( in->duration * in->rate - 0.0001 ) ) : base_frame;
	int32_t patch = base::clamp ( static_cast < int32_t > ( made.size ), 6, 32 );
	float weakest = 1.0f;

	first = base::most ( base::least ( first, base_frame ), 0 );
	last = base::most ( last, base_frame );
	made.first_frame = first;
	made.shift.resize ( ( last - first + 1 ) * 2 );

	for ( int32_t i = 0; i < made.shift.count ( ); i++ )
		made.shift [ i ] = 0.0f;

	for ( int32_t direction = -1; direction <= 1; direction += 2 ) {
		base::list < float > before;
		base::list < float > after;
		float x = center_x;
		float y = center_y;

		track_light ( picture, before );

		for ( int32_t frame = base_frame + direction; frame >= first && frame <= last; frame += direction ) {
			draw::canvas next;
			float next_x = x;
			float next_y = y;

			comp::layer_picture ( *in, plain, static_cast < double > ( frame ) / in->rate, next, 0, 0 );
			track_light ( next, after );
			weakest = base::least ( weakest, track_match ( before, after, next.width, next.height, x, y, patch, 32, next_x, next_y ) );
			x = base::clamp ( next_x, 0.0f, static_cast < float > ( next.width - 1 ) );
			y = base::clamp ( next_y, 0.0f, static_cast < float > ( next.height - 1 ) );
			made.shift [ ( frame - first ) * 2 ] = x - center_x;
			made.shift [ ( frame - first ) * 2 + 1 ] = y - center_y;
			before = static_cast < base::list < float >&& > ( after );
		}
	}

	base::list < float > matte;
	float total = 0.0f;
	float solid = 0.0f;

	comp::roto_matte ( made, at, in->rate, picture, matte );

	for ( int32_t i = 0; i < matte.count ( ); i++ ) {
		total += matte [ i ];
		solid += picture.rgba [ i * 4 + 3 ];
	}

	on->cutout = made;
	base::json_put ( result, "layer", on->name.get ( ) );
	base::json_put ( result, "keep_colors", static_cast < double > ( made.keep_colors.count ( ) / 3 ) );
	base::json_put ( result, "drop_colors", static_cast < double > ( made.drop_colors.count ( ) / 3 ) );
	base::json_put ( result, "frames", static_cast < double > ( last - first + 1 ) );
	base::json_put ( result, "confidence", static_cast < double > ( weakest ) );
	base::json_put ( result, "kept", solid > 0.0f ? static_cast < double > ( total / solid ) : 0.0 );

	return true;
}

bool actions::roto_refine ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	comp::roto& cut = on->cutout;
	float feather = static_cast < float > ( base::json_number ( args, "feather", cut.feather ) );
	float choke = static_cast < float > ( base::json_number ( args, "choke", cut.choke ) );
	float contrast = static_cast < float > ( base::json_number ( args, "contrast", cut.contrast ) );
	float reach = static_cast < float > ( base::json_number ( args, "reach", cut.reach ) );

	if ( cut.keep.empty ( ) || feather < 0.0f || feather > 200.0f || choke < -100.0f || choke > 100.0f || contrast < 0.0f || contrast > 100.0f || reach < 0.0f || reach > 2000.0f ) {
		error.add ( cut.keep.empty ( ) ? "this layer has no roto brush cutout yet" : "feather 0 to 200, choke -100 to 100, contrast 0 to 100 and reach 0 to 2000" );

		return false;
	}

	cut.feather = feather;
	cut.choke = choke;
	cut.contrast = contrast;
	cut.reach = reach;
	cut.on = base::json_flag ( args, "on", cut.on );
	base::json_put ( result, "on", cut.on );
	base::json_put ( result, "feather", static_cast < double > ( cut.feather ) );
	base::json_put ( result, "choke", static_cast < double > ( cut.choke ) );
	base::json_put ( result, "contrast", static_cast < double > ( cut.contrast ) );
	base::json_put ( result, "reach", static_cast < double > ( cut.reach ) );

	return true;
}

bool actions::roto_clear ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* in = args_comp ( args, error );
	comp::layer* on = in ? args_layer ( *in, args, error ) : nullptr;

	if ( !on )
		return false;

	base::json_put ( result, "removed", !on->cutout.keep.empty ( ) );
	on->cutout = comp::roto { };

	return true;
}

void actions::roto_actions_add ( ) {
	action& brush = registry_add ( "roto_brush", "Roto brush", "Layer", "Cuts a subject out of a layer from a stroke drawn over it: learns its colors against the background, follows it from frame to frame and keeps a soft-edged matte.", roto_brush, true );

	with_text ( brush, "comp", false, "Composition name; the open one when left out" );
	with_text ( brush, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_text ( brush, "keep", true, "x,y pairs in the layer's own pixels along the subject, separated by semicolons" );
	with_text ( brush, "drop", false, "x,y pairs over background to leave out; a ring around the subject is used when left out" );
	with_number ( brush, "size", false, "Brush diameter in pixels; 20 when left out" );
	with_number ( brush, "reach", false, "How far past the stroke the subject may spread, in pixels; 60 when left out" );
	with_number ( brush, "at", false, "The frame the strokes were drawn on, in seconds; the playhead when left out" );
	with_number ( brush, "from", false, "First time to follow the subject to; the layer's start when left out" );
	with_number ( brush, "to", false, "Last time to follow the subject to; the layer's end when left out" );
	with_flag ( brush, "track", false, "Follow the subject from frame to frame; true when left out" );
	with_number ( brush, "feather", false, "Edge softness in pixels; 2 when left out" );
	with_number ( brush, "choke", false, "Shrinks the matte (above 0) or grows it (below 0), -100 to 100" );
	with_number ( brush, "contrast", false, "Edge sharpness, 0 to 100; 50 when left out" );

	action& refine = registry_add ( "roto_refine", "Refine roto edge", "Layer", "Changes the feather, choke, contrast and reach of a layer's roto brush cutout, or turns it off and on.", roto_refine, true );

	with_text ( refine, "comp", false, "Composition name; the open one when left out" );
	with_text ( refine, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
	with_number ( refine, "feather", false, "Edge softness in pixels" );
	with_number ( refine, "choke", false, "Shrinks the matte (above 0) or grows it (below 0)" );
	with_number ( refine, "contrast", false, "Edge sharpness, 0 to 100" );
	with_number ( refine, "reach", false, "How far past the stroke the subject may spread, in pixels" );
	with_flag ( refine, "on", false, "true or false; leaves it as it is when left out" );

	action& clear = registry_add ( "roto_clear", "Remove roto brush", "Layer", "Removes a layer's roto brush cutout and shows the whole layer again.", roto_clear, true );

	with_text ( clear, "comp", false, "Composition name; the open one when left out" );
	with_text ( clear, "layer", false, "Layer name or its number from the top; the selected layer when left out" );
}