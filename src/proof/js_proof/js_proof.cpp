#include "proof/js_proof/js_proof.h"
#include "proof/matte_proof/matte_proof.h"
#include "script/runner/runner.h"
#include "output/queue/queue.h"
#include "comp/project/project.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool proof::js_gives ( const char* source, const char* expected ) {
	script::run_report report;
	bool ran = script::run_source ( script::language::JAVASCRIPT, source, "case.js", 0, report );
	bool same = ran && base::equal ( report.output.size ( ) ? report.output.get ( ) : "", expected );

	if ( !same ) {
		base::writer said;

		said.add ( "javascript case failed:\n" ).add ( source ).add ( "\nexpected:\n" ).add ( expected ).add ( "got:\n" ).add ( report.output.size ( ) ? report.output.get ( ) : "" ).add ( report.error.size ( ) ? report.error.get ( ) : "" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	return same;
}

bool proof::js_fails_with ( const char* source, const char* part ) {
	script::run_report report;
	bool ran = script::run_source ( script::language::JAVASCRIPT, source, "case.js", 100000, report );
	bool found = !ran && base::find ( report.error.size ( ) ? report.error.get ( ) : "", part ) >= 0;

	if ( !found ) {
		base::writer said;

		said.add ( "javascript error case failed:\n" ).add ( source ).add ( "\nexpected an error with: " ).add ( part ).add ( "\ngot: " ).add ( report.error.size ( ) ? report.error.get ( ) : "(no error)" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	return found;
}

bool proof::javascript_runs_regular_expressions ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = js_gives ( "const date = /(?<year>\\d{4})-(?<month>\\d{2})-(?<day>\\d{2})/;\nconst m = date.exec('Shot on 2024-03-17 at noon');\nconsole.log(m[0], m.index, m.groups.year, m.groups.month, m[3]);\nconsole.log(/ab+c/i.test('xxABBBCxx'), /^\\s*$/.test('   '), /colou?r/.source, /a/gi.flags, /x/g.global);", "2024-03-17 8 2024 03 17\ntrue true colou?r gi true\n" ) && ok;
	ok = js_gives ( "console.log('a1b22c333'.replace(/\\d+/g, '#'), 'a1b22c333'.replace(/\\d+/, (s) => `<${s.length}>`));\nconsole.log('John Smith'.replace(/(\\w+)\\s(\\w+)/, '$2, $1'), '2024-03-17'.replace(/(?<y>\\d+)-(?<m>\\d+)-(?<d>\\d+)/, '$<d>/$<m>/$<y>'), 'x'.replace(/(y)?x/, '[$1]'), 'aaa'.replace(/a*?/g, '-'), 'ab'.replace(/b/, \"$$-$&-$`-$'\"));", "a#b#c# a<1>b22c333\nSmith, John 17/03/2024 [] -a-a-a- a$-b-a-\n" ) && ok;
	ok = js_gives ( "console.log('one, two;three  four'.split(/[,;\\s]+/), 'a1b2c3'.split(/\\d/), 'abc'.split(/(b)/), ''.split(/x/), 'a,b,c'.split(/,/, 2));\nconsole.log('The Quick Brown'.match(/[A-Z]/g), 'no caps'.match(/[A-Z]/g), 'price: 42'.search(/\\d/), 'abc'.search('z'));", "[ 'one', 'two', 'three', 'four' ] [ 'a', 'b', 'c', '' ] [ 'a', 'b', 'c' ] [ '' ] [ 'a', 'b' ]\n[ 'T', 'Q', 'B' ] null 7 -1\n" ) && ok;
	ok = js_gives ( "console.log([...'a1b2c3'.matchAll(/([a-z])(\\d)/g)].map((x) => x[1] + '=' + x[2] + '@' + x.index).join(' '));\nconst g = /o/g;\nlet hit;\nconst spots = [];\nwhile ((hit = g.exec('foo boo')) !== null) spots.push(g.lastIndex);\nconsole.log(spots.join(','), g.lastIndex);", "a=1@0 b=2@2 c=3@4\n2,3,6,7 0\n" ) && ok;
	ok = js_gives ( "console.log(/(?<=\\$)\\d+/.exec('cost $45')[0], /\\d+(?!px)/.exec('12px 34em')[0], /(a)\\1/.test('aa'), /\\bcat\\b/.test('concat'), /\\bcat\\b/.test('a cat!'), /[^a-c\\d]/.exec('ab3d')[0]);\nconsole.log(/a.c/s.test('a\\nc'), /a.c/.test('a\\nc'), /^b/m.test('a\\nb'), /(\\d+)?x/.exec('x')[1], /a{2,3}/.exec('aaaa')[0], /a{2,3}?/.exec('aaaa')[0], /(?:ab)+/.exec('ababab')[0]);", "45 1 true false true d\ntrue false true undefined aaa aa ababab\n" ) && ok;
	ok = js_gives ( "console.log(new RegExp('h(.)llo', 'i').exec('HELLO')[1], String(/a\\/b/), RegExp('x+').test('xx'), `${/q/y}`, 'ÅSA åsa'.replace(/å/gi, 'a'), /(a+)+b/.test('aaaaaaaaaaaaaaaaaaaaaaaab'));\nconst a = 8, b = 2, c = [4];\nlet i = 6;\nconsole.log(a / b / 2, (a) / b, c[0] / 2, i++ / 2, a /b/ 1);", "E /a\\/b/ true /q/y aSA asa true\n2 4 2 3 4\n" ) && ok;
	ok = js_fails_with ( "new RegExp('(')", "SyntaxError: Invalid regular expression: /(/: Unterminated group" ) && ok;
	ok = js_fails_with ( "'x'.matchAll(/x/)", "TypeError: String.prototype.matchAll called with a non-global RegExp argument" ) && ok;
	ok = js_fails_with ( "/a/q", "Invalid flags supplied to RegExp constructor 'q'" ) && ok;
	ok = js_fails_with ( "/a**/", "Nothing to repeat" ) && ok;
	ok = js_fails_with ( "/[z-a]/", "Range out of order in character class" ) && ok;
	ok = js_fails_with ( "/(a+)+$/.test('aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaab')", "RangeError: Maximum regular expression work exceeded" ) && ok;

	return ok;
}

bool proof::javascript_runs_maps_sets_and_patterns ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = js_gives ( "const m = new Map([['a', 1], ['b', 2]]);\nm.set('c', 3).set('a', 10);\nconsole.log(m.size, m.get('a'), m.get('z'), m.has('b'), m.delete('b'), m.delete('b'), m.size);\nfor (const [k, v] of m) console.log(k, v);\nconsole.log([...m.keys()], [...m.values()], Array.from(m), m);", "3 10 undefined true true false 2\na 10\nc 3\n[ 'a', 'c' ] [ 10, 3 ] [ [ 'a', 10 ], [ 'c', 3 ] ] Map(2) { 'a' => 10, 'c' => 3 }\n" ) && ok;
	ok = js_gives ( "const s = new Set([3, 1, 3, NaN, NaN]);\ns.add(2).add(1);\nconsole.log(s.size, s.has(NaN), s.has(5), [...s], s);\nconst seen = [];\ns.forEach((v) => seen.push(v * 2));\nconsole.log(seen.join(' '), new Map(), new Set(), [...new Set('hello')].join(''), s instanceof Set, typeof s);\nconst counts = new Map();\nfor (const w of 'the cat and the hat'.split(' ')) counts.set(w, (counts.get(w) ?? 0) + 1);\nconsole.log([...counts].map(([w, n]) => `${w}:${n}`).join(','));", "4 true false [ 3, 1, NaN, 2 ] Set(4) { 3, 1, NaN, 2 }\n6 2 NaN 4 Map(0) {} Set(0) {} helo true object\nthe:2,cat:1,and:1,hat:1\n" ) && ok;
	ok = js_gives ( "function area({ width, height = 2 }, [x, y] = [0, 0], ...rest) {\n  return `${width * height} at ${x},${y} + ${rest.length}`;\n}\nconsole.log(area({ width: 3 }), area({ width: 3, height: 4 }, [5, 6], 7, 8));\nconst pick = ({ name, tags: [first] }) => name + ':' + first;\nclass Box {\n  constructor({ w, h }) { this.w = w; this.h = h; }\n  scale([sx, sy]) { return [this.w * sx, this.h * sy]; }\n}\nconst obj = { show({ a }) { return a * 2; } };\nconsole.log(pick({ name: 'clip', tags: ['a', 'b'] }), new Box({ w: 2, h: 3 }).scale([10, 100]), obj.show({ a: 21 }), [[1, 2], [3, 4]].map(([a, b]) => a + b));", "6 at 0,0 + 0 12 at 5,6 + 2\nclip:a [ 20, 300 ] 42 [ 3, 7 ]\n" ) && ok;
	ok = js_gives ( "let [p = 5, q = 6, ...others] = [1, undefined, 3, 4];\nconst { r = 7, s: t = 8, u = null } = { s: 9, u: undefined };\nlet m, n;\n[m = 'm', n] = [null, 'n'];\nconsole.log(p, q, others, r, t, u, m, n);", "1 6 [ 3, 4 ] 7 9 null null n\n" ) && ok;
	ok = js_fails_with ( "for (const x of {}) console.log(x);", "TypeError: object is not iterable" ) && ok;

	return ok;
}

bool proof::javascript_keeps_dates ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = js_gives ( "const d = new Date(Date.UTC(2024, 2, 17, 13, 5, 9, 42));\nconsole.log(d.getTime(), d.toISOString(), d.getUTCFullYear(), d.getUTCMonth(), d.getUTCDate(), d.getUTCDay(), d.getUTCHours(), d.getUTCMinutes(), d.getUTCSeconds(), d.getUTCMilliseconds());\nconsole.log(d.toUTCString(), JSON.stringify({ when: d }), d);", "1710680709042 2024-03-17T13:05:09.042Z 2024 2 17 0 13 5 9 42\nSun, 17 Mar 2024 13:05:09 GMT {\"when\":\"2024-03-17T13:05:09.042Z\"} 2024-03-17T13:05:09.042Z\n" ) && ok;
	ok = js_gives ( "console.log(Date.parse('2024-03-17'), Date.parse('2024-03-17T13:05:09.042Z'), Date.parse('2024-03-17T13:05:09+02:00'), Date.parse('nope'), new Date('bad').getTime());\nconst d = new Date(Date.UTC(2024, 2, 17, 13, 5, 9, 42));\nconst e = new Date(0);\ne.setUTCFullYear(2000, 1, 29);\ne.setUTCHours(23, 59, 59, 999);\nconsole.log(e.toISOString(), e - d, d < e, d > e, new Date(8.64e15).toISOString(), new Date(-1).toISOString());", "1710633600000 1710680709042 1710673509000 NaN NaN\n2000-02-29T23:59:59.999Z -758811909043 false true +275760-09-13T00:00:00.000Z 1969-12-31T23:59:59.999Z\n" ) && ok;
	ok = js_gives ( "const f = new Date(Date.UTC(2023, 11, 31));\nf.setUTCDate(f.getUTCDate() + 1);\nconsole.log(f.toISOString(), new Date(Date.UTC(2024, 1, 29) + 365 * 86400000).toISOString(), Date.UTC(1969, 11, 31, 23, 59, 59), Date.UTC(-1, 0, 1), Date.UTC(99, 0));\nconst local = new Date(2024, 0, 15, 10, 30);\nconsole.log(local.getFullYear(), local.getMonth(), local.getDate(), local.getHours(), local.getMinutes(), ((local.getUTCHours() * 60 + local.getUTCMinutes() - local.getTimezoneOffset()) % 1440 + 1440) % 1440 === 630);\nconst t0 = Date.now();\nconsole.log(typeof t0, t0 > 1.7e12, new Date() - t0 < 5000, new Date(NaN) + '', String(new Date(NaN)));", "2024-01-01T00:00:00.000Z 2025-02-28T00:00:00.000Z -1000 -62198755200000 915148800000\n2024 0 15 10 30 true\nnumber true true Invalid Date Invalid Date\n" ) && ok;
	ok = js_gives ( "class Money {\n  constructor(cents) { this.cents = cents; }\n  valueOf() { return this.cents; }\n  toString() { return `$${(this.cents / 100).toFixed(2)}`; }\n}\nconst a = new Money(150), b = new Money(275);\nconsole.log(a + b, b - a, a < b, `${a}`, String(b), 'total ' + a);", "425 125 true $1.50 $2.75 total 150\n" ) && ok;
	ok = js_fails_with ( "new Date(NaN).toISOString()", "RangeError: Invalid time value" ) && ok;

	return ok;
}

