#include "actions/psd_actions/psd_actions.h"
#include "actions/registry/registry.h"
#include "actions/layer_actions/layer_actions.h"
#include "comp/project/project.h"
#include "media/images/psd_layers/psd_layers.h"
#include "draw/blend/blend.h"
#include "draw/working/working.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool actions::psd_import ( const base::json& args, base::json& result, base::writer& error ) {
	const char* path = base::json_text ( args, "path", "" );
	base::list < uint8_t > file;
	media::psd_document document;
	base::text file_name;
	base::writer comp_name;
	int32_t added = 0;

	if ( !host::read_file ( path, file ) || !media::psd_layers_read ( file.data ( ), file.count ( ), document, true ) ) {
		error.add ( "could not read the Photoshop layers of " ).add ( path );

		return false;
	}

	if ( document.layers.empty ( ) || ( document.mode != 1 && document.mode != 3 ) ) {
		error.add ( "'" ).add ( path ).add ( "' has no RGB or gray layers; import it as one picture with footage_import" );

		return false;
	}

	comp::footage_name ( path, file_name );
	comp_name.add ( base::json_text ( args, "name", file_name.get ( ) ) );

	double rate = base::clamp ( base::json_number ( args, "rate", 24.0 ), 1.0, 240.0 );
	double duration = base::clamp ( base::json_number ( args, "duration", 10.0 ), 0.1, 36000.0 );
	comp::composition& made = comp::project_add ( comp_name.get ( ), document.width, document.height, rate, duration );
	uint64_t made_id = made.id;

	for ( int32_t i = 0; i < document.layers.count ( ); i++ ) {
		media::psd_layer& each = document.layers [ i ];

		if ( each.divider || each.pixels.width < 1 || each.pixels.height < 1 )
			continue;

		comp::footage source;
		base::writer source_path;
		base::writer source_name;

		source_path.add ( path ).letter ( '|' ).number ( i );
		source_name.add ( file_name.get ( ) ).add ( " / " ).add ( each.name.get ( ) );
		source.id = comp::project_id ( );
		source.path = base::text ( source_path.get ( ) );
		source.name = base::text ( source_name.get ( ) );
		source.working = draw::working_now.space;
		comp::footage_fill ( each.pixels, source.pixels, source.space );
		source.missing = false;
		comp::project_now.media.push ( source );

		comp::composition* into = comp::project_comp ( made_id );
		comp::layer layer = comp::layer_make ( comp::layer_kind::FOOTAGE, each.name.empty ( ) ? "Layer" : each.name.get ( ), static_cast < float > ( each.pixels.width ), static_cast < float > ( each.pixels.height ), duration );
		float place [ 4 ] = { static_cast < float > ( each.left ) + static_cast < float > ( each.pixels.width ) * 0.5f, static_cast < float > ( each.top ) + static_cast < float > ( each.pixels.height ) * 0.5f, 0.0f, 0.0f };
		float opacity [ 4 ] = { static_cast < float > ( each.opacity ) * 100.0f / 255.0f, 0.0f, 0.0f, 0.0f };

		layer.source = source.id;
		layer.shown = !each.hidden;
		layer.blend = base::most ( draw::blend_from ( media::psd_blend_name ( each.blend ) ), 0 );

		comp::layer& put = layer_put_top ( *into, layer );

		comp::property_set ( *comp::layer_property ( put, "position" ), place );
		comp::property_set ( *comp::layer_property ( put, "opacity" ), opacity );
		added++;
	}

	comp::project_now.active = made_id;
	base::json_put ( result, "comp", comp_name.get ( ) );
	base::json_put ( result, "width", static_cast < double > ( document.width ) );
	base::json_put ( result, "height", static_cast < double > ( document.height ) );
	base::json_put ( result, "layers", static_cast < double > ( added ) );

	return true;
}

void actions::psd_actions_add ( ) {
	action& import = registry_add ( "psd_import", "Import Photoshop layers", "File", "Imports a Photoshop file as a composition with one layer per Photoshop layer, keeping their places, opacity, blend modes and visibility.", psd_import, true );

	with_text ( import, "path", true, "The .psd file" );
	with_text ( import, "name", false, "Composition name; the file name when left out" );
	with_number ( import, "rate", false, "Frame rate; 24 when left out" );
	with_number ( import, "duration", false, "Length in seconds; 10 when left out" );
}