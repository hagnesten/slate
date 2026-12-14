#include "comp/project/project.h"
#include "media/color/spaces/spaces.h"
#include "host/files/files.h"
#include "base/strings/strings.h"

comp::project comp::project_now;

comp::history comp::history_now;

uint64_t comp::project_stamp = 1;

void ( *comp::project_more_write ) ( base::json& out ) = nullptr;

void ( *comp::project_more_read ) ( const base::json& from ) = nullptr;

void comp::project_reset ( ) {
	project_now = project { };
	history_now = history { };
	draw::working_set ( draw::working_default );
	footage_cache_now.clear ( );
	project_stamp++;
}

uint64_t comp::project_id ( ) {
	return project_now.next_id++;
}

comp::composition& comp::project_add ( const char* name, int32_t width, int32_t height, double rate, double duration ) {
	composition& made = project_now.comps.emplace ( );

	made.id = project_id ( );
	made.name = base::text ( name );
	made.width = width;
	made.height = height;
	made.rate = rate;
	made.duration = duration;
	project_now.active = made.id;

	return made;
}

comp::composition* comp::project_comp ( uint64_t id ) {
	for ( composition& each : project_now.comps )
		if ( each.id == id )
			return &each;

	return nullptr;
}

comp::composition* comp::project_find ( const char* key ) {
	int64_t number = 0;

	if ( !key || !key [ 0 ] )
		return project_comp ( project_now.active );

	if ( base::starts ( key, "id:" ) && base::parse_whole ( key + 3, number ) )
		return project_comp ( static_cast < uint64_t > ( number ) );

	for ( composition& each : project_now.comps )
		if ( each.name.is ( key ) )
			return &each;

	return nullptr;
}

bool comp::project_remove ( uint64_t id ) {
	for ( int32_t i = 0; i < project_now.comps.count ( ); i++ ) {
		if ( project_now.comps [ i ].id != id )
			continue;

		project_now.comps.remove_at ( i );

		if ( project_now.active == id )
			project_now.active = project_now.comps.empty ( ) ? 0 : project_now.comps [ 0 ].id;

		return true;
	}

	return false;
}

comp::footage* comp::project_footage ( uint64_t id ) {
	for ( footage& each : project_now.media )
		if ( each.id == id )
			return &each;

	return nullptr;
}

const media::lut* comp::project_look ( uint64_t id ) {
	const footage* found = project_footage ( id );

	return found && media::lut_ready ( found->look ) ? &found->look : nullptr;
}

comp::footage* comp::project_find_footage ( const char* key ) {
	int64_t number = 0;

	if ( key && base::starts ( key, "id:" ) && base::parse_whole ( key + 3, number ) )
		return project_footage ( static_cast < uint64_t > ( number ) );

	for ( footage& each : project_now.media )
		if ( each.name.is ( key ) || each.path.is ( key ) )
			return &each;

	return nullptr;
}

void comp::project_write ( base::json& out ) {
	base::json_put ( out, "slate", 1.0 );
	base::json_put ( out, "next_id", static_cast < double > ( project_now.next_id ) );
	base::json_put ( out, "active", static_cast < double > ( project_now.active ) );
	base::json_put ( out, "selected", static_cast < double > ( project_now.selected ) );

	if ( project_now.working != draw::working_default )
		base::json_put ( out, "working", media::spaces [ project_now.working ].name );

	for ( const footage& each : project_now.media )
		footage_write ( each, base::json_add ( base::json_set ( out, "media" ) ) );

	for ( const effect_preset& each : project_now.presets )
		preset_write ( each, base::json_add ( base::json_set ( out, "presets" ) ) );

	base::json& comps = base::json_set ( out, "compositions" );

	comps.kind = base::json_kind::ARRAY;

	for ( const composition& each : project_now.comps )
		composition_write ( each, base::json_add ( comps ) );
}

bool comp::project_read ( const base::json& from ) {
	const base::json* comps = base::json_find ( from, "compositions" );
	project made;

	if ( !comps || comps->kind != base::json_kind::ARRAY || base::json_number ( from, "slate", 0.0 ) != 1.0 )
		return false;

	made.next_id = static_cast < uint64_t > ( base::json_number ( from, "next_id", 1.0 ) );
	made.active = static_cast < uint64_t > ( base::json_number ( from, "active", 0.0 ) );
	made.selected = static_cast < uint64_t > ( base::json_number ( from, "selected", 0.0 ) );

	int32_t working = media::space_find ( base::json_text ( from, "working", media::spaces [ draw::working_default ].name ) );

	made.working = working >= 0 && media::spaces [ working ].working ? working : draw::working_default;

	if ( made.working != draw::working_now.space )
		footage_cache_now.clear ( );

	draw::working_set ( made.working );

	for ( const base::json& each : comps->items ) {
		composition read;

		if ( !composition_read ( each, read ) )
			return false;

		made.comps.push ( read );
	}

	const base::json* media = base::json_find ( from, "media" );

	for ( int32_t i = 0; media && i < media->items.count ( ); i++ ) {
		uint64_t id = static_cast < uint64_t > ( base::json_number ( media->items [ i ], "id", 0.0 ) );
		footage* held = project_footage ( id );

		if ( held && held->path.is ( base::json_text ( media->items [ i ], "path", "" ) ) && held->space == footage_space_of ( media->items [ i ] ) && held->working == made.working ) {
			made.media.push ( *held );

			continue;
		}

		footage_read ( media->items [ i ], made.media.emplace ( ) );
	}

	const base::json* presets = base::json_find ( from, "presets" );

	for ( int32_t i = 0; presets && presets->kind == base::json_kind::ARRAY && i < presets->items.count ( ); i++ ) {
		effect_preset read;

		if ( preset_read ( presets->items [ i ], read ) )
			made.presets.push ( read );
	}

	made.path = project_now.path;
	made.changes = project_now.changes;
	project_now = made;
	project_stamp++;

	return true;
}