bool proof::javascript_runs_generators ( ) {
	comp::project_reset ( );

	bool ok = true;
	const char* count = "function* count(from, to) {\n  for (let i = from; i <= to; i++) yield i;\n  return 'done';\n}\n";
	base::writer basics;
	base::writer endless;
	base::writer nested;
	base::writer control;

	basics.add ( count ).add ( "const g = count(1, 3);\nconsole.log(g.next(), g.next(), g.next(), g.next(), g.next());\nconsole.log([...count(4, 7)], Array.from(count(1, 2)), new Set(count(1, 3)).size);" );
	endless.add ( "function* fib() {\n  let [a, b] = [0, 1];\n  while (true) {\n    yield a;\n    [a, b] = [b, a + b];\n  }\n}\nconst firsts = [];\nfor (const n of fib()) {\n  if (n > 50) break;\n  firsts.push(n);\n}\nconsole.log(firsts.join(','));" );
	nested.add ( "function* inner() { yield 'a'; yield 'b'; }\nfunction* outer() { yield 1; yield* inner(); yield* [2, 3]; yield; }\nconst shapes = { *corners() { yield [0, 0]; yield [1, 1]; } };\nclass Track {\n  constructor(keys) { this.keys = keys; }\n  *times() { for (const k of this.keys) yield k.t; }\n}\nconsole.log([...outer()], [...shapes.corners()], [...new Track([{ t: 1 }, { t: 2.5 }]).times()]);" );
	control.add ( count ).add ( "const early = count(1, 10);\nconsole.log(early.next().value, early.return(42), early.next(), typeof early, String(early), early);\nconst echo = (function* () { const got = yield 1; yield got; })();\nconsole.log(echo.next().value, echo.next('x').value);" );
	ok = js_gives ( basics.get ( ), "{ value: 1, done: false } { value: 2, done: false } { value: 3, done: false } { value: 'done', done: true } { value: undefined, done: true }\n[ 4, 5, 6, 7 ] [ 1, 2 ] 3\n" ) && ok;
	ok = js_gives ( endless.get ( ), "0,1,1,2,3,5,8,13,21,34\n" ) && ok;
	ok = js_gives ( nested.get ( ), "[ 1, 'a', 'b', 2, 3, undefined ] [ [ 0, 0 ], [ 1, 1 ] ] [ 1, 2.5 ]\n" ) && ok;
	ok = js_gives ( control.get ( ), "1 { value: 42, done: true } { value: undefined, done: true } object [object Generator] Object [Generator] {}\n1 x\n" ) && ok;
	base::writer delegated;

	delegated.add ( "function* inner() { const got = yield 'inner start'; yield `inner got ${got}`; return 'inner result'; }\nfunction* outer() { const r = yield* inner(); yield `outer got ${r}`; }\nconst o = outer();\nconsole.log(o.next().value, o.next('x').value, o.next().value, o.next());\n" );
	delegated.add ( "function* make() { const fs = []; for (let i = 0; i < 3; i++) { fs.push(() => i); yield fs.length; } yield fs.map((f) => f()); }\nconsole.log([...make()]);\nfunction* counter() { let n = 0; const bump = () => n++; while (n < 3) { bump(); yield n; } }\nconsole.log([...counter()]);\n" );
	delegated.add ( "function* spread() { yield* [1, 2]; yield* 'h\\xe9'; yield* new Set([3]); yield* new Map([['k', 4]]); }\nconsole.log([...spread()]);" );
	ok = js_gives ( delegated.get ( ), "inner start inner got x outer got inner result { value: undefined, done: true }\n[ 1, 2, 3, [ 0, 1, 2 ] ]\n[ 1, 2, 3 ]\n[ 1, 2, 'h', '\xc3\xa9', 3, [ 'k', 4 ] ]\n" ) && ok;
	ok = js_gives ( "function* g() {\n  try {\n    yield 1;\n    console.log('after first');\n    throw new Error('inside');\n  } catch (e) {\n    console.log('inner caught ' + e);\n  } finally {\n    console.log('finally ran');\n  }\n  yield 2;\n}\nconst it = g();\nconsole.log(it.next().value);\ntry { throw new Error('outer'); } catch (e) { console.log('outer caught ' + e.message); }\nconsole.log(it.next().value);\nconsole.log(it.next().done);", "1\nouter caught outer\nafter first\ninner caught Error: inside\nfinally ran\n2\ntrue\n" ) && ok;

	return ok;
}

