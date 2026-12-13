#include "comp/nodes/nodes.h"
#include "comp/project/project.h"

const char* const comp::node_kind_names [ 4 ] = { "output", "layer", "footage", "composition" };

const char* const comp::link_kind_names [ 4 ] = { "feeds", "source", "matte", "parent" };

int32_t comp::node_find ( const node_graph& graph, node_kind kind, uint64_t id ) {
	for ( int32_t i = 0; i < graph.items.count ( ); i++ )
		if ( graph.items [ i ].kind == kind && graph.items [ i ].id == id )
			return i;

	return -1;
}

void comp::node_detail ( const layer& each, base::writer& out ) {
	out.add ( layer_kind_names [ static_cast < int32_t > ( each.kind ) ] );

	if ( each.effects.count ( ) == 1 )
		out.add ( ", " ).add ( each.effects [ 0 ].kind.get ( ) );
	else if ( each.effects.count ( ) > 1 )
		out.add ( ", " ).number ( each.effects.count ( ) ).add ( " effects" );

	if ( each.matte )
		out.add ( ", matte" );

	if ( !each.masks.empty ( ) )
		out.add ( ", masked" );
}

void comp::node_build ( const composition& in, node_graph& out ) {
	node_item output;

	out = node_graph { };
	output.kind = node_kind::OUTPUT;
	output.name = in.name;
	output.detail = base::text ( "output" );
	output.id = in.id;
	output.column = 2;
	out.items.push ( output );

	for ( int32_t i = 0; i < in.layers.count ( ); i++ ) {
		const layer& each = in.layers [ i ];
		node_item made;
		base::writer detail;

		node_detail ( each, detail );
		made.kind = node_kind::LAYER;
		made.name = each.name;
		made.detail = base::text ( detail.get ( ) );
		made.id = each.id;
		made.column = 1;
		made.row = i;
		out.items.push ( made );
	}

	out.rows = in.layers.count ( ) > 0 ? in.layers.count ( ) : 1;

	for ( int32_t i = 0; i < in.layers.count ( ); i++ ) {
		const layer& each = in.layers [ i ];
		int32_t self = node_find ( out, node_kind::LAYER, each.id );

		if ( each.source && ( each.kind == layer_kind::FOOTAGE || each.kind == layer_kind::AUDIO || each.kind == layer_kind::NESTED ) ) {
			node_kind kind = each.kind == layer_kind::NESTED ? node_kind::NESTED : node_kind::FOOTAGE;
			int32_t from = node_find ( out, kind, each.source );

			if ( from < 0 ) {
				node_item made;
				const composition* inner = kind == node_kind::NESTED ? project_comp ( each.source ) : nullptr;
				const footage* item = kind == node_kind::FOOTAGE ? project_footage ( each.source ) : nullptr;

				made.kind = kind;
				made.name = base::text ( inner ? inner->name.get ( ) : item ? item->name.get ( ) : "missing" );
				made.detail = base::text ( inner ? "composition" : item ? "footage" : "not in the project" );
				made.id = each.source;
				made.row = i;
				from = out.items.count ( );
				out.items.push ( made );
			}

			out.links.push ( node_link { from, self, link_kind::SOURCE } );
		}

		if ( each.kind != layer_kind::CAMERA && each.kind != layer_kind::LIGHT && each.kind != layer_kind::AUDIO )
			out.links.push ( node_link { self, 0, link_kind::FEEDS } );

		int32_t matte = each.matte ? node_find ( out, node_kind::LAYER, each.matte ) : -1;
		int32_t parent = each.parent ? node_find ( out, node_kind::LAYER, each.parent ) : -1;

		if ( matte >= 0 )
			out.links.push ( node_link { matte, self, link_kind::MATTE } );

		if ( parent >= 0 )
			out.links.push ( node_link { parent, self, link_kind::PARENT } );
	}

	out.items [ 0 ].row = out.rows > 0 ? ( out.rows - 1 ) / 2 : 0;
}