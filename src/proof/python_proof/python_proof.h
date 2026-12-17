#pragma once

namespace proof {
	bool py_gives ( const char* source, const char* expected );

	bool py_fails_with ( const char* source, const char* part );

	bool python_runs_programs ( );

	bool python_runs_classes ( );

	bool python_runs_generators ( );

	bool python_runs_loop_else_and_unpacking ( );

	bool python_runs_async ( );

	bool python_handles_text ( );

	bool python_runs_builtins ( );

	bool python_runs_standard_modules ( );

	bool python_runs_math ( );

	bool python_runs_random ( );

	bool python_handles_bytes ( );

	bool python_runs_hashlib ( );

	bool python_packs_and_encodes ( );

	bool python_reaches_the_system ( );

	bool python_runs_datetime ( );

	bool python_runs_re ( );

	bool python_knows_unicode ( );

	bool python_subclasses_builtins ( );

	bool python_runs_metaclasses ( );

	bool python_runs_enum ( );

	bool python_runs_typing_and_dataclasses ( );

	bool python_runs_contextlib_io_json ( );

	bool python_runs_small_modules ( );

	bool python_runs_web_and_formats ( );

	bool python_runs_paths_and_files ( );

	bool python_runs_logging_and_diffs ( );

	bool python_runs_core_fixes ( );

	bool python_runs_unicodedata ( );

	bool python_frees_memory_while_running ( );

	bool python_reports_errors ( );

	bool python_spreads_arguments ( );

	bool python_runs_with_blocks ( );

	bool finally_runs_on_every_exit ( );

	bool python_runs_sets ( );

	bool python_grows_big_integers ( );

	bool floats_read_and_print_exactly ( );

	bool python_raises_its_own_exceptions ( );

	bool languages_build_the_same_project ( );
}