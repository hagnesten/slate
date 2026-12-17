#pragma once

namespace proof {
	bool js_gives ( const char* source, const char* expected );

	bool js_fails_with ( const char* source, const char* part );

	bool javascript_runs_programs ( );

	bool javascript_reports_errors ( );

	bool javascript_drives_the_ae_model ( );

	bool javascript_drives_the_whole_ae_model ( );

	bool javascript_runs_regular_expressions ( );

	bool javascript_runs_maps_sets_and_patterns ( );

	bool javascript_keeps_dates ( );

	bool javascript_runs_generators ( );

	bool javascript_runs_async ( );

	bool javascript_runs_symbols_and_private_members ( );

	bool javascript_runs_the_standard_library ( );

	bool javascript_counts_utf16_units ( );

	bool javascript_formats_with_intl ( );

	bool javascript_runs_proxies ( );
}