bool proof::javascript_counts_utf16_units ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer source;
	base::writer expected;

	source.add ( "const smile = String.fromCodePoint(0x1F600);\nconst s = 'h\\xe9llo ' + smile + '!';\n" );
	source.add ( "console.log(s.length, s[1], s.charCodeAt(1), s.charCodeAt(6), s.charCodeAt(7), s.codePointAt(6), s.codePointAt(7), s.slice(6), s.slice(1, 3), s.indexOf('o'), s.lastIndexOf('l'), s.at(-1));\n" );
	source.add ( "console.log([...s].length, Array.from('a' + smile + 'b'), ('a' + smile + 'b').split(''), smile.length, '\\xdc'.toLowerCase(), 'stra\\xdfe'.toUpperCase(), '\\xc7A'.toLowerCase(), '\\xe9'.toUpperCase());\n" );
	source.add ( "const space = String.fromCharCode(0x3000);\nconsole.log((' \\xa0x' + space + ' ').trim().length, 'abc'.padStart(6, '\\xe9'), '\\xe9'.padEnd(3, smile).length, 'h\\xe9llo'.substring(1, 3), 'h\\xe9llo'.includes('ll', 3), 'h\\xe9llo'.startsWith('ll', 2), 'h\\xe9llo'.endsWith('\\xe9', 2));\n" );
	source.add ( "console.log('caf\\xe9 cr\\xe8me'.replace(/\\xe8/, 'e'), 'na\\xefve'.search(/v/), /\\xe9(.)/.exec('a\\xe9b').index, 'a\\xe9b\\xe9'.replace(/\\xe9/g, (m, at) => at), 'x \\xe9 y'.replace('\\xe9', '[$&]'), 'ab'.replace('b', '$$'));\n" );
	source.add ( "const re = /\\xe9/g;\nre.exec('\\xe9\\xe9');\nconsole.log(re.lastIndex, [...'\\xe9x'.matchAll(/./g)].map((m) => m.index).join());\nfor (const c of 'a' + smile) console.log(c, c.length);" );
	expected.add ( "9 \xc3\xa9 233 55357 56832 128512 56832 \xf0\x9f\x98\x80! \xc3\xa9l 4 3 !\n" );
	expected.add ( "8 [ 'a', '\xf0\x9f\x98\x80', 'b' ] [ 'a', '\\" "ud83d', '\\" "ude00', 'b' ] 2 \xc3\xbc STRASSE \xc3\xa7" "a \xc3\x89\n" );
	expected.add ( "1 \xc3\xa9\xc3\xa9\xc3\xa9" "abc 3 \xc3\xa9l false true true\n" );
	expected.add ( "caf\xc3\xa9 creme 3 1 a1b3 x [\xc3\xa9] y a$\n1 0,1\na 1\n\xf0\x9f\x98\x80 2\n" );
	ok = js_gives ( source.get ( ), expected.get ( ) ) && ok;

	base::writer forms;

	forms.add ( "const composed = 'caf\\xe9';\nconst split = composed.normalize('NFD');\nconst char = String.fromCharCode;\n" );
	forms.add ( "console.log(composed.length, split.length, split.normalize('NFC') === composed, split.normalize() === composed, (char(0xfb01) + 'ne').normalize('NFKC'), (char(0xff21) + char(0xff22)).normalize('NFKD'), (char(0x1100) + char(0x1161)).normalize('NFC').length, char(0xac00).normalize('NFD').length);\n" );
	forms.add ( "console.log(['\\xe9clair', 'zebra', 'apple', 'Apple', '\\xc9cole', 'eclair', '10', '2', '_x'].sort((a, b) => a.localeCompare(b)).join(' '));\nconsole.log('a'.localeCompare('B'), 'r\\xe9sum\\xe9'.localeCompare('resume'), 'a'.localeCompare('a'), 'a'.localeCompare('A'));\n" );
	forms.add ( "const greek = char(0x3b1, 0x3b2, 0x3b3);\nconsole.log(/\\p{L}+/u.exec('123 h\\xe9llo!')[0], /\\p{Lu}/u.test('a'), /\\p{Lu}/u.test('\\xc9'), /^\\p{N}+$/u.test('42\\xb2'), /\\P{L}/u.exec('abc-d')[0], /[\\p{P}\\s]+/u.exec('hi, there')[0] + '|', new RegExp('\\\\p{Script=Greek}+', 'u').exec('abc ' + greek)[0], /\\p{Emoji_Presentation}/u.test(String.fromCodePoint(0x1F600)), /\\p{Emoji_Presentation}/u.test('1'), /\\p{L}/.test('p{L}'));" );
	ok = js_gives ( forms.get ( ), "4 5 true true fine AB 1 2\n_x 10 2 apple Apple eclair \xc3\xa9" "clair \xc3\x89" "cole zebra\n-1 1 0 -1\nh\xc3\xa9llo false true true - , | \xce\xb1\xce\xb2\xce\xb3 true false true\n" ) && ok;
	base::writer typed;

	typed.add ( "const bytes = new Uint8Array([1, 2, 300, -1]);\nconsole.log(bytes, bytes.length, bytes[2], bytes[3], bytes[9], bytes instanceof Uint8Array, ArrayBuffer.isView(bytes), Array.isArray(bytes));\n" );
	typed.add ( "const clamped = new Uint8ClampedArray([300, -5, 1.5, 2.5]);\nconst ints = new Int16Array(3);\nints[0] = 40000;\nints[1] = -1;\nints.fill(7, 2);\nconsole.log(clamped, ints, Int16Array.BYTES_PER_ELEMENT, new Float32Array([0.1])[0], new Float64Array([0.1])[0]);\n" );
	typed.add ( "const buffer = new ArrayBuffer(8);\nconst view = new DataView(buffer);\nview.setUint16(0, 0x1234);\nview.setFloat32(4, 1.5, true);\nconsole.log(new Uint8Array(buffer), view.getUint16(0), view.getUint16(0, true), view.getFloat32(4, true), buffer.byteLength, buffer);\n" );
	typed.add ( "const shared = new Uint32Array(buffer, 4, 1);\nconsole.log(shared[0], shared.byteOffset, new Uint8Array(buffer).subarray(0, 2), [...new Int8Array([3, 4])], Array.from(new Uint16Array([5, 6]), (x) => x * 2));\n" );
	typed.add ( "const sorted = new Float64Array([3, 1, 2]).sort();\nconsole.log(sorted, sorted.map((x) => x * 10), sorted.reduce((a, b) => a + b), sorted.join('-'), Uint8Array.from([1, 2]), Uint8Array.of(9));\n" );
	typed.add ( "const encoded = new TextEncoder().encode('h\\xe9!');\nconsole.log(encoded, new TextDecoder().decode(encoded), new TextDecoder().decode(new Uint8Array([0xff, 0x41])));" );
	ok = js_gives ( typed.get ( ), "Uint8Array(4) [ 1, 2, 44, 255 ] 4 44 255 undefined true true false\nUint8ClampedArray(4) [ 255, 0, 2, 2 ] Int16Array(3) [ -25536, -1, 7 ] 2 0.10000000149011612 0.1\nUint8Array(8) [ 18, 52, 0, 0, 0, 0, 192, 63 ] 4660 13330 1.5 8 ArrayBuffer { [Uint8Contents]: <12 34 00 00 00 00 c0 3f>, byteLength: 8 }\n1069547520 4 Uint8Array(2) [ 18, 52 ] [ 3, 4 ] [ 10, 12 ]\nFloat64Array(3) [ 1, 2, 3 ] Float64Array(3) [ 10, 20, 30 ] 6 1-2-3 Uint8Array(2) [ 1, 2 ] Uint8Array(1) [ 9 ]\nUint8Array(4) [ 104, 195, 169, 33 ] h\xc3\xa9! \xef\xbf\xbd" "A\n" ) && ok;
	base::writer wide;

	wide.add ( "const a = new BigInt64Array([1n, -2n, 2n ** 63n - 1n]);\nconsole.log(a, a[1], a.length, a.byteLength, BigInt64Array.BYTES_PER_ELEMENT);\nconst u = new BigUint64Array(2);\nu[0] = -1n;\nu[1] = 2n ** 64n + 5n;\nconsole.log(u, u[0] === 2n ** 64n - 1n);\n" );
	wide.add ( "const view = new DataView(new ArrayBuffer(16));\nview.setBigInt64(0, -3n);\nview.setBigUint64(8, 0x0102030405060708n, true);\nconsole.log(view.getBigInt64(0), view.getBigUint64(0), view.getUint8(8), view.getBigUint64(8, true), new BigInt64Array(view.buffer, 0, 1)[0]);\n" );
	wide.add ( "console.log(BigInt64Array.from([5n, 6n]).map((x) => x * 2n), new BigInt64Array([3n, 1n, 2n]).sort(), [...new BigUint64Array([7n])], new BigInt64Array(['12', true])[0]);" );
	ok = js_gives ( wide.get ( ), "BigInt64Array(3) [ 1n, -2n, 9223372036854775807n ] -2n 3 24 8\nBigUint64Array(2) [ 18446744073709551615n, 5n ] true\n-3n 18446744073709551613n 8 72623859790382856n -144115188075855873n\nBigInt64Array(2) [ 10n, 12n ] BigInt64Array(3) [ 1n, 2n, 3n ] [ 7n ] 12n\n" ) && ok;
	ok = js_fails_with ( "new BigInt64Array([1]);", "TypeError: Cannot convert 1 to a BigInt" ) && ok;
	ok = js_fails_with ( "new Int8Array(1)[0] = 1n;", "TypeError: Cannot convert a BigInt value to a number" ) && ok;
	base::writer big;

	big.add ( "const a = 12345678901234567890n;\nconsole.log(a, typeof a, a * a, a + 1n, a - a, 7n / 2n, -7n / 2n, -7n % 2n, 2n ** 100n, 0x1fn, 1_000n);\nlet i = 5n;\ni++;\ni += 2n;\n" );
	big.add ( "console.log(i, -i, ~5n, 5n & 3n, 5n | 8n, 5n ^ 1n, 1n << 70n, -9n >> 1n, 10n > 9, 10n == 10, 10n === 10, 2n < 2.5, BigInt('0x10'), BigInt(42), String(10n), `${10n}`, 10n + 'x');\n" );
	big.add ( "console.log((255n).toString(16), (1234567n).toLocaleString(), BigInt.asIntN(8, 255n), BigInt.asUintN(8, -1n), [1n, 2n], { v: 3n }, Number(2n ** 53n), !!0n, 0n ? 'y' : 'n');" );
	ok = js_gives ( big.get ( ), "12345678901234567890n bigint 152415787532388367501905199875019052100n 12345678901234567891n 0n 3n -3n -1n 1267650600228229401496703205376n 31n 1000n\n8n -8n -6n 1n 13n 4n 1180591620717411303424n -5n true true false true 16n 42n 10 10 10x\nff 1,234,567 -1n 255n [ 1n, 2n ] { v: 3n } 9007199254740992 false n\n" ) && ok;
	ok = js_fails_with ( "1n + 1;", "TypeError: Cannot mix BigInt and other types, use explicit conversions" ) && ok;
	ok = js_fails_with ( "JSON.stringify({ a: 1n });", "TypeError: Do not know how to serialize a BigInt" ) && ok;
	ok = js_fails_with ( "BigInt(1.5);", "RangeError: The number 1.5 cannot be converted to a BigInt because it is not an integer" ) && ok;
	ok = js_fails_with ( "+1n;", "TypeError: Cannot convert a BigInt value to a number" ) && ok;
	ok = js_fails_with ( "1n / 0n;", "RangeError: Division by zero" ) && ok;
	ok = js_fails_with ( "new DataView(new ArrayBuffer(8)).getInt32(6);", "RangeError: Offset is outside the bounds of the DataView" ) && ok;
	ok = js_fails_with ( "new Int32Array(new ArrayBuffer(6));", "RangeError: byte length of Int32Array should be a multiple of 4" ) && ok;
	ok = js_fails_with ( "new RegExp('\\\\p{Nope}', 'u');", "Invalid property name" ) && ok;
	ok = js_fails_with ( "'x'.normalize('NFX');", "RangeError: The normalization form should be one of NFC, NFD, NFKC, NFKD." ) && ok;

	return ok;
}

bool proof::javascript_formats_with_intl ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer numbers;
	base::writer dates;
	base::writer digits;

	numbers.add ( "const n = 1234567.891;\nconsole.log(new Intl.NumberFormat().format(n), new Intl.NumberFormat('de-DE').format(n), new Intl.NumberFormat('en-IN').format(n), n.toLocaleString('en-US', { maximumFractionDigits: 1 }));\n" );
	numbers.add ( "console.log(new Intl.NumberFormat('en-US', { style: 'currency', currency: 'USD' }).format(-1234.5), new Intl.NumberFormat('en-US', { style: 'percent' }).format(0.256), new Intl.NumberFormat('en-US', { notation: 'compact' }).format(2500000), (12).toLocaleString('en-US', { minimumIntegerDigits: 3 }), new Intl.NumberFormat('en-US', { signDisplay: 'always' }).format(5), (-0).toLocaleString(), (1e21).toLocaleString());\n" );
	numbers.add ( "const codes = (text) => [...text].map((c) => c.charCodeAt(0).toString(16)).join(' ');\nconsole.log(codes(new Intl.NumberFormat('de-DE', { style: 'currency', currency: 'EUR' }).format(1.5)), codes(new Intl.NumberFormat('ja-JP', { style: 'currency', currency: 'JPY' }).format(5)), codes(new Intl.NumberFormat('fr-FR').format(1234.5)));\n" );
	numbers.add ( "console.log(new Intl.NumberFormat('en-US', { style: 'unit', unit: 'kilometer-per-hour' }).format(50), new Intl.NumberFormat('en-US', { style: 'unit', unit: 'liter', unitDisplay: 'long' }).format(2), 12345678901234567890n.toLocaleString('en-US'), new Intl.NumberFormat('en-US', { style: 'currency', currency: 'USD' }).formatToParts(-1.5).map((p) => p.type).join());" );
	ok = js_gives ( numbers.get ( ), "1,234,567.891 1.234.567,891 12,34,567.891 1,234,567.9\n-$1,234.50 26% 2.5M 012 +5 -0 1,000,000,000,000,000,000,000\n31 2c 35 30 a0 20ac ffe5 35 31 202f 32 33 34 2c 35\n50 km/h 2 liters 12,345,678,901,234,567,890 minusSign,currency,integer,decimal,fraction\n" ) && ok;
	dates.add ( "const d = new Date(Date.UTC(2026, 11, 17, 15, 4, 5));\nconst utc = { timeZone: 'UTC' };\n" );
	dates.add ( "console.log(new Intl.DateTimeFormat('en-US', utc).format(d), new Intl.DateTimeFormat('en-US', { dateStyle: 'full', timeZone: 'UTC' }).format(d), new Intl.DateTimeFormat('en-US', { dateStyle: 'medium', timeZone: 'UTC' }).format(d), new Intl.DateTimeFormat('de-DE', utc).format(d), new Intl.DateTimeFormat('en-GB', utc).format(d));\n" );
	dates.add ( "console.log(new Intl.DateTimeFormat('de-DE', { day: 'numeric', month: 'long', year: 'numeric', timeZone: 'UTC' }).format(d), new Intl.DateTimeFormat('en-US', { hour: 'numeric', minute: '2-digit', timeZone: 'UTC' }).format(d).replace(String.fromCharCode(0x202f), '_'));\n" );
	dates.add ( "console.log(['b10', 'a2', 'a10', 'A1'].sort(new Intl.Collator('en', { numeric: true }).compare), new Intl.Collator('en', { sensitivity: 'base' }).compare('r\\xe9sum\\xe9', 'Resume'), new Intl.Collator('en', { sensitivity: 'accent' }).compare('a', 'A'));\n" );
	dates.add ( "console.log(new Intl.PluralRules('en-US').select(1), [1, 2, 3, 4, 11, 21, 22, 23].map((x) => new Intl.PluralRules('en-US', { type: 'ordinal' }).select(x)).join());\n" );
	dates.add ( "console.log(new Intl.ListFormat('en').format(['a', 'b', 'c']), new Intl.ListFormat('en', { type: 'disjunction' }).format(['a', 'b']), new Intl.ListFormat('de').format(['a', 'b', 'c']));\n" );
	dates.add ( "console.log(new Intl.RelativeTimeFormat('en').format(3, 'day'), new Intl.RelativeTimeFormat('en').format(-1, 'hour'), new Intl.RelativeTimeFormat('en', { numeric: 'auto' }).format(-1, 'day'), Intl.getCanonicalLocales(['EN-us', 'zh-hant-tw']));" );
	ok = js_gives ( dates.get ( ), "12/17/2026 Thursday, December 17, 2026 Dec 17, 2026 17.12.2026 17/12/2026\n17. Dezember 2026 3:04_PM\n[ 'A1', 'a2', 'a10', 'b10' ] 0 0\none one,two,few,other,other,one,two,few\na, b, and c a or b a, b und c\nin 3 days 1 hour ago yesterday [ 'en-US', 'zh-Hant-TW' ]\n" ) && ok;
	digits.add ( "console.log((1e20).toFixed(2), (1.23e21).toFixed(2), (0.1).toFixed(20), (1.005).toFixed(2), (2.5).toFixed(0), (-0.5).toFixed(0), (-1e-7).toFixed(2), (12345678901234567890).toFixed(0));\n" );
	digits.add ( "console.log(Math.floor(255.5).toString(16), (0.5).toString(2), (255.5).toString(16), (-255.5).toString(16), (0.1).toString(2), (1e21).toString(16));" );
	ok = js_gives ( digits.get ( ), "100000000000000000000.00 1.23e+21 0.10000000000000000555 1.00 3 -1 -0.00 12345678901234567168\nff 0.1 ff.8 -ff.8 0.0001100110011001100110011001100110011001100110011001101 3635c9adc5dea00000\n" ) && ok;
	ok = js_fails_with ( "new Intl.NumberFormat('en', { style: 'currency' });", "TypeError: Currency code is required with currency style." ) && ok;
	ok = js_fails_with ( "Intl.getCanonicalLocales('');", "RangeError: Incorrect locale information provided" ) && ok;

	return ok;
}

