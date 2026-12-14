#include "proof/jit_proof/jit_proof.h"
#include "script/jit/jit_run/jit_run.h"
#include "script/jit/jit_memory/jit_memory.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/json/json.h"

bool proof::jit_same ( script::language which, const char* source, int64_t steps ) {
	script::run_report reports [ 2 ];
	base::writer saved [ 2 ];
	bool ran [ 2 ] = { };
	bool kept = script::jit_now.on;

	for ( int32_t i = 0; i < 2; i++ ) {
		base::json whole;

		script::jit_now.on = i == 1;
		comp::project_reset ( );
		ran [ i ] = script::run_source ( which, source, "case", steps, reports [ i ] );
		comp::project_write ( whole );

		for ( int32_t k = 0; k < whole.keys.count ( ); k++ )
			if ( whole.keys [ k ].is ( "history" ) || whole.keys [ k ].is ( "redo" ) )
				whole.items [ k ] = base::json ( );

		base::json_write ( whole, saved [ i ] );
	}

	script::jit_now.on = kept;

	bool same = ran [ 0 ] == ran [ 1 ] && reports [ 0 ].steps == reports [ 1 ].steps;

	same = same && base::equal ( reports [ 0 ].output.size ( ) ? reports [ 0 ].output.get ( ) : "", reports [ 1 ].output.size ( ) ? reports [ 1 ].output.get ( ) : "" );
	same = same && base::equal ( reports [ 0 ].error.size ( ) ? reports [ 0 ].error.get ( ) : "", reports [ 1 ].error.size ( ) ? reports [ 1 ].error.get ( ) : "" );
	same = same && base::equal ( reports [ 0 ].last.size ( ) ? reports [ 0 ].last.get ( ) : "", reports [ 1 ].last.size ( ) ? reports [ 1 ].last.get ( ) : "" );
	same = same && base::equal ( saved [ 0 ].get ( ), saved [ 1 ].get ( ) );

	if ( !same ) {
		base::writer said;

		said.add ( "jit and interpreter differ on:\n" ).add ( source ).add ( "\ninterpreter: " ).number ( reports [ 0 ].steps ).add ( " steps\n" ).add ( reports [ 0 ].output.size ( ) ? reports [ 0 ].output.get ( ) : "" ).add ( reports [ 0 ].error.size ( ) ? reports [ 0 ].error.get ( ) : "" ).add ( "\njit: " ).number ( reports [ 1 ].steps ).add ( " steps\n" ).add ( reports [ 1 ].output.size ( ) ? reports [ 1 ].output.get ( ) : "" ).add ( reports [ 1 ].error.size ( ) ? reports [ 1 ].error.get ( ) : "" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	return same;
}

bool proof::jit_matches_the_interpreter ( ) {
	int64_t compiled = script::jit_now.compiled;
	bool ok = true;

	ok = jit_same ( script::language::SSC, "fn f(n) {\n\tlet t = 0\n\tlet x = 0.5\n\tfor (let i = 0; i < n; i = i + 1) {\n\t\tt = t + i * 3 - 1\n\t\tx = x + 0.25\n\t\tif (t == 44 || i >= n - 1) { print(i, t, x) }\n\t}\n\treturn [t, x, t < 0, t != 5]\n}\nprint(f(1000))", 0 ) && ok;
	ok = jit_same ( script::language::SSC, "fn f() {\n\tlet a = 9223372036854775800\n\tlet i = 0\n\twhile (i < 100) {\n\t\ta = a + 1\n\t\ti = i + 1\n\t}\n\treturn a\n}\nprint(f())", 0 ) && ok;
	ok = jit_same ( script::language::SSC, "fn f() {\n\tlet i = 0\n\twhile (true) { i = i + 1 }\n}\nf()", 100000 ) && ok;
	ok = jit_same ( script::language::SSC, "fn g(a, b) { return a * b - a }\nfn f() {\n\tlet t = 0\n\tlet none = null\n\tfor (i in 50) { t = t + g(i, 3); if (none == null) { t = t - 1 } }\n\treturn t\n}\nprint(f(), 7 > 3, 2 <= 2.5)", 0 ) && ok;
	ok = jit_same ( script::language::PYTHON, "def f(n):\n    seen = None\n    flags = []\n    for i in range(n):\n        if i % 3 == 0 and i > 2:\n            flags.append(i)\n        seen = i\n    return seen, flags\nprint(f(20))", 0 ) && ok;
	ok = jit_same ( script::language::PYTHON, "def fib(n):\n    if n < 2:\n        return n\n    return fib(n - 1) + fib(n - 2)\ndef total(n):\n    t = 0\n    i = 0\n    while i < n:\n        t = t + i * i\n        i = i + 1\n    return t\nprint(fib(18), total(10000), 3 * 4 == 12)", 0 ) && ok;
	ok = jit_same ( script::language::PYTHON, "def f(a, b, c):\n    return (a < b < c, a > b > c, a < b > c, a and b or c, a or b and c)\nprint(3 > 2 > 1, 1 < 2 > 3, f(1, 2, 3), f(0, 5, 4), 'yes' if 1 < 2 < 3 else 'no')", 0 ) && ok;
	ok = jit_same ( script::language::JAVASCRIPT, "function f(a, b) { return [a && b, a || b, a ?? b, !a && b > 1, a > 1 || b < 1]; }\nconsole.log(f(true, false), f(false, 3), f(null, 2));", 0 ) && ok;
	ok = jit_same ( script::language::SSC, "fn f(a, b) { return [a && b, a || b, a < b && b < 10, a > b || b == 2] }\nprint(f(true, false), f(1, 2), f(3, 2))", 0 ) && ok;
	ok = jit_same ( script::language::PYTHON, "def up(n):\n    i = 0\n    while i < n:\n        yield i * i\n        i = i + 1\nclass P:\n    def __init__(self, x):\n        self.x = x\n    def __lt__(self, o):\n        return self.x < o.x\nprint(sum(up(300)), sorted([P(3), P(1)])[0].x)", 0 ) && ok;
	ok = jit_same ( script::language::PYTHON, "def f():\n    a = 3037000500\n    return a * a\nprint(f())", 0 ) && ok;
	ok = jit_same ( script::language::PYTHON, "def f():\n    x = 0\n    while True:\n        x = x + 1\n        if x > 50:\n            raise ValueError('stop at ' + str(x))\nf()", 0 ) && ok;
	ok = jit_same ( script::language::JAVASCRIPT, "function f(n) {\n  let t = 0;\n  for (let i = 0; i < n; i++) {\n    t += i * 2;\n    if (t > 1e6) t = t - 1e6;\n    if (i === 7) continue;\n  }\n  return t;\n}\nconsole.log(f(5000));", 0 ) && ok;
	ok = jit_same ( script::language::JAVASCRIPT, "function f() {\n  let a = 9007199254740985;\n  for (let i = 0; i < 12; i++) a = a + 1;\n  return a;\n}\nconsole.log(f(), 2 ** 53);", 0 ) && ok;
	ok = jit_same ( script::language::JAVASCRIPT, "function f(list) {\n  let found = -1;\n  let i = 0;\n  while (i < list.length) {\n    if (list[i] === 'x') { found = i; break; }\n    i = i + 1;\n  }\n  let u;\n  return [found, u, i == '3', i !== 3];\n}\nf(['a', 'b', 'c', 'x', 'y']);", 0 ) && ok;
	ok = jit_same ( script::language::JAVASCRIPT, "const comp = app.project.items.addComp('Jit', 320, 180, 1, 2, 10);\nfor (let i = 0; i < 4; i++) {\n  const made = comp.layers.addSolid([i / 4, 0.5, 1 - i / 4], `Solid ${i}`, 40 + i * 10, 40);\n  made.position.setValueAtTime(i * 0.5, [20 + i * 70, 90]);\n}\nconsole.log(comp.numLayers);", 0 ) && ok;

	base::list < uint8_t > probe;

	if ( host::read_file ( "docs/scripting/examples/chart.ssc", probe ) ) {
		const char* names [ 6 ] = { "titles", "grid", "number_layers", "bounce", "color_bars", "chart" };
		const char* endings [ 3 ] = { ".ssc", ".py", ".js" };

		for ( const char* name : names ) {
			for ( int32_t i = 0; i < 3; i++ ) {
				base::writer path;
				base::list < uint8_t > bytes;

				path.add ( "docs/scripting/examples/" ).add ( name ).add ( endings [ i ] );

				if ( !host::read_file ( path.get ( ), bytes ) ) {
					ok = false;
					continue;
				}

				bytes.push ( 0 );
				ok = jit_same ( static_cast < script::language > ( i ), reinterpret_cast < const char* > ( bytes.data ( ) ), 0 ) && ok;
			}
		}
	}

	comp::project_reset ( );

	if ( script::jit_available ( ) && script::jit_now.compiled == compiled ) {
		host::print ( "the jit compiled nothing\n" );
		ok = false;
	}

	return ok;
}