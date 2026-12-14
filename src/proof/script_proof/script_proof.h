#pragma once

namespace proof {
	bool ssc_gives ( const char* source, const char* expected );

	bool ssc_fails_with ( const char* source, const char* part );

	bool slate_script_runs_programs ( );

	bool slate_script_reports_errors ( );

	bool slate_script_edits_the_project ( );
}