bool proof::javascript_runs_proxies ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer traps;
	base::writer calls;
	base::writer shapes;
	base::writer reflect;

	traps.add ( "const log = [];\nconst target = { a: 1, b: 2 };\nconst p = new Proxy(target, {\n  get(t, k, r) { log.push('get ' + String(k)); return k in t ? t[k] : 'none'; },\n  set(t, k, v) { log.push('set ' + k); t[k] = v * 2; return true; },\n" );
	traps.add ( "  has(t, k) { log.push('has ' + k); return k.startsWith('a'); },\n  deleteProperty(t, k) { log.push('delete ' + k); delete t[k]; return true; },\n});\nconsole.log(p.a, p.zz, 'a' in p, 'b' in p);\np.c = 5;\nconsole.log(target.c, delete p.a, target.a, log.join(','));\n" );
	traps.add ( "const validator = new Proxy({}, { set(t, k, v) { if (typeof v !== 'number') throw new TypeError(k + ' must be a number'); t[k] = v; return true; } });\nvalidator.age = 30;\ntry { validator.age = 'old'; } catch (e) { console.log(e.message, validator.age); }" );
	ok = js_gives ( traps.get ( ), "1 none true false\n10 true undefined get a,get zz,has a,has b,set c,delete a\nage must be a number 30\n" ) && ok;
	calls.add ( "function sum(a, b) { return a + b; }\nconst traced = new Proxy(sum, { apply(t, self, args) { return t(...args) * 10; } });\nclass Point { constructor(x) { this.x = x; } }\nconst P = new Proxy(Point, { construct(t, args) { return new t(args[0] + 1); } });\n" );
	calls.add ( "console.log(traced(1, 2), traced.call(null, 3, 4), traced.apply(null, [5, 6]), typeof traced, typeof new Proxy({}, {}), new P(1).x, new P(1) instanceof Point, Reflect.apply(sum, null, [2, 3]));\n" );
	calls.add ( "const parts = [2020, 1, 3];\nconst call = sum.call;\nconsole.log(new Date(Date.UTC(...parts)).toISOString(), new Point(...[4]).x, new Map(...[[['k', 'v']]]).get('k'), typeof call, call.call(sum, null, 4, 5), sum.bind(null, 1)(2));" );
	ok = js_gives ( calls.get ( ), "30 70 110 function object 2 true 5\n2020-02-03T00:00:00.000Z 4 v function 9 3\n" ) && ok;
	shapes.add ( "const hidden = new Proxy({ a: 1, _secret: 2, b: 3 }, { ownKeys(t) { return Reflect.ownKeys(t).filter((k) => !k.startsWith('_')); } });\nconsole.log(Object.keys(hidden), JSON.stringify(hidden), { ...hidden }, Object.entries(hidden), hidden);\nfor (const k in hidden) console.log('key', k);\n" );
	shapes.add ( "const arr = new Proxy([1, 2, 3], { get(t, k) { return typeof k === 'string' && /^\\d+$/.test(k) ? t[k] * 10 : t[k]; } });\nconsole.log(arr[0], arr.length, [...arr], Array.isArray(arr), arr.map((x) => x + 1), arr instanceof Array, Array.from(arr));\n" );
	shapes.add ( "const describe = new Proxy({}, { getOwnPropertyDescriptor(t, k) { return { value: k.toUpperCase(), enumerable: true, configurable: true }; }, ownKeys() { return ['m', 'n']; } });\nconsole.log(Object.keys(describe), Object.getOwnPropertyDescriptor(describe, 'm'));\n" );
	shapes.add ( "const { proxy, revoke } = Proxy.revocable({ q: 1 }, {});\nconsole.log(proxy.q, proxy);\nrevoke();\nconsole.log(proxy);" );
	ok = js_gives ( shapes.get ( ), "[ 'a', 'b' ] {\"a\":1,\"b\":3} { a: 1, b: 3 } [ [ 'a', 1 ], [ 'b', 3 ] ] { a: 1, _secret: 2, b: 3 }\nkey a\nkey b\n10 3 [ 10, 20, 30 ] true [ 11, 21, 31 ] true [ 10, 20, 30 ]\n[ 'm', 'n' ] { value: 'M', writable: false, enumerable: true, configurable: true }\n1 { q: 1 }\n<Revoked Proxy>\n" ) && ok;
	reflect.add ( "console.log(Reflect.has({ a: 1 }, 'a'), Reflect.ownKeys({ a: 1, [Symbol('s')]: 2 }), Reflect.get({ get z() { return this.w; }, w: 1 }, 'z', { w: 9 }), Reflect.getPrototypeOf([]) === Array.prototype);\n" );
	reflect.add ( "const o = {};\nconsole.log(Reflect.set(o, 'k', 5), o.k, Reflect.defineProperty(o, 'fixed', { value: 1 }), Reflect.set(o, 'fixed', 2), o.fixed, Reflect.deleteProperty(o, 'k'), o, Reflect.isExtensible(o), Reflect.preventExtensions(o), Reflect.isExtensible(o));\n" );
	reflect.add ( "class Base { constructor(n) { this.n = n; } }\nclass Other {}\nconst made = Reflect.construct(Base, [7], Other);\nconsole.log(made.n, made instanceof Other, made instanceof Base);" );
	ok = js_gives ( reflect.get ( ), "true [ 'a', Symbol(s) ] 9 true\ntrue 5 true false 1 true {} true true false\n7 true false\n" ) && ok;
	ok = js_fails_with ( "const { proxy, revoke } = Proxy.revocable({}, {});\nrevoke();\nproxy.q;", "TypeError: Cannot perform 'get' on a proxy that has been revoked" ) && ok;
	ok = js_fails_with ( "new Proxy(1, {});", "TypeError: Cannot create proxy with a non-object as target or handler" ) && ok;
	ok = js_fails_with ( "Proxy({}, {});", "TypeError: Constructor Proxy requires 'new'" ) && ok;
	ok = js_fails_with ( "new Proxy(Object.freeze({ k: 1 }), { get() { return 2; } }).k;", "TypeError: 'get' on proxy: property 'k' is a read-only and non-configurable data property on the proxy target but the proxy did not return its actual value (expected '1' but got '2')" ) && ok;
	ok = js_fails_with ( "Reflect.get(1, 'x');", "TypeError: Reflect.get called on non-object" ) && ok;
	ok = js_fails_with ( "Object.keys(new Proxy({}, { ownKeys() { return [1]; } }));", "TypeError: 1 is not a valid property name" ) && ok;

	return ok;
}

