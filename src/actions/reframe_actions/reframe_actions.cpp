#include "actions/reframe_actions/reframe_actions.h"
#include "actions/layer_actions/layer_actions.h"
#include "actions/registry/registry.h"
#include "actions/args/args.h"
#include "comp/compose/compose.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void actions::reframe_focus ( const draw::canvas& frame, const base::list < float >& before, base::list < float >& light, float& x, float& y ) {
	int32_t wide = base::most ( frame.width / 4, 1 );
	int32_t tall = base::most ( frame.height / 4, 1 );
	double total = 0.0;
	double sum_x = 0.0;
	double sum_y = 0.0;

	light.resize ( wide * tall );

	for ( int32_t j = 0; j < tall; j++ ) {
		for ( int32_t i = 0; i < wide; i++ ) {
			float sum = 0.0f;

			for ( int32_t dy = 0; dy < 4; dy++ ) {
				for ( int32_t dx = 0; dx < 4; dx++ ) {
					const float* pixel = frame.rgba.data ( ) + ( ( j * 4 + dy ) * frame.width + i * 4 + dx ) * 4;

					sum += pixel [ 0 ] * 0.2126f + pixel [ 1 ] * 0.7152f + pixel [ 2 ] * 0.0722f;
				}
			}

			light [ j * wide + i ] = sum / 16.0f;
		}
	}

	for ( int32_t j = 1; j + 1 < tall; j++ ) {
		for ( int32_t i = 1; i + 1 < wide; i++ ) {
			float gx = light [ j * wide + i + 1 ] - light [ j * wide + i - 1 ];
			float gy = light [ ( j + 1 ) * wide + i ] - light [ ( j - 1 ) * wide + i ];
			float change = before.count ( ) == light.count ( ) ? base::absolute ( light [ j * wide + i ] - before [ j * wide + i ] ) : 0.0f;
			float weight = base::root ( gx * gx + gy * gy ) + change * 3.0f;

			weight *= weight;
			total += weight;
			sum_x += weight * ( static_cast < double > ( i ) + 0.5 );
			sum_y += weight * ( static_cast < double > ( j ) + 0.5 );
		}
	}

	x = total > 1.0e-9 ? static_cast < float > ( sum_x / total ) * 4.0f : static_cast < float > ( frame.width ) * 0.5f;
	y = total > 1.0e-9 ? static_cast < float > ( sum_y / total ) * 4.0f : static_cast < float > ( frame.height ) * 0.5f;
}

