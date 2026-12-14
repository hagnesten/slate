#include "proof/docs_proof/docs_proof.h"
#include "actions/api_docs/api_docs.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool proof::api_docs_match_the_program ( ) {
	base::writer actions_text;
	base::writer keys_text;
	base::writer said;
	base::list < uint8_t > probe;
	bool described = true;
	bool unique = true;

	actions::registry_fill ( );

	for ( int32_t i = 0; i < actions::registry_now.count ( ); i++ ) {
		const actions::action& each = actions::registry_now [ i ];

		if ( !each.about || !each.about [ 0 ] || !each.title || !each.menu ) {
			said.add ( "action " ).add ( each.name ).add ( " has no title, menu or description\n" );
			described = false;
		}

		for ( int32_t a = 0; a < each.arg_count; a++ ) {
			if ( !each.args [ a ].about || !each.args [ a ].about [ 0 ] ) {
				said.add ( "argument " ).add ( each.args [ a ].name ).add ( " of " ).add ( each.name ).add ( " has no description\n" );
				described = false;
			}
		}

		for ( int32_t k = 0; k < i; k++ ) {
			if ( base::equal ( actions::registry_now [ k ].name, each.name ) ) {
				said.add ( "action " ).add ( each.name ).add ( " is registered twice\n" );
				unique = false;
			}

			if ( each.keys && actions::registry_now [ k ].keys && base::equal ( actions::registry_now [ k ].keys, each.keys ) ) {
				said.add ( "shortcut " ).add ( each.keys ).add ( " belongs to both " ).add ( each.name ).add ( " and " ).add ( actions::registry_now [ k ].name ).add ( "\n" );
				unique = false;
			}
		}
	}

	actions::api_docs_actions ( actions_text );
	actions::api_docs_shortcuts ( keys_text );

	bool here = host::read_file ( "docs/api/actions.md", probe );
	bool current = !here || ( actions::api_docs_same ( "docs/api/actions.md", actions_text.get ( ) ) && actions::api_docs_same ( "docs/shortcuts.md", keys_text.get ( ) ) );

	if ( !current )
		said.add ( "docs/api/actions.md or docs/shortcuts.md is out of date; run Slate --docs docs\n" );

	host::print ( said.get ( ) );

	return described && unique && current && actions_text.size ( ) > 1000;
}