bool proof::javascript_runs_the_standard_library ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer arrays;
	base::writer texts;
	base::writer objects;
	base::writer functions;

	arrays.add ( "const a = [3, 1, 2];\nconsole.log(new Array(3).length, Array(2, 3), Array.of(7), [1, 2, 3].at(-1), [1, 2, 3, 4].findLast((x) => x % 2), [1, 2, 3, 4].findLastIndex((x) => x > 5));\n" );
	arrays.add ( "console.log([1, [2]].flatMap((x) => [x, x]), [...['a', 'b'].keys()], [...['a'].entries()], [1, 2, 3, 4, 5].copyWithin(0, 3), a.toSorted(), a, a.toReversed(), a.with(0, 9), [1, 2, 3].reduceRight((s, x) => s + x));\n" );
	arrays.add ( "console.log(Array.prototype.slice.call({ length: 2, 0: 'x', 1: 'y' }), Array.prototype.map.call('ab', (c) => c + c), [] instanceof Array, Array.isArray(Array.of()), String([1, [2, 3]]), [1, 2].toSpliced(1, 1, 'z'));\n" );
	arrays.add ( "console.log(Math.cbrt(27), Math.cbrt(-8), Math.log2(8), Math.log10(1000), Math.log1p(0), Math.expm1(0), Math.sinh(0), Math.cosh(0), Math.tanh(Infinity), Math.clz32(1), Math.imul(0xffffffff, 5), Math.fround(5.5), Math.sign(-3), Math.hypot(3, 4), Math.SQRT1_2, Math.LOG2E);" );
	texts.add ( "console.log('abc'.at(-1), 'abc'.codePointAt(1), String.fromCharCode(72, 105), String.fromCodePoint(9731), String.raw`a\\tb${1}`, 'ab'.concat('c', 1), 'hello'.substr(-3, 2), 'a'.localeCompare('b'), 'b'.localeCompare('a'), 'a'.localeCompare('A'));\n" );
	texts.add ( "console.log((1234.5678).toPrecision(6), (0.000123).toPrecision(2), (123456).toPrecision(2), (12345).toExponential(2), (0).toExponential(), (1.5).toExponential(), (-0.00015).toExponential(1), (255).toString(2), (1234567.891).toLocaleString(), (5).toLocaleString());\n" );
	texts.add ( "console.log(Number.EPSILON > 0, Number.MAX_SAFE_INTEGER, Number.isSafeInteger(2 ** 53), Number.isNaN('x'), Number.isFinite('1'), Number.parseInt('42px'), Number(), String(), Boolean(''), typeof String(1));" );
	objects.add ( "const proto = { hello() { return 'hi ' + this.name; } };\nconst made = Object.create(proto, { name: { value: 'ann', enumerable: true } });\nconst hidden = {};\nObject.defineProperty(hidden, 'secret', { value: 42 });\n" );
	objects.add ( "Object.defineProperty(hidden, 'shown', { value: 1, enumerable: true, writable: true, configurable: true });\nObject.defineProperty(hidden, 'twice', { get() { return this.shown * 2; }, enumerable: false });\nhidden.secret = 7;\nhidden.shown = 5;\ndelete hidden.secret;\n" );
	objects.add ( "console.log(made.hello(), Object.getPrototypeOf(made) === proto, proto.isPrototypeOf(made), Object.keys(hidden), hidden.secret, hidden.twice, JSON.stringify(hidden), hidden, Object.getOwnPropertyNames(hidden));\n" );
	objects.add ( "console.log(Object.getOwnPropertyDescriptor(hidden, 'secret'), Object.getOwnPropertyDescriptor({ x: 1 }, 'x'));\nconst frozen = Object.freeze({ a: 1, list: [1] });\nfrozen.a = 2;\nfrozen.b = 3;\ndelete frozen.a;\nfrozen.list.push(2);\n" );
	objects.add ( "const sealed = Object.seal({ a: 1 });\nsealed.a = 5;\nsealed.b = 1;\ndelete sealed.a;\nconsole.log(frozen, Object.isFrozen(frozen), sealed, Object.isSealed(sealed), Object.isExtensible({}), Object.is(NaN, NaN), Object.is(0, -0), Object.hasOwn({ a: 1 }, 'a'), Object.fromEntries([['k', 1]]), JSON.stringify(Object.groupBy([1, 2, 3], (x) => x % 2 ? 'odd' : 'even')));\n" );
	objects.add ( "console.log(Object.prototype.toString.call([]), Object.prototype.toString.call(null), Object.prototype.hasOwnProperty.call({ k: 1 }, 'k'), Map.groupBy([1, 2, 3], (x) => x > 1).get(true), ({}) instanceof Object);\ntry { Object.freeze([1]).push(2); } catch (e) { console.log(e.name, e.message); }" );
	functions.add ( "function greet(greeting, mark) { return greeting + ' ' + this.name + mark; }\nconst bound = greet.bind({ name: 'Bo' }, 'Hey');\n" );
	functions.add ( "console.log(bound('!'), Math.max.bind(null, 5)(1), typeof Function.prototype.bind, (() => 1) instanceof Function, JSON.parse('{\"a\":[1,2]}', (k, v) => typeof v === 'number' ? v * 10 : v), JSON.stringify({ a: 1, b: { c: 2, d: 3 } }, ['b', 'c']), JSON.stringify({ a: 1, b: 'x' }, (k, v) => typeof v === 'number' ? undefined : v));" );
	ok = js_gives ( arrays.get ( ), "3 [ 2, 3 ] [ 7 ] 3 3 -1\n[ 1, 1, [ 2 ], [ 2 ] ] [ 0, 1 ] [ [ 0, 'a' ] ] [ 4, 5, 3, 4, 5 ] [ 1, 2, 3 ] [ 3, 1, 2 ] [ 2, 1, 3 ] [ 9, 1, 2 ] 6\n[ 'x', 'y' ] [ 'aa', 'bb' ] true true 1,2,3 [ 1, 'z' ]\n3 -2 3 3 0 0 0 1 1 31 -5 5.5 -1 5 0.7071067811865476 1.4426950408889634\n" ) && ok;
	ok = js_gives ( texts.get ( ), "c 98 Hi \xe2\x98\x83 a\\tb1 abc1 ll -1 1 -1\n1234.57 0.00012 1.2e+5 1.23e+4 0e+0 1.5e+0 -1.5e-4 11111111 1,234,567.891 5\ntrue 9007199254740991 false false false 42 0  false string\n" ) && ok;
	ok = js_gives ( objects.get ( ), "hi ann true true [ 'shown' ] 42 10 {\"shown\":5} { shown: 5 } [ 'secret', 'shown', 'twice' ]\n{ value: 42, writable: false, enumerable: false, configurable: false } { value: 1, writable: true, enumerable: true, configurable: true }\n{ a: 1, list: [ 1, 2 ] } true { a: 5 } true true true false true { k: 1 } {\"odd\":[1,3],\"even\":[2]}\n[object Array] [object Null] true [ 2, 3 ] true\nTypeError Cannot add property 1, object is not extensible\n" ) && ok;
	ok = js_gives ( functions.get ( ), "Hey Bo! 5 function true { a: [ 10, 20 ] } {\"b\":{\"c\":2}} {\"b\":\"x\"}\n" ) && ok;
	base::writer errors;
	base::writer closing;
	base::writer services;

	errors.add ( "const e = new Error('boom', { cause: 'root' });\ne.code = 42;\ntry { throw e; } catch (c) { console.log(c === e, c.code, c.cause, c.message, e); }\nconst t = new TypeError('bad');\nt.message = 'changed';\n" );
	errors.add ( "console.log(String(t), Object.keys(e), typeof Error.captureStackTrace);\nfunction* h() { try { yield 1; } catch (x) { console.log('never'); } finally { yield 'from finally'; } }\nconst it = h();\nit.next();\nconsole.log(it.return(5), it.next());" );
	closing.add ( "function* g(tag) { try { yield 1; yield 2; } finally { console.log('cleanup', tag); } }\nfor (const v of g('break')) { if (v === 1) break; }\nouter: for (const a of g('outer')) { for (const b of g('inner')) { continue outer; } }\n" );
	closing.add ( "function find() { for (const v of g('return')) { if (v === 2) return v; } }\nconsole.log('found', find());\nconst custom = { [Symbol.iterator]() { let n = 0; return { next: () => ({ value: n++, done: false }), return() { console.log('custom closed'); return { done: true }; } }; } };\n" );
	closing.add ( "for (const v of custom) { if (v > 1) break; }\nconst [first] = g('destructure');\nconsole.log('first', first, typeof g('x').return);" );
	services.add ( "const wm = new WeakMap();\nconst key = {};\nwm.set(key, 'v');\nconsole.log(wm.get(key), wm.has({}), wm, new WeakSet([key]).has(key), new WeakRef(key).deref() === key);\n" );
	services.add ( "const original = { a: [1, { b: 2 }], d: new Date(0), m: new Map([['k', 1]]) };\noriginal.self = original;\nconst cloned = structuredClone(original);\nconsole.log(cloned.a[1].b, cloned.a !== original.a, cloned.self === cloned, cloned.d.getTime(), cloned.m.get('k'));\n" );
	services.add ( "console.log(encodeURIComponent('a b&c/\xc3\xa9'), encodeURI('http://x.com/a b?q=1#h'), decodeURIComponent('a%20b%26%C3%A9'), decodeURI('%3Fa%20b'), escape('a b+\xc3\xa9'), unescape('%u00e9%20x'), btoa('hello'), atob(' aGk '));\n" );
	services.add ( "console.log('sync');\nsetTimeout(() => console.log('timeout 10'), 10);\nconst iv = setInterval(() => console.log('interval'), 3);\nsetTimeout(() => { clearInterval(iv); console.log('cleared'); }, 8);\nsetTimeout((a, b) => console.log('args', a, b), 1, 'x', 'y');\nPromise.resolve().then(() => console.log('micro'));" );
	ok = js_gives ( errors.get ( ), "true 42 root boom Error: boom { [cause]: 'root', code: 42 }\nTypeError: changed [ 'code' ] function\n{ value: 'from finally', done: false } { value: 5, done: true }\n" ) && ok;
	ok = js_gives ( closing.get ( ), "cleanup break\ncleanup inner\ncleanup inner\ncleanup outer\ncleanup return\nfound 2\ncustom closed\ncleanup destructure\nfirst 1 function\n" ) && ok;
	ok = js_gives ( services.get ( ), "v false WeakMap { <items unknown> } true true\n2 true true 0 1\na%20b%26c%2F%C3%A9 http://x.com/a%20b?q=1#h a b&\xc3\xa9 %3Fa b a%20b+%E9 \xc3\xa9 x aGVsbG8= hi\nsync\nmicro\nargs x y\ninterval\ninterval\ncleared\ntimeout 10\n" ) && ok;
	ok = js_fails_with ( "decodeURIComponent('%E0%A4%A');", "URIError: URI malformed" ) && ok;
	ok = js_fails_with ( "structuredClone(() => 1);", "DataCloneError" ) && ok;
	ok = js_fails_with ( "new WeakMap().set(1, 2);", "TypeError: Invalid value used as weak map key" ) && ok;
	ok = js_fails_with ( "new Array(-1);", "RangeError: Invalid array length" ) && ok;
	ok = js_fails_with ( "(1).toPrecision(0);", "RangeError: toPrecision() argument must be between 1 and 100" ) && ok;
	ok = js_fails_with ( "String.fromCodePoint(-1);", "RangeError: Invalid code point -1" ) && ok;

	return ok;
}

bool proof::javascript_runs_symbols_and_private_members ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer symbols;
	base::writer iterators;
	base::writer classes;

	symbols.add ( "const tag = Symbol('tag');\nconst other = Symbol('tag');\nconsole.log(typeof tag, tag === other, tag.description, String(tag), tag.toString(), Symbol().description, String(Symbol()));\n" );
	symbols.add ( "const o = { visible: 1, [tag]: 'hidden' };\nconsole.log(o[tag], Object.keys(o), JSON.stringify(o), o, tag in o, { ...o }[tag]);\n" );
	symbols.add ( "console.log(Symbol.for('app') === Symbol.for('app'), Symbol.keyFor(Symbol.for('app')), Symbol.keyFor(tag), Symbol.iterator.toString());\ntry { console.log('x' + tag); } catch (e) { console.log(e.name, e.message); }" );
	iterators.add ( "class Range {\n  constructor(from, to) { this.from = from; this.to = to; }\n  *[Symbol.iterator]() { for (let i = this.from; i <= this.to; i++) yield i; }\n}\nconsole.log([...new Range(1, 4)], Array.from(new Range(2, 3)));\n" );
	iterators.add ( "const countdown = { [Symbol.iterator]() { let n = 3; return { next: () => n > 0 ? { value: n--, done: false } : { value: undefined, done: true } }; } };\nfor (const n of countdown) console.log('count', n);\nconsole.log([...countdown].join());\n" );
	iterators.add ( "const forever = { [Symbol.iterator]() { let n = 0; return { next() { return { value: n++, done: false }; } }; } };\nfor (const n of forever) { if (n > 2) break; console.log('forever', n); }\n" );
	iterators.add ( "const it = [10, 20][Symbol.iterator]();\nconsole.log(it.next(), it.next(), it.next(), it);\nconst m = new Map([['a', 1], ['b', 2]]);\nconsole.log(m.keys().next().value, [...m.values()], m.entries(), new Set([1, 2]).values());\n" );
	iterators.add ( "class Even { static [Symbol.hasInstance](n) { return n % 2 === 0; } }\nconst money = { [Symbol.toPrimitive](hint) { return hint === 'string' ? '$5' : 5; } };\nconsole.log(2 instanceof Even, 3 instanceof Even, `${money}`, money + 1, money * 2);\n" );
	iterators.add ( "const caller = { name: 'caller', run() { return this.name; } };\nconst key = 'run';\nconsole.log(caller[key](), caller['run']?.(), caller['missing']?.());\nasync function main() { for await (const v of new Range(1, 2)) console.log('await', v); }\nmain();" );
	classes.add ( "class Counter {\n  #count = 0;\n  static #made = 0;\n  static total = 0;\n  constructor() { Counter.#made++; }\n  #bump(by) { this.#count += by; return this; }\n  add(by) { return this.#bump(by); }\n  get value() { return this.#count; }\n" );
	classes.add ( "  static get made() { return Counter.#made; }\n  static has(x) { return #count in x; }\n  static { Counter.total = 100; this.ready = true; }\n}\nconst c = new Counter().add(2).add(3);\nnew Counter();\n" );
	classes.add ( "console.log(c.value, Counter.made, Counter.total, Counter.ready, Counter.has(c), Counter.has({}), c, JSON.stringify(c), Object.keys(c));\n" );
	classes.add ( "class Base { hello() { return 'base ' + this.name; } }\nconst Named = class extends Base { constructor() { super(); this.name = 'named'; } hello() { return super.hello() + '!'; } };\nconst Made = class { static { this.flag = 'set'; } };\nconsole.log(new Named().hello(), new Named() instanceof Base, Made.flag);" );
	ok = js_gives ( symbols.get ( ), "symbol false tag Symbol(tag) Symbol(tag) undefined Symbol()\nhidden [ 'visible' ] {\"visible\":1} { visible: 1, [Symbol(tag)]: 'hidden' } true hidden\ntrue app undefined Symbol(Symbol.iterator)\nTypeError Cannot convert a Symbol value to a string\n" ) && ok;
	ok = js_gives ( iterators.get ( ), "[ 1, 2, 3, 4 ] [ 2, 3 ]\ncount 3\ncount 2\ncount 1\n3,2,1\nforever 0\nforever 1\nforever 2\n{ value: 10, done: false } { value: 20, done: false } { value: undefined, done: true } Object [Array Iterator] {}\na [ 1, 2 ] [Map Entries] { [ 'a', 1 ], [ 'b', 2 ] } [Set Iterator] { 1, 2 }\ntrue false $5 6 10\ncaller caller undefined\nawait 1\nawait 2\n" ) && ok;
	ok = js_gives ( classes.get ( ), "5 2 100 true true false Counter {} {} []\nbase named! true set\n" ) && ok;
	ok = js_fails_with ( "new Symbol('x');", "TypeError: Symbol is not a constructor" ) && ok;
	ok = js_fails_with ( "for (const x of { next() { return { done: true }; } }) {}", "TypeError: object is not iterable" ) && ok;
	ok = js_fails_with ( "console.log(#secret);", "SyntaxError: Private field must be declared in an enclosing class" ) && ok;

	return ok;
}