bool actions::reframe_auto ( const base::json& args, base::json& result, base::writer& error ) {
	comp::composition* source = args_comp ( args, error );

	if ( !source )
		return false;

	float ratio [ 4 ] = { };
	int32_t parts = 0;
	const char* aspect = base::json_text ( args, "aspect", "9:16" );
	double smooth = base::json_number ( args, "smooth", 0.5 );
	char given [ 32 ] = { };
	int32_t length = 0;

	while ( aspect [ length ] && length < 31 ) {
		given [ length ] = aspect [ length ] == ':' || aspect [ length ] == 'x' ? ',' : aspect [ length ];
		length++;
	}

	if ( !args_values ( given, ratio, parts ) || parts != 2 || ratio [ 0 ] <= 0.0f || ratio [ 1 ] <= 0.0f || smooth < 0.0 || smooth > 10.0 ) {
		error.add ( "aspect takes width:height such as 9:16, 1:1 or 4:5, and smooth 0 to 10 seconds" );

		return false;
	}

	int32_t width = source->width;
	int32_t height = source->height;

	if ( ratio [ 0 ] / ratio [ 1 ] < static_cast < float > ( source->width ) / static_cast < float > ( source->height ) )
		width = static_cast < int32_t > ( static_cast < float > ( source->height ) * ratio [ 0 ] / ratio [ 1 ] + 0.5f ) & ~1;
	else
		height = static_cast < int32_t > ( static_cast < float > ( source->width ) * ratio [ 1 ] / ratio [ 0 ] + 0.5f ) & ~1;

	int32_t frames = static_cast < int32_t > ( source->duration * source->rate - 0.0001 ) + 1;

	if ( frames > 6000 || width < 16 || height < 16 ) {
		error.add ( "auto-reframe handles up to 6000 frames and needs a frame at least 16 pixels across" );

		return false;
	}

	base::list < float > centers;
	base::list < float > before;
	base::list < float > light;
	uint64_t source_id = source->id;
	int32_t source_width = source->width;
	int32_t source_height = source->height;
	double rate = source->rate;
	double duration = source->duration;
	base::writer made_name;

	centers.resize ( frames * 2 );

	for ( int32_t f = 0; f < frames; f++ ) {
		draw::canvas frame;

		comp::compose_frame ( *source, static_cast < double > ( f ) / rate, frame, 0, false );
		reframe_focus ( frame, before, light, centers [ f * 2 ], centers [ f * 2 + 1 ] );
		before = static_cast < base::list < float >&& > ( light );
	}

	if ( frames > 1 ) {
		centers [ 0 ] = centers [ 2 ];
		centers [ 1 ] = centers [ 3 ];
	}

	int32_t reach = static_cast < int32_t > ( smooth * rate * 0.5 + 0.5 );
	base::list < float > settled;

	settled.resize ( frames * 2 );

	for ( int32_t f = 0; f < frames; f++ ) {
		float sum [ 2 ] = { };
		int32_t count = 0;

		for ( int32_t k = base::most ( f - reach, 0 ); k <= base::least ( f + reach, frames - 1 ); k++ ) {
			sum [ 0 ] += centers [ k * 2 ];
			sum [ 1 ] += centers [ k * 2 + 1 ];
			count++;
		}

		settled [ f * 2 ] = base::clamp ( sum [ 0 ] / static_cast < float > ( count ), static_cast < float > ( width ) * 0.5f, static_cast < float > ( source_width ) - static_cast < float > ( width ) * 0.5f );
		settled [ f * 2 + 1 ] = base::clamp ( sum [ 1 ] / static_cast < float > ( count ), static_cast < float > ( height ) * 0.5f, static_cast < float > ( source_height ) - static_cast < float > ( height ) * 0.5f );
	}

	made_name.add ( source->name.get ( ) ).add ( " " ).add ( aspect );

	float backdrop [ 4 ] = { source->background [ 0 ], source->background [ 1 ], source->background [ 2 ], source->background [ 3 ] };
	comp::composition& made = comp::project_add ( base::json_text ( args, "name", made_name.get ( ) ), width, height, rate, duration );

	for ( int32_t c = 0; c < 4; c++ )
		made.background [ c ] = backdrop [ c ];

	comp::layer plate = comp::layer_make ( comp::layer_kind::NESTED, "Reframed", static_cast < float > ( source_width ), static_cast < float > ( source_height ), duration );
	comp::property* place = comp::layer_property ( plate, "position" );

	plate.source = source_id;

	for ( int32_t f = 0; f < frames; f++ ) {
		float value [ 4 ] = { static_cast < float > ( width ) * 0.5f + static_cast < float > ( source_width ) * 0.5f - settled [ f * 2 ], static_cast < float > ( height ) * 0.5f + static_cast < float > ( source_height ) * 0.5f - settled [ f * 2 + 1 ], 0.0f, 0.0f };

		comp::property_set_key ( *place, static_cast < double > ( f ) / rate, value );
	}

	uint64_t made_id = made.id;
	comp::composition* target = comp::project_comp ( made_id );
	comp::property saved = *place;
	comp::layer& put = layer_put_top ( *target, plate );

	*comp::layer_property ( put, "position" ) = saved;
	comp::project_now.active = made_id;
	describe_comp ( *target, result );
	base::json_put ( result, "keys", static_cast < double > ( frames ) );

	return true;
}

void actions::reframe_actions_add ( ) {
	action& reframe = registry_add ( "reframe_auto", "Auto-reframe", "Composition", "Makes a new composition in another shape, such as 9:16 for phones, holding the source and panning it frame by frame to keep the busiest, moving part of the picture in view.", reframe_auto, true );

	with_text ( reframe, "comp", false, "Composition to reframe; the open one when left out" );
	with_text ( reframe, "aspect", false, "New shape as width:height, such as 9:16, 1:1 or 4:5; 9:16 when left out" );
	with_number ( reframe, "smooth", false, "Seconds the framing is averaged over so it glides rather than jitters, 0 to 10; 0.5 when left out" );
	with_text ( reframe, "name", false, "Name of the new composition" );
}