#include "comp/composition/composition.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

comp::layer* comp::composition_layer ( composition& in, uint64_t id ) {
	for ( layer& each : in.layers )
		if ( each.id == id )
			return &each;

	return nullptr;
}

comp::bus* comp::composition_bus ( composition& in, uint64_t id ) {
	for ( bus& each : in.buses )
		if ( each.id == id )
			return &each;

	return nullptr;
}

const comp::bus* comp::composition_bus ( const composition& in, uint64_t id ) {
	for ( const bus& each : in.buses )
		if ( each.id == id )
			return &each;

	return nullptr;
}

comp::layer* comp::composition_find ( composition& in, const char* key ) {
	int64_t number = 0;

	if ( !key || !key [ 0 ] )
		return nullptr;

	if ( base::starts ( key, "id:" ) && base::parse_whole ( key + 3, number ) )
		return composition_layer ( in, static_cast < uint64_t > ( number ) );

	for ( layer& each : in.layers )
		if ( each.name.is ( key ) )
			return &each;

	if ( base::parse_whole ( key, number ) && number >= 1 && number <= in.layers.count ( ) )
		return &in.layers [ static_cast < int32_t > ( number - 1 ) ];

	return nullptr;
}

int32_t comp::composition_index ( const composition& in, uint64_t id ) {
	for ( int32_t i = 0; i < in.layers.count ( ); i++ )
		if ( in.layers [ i ].id == id )
			return i;

	return -1;
}

bool comp::composition_move ( composition& in, uint64_t id, int32_t to ) {
	int32_t from = composition_index ( in, id );

	if ( from < 0 || to < 0 || to >= in.layers.count ( ) )
		return false;

	layer moved = in.layers [ from ];
	int32_t step = to > from ? 1 : -1;

	for ( int32_t i = from; i != to; i += step )
		in.layers [ i ] = in.layers [ i + step ];

	in.layers [ to ] = moved;

	return true;
}

double comp::composition_work_start ( const composition& in ) {
	return base::clamp ( in.work_from, 0.0, in.duration );
}

double comp::composition_work_end ( const composition& in ) {
	return in.work_to > in.work_from ? base::least ( in.work_to, in.duration ) : in.duration;
}

void comp::composition_write ( const composition& from, base::json& out ) {
	base::json_put ( out, "id", static_cast < double > ( from.id ) );
	base::json_put ( out, "name", from.name.get ( ) );
	base::json_put ( out, "width", static_cast < double > ( from.width ) );
	base::json_put ( out, "height", static_cast < double > ( from.height ) );
	base::json_put ( out, "rate", from.rate );
	base::json_put ( out, "duration", from.duration );
	base::json_put ( out, "time", from.time );
	base::json_put ( out, "shutter", from.shutter );
	base::json_put ( out, "blur_samples", static_cast < double > ( from.blur_samples ) );

	if ( from.hide_shy )
		base::json_put ( out, "hide_shy", true );

	if ( !from.blur_on )
		base::json_put ( out, "motion_blur", false );

	if ( !from.blend_on )
		base::json_put ( out, "frame_blend", false );

	if ( from.work_to > from.work_from ) {
		base::json_put ( out, "work_from", from.work_from );
		base::json_put ( out, "work_to", from.work_to );
	}

	for ( int32_t i = 0; i < 4; i++ ) {
		base::json& part = base::json_add ( base::json_set ( out, "background" ) );

		part.kind = base::json_kind::NUMBER;
		part.number = from.background [ i ];
	}

	for ( const marker& each : from.markers ) {
		base::json& made = base::json_add ( base::json_set ( out, "markers" ) );

		base::json_put ( made, "time", each.time );
		base::json_put ( made, "text", each.words.get ( ) );
	}

	for ( const exposed& each : from.controls ) {
		base::json& made = base::json_add ( base::json_set ( out, "controls" ) );

		base::json_put ( made, "label", each.label.get ( ) );
		base::json_put ( made, "layer", static_cast < double > ( each.layer ) );
		base::json_put ( made, "property", each.property.get ( ) );
	}

	for ( const angle& each : from.angles ) {
		base::json& made = base::json_add ( base::json_set ( out, "angles" ) );

		base::json_put ( made, "source", static_cast < double > ( each.source ) );
		base::json_put ( made, "offset", each.offset );
	}

	for ( const bus& each : from.buses ) {
		base::json& made = base::json_add ( base::json_set ( out, "buses" ) );

		base::json_put ( made, "id", static_cast < double > ( each.id ) );
		base::json_put ( made, "name", each.name.get ( ) );
		base::json_put ( made, "volume", static_cast < double > ( each.volume ) );
		base::json_put ( made, "pan", static_cast < double > ( each.pan ) );
		base::json_put ( made, "muted", each.muted );
	}

	if ( from.master != 0.0f )
		base::json_put ( out, "master", static_cast < double > ( from.master ) );

	if ( from.grid.tempo > 0.0 ) {
		base::json& grid = base::json_set ( out, "beat_grid" );

		grid.kind = base::json_kind::OBJECT;
		base::json_put ( grid, "tempo", from.grid.tempo );
		base::json_put ( grid, "first", from.grid.first );
		base::json_put ( grid, "bar", static_cast < double > ( from.grid.bar ) );
		base::json_put ( grid, "downbeat", static_cast < double > ( from.grid.downbeat ) );
	}

	base::json& layers = base::json_set ( out, "layers" );

	layers.kind = base::json_kind::ARRAY;

	for ( const layer& each : from.layers )
		layer_write ( each, base::json_add ( layers ) );
}