bool proof::javascript_runs_async ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer order;
	base::writer combinators;
	base::writer streams;
	base::writer errors;

	order.add ( "async function async1() { console.log('async1 start'); await async2(); console.log('async1 end'); }\nasync function async2() { console.log('async2'); }\nconsole.log('script start');\nasync1();\nnew Promise((resolve) => { console.log('promise1'); resolve(); }).then(() => console.log('promise2'));\nconsole.log('script end');\n" );
	order.add ( "async function f() { return Promise.resolve(1); }\nf().then(() => console.log('f'));\nPromise.resolve().then(() => console.log('a')).then(() => console.log('b')).then(() => console.log('c'));\nqueueMicrotask(() => console.log('micro'));" );
	combinators.add ( "const wait = (value, fail) => new Promise((resolve, reject) => queueMicrotask(() => fail ? reject(new Error(value)) : resolve(value)));\nasync function add(a, b) { const x = await wait(a); const y = await wait(b); return x + y; }\n" );
	combinators.add ( "async function guarded() {\n  try { await wait('nope', true); return 'unreached'; }\n  catch (e) { return 'caught ' + e.message; }\n  finally { console.log('finally'); }\n}\nconst double = async (n) => (await wait(n)) * 2;\nclass Box { constructor(v) { this.v = v; } async get() { return await wait(this.v); } }\n" );
	combinators.add ( "console.log('start');\nadd(2, 3).then((v) => console.log('sum', v));\nguarded().then((v) => console.log(v));\ndouble(21).then((v) => console.log('double', v));\nnew Box('boxed').get().then((v) => console.log(v));\n" );
	combinators.add ( "Promise.all([wait(1), wait(2), 3]).then((v) => console.log('all', JSON.stringify(v)));\nPromise.allSettled([wait('ok'), wait('bad', true)]).then((r) => console.log('settled', r.map((x) => x.status).join(',')));\nPromise.race([wait('first'), new Promise(() => {})]).then((v) => console.log('race', v));\n" );
	combinators.add ( "Promise.reject(new Error('late')).catch((e) => console.log('rejected', e.message)).finally(() => console.log('done'));\nPromise.any([Promise.reject(1), Promise.reject(2)]).catch((e) => console.log(e.name, e instanceof Error, e.errors, e.message));\nconst w = Promise.withResolvers();\nw.promise.then((v) => console.log('with', v));\nw.resolve(9);\nconsole.log('end of script', Promise.resolve(4), new Promise(() => {}));" );
	streams.add ( "const pause = (v) => new Promise((resolve) => queueMicrotask(() => resolve(v)));\nasync function* counter(limit) {\n  for (let i = 1; i <= limit; i++) yield await pause(i * 10);\n  return 'end';\n}\nasync function* outer() { yield 'first'; const r = yield* counter(2); yield 'inner ' + r; }\nfunction* plain() { yield 1; yield 2; }\n" );
	streams.add ( "async function main() {\n  const seen = [];\n  for await (const n of counter(3)) seen.push(n);\n  for await (const s of outer()) seen.push(s);\n  for await (const x of [pause('a'), 'b']) seen.push(x);\n  for await (const y of plain()) seen.push(y);\n  for await (const n of counter(10)) { if (n > 20) break; seen.push('until ' + n); }\n  console.log(seen.join(' | '));\n" );
	streams.add ( "  const g = counter(5);\n  console.log(await g.next(), await g.return('stop'), await g.next());\n  const many = counter(2);\n  console.log((await Promise.all([many.next(), many.next(), many.next()])).map((r) => r.done ? 'done:' + r.value : r.value).join(' '));\n" );
	streams.add ( "  async function* failing() { yield 1; throw new RangeError('stream broke'); }\n  try { for await (const f of failing()) console.log('f', f); } catch (e) { console.log('caught', e.name, e.message); }\n  const thrown = counter(3);\n  await thrown.next();\n  try { await thrown.throw(new Error('from outside')); } catch (e) { console.log('rethrown', e.message); }\n" );
	streams.add ( "  class Feed { async *items() { yield* ['p', 'q']; } }\n  const obj = { async *gen() { yield await pause('o'); } };\n  for await (const it of new Feed().items()) seen.push(it);\n  for await (const o of obj.gen()) seen.push(o);\n  console.log(seen.slice(-3).join(''), typeof counter, String(counter(1)), counter(1));\n  return 'main done';\n}\nmain().then((v) => console.log(v));" );
	errors.add ( "class NotFound extends Error {\n  constructor(path) { super('missing ' + path); this.name = 'NotFound'; this.path = path; }\n}\nclass Plain extends TypeError {}\nconst a = new NotFound('clip.mov');\nconsole.log(String(a), a instanceof NotFound, a instanceof Error, a instanceof TypeError, a.path, typeof a.stack);\n" );
	errors.add ( "const b = new Plain('bad kind');\nconsole.log(b.name, b.message, b instanceof TypeError, b instanceof RangeError, a, [b]);\ntry { throw new NotFound('x.wav'); } catch (e) { console.log('caught', e.name, e.message, e.path); }\nconsole.log(new Error('wrapped', { cause: a }).message, new Promise((resolve, reject) => reject(a)).catch(() => 0) instanceof Promise);" );
	ok = js_gives ( order.get ( ), "script start\nasync1 start\nasync2\npromise1\nscript end\nasync1 end\npromise2\na\nmicro\nb\nf\nc\n" ) && ok;
	ok = js_gives ( combinators.get ( ), "start\nend of script Promise { 4 } Promise { <pending> }\nrejected late\nwith 9\nfinally\ndone\nAggregateError true [ 1, 2 ] All promises were rejected\ncaught nope\ndouble 42\nboxed\nall [1,2,3]\nsettled fulfilled,rejected\nrace first\nsum 5\n" ) && ok;
	ok = js_gives ( streams.get ( ), "10 | 20 | 30 | first | 10 | 20 | inner end | a | b | 1 | 2 | until 10 | until 20\n{ value: 10, done: false } { value: 'stop', done: true } { value: undefined, done: true }\n10 20 done:end\nf 1\ncaught RangeError stream broke\nrethrown from outside\npqo function [object AsyncGenerator] Object [AsyncGenerator] {}\nmain done\n" ) && ok;
	ok = js_gives ( errors.get ( ), "NotFound: missing clip.mov true true false clip.mov string\nTypeError bad kind true false NotFound: missing clip.mov [ [Plain [TypeError]: bad kind] ]\ncaught NotFound missing x.wav x.wav\nwrapped true\n" ) && ok;
	ok = js_fails_with ( "async function broken() {\n  await null;\n  throw new TypeError('lost value');\n}\nbroken();", "case.js:3:9: Uncaught (in promise) TypeError: lost value" ) && ok;
	ok = js_fails_with ( "Promise.reject('plain');", "Uncaught (in promise) 'plain'" ) && ok;
	ok = js_fails_with ( "function f() { return await 1; }", "SyntaxError: await is only valid in async functions" ) && ok;
	ok = js_fails_with ( "function f() { for await (const x of []) {} }", "SyntaxError: for await is only valid in async functions" ) && ok;
	ok = js_fails_with ( "for (;;) { break nowhere; }", "SyntaxError: Undefined label 'nowhere'" ) && ok;
	ok = js_fails_with ( "const { ...rest } = null;", "TypeError: Cannot destructure 'null' as it is null." ) && ok;

	return ok;
}

