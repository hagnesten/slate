#include "proof/script_proof/script_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "script/runner/runner.h"
#include "comp/project/project.h"
#include "comp/composition/composition.h"
#include "actions/script/script.h"
#include "actions/registry/registry.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool proof::ssc_gives ( const char* source, const char* expected ) {
	script::run_report report;
	bool ran = script::run_source ( script::language::SSC, source, "case.ssc", 0, report );
	bool same = ran && base::equal ( report.output.size ( ) ? report.output.get ( ) : "", expected );

	if ( !same ) {
		base::writer said;

		said.add ( "ssc case failed:\n" ).add ( source ).add ( "\nexpected:\n" ).add ( expected ).add ( "got:\n" ).add ( report.output.size ( ) ? report.output.get ( ) : "" ).add ( report.error.size ( ) ? report.error.get ( ) : "" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	return same;
}

bool proof::ssc_fails_with ( const char* source, const char* part ) {
	script::run_report report;
	bool ran = script::run_source ( script::language::SSC, source, "case.ssc", 100000, report );
	bool found = !ran && base::find ( report.error.size ( ) ? report.error.get ( ) : "", part ) >= 0;

	if ( !found ) {
		base::writer said;

		said.add ( "ssc error case failed:\n" ).add ( source ).add ( "\nexpected an error with: " ).add ( part ).add ( "\ngot: " ).add ( report.error.size ( ) ? report.error.get ( ) : "(no error)" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	return found;
}

bool proof::slate_script_runs_programs ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = ssc_gives ( "print(1 + 2 * 3, (1 + 2) * 3, 2 ** 3 ** 2, -2 ** 2, 2 ** -1, - - 3)", "7 9 512 -4 0.5 3\n" ) && ok;
	ok = ssc_gives ( "print(7 / 2, -7 / 2, 7 % 3, -7 % 3, 7.5 / 2, 1 / 4.0)", "3 -3 1 -1 3.75 0.25\n" ) && ok;
	ok = ssc_gives ( "print(0.1 + 0.2, 1e21, 1.5e-7, 2.0, 100.0 / 3)", "0.30000000000000004 1e+21 1.5e-07 2.0 33.333333333333336\n" ) && ok;
	ok = ssc_gives ( "print(5 & 3, 5 | 3, 5 ^ 3, ~5, 1 << 10, -16 >> 2, 0xff)", "1 7 6 -6 1024 -4 255\n" ) && ok;
	ok = ssc_gives ( "print(1 < 2, 2 <= 1, \"a\" < \"b\", 1 == 1.0, [1, 2] == [1, 2], {a: 1} == {a: 1}, null == null)", "true false true true true true true\n" ) && ok;
	ok = ssc_gives ( "print(true && 0, 0 || \"x\", !1, null || false, 3 > 2 ? \"yes\" : \"no\")", "0 x false false yes\n" ) && ok;
	ok = ssc_gives ( "let s = \"ab\" + 1 + true + null\nprint(s, \"ha\" * 3, [0] * 3, [1] + [2])", "ab1truenull hahaha [0, 0, 0] [1, 2]\n" ) && ok;
	ok = ssc_gives ( "let t = \"Hello, World\"\nprint(t.upper(), t.lower(), t.find(\"World\"), t.slice(7), t.slice(-5, -1), t[0], t.count)", "HELLO, WORLD hello, world 7 World Worl H 12\n" ) && ok;
	ok = ssc_gives ( "print(\"a,b,,c\".split(\",\"), [\"x\", \"y\"].join(\"+\"), \"  pad \".trim(), \"a-b-a\".replace(\"a\", \"zz\"))", "[\"a\", \"b\", \"\", \"c\"] x+y pad zz-b-zz\n" ) && ok;
	ok = ssc_gives ( "let l = [3, 1, 2]\nl.push(0)\nprint(l)\nprint(l.sort(), l.reverse(), l.pop(), l, len(l), l.contains(2))", "[3, 1, 2, 0]\n[0, 1, 2, 3] [0, 2, 1, 3] 0 [3, 1, 2] 3 true\n" ) && ok;
	ok = ssc_gives ( "let l = [1, 2, 3]\ninsert(l, 1, 9)\nremove(l, -1)\nl[0] = 7\nprint(l, l[-1], min(l), max(4, 8, 2), min([5, 3]))", "[7, 9, 2] 2 2 8 3\n" ) && ok;
	ok = ssc_gives ( "let m = {b: 2, a: 1, \"c d\": [1]}\nm.e = 5\nm[\"b\"] += 10\nprint(m, keys(m), values(m).count, has(m, \"a\"), m.zzz, remove(m, \"a\"), len(m))", "{\"b\": 12, \"c d\": [1], \"e\": 5} [\"b\", \"a\", \"c d\", \"e\"] 4 true null 1 3\n" ) && ok;
	ok = ssc_gives ( "let m = {1: \"one\", [2 + 1]: \"three\"}\nprint(m[1], m[3])", "one three\n" ) && ok;
	ok = ssc_gives ( "fn add(a, b) { return a + b }\nprint(add(2, 3), add(b: 10, a: 1), add(1, b: 5))", "5 11 6\n" ) && ok;
	ok = ssc_gives ( "fn later() { return early() * 2 }\nfn early() { return 21 }\nprint(later())", "42\n" ) && ok;
	ok = ssc_gives ( "fn make() { let n = 0\nreturn { up: fn() { n += 1\nreturn n }, read: fn() { return n } } }\nlet c = make()\nc.up()\nc.up()\nprint(c.read(), make().read())", "2 0\n" ) && ok;
	ok = ssc_gives ( "let fs = []\nfor (let i = 0; i < 3; i += 1) { let j = i\nfs.push(fn() { return j }) }\nprint(fs[0](), fs[2]())", "0 2\n" ) && ok;
	ok = ssc_gives ( "fn outer() { let a = 1\nfn mid() { fn inner() { a += 1\nreturn a }\nreturn inner }\nlet f = mid()\nf()\nreturn [f(), a] }\nprint(outer())", "[3, 3]\n" ) && ok;
	ok = ssc_gives ( "let n = 0\nlet i = 0\nwhile (i < 100) { i += 1\nif (i % 2 == 0) { continue }\nif (i > 50) { break }\nn += i }\nprint(n, i)", "625 51\n" ) && ok;
	ok = ssc_gives ( "let out = []\nfor (k in {x: 1, y: 2}) { out.push(k) }\nfor (ch in \"hi\") { out.push(ch) }\nfor (n in 3) { out.push(n) }\nprint(out)", "[\"x\", \"y\", \"h\", \"i\", 0, 1, 2]\n" ) && ok;
	ok = ssc_gives ( "fn name(n) { switch (n) { case 1: return \"one\"\ncase 2:\ncase 3: return \"few\"\ndefault: return \"many\" } }\nprint(name(1), name(3), name(9))", "one few many\n" ) && ok;
	ok = ssc_gives ( "let hits = 0\nfor (i in 10) { switch (i % 3) { case 0: hits += 1\nbreak\ncase 1: continue } hits += 100 }\nprint(hits)", "704\n" ) && ok;
	ok = ssc_gives ( "print(int(\"42\"), int(3.9), int(-3.9), float(\"2.5\"), text(12) + \"!\", type([]), type({}), type(1.0), type(fn() {}), bool(\"\"))", "42 3 -3 2.5 12! list map float function false\n" ) && ok;
	ok = ssc_gives ( "print(floor(2.7), ceil(2.1), round(2.5), round(-2.5), round(3.14159, 2), abs(-4), sqrt(16), pow(2, 8))", "2 3 3 -3 3.14 4 4.0 256\n" ) && ok;
	ok = ssc_gives ( "print(range(3), range(2, 5), range(10, 0, -3), format(\"{}-{}\", \"a\", 7))", "[0, 1, 2] [2, 3, 4] [10, 7, 4, 1] a-7\n" ) && ok;
	ok = ssc_gives ( "let j = json({a: [1, 2.5, true, null], b: \"x\"})\nlet back = parse_json(j)\nprint(j, back.a[1], back == parse_json(j))", "{\"a\":[1,2.5,true,null],\"b\":\"x\"} 2.5 true\n" ) && ok;
	ok = ssc_gives ( "/* block\ncomment */ let a = 1; let b = 2; // line comment\nprint(a + b)", "3\n" ) && ok;
	ok = ssc_gives ( "print(\"tab\\tnew\\nline \\\"quote\\\" 'single'\", 'it\\'s')", "tab\tnew\nline \"quote\" 'single' it's\n" ) && ok;
	ok = ssc_gives ( "fn f(n) { if (n == 0) { return 0 }\nreturn 1 + f(n - 1) }\nprint(f(300))", "300\n" ) && ok;
	ok = ssc_gives ( "print(9223372036854775807, -9223372036854775807 - 1, 1_000_000)", "9223372036854775807 -9223372036854775808 1000000\n" ) && ok;
	ok = ssc_gives ( "try { let x = [][1] } catch (e) { print(e.message, e.type) } finally { print(\"done\") }", "index 1 is outside the list of 0 IndexError\ndone\n" ) && ok;
	ok = ssc_gives ( "fn f() { throw \"boom\" }\ntry { f() } catch (e) { print(\"caught\", e) }\nlet hits = []\nfor (i in 3) { try { if (i == 1) { throw i } hits.push(i) } catch { hits.push(\"x\") } }\nprint(hits)", "caught boom\n[0, \"x\", 2]\n" ) && ok;
	ok = ssc_gives ( "let n = 0\nwhile (true) { try { n += 1\nif (n == 3) { break } } finally { } }\nprint(n)\nfn g() { try { return 5 } catch (e) { return 0 } }\nprint(g(), g())", "3\n5 5\n" ) && ok;

	return ok;
}

bool proof::slate_script_reports_errors ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = ssc_fails_with ( "print(1)\nlet x = (1 + \nprint(2)", "case.ssc:3:9: expected ')'" ) && ok;
	ok = ssc_fails_with ( "let s = \"open", "case.ssc:1:9: text is never closed" ) && ok;
	ok = ssc_fails_with ( "print(\"before\")\nlet = 3", "case.ssc:2:5: expected a variable name" ) && ok;
	ok = ssc_fails_with ( "fn f() { return missing_name }\nprint(1)\nf()", "case.ssc:1:17: missing_name is not defined" ) && ok;
	ok = ssc_fails_with ( "fn f() { return missing_name }\nf()", "called from (script) at case.ssc:2" ) && ok;
	ok = ssc_fails_with ( "let l = [1]\nprint(l[5])", "case.ssc:2:8: index 5 is outside the list of 1" ) && ok;
	ok = ssc_fails_with ( "print(1 / 0)", "division by zero" ) && ok;
	ok = ssc_fails_with ( "print(9223372036854775807 + 1)", "does not fit in a 64-bit int" ) && ok;
	ok = ssc_fails_with ( "print(\"a\" - 1)", "cannot use - on text and int" ) && ok;
	ok = ssc_fails_with ( "print(1 < \"a\")", "cannot compare int with text" ) && ok;
	ok = ssc_fails_with ( "fn f(a) { return a }\nf(1, 2)", "f takes 1 argument, not 2" ) && ok;
	ok = ssc_fails_with ( "fn f(a) { return a }\nf(b: 2)", "f has no parameter named b" ) && ok;
	ok = ssc_fails_with ( "let i = 0\nwhile (true) { i += 1 }", "steps and was stopped" ) && ok;
	ok = ssc_fails_with ( "fn f() { return f() }\nf()", "too many nested calls" ) && ok;
	ok = ssc_fails_with ( "break", "break outside a loop" ) && ok;
	ok = ssc_fails_with ( "1 = 2", "only a name, an index or a member can be assigned" ) && ok;
	ok = ssc_fails_with ( "print(1) print(2)", "expected ';' or a new line" ) && ok;
	ok = ssc_fails_with ( "include \"no_such_file.ssc\"", "cannot read included file" ) && ok;
	ok = ssc_fails_with ( "error(\"stopped on purpose\")", "case.ssc:1:6: stopped on purpose" ) && ok;
	ok = ssc_fails_with ( "comp_create(\"x\")", "comp_create takes named arguments" ) && ok;
	ok = ssc_fails_with ( "layer_add_solid(colour: \"#fff\")", "unknown argument 'colour' for layer_add_solid" ) && ok;
	ok = ssc_fails_with ( "print([].pop())", "pop needs a list with something in it" ) && ok;
	ok = ssc_fails_with ( "let x = 5\nx.fly()", "int has no method fly" ) && ok;
	ok = ssc_fails_with ( "throw \"stop here\"", "case.ssc:1:1: stop here" ) && ok;
	ok = ssc_fails_with ( "try { throw 1 } catch (e) { throw }", "case.ssc:1:29: 1" ) && ok;

	script::run_report report;
	int32_t before = comp::project_now.comps.count ( );
	bool parse_first = !script::run_source ( script::language::SSC, "comp_create(name: \"Never\")\nlet = ", "case.ssc", 0, report ) && !report.parsed && comp::project_now.comps.count ( ) == before;

	if ( !parse_first )
		host::print ( "a script with a parse error still ran\n" );

	return ok && parse_first;
}

bool proof::slate_script_edits_the_project ( ) {
	comp::project_reset ( );

	base::writer helper;
	base::writer main_path;
	const char* helper_text = "fn plate(name, x) {\n\tlayer_add_solid(name: name, color: \"#e6c34a\", width: 100, height: 50)\n\treturn property_set(layer: name, property: \"position\", value: [x, 100])\n}\nlet made = 0";
	const char* main_text = "include \"helpers.ssc\"\ncomp_create(name: \"Scripted\", width: 640, height: 360, duration: 2)\nfor (i in 3) { plate(\"Plate \" + i, 100 + i * 150)\nmade += 1 }\nlet info = slate(\"layer_list\", {})\nprint(made, len(info.layers))\nlet p = project()\nprint(len(p.compositions), p.compositions[0].name)\ninfo.layers[0].name";

	temp_path ( "helpers.ssc", helper );
	temp_path ( "slate_script_case.ssc", main_path );

	bool written = host::write_file ( helper.get ( ), helper_text, base::length ( helper_text ) ) && host::write_file ( main_path.get ( ), main_text, base::length ( main_text ) );
	int32_t before_undo = comp::history_now.past.count ( );
	script::run_report report;
	bool ran = written && script::run_file ( main_path.get ( ), 0, report );
	comp::composition* made = comp::project_find ( "Scripted" );
	bool built = ran && made && made->layers.count ( ) == 3 && base::equal ( report.output.size ( ) ? report.output.get ( ) : "", "3 3\n1 Scripted\n" ) && base::equal ( report.last.size ( ) ? report.last.get ( ) : "", "\"Plate 2\"" );
	bool one_step = comp::history_now.past.count ( ) == before_undo + 1 && comp::history_now.holding == 0;
	bool undone = comp::history_undo ( ) && comp::project_find ( "Scripted" ) == nullptr;

	base::json args;
	base::json result;
	base::writer error;

	base::json_put ( args, "language", "ssc" );
	base::json_put ( args, "script", "comp_create(name: \"Over MCP\")\nprint(\"made\")\n40 + 2" );

	bool mcp = actions::registry_call ( "run_script", args, result, error ) && base::equal ( base::json_text ( result, "output", "" ), "made\n" ) && base::equal ( base::json_text ( result, "last", "" ), "42" ) && comp::project_find ( "Over MCP" ) != nullptr;

	args = base::json ( );
	error.clear ( );
	base::json_put ( args, "language", "ssc" );
	base::json_put ( args, "script", "print(\"partial\")\nlet x = [][3]" );

	bool mcp_error = !actions::registry_call ( "run_script", args, result, error ) && base::find ( error.get ( ), "partial" ) >= 0 && base::find ( error.get ( ), "(script):2:" ) >= 0;

	args = base::json ( );
	error.clear ( );
	base::json_put ( args, "language", "ruby" );
	base::json_put ( args, "script", "1" );

	bool refused = !actions::registry_call ( "run_script", args, result, error ) && base::find ( error.get ( ), "language must be" ) >= 0;

	host::remove_file ( helper.get ( ) );
	host::remove_file ( main_path.get ( ) );

	if ( !( built && one_step && undone && mcp && mcp_error && refused ) ) {
		base::writer said;

		said.add ( "project script: " ).number ( built ).number ( one_step ).number ( undone ).number ( mcp ).number ( mcp_error ).number ( refused ).add ( "\n" ).add ( report.output.size ( ) ? report.output.get ( ) : "" ).add ( report.error.size ( ) ? report.error.get ( ) : "" ).add ( "\n" ).add ( error.size ( ) ? error.get ( ) : "" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	comp::project_reset ( );

	return built && one_step && undone && mcp && mcp_error && refused;
}