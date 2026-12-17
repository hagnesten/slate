#include "script/py_library/py_library.h"
#include "script/py_modules/py_async/py_async.h"
#include "script/py_modules/py_asyncio/py_asyncio.h"
#include "script/py_modules/py_base/py_base.h"
#include "script/py_modules/py_itertools/py_itertools.h"
#include "script/py_modules/py_functools/py_functools.h"
#include "script/py_modules/py_collections/py_collections.h"
#include "script/py_modules/py_operator/py_operator.h"
#include "script/py_modules/py_algorithms/py_algorithms.h"
#include "script/py_modules/py_random/py_random.h"
#include "script/py_modules/py_hashing/py_hashing.h"
#include "script/py_modules/py_binary/py_binary.h"
#include "script/py_modules/py_platform/py_platform.h"
#include "script/py_modules/py_dates/py_dates.h"
#include "script/py_modules/py_re/py_re.h"
#include "script/py_modules/py_enum/py_enum.h"
#include "script/py_modules/py_abc/py_abc.h"
#include "script/py_modules/py_typing/py_typing.h"
#include "script/py_modules/py_dataclasses/py_dataclasses.h"
#include "script/py_modules/py_textio/py_textio.h"
#include "script/py_modules/py_toolkit/py_toolkit.h"
#include "script/py_modules/py_entities/py_entities.h"
#include "script/py_modules/py_web/py_web.h"
#include "script/py_modules/py_formats/py_formats.h"
#include "script/py_modules/py_paths/py_paths.h"
#include "script/py_modules/py_services/py_services.h"
#include "script/py_modules/py_logging/py_logging.h"
#include "script/py_modules/py_unicode/py_unicode.h"
#include "base/strings/strings.h"

bool script::py_module_find ( const char* name, py_module_source& out ) {
	const py_module_source known [ 60 ] = {
		{ "datetime", "time", py_datetime_source },
		{ "posixpath", "", py_posixpath_source },
		{ "ntpath", "posixpath", py_ntpath_source },
		{ "os", "posixpath,ntpath", py_os_source },
		{ "os.path", "os", "" },
		{ "sys", "", py_sys_source },
		{ "time", "", py_time_source },
		{ "binascii", "", py_binascii_source },
		{ "base64", "binascii", py_base64_source },
		{ "struct", "", py_struct_source },
		{ "hashlib", "", py_hashlib_source },
		{ "hmac", "hashlib", py_hmac_source },
		{ "random", "", py_random_source },
		{ "asyncio", "", py_asyncio_source },
		{ "itertools", "", py_itertools_source },
		{ "functools", "", py_functools_source },
		{ "collections", "collections.abc", py_collections_source },
		{ "abc", "", py_abc_source },
		{ "collections.abc", "abc", py_collections_abc_source },
		{ "typing", "collections,abc", py_typing_source },
		{ "dataclasses", "copy,typing", py_dataclasses_source },
		{ "contextlib", "sys,os", py_contextlib_source },
		{ "io", "", py_io_source },
		{ "json", "re", py_json_source },
		{ "operator", "", py_operator_source },
		{ "string", "", py_string_source },
		{ "bisect", "", py_bisect_source },
		{ "heapq", "", py_heapq_source },
		{ "copy", "", py_copy_source },
		{ "textwrap", "", py_textwrap_source },
		{ "statistics", "", py_statistics_source },
		{ "re", "", py_re_source_text },
		{ "enum", "", py_enum_source },
		{ "types", "", py_types_source },
		{ "numbers", "abc", py_numbers_source },
		{ "keyword", "", py_keyword_source },
		{ "fnmatch", "re,os", py_fnmatch_source },
		{ "shlex", "re", py_shlex_source },
		{ "fractions", "numbers", py_fractions_source },
		{ "uuid", "hashlib,os,time", py_uuid_source },
		{ "html.entities", "", py_html_entities_source },
		{ "html", "re,html.entities", py_html_source },
		{ "urllib.parse", "re,collections", py_urllib_parse_source },
		{ "urllib", "urllib.parse", py_urllib_source },
		{ "secrets", "os,random,hmac,base64", py_secrets_source },
		{ "pprint", "re,io,sys,collections,types", py_pprint_source },
		{ "calendar", "datetime,enum", py_calendar_source },
		{ "csv", "io,re", py_csv_source },
		{ "glob", "os,re,fnmatch", py_glob_source },
		{ "shutil", "os,fnmatch", py_shutil_source },
		{ "pathlib", "os,re,glob,urllib.parse,shutil", py_pathlib_source },
		{ "tempfile", "os,random,shutil,io", py_tempfile_source },
		{ "queue", "heapq,collections", py_queue_source },
		{ "linecache", "", py_linecache_source },
		{ "warnings", "sys,re,linecache", py_warnings_source },
		{ "weakref", "", py_weakref_source },
		{ "traceback", "sys,linecache", py_traceback_source },
		{ "difflib", "heapq,collections", py_difflib_source },
		{ "logging", "sys,os,io,re,time,traceback,string,warnings", py_logging_source },
		{ "unicodedata", "", py_unicodedata_source }
	};

	for ( const py_module_source& each : known ) {
		if ( base::equal ( each.name, name ) ) {
			out = each;

			return true;
		}
	}

	return false;
}

void script::py_library_add ( const char* name, base::list < base::text >& done, base::writer& out ) {
	py_module_source found;

	for ( const base::text& each : done )
		if ( each.is ( name ) )
			return;

	if ( !py_module_find ( name, found ) )
		return;

	done.push ( base::text ( name ) );

	base::writer one;

	for ( int32_t i = 0; ; i++ ) {
		char letter = found.needs [ i ];

		if ( letter == ',' || letter == 0 ) {
			if ( one.size ( ) )
				py_library_add ( one.get ( ), done, out );

			one.clear ( );

			if ( letter == 0 )
				break;
		} else {
			one.letter ( letter );
		}
	}

	out.add ( found.source );
}

bool script::py_library_build ( const tree& parsed, base::writer& out ) {
	const char* hints [ 8 ] = { "__awaitable__", "__asyncgen__", "__aiter_of__", "__async_collect__", "__anext_step__", "__async_yield__", "aiter", "anext" };
	base::list < base::text > done;
	bool waits = false;

	out.add ( py_base_source );

	for ( const node& each : parsed.nodes ) {
		if ( each.kind == node_kind::NAME )
			for ( const char* hint : hints )
				waits = waits || each.text.is ( hint );

		if ( each.kind == node_kind::IMPORT && each.text.is ( "asyncio" ) )
			waits = true;
	}

	if ( waits )
		out.add ( py_async_source );

	for ( const node& each : parsed.nodes ) {
		if ( each.kind != node_kind::IMPORT || each.text.empty ( ) )
			continue;

		const char* module = each.text.get ( );
		base::writer top;

		for ( int32_t i = 0; module [ i ] && module [ i ] != '.'; i++ )
			top.letter ( module [ i ] );

		py_library_add ( module, done, out );

		if ( top.size ( ) > 0 && module [ top.size ( ) ] == '.' )
			py_library_add ( top.get ( ), done, out );
	}

	return out.size ( ) > 0;
}