bool proof::javascript_runs_programs ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = js_gives ( "console.log(7 / 2, 7 % 3, -7 % 3, 2 ** 10, 0.1 + 0.2, 1 / 3, 1e21, 1 / 0, -1 / 0, 0 / 0, 5 / 2 | 0, -7 >>> 28, 1 << 31)", "3.5 1 -1 1024 0.30000000000000004 0.3333333333333333 1e+21 Infinity -Infinity NaN 2 15 -2147483648\n" ) && ok;
	ok = js_gives ( "console.log(1 == '1', 1 === '1', null == undefined, null === undefined, NaN == NaN, '2' + 3, '6' * '7', true + 1, [] + [], typeof null, typeof undefined, typeof (() => 1))", "true false true false false 23 42 2  object undefined function\n" ) && ok;
	ok = js_gives ( "const s = 'Hello, World';\nconsole.log(s.toUpperCase(), s.indexOf('World'), s.slice(7), s.slice(-5, -1), s[0], s.length, s.split(', '), s.replace('l', 'L'), s.includes('lo'), s.startsWith('He'), s.padStart(14, '*'), s.repeat(2).length)", "HELLO, WORLD 7 World Worl H 12 [ 'Hello', 'World' ] HeLlo, World true true **Hello, World 24\n" ) && ok;
	ok = js_gives ( "const a = [3, 1, 2];\na.push(0);\na.sort();\nconsole.log(a, a.pop(), a.indexOf(2), a.includes(1), a.join('-'), a.reverse(), a.slice(1), a.concat([9], 8), a.length)", "[ 2, 1, 0 ] 3 2 true 0-1-2 [ 2, 1, 0 ] [ 1, 0 ] [ 2, 1, 0, 9, 8 ] 3\n" ) && ok;
	ok = js_gives ( "const n = [1, 2, 3, 4, 5];\nconsole.log(n.map((x) => x * 2), n.filter((x) => x % 2), n.reduce((s, x) => s + x, 0), n.find((x) => x > 3), n.findIndex((x) => x > 3), n.some((x) => x > 4), n.every((x) => x > 0), [[1, 2], [3]].flat(), [10, 9, 1].sort((p, q) => p - q))", "[ 2, 4, 6, 8, 10 ] [ 1, 3, 5 ] 15 4 3 true true [ 1, 2, 3 ] [ 1, 9, 10 ]\n" ) && ok;
	ok = js_gives ( "const o = { b: 2, a: 1 };\no.c = 3;\ndelete o.b;\nconsole.log(o, Object.keys(o), Object.values(o), Object.entries(o), 'a' in o, o.z, { ...o, d: 4 }, JSON.stringify(o))", "{ a: 1, c: 3 } [ 'a', 'c' ] [ 1, 3 ] [ [ 'a', 1 ], [ 'c', 3 ] ] true undefined { a: 1, c: 3, d: 4 } {\"a\":1,\"c\":3}\n" ) && ok;
	ok = js_gives ( "function f(a, b = 2, ...rest) {\n  return [a, b, rest];\n}\nconsole.log(f(1), f(1, 3, 4, 5), f(...[7, 8]), ((x) => x + 1)(1))", "[ 1, 2, [] ] [ 1, 3, [ 4, 5 ] ] [ 7, 8, [] ] 2\n" ) && ok;
	ok = js_gives ( "function make() {\n  let n = 0;\n  return () => ++n;\n}\nconst up = make();\nup();\nconsole.log(up(), make()())", "2 1\n" ) && ok;
	ok = js_gives ( "let t = 0;\nfor (let i = 0, j = 10; i < 3; i++, j--) t += j;\nconst fs = [];\nfor (let i = 0; i < 3; i++) fs.push(() => i);\nconsole.log(t, (1, 2, 3), fs.map((f) => f()).join());\nlet n = 0;\nouter: while (true) {\n  n++;\n  for (;;) {\n    if (n > 2) break outer;\n    continue outer;\n  }\n}\nfound: {\n  if (n) break found;\n  n = -1;\n}\nlet k = 0;\nagain: do { k++; if (k < 3) continue again; break again; } while (true);\nconsole.log(n, k);", "27 3 0,1,2\n3 3\n" ) && ok;
	ok = js_gives ( "const o = { f() { return 1; }, deep: { list: [{ c: 7 }] } };\nconsole.log(o.g?.(), o.f?.(), o.x?.y.z.w, null?.a.b, o?.deep?.list?.[0]?.c, o.deep.list[3]?.c.d);\nfunction f(a, b = 2) { return [arguments.length, arguments[0], [...arguments].join('-')]; }\nconst g = function () { return (() => arguments[1])(); };\nconsole.log(f(1), f(1, 5, 9), g(3, 4));\nfunction h() {\n  if (true) { var x = 5; }\n  for (var i = 0; i < 2; i++) {}\n  var x;\n  return [x, i, typeof y, (function () { return z; var z = 3; })()];\n  var y;\n}\nconsole.log(h());", "undefined 1 undefined undefined 7 undefined\n[ 1, 1, '1' ] [ 3, 1, '1-5-9' ] 4\n[ 5, 2, 'undefined', undefined ]\n" ) && ok;
	ok = js_gives ( "const { a, b: { c, ...inner }, ...rest } = { a: 1, b: { c: 2, d: 3, e: 4 }, f: 5 };\nlet p, q;\n({ p, ...q } = { p: 1, r: 2 });\nconsole.log(a, c, inner, rest, p, q);\nconst fmt = { sep: '/', join(s, ...v) { return s.raw.join(this.sep) + ' ' + s.join('|') + ' ' + v.join(); } };\nconsole.log(fmt.join`a\\n${1}b${2}`);\nfunction F() { return new.target === F ? 'new' : 'call'; }\nglobalThis.answer = 42;\nconsole.log(F(), new F() instanceof F, answer, globalThis.Math === Math, '\\101\\x42\\u0043\\d', 'a\\\nb');", "1 2 { d: 3, e: 4 } { f: 5 } 1 { r: 2 }\na\\n/b/ a\n|b| 1,2\ncall true 42 true ABCd ab\n" ) && ok;
	ok = js_gives ( "function outer() {\n  const step = (n) => n > 0 ? step(n - 1) : 'done';\n  let again = function () { return again === undefined ? 'lost' : 'kept'; };\n  return () => step(2) + ' ' + again();\n}\nconsole.log(outer()())", "done kept\n" ) && ok;
	ok = js_gives ( "function outer() {\n  const first = () => second() + 1;\n  const second = () => 41;\n  { const later = () => inner; const inner = 'block'; console.log(later()); }\n  return first();\n}\nconsole.log(outer());", "block\n42\n" ) && ok;
	ok = js_gives ( "const [p, [q, r]] = [1, [2, 3]];\nconst { x, y: { z } } = { x: 4, y: { z: 5 } };\nlet m = 1, k = 2;\n[m, k] = [k, m];\nconsole.log(p, q, r, x, z, m, k)", "1 2 3 4 5 2 1\n" ) && ok;
	ok = js_gives ( "let t = 0;\nfor (let i = 0; i < 10; i++) {\n  if (i === 3) continue;\n  if (i === 8) break;\n  t += i;\n}\nlet w = 0;\ndo { w++; } while (w < 3);\nwhile (t > 20) t -= 7;\nconsole.log(t, w)", "18 3\n" ) && ok;
	ok = js_gives ( "for (const v of ['a', 'b']) console.log(v);\nfor (const key in { p: 1, q: 2 }) console.log(key);\nfor (const [i, v] of [[0, 'x']]) console.log(i, v);", "a\nb\np\nq\n0 x\n" ) && ok;
	ok = js_gives ( "const log = [];\nfor (const v of [1, 0, 'x']) {\n  try {\n    if (v === 0) throw new RangeError('zero');\n    if (typeof v === 'string') null.f;\n    log.push(10 / v);\n  } catch (e) {\n    log.push(e.name + ': ' + e.message);\n  } finally {\n    log.push('end');\n  }\n}\nconsole.log(log)", "[\n  10,\n  'end',\n  'RangeError: zero',\n  'end',\n  \"TypeError: Cannot read properties of null (reading 'f')\",\n  'end'\n]\n" ) && ok;
	ok = js_gives ( "class Animal {\n  constructor(name) { this.name = name; }\n  speak() { return `${this.name} makes a sound`; }\n  get loud() { return this.name.toUpperCase(); }\n  static create(name) { return new this(name); }\n}\nclass Dog extends Animal {\n  speak() { return super.speak() + ' (woof)'; }\n}\nconst d = new Dog('Rex');\nconsole.log(d.speak(), d.loud, d instanceof Animal, d instanceof Dog, Animal.create('Cat').speak())", "Rex makes a sound (woof) REX true true Cat makes a sound\n" ) && ok;
	ok = js_gives ( "class Counter {\n  count = 10;\n  add(n) { this.count += n; return this; }\n}\nconst c = new Counter();\nconsole.log(c.add(1).add(2).count, c)", "13 Counter { count: 13 }\n" ) && ok;
	ok = js_gives ( "const box = { _v: 1, get v() { return this._v * 2; }, set v(n) { this._v = n; } };\nbox.v = 5;\nconsole.log(box.v, box._v)", "10 5\n" ) && ok;
	ok = js_gives ( "let n = null;\nconst o = { a: { b: 0 } };\nconsole.log(n ?\? 'fallback', n?.x, o?.a?.b, o.a.b || 'empty', o.a.b ?\? 'kept', n?.f(), o.missing?.[1])\nlet q;\nq ?\?= 7;\nq ||= 8;\nconsole.log(q)", "fallback undefined 0 empty 0 undefined undefined\n7\n" ) && ok;
	ok = js_gives ( "const name = 'Ann';\nconsole.log(`${name} is ${30 + 1}`, `multi\nline`, `a\\tb`, `nested ${`in ${1 + 1}`}`)", "Ann is 31 multi\nline a\tb nested in 2\n" ) && ok;
	ok = js_gives ( "console.log(Math.max(3, 7, 2), Math.min(), Math.floor(-2.5), Math.round(2.5), Math.round(-2.5), Math.abs(-3), Math.sqrt(16), Math.PI.toFixed(4), (1234.5678).toFixed(2), (255).toString(16), parseInt('42px'), parseFloat('1.5e2'), Number('  12 '), Number(''), String(null))", "7 Infinity -3 3 -2 3 4 3.1416 1234.57 ff 42 150 12 0 null\n" ) && ok;
	ok = js_gives ( "console.log(JSON.parse('{\"a\": [1, 2, {\"b\": null}]}').a[2], JSON.stringify([1, 'two', { three: true }]), JSON.stringify({ a: 1, b: [1, 2] }, null, 2))", "{ b: null } [1,\"two\",{\"three\":true}] {\n  \"a\": 1,\n  \"b\": [\n    1,\n    2\n  ]\n}\n" ) && ok;
	ok = js_gives ( "function grade(n) {\n  switch (true) {\n    case n >= 90: return 'A';\n    case n >= 80: return 'B';\n    default: return 'C';\n  }\n}\nconsole.log(grade(95), grade(85), grade(10), 1 < 2 ? 'yes' : 'no')", "A B C yes\n" ) && ok;
	ok = js_gives ( "let i = 5;\nconsole.log(i++, i, ++i, i--, --i, -i, +'3', !0, ~5, void 0)", "5 6 7 7 5 -5 3 true -6 undefined\n" ) && ok;
	ok = js_gives ( "$.writeln('from extendscript');\nconsole.log([1, [2, [3, [4]]]], { deep: { deeper: { deepest: { gone: 1 } } } }, [undefined, null], ['a'].length)", "from extendscript\n[ 1, [ 2, [ 3, [Array] ] ] ] { deep: { deeper: { deepest: [Object] } } } [ undefined, null ] 1\n" ) && ok;

	return ok;
}

bool proof::javascript_reports_errors ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = js_fails_with ( "null.x", "case.js:1:6: TypeError: Cannot read properties of null (reading 'x')" ) && ok;
	ok = js_fails_with ( "undefinedName + 1", "case.js:1:1: ReferenceError: undefinedName is not defined" ) && ok;
	ok = js_fails_with ( "let a = 5;\na()", "case.js:2:2: TypeError: 5 is not a function" ) && ok;
	ok = js_fails_with ( "const c = 1;\nc = 2", "case.js:2:3: TypeError: Assignment to constant variable." ) && ok;
	ok = js_fails_with ( "throw new TypeError('bad')", "TypeError: bad" ) && ok;
	ok = js_fails_with ( "throw 'plain'", "Uncaught plain" ) && ok;
	ok = js_fails_with ( "function f() { return f(); }\nf()", "RangeError: Maximum call stack size exceeded" ) && ok;
	ok = js_fails_with ( "while (true) {}", "steps and was stopped" ) && ok;
	ok = js_fails_with ( "let x = (1 +", "case.js:1:13: SyntaxError: Unexpected token" ) && ok;
	ok = js_fails_with ( "[1, 2", "SyntaxError: expected ']'" ) && ok;
	ok = js_fails_with ( "const k;", "SyntaxError: Missing initializer in const declaration" ) && ok;
	ok = js_fails_with ( "new 5", "TypeError: 5 is not a constructor" ) && ok;
	ok = js_fails_with ( "undefined.length", "TypeError: Cannot read properties of undefined (reading 'length')" ) && ok;
	ok = js_fails_with ( "({}).a.b", "TypeError: Cannot read properties of undefined (reading 'b')" ) && ok;
	ok = js_fails_with ( "JSON.parse('{bad')", "SyntaxError" ) && ok;
	ok = js_fails_with ( "x = /a(b/", "SyntaxError: Invalid regular expression: /a(b/: Unterminated group" ) && ok;
	ok = js_fails_with ( "function outer() { inner(); }\nfunction inner() { throw new RangeError('deep'); }\nouter()", "case.js:2:20: RangeError: deep\n  called from outer at case.js:1\n  called from (script) at case.js:3" ) && ok;
	ok = js_fails_with ( "slate.layer_remove({ layer: 'nothing here' })", "layer_remove:" ) && ok;
	ok = js_fails_with ( "app.project.items.addComp('A', 100, 100, 1, 1, 10).layers.addSolid([0, 0, 0], 'S').property('Bogus')", "(ae):" ) && ok;
	ok = js_fails_with ( "const big = [];\nfor (let i = 0; i < 1000; i++) big.push(i);\nconsole.log(big);\nnull.x", "case.js:4:6:" ) && ok;
	ok = js_gives ( "const nums = [];\nfor (let i = 0; i < 26; i++) nums.push(i * 7);\nconsole.log(nums);\nconsole.log(['apple', 'banana', 'cherry', 'date', 'elderberry', 'fig', 'grape']);", "[\n    0,   7,  14,  21,  28,  35,  42,\n   49,  56,  63,  70,  77,  84,  91,\n   98, 105, 112, 119, 126, 133, 140,\n  147, 154, 161, 168, 175\n]\n[ 'apple', 'banana', 'cherry', 'date', 'elderberry', 'fig', 'grape' ]\n" ) && ok;

	return ok;
}

