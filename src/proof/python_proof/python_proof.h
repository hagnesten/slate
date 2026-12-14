#pragma once

namespace proof {
	bool py_gives ( const char* source, const char* expected );

	bool py_fails_with ( const char* source, const char* part );

	bool python_runs_programs ( );

	bool python_runs_classes ( );

	bool python_runs_generators ( );

	bool python_reports_errors ( );

	bool languages_build_the_same_project ( );
}