bool comp::composition_read ( const base::json& from, composition& out ) {
	const base::json* background = base::json_find ( from, "background" );
	const base::json* layers = base::json_find ( from, "layers" );

	if ( !layers || layers->kind != base::json_kind::ARRAY )
		return false;

	out = composition { };
	out.id = static_cast < uint64_t > ( base::json_number ( from, "id", 0.0 ) );
	out.name = base::text ( base::json_text ( from, "name", "" ) );
	out.width = static_cast < int32_t > ( base::json_number ( from, "width", 1920.0 ) );
	out.height = static_cast < int32_t > ( base::json_number ( from, "height", 1080.0 ) );
	out.rate = base::json_number ( from, "rate", 24.0 );
	out.duration = base::json_number ( from, "duration", 10.0 );
	out.time = base::json_number ( from, "time", 0.0 );
	out.shutter = base::json_number ( from, "shutter", 180.0 );
	out.blur_samples = static_cast < int32_t > ( base::json_number ( from, "blur_samples", 8.0 ) );
	out.hide_shy = base::json_flag ( from, "hide_shy", false );
	out.blur_on = base::json_flag ( from, "motion_blur", true );
	out.blend_on = base::json_flag ( from, "frame_blend", true );
	out.work_from = base::json_number ( from, "work_from", 0.0 );
	out.work_to = base::json_number ( from, "work_to", -1.0 );

	const base::json* grid = base::json_find ( from, "beat_grid" );

	if ( grid ) {
		out.grid.tempo = base::json_number ( *grid, "tempo", 0.0 );
		out.grid.first = base::json_number ( *grid, "first", 0.0 );
		out.grid.bar = base::clamp ( static_cast < int32_t > ( base::json_number ( *grid, "bar", 4.0 ) ), 1, 16 );
		out.grid.downbeat = base::clamp ( static_cast < int32_t > ( base::json_number ( *grid, "downbeat", 0.0 ) ), 0, out.grid.bar - 1 );
	}

	for ( int32_t i = 0; background && i < 4 && i < background->items.count ( ); i++ )
		out.background [ i ] = static_cast < float > ( background->items [ i ].number );

	const base::json* markers = base::json_find ( from, "markers" );

	for ( int32_t i = 0; markers && i < markers->items.count ( ); i++ ) {
		marker& made = out.markers.emplace ( );

		made.time = base::json_number ( markers->items [ i ], "time", 0.0 );
		made.words = base::text ( base::json_text ( markers->items [ i ], "text", "" ) );
	}

	const base::json* controls = base::json_find ( from, "controls" );

	for ( int32_t i = 0; controls && i < controls->items.count ( ); i++ ) {
		exposed& made = out.controls.emplace ( );

		made.label = base::text ( base::json_text ( controls->items [ i ], "label", "" ) );
		made.layer = static_cast < uint64_t > ( base::json_number ( controls->items [ i ], "layer", 0.0 ) );
		made.property = base::text ( base::json_text ( controls->items [ i ], "property", "" ) );
	}

	const base::json* angles = base::json_find ( from, "angles" );

	for ( int32_t i = 0; angles && i < angles->items.count ( ); i++ ) {
		angle& made = out.angles.emplace ( );

		made.source = static_cast < uint64_t > ( base::json_number ( angles->items [ i ], "source", 0.0 ) );
		made.offset = base::json_number ( angles->items [ i ], "offset", 0.0 );
	}

	const base::json* buses = base::json_find ( from, "buses" );

	for ( int32_t i = 0; buses && i < buses->items.count ( ); i++ ) {
		bus& made = out.buses.emplace ( );

		made.id = static_cast < uint64_t > ( base::json_number ( buses->items [ i ], "id", 0.0 ) );
		made.name = base::text ( base::json_text ( buses->items [ i ], "name", "" ) );
		made.volume = static_cast < float > ( base::json_number ( buses->items [ i ], "volume", 0.0 ) );
		made.pan = static_cast < float > ( base::json_number ( buses->items [ i ], "pan", 0.0 ) );
		made.muted = base::json_flag ( buses->items [ i ], "muted", false );
	}

	out.master = static_cast < float > ( base::json_number ( from, "master", 0.0 ) );

	for ( const base::json& each : layers->items ) {
		layer made;

		if ( !layer_read ( each, made ) )
			return false;

		out.layers.push ( made );
	}

	return out.id != 0 && out.width > 0 && out.height > 0 && out.rate > 0.0;
}