bool proof::javascript_drives_the_ae_model ( ) {
	comp::project_reset ( );

	const char* source = "app.beginUndoGroup('Build');\nconst comp = app.project.items.addComp('Model', 640, 360, 1, 4, 25);\nconst solid = comp.layers.addSolid([1, 0.5, 0], 'Back', 640, 360);\nconst text = comp.layers.addText('Hello');\ntext.property('Position').setValue([320, 100]);\ntext.transform.opacity.setValueAtTime(0, 0);\ntext.transform.opacity.setValueAtTime(1, 100);\nsolid.name = 'Backdrop';\napp.endUndoGroup();\nconsole.log(comp.name, comp.width, comp.height, comp.duration, comp.frameRate, comp.numLayers, app.project.numItems);\nconsole.log(comp.layer(1).name, comp.layer(2).name, comp.layer('Backdrop').index, text.position.value, text.opacity.valueAtTime(0.5), text.opacity.numKeys);\nconsole.log(app.project.activeItem.name, app.project.item(1).name, comp.layer('missing'));";
	const char* expected = "Model 640 360 4 25 2 1\nHello Backdrop 2 [ 320, 100, 0 ] 50 2\nModel Model null\n";
	bool ran = js_gives ( source, expected );
	bool one_step = comp::history_now.past.count ( ) == 1;

	if ( !one_step )
		host::print ( "the javascript run did not make exactly one undo step\n" );

	comp::project_reset ( );

	return ran && one_step;
}

bool proof::javascript_drives_the_whole_ae_model ( ) {
	base::writer folder;
	base::writer source;

	comp::project_reset ( );
	output::queue_reset ( );
	temp_path ( "slate_ae_model", folder );
	source.add ( "const dir = '" );

	for ( const char* at = folder.get ( ); *at; at++ )
		source.letter ( *at == '\\' ? '/' : *at );

	source.add ( "';\nconst folder = new Folder(dir);\nfolder.create();\nconst note = new File(folder.fsName + '/note.txt');\nnote.open('w');\nnote.writeln('first');\nnote.write('second');\nnote.close();\nnote.open('r');\nconst lines = [note.readln(), note.readln(), note.eof];\nnote.close();\n" );
	source.add ( "console.log(folder.exists, note.exists, File(note.fsName).length, note.name, lines, folder.getFiles('*.txt').map((f) => f.name), note instanceof File);\n" );
	source.add ( "const comp = app.project.items.addComp('Main', 320, 180, 1, 2, 30);\nconst back = comp.layers.addSolid([0, 0.5, 1], 'Back', 320, 180);\nslate.render_frame({ comp: 'Main', path: folder.fsName + '/dot.png' });\nconst picture = app.project.importFile(new ImportOptions(new File(folder.fsName + '/dot.png')));\n" );
	source.add ( "console.log(picture.name, picture.width, picture.height, picture.typeName, picture instanceof FootageItem, picture.mainSource.isStill, app.project.numItems, app.project.items[1].name, app.project.item(2).file.name);\n" );
	source.add ( "const placed = comp.layers.add(picture);\nplaced.name = 'Placed';\nconsole.log(placed.index, placed.source.name, comp.layer('Placed').hasVideo, comp.numLayers);\n" );
	source.add ( "const blur = back.property('Effects').addProperty('ADBE Gaussian Blur 2');\nblur.property('Blurriness').setValue(12);\nconst slider = back.Effects.addProperty('Slider Control');\nslider.property('Slider').setValueAtTime(0, 0);\nslider.property('Slider').setValueAtTime(1, 10);\nslider.enabled = false;\n" );
	source.add ( "console.log(back.Effects.numProperties, blur.name, blur.matchName, blur.property('Blurriness').value, slider.property(1).valueAtTime(0.5), slider.enabled, back.effect('Slider Control').propertyIndex);\n" );
	source.add ( "const box = back.Masks.addProperty('Mask');\nbox.name = 'Box';\nbox.maskMode = MaskMode.SUBTRACT;\nbox.inverted = true;\nbox.maskFeather.setValue(6);\nconst shape = new Shape();\nshape.vertices = [[10, 10], [110, 10], [60, 90]];\nbox.maskShape.setValue(shape);\nconst read = back.mask('Box').maskShape.value;\n" );
	source.add ( "console.log(back.Masks.numProperties, box.name, box.maskMode === MaskMode.SUBTRACT, box.inverted, box.maskFeather.value, read.vertices.length, read.vertices[2], read.closed);\n" );
	source.add ( "const title = comp.layers.addText('Hello');\nconst doc = title.sourceText.value;\ndoc.text = 'Hi there';\ndoc.fontSize = 48;\ndoc.fillColor = [1, 0, 0];\ndoc.justification = ParagraphJustification.LEFT_JUSTIFY;\ndoc.fauxBold = true;\ntitle.property('Source Text').setValue(doc);\nconst again = title.text.sourceText.value;\n" );
	source.add ( "console.log(title.name, again.text, again.fontSize, again.fillColor, again.justification === ParagraphJustification.LEFT_JUSTIFY, again.fauxBold, again instanceof TextDocument);\n" );
	source.add ( "const fade = title.transform.opacity;\nfade.setValueAtTime(0, 0);\nfade.setValueAtTime(1, 100);\nfade.setInterpolationTypeAtKey(2, KeyframeInterpolationType.HOLD);\ntitle.position.expression = '[160, 90 + time * 10]';\n" );
	source.add ( "console.log(fade.numKeys, fade.keyTime(2), fade.keyValue(2), fade.keyOutInterpolationType(2) === KeyframeInterpolationType.HOLD, fade.nearestKeyIndex(0.9), title.position.expressionEnabled, title.position.valueAtTime(1), title.position.expressionError === '');\n" );
	source.add ( "title.enabled = false;\ntitle.shy = true;\ntitle.label = 3;\ntitle.inPoint = 0.5;\ntitle.outPoint = 1.5;\ntitle.blendingMode = BlendingMode.SCREEN;\ntitle.threeDLayer = true;\ntitle.parent = back;\n" );
	source.add ( "console.log(title.enabled, title.shy, title.label, title.inPoint, title.outPoint, title.blendingMode, title.threeDLayer, title.parent.name);\n" );
	source.add ( "title.moveToEnd();\nconst copy = back.duplicate();\nconsole.log(comp.layers.length, comp.layer(comp.numLayers).name, copy.name, copy.index, comp.layers[1].name, copy.Effects.numProperties);\ncopy.remove();\nconsole.log(comp.numLayers);\n" );
	source.add ( "comp.name = 'Final';\ncomp.duration = 3;\ncomp.frameRate = 25;\ncomp.bgColor = [0.5, 0, 0];\ncomp.workAreaStart = 0.5;\ncomp.workAreaDuration = 1;\ncomp.time = 0.4;\n" );
	source.add ( "console.log(comp.name, comp.duration, comp.frameRate, comp.frameDuration, comp.bgColor.map((v) => v.toFixed(2)), comp.workAreaStart, comp.workAreaDuration, comp.time, comp.layer(1).containingComp.name);\n" );
	source.add ( "comp.markerProperty.setValueAtTime(1, new MarkerValue('Beat'));\ncomp.markerProperty.setValueAtTime(2, new MarkerValue('Drop'));\nconsole.log(comp.markerProperty.numKeys, comp.markerProperty.keyTime(2), comp.markerProperty.keyValue(1).comment, comp.markerProperty.nearestKeyIndex(1.8));\ncomp.markerProperty.removeKey(1);\nconsole.log(comp.markerProperty.numKeys);\n" );
	source.add ( "const job = app.project.renderQueue.items.add(comp);\njob.outputModule(1).file = new File(folder.fsName + '/out.gif');\nconsole.log(app.project.renderQueue.numItems, job.status === RQItemStatus.QUEUED, job.outputModule(1).file.name, job.comp.name);\n" );
	source.add ( "app.project.renderQueue.render();\nconsole.log(job.status === RQItemStatus.DONE, new File(folder.fsName + '/out.gif').exists);\nconsole.log([note, new File(folder.fsName + '/dot.png'), new File(folder.fsName + '/out.gif')].map((f) => f.remove()));" );

	const char* expected = "true true 12 note.txt [ 'first', 'second', true ] [ 'note.txt' ] true\ndot.png 320 180 Footage true true 2 Main dot.png\n1 dot.png true 2\n2 Gaussian blur gaussian_blur 12 5 false 2\n1 Box true true 6 3 [ 60, 90 ] true\nHello Hi there 48 [ 1, 0, 0 ] true true true\n2 1 100 true 2 true [ 160, 100, 0 ] true\nfalse true 3 0.5 1.5 screen true Back\n4 Hello Back 2 2 Placed 2\n3\nFinal 3 25 0.04 [ '0.50', '0.00', '0.00' ] 0.5 1 0.4 Final\n2 2 Beat 2\n1\n1 true out.gif Final\ntrue true\n[ true, true, true ]\n";
	bool ran = js_gives ( source.get ( ), expected );

	comp::project_reset ( );
	output::queue_reset ( );

	bool foldered = js_fails_with ( "app.project.items.addFolder('Bin')", "no folders yet" );
	bool marked = js_fails_with ( "const c = app.project.items.addComp('C', 64, 64, 1, 1, 10);\nc.layers.addSolid([1, 1, 1], 'S').marker", "markers on compositions" );
	bool waiting = js_fails_with ( "const c = app.project.items.addComp('D', 64, 64, 1, 1, 10);\nconst item = app.project.renderQueue.items.add(c);\nconsole.log(item.status === RQItemStatus.NEEDS_OUTPUT ? 'needs' : 'set');\napp.project.renderQueue.render()", "has no output file yet" );

	comp::project_reset ( );
	output::queue_reset ( );

	return ran && foldered && marked && waiting;
}