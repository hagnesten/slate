#include "anim/expressions/faults/faults.h"

anim::fault_state anim::faults_now;

void anim::fault_note ( uint64_t layer, const char* property, const char* message, double time ) {
	for ( expression_fault& each : faults_now.faults ) {
		if ( each.layer == layer && each.property.is ( property ) ) {
			each.time = time;

			if ( !each.message.is ( message ) ) {
				each.message = base::text ( message );
				faults_now.changed++;
			}

			return;
		}
	}

	expression_fault& made = faults_now.faults.emplace ( );

	made.layer = layer;
	made.property = base::text ( property );
	made.message = base::text ( message );
	made.time = time;
	faults_now.changed++;
}

void anim::fault_clear ( uint64_t layer, const char* property ) {
	for ( int32_t i = 0; i < faults_now.faults.count ( ); i++ ) {
		if ( faults_now.faults [ i ].layer == layer && faults_now.faults [ i ].property.is ( property ) ) {
			faults_now.faults.remove_at ( i );
			faults_now.changed++;

			return;
		}
	}
}

const anim::expression_fault* anim::fault_find ( uint64_t layer, const char* property ) {
	for ( const expression_fault& each : faults_now.faults )
		if ( each.layer == layer && each.property.is ( property ) )
			return &each;

	return nullptr;
}

void anim::fault_reset ( ) {
	if ( faults_now.faults.count ( ) > 0 )
		faults_now.changed++;

	faults_now.faults.clear ( );
}