void comp::history_write ( const base::list < base::text >& states, const base::list < base::text >& labels, base::json& out ) {
	out.kind = base::json_kind::ARRAY;

	for ( int32_t i = 0; i < states.count ( ) && i < labels.count ( ); i++ ) {
		base::json step;
		base::json state;

		if ( !base::json_parse ( states [ i ].get ( ), states [ i ].size, state ) )
			continue;

		step.kind = base::json_kind::OBJECT;
		base::json_put ( step, "label", labels [ i ].get ( ) );
		base::json_set ( step, "state" ) = state;
		base::json_add ( out ) = step;
	}
}

void comp::history_read ( const base::json* from, base::list < base::text >& states, base::list < base::text >& labels ) {
	states.clear ( );
	labels.clear ( );

	for ( int32_t i = 0; from && i < from->items.count ( ); i++ ) {
		const base::json* state = base::json_find ( from->items [ i ], "state" );
		base::writer text;

		if ( !state || state->kind != base::json_kind::OBJECT )
			continue;

		base::json_write ( *state, text );
		states.push ( base::text ( text.get ( ), text.size ( ) ) );
		labels.push ( base::text ( base::json_text ( from->items [ i ], "label", "" ) ) );
	}
}

bool comp::project_save ( const char* path ) {
	base::json whole;
	base::writer text;

	project_write ( whole );

	if ( project_more_write )
		project_more_write ( whole );

	history_write ( history_now.past, history_now.labels, base::json_set ( whole, "history" ) );
	history_write ( history_now.future, history_now.future_labels, base::json_set ( whole, "redo" ) );
	base::json_write ( whole, text );

	if ( !host::write_file ( path, text.get ( ), text.size ( ) ) )
		return false;

	project_now.path = base::text ( path );
	project_now.changes = 0;

	return true;
}

bool comp::project_load ( const char* path ) {
	base::list < uint8_t > file;
	base::json whole;

	if ( !host::read_file ( path, file ) || !base::json_parse ( reinterpret_cast < const char* > ( file.data ( ) ), file.count ( ), whole ) )
		return false;

	if ( !project_read ( whole ) )
		return false;

	if ( project_more_read )
		project_more_read ( whole );

	history_now = history { };
	history_read ( base::json_find ( whole, "history" ), history_now.past, history_now.labels );
	history_read ( base::json_find ( whole, "redo" ), history_now.future, history_now.future_labels );
	project_now.path = base::text ( path );
	project_now.changes = 0;

	return true;
}

void comp::history_mark ( const char* label ) {
	base::json whole;
	base::writer text;

	project_write ( whole );
	base::json_write ( whole, text );
	history_now.past.push ( base::text ( text.get ( ), text.size ( ) ) );
	history_now.labels.push ( base::text ( label ) );
	history_now.future.clear ( );
	history_now.future_labels.clear ( );
	project_now.changes++;
	project_stamp++;
}

bool comp::history_undo ( ) {
	base::json now;
	base::json before;
	base::writer text;

	if ( history_now.past.empty ( ) )
		return false;

	project_write ( now );
	base::json_write ( now, text );

	const base::text& saved = history_now.past.back ( );

	if ( !base::json_parse ( saved.get ( ), saved.size, before ) || !project_read ( before ) )
		return false;

	history_now.future.push ( base::text ( text.get ( ), text.size ( ) ) );
	history_now.future_labels.push ( history_now.labels.back ( ) );
	history_now.past.pop ( );
	history_now.labels.pop ( );
	project_now.changes++;

	return true;
}

bool comp::history_redo ( ) {
	base::json now;
	base::json after;
	base::writer text;

	if ( history_now.future.empty ( ) )
		return false;

	project_write ( now );
	base::json_write ( now, text );

	const base::text& saved = history_now.future.back ( );

	if ( !base::json_parse ( saved.get ( ), saved.size, after ) || !project_read ( after ) )
		return false;

	history_now.past.push ( base::text ( text.get ( ), text.size ( ) ) );
	history_now.labels.push ( history_now.future_labels.back ( ) );
	history_now.future.pop ( );
	history_now.future_labels.pop ( );
	project_now.changes++;

	return true;
}