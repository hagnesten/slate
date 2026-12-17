#include "proof/python_proof/python_proof.h"
#include "script/runner/runner.h"
#include "comp/project/project.h"
#include "comp/compose/compose.h"
#include "host/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"

bool proof::py_gives ( const char* source, const char* expected ) {
	script::run_report report;
	bool ran = script::run_source ( script::language::PYTHON, source, "case.py", 0, report );
	bool same = ran && base::equal ( report.output.size ( ) ? report.output.get ( ) : "", expected );

	if ( !same ) {
		base::writer said;

		said.add ( "python case failed:\n" ).add ( source ).add ( "\nexpected:\n" ).add ( expected ).add ( "got:\n" ).add ( report.output.size ( ) ? report.output.get ( ) : "" ).add ( report.error.size ( ) ? report.error.get ( ) : "" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	return same;
}

bool proof::py_fails_with ( const char* source, const char* part ) {
	script::run_report report;
	bool ran = script::run_source ( script::language::PYTHON, source, "case.py", 100000, report );
	bool found = !ran && base::find ( report.error.size ( ) ? report.error.get ( ) : "", part ) >= 0;

	if ( !found ) {
		base::writer said;

		said.add ( "python error case failed:\n" ).add ( source ).add ( "\nexpected an error with: " ).add ( part ).add ( "\ngot: " ).add ( report.error.size ( ) ? report.error.get ( ) : "(no error)" ).add ( "\n" );
		host::print ( said.get ( ) );
	}

	return found;
}

bool proof::python_runs_programs ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = py_gives ( "print(7 / 2, 7 // 2, -7 // 2, -7 % 3, 7.5 // 2, -7.5 % 2, 2 ** 10, 2 ** -2, divmod(-7, 2))", "3.5 3 -4 2 3.0 0.5 1024 0.25 (-4, 1)\n" ) && ok;
	ok = py_gives ( "print(True + 1, 1 == 1.0, [1, 2] < [1, 3], 'a' < 'b', 3 > 2 > 1, 1 < 2 > 3, not 0, None or 'x', 0 and 1)", "2 True True True True False True x 0\n" ) && ok;
	ok = py_gives ( "s = 'Hello, World'\nprint(s.upper(), s.lower(), s.find('World'), s[7:], s[-5:-1], s[0], len(s), s.count('l'), s.replace('l', 'L', 2), s.startswith(('He', 'x')))", "HELLO, WORLD hello, world 7 World Worl H 12 3 HeLLo, World True\n" ) && ok;
	ok = py_gives ( "print('a,b,,c'.split(','), '  pad '.strip(), ' x  y '.split(), '-'.join(['a', 'b']), 'ab'.zfill(5))", "['a', 'b', '', 'c'] pad ['x', 'y'] a-b 000ab\n" ) && ok;
	ok = py_gives ( "l = [3, 1, 2]\nl.append(0)\nl.sort()\nprint(l, l.pop(), l.index(2), l.count(1))\nl.insert(0, 9)\nl.remove(1)\nprint(l, l[::-1], l[1:], sorted([3, 1, 2], reverse=True))", "[0, 1, 2] 3 2 1\n[9, 0, 2] [2, 0, 9] [0, 2] [3, 2, 1]\n" ) && ok;
	ok = py_gives ( "d = {'b': 2, 'a': 1}\nd['c'] = 3\ndel d['b']\nprint(d, list(d), list(d.keys()), list(d.values()), d.get('z'), d.pop('a'), d, 'c' in d, len(d))", "{'c': 3} ['a', 'c'] ['a', 'c'] [1, 3] None 1 {'c': 3} True 1\n" ) && ok;
	ok = py_gives ( "print([x * 2 for x in range(5) if x != 2], {x: x * x for x in range(3)}, [(i, j) for i in range(2) for j in range(2)], sum(x for x in range(5)))", "[0, 2, 6, 8] {0: 0, 1: 1, 2: 4} [(0, 0), (0, 1), (1, 0), (1, 1)] 10\n" ) && ok;
	ok = py_gives ( "def f(a, b=2, c=3):\n    return a + b * c\nprint(f(1), f(1, 3), f(1, c=10), f(c=1, a=0, b=5))", "7 10 21 5\n" ) && ok;
	ok = py_gives ( "def make():\n    n = 0\n    def up():\n        nonlocal n\n        n += 1\n        return n\n    return up\nu = make()\nu()\nprint(u(), make()())", "2 1\n" ) && ok;
	ok = py_gives ( "print(list(map(lambda x: x + 1, [1, 2])), list(filter(None, [0, 1, '', 'a'])), (lambda: 5)(), max([3, 7, 2], key=lambda v: -v))", "[2, 3] [1, 'a'] 5 2\n" ) && ok;
	ok = py_gives ( "a, (b, c) = 1, (2, 3)\nx = y = 4\nprint(a, b, c, x, y, (1,) + (2,), tuple([1, 2]))", "1 2 3 4 4 (1, 2) (1, 2)\n" ) && ok;
	ok = py_gives ( "n = 0\nfor i in range(10):\n    if i == 3:\n        continue\n    if i == 8:\n        break\n    n += i\nwhile n > 20:\n    n -= 7\nprint(n, i)", "18 8\n" ) && ok;
	ok = py_gives ( "log = []\nfor v in [1, 0, 'x']:\n    try:\n        r = 10 / v\n        log.append(r)\n    except ZeroDivisionError:\n        log.append('zero')\n    except TypeError as e:\n        log.append(str(e))\n    else:\n        log.append('ok')\n    finally:\n        log.append('end')\nprint(log)", "[10.0, 'ok', 'end', 'zero', 'end', \"unsupported operand type(s) for /: 'int' and 'str'\", 'end']\n" ) && ok;
	ok = py_gives ( "try:\n    raise ValueError('bad value')\nexcept Exception as e:\n    print('got', e, repr(e), isinstance(e, ValueError), isinstance(e, KeyError), isinstance(e, LookupError))\ntry:\n    {}['k']\nexcept LookupError as e:\n    print(repr(e))", "got bad value ValueError('bad value') True False False\nKeyError('k')\n" ) && ok;
	ok = py_gives ( "n = 3.14159\nprint(f\"{n:.2f} {n:8.3f}|{42:05d}|{'hi':>5}|{'hi':<5}|{7:b} {255:x} {0.5:.0%} {12345.678:,.1f} {n!r}\")", "3.14    3.142|00042|   hi|hi   |111 ff 50% 12,345.7 3.14159\n" ) && ok;
	ok = py_gives ( "print('{0}-{1}-{0}'.format('a', 'b'), '{name} is {age}'.format(name='Ann', age=30), 'x={!r}'.format('y'))", "a-b-a Ann is 30 x='y'\n" ) && ok;
	ok = py_gives ( "import math, json\nprint(math.floor(2.7), math.ceil(2.1), math.sqrt(2) ** 2 == 2, round(2.5), round(3.5), round(2.675, 2), json.loads('{\"a\": [1, 2]}')['a'], json.dumps([1, '\\u00e9']))", "2 3 False 2 4 2.67 [1, 2] [1, \"\\u00e9\"]\n" ) && ok;
	ok = py_gives ( "print(abs(-3), min(4, 2, 8), max('abc'), sorted('cba'), list(reversed([1, 2])), any([0, 1]), all([]), chr(65), ord('a'), len({'a': 1}), int('42'), int(-3.9), float('1.5'), str(10) + '!', bool([]), list(zip([1, 2], 'ab')))", "3 2 c ['a', 'b', 'c'] [2, 1] True True A 97 1 42 -3 1.5 10! False [(1, 'a'), (2, 'b')]\n" ) && ok;
	ok = py_gives ( "count = 0\ndef bump():\n    global count\n    count += 1\nbump(); bump()\nprint(count)", "2\n" ) && ok;
	ok = py_gives ( "def twice(f):\n    def run(x):\n        return f(f(x))\n    return run\n@twice\ndef inc(x):\n    return x + 1\nprint(inc(1))", "3\n" ) && ok;
	ok = py_gives ( "def grade(n):\n    if n >= 90:\n        return 'A'\n    elif n >= 80:\n        return 'B'\n    else:\n        return 'C'\nprint(grade(95), grade(85), grade(10), 'yes' if 1 < 2 < 3 else 'no', None is not None)", "A B C yes False\n" ) && ok;
	ok = py_gives ( "def f():\n    x = 1\n    y = x\n    return y\ndef depth(n):\n    mine = n\n    if n > 0:\n        depth(n - 1)\n    return mine\ny = 'outer'\nprint(f(), depth(3), y)\ntry:\n    print(x)\nexcept NameError as e:\n    print('gone:', e)", "1 3 outer\ngone: name 'x' is not defined\n" ) && ok;
	ok = py_gives ( "rows = [\n    {'day': 'Mon', 'n': 1},\n    {'day': 'Tue', 'n': 2},\n]\ntotal = sum(\n    row['n']\n    for row in rows\n)\nprint(rows[1]['day'], total)", "Tue 3\n" ) && ok;
	ok = py_gives ( "print('a', 'b', sep='-', end='!\\n')\nif __name__ == '__main__':\n    print('main')", "a-b!\nmain\n" ) && ok;
	ok = py_gives ( "try:\n    assert 1 == 2, 'math broke'\nexcept AssertionError as e:\n    print('assert', e)", "assert math broke\n" ) && ok;
	ok = py_gives ( "def outer():\n    total = 0\n    for k, v in {'a': 1, 'b': 2}.items():\n        total += v\n    return total, k\nprint(outer())\ns = '''two\nlines'''\nprint(s, r'\\n', 'it\\'s' \"joined\")", "(3, 'b')\ntwo\nlines \\n it'sjoined\n" ) && ok;

	return ok;
}

bool proof::python_runs_classes ( ) {
	comp::project_reset ( );

	bool ok = true;
	const char* animals = "class Animal:\n    kind = 'animal'\n    def __init__(self, name):\n        self.name = name\n    def speak(self):\n        return f\"{self.name} makes a sound\"\n    def __repr__(self):\n        return f\"Animal({self.name!r})\"\n\nclass Dog(Animal):\n    def __init__(self, name, tricks=None):\n        super().__init__(name)\n        self.tricks = tricks or []\n    def speak(self):\n        return super().speak() + ' (woof)'\n    def __str__(self):\n        return f'Dog {self.name}'\n\nd = Dog('Rex', ['sit'])\nprint(d.speak(), d.kind, d.tricks, isinstance(d, Animal), isinstance(d, Dog), isinstance(Animal('x'), Dog), type(d).__name__)\nprint(d, repr(d), [d], str(Animal('Cat')), f'{d}!', {'pet': d})";

	ok = py_gives ( animals, "Rex makes a sound (woof) animal ['sit'] True True False Dog\nDog Rex Animal('Rex') [Animal('Rex')] Animal('Cat') Dog Rex! {'pet': Animal('Rex')}\n" ) && ok;
	ok = py_gives ( "class Counter:\n    count = 0\n    def __init__(self):\n        Counter.count += 1\n        self.value = 0\n    def add(self, n=1):\n        self.value += n\n        return self\n    @staticmethod\n    def zero():\n        return 0\n    @classmethod\n    def made(cls):\n        return cls.count\n    @property\n    def double(self):\n        return self.value * 2\n\na = Counter()\nb = Counter()\na.add().add(5)\nprint(a.value, a.double, Counter.made(), a.made(), Counter.zero(), b.value, Counter.count, a.count)\nb.count = 10\nprint(Counter.count, b.count, hasattr(a, 'value'), hasattr(a, 'nope'), getattr(a, 'nope', 'fallback'))\nsetattr(a, 'value', 99)\nadd = a.add\nadd(1)\nprint(a.value)", "6 12 2 2 0 0 2 2\n2 10 True False fallback\n100\n" ) && ok;
	ok = py_gives ( "class V:\n    def __init__(self, x, y):\n        self.x, self.y = x, y\n    def __add__(self, other):\n        return V(self.x + other.x, self.y + other.y)\n    def __mul__(self, k):\n        return V(self.x * k, self.y * k)\n    def __rmul__(self, k):\n        return self * k\n    def __eq__(self, other):\n        return self.x == other.x and self.y == other.y\n    def __lt__(self, other):\n        return (self.x, self.y) < (other.x, other.y)\n    def __len__(self):\n        return 2\n    def __getitem__(self, i):\n        return [self.x, self.y][i]\n    def __iter__(self):\n        return [self.x, self.y]\n    def __contains__(self, item):\n        return item == self.x or item == self.y\n    def __repr__(self):\n        return f'V({self.x}, {self.y})'\n\nprint(V(1, 2) + V(3, 4), V(1, 2) * 3, 2 * V(1, 1), V(1, 2) == V(1, 2), V(1, 2) != V(2, 2), sorted([V(2, 1), V(1, 5)]), len(V(0, 0)), V(7, 8)[1], list(V(3, 4)), 4 in V(3, 4), 5 in V(3, 4))\nx, y = V(5, 6)\nfor part in V(9, 10):\n    print(part, end=' ')\nprint(x, y)", "V(4, 6) V(3, 6) V(2, 2) True True [V(1, 5), V(2, 1)] 2 8 [3, 4] True False\n9 10 5 6\n" ) && ok;
	base::writer bases;
	base::writer body;
	base::writer steps;

	bases.add ( "class A:\n    def who(self):\n        return 'A'\n    def hello(self):\n        return 'A.hello'\nclass B(A):\n    def who(self):\n        return 'B>' + super().who()\n" );
	bases.add ( "class C(A):\n    def who(self):\n        return 'C>' + super().who()\n    def hello(self):\n        return 'C.hello'\nclass D(B, C):\n    def who(self):\n        return 'D>' + super().who()\n" );
	bases.add ( "d = D()\nprint(d.who(), d.hello(), isinstance(d, C), isinstance(d, A), issubclass(D, C), issubclass(C, B), issubclass(D, (int, A)))" );
	ok = py_gives ( bases.get ( ), "D>B>C>A C.hello True True True False True\n" ) && ok;
	body.add ( "def register(cls):\n    cls.tag = 'registered'\n    return cls\n@register\nclass Thing:\n    count = 0\n    doubled = count * 2 + 1\n    names = [n for n in ('a', 'b')]\n    if doubled > 0:\n        flag = True\n    else:\n        flag = False\n    for i in range(2):\n        pass\n" );
	body.add ( "    def __init__(self, size=3):\n        self._size = size\n    @property\n    def size(self):\n        return self._size\n    @size.setter\n    def size(self, value):\n        if value < 0:\n            raise ValueError('negative')\n        self._size = value\n" );
	body.add ( "print(Thing.tag, Thing.doubled, Thing.names, Thing.flag, Thing.i)\nt = Thing()\nt.size = 10\nprint(t.size, Thing(4).size)\ntry:\n    t.size = -1\nexcept ValueError as e:\n    print('caught', e)\n" );
	body.add ( "name = 'global'\nclass Scope:\n    name = 'class'\n    def show(self):\n        return name\nprint(Scope().show(), Scope.name)\nclass Base:\n    def greet(self, greeting='hi'):\n        return greeting + ' ' + type(self).__name__\nclass Kid(Base):\n    pass\nprint(Kid().greet(), Kid().greet('yo'), Base.greet(Kid()))" );
	ok = py_gives ( body.get ( ), "registered 1 ['a', 'b'] True 1\n10 4\ncaught negative\nglobal class\nhi Kid yo Kid hi Kid\n" ) && ok;
	steps.add ( "class Countdown:\n    def __init__(self, start):\n        self.now = start\n    def __iter__(self):\n        return self\n    def __next__(self):\n        if self.now <= 0:\n            raise StopIteration\n        self.now -= 1\n        return self.now + 1\n" );
	steps.add ( "print(list(Countdown(3)), [x * 2 for x in Countdown(2)], sum(Countdown(4)))\nfor v in Countdown(2):\n    print('v', v)\nit = Countdown(1)\nprint(next(it), next(it, 'done'))\na, b = Countdown(2)\nprint(a, b)" );
	ok = py_gives ( steps.get ( ), "[3, 2, 1] [4, 2] 10\nv 2\nv 1\n1 done\n2 1\n" ) && ok;
	ok = py_gives ( "class Node:\n    def __init__(self, value, next=None):\n        self.value = value\n        self.next = next\n\nclass Stack:\n    def __init__(self):\n        self.top = None\n        self.size = 0\n    def push(self, value):\n        self.top = Node(value, self.top)\n        self.size += 1\n    def pop(self):\n        node = self.top\n        self.top = node.next\n        self.size -= 1\n        return node.value\n\ns = Stack()\nfor i in range(4):\n    s.push(i * i)\nprint(s.pop(), s.pop(), s.size, s.top.value, Node(1) == Node(1), s == s)\n\nclass Base(object):\n    def hello(self):\n        return 'base ' + self.name()\n    def name(self):\n        return 'b'\nclass Child(Base):\n    def name(self):\n        return 'c'\nprint(Child().hello(), Base().hello())", "9 4 2 1 False True\nbase c base b\n" ) && ok;

	return ok;
}

bool proof::python_runs_standard_modules ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer tools;
	base::writer kinds;

	tools.add ( "import itertools\nfrom itertools import islice, count, permutations, combinations, product, groupby, chain, accumulate, zip_longest\n" );
	tools.add ( "print(list(islice(count(5, 2), 4)), list(islice('abcdefg', 1, 6, 2)), list(itertools.repeat('x', 3)), list(islice(itertools.cycle('ab'), 5)))\n" );
	tools.add ( "print(list(accumulate([1, 2, 3, 4])), list(accumulate([1, 2, 3], lambda a, b: a * b, initial=10)), list(chain('ab', [1, 2])), list(chain.from_iterable(['xy', 'z'])))\n" );
	tools.add ( "print(list(permutations('abc', 2)), list(combinations(range(4), 2)), list(product('ab', repeat=2)), list(itertools.combinations_with_replacement('ab', 2)))\n" );
	tools.add ( "print([(k, list(g)) for k, g in groupby('aaabbc')], list(zip_longest('ab', 'xyz', fillvalue='-')), list(itertools.pairwise([1, 2, 3])), list(itertools.batched('abcde', 2)))\n" );
	tools.add ( "print(list(itertools.takewhile(lambda x: x < 3, [1, 2, 5, 1])), list(itertools.dropwhile(lambda x: x < 3, [1, 2, 5, 1])), list(itertools.filterfalse(lambda x: x % 2, range(6))), list(itertools.compress('abcd', [1, 0, 1, 0])), list(itertools.starmap(pow, [(2, 3), (3, 2)])))\n" );
	tools.add ( "a, b = itertools.tee([1, 2, 3])\nprint(list(a), list(b), len(list(permutations(range(5)))))\nx = [1, 2, 3, 4, 5]\nx[1:3] = [9]\ndel x[::2]\nprint(x)\ndef f():\n    pass\nf.calls = 3\nprint(f.calls, f.__name__, getattr('hi', 'upper')())" );
	ok = py_gives ( tools.get ( ), "[5, 7, 9, 11] ['b', 'd', 'f'] ['x', 'x', 'x'] ['a', 'b', 'a', 'b', 'a']\n[1, 3, 6, 10] [10, 10, 20, 60] ['a', 'b', 1, 2] ['x', 'y', 'z']\n[('a', 'b'), ('a', 'c'), ('b', 'a'), ('b', 'c'), ('c', 'a'), ('c', 'b')] [(0, 1), (0, 2), (0, 3), (1, 2), (1, 3), (2, 3)] [('a', 'a'), ('a', 'b'), ('b', 'a'), ('b', 'b')] [('a', 'a'), ('a', 'b'), ('b', 'b')]\n[('a', ['a', 'a', 'a']), ('b', ['b', 'b']), ('c', ['c'])] [('a', 'x'), ('b', 'y'), ('-', 'z')] [(1, 2), (2, 3)] [('a', 'b'), ('c', 'd'), ('e',)]\n[1, 2] [5, 1] [0, 2, 4] ['a', 'c'] [8, 9]\n[1, 2, 3] [1, 2, 3] 120\n[9, 5]\n3 f HI\n" ) && ok;
	kinds.add ( "from functools import reduce, partial, lru_cache, cmp_to_key, total_ordering, wraps\nimport functools, operator, string\nfrom collections import deque, Counter, defaultdict, OrderedDict, namedtuple, ChainMap\n" );
	kinds.add ( "print(reduce(operator.add, [1, 2, 3, 4]), reduce(lambda a, b: a * b, [1, 2, 3], 10), partial(pow, 2)(5), partial(int, base=2)('101'))\n@lru_cache(maxsize=None)\ndef fib(n):\n    return n if n < 2 else fib(n - 1) + fib(n - 2)\nprint(fib(30), fib.cache_info())\n" );
	kinds.add ( "print(sorted([3, 1, 2], key=cmp_to_key(lambda a, b: b - a)))\n@total_ordering\nclass V:\n    def __init__(self, n):\n        self.n = n\n    def __eq__(self, o):\n        return self.n == o.n\n    def __lt__(self, o):\n        return self.n < o.n\nprint(V(1) <= V(2), V(3) >= V(2), V(1) > V(2))\n" );
	kinds.add ( "def deco(f):\n    @wraps(f)\n    def inner(*a):\n        return f(*a)\n    return inner\n@deco\ndef named():\n    pass\nprint(named.__name__)\nd = deque([1, 2, 3], maxlen=4)\nd.appendleft(0)\nd.append(4)\nd.rotate(1)\nprint(d, d.popleft(), len(d))\n" );
	kinds.add ( "c = Counter('abracadabra')\nprint(c.most_common(2), c['a'], c['z'], Counter(a=2, b=1) + Counter(a=1))\ndd = defaultdict(list)\ndd['x'].append(1)\ndd['y']\nprint(dd, dict(dd.items()))\n" );
	kinds.add ( "P = namedtuple('P', 'x y')\np = P(1, y=2)\nprint(p, p.x, p[1], p._asdict(), p._replace(x=5), P._fields, tuple(p))\nod = OrderedDict(a=1, b=2)\nod.move_to_end('a')\nprint(od, list(od.keys()))\ncm = ChainMap({'a': 1}, {'a': 2, 'b': 3})\nprint(cm['a'], cm['b'], sorted(cm.keys()))\n" );
	kinds.add ( "print(operator.itemgetter(1, 0)('ab'), operator.attrgetter('x')(p), operator.methodcaller('upper')('hi'), sorted([('b', 2), ('a', 1)], key=operator.itemgetter(1)))\n" );
	kinds.add ( "print(string.ascii_lowercase[:5], string.digits, string.capwords('hello  world'), string.Template('$who likes ${what}').substitute(who='Ann', what='tea'), string.Template('$a $b').safe_substitute(a=1))" );
	base::writer more;

	more.add ( "import bisect, heapq, copy, textwrap, statistics\na = [1, 3, 3, 5, 8]\nprint(bisect.bisect_left(a, 3), bisect.bisect_right(a, 3), bisect.bisect(a, 4))\nbisect.insort(a, 4)\nprint(a)\nh = [5, 1, 4, 2]\nheapq.heapify(h)\nheapq.heappush(h, 0)\nprint([heapq.heappop(h) for _ in range(5)], heapq.nlargest(2, [3, 9, 1]), heapq.nsmallest(2, [3, 9, 1]))\n" );
	more.add ( "class Box:\n    def __init__(self, items):\n        self.items = items\nb = Box([1, [2, 3]])\nshallow = copy.copy(b)\ndeep = copy.deepcopy(b)\nb.items[1].append(4)\nprint(shallow.items, deep.items, copy.deepcopy({'a': [1, {'b': 2}]}))\n" );
	more.add ( "print(textwrap.wrap('The quick brown fox jumps over the lazy dog', 15))\nprint(textwrap.fill('one two three four', 9))\nprint(repr(textwrap.dedent('    a\\n      b\\n    c')), repr(textwrap.indent('x\\ny', '> ')), textwrap.shorten('Hello  world, how are you', 15))\n" );
	more.add ( "print(statistics.mean([1, 2, 3, 4]), statistics.mean([1, 2, 3]), statistics.median([3, 1, 2]), statistics.median([4, 1, 3, 2]), statistics.mode([1, 2, 2, 3]), statistics.pstdev([2, 4, 4, 4, 5, 5, 7, 9]), statistics.variance([1, 2, 3, 4, 5]))" );
	ok = py_gives ( more.get ( ), "1 3 3\n[1, 3, 3, 4, 5, 8]\n[0, 1, 2, 4, 5] [9, 3] [1, 3]\n[1, [2, 3, 4]] [1, [2, 3]] {'a': [1, {'b': 2}]}\n['The quick brown', 'fox jumps over', 'the lazy dog']\none two\nthree\nfour\n'a\\n  b\\nc' '> x\\n> y' Hello [...]\n2.5 2 2 2.5 2 2.0 2.5\n" ) && ok;
	ok = py_gives ( kinds.get ( ), "10 60 32 5\n832040 CacheInfo(hits=28, misses=31, maxsize=None, currsize=31)\n[3, 2, 1]\nTrue True False\nnamed\ndeque([1, 2, 3], maxlen=4) 4 3\n[('a', 5), ('b', 2)] 5 0 Counter({'a': 3, 'b': 1})\ndefaultdict(<class 'list'>, {'x': [1], 'y': []}) {'x': [1], 'y': []}\nP(x=1, y=2) 1 2 {'x': 1, 'y': 2} P(x=5, y=2) ('x', 'y') (1, 2)\nOrderedDict({'b': 2, 'a': 1}) ['b', 'a']\n1 3 ['a', 'b']\n('b', 'a') 1 HI [('a', 1), ('b', 2)]\nabcde 0123456789 Hello World Ann likes tea 1 $b\n" ) && ok;

	return ok;
}

bool proof::python_runs_math ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer calls;

	calls.add ( "import math\nfrom math import gcd, factorial\nprint(round(math.asin(0.5), 12), round(math.acos(0.5), 12), round(math.atan(1), 12), round(math.sinh(1), 12), round(math.cosh(1), 12), round(math.tanh(0.5), 12))\n" );
	calls.add ( "print(round(math.asinh(1), 12), round(math.acosh(2), 12), round(math.atanh(0.5), 12), math.log2(8), math.log2(1024), round(math.log2(10), 12), math.log10(1000), round(math.log10(2), 12))\n" );
	calls.add ( "print(math.log1p(1e-10), math.expm1(1e-10), math.exp2(10), round(math.cbrt(27), 12), math.trunc(3.7), math.trunc(-3.7), math.trunc(5))\n" );
	calls.add ( "print(math.factorial(25), math.gcd(12, 18), math.gcd(0, 0), math.gcd(-4, 6, 10), math.lcm(4, 6), math.lcm(3, 4, 5), math.lcm())\n" );
	calls.add ( "print(math.comb(10, 3), math.comb(5, 7), math.perm(5, 2), math.perm(4), math.comb(100, 50), math.prod([1, 2, 3, 4]), math.prod([]), math.prod([2, 3], start=10), math.prod([0.5, 4]))\n" );
	calls.add ( "print(math.isqrt(10), math.isqrt(0), math.isqrt(10 ** 20), math.isqrt(99), math.copysign(3, -0.0), math.copysign(-2.5, 1), math.fmod(7, 3), math.fmod(-7, 3), math.fmod(7.5, 2))\n" );
	calls.add ( "print(math.modf(3.25), math.modf(-1.5), math.frexp(8), math.frexp(0.75), math.frexp(-3), math.ldexp(0.75, 4), math.ldexp(1, -2))\n" );
	calls.add ( "print(math.fsum([0.1] * 10), sum([0.1] * 10), math.fsum([1e100, 1.0, -1e100, 1e-100]), math.isfinite(1.0), math.isinf(math.inf), math.isnan(math.nan), math.isnan(1.0), math.dist((0, 0), (3, 4)))\n" );
	calls.add ( "print(round(math.erf(0.5), 12), round(math.erfc(0.5), 12), round(math.erf(2), 12), round(math.erf(-1), 12), math.gamma(5), round(math.gamma(0.5), 12), round(math.lgamma(10), 10), math.lgamma(1))\n" );
	calls.add ( "print(math.remainder(10, 3), math.remainder(11, 3), math.remainder(5, 2), math.remainder(7, 2), gcd(100, 75), factorial(6))\n" );
	calls.add ( "d = {'a': 1, 'b': 2}\nprint(d.popitem(), d, dict.fromkeys(['x', 'y']), dict.fromkeys('ab', 0))\nd.update([('c', 3), ('d', 4)])\nprint(d)\ntry:\n    {}.popitem()\nexcept KeyError as e:\n    print('KeyError', e)" );
	ok = py_gives ( calls.get ( ), "0.523598775598 1.047197551197 0.785398163397 1.175201193644 1.543080634815 0.46211715726\n0.88137358702 1.316957896925 0.549306144334 3.0 10.0 3.321928094887 3.0 0.301029995664\n9.999999999500001e-11 1.00000000005e-10 1024.0 3.0 3 -3 5\n15511210043330985984000000 6 0 2 12 60 1\n120 0 20 24 100891344545564193334812497256 24 1 60 2.0\n3 0 10000000000 9 -3.0 2.5 1.0 -1.0 1.5\n(0.25, 3.0) (-0.5, -1.0) (0.5, 4) (0.75, 0) (-0.75, 2) 12.0 0.25\n1.0 1.0 1.0 True True True False 5.0\n0.520499877813 0.479500122187 0.995322265019 -0.84270079295 24.0 1.772453850906 12.8018274801 0.0\n1.0 -1.0 1.0 -1.0 25 720\n('b', 2) {'a': 1} {'x': None, 'y': None} {'a': 0, 'b': 0}\n{'a': 1, 'c': 3, 'd': 4}\nKeyError 'popitem(): dictionary is empty'\n" ) && ok;
	ok = py_fails_with ( "import math\nmath.factorial(-1)", "ValueError: factorial() not defined for negative values" ) && ok;
	ok = py_fails_with ( "import math\nmath.gcd(1.5)", "TypeError: 'float' object cannot be interpreted as an integer" ) && ok;
	ok = py_fails_with ( "import math\nmath.acos(2)", "ValueError: expected a number in range from -1 up to 1, got 2.0" ) && ok;
	ok = py_fails_with ( "import math\nmath.fmod(1, 0)", "ValueError: math domain error" ) && ok;
	ok = py_fails_with ( "dict(a=1).update([(1, 2, 3)])", "ValueError: dictionary update sequence element #0 has length 3; 2 is required" ) && ok;

	base::writer edges;

	edges.add ( "import math\nprint(math.nextafter(1.0, 2.0), math.nextafter(1.0, 0.0), math.nextafter(0.0, 1.0), math.nextafter(0.0, -1.0), math.nextafter(1.0, 2.0, steps=3), math.nextafter(1.0, 1.0000000000000004, steps=100), math.nextafter(5.0, 5.0))\n" );
	edges.add ( "print(math.ulp(1.0), math.ulp(0.0), math.ulp(1e300), math.ulp(-2.0), math.ulp(math.inf), math.ulp(1.7976931348623157e308))\n" );
	edges.add ( "print(math.sumprod([1, 2, 3], [4, 5, 6]), math.sumprod([0.1, 0.2], [0.3, 0.4]), math.sumprod([10**20, 1], [10**20, 2]), math.sumprod([1.5, 2], [2, 3]))\n" );
	edges.add ( "print(math.fma(2.0, 3.0, 4.0), math.fma(0.1, 10, -1), math.fma(1e300, 1e300, -math.inf), math.fma(3, 0.1, 0))\n" );
	edges.add ( "print(math.hypot(), math.hypot(3, 4), math.hypot(1, 2, 2), math.hypot(1e200, 1e200), math.hypot(-5), math.hypot(math.inf, math.nan))\n" );
	edges.add ( "print(math.isclose(1.0, 1.0000000001), math.isclose(1.0, 1.1), math.isclose(1.0, 1.1, rel_tol=0.2), math.isclose(0.0, 1e-10, abs_tol=1e-9), math.isclose(math.inf, math.inf), math.isclose(math.inf, 1e308))\n" );
	edges.add ( "print(math.floor(1e20), math.ceil(-1e20), math.trunc(-2.5e19), math.floor(10**30), math.floor(True), math.ceil(2.000001), math.floor(-0.5))\n" );
	edges.add ( "print(round(math.log(10**400), 10), math.log2(2**1000), math.log(2**200, 2), math.log(8, 2), math.log(100, 10), math.log2(0.125), math.log10(1e-5))\n" );
	edges.add ( "print(sum([0.1] * 10), sum([1, 2.5, 3]), sum([0.1, 0.2, 0.3]), sum([1e100, 1.0, -1e100]), sum([], 5), sum([[1], [2]], []), sum(range(10), start=5), sum([True, True]))\n" );
	edges.add ( "print(math.ldexp(3, -1075), math.ldexp(1, 1023), math.ldexp(1.5, -1074), math.ldexp(-1, -2000), math.frexp(5e-324), math.ldexp(*math.frexp(123.456)))\n" );
	edges.add ( "print(math.modf(-1.0), math.modf(-math.inf), math.modf(math.nan), math.fmod(-6, 3), math.remainder(-4, 2), math.copysign(0.0, -1))\n" );
	edges.add ( "print(math.pow(1, math.nan), math.pow(math.nan, 0), math.pow(2, 0.5), math.pow(math.inf, -1), math.pow(-math.inf, 3), math.pow(0, 0))\n" );
	edges.add ( "print(math.gamma(171), round(math.gamma(-1.5), 12), round(math.gamma(100), -150), math.lgamma(-0.5), math.lgamma(math.inf), math.lgamma(-math.inf))\n" );
	edges.add ( "print(round(math.asinh(1e300), 10), math.atan(math.inf), math.tanh(-math.inf), math.cosh(-math.inf), math.atanh(0.0), math.asinh(-0.0))\n" );
	edges.add ( "print(math.comb(10**20, 2), math.perm(10**20, 2), math.factorial(0), math.isqrt(10**400) == 10**200, math.isqrt(2**200 - 1) == 2**100 - 1)\n" );
	edges.add ( "class F:\n    def __float__(self):\n        return 2.25\n    def __floor__(self):\n        return 'floored'\nclass I:\n    def __index__(self):\n        return 6\nprint(math.sqrt(F()), math.floor(F()), math.gcd(I(), 4), math.factorial(I()), math.ceil(F()))" );
	ok = py_gives ( edges.get ( ), "1.0000000000000002 0.9999999999999999 5e-324 -5e-324 1.0000000000000007 1.0000000000000004 5.0\n2.220446049250313e-16 5e-324 1.487016908477783e+284 4.440892098500626e-16 inf 1.99584030953472e+292\n32 0.11000000000000001 10000000000000000000000000000000000000002 9.0\n10.0 5.551115123125783e-17 -inf 0.30000000000000004\n0.0 5.0 3.0 1.414213562373095e+200 5.0 inf\nTrue False True True True False\n100000000000000000000 -100000000000000000000 -25000000000000000000 1000000000000000000000000000000 1 3 -1\n921.0340371976 1000.0 200.0 3.0 2.0 -3.0 -5.0\n1.0 6.5 0.6 1.0 5 [1, 2] 50 2\n1e-323 8.98846567431158e+307 1e-323 -0.0 (0.5, -1073) 123.456\n(-0.0, -1.0) (-0.0, -inf) (nan, nan) -0.0 -0.0 -0.0\n1.0 1.0 1.4142135623730951 0.0 -inf 1.0\n7.257415615307998e+306 2.363271801207 9.33262e+155 1.265512123484645 inf inf\n691.4686750788 1.5707963267948966 -1.0 inf 0.0 -0.0\n4999999999999999999950000000000000000000 9999999999999999999900000000000000000000 1 True True\n1.5 floored 2 720 3\n" ) && ok;
	ok = py_fails_with ( "import math\nmath.sin(math.inf)", "ValueError: expected a finite input, got inf" ) && ok;
	ok = py_fails_with ( "import math\nmath.sqrt(-2.5)", "ValueError: expected a nonnegative input, got -2.5" ) && ok;
	ok = py_fails_with ( "import math\nmath.log(-1)", "ValueError: expected a positive input" ) && ok;
	ok = py_fails_with ( "import math\nmath.log(10, 1)", "ZeroDivisionError: division by zero" ) && ok;
	ok = py_fails_with ( "import math\nmath.exp(1000)", "OverflowError: math range error" ) && ok;
	ok = py_fails_with ( "import math\nmath.fsum([math.inf, -math.inf])", "ValueError: -inf + inf in fsum" ) && ok;
	ok = py_fails_with ( "import math\nmath.fma(1e300, 1e300, 0)", "OverflowError: overflow in fma" ) && ok;
	ok = py_fails_with ( "import math\nmath.sqrt(10**400)", "OverflowError: int too large to convert to float" ) && ok;
	ok = py_fails_with ( "import math\nmath.floor(math.nan)", "ValueError: cannot convert float NaN to integer" ) && ok;
	ok = py_fails_with ( "import math\nmath.trunc('a')", "TypeError: type str doesn't define __trunc__ method" ) && ok;
	ok = py_fails_with ( "import math\nmath.comb(5)", "TypeError: comb expected 2 arguments, got 1" ) && ok;
	ok = py_fails_with ( "import math\nmath.sqrt()", "TypeError: math.sqrt() takes exactly one argument (0 given)" ) && ok;
	ok = py_fails_with ( "import math\nmath.nextafter(1, 2, step=2)", "TypeError: nextafter() got an unexpected keyword argument 'step'. Did you mean 'steps'?" ) && ok;
	ok = py_fails_with ( "import math\nmath.isclose(1)", "TypeError: isclose() missing required argument 'b' (pos 2)" ) && ok;
	ok = py_fails_with ( "sum(['a', 'b'], '')", "TypeError: sum() can't sum strings [use ''.join(seq) instead]" ) && ok;

	return ok;
}

bool proof::python_runs_random ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer code;

	code.add ( "import random\nrandom.seed(42)\nprint(random.random(), random.random(), random.randint(1, 100), random.getrandbits(100), random.getrandbits(32), random.getrandbits(7))\nprint(random.choice('abcdef'), random.randrange(10), random.randrange(5, 50, 5), random.randrange(10, 0, -3), random.uniform(1, 2))\nx = list(range(10))\n" );
	code.add ( "random.shuffle(x)\nprint(x, random.sample(range(100), 5), random.sample('abcdefgh', 3), random.sample(range(1000), 8))\nprint(random.choices('abc', k=5), random.choices('abc', weights=[1, 2, 3], k=4), random.choices([1, 2], cum_weights=[1, 5], k=3))\nprint([round(v, 10) for v in (random.gauss(), random.gauss(10, 2), random.normalvariate(), random.normalvariate(5, 0.5), random.triangular(), random.triangular(0, 10, 2), random.expovariate(2), random.lognormvariate(0, 1))])\n" );
	code.add ( "print([round(v, 10) for v in (random.gammavariate(2.5, 1), random.gammavariate(0.5, 2), random.gammavariate(1, 3), random.betavariate(2, 3), random.vonmisesvariate(1, 4), random.paretovariate(3), random.weibullvariate(1, 1.5))])\nprint(random.binomialvariate(1, 0.3), random.binomialvariate(20, 0.2), random.binomialvariate(100, 0.4), random.binomialvariate(50, 0.9), random.binomialvariate(30, 0))\n" );
	code.add ( "random.seed(\"hello\")\nprint(random.random(), random.randint(0, 10 ** 30))\nrandom.seed(1.5)\na = random.random()\nrandom.seed(2 ** 100 + 7)\nb = random.random()\nrandom.seed(-5)\nc = random.random()\nrandom.seed(\"hello\", version=1)\nprint(a, b, c, random.random())\nr = random.Random(7)\ns = r.getstate()\nfirst = [r.random() for _ in range(3)]\n" );
	code.add ( "r.setstate(s)\nprint(first == [r.random() for _ in range(3)], len(s[1]), s[0], s[2], random.Random(123).sample(['red', 'blue'], counts=[4, 2], k=5))\nprint(type(random.SystemRandom().random()).__name__, 1 <= random.SystemRandom().randint(1, 6) <= 6, random.Random().random() != random.Random().random())\n" );
	code.add ( "print((5).bit_length(), (-255).bit_length(), (2 ** 100).bit_length(), True.bit_length(), (255).bit_count(), (-7).bit_count(), int.bit_length(255))\nprint((10).as_integer_ratio(), (-2.5).as_integer_ratio(), (0.1).as_integer_ratio(), (3.0).is_integer(), (3.5).is_integer(), True.real, (5).imag, (2.5).imag, (7).denominator)\n" );
	code.add ( "print((1.5).hex(), (0.1).hex(), (-0.0).hex(), (5e-324).hex(), float.fromhex('0x1.8p1'), float.fromhex('-0X1P-1074'), float.fromhex(' 0x10 '), float.fromhex('0x1.00000000000008p0'), float.fromhex('0x1.00000000000018p0'))\nprint(type(5) is int, type('a') is str, type(None) is type(None), isinstance(None, type(None)), type(len), type(int), type(len) is type(print), int, len, str.upper)\n" );
	code.add ( "def f():\n    pass\nprint(type(f).__name__, isinstance(f, type(f)), type(lambda: 1) is type(f), repr(type(None)), type(None)(), type(f) is type(type)(f))" );
	ok = py_gives ( code.get ( ), "0.6394267984578837 0.025010755222666936 36 882565121070403957190206503824 440213415 86\nf 8 10 1 1.0317826794817835\n[5, 7, 2, 9, 0, 6, 4, 8, 3, 1] [28, 57, 75, 35, 0] ['c', 'f', 'd'] [348, 284, 159, 220, 980, 781, 344, 104]\n['a', 'a', 'c', 'b', 'c'] ['c', 'c', 'c', 'b'] [2, 2, 2]\n[0.8473614233, 7.9955943515, 0.3678030123, 4.6715520984, 0.1997398019, 2.1656698378, 0.0532369173, 0.3515155003]\n[1.8947081942, 0.1230513497, 8.27745838, 0.6575674571, 1.1307892717, 1.4057207963, 0.8718502637]\n0 3 37 43 0\n0.3537754404730722 122613929955893299734890635727\n0.551763726942059 0.41604161323913513 0.6229016948897019 0.8180391270568783\nTrue 625 3 None ['red', 'red', 'blue', 'red', 'blue']\nfloat True True\n3 8 101 1 8 3 8\n(10, 1) (-5, 2) (3602879701896397, 36028797018963968) True False 1 0 0.0 1\n0x1.8000000000000p+0 0x1.999999999999ap-4 -0x0.0p+0 0x0.0000000000001p-1022 3.0 -5e-324 16.0 1.0 1.0000000000000004\nTrue True True True <class 'builtin_function_or_method'> <class 'type'> True <class 'int'> <built-in function len> <method 'upper' of 'str' objects>\nfunction True True <class 'NoneType'> None True\n" ) && ok;
	ok = py_fails_with ( "import random\nrandom.choice([])", "IndexError: Cannot choose from an empty sequence" ) && ok;
	ok = py_fails_with ( "import random\nrandom.randrange(5, 5)", "ValueError: empty range in randrange(5, 5)" ) && ok;
	ok = py_fails_with ( "import random\nrandom.randint(5, 1)", "ValueError: empty range in randint(5, 1)" ) && ok;
	ok = py_fails_with ( "import random\nrandom.sample(range(3), 5)", "ValueError: Sample larger than population or is negative" ) && ok;
	ok = py_fails_with ( "import random\nrandom.seed([1])", "TypeError: The only supported seed types are:" ) && ok;
	ok = py_fails_with ( "import random\nrandom.choices('ab', 3)", "TypeError: The number of choices must be a keyword argument: k=3" ) && ok;
	ok = py_fails_with ( "import random\nrandom.sample({1, 2}, 1)", "TypeError: Population must be a sequence.  For dicts or sets, use sorted(d)." ) && ok;
	ok = py_fails_with ( "float.fromhex('0x1p99999')", "OverflowError: hexadecimal value too large to represent as a float" ) && ok;
	ok = py_fails_with ( "(5).bit_length(1)", "TypeError: int.bit_length() takes no arguments (1 given)" ) && ok;
	ok = py_fails_with ( "type(len)()", "TypeError: cannot create 'builtin_function_or_method' instances" ) && ok;

	return ok;
}

bool proof::python_handles_bytes ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer values;
	base::writer files;

	values.add ( "b = b'hello world'\nprint(b, type(b), len(b), b[0], b[-1], b[1:4], b[::-1], b[::2], list(b[:3]), bytes(3), bytes([65, 66, 67]), bytes(b'xy'), bytes())\nprint(b'\\x00\\x01\\xff', b\"it's\", b'say \"hi\"', b'\\t\\n\\r\\\\', b'\\101\\102', b'a' b'b', rb'\\x41', b'\\u1234', repr(b'\\x7f'), str(b'abc'))\nprint(b'abc' + b'def', b'ab' * 3, 3 * b'x', b'a' < b'b', b'abc' < b'abd', b'ab' < b'abc', b'b' > b'abc', b'abc' == b'abc', b'abc' == 'abc', b'\\xff' > b'\\x01')\n" );
	values.add ( "print(97 in b'abc', b'bc' in b'abc', b'x' in b'abc', b'' in b'abc', [x for x in b'hi'], sum(b'\\x01\\x02'), max(b'az'), sorted(b'cab'))\nprint(b.upper(), b.title(), b'Hello'.swapcase(), b'hello'.capitalize(), b'ABC'.lower(), b'abc1'.isalnum(), b'abc'.isalpha(), b'123'.isdigit(), b' \\t'.isspace(), b'Hi There'.istitle(), b'abc'.islower(), b'ABC'.isupper(), b''.isascii(), b'\\x80'.isascii())\n" );
	values.add ( "print(b.count(b'o'), b.count(111), b.find(b'o'), b.rfind(b'o'), b.find(b'z'), b.index(b'w'), b.startswith(b'he'), b.endswith((b'x', b'ld')), b.replace(b'o', b'0'), b.replace(b'l', b'L', 2))\nprint(b.split(), b'a,b,,c'.split(b','), b'  a  b  '.split(), b'a b c d'.split(None, 2), b'a b c d'.rsplit(None, 2), b'a,b,c'.rsplit(b',', 1), b'x\\ny\\r\\nz\\r'.splitlines(), b'x\\ny\\n'.splitlines(True))\n" );
	values.add ( "print(b'  hi  '.strip(), b'xxhixx'.strip(b'x'), b'  hi'.lstrip(), b'hi  '.rstrip(), b'a=b'.partition(b'='), b'a=b=c'.rpartition(b'='), b'-'.join([b'a', b'b', b'c']), b'ab'.center(6, b'*'), b'ab'.ljust(4), b'ab'.rjust(4, b'0'), b'42'.zfill(5))\nprint(b'a\\tb'.expandtabs(4), b'prefix_x'.removeprefix(b'prefix_'), b'x.txt'.removesuffix(b'.txt'), b'\\x01\\xab'.hex(), b'\\x01\\x02\\x03'.hex(':'), b'\\x01\\x02\\x03\\x04'.hex('-', 2), bytes.fromhex('de ad BE EF'), bytearray.fromhex('0a0b'))\n" );
	values.add ( "t = bytes.maketrans(b'abc', b'xyz')\nprint(b'aabbcc'.translate(t), b'hello'.translate(None, b'l'), len(t))\nprint('h\303\251llo'.encode(), 'h\303\251llo'.encode('latin-1'), 'abc'.encode('ascii'), 'h\342\202\254'.encode('utf-16'), 'h\342\202\254'.encode('utf-16-le'), 'h\342\202\254'.encode('utf-32-be'), '\342\202\254'.encode('cp1252'), '\303\251'.encode('ascii', 'replace'), '\303\251'.encode('ascii', 'ignore'), '\303\251\342\202\254'.encode('ascii', 'backslashreplace'), '\303\251'.encode('ascii', 'xmlcharrefreplace'), 'x'.encode('utf-8-sig'))\n" );
	values.add ( "print(b'h\\xc3\\xa9llo'.decode(), b'h\\xe9'.decode('latin-1'), b'\\xff\\xfeh\\x00'.decode('utf-16'), b'\\x80'.decode('cp1252'), b'a\\xffb'.decode('utf-8', 'replace'), b'a\\xffb'.decode('utf-8', 'ignore'), b'a\\xffb'.decode('utf-8', 'backslashreplace'), b'\\xef\\xbb\\xbfx'.decode('utf-8-sig'), bytes('\303\251', 'utf-8'), bytearray('ab', encoding='ascii'))\n" );
	values.add ( "a = bytearray(b'abc')\na.append(100)\na.extend(b'ef')\na.extend([103, 104])\na[0] = 65\na.insert(1, 120)\nprint(a, a.pop(), a.pop(0), a, len(a), type(a).__name__, isinstance(a, bytearray), isinstance(a, bytes), isinstance(b, bytes))\na.remove(120)\na.reverse()\nc = a.copy()\na.clear()\nprint(a, c, c.upper(), c + b'!', b'!' + c, bytearray(3), bytearray([1, 2]), bytes(bytearray(b'q')), c == bytes(c), hash(b'abc') == hash(b'abc'), {b'k': 1}[b'k'])\n" );
	values.add ( "print(b'%d-%s' % (5, b'x'), b'%05.1f' % 2.5, b'%x' % 255, b'abc'.decode('ascii'), ord(b'a'[:1]) if False else b'a'[0], list(bytearray(b'xy')), int.from_bytes if False else 0)\nfor f in [lambda: b'a' + 'b', lambda: 'a' + b'b', lambda: b'abc'[5], lambda: bytearray(b'a')[3], lambda: bytes('abc'), lambda: bytes([256]), lambda: bytes(['a']), lambda: b'abc'.index(b'z'), lambda: b'abc'.find('a'), lambda: b'abc'.replace('a', 'b'), lambda: 'a' in b'abc', lambda: bytearray(b'a').append(256), lambda: bytearray().pop(), lambda: bytearray(b'a').remove(9), lambda: b'\\xff'.decode(), lambda: b'\\xe2\\x82'.decode(), lambda: b'\\xe2\\x82\\x41'.decode(), lambda: b'\\xe9'.decode('ascii'), lambda: 'a\303\251\342\202\254'.encode('ascii'), lambda: 'a\303\251\303\251'.encode('ascii'), lambda: '\342\202\254'.encode('latin-1'), lambda: 'x'.encode('bogus'), lambda: bytes.fromhex('0g'), lambda: hash(bytearray()), lambda: b'abc'.center(5, b'ab'), lambda: b'x'[0:1].join(['a']), lambda: b'\\x81'.decode('cp1252')]:\n" );
	values.add ( "    try:\n        print(repr(f()))\n    except Exception as e:\n        print(type(e).__name__ + ':', e)\ntry:\n    b'a\\xffb'.decode()\nexcept UnicodeDecodeError as e:\n    print(e.encoding, e.start, e.end, e.reason, e.object, isinstance(e, ValueError), isinstance(e, UnicodeError))" );
	ok = py_gives ( values.get ( ), "b'hello world' <class 'bytes'> 11 104 100 b'ell' b'dlrow olleh' b'hlowrd' [104, 101, 108] b'\\x00\\x00\\x00' b'ABC' b'xy' b''\nb'\\x00\\x01\\xff' b\"it's\" b'say \"hi\"' b'\\t\\n\\r\\\\' b'AB' b'ab' b'\\\\x41' b'\\\\u1234' b'\\x7f' b'abc'\nb'abcdef' b'ababab' b'xxx' True True True True True False True\nTrue True False True [104, 105] 3 122 [97, 98, 99]\nb'HELLO WORLD' b'Hello World' b'hELLO' b'Hello' b'abc' True True True True True True True True False\n2 2 4 7 -1 6 True True b'hell0 w0rld' b'heLLo world'\n[b'hello', b'world'] [b'a', b'b', b'', b'c'] [b'a', b'b'] [b'a', b'b', b'c d'] [b'a b', b'c', b'd'] [b'a,b', b'c'] [b'x', b'y', b'z'] [b'x\\n', b'y\\n']\nb'hi' b'hi' b'hi' b'hi' (b'a', b'=', b'b') (b'a=b', b'=', b'c') b'a-b-c' b'**ab**' b'ab  ' b'00ab' b'00042'\nb'a   b' b'x' b'x' 01ab 01:02:03 0102-0304 b'\\xde\\xad\\xbe\\xef' bytearray(b'\\n\\x0b')\nb'xxyyzz' b'heo' 256\nb'h\\xc3\\xa9llo' b'h\\xe9llo' b'abc' b'\\xff\\xfeh\\x00\\xac ' b'h\\x00\\xac ' b'\\x00\\x00\\x00h\\x00\\x00 \\xac' b'\\x80' b'?' b'' b'\\\\xe9\\\\u20ac' b'&#233;' b'\\xef\\xbb\\xbfx'\nh\303\251llo h\303\251 h \342\202\254 a\357\277\275b ab a\\xffb x b'\\xc3\\xa9' bytearray(b'ab')\nbytearray(b'xbcdefg') 104 65 bytearray(b'xbcdefg') 7 bytearray True False True\nbytearray(b'') bytearray(b'gfedcb') bytearray(b'GFEDCB') bytearray(b'gfedcb!') b'!gfedcb' bytearray(b'\\x00\\x00\\x00') bytearray(b'\\x01\\x02') b'q' True True 1\nb'5-x' b'002.5' b'ff' abc 97 [120, 121] 0\nTypeError: can't concat str to bytes\nTypeError: can only concatenate str (not \"bytes\") to str\nIndexError: index out of range\nIndexError: bytearray index out of range\nTypeError: string argument without an encoding\nValueError: bytes must be in range(0, 256)\nTypeError: 'str' object cannot be interpreted as an integer\nValueError: subsection not found\nTypeError: argument should be integer or bytes-like object, not 'str'\nTypeError: a bytes-like object is required, not 'str'\nTypeError: a bytes-like object is required, not 'str'\nValueError: byte must be in range(0, 256)\nIndexError: pop from empty bytearray\nValueError: value not found in bytearray\nUnicodeDecodeError: 'utf-8' codec can't decode byte 0xff in position 0: invalid start byte\nUnicodeDecodeError: 'utf-8' codec can't decode bytes in position 0-1: unexpected end of data\nUnicodeDecodeError: 'utf-8' codec can't decode bytes in position 0-1: invalid continuation byte\nUnicodeDecodeError: 'ascii' codec can't decode byte 0xe9 in position 0: ordinal not in range(128)\nUnicodeEncodeError: 'ascii' codec can't encode characters in position 1-2: ordinal not in range(128)\nUnicodeEncodeError: 'ascii' codec can't encode characters in position 1-2: ordinal not in range(128)\nUnicodeEncodeError: 'latin-1' codec can't encode character '\\u20ac' in position 0: ordinal not in range(256)\nLookupError: unknown encoding: bogus\nValueError: non-hexadecimal number found in fromhex() arg at position 1\nTypeError: unhashable type: 'bytearray'\nTypeError: center(): argument 2 must be a byte string of length 1, not a bytes object of length 2\nTypeError: sequence item 0: expected a bytes-like object, str found\nUnicodeDecodeError: 'charmap' codec can't decode byte 0x81 in position 0: character maps to <undefined>\nutf-8 1 2 invalid start byte b'a\\xffb' True True\n" ) && ok;
	files.add ( "print((1024).to_bytes(2), (1024).to_bytes(2, 'little'), (-1).to_bytes(2, signed=True), (255).to_bytes(), (0).to_bytes(0), (-128).to_bytes(1, 'big', signed=True), (2 ** 70).to_bytes(9), (65).to_bytes(length=1, byteorder='big'))\nprint(int.from_bytes(b'\\x04\\x00'), int.from_bytes(b'\\x00\\x04', 'little'), int.from_bytes(b'\\xff\\xff', signed=True), int.from_bytes(b'\\x80', 'big', signed=True), int.from_bytes([1, 0]), int.from_bytes(b''), int.from_bytes(b'\\x01' * 10, byteorder='little'))\n" );
	files.add ( "path = 'build/py_bytes_proof.bin'\nwith open(path, 'wb') as f:\n    print(f.write(b'\\x00\\x01\\xfe\\xff'), f.write(bytearray(b'AB')))\nwith open(path, 'rb') as f:\n    data = f.read()\nprint(data, type(data).__name__, len(data))\nwith open(path, 'ab') as f:\n    f.write(b'\\n123\\nxyz')\nwith open(path, 'rb') as f:\n" );
	files.add ( "    print(f.readline(), f.readline(), f.read(2), f.read())\nwith open(path, 'w', encoding='latin-1') as f:\n    f.write('caf\\xe9\\r\\nline')\nwith open(path, 'rb') as f:\n    print(f.read())\nwith open(path, encoding='latin-1') as f:\n    print(repr(f.read()))\nwith open(path, 'w') as f:\n    f.write('h\\xe9\342\202\254')\n" );
	files.add ( "with open(path, 'rb') as f:\n    print(f.read())\nfor f in [lambda: (256).to_bytes(1), lambda: (-1).to_bytes(1), lambda: (128).to_bytes(1, signed=True), lambda: (1).to_bytes(1, 'middle'), lambda: (1).to_bytes(-1), lambda: int.from_bytes('ab'), lambda: open(path, 'wb').write('x'), lambda: open(path, 'w').write(b'x'), lambda: open(path, 'rb', encoding='utf-8'), lambda: open(path, encoding='ascii').read()]:\n" );
	files.add ( "    try:\n        print(repr(f()))\n    except Exception as e:\n        print(type(e).__name__ + ':', e)" );
	ok = py_gives ( files.get ( ), "b'\\x04\\x00' b'\\x00\\x04' b'\\xff\\xff' b'\\xff' b'' b'\\x80' b'@\\x00\\x00\\x00\\x00\\x00\\x00\\x00\\x00' b'A'\n1024 1024 -1 -128 256 0 4740885567116192841985\n4 2\nb'\\x00\\x01\\xfe\\xffAB' bytes 6\nb'\\x00\\x01\\xfe\\xffAB\\n' b'123\\n' b'xy' b'z'\nb'caf\\xe9\\r\\nline'\n'caf\303\251\\nline'\nb'h\\xc3\\xa9\\xe2\\x82\\xac'\nOverflowError: int too big to convert\nOverflowError: can't convert negative int to unsigned\nOverflowError: int too big to convert\nValueError: byteorder must be either 'little' or 'big'\nValueError: length argument must be non-negative\nTypeError: cannot convert 'str' object to bytes\nTypeError: a bytes-like object is required, not 'str'\nTypeError: write() argument must be str, not bytes\nValueError: binary mode doesn't take an encoding argument\n''\n" ) && ok;
	host::remove_file ( "build/py_bytes_proof.bin" );

	return ok;
}

bool proof::python_runs_hashlib ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer code;
	base::writer nul_one;
	base::writer nul_two;

	code.add ( "import hashlib, hmac\nfor name in sorted(hashlib.algorithms_guaranteed):\n    if name.startswith('shake'):\n        print(name, hashlib.new(name, b'abc').hexdigest(20), hashlib.new(name, b'').hexdigest(300)[-16:])\n    else:\n        h = hashlib.new(name, b'abc')\n        print(name, h.digest_size, h.block_size, h.hexdigest(), hashlib.new(name, b'x' * 1000).hexdigest()[:16], hashlib.new(name).hexdigest()[:16])\n" );
	code.add ( "for size in [135, 136, 137, 143, 144, 168, 127, 128, 129, 63, 64, 65]:\n    data = bytes(range(256)) * 2\n    print(size, hashlib.sha3_256(data[:size]).hexdigest()[:12], hashlib.blake2b(data[:size]).hexdigest()[:12], hashlib.blake2s(data[:size]).hexdigest()[:12], hashlib.shake_128(data[:size]).hexdigest(8))\n" );
	code.add ( "m = hashlib.sha256()\nm.update(b'hello ')\nc = m.copy()\nm.update(b'world')\nprint(m.hexdigest(), c.hexdigest(), m.name, hashlib.md5(b'a').digest())\nprint(hashlib.blake2b(b'abc', digest_size=20).hexdigest(), hashlib.blake2b(b'abc', key=b'secret').hexdigest()[:32], hashlib.blake2s(b'', key=b'k').hexdigest(), hashlib.blake2b(b'abc', salt=b'salty', person=b'me').hexdigest()[:32], hashlib.blake2s(b'abc', digest_size=16, key=b'kk', salt=b's', person=b'p').hexdigest())\n" );
	code.add ( "print(hashlib.pbkdf2_hmac('sha256', b'password', b'salt', 1000).hex(), hashlib.pbkdf2_hmac('sha1', b'pw', b'sa', 2, 30).hex(), hashlib.pbkdf2_hmac('sha512', b'p', b's', 3, 10).hex())\nprint(hmac.new(b'key', b'The quick brown fox jumps over the lazy dog', 'sha256').hexdigest(), hmac.new(b'key', b'msg', hashlib.md5).hexdigest(), hmac.digest(b'k' * 100, b'm', 'sha1').hex(), hmac.compare_digest(b'ab', b'ab'), hmac.compare_digest('ab', 'ac'), hmac.new(b'k', digestmod='sha512').name)\n" );
	code.add ( "h2 = hmac.new(b'key', b'a', 'sha1')\nh3 = h2.copy()\nh2.update(b'b')\nprint(h2.hexdigest(), h3.hexdigest(), h2.digest_size, h2.block_size)\nfor f in [lambda: hashlib.md5('abc'), lambda: hashlib.new('nope'), lambda: hashlib.blake2b(digest_size=65), lambda: hashlib.blake2s(key=b'k' * 33), lambda: hmac.new(b'k', b'm'), lambda: hashlib.sha1(5)]:\n" );
	code.add ( "    try:\n        print(repr(f()))\n    except Exception as e:\n        print(type(e).__name__ + ':', e)" );
	ok = py_gives ( code.get ( ), "blake2b 64 128 ba80a53f981c4d0d6a2797b69f12f6e94c212f14685ac4b74b12bb6fdbffa2d17d87c5392aab792dc252d5de4533cc9518d38aa8dbf1925ab92386edd4009923 63e36e4569cd772b 786a02f742015903\nblake2s 32 64 508c5e8c327c14e2e1a72ba34eeb452f37458b209ed63a294d999b4c86675982 267200e86d237971 69217a3079908094\nmd5 16 64 900150983cd24fb0d6963f7d28e17f72 398533d48111e9f6 d41d8cd98f00b204\nsha1 20 64 a9993e364706816aba3e25717850c26c9cd0d89d c3efa690fa3fdd2e da39a3ee5e6b4b0d\nsha224 28 64 23097d223405d8228642a477bda255b32aadbce4bda0b3f7e36c9da7 3fd1f1f34b2c22d0 d14a028c2a3a2bc9\nsha256 32 64 ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad 44f8354494a5ba03 e3b0c44298fc1c14\nsha384 48 128 cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed8086072ba1e7cc2358baeca134c825a7 f096805600f4ca46 38b060a751ac9638\nsha3_224 28 144 e642824c3f8cf24ad09234ee7d3c766fc9a3a5168d0c94ad73b46fdf 2459c65a000e217e 6b4e03423667dbb7\nsha3_256 32 136 3a985da74fe225b2045c172d6bd390bd855f086e3e9d525b46bfe24511431532 9392d9e39b54fd1e a7ffc6f8bf1ed766\nsha3_384 48 104 ec01498288516fc926459f58e2c6ad8df9b473cb0fc08c2596da7cf0e49be4b298d88cea927ac7f539f1edf228376d25 95a2b7f72e41a03e 0c63a75b845e4f7d\nsha3_512 64 72 b751850b1a57168a5693cd924b6b096e08f621827444f70d884f5d0240d2712e10e116e9192af3c91a7ec57647e3934057340b4cf408d5a56592f8274eec53f0 71a4118f314ec6f5 a69f73cca23a9ac5\nsha512 64 128 ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f ae13575c5d98bfa6 cf83e1357eefb8bd\nshake_128 5881092dd818bf5cf8a3ddb793fbcba74097d5c5 5081f592305f2e45\nshake_256 483366601360a8771c6863080cc4114d8db44530 68b208e21f7c10d0\n135 fded8fd9d655 0602185d8c3a 70ea3b017692 d11fafa27f42a816\n136 cf3ccff92480 c08afa5b927b 67de25c02a4a 30bdfd69382cab02\n137 ce9d7dc90913 36f1e1c11d6e b2168e4e0f18 047a94427406b3ac\n143 295fef4d4611 c2382a72d2d3 666de5d1440f cb1fb98be9317fcf\n144 a32aeb728cd5 6b1c69460bbd a6f98658f6ea d8a845597faa65fb\n168 369a33badfa6 5ce1042ab4d5 715c99c7d575 f15277eb61c4908d\n127 c66018e60c77 b6292669ccd3 f18417b39d61 4d2d62b4c29b64d5\n128 bec3ebfba068 2319e3789c47 1fa877de6725 cd5fd43033df4a61\n129 0f41a20921bc f59711d44a03 5bd169e67c82 7e78f5b0b1b8c191\n63 ba7af58d214b d10bf9a15b1c e57cb79487dd e8c2c5be7ef8b003\n64 c8ad478f4e1d 2fc6e69fa26a 56f34e8b9655 d96d7e90a6278534\n65 9a11f135d223 fcbe8be7dcb4 1b53ee94aaf3 701ce6125b588c62\nb94d27b9934d3e08a52e52d7da7dabfac484efe37a5380ee9088f7ace2efcde9 5e3235a8346e5a4585f8c58562f5052b8fe26a3bb122e1e96c76784964dfc461 sha256 b'\\x0c\\xc1u\\xb9\\xc0\\xf1\\xb6\\xa81\\xc3\\x99\\xe2iw&a'\n384264f676f39536840523f284921cdc68b6846b 204c828c56fbe6dfe80f110efd16649b e4db13614567e4ed83bed1b46d4d51717081c2eaf18d4b71fd85d487b9572929 d46317d31cdfc3a293d82d508f2f2971 d21057ad366ebfd658f02fd1a4d83f9a\n632c2812e46d4604102ba7618e9d6d7d2f8128f6266b4a03264d2a0460b7dcb3 c41acd4711ce867a442da5adea775ee13a28d9053dc47884f5db73758355 f03104b7e5cd21965935\nf7bc83f430538424b13298e6aa6fb143ef4d59a14946175997479dbc2d1a3cd8 18e3548c59ad40dd03907b7aeee71d67 014f08e9aabf7980d07a205a4c638743915ff915 True False hmac-sha512\nd659c8a62785fca0d0329c6e767ee4817e34628d 0db21f05052f323e714ef9bf1f7b000ffe97e8a0 20 64\nTypeError: Strings must be encoded before hashing\nValueError: unsupported hash type nope\nValueError: digest_size for Blake2b must be between 1 and 64 bytes, here it is 65\nValueError: maximum key length is 32 bytes\nTypeError: Missing required argument 'digestmod'.\nTypeError: object supporting the buffer API required\n" ) && ok;
	nul_one.add ( "print(b'ab'.ljust(4, b'\\0'), repr('ab'.ljust(4, '\\0')), repr('a\\0b'), len('a\\0b'), 'a\\0b'.split('\\0'), repr('x' + '\\0' + 'y'), b'k\\0'.translate(bytes((x ^ 0x5C) for x in range(256))), repr('\\0'.center(3, 'x')), repr('-'.join(['a\\0', 'b'])), repr(str(b'\\0', 'latin-1')))" );
	ok = py_gives ( nul_one.get ( ), "b'ab\\x00\\x00' 'ab\\x00\\x00' 'a\\x00b' 3 ['a', 'b'] 'x\\x00y' b'7\\\\' 'x\\x00x' 'a\\x00-b' '\\x00'\n" ) && ok;
	nul_two.add ( "print(repr('\\x01\\x7f\\x85\\xa0\\u2028 \\xe9\\U0001F600'), ascii('\\x00'), 'x\\0y' == 'x' + '\\0' + 'y', len('ab'.ljust(4, '\\0')), '\\0'.join(['a', 'b']) == 'a\\0b', 'a\\0b'.find('b'), 'a\\0b'.replace('\\0', '-'), 'a\\0b'.upper(), list('a\\0b'), 'a\\0b'[1:], f'{chr(0)!r}', 'a\\0b'.encode(), '\\0' in 'a\\0', 'a\\0b'.startswith('a\\0'), 'a\\0b'.count('\\0'))\n" );
	ok = py_gives ( nul_two.get ( ), "'\\x01\\x7f\\x85\\xa0\\u2028 \303\251\360\237\230\200' '\\x00' True 4 True 2 a-b A\000B ['a', '\\x00', 'b'] \000b '\\x00' b'a\\x00b' True True 1\n" ) && ok;

	return ok;
}

bool proof::python_packs_and_encodes ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer packing;
	base::writer encoding;

	packing.add ( "import struct\nprint(struct.pack('<hHiIqQ', -2, 65535, -5, 7, -1, 2 ** 64 - 1), struct.pack('>bB?', -128, 255, True), struct.pack('!f', 1.5), struct.pack('<d', -0.1), struct.pack('<e', 1.5), struct.pack('<e', 65504.0), struct.pack('<e', 1e-8), struct.pack('<e', 0.1))\nprint(struct.pack('<3s', b'ab'), struct.pack('<2s', b'abcd'), struct.pack('<5p', b'ab'), struct.pack('<c', b'x'), struct.pack('<xbx', 1), struct.pack('<2h3x', 1, 2), struct.pack('<0s', b''), struct.pack('< h h', 1, 2))\n" );
	packing.add ( "print(struct.pack('@bi', 1, 2), struct.pack('@hq', 1, 2), struct.pack('=bi', 1, 2), struct.calcsize('@bi'), struct.calcsize('=bi'), struct.calcsize('<qbd'), struct.calcsize('@qbd'), struct.calcsize('10s'), struct.calcsize('@cq'), struct.calcsize('@iq0q'))\nprint(struct.unpack('<hHiIqQ', struct.pack('<hHiIqQ', -2, 65535, -5, 7, -1, 2 ** 64 - 1)), struct.unpack('>f', b'?\\xc0\\x00\\x00'), struct.unpack('<e', b'\\x00<'), struct.unpack('<3s?c', b'ab\\x00\\x01z'), struct.unpack('<5p', b'\\x02abcd'), struct.unpack_from('<h', b'\\x00\\x01\\x02', 1))\n" );
	packing.add ( "print(list(struct.iter_unpack('<h', b'\\x01\\x00\\x02\\x00')), struct.Struct('<ih').size, struct.Struct('<ih').pack(1, 2), struct.Struct('>H').unpack(b'\\x01\\x02'), struct.Struct('<i').format)\nb = bytearray(6)\nstruct.pack_into('<hi', b, 0, 1, 2)\nprint(b, struct.unpack('<e', struct.pack('<e', 3.14159)), struct.unpack('<f', struct.pack('<f', 0.1)), struct.pack('<f', float('inf')), struct.pack('<e', float('nan')), struct.pack('>?', 5))\n" );
	packing.add ( "for f in [lambda: struct.pack('<h', 40000), lambda: struct.pack('<B', -1), lambda: struct.pack('<b', 200), lambda: struct.pack('<I', -1), lambda: struct.pack('<q', 2 ** 63), lambda: struct.pack('<h', 'a'), lambda: struct.pack('<f', 1e40), lambda: struct.pack('<e', 1e6), lambda: struct.pack('<hh', 1), lambda: struct.pack('<h', 1, 2), lambda: struct.unpack('<i', b'\\x00'), lambda: struct.pack('<z', 1), lambda: struct.pack('<c', b'ab'), lambda: struct.pack('<s', 'a'), lambda: struct.pack('<d', 'x'), lambda: struct.unpack_from('<i', b'\\x00' * 4, 2), lambda: struct.calcsize('<n'), lambda: struct.pack('<i', 1.5), lambda: struct.pack('<Q', 2 ** 64)]:\n" );
	packing.add ( "    try:\n        print(repr(f()))\n    except Exception as e:\n        print(type(e).__name__ + ':', e)\ntry:\n    struct.pack('<h', 99999)\nexcept struct.error as e:\n    print('caught', isinstance(e, Exception), type(e).__name__)\nba = bytearray(b'abcdef')\nba[1:3] = b'XY'\nba[4:] = [1, 2, 3]\ndel ba[0]\nba[::2] = b'qqq'\n" );
	packing.add ( "print(ba)" );
	ok = py_gives ( packing.get ( ), "b'\\xfe\\xff\\xff\\xff\\xfb\\xff\\xff\\xff\\x07\\x00\\x00\\x00\\xff\\xff\\xff\\xff\\xff\\xff\\xff\\xff\\xff\\xff\\xff\\xff\\xff\\xff\\xff\\xff' b'\\x80\\xff\\x01' b'?\\xc0\\x00\\x00' b'\\x9a\\x99\\x99\\x99\\x99\\x99\\xb9\\xbf' b'\\x00>' b'\\xff{' b'\\x00\\x00' b'f.'\nb'ab\\x00' b'ab' b'\\x02ab\\x00\\x00' b'x' b'\\x00\\x01\\x00' b'\\x01\\x00\\x02\\x00\\x00\\x00\\x00' b'' b'\\x01\\x00\\x02\\x00'\nb'\\x01\\x00\\x00\\x00\\x02\\x00\\x00\\x00' b'\\x01\\x00\\x00\\x00\\x00\\x00\\x00\\x00\\x02\\x00\\x00\\x00\\x00\\x00\\x00\\x00' b'\\x01\\x02\\x00\\x00\\x00' 8 5 17 24 10 16 16\n(-2, 65535, -5, 7, -1, 18446744073709551615) (1.5,) (1.0,) (b'ab\\x00', True, b'z') (b'ab',) (513,)\n[(1,), (2,)] 6 b'\\x01\\x00\\x00\\x00\\x02\\x00' (258,) <i\nbytearray(b'\\x01\\x00\\x02\\x00\\x00\\x00') (3.140625,) (0.10000000149011612,) b'\\x00\\x00\\x80\\x7f' b'\\x00~' b'\\x01'\nerror: 'h' format requires -32768 <= number <= 32767\nerror: 'B' format requires 0 <= number <= 255\nerror: 'b' format requires -128 <= number <= 127\nerror: 'I' format requires 0 <= number <= 4294967295\nerror: 'q' format requires -9223372036854775808 <= number <= 9223372036854775807\nerror: required argument is not an integer\nOverflowError: float too large to pack with f format\nOverflowError: float too large to pack with e format\nerror: pack expected 2 items for packing (got 1)\nerror: pack expected 1 items for packing (got 2)\nerror: unpack requires a buffer of 4 bytes\nerror: bad char in struct format\nerror: char format requires a bytes object of length 1\nerror: argument for 's' must be a bytes object\nerror: required argument is not a float\nerror: unpack_from requires a buffer of at least 6 bytes for unpacking 4 bytes at offset 2 (actual buffer size is 4)\nerror: bad char in struct format\nerror: required argument is not an integer\nerror: 'Q' format requires 0 <= number <= 18446744073709551615\ncaught True error\nbytearray(b'qYq\\x01q\\x03')\n" ) && ok;
	encoding.add ( "import base64, binascii\ndata = bytes(range(0, 256, 7))\nprint(base64.b64encode(b''), base64.b64encode(b'f'), base64.b64encode(b'fo'), base64.b64encode(b'foo'), base64.b64encode(data), base64.b64encode(b'\\xfb\\xff', altchars=b'-_'), base64.urlsafe_b64encode(b'\\xfb\\xff\\xfe'), base64.standard_b64encode(b'hi'))\n" );
	encoding.add ( "print(base64.b64decode(b'Zm9v'), base64.b64decode('Zm9vYg=='), base64.b64decode(b'Zm9 vYg==\\n'), base64.urlsafe_b64decode(b'-_-_'), base64.b64decode(b'-_8=', altchars=b'-_'), base64.b64decode(base64.b64encode(data)) == data, base64.b64decode(b'Zm9vYg'  + b'=='))\nprint(base64.b32encode(b''), base64.b32encode(b'a'), base64.b32encode(b'hello'), base64.b32encode(data), base64.b32hexencode(b'hello'), base64.b32decode(b'NBSWY3DP'), base64.b32decode(b'nbswy3dp', casefold=True), base64.b32hexdecode(b'D1IMOR3F'), base64.b32decode(base64.b32encode(data)) == data)\n" );
	encoding.add ( "print(base64.b16encode(b'\\x01\\xab'), base64.b16decode(b'01AB'), base64.b16decode(b'01ab', casefold=True), base64.a85encode(b'hello world'), base64.a85encode(b'\\0\\0\\0\\0x'), base64.a85encode(b'hi', adobe=True), base64.a85decode(b'BOu!rD]j7BEbo7'), base64.b85encode(b'hello world'), base64.b85decode(b'Xk~0{Zy<MXa%^NLHlWj'), base64.b85encode(b'abc', pad=True), base64.a85decode(base64.a85encode(data)) == data, base64.b85decode(base64.b85encode(data)) == data)\n" );
	encoding.add ( "print(base64.encodebytes(bytes(range(60))), base64.decodebytes(b'AAEC\\nAw==\\n'), binascii.hexlify(b'\\x01\\xff'), binascii.hexlify(b'\\x01\\x02\\x03', '-'), binascii.unhexlify(b'01ff'), binascii.unhexlify('ABCD'), binascii.b2a_base64(b'hi'), binascii.b2a_base64(b'hi', newline=False), binascii.a2b_base64(b'aGk='), binascii.crc32(b'hello'), binascii.crc32(b'world', binascii.crc32(b'hello ')), binascii.crc_hqx(b'hello', 0), binascii.b2a_hex(b'ab'), binascii.a2b_hex(b'6162'))\n" );
	encoding.add ( "print(base64.z85encode(b'\\x86\\x4f\\xd2\\x6f\\xb5\\x59\\xf7\\x5b'), base64.z85decode(b'HelloWorld'))\nfor f in [lambda: base64.b64decode(b'Zm9vY'), lambda: base64.b64decode(b'Zm9v!', validate=True), lambda: base64.b64decode(b'Zm=9v'), lambda: base64.b32decode(b'NBSWY3D'), lambda: base64.b32decode(b'nbswy3dp'), lambda: base64.b16decode(b'0g'), lambda: base64.b16decode(b'01ab'), lambda: binascii.unhexlify(b'abc'), lambda: binascii.unhexlify(b'zz'), lambda: base64.b64encode('str'), lambda: base64.a85decode(b'zz~'), lambda: base64.b85decode(b'|||||'), lambda: base64.b64decode('\303\251')]:\n" );
	encoding.add ( "    try:\n        print(repr(f()))\n    except Exception as e:\n        print(type(e).__name__ + ':', e)" );
	ok = py_gives ( encoding.get ( ), "b'' b'Zg==' b'Zm8=' b'Zm9v' b'AAcOFRwjKjE4P0ZNVFtiaXB3foWMk5qhqK+2vcTL0tng5+71/A==' b'-_8=' b'-__-' b'aGk='\nb'foo' b'foob' b'foob' b'\\xfb\\xff\\xbf' b'\\xfb\\xff' True b'foob'\nb'' b'ME======' b'NBSWY3DP' b'AADQ4FI4EMVDCOB7IZGVIW3CNFYHO7UFRSJZVINIV63L3RGL2LM6BZ7O6X6A====' b'D1IMOR3F' b'hello' b'hello' b'hello' True\nb'01AB' b'\\x01\\xab' b'\\x01\\xab' b'BOu!rD]j7BEbo7' b'zGQ' b'<~BP@~>' b'hello world' b'Xk~0{Zy<MXa%^M' b\"hello world'6\\xa0\\xd3\" b'VPazd' True True\nb'AAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh8gISIjJCUmJygpKissLS4vMDEyMzQ1Njc4\\nOTo7\\n' b'\\x00\\x01\\x02\\x03' b'01ff' b'01-02-03' b'\\x01\\xff' b'\\xab\\xcd' b'aGk=\\n' b'aGk=' b'hi' 907060870 222957957 50018 b'6162' b'ab'\nb'HelloWorld' b'\\x86O\\xd2o\\xb5Y\\xf7['\nError: Invalid base64-encoded string: number of data characters (5) cannot be 1 more than a multiple of 4\nError: Only base64 data is allowed\nb'foo'\nError: Incorrect padding\nError: Non-base32 digit found\nError: Non-base16 digit found\nError: Non-base16 digit found\nError: Odd-length string\nError: Non-hexadecimal digit found\nTypeError: a bytes-like object is required, not 'str'\nValueError: Non-Ascii85 digit found: ~\nValueError: base85 overflow in hunk starting at byte 0\nValueError: string argument should contain only ASCII characters\n" ) && ok;

	return ok;
}

bool proof::python_reaches_the_system ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer system;
	base::writer slices;

	system.add ( "import posixpath as pp, ntpath as nt, os, time, sys\nprint(pp.join('a', 'b', 'c.txt'), pp.join('/a', '/b', 'c'), pp.join('a/', 'b'), pp.join('', 'x'), pp.split('/a/b/c.txt'), pp.split('/a'), pp.split('a'), pp.split('//x//'), pp.splitext('a/b.tar.gz'), pp.splitext('.bashrc'), pp.splitext('a/..b'), pp.splitext('x.'))\n" );
	system.add ( "print(pp.basename('/a/b/'), pp.dirname('/a/b/c'), pp.normpath('/a/./b/../c//d/'), pp.normpath('../x/../../y'), pp.normpath('//a//b'), pp.normpath('///a'), pp.normpath(''), pp.isabs('/x'), pp.isabs('x'), pp.relpath('/a/b/c', '/a/d'), pp.relpath('/a', '/a'), pp.commonprefix(['/usr/lib', '/usr/local']), pp.commonpath(['/usr/lib', '/usr/local']), pp.splitroot('//a/b'))\n" );
	system.add ( "print(nt.join('C:\\\\a', 'b'), nt.join('C:', 'x'), nt.join('a', 'D:\\\\y'), nt.join('C:\\\\a', '\\\\b'), nt.split('C:\\\\a\\\\b.txt'), nt.split('C:\\\\'), nt.splitdrive('C:\\\\x'), nt.splitdrive('\\\\\\\\srv\\\\share\\\\dir'), nt.normpath('C:/a/./b/../c'), nt.normpath('\\\\\\\\srv\\\\share\\\\..\\\\x'), nt.splitext('C:\\\\a.b\\\\c'), nt.basename('C:\\\\a\\\\b'), nt.dirname('C:\\\\a\\\\b'), nt.normcase('A/B'), nt.isabs('C:\\\\x'), nt.isabs('C:x'), nt.isabs('\\\\\\\\a\\\\b\\\\c'))\n" );
	system.add ( "base = 'build/py_os_probe'\nif pp.exists(base):\n    for root, dirs, files in os.walk(base, topdown=False):\n        for f in files:\n            os.remove(pp.join(root, f))\n        for d in dirs:\n            os.rmdir(pp.join(root, d))\n    os.rmdir(base)\nos.makedirs(base + '/inner/deep', exist_ok=True)\nwith open(base + '/a.txt', 'w') as f:\n" );
	system.add ( "    f.write('hello')\nwith open(base + '/inner/b.txt', 'w') as f:\n    f.write('12345678')\nprint(sorted(os.listdir(base)), pp.isdir(base + '/inner'), pp.isfile(base + '/a.txt'), pp.isfile(base + '/inner'), pp.exists(base + '/nope'), pp.getsize(base + '/inner/b.txt'), os.stat(base + '/a.txt').st_size)\nprint(sorted((root.replace('\\\\', '/'), sorted(dirs), sorted(files)) for root, dirs, files in os.walk(base)))\n" );
	system.add ( "print(sorted(e.name for e in os.scandir(base)), sorted(e.name for e in os.scandir(base) if e.is_dir()))\nos.rename(base + '/a.txt', base + '/c.txt')\nos.replace(base + '/c.txt', base + '/inner/b.txt')\nprint(sorted(os.listdir(base)), open(base + '/inner/b.txt').read())\nfor f in [lambda: os.remove(base + '/missing.txt'), lambda: os.rmdir(base + '/inner'), lambda: os.mkdir(base), lambda: os.listdir(base + '/inner/b.txt'), lambda: os.remove(base + '/inner'), lambda: os.stat('build/nowhere/x')]:\n" );
	system.add ( "    try:\n        print(repr(f()))\n    except OSError as e:\n        print(type(e).__name__ + ':', e, e.errno)\nos.remove(base + '/inner/b.txt')\nos.removedirs(base + '/inner/deep')\nprint(pp.exists(base + '/inner'), isinstance(os.getpid(), int), len(os.urandom(5)), os.cpu_count() > 0, 'PATH' in os.environ, os.getenv('NO_SUCH_VAR', 'dflt'), os.fspath('x'), sys.version_info >= (3, 8), sys.maxsize, sys.byteorder)\n" );
	system.add ( "t = time.gmtime(1700000000)\nprint(t, t.tm_year, t[1], tuple(t), time.gmtime(0), time.gmtime(-86401), time.gmtime(951782400).tm_yday, time.gmtime(4102444800))\nprint(time.strftime('%Y-%m-%d %H:%M:%S %a %A %b %B %j %p %I %y %w %U %W %%', t), time.strftime('%c|%x|%X', t), time.asctime(t), time.strftime('%e', time.gmtime(86400 * 3)))\n" );
	system.add ( "s = time.strptime('2024-03-15 13:45:09', '%Y-%m-%d %H:%M:%S')\nprint(s, time.strptime('15 Mar 24 01:02 PM', '%d %b %y %I:%M %p')[:6], time.strptime('2024 060', '%Y %j')[:3], time.strptime('Friday March 1 2024', '%A %B %d %Y')[:3])\nprint(abs(time.time() - time.time_ns() / 1e9) < 1, time.monotonic() <= time.monotonic(), isinstance(time.perf_counter(), float))\n" );
	system.add ( "for f in [lambda: time.strptime('2024-13', '%Y-%m-%d'), lambda: time.strptime('2024', '%Y extra'), lambda: time.strptime('2024x', '%Y')]:\n    try:\n        print(repr(f()))\n    except ValueError as e:\n        print('ValueError:', e)" );
	ok = py_gives ( system.get ( ), "a/b/c.txt /b/c a/b x ('/a/b', 'c.txt') ('/', 'a') ('', 'a') ('//x', '') ('a/b.tar', '.gz') ('.bashrc', '') ('a/..b', '') ('x', '.')\n /a/b /a/c/d ../../y //a/b /a . True False ../b/c . /usr/l /usr ('', '//', 'a/b')\nC:\\a\\b C:x D:\\y C:\\b ('C:\\\\a', 'b.txt') ('C:\\\\', '') ('C:', '\\\\x') ('\\\\\\\\srv\\\\share', '\\\\dir') C:\\a\\c \\\\srv\\share\\x ('C:\\\\a.b\\\\c', '') b C:\\a a\\b True False True\n['a.txt', 'inner'] True True False False 8 5\n[('build/py_os_probe', ['inner'], ['a.txt']), ('build/py_os_probe/inner', ['deep'], ['b.txt']), ('build/py_os_probe/inner/deep', [], [])]\n['a.txt', 'inner'] ['inner']\n['inner'] hello\nFileNotFoundError: [Errno 2] No such file or directory: 'build/py_os_probe/missing.txt' 2\nOSError: [Errno 39] Directory not empty: 'build/py_os_probe/inner' 39\nFileExistsError: [Errno 17] File exists: 'build/py_os_probe' 17\nNotADirectoryError: [Errno 20] Not a directory: 'build/py_os_probe/inner/b.txt' 20\nIsADirectoryError: [Errno 21] Is a directory: 'build/py_os_probe/inner' 21\nFileNotFoundError: [Errno 2] No such file or directory: 'build/nowhere/x' 2\nFalse True 5 True True dflt x True 9223372036854775807 little\ntime.struct_time(tm_year=2023, tm_mon=11, tm_mday=14, tm_hour=22, tm_min=13, tm_sec=20, tm_wday=1, tm_yday=318, tm_isdst=0) 2023 11 (2023, 11, 14, 22, 13, 20, 1, 318, 0) time.struct_time(tm_year=1970, tm_mon=1, tm_mday=1, tm_hour=0, tm_min=0, tm_sec=0, tm_wday=3, tm_yday=1, tm_isdst=0) time.struct_time(tm_year=1969, tm_mon=12, tm_mday=30, tm_hour=23, tm_min=59, tm_sec=59, tm_wday=1, tm_yday=364, tm_isdst=0) 60 time.struct_time(tm_year=2100, tm_mon=1, tm_mday=1, tm_hour=0, tm_min=0, tm_sec=0, tm_wday=4, tm_yday=1, tm_isdst=0)\n2023-11-14 22:13:20 Tue Tuesday Nov November 318 PM 10 23 2 46 46 % Tue Nov 14 22:13:20 2023|11/14/23|22:13:20 Tue Nov 14 22:13:20 2023  4\ntime.struct_time(tm_year=2024, tm_mon=3, tm_mday=15, tm_hour=13, tm_min=45, tm_sec=9, tm_wday=4, tm_yday=75, tm_isdst=-1) (2024, 3, 15, 13, 2, 0) (2024, 2, 29) (2024, 3, 1)\nTrue True True\nValueError: time data '2024-13' does not match format '%Y-%m-%d'\nValueError: time data '2024' does not match format '%Y extra'\nValueError: unconverted data remains: x\n" ) && ok;
	slices.add ( "s = slice(1, 5, 2)\nprint(s, slice(3), s.start, s.stop, s.step, [0,1,2,3,4,5,6][s], 'abcdef'[slice(2, None)], b'xyz'[slice(None, None, -1)], s.indices(4), slice(None, None, -1).indices(5), slice(-2, None).indices(5), s == slice(1, 5, 2))\nclass C:\n    def __getitem__(self, k):\n        return k\nprint(C()[1:2], C()[::3], C()[5], C()[1:2, 3])\n" );
	slices.add ( "d = {}\nd[1, 2] = 'p'\nprint(d, d[1, 2], d[(1, 2)], [1, 2, 3][1:], [1, 2, 3][:-1])" );
	ok = py_gives ( slices.get ( ), "slice(1, 5, 2) slice(None, 3, None) 1 5 2 [1, 3] cdef b'zyx' (1, 4, 2) (4, -1, -1) (3, 5, 1) True\nslice(1, 2, None) slice(None, None, 3) 5 (slice(1, 2, None), 3)\n{(1, 2): 'p'} p p [2, 3] [1, 2]\n" ) && ok;

	return ok;
}

bool proof::python_runs_datetime ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer dates;

	dates.add ( "from datetime import date, time, datetime, timedelta, timezone, UTC\nimport datetime as dtm\nd = date(2024, 3, 15)\nprint(d, repr(d), d.weekday(), d.isoweekday(), d.isocalendar(), d.toordinal(), date.fromordinal(738960), d.isoformat(), d.strftime('%A %d %B %Y %j'), d.replace(day=1), d + timedelta(days=20), d - date(2024, 1, 1), d - timedelta(weeks=2), date.fromisoformat('2024-02-29'), date.fromisocalendar(2024, 1, 1), d > date(2024, 3, 14), d.ctime())\n" );
	dates.add ( "print(date(2021, 1, 3).isocalendar(), date(2020, 12, 31).isocalendar(), date(2026, 1, 1).isocalendar(), {d: 1}[date(2024, 3, 15)], date.min, date.max, f'{d:%Y/%m}')\ntd = timedelta(days=1, hours=2, minutes=3, seconds=4, microseconds=5)\nprint(td, repr(td), td.total_seconds(), -td, abs(-td), td * 2, td / 2, td // 3, td / timedelta(hours=1), td % timedelta(hours=1), timedelta(0), repr(timedelta(0)), timedelta(seconds=-1), timedelta(days=-1, seconds=5), timedelta(hours=1.5), timedelta(milliseconds=1500), divmod(td, timedelta(hours=7)), bool(timedelta()), timedelta(weeks=1) > timedelta(days=6))\n" );
	dates.add ( "t = time(13, 45, 9, 123)\nprint(t, repr(t), t.isoformat('minutes'), t.isoformat('milliseconds'), time(1, 2), repr(time(1, 2, 3)), t.strftime('%H:%M:%S.%f %p'), time.fromisoformat('07:08:09.5'), t.replace(hour=0), time(12, tzinfo=timezone(timedelta(hours=-5))))\ndt = datetime(2024, 3, 15, 13, 45, 9, 500000)\n" );
	dates.add ( "print(dt, repr(dt), dt.date(), dt.time(), dt.isoformat(), dt.isoformat(' ', 'seconds'), dt.strftime('%Y-%m-%dT%H:%M:%S.%f %a %b %I%p %U'), dt + timedelta(hours=12), dt - datetime(2024, 1, 1), dt - timedelta(days=75), datetime.combine(d, t), datetime.fromisoformat('2024-03-15T13:45:09'), datetime.fromisoformat('2024-03-15 13:45:09.123456+02:00'))\n" );
	dates.add ( "print(datetime.strptime('2024-03-15 13:45:09', '%Y-%m-%d %H:%M:%S'), datetime.strptime('15/03/24 01:02 PM', '%d/%m/%y %I:%M %p'), datetime.strptime('2024-03-15 13:45:09.25', '%Y-%m-%d %H:%M:%S.%f'), datetime.strptime('2024-03-15T13:45:09+0530', '%Y-%m-%dT%H:%M:%S%z'), datetime.fromtimestamp(1700000000, timezone.utc), datetime.fromtimestamp(1700000000.25, UTC), datetime(2024, 1, 1, tzinfo=timezone.utc).timestamp(), datetime.utcfromtimestamp(0) if False else 0)\n" );
	dates.add ( "tz = timezone(timedelta(hours=5, minutes=30))\na = datetime(2024, 3, 15, 12, 0, tzinfo=tz)\nprint(a, repr(a), a.utcoffset(), a.tzname(), repr(tz), tz, timezone.utc, repr(timezone.utc), timezone(timedelta(hours=-3), 'BRT'), a.astimezone(timezone.utc), a.strftime('%z %Z %:z'), a == datetime(2024, 3, 15, 6, 30, tzinfo=timezone.utc), a - datetime(2024, 3, 15, 0, 0, tzinfo=timezone.utc), a.timetuple()[:6], datetime(2024, 3, 15, 13, 45).timetuple())\n" );
	dates.add ( "print(sorted([datetime(2024, 1, 2), datetime(2023, 5, 1), datetime(2024, 1, 1, 23)]), datetime.max, datetime.min, timedelta.max, timedelta.min, dtm.MINYEAR, dtm.MAXYEAR, datetime(2024, 2, 29).replace(year=2028), str(datetime(2024, 1, 1, 0, 0, 0, 1)))\nfor f in [lambda: date(2023, 2, 29), lambda: date(2024, 13, 1), lambda: date(0, 1, 1), lambda: time(24), lambda: datetime(2024, 1, 1, 0, 60), lambda: datetime(2024, 1, 1) < datetime(2024, 1, 1, tzinfo=UTC), lambda: datetime(2024, 1, 1) - datetime(2024, 1, 1, tzinfo=UTC), lambda: date.fromisoformat('2024-1-1'), lambda: datetime.strptime('2024', '%Y-%m'), lambda: timezone(timedelta(hours=24)), lambda: datetime(9999, 12, 31) + timedelta(days=1)]:\n" );
	dates.add ( "    try:\n        print(repr(f()))\n    except Exception as e:\n        print(type(e).__name__ + ':', e)" );
	ok = py_gives ( dates.get ( ), "2024-03-15 datetime.date(2024, 3, 15) 4 5 datetime.IsoCalendarDate(year=2024, week=11, weekday=5) 738960 2024-03-15 2024-03-15 Friday 15 March 2024 075 2024-03-01 2024-04-04 74 days, 0:00:00 2024-03-01 2024-02-29 2024-01-01 True Fri Mar 15 00:00:00 2024\ndatetime.IsoCalendarDate(year=2020, week=53, weekday=7) datetime.IsoCalendarDate(year=2020, week=53, weekday=4) datetime.IsoCalendarDate(year=2026, week=1, weekday=4) 1 0001-01-01 9999-12-31 2024/03\n1 day, 2:03:04.000005 datetime.timedelta(days=1, seconds=7384, microseconds=5) 93784.000005 -2 days, 21:56:55.999995 1 day, 2:03:04.000005 2 days, 4:06:08.000010 13:01:32.000002 8:41:01.333335 26.0511111125 0:03:04.000005 0:00:00 datetime.timedelta(0) -1 day, 23:59:59 -1 day, 0:00:05 1:30:00 0:00:01.500000 (3, datetime.timedelta(seconds=18184, microseconds=5)) False True\n13:45:09.000123 datetime.time(13, 45, 9, 123) 13:45 13:45:09.000 01:02:00 datetime.time(1, 2, 3) 13:45:09.000123 PM 07:08:09.500000 00:45:09.000123 12:00:00-05:00\n2024-03-15 13:45:09.500000 datetime.datetime(2024, 3, 15, 13, 45, 9, 500000) 2024-03-15 13:45:09.500000 2024-03-15T13:45:09.500000 2024-03-15 13:45:09 2024-03-15T13:45:09.500000 Fri Mar 01PM 10 2024-03-16 01:45:09.500000 74 days, 13:45:09.500000 2023-12-31 13:45:09.500000 2024-03-15 13:45:09.000123 2024-03-15 13:45:09 2024-03-15 13:45:09.123456+02:00\n2024-03-15 13:45:09 2024-03-15 13:02:00 2024-03-15 13:45:09.250000 2024-03-15 13:45:09+05:30 2023-11-14 22:13:20+00:00 2023-11-14 22:13:20.250000+00:00 1704067200.0 0\n2024-03-15 12:00:00+05:30 datetime.datetime(2024, 3, 15, 12, 0, tzinfo=datetime.timezone(datetime.timedelta(seconds=19800))) 5:30:00 UTC+05:30 datetime.timezone(datetime.timedelta(seconds=19800)) UTC+05:30 UTC datetime.timezone.utc BRT 2024-03-15 06:30:00+00:00 +0530 UTC+05:30 +05:30 True 6:30:00 (2024, 3, 15, 12, 0, 0) time.struct_time(tm_year=2024, tm_mon=3, tm_mday=15, tm_hour=13, tm_min=45, tm_sec=0, tm_wday=4, tm_yday=75, tm_isdst=-1)\n[datetime.datetime(2023, 5, 1, 0, 0), datetime.datetime(2024, 1, 1, 23, 0), datetime.datetime(2024, 1, 2, 0, 0)] 9999-12-31 23:59:59.999999 0001-01-01 00:00:00 999999999 days, 23:59:59.999999 -999999999 days, 0:00:00 1 9999 2028-02-29 00:00:00 2024-01-01 00:00:00.000001\nValueError: day 29 must be in range 1..28 for month 2 in year 2023\nValueError: month must be in 1..12, not 13\nValueError: year must be in 1..9999, not 0\nValueError: hour must be in 0..23, not 24\nValueError: minute must be in 0..59, not 60\nTypeError: can't compare offset-naive and offset-aware datetimes\nTypeError: can't subtract offset-naive and offset-aware datetimes\nValueError: Invalid isoformat string: '2024-1-1'\nValueError: time data '2024' does not match format '%Y-%m'\nValueError: offset must be a timedelta strictly between -timedelta(hours=24) and timedelta(hours=24), not datetime.timedelta(days=1)\nOverflowError: date value out of range\n" ) && ok;

	base::writer keys;

	keys.add ( "class P:\n    def __init__(self, x):\n        self.x = x\n    def __eq__(self, o):\n        return isinstance(o, P) and self.x == o.x\n    def __hash__(self):\n        return hash(self.x)\n    def __repr__(self):\n        return 'P(' + str(self.x) + ')'\nd = {P(1): 'a', P(2): 'b'}\nd[P(1)] = 'c'\nprint(d, d.get(P(2)), d.get(P(3), 'no'), P(1) in d, d.setdefault(P(4), 'd'), d.pop(P(2)), len(d))\n" );
	keys.add ( "del d[P(1)]\nprint(d, {P(1), P(1), P(2)} == {P(2), P(1)}, len({P(5), P(5)}), (P(1), 2) in {(P(1), 2): 0})\nclass Q:\n    pass\nq = Q()\nprint({q: 1}[q], len({Q(), Q()}))" );
	ok = py_gives ( keys.get ( ), "{P(1): 'c', P(4): 'd'} b no True d b 2\n{P(4): 'd'} True 1 True\n1 2\n" ) && ok;
	return ok;
}

bool proof::python_runs_re ( ) {
	comp::project_reset ( );

	bool ok = true;

	base::writer patterns;

	patterns.add ( "import re\n\nprint(re.search(r\"(\\d+)-(\\d+)\", \"call 555-1234 now\"))\nm = re.match(r\"(?P<first>\\w+) (?P<last>\\w+)\", \"Jane Doe rest\")\nprint(m.group(0), m.group(1), m.group(\"last\"), m.groups(), m.groupdict())\nprint(m.span(), m.start(\"last\"), m.end(2), m.lastindex, m.lastgroup, m.pos, m.endpos)\nprint(m[0], m[\"first\"], m.re.pattern, m.string)\n" );
	patterns.add ( "print(re.fullmatch(r\"a+\", \"aaa\"), re.fullmatch(r\"a+\", \"aab\"))\nprint(re.findall(r\"\\d+\", \"a1b22c333\"))\nprint(re.findall(r\"(\\w)(\\d)\", \"a1 b2 c3\"))\nprint(re.findall(r\"(\\w)\\d\", \"a1 b2 c3\"))\nprint([m.span() for m in re.finditer(r\"o\", \"foo boo\")])\nprint(re.sub(r\"x*\", \"-\", \"abxd\"))\nprint(re.sub(r\"(\\w+)@(\\w+)\", r\"\\2 at \\1\", \"joe@site and ann@web\"))\n" );
	patterns.add ( "print(re.sub(r\"(?P<w>\\w+)\", r\"<\\g<w>>\", \"hi there\"))\nprint(re.sub(r\"\\d\", lambda m: str(int(m.group()) * 2), \"a1b2c9\"))\nprint(re.subn(r\"a\", \"b\", \"banana\"))\nprint(re.sub(r\"a\", \"b\", \"banana\", count=2))\nprint(re.split(r\"\\W+\", \"Words, words, words.\"))\nprint(re.split(r\"(\\W+)\", \"Words, words, words.\"))\nprint(re.split(r\"\\W+\", \"Words, words, words.\", maxsplit=1))\n" );
	patterns.add ( "print(re.split(r\"x*\", \"axbc\"))\nprint(re.split(r\"(a)|(b)\", \"1a2b3\"))\nprint(re.escape(\"a.b*c (d) [e] {f} ^$ | \\\\ ? + - # & ~ space\\ttab\"))\np = re.compile(r\"(?i)hello\\s+(world)\")\nprint(p, p.pattern, p.flags, p.groups, p.groupindex)\nprint(p.search(\"say HELLO   World!\"))\nprint(re.compile(\"a\", re.I | re.M))\n" );
	patterns.add ( "print(re.I, re.I | re.S, int(re.M), re.X.value)\nprint(re.search(r\"^b\", \"a\\nb\"), re.search(r\"^b\", \"a\\nb\", re.M))\nprint(re.search(r\"a$\", \"a\\n\"), re.search(r\"a\\Z\", \"a\\n\"), re.search(r\"a$\", \"a\\nb\", re.M))\nprint(re.findall(r\"^\\w\", \"ab\\ncd\\nef\", re.M))\nprint(re.search(r\"a.c\", \"a\\nc\"), re.search(r\"a.c\", \"a\\nc\", re.S), re.search(r\"a.c\", \"a\\rc\"))\n" );
	patterns.add ( "print(re.findall(r\"(?x) \\d+ # digits\\n  [a-z]\", \"12a 3b\"))\nprint(re.search(r\"(?>a+)b\", \"aaab\"), re.search(r\"(?>a+)ab\", \"aaab\"))\nprint(re.search(r\"a++b\", \"aaab\"), re.search(r\"a*+a\", \"aaa\"))\nprint(re.search(r\"(a)?(?(1)b|c)\", \"ab\"), re.search(r\"(a)?(?(1)b|c)\", \"c\"))\nprint(re.search(r\"(?P<q>['\\\"])(.*?)(?P=q)\", \"say 'hi' now\"))\n" );
	patterns.add ( "print(re.search(r\"(?<=\\$)\\d+\", \"cost $42\"), re.search(r\"(?<!\\$)\\b\\d+\", \"cost $42 or 17\"))\nprint(re.search(r\"\\bfoo\\b\", \"a foo b\"), re.search(r\"\\Bfoo\", \"afoo\"))\nprint(re.findall(r\"\\w+\", \"h\303\251llo w\303\266rld \346\227\245\346\234\254\"), re.findall(r\"\\w+\", \"h\303\251llo w\303\266rld\", re.A))\nprint(re.findall(r\"\\d\", \"1\331\2435\"), re.findall(r\"\\d\", \"1\331\2435\", re.ASCII))\n" );
	patterns.add ( "print(re.findall(r\"\\s\", \"a b\302\240c\342\200\203d\"))\nprint(re.search(r\"\303\211COLE\", \"\303\251cole\", re.I))\nprint(re.findall(rb\"\\d+\", b\"a1b22\"), re.sub(rb\"a\", b\"x\", b\"banana\"))\nprint(re.search(rb\"(\\w+)\", b\"hi there\").group(1))\nprint(re.match(r\"a{2,3}\", \"aaaa\"), re.match(r\"a{,2}\", \"aaa\"), re.match(r\"a{2}\", \"a\"))\nprint(re.findall(r\"[]a]\", \"]a]\"), re.findall(r\"[^]]\", \"a]b\"))\n" );
	patterns.add ( "print(re.findall(r\"[\\w.-]+@[\\w.-]+\", \"x a.b-c@d.org y\"))\nprint(re.search(r\"(a)(b)?\", \"ac\").groups(), re.search(r\"(a)(b)?\", \"ac\").groups(\"-\"))\nprint(re.search(r\"(?P<x>a)(?P<y>b)?\", \"ac\").groupdict(\"none\"))\nprint(re.search(r\"(a)|(b)\", \"b\").lastindex, re.search(r\"(a)|(b)\", \"b\").span(1))\nm = re.search(r\"(\\w+) (\\w+)\", \"hello world\")\n" );
	patterns.add ( "print(m.expand(r\"\\2 \\1\"), m.regs, m.group(1, 2), bool(m))\nprint(re.compile(r\"\\d\").search(\"ab3\", 1, 3), re.compile(r\"^a\").search(\"ba\", 1))\nprint(re.compile(r\"a$\").search(\"ab\", 0, 1))\nprint(re.sub(r\"(a)|b\", r\"[\\1]\", \"ab\"))\nprint(re.sub(\"\", \"-\", \"abc\"))\nprint(re.findall(r\"\", \"ab\"))\nprint(re.sub(r\"\\s+\", \" \", \"  many   spaces  here \"))\n" );
	patterns.add ( "print(re.findall(r\"(?i)[a-c]+\", \"ABCabcxyz\"))\nprint(re.findall(r\"(?s:.)\\n|(?-s:a.)\", \"x\\nab\"))\nprint(re.findall(r\"(?i:a)b\", \"AbAB\"))\nprint(re.sub(r\"(\\d+)\", r\"\\g<1>0\", \"5 and 7\"))\nprint(re.findall(r\"\\x41B\\U00000043\\101\\0\", \"ABCA\\x00\"))\nprint(re.purge(), re.NOFLAG, re.compile(r\"a|b\").match(\"b\").group())\n" );
	patterns.add ( "print(repr(re.compile(r\"\\d+\", re.VERBOSE | re.ASCII)))\nprint(re.split(r\"\\b\", \"a b\"))\nprint(re.search(r\"(?#comment)x\", \"yx\"))\nprint(re.findall(r\"a|ab|abc\", \"abc\"), re.findall(r\"(?:ab)+\", \"ababab abab\"))\nprint(re.match(r\"(a*)*b\", \"aaab\"), re.match(r\"(a|b)*?c\", \"abac\"))\nprint(re.fullmatch(r\"(?:\\d{3}-)?\\d{4}\", \"555-1234\"))\n" );
	patterns.add ( "print(re.Pattern, re.Match, re.error)\nprint(isinstance(p, re.Pattern), type(m).__name__)" );
	ok = py_gives ( patterns.get ( ), "<re.Match object; span=(5, 13), match='555-1234'>\nJane Doe Jane Doe ('Jane', 'Doe') {'first': 'Jane', 'last': 'Doe'}\n(0, 8) 5 8 2 last 0 13\nJane Doe Jane (?P<first>\\w+) (?P<last>\\w+) Jane Doe rest\n<re.Match object; span=(0, 3), match='aaa'> None\n['1', '22', '333']\n[('a', '1'), ('b', '2'), ('c', '3')]\n['a', 'b', 'c']\n[(1, 2), (2, 3), (5, 6), (6, 7)]\n-a-b--d-\nsite at joe and web at ann\n<hi> <there>\na2b4c18\n('bbnbnb', 3)\nbbnbna\n['Words', 'words', 'words', '']\n['Words', ', ', 'words', ', ', 'words', '.', '']\n['Words', 'words, words.']\n['', 'a', '', 'b', 'c', '']\n['1', 'a', None, '2', None, 'b', '3']\na\\.b\\*c\\ \\(d\\)\\ \\[e\\]\\ \\{f\\}\\ \\^\\$\\ \\|\\ \\\\\\ \\?\\ \\+\\ \\-\\ \\#\\ \\&\\ \\~\\ space\\\011tab\nre.compile('(?i)hello\\\\s+(world)', re.IGNORECASE) (?i)hello\\s+(world) 34 1 {}\n<re.Match object; span=(4, 17), match='HELLO   World'>\nre.compile('a', re.IGNORECASE|re.MULTILINE)\nre.IGNORECASE re.IGNORECASE|re.DOTALL 8 64\nNone <re.Match object; span=(2, 3), match='b'>\n<re.Match object; span=(0, 1), match='a'> None <re.Match object; span=(0, 1), match='a'>\n['a', 'c', 'e']\nNone <re.Match object; span=(0, 3), match='a\\nc'> <re.Match object; span=(0, 3), match='a\\rc'>\n['12', '3']\n<re.Match object; span=(0, 4), match='aaab'> None\n<re.Match object; span=(0, 4), match='aaab'> None\n<re.Match object; span=(0, 2), match='ab'> <re.Match object; span=(0, 1), match='c'>\n<re.Match object; span=(4, 8), match=\"'hi'\">\n<re.Match object; span=(6, 8), match='42'> <re.Match object; span=(12, 14), match='17'>\n<re.Match object; span=(2, 5), match='foo'> <re.Match object; span=(1, 4), match='foo'>\n['h\303\251llo', 'w\303\266rld', '\346\227\245\346\234\254'] ['h', 'llo', 'w', 'rld']\n['1', '\331\243', '5'] ['1', '5']\n[' ', '\\xa0', '\\u2003']\n<re.Match object; span=(0, 5), match='\303\251cole'>\n[b'1', b'22'] b'bxnxnx'\nb'hi'\n<re.Match object; span=(0, 3), match='aaa'> <re.Match object; span=(0, 2), match='aa'> None\n[']', 'a', ']'] ['a', 'b']\n['a.b-c@d.org']\n('a', None) ('a', '-')\n{'x': 'a', 'y': 'none'}\n2 (-1, -1)\nworld hello ((0, 11), (0, 5), (6, 11)) ('hello', 'world') True\n<re.Match object; span=(2, 3), match='3'> None\n<re.Match object; span=(0, 1), match='a'>\n[a][]\n-a-b-c-\n['', '', '']\n many spaces here \n['ABCabc']\n['x\\n', 'ab']\n['Ab']\n50 and 70\n['ABCA\\x00']\nNone re.NOFLAG b\nre.compile('\\\\d+', re.VERBOSE|re.ASCII)\n['', 'a', ' ', 'b', '']\n<re.Match object; span=(1, 2), match='x'>\n['a'] ['ababab', 'abab']\n<re.Match object; span=(0, 4), match='aaab'> <re.Match object; span=(0, 4), match='abac'>\n<re.Match object; span=(0, 8), match='555-1234'>\n<class 're.Pattern'> <class 're.Match'> <class 're.PatternError'>\nTrue Match\n" ) && ok;

	base::writer errors;

	errors.add ( "import re\n\ncases = [\n    \"(\", \")\", \"a)\", \"[a\", \"[z-a]\", \"*\", \"a**\", \"a{3,2}\", \"\\\\\", \"\\\\q\", \"(?P<1a>x)\", \"(?P<n>a)(?P<n>b)\",\n    \"(?P=nope)\", \"\\\\2(a)\", \"(a)\\\\2\", \"(?<=a+)b\", \"(?<n>a)\", \"(?Px)\", \"(?\", \"(?z)\", \"a(?i)b\", \"(?(2)a|b)\",\n    \"(?(1)a|b|c)\", \"(?P<n\", \"[\\\\d-z]\", \"x{2}{3}\", \"\\\\x4\", \"\\\\u12\", \"\\\\U1234567\", \"(?i\", \"(?#abc\",\n" );
	errors.add ( "    \"a{1,2\", \"(?<!a|bc)d\", \"\\\\k<n>\", \"(?L)a\", \"(?au)a\", \"(?-q:a)\", \"(?i-i:a)\", \"[]\", \"(?P>x)\", \"\\\\8\",\n    \"a|*\", \"(*)\", \"\\\\N{nope}\", \"(?x)a\\n(\", \"x{99999999999}\", \"[a-\\\\d]\",\n]\nfor pattern in cases:\n    try:\n        made = re.compile(pattern)\n        print(\"ok\", repr(pattern), made.groups)\n    except (re.error, OverflowError) as error:\n" );
	errors.add ( "        if not isinstance(error, re.error):\n            print(\"overflow\", repr(pattern), error)\n            continue\n        print(\"error\", repr(pattern), \"|\", error, \"|\", error.msg, error.pos, error.lineno, error.colno)\n\ntry:\n    re.sub(\"(a)\", \"\\\\2\", \"a\")\nexcept re.error as error:\n    print(error)\ntry:\n" );
	errors.add ( "    re.sub(\"(a)\", \"\\\\g<x>\", \"a\")\nexcept IndexError as error:\n    print(\"IndexError\", error)\ntry:\n    re.sub(\"(a)\", \"\\\\q\", \"a\")\nexcept re.error as error:\n    print(error)\ntry:\n    re.sub(\"(a)\", \"\\\\g<1\", \"a\")\nexcept re.error as error:\n    print(error)\ntry:\n    re.search(\"a\", b\"a\")\nexcept TypeError as error:\n" );
	errors.add ( "    print(error)\ntry:\n    re.search(b\"a\", \"a\")\nexcept TypeError as error:\n    print(error)\ntry:\n    re.compile(\"a\", re.LOCALE)\nexcept ValueError as error:\n    print(error)\ntry:\n    re.search(\"(a)\", \"a\").group(3)\nexcept IndexError as error:\n    print(\"IndexError\", error)\ntry:\n    re.search(\"(a)\", \"a\").group(\"zz\")\n" );
	errors.add ( "except IndexError as error:\n    print(\"IndexError\", error)\nprint(re.sub(\"(a)|(b)\", \"[\\\\2]\", \"ab\"))\nprint(re.sub(\"a\", \"\\\\n\\\\t\\\\\\\\\", \"xa\"))\nprint(re.error(\"custom\", \"pat\", 1))" );
	ok = py_gives ( errors.get ( ), "error '(' | missing ), unterminated subpattern at position 0 | missing ), unterminated subpattern 0 1 1\nerror ')' | unbalanced parenthesis at position 0 | unbalanced parenthesis 0 1 1\nerror 'a)' | unbalanced parenthesis at position 1 | unbalanced parenthesis 1 1 2\nerror '[a' | unterminated character set at position 0 | unterminated character set 0 1 1\nerror '[z-a]' | bad character range z-a at position 1 | bad character range z-a 1 1 2\nerror '*' | nothing to repeat at position 0 | nothing to repeat 0 1 1\nerror 'a**' | multiple repeat at position 2 | multiple repeat 2 1 3\nerror 'a{3,2}' | min repeat greater than max repeat at position 2 | min repeat greater than max repeat 2 1 3\nerror '\\\\' | bad escape (end of pattern) at position 0 | bad escape (end of pattern) 0 1 1\nerror '\\\\q' | bad escape \\q at position 0 | bad escape \\q 0 1 1\nerror '(?P<1a>x)' | bad character in group name '1a' at position 4 | bad character in group name '1a' 4 1 5\nerror '(?P<n>a)(?P<n>b)' | redefinition of group name 'n' as group 2; was group 1 at position 12 | redefinition of group name 'n' as group 2; was group 1 12 1 13\nerror '(?P=nope)' | unknown group name 'nope' at position 4 | unknown group name 'nope' 4 1 5\nerror '\\\\2(a)' | invalid group reference 2 at position 1 | invalid group reference 2 1 1 2\nerror '(a)\\\\2' | invalid group reference 2 at position 4 | invalid group reference 2 4 1 5\nerror '(?<=a+)b' | look-behind requires fixed-width pattern | look-behind requires fixed-width pattern None None None\nerror '(?<n>a)' | unknown extension ?<n at position 1 | unknown extension ?<n 1 1 2\nerror '(?Px)' | unknown extension ?Px at position 1 | unknown extension ?Px 1 1 2\nerror '(?' | unexpected end of pattern at position 2 | unexpected end of pattern 2 1 3\nerror '(?z)' | unknown extension ?z at position 1 | unknown extension ?z 1 1 2\nerror 'a(?i)b' | global flags not at the start of the expression at position 1 | global flags not at the start of the expression 1 1 2\nerror '(?(2)a|b)' | invalid group reference 2 at position 3 | invalid group reference 2 3 1 4\nerror '(?(1)a|b|c)' | conditional backref with more than two branches at position 8 | conditional backref with more than two branches 8 1 9\nerror '(?P<n' | missing >, unterminated name at position 4 | missing >, unterminated name 4 1 5\nerror '[\\\\d-z]' | bad character range \\d-z at position 1 | bad character range \\d-z 1 1 2\nerror 'x{2}{3}' | multiple repeat at position 4 | multiple repeat 4 1 5\nerror '\\\\x4' | incomplete escape \\x4 at position 0 | incomplete escape \\x4 0 1 1\nerror '\\\\u12' | incomplete escape \\u12 at position 0 | incomplete escape \\u12 0 1 1\nerror '\\\\U1234567' | incomplete escape \\U1234567 at position 0 | incomplete escape \\U1234567 0 1 1\nerror '(?i' | missing -, : or ) at position 3 | missing -, : or ) 3 1 4\nerror '(?#abc' | missing ), unterminated comment at position 0 | missing ), unterminated comment 0 1 1\nok 'a{1,2' 0\nerror '(?<!a|bc)d' | look-behind requires fixed-width pattern | look-behind requires fixed-width pattern None None None\nerror '\\\\k<n>' | bad escape \\k at position 0 | bad escape \\k 0 1 1\nerror '(?L)a' | bad inline flags: cannot use 'L' flag with a str pattern at position 3 | bad inline flags: cannot use 'L' flag with a str pattern 3 1 4\nerror '(?au)a' | bad inline flags: flags 'a', 'u' and 'L' are incompatible at position 4 | bad inline flags: flags 'a', 'u' and 'L' are incompatible 4 1 5\nerror '(?-q:a)' | unknown flag at position 3 | unknown flag 3 1 4\nerror '(?i-i:a)' | bad inline flags: flag turned on and off at position 5 | bad inline flags: flag turned on and off 5 1 6\nerror '[]' | unterminated character set at position 0 | unterminated character set 0 1 1\nerror '(?P>x)' | unknown extension ?P> at position 1 | unknown extension ?P> 1 1 2\nerror '\\\\8' | invalid group reference 8 at position 1 | invalid group reference 8 1 1 2\nerror 'a|*' | nothing to repeat at position 2 | nothing to repeat 2 1 3\nerror '(*)' | nothing to repeat at position 1 | nothing to repeat 1 1 2\nerror '\\\\N{nope}' | undefined character name 'nope' at position 0 | undefined character name 'nope' 0 1 1\nerror '(?x)a\\n(' | missing ), unterminated subpattern at position 6 (line 2, column 1) | missing ), unterminated subpattern 6 2 1\noverflow 'x{99999999999}' the repetition number is too large\nerror '[a-\\\\d]' | bad character range a-\\d at position 1 | bad character range a-\\d 1 1 2\ninvalid group reference 2 at position 1\nIndexError unknown group name 'x'\nbad escape \\q at position 0\nmissing >, unterminated name at position 3\ncannot use a string pattern on a bytes-like object\ncannot use a bytes pattern on a string-like object\ncannot use LOCALE flag with a str pattern\nIndexError no such group\nIndexError no such group\n[][b]\nx\n\011\\\ncustom at position 1\n" ) && ok;

	base::writer edges;

	edges.add ( "import re\n\nm = re.search(r\"((a)b)(c)?\", \"abd\")\nprint(m.lastindex, m.lastgroup, m.regs)\nm = re.search(r\"(?P<outer>(?P<inner>x))\", \"x\")\nprint(m.lastindex, m.lastgroup)\nm = re.search(r\"(a)()\", \"a\")\nprint(m.lastindex)\nprint(re.search(r\"(?:(a)|(b))+\", \"ab\").lastindex, re.search(r\"(?:(a)|(b))+\", \"ba\").lastindex)\n" );
	edges.add ( "print([m.span() for m in re.finditer(r\"\303\251|\346\227\245\", \"a\303\251\346\227\245b\346\227\245\")])\nprint(re.search(r\"(?<=\303\251)x\", \"\303\251x\").span(), re.sub(r\"(?<=\346\227\245)\346\234\254\", \"!\", \"\346\227\245\346\234\254\346\234\254\"))\nprint(re.findall(r\"(?i)stra\303\237e\", \"STRASSE stra\303\237e STRA\341\272\236E\"))\nprint(re.findall(r\"(?i)[\303\240-\303\277]+\", \"\303\200\303\211\303\216 \303\265\303\274\"), re.findall(r\"(?i)\317\203\", \"\316\243\317\203\317\202\"))\nprint(re.fullmatch(r\"a{0,40000}\", \"a\" * 30000) is not None, len(re.match(r\"(?:ab){3,}\", \"ab\" * 50).group()))\n" );
	edges.add ( "print(re.match(r\"x{2,5}?\", \"xxxxx\").group(), re.match(r\"x{2,5}+x\", \"xxxxx\"), re.match(r\"(?:x{20,30})+?y\", \"x\" * 45 + \"y\"))\nprint(re.findall(r\"\\d{3,}\", \"12 1234 123456789 12345\"))\nprint(re.sub(r\"(\\w+)\", r\"\\g<0>!\", \"hi you\"), re.sub(r\"a|(b)\", r\"[\\1]\", \"ab\"))\nprint(re.split(r\"(?=b)\", \"abcbd\"), re.split(r\"$\", \"a\\nb\\n\", flags=re.M))\n" );
	edges.add ( "print(re.findall(r\"$\", \"a\\nb\\n\"), re.findall(r\"$\", \"a\\nb\\n\", re.M), re.findall(r\"^\", \"a\\nb\\n\", re.M))\nprint(re.findall(r\"\\Z\", \"a\\n\"), re.search(r\"a\\z\", \"a\"))\nprint(re.search(r\"(?P<n>a)(?(n)b|c)\", \"ab\"), re.search(r\"(?P<n>a)?(?(n)b|c)\", \"c\"))\nprint(re.findall(r\"(?s:a.b)|a.b\", \"a\\nb a-b\"), re.findall(r\"(?m:^x)|y$\", \"x\\nx y\\ny\"))\n" );
	edges.add ( "print(re.findall(r\"\"\"(?x)\n    (\\d+)   # number\n    \\s*     # gap\n    ([a-z]+) # word\n\"\"\", \"12 ab 3cd\"))\nprint(re.sub(r\"\\s+\", \" \", \"a\343\200\200b\342\200\250c\\x1cd\"))\nprint(re.findall(r\"\\b\\w+\\b\", \"\346\227\245\346\234\254 \350\252\236 caf\303\251\"), re.findall(r\"\\B\\w\", \"ab cd\"))\nprint(re.escape(b\"a.b\"), re.escape(\"\346\227\245.\346\234\254\"))\nprint(re.findall(rb\"[\\x80-\\xff]+\", b\"a\\xe9\\xff b\"), re.sub(rb\"(?i)A\", b\"z\", b\"aA\\xc1\"))\n" );
	edges.add ( "print(re.match(r\"(a)|b\", \"b\").groups(), re.match(r\"(a)|b\", \"b\").group(1))\np = re.compile(r\"(\\w)(\\w)?\")\nprint(p.sub(lambda m: m.group(2) or \"-\", \"abc\"), p.subn(\"\", \"abc\"))\nprint(re.search(r\"o\", \"foo\", 2) if False else re.compile(\"o\").search(\"foo\", 2).span())\nprint(re.compile(r\"\\w+\").findall(\"one two three\", 4, 10))\n" );
	edges.add ( "print(list(re.finditer(r\"(\\w)\", \"ab\"))[1].group(1), re.compile(\"a\").match(\"ba\", 1).span())\nprint(re.sub(r\"(?m)^\\s+|\\s+$\", \"\", \"  a  \\n  b  \"))\nprint(re.sub(\"x*\", \"-\", \"abc\", count=2), re.split(\"x*\", \"axbc\", maxsplit=1), re.split(\"a\", \"bab\", maxsplit=-1))\nprint(re.findall(r\"(a)(b)?\", \"ab a\"), re.findall(r\"a*?\", \"aa\"))\n" );
	edges.add ( "print(re.search(\"(?a)\\\\w+\", \"h\303\251llo\").group(), re.search(\"\\\\w+\", \"h\303\251llo\", re.A).group())\nprint(re.compile(\"(?i)a\") == re.compile(\"(?i)a\"), re.compile(\"a\") == re.compile(\"a\", re.I))\nprint(re.compile(\"a\") is re.compile(\"a\"), hash(re.compile(\"x\")) == hash(re.compile(\"x\")))\nprint(repr(re.compile(\"x\" * 250))[:30], len(repr(re.compile(\"x\" * 250))))\n" );
	edges.add ( "print(re.I == 2, re.I | 4, 2 | re.I, ~re.I, re.I & re.I, re.M + re.I, int(re.S), f\"{re.I}\", \"%d\" % re.I)\nprint(re.compile(\"a\", flags=re.I | re.M).flags, re.compile(b\"a\").flags, re.compile(\"a\", re.A).flags)\nprint(re.template if hasattr(re, \"template\") else \"no template\")" );
	ok = py_gives ( edges.get ( ), "1 None ((0, 2), (0, 2), (0, 1), (-1, -1))\n1 outer\n2\n2 1\n[(1, 2), (2, 3), (4, 5)]\n(1, 2) \346\227\245!\346\234\254\n['stra\303\237e', 'STRA\341\272\236E']\n['\303\200\303\211\303\216', '\303\265\303\274'] ['\316\243', '\317\203', '\317\202']\nTrue 100\nxx None <re.Match object; span=(0, 46), match='xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxy'>\n['1234', '123456789', '12345']\nhi! you! [][b]\n['a', 'bc', 'bd'] ['a', '\\nb', '\\n', '']\n['', ''] ['', '', ''] ['', '', '']\n[''] <re.Match object; span=(0, 1), match='a'>\n<re.Match object; span=(0, 2), match='ab'> <re.Match object; span=(0, 1), match='c'>\n['a\\nb', 'a-b'] ['x', 'x', 'y']\n[('12', 'ab'), ('3', 'cd')]\na b c d\n['\346\227\245\346\234\254', '\350\252\236', 'caf\303\251'] ['b', 'd']\nb'a\\\\.b' \346\227\245\\.\346\234\254\n[b'\\xe9\\xff'] b'zz\\xc1'\n(None,) None\nb- ('', 2)\n(2, 3)\n['two', 'th']\nb (1, 2)\na\nb\n-a-bc ['', 'axbc'] ['bab']\n[('a', 'b'), ('a', '')] ['', 'a', '', 'a', '']\nh h\nTrue False\nTrue True\nre.compile('xxxxxxxxxxxxxxxxxx 212\nTrue re.IGNORECASE|re.LOCALE re.IGNORECASE re.ASCII|re.LOCALE|re.UNICODE|re.MULTILINE|re.DOTALL|re.VERBOSE|re.DEBUG|0x1 re.IGNORECASE 10 16 re.IGNORECASE 2\n42 0 256\nno template\n" ) && ok;

	return ok;
}

bool proof::python_knows_unicode ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer unicode;

	unicode.add ( "import re\nwords = [\"stra\303\237e\", \"\307\205ungla\", \"\307\206\", \"\316\243\316\212\316\243\316\245\316\246\316\237\316\243\", \"\341\275\210\316\224\316\245\316\243\316\243\316\225\316\216\316\243\", \"\341\276\263\", \"\304\260stanbul\", \"\357\254\201ne \357\254\202ow\", \"\305\211\", \"\307\260\", \"\316\220\", \"\341\216\240\341\217\270\", \"\352\255\260\", \"\342\222\266\342\223\220\", \"\357\275\201\357\275\202\357\275\203\357\274\241\357\274\242\357\274\243\", \"\360\220\220\200\360\220\220\250\", \"\341\262\200\", \"\305\277\", \"K\", \"\303\205\", \"\316\251\", \"\342\205\260\342\205\241\", \"\343\204\261\", \"\307\210\", \"\312\260\", \"\341\265\203\", \"\341\203\220 \341\262\220\", \"\352\236\265\352\236\264\", \"\304\277\", \"\304\261\", \"\317\220\317\221\317\225\317\226\317\260\317\261\317\265\", \"\341\272\236\", \"\302\265\"]\nfor w in words:\n    print(repr(w), w.upper(), w.lower(), w.title(), w.capitalize(), w.swapcase(), w.casefold(), w.isupper(), w.islower(), w.istitle(), w.isalpha(), w.isprintable())\n" );
	unicode.add ( "print(\"\316\221\316\243 \316\221\316\243. \316\221 \316\243 \316\221\316\243\316\221 \316\243.\316\243\".lower(), \"\341\275\210\316\224\316\245\316\243\316\243\316\225\316\216\316\243'\".lower(), \"\316\243\".lower(), \"A\316\243\314\201b\".lower())\nsamples = [\"\331\243\", \"\331\241\331\242\331\243\", \"\302\262\", \"\342\221\240\", \"\342\205\247\", \"\302\275\", \"\344\270\211\", \"\360\235\237\230\360\235\237\231\", \"\337\200\", \"\341\255\220\", \"\340\251\254\", \"\340\265\246\", \"\340\257\260\", \"\352\230\240\", \"\360\221\201\246\"]\nfor s in samples:\n    print(repr(s), s.isdecimal(), s.isdigit(), s.isnumeric(), s.isalnum(), s.isidentifier())\nprint(int(\"\331\243\331\244\"), int(\" \342\200\203\331\241\331\242 \"), float(\"\331\241.\331\245\"), int(\"\331\241\331\242\", 16), float(\" -inf \"), float(\"+NaN\"))\n" );
	unicode.add ( "for t in [\"\341\232\200\", \"\341\240\216\", \"\342\200\213\", \"\342\200\250\", \"\\x1c\", \"\\x85\", \"\343\200\200\", \"\357\273\277\", \"\302\255\", \"\315\270\", \"\\U000e0001\", \"\356\200\200\", \"\342\201\246\"]:\n    print(repr(t), t.isspace(), t.isprintable(), \"a b\".split(t) if t.isspace() else None)\nfor t in [\"\342\205\267\", \"\342\204\230\", \"\342\204\256\", \"\343\202\233\", \"\302\267\", \"\341\247\232\", \"\342\267\240\", \"\360\235\224\230\", \"a\314\200\", \"\307\205\", \"_x\", \"x\342\200\214\", \"\342\204\230x\", \"1a\", \"\342\205\260\"]:\n    print(repr(t), t.isidentifier(), t.isalpha(), t.isalnum())\n" );
	unicode.add ( "print(re.findall(r\"(?i)k\", \"kK\342\204\252\"), re.findall(r\"(?ia)k\", \"kK\342\204\252\"), re.match(r\"(?i)\307\205\", \"\307\206\"), re.match(r\"(?i)\307\206\", \"\307\204\"))\nprint(re.findall(r\"\\w+\", \"\340\256\244\340\256\256\340\256\277\340\256\264\340\257\215 \340\262\225\340\262\250\340\263\215\340\262\250\340\262\241 \341\217\243\341\216\263\341\216\251\"), re.findall(r\"\\d\", \"\340\251\254\340\265\246\341\255\220\"), re.findall(r\"(?i)\352\236\265\", \"\352\236\264\352\236\265\"))\nprint(\"\307\205\".upper(), \"\307\205\".lower(), \"\307\206\".title(), \"\307\204\".title(), \"\357\254\203\".title(), \"\357\254\203\".upper(), \"\303\237\".title(), \"\357\254\227\".upper())\n" );
	ok = py_gives ( unicode.get ( ), "'stra\303\237e' STRASSE stra\303\237e Stra\303\237e Stra\303\237e STRASSE strasse False True False True True\n'\307\205ungla' \307\204UNGLA \307\206ungla \307\205ungla \307\205ungla \307\205UNGLA \307\206ungla False False True True True\n'\307\206' \307\204 \307\206 \307\205 \307\205 \307\204 \307\206 False True False True True\n'\316\243\316\212\316\243\316\245\316\246\316\237\316\243' \316\243\316\212\316\243\316\245\316\246\316\237\316\243 \317\203\316\257\317\203\317\205\317\206\316\277\317\202 \316\243\316\257\317\203\317\205\317\206\316\277\317\202 \316\243\316\257\317\203\317\205\317\206\316\277\317\202 \317\203\316\257\317\203\317\205\317\206\316\277\317\202 \317\203\316\257\317\203\317\205\317\206\316\277\317\203 True False False True True\n'\341\275\210\316\224\316\245\316\243\316\243\316\225\316\216\316\243' \341\275\210\316\224\316\245\316\243\316\243\316\225\316\216\316\243 \341\275\200\316\264\317\205\317\203\317\203\316\265\317\215\317\202 \341\275\210\316\264\317\205\317\203\317\203\316\265\317\215\317\202 \341\275\210\316\264\317\205\317\203\317\203\316\265\317\215\317\202 \341\275\200\316\264\317\205\317\203\317\203\316\265\317\215\317\202 \341\275\200\316\264\317\205\317\203\317\203\316\265\317\215\317\203 True False False True True\n'\341\276\263' \316\221\316\231 \341\276\263 \341\276\274 \341\276\274 \316\221\316\231 \316\261\316\271 False True False True True\n'\304\260stanbul' \304\260STANBUL i\314\207stanbul \304\260stanbul \304\260stanbul i\314\207STANBUL i\314\207stanbul False False True True True\n'\357\254\201ne \357\254\202ow' FINE FLOW \357\254\201ne \357\254\202ow Fine Flow Fine \357\254\202ow FINE FLOW fine flow False True False False True\n'\305\211' \312\274N \305\211 \312\274N \312\274N \312\274N \312\274n False True False True True\n'\307\260' J\314\214 \307\260 J\314\214 J\314\214 J\314\214 j\314\214 False True False True True\n'\316\220' \316\231\314\210\314\201 \316\220 \316\231\314\210\314\201 \316\231\314\210\314\201 \316\231\314\210\314\201 \316\271\314\210\314\201 False True False True True\n'\341\216\240\341\217\270' \341\216\240\341\217\260 \352\255\260\341\217\270 \341\216\240\341\217\270 \341\216\240\341\217\270 \352\255\260\341\217\260 \341\216\240\341\217\260 False False True True True\n'\352\255\260' \341\216\240 \352\255\260 \341\216\240 \341\216\240 \341\216\240 \341\216\240 False True False True True\n'\342\222\266\342\223\220' \342\222\266\342\222\266 \342\223\220\342\223\220 \342\222\266\342\223\220 \342\222\266\342\223\220 \342\223\220\342\222\266 \342\223\220\342\223\220 False False True False True\n'\357\275\201\357\275\202\357\275\203\357\274\241\357\274\242\357\274\243' \357\274\241\357\274\242\357\274\243\357\274\241\357\274\242\357\274\243 \357\275\201\357\275\202\357\275\203\357\275\201\357\275\202\357\275\203 \357\274\241\357\275\202\357\275\203\357\275\201\357\275\202\357\275\203 \357\274\241\357\275\202\357\275\203\357\275\201\357\275\202\357\275\203 \357\274\241\357\274\242\357\274\243\357\275\201\357\275\202\357\275\203 \357\275\201\357\275\202\357\275\203\357\275\201\357\275\202\357\275\203 False False False True True\n'\360\220\220\200\360\220\220\250' \360\220\220\200\360\220\220\200 \360\220\220\250\360\220\220\250 \360\220\220\200\360\220\220\250 \360\220\220\200\360\220\220\250 \360\220\220\250\360\220\220\200 \360\220\220\250\360\220\220\250 False False True True True\n'\341\262\200' \320\222 \341\262\200 \320\222 \320\222 \320\222 \320\262 False True False True True\n'\305\277' S \305\277 S S S s False True False True True\n'K' K k K K k k True False True True True\n'\303\205' \303\205 \303\245 \303\205 \303\205 \303\245 \303\245 True False True True True\n'\316\251' \316\251 \317\211 \316\251 \316\251 \317\211 \317\211 True False True True True\n'\342\205\260\342\205\241' \342\205\240\342\205\241 \342\205\260\342\205\261 \342\205\240\342\205\261 \342\205\240\342\205\261 \342\205\240\342\205\261 \342\205\260\342\205\261 False False False False True\n'\343\204\261' \343\204\261 \343\204\261 \343\204\261 \343\204\261 \343\204\261 \343\204\261 False False False True True\n'\307\210' \307\207 \307\211 \307\210 \307\210 \307\210 \307\211 False False True True True\n'\312\260' \312\260 \312\260 \312\260 \312\260 \312\260 \312\260 False True False True True\n'\341\265\203' \341\265\203 \341\265\203 \341\265\203 \341\265\203 \341\265\203 \341\265\203 False True False True True\n'\341\203\220 \341\262\220' \341\262\220 \341\262\220 \341\203\220 \341\203\220 \341\203\220 \341\262\220 \341\203\220 \341\203\220 \341\262\220 \341\203\220 \341\203\220 \341\203\220 False False False False True\n'\352\236\265\352\236\264' \352\236\264\352\236\264 \352\236\265\352\236\265 \352\236\264\352\236\265 \352\236\264\352\236\265 \352\236\264\352\236\265 \352\236\265\352\236\265 False False False True True\n'\304\277' \304\277 \305\200 \304\277 \304\277 \305\200 \305\200 True False True True True\n'\304\261' I \304\261 I I I \304\261 False True False True True\n'\317\220\317\221\317\225\317\226\317\260\317\261\317\265' \316\222\316\230\316\246\316\240\316\232\316\241\316\225 \317\220\317\221\317\225\317\226\317\260\317\261\317\265 \316\222\317\221\317\225\317\226\317\260\317\261\317\265 \316\222\317\221\317\225\317\226\317\260\317\261\317\265 \316\222\316\230\316\246\316\240\316\232\316\241\316\225 \316\262\316\270\317\206\317\200\316\272\317\201\316\265 False True False True True\n'\341\272\236' \341\272\236 \303\237 \341\272\236 \341\272\236 \303\237 ss True False True True True\n'\302\265' \316\234 \302\265 \316\234 \316\234 \316\234 \316\274 False True False True True\n\316\261\317\202 \316\261\317\202. \316\261 \317\203 \316\261\317\203\316\261 \317\203.\317\202 \341\275\200\316\264\317\205\317\203\317\203\316\265\317\215\317\202' \317\203 a\317\203\314\201b\n'\331\243' True True True True False\n'\331\241\331\242\331\243' True True True True False\n'\302\262' False True True True False\n'\342\221\240' False True True True False\n'\342\205\247' False False True True True\n'\302\275' False False True True False\n'\344\270\211' False False True True True\n'\360\235\237\230\360\235\237\231' True True True True False\n'\337\200' True True True True False\n'\341\255\220' True True True True False\n'\340\251\254' True True True True False\n'\340\265\246' True True True True False\n'\340\257\260' False False True True False\n'\352\230\240' True True True True False\n'\360\221\201\246' True True True True False\n34 12 1.5 18 -inf nan\n'\\u1680' True False ['a b']\n'\\u180e' False False None\n'\\u200b' False False None\n'\\u2028' True False ['a b']\n'\\x1c' True False ['a b']\n'\\x85' True False ['a b']\n'\\u3000' True False ['a b']\n'\\ufeff' False False None\n'\\xad' False False None\n'\\u0378' False False None\n'\\U000e0001' False False None\n'\\ue000' False False None\n'\\u2066' False False None\n'\342\205\267' True False True\n'\342\204\230' True False False\n'\342\204\256' True False False\n'\343\202\233' False False False\n'\302\267' False False False\n'\341\247\232' False False True\n'\342\267\240' False False False\n'\360\235\224\230' True True True\n'a\314\200' True False False\n'\307\205' True True True\n'_x' True False False\n'x\\u200c' True False False\n'\342\204\230x' True False False\n'1a' False False True\n'\342\205\260' True False True\n['k', 'K', '\342\204\252'] ['k', 'K'] <re.Match object; span=(0, 1), match='\307\206'> <re.Match object; span=(0, 1), match='\307\204'>\n['\340\256\244\340\256\256', '\340\256\264', '\340\262\225\340\262\250', '\340\262\250\340\262\241', '\341\217\243\341\216\263\341\216\251'] ['\340\251\254', '\340\265\246', '\341\255\220'] ['\352\236\264', '\352\236\265']\n\307\204 \307\206 \307\205 \307\205 Ffi FFI Ss \325\204\324\275\n" ) && ok;

	return ok;
}

bool proof::python_subclasses_builtins ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer classes;

	classes.add ( "class Flag(int):\n    def __repr__(self):\n        return \"Flag(%d)\" % int(self)\nf = Flag(6)\nprint(f, repr(f), f + 1, 1 + f, f * 2, f == 6, f < 7, isinstance(f, int), isinstance(f, Flag), type(f).__name__, hash(f) == hash(6), int(f), float(f), \"%d\" % f, f\"{f:03d}\", -f, abs(Flag(-3)), f & 3, f | 1, f >> 1, bool(Flag(0)), str(f), [f], {f: 1}[6])\n" );
	classes.add ( "class Name(str):\n    def shout(self):\n        return self.upper() + \"!\"\nn = Name(\"hello\")\nprint(n, repr(n), n.shout(), len(n), n[1:3], n + \" world\", n.split(\"l\"), \"-\".join([n, Name(\"x\")]), n == \"hello\", \"ell\" in n, isinstance(n, str), n.startswith(\"he\"), sorted([Name(\"b\"), Name(\"a\")]), {n: 1}[\"hello\"], f\"{n:>8}\", n * 2)\n" );
	classes.add ( "class Bag(list):\n    def total(self):\n        return sum(self)\nb = Bag([1, 2, 3])\nb.append(4)\nb += [5]\nprint(b, b.total(), len(b), b[0], b[-1], b[1:3], 3 in b, list(b), type(b).__name__, isinstance(b, list), [x * 2 for x in b], sorted(b, reverse=True), bool(Bag()), b == [1, 2, 3, 4, 5])\nb[0] = 10\ndel b[1]\n" );
	classes.add ( "print(b, sum(b), max(b), b.pop(), b, b.index(3), Bag(\"ab\"))\nclass Config(dict):\n    def __missing__(self, key):\n        return \"?\"\n    def __setitem__(self, key, value):\n        super().__setitem__(key.lower(), value)\nc = Config(a=1)\nc[\"B\"] = 2\nprint(c, c[\"b\"], c.get(\"a\"), len(c), sorted(c.keys()), \"a\" in c, list(c.items()), isinstance(c, dict), dict(c))\n" );
	classes.add ( "class Counter2(dict):\n    def __init__(self, items):\n        super().__init__()\n        for item in items:\n            self[item] = self.get(item, 0) + 1\nprint(Counter2(\"abca\"), Counter2(\"xx\")[\"x\"])\nclass Point(tuple):\n    def __new__(cls, x, y):\n        return super().__new__(cls, (x, y))\n    @property\n" );
	classes.add ( "    def x(self):\n        return self[0]\np = Point(3, 4)\nprint(p, p.x, p[1], len(p), p == (3, 4), isinstance(p, tuple), type(p).__name__, tuple(p))\nclass Singleton:\n    _one = None\n    def __new__(cls):\n        if cls._one is None:\n            cls._one = super().__new__(cls)\n        return cls._one\nprint(Singleton() is Singleton())\n" );
	classes.add ( "class Meters(float):\n    def __str__(self):\n        return \"%gm\" % self\nprint(Meters(2.5), Meters(2.5) * 2, round(Meters(2.567), 1), Meters(1) + Meters(2))\nclass Tags(set):\n    pass\nt = Tags([1, 2])\nt.add(3)\nprint(sorted(t), 2 in t, len(t), t | {9}, isinstance(t, set))\nDyn = type(\"Dyn\", (object,), {\"x\": 5, \"hi\": lambda self: \"hi %d\" % self.x})\n" );
	classes.add ( "print(Dyn().hi(), Dyn.__name__, type(Dyn()).__name__)\nNum = type(\"Num\", (int,), {})\nprint(Num(7) + 1, isinstance(Num(7), int), issubclass(Num, int), issubclass(Flag, int), issubclass(Bag, list))\ntry:\n    class Bad(bool):\n        pass\nexcept TypeError as error:\n    print(error)\nclass Plain:\n    pass\nprint(object.__new__(Plain).__class__.__name__, int.__new__(Flag, 9), str.__new__(Name, \"z\").shout())\n" );
	classes.add ( "try:\n    Plain(1)\nexcept TypeError as error:\n    print(error)\nprint(vars(Name(\"q\")))\na = [1]\nalias = a\na += [2]\ns = {1}\ns2 = s\ns |= {3}\nd = {\"k\": 1}\nd2 = d\nd |= {\"j\": 2}\nba = bytearray(b\"x\")\nba2 = ba\nba += b\"y\"\na *= 2\nprint(alias, s2, d2, ba2, a)\nclass Acc:\n    def __init__(self):\n        self.items = []\n" );
	classes.add ( "    def __iadd__(self, other):\n        self.items.append(other)\n        return self\nacc = Acc()\nkeep = acc\nacc += 5\nacc += 6\nprint(keep.items, acc is keep)\nn = 5\nn += 1\nt = (1,)\nt += (2,)\nprint(n, t)" );
	ok = py_gives ( classes.get ( ), "Flag(6) Flag(6) 7 7 12 True True True True Flag True 6 6.0 6 006 -6 3 2 7 3 False Flag(6) [Flag(6)] 1\nhello 'hello' HELLO! 5 el hello world ['he', '', 'o'] hello-x True True True True ['a', 'b'] 1    hello hellohello\n[1, 2, 3, 4, 5] 15 5 1 5 [2, 3] True [1, 2, 3, 4, 5] Bag True [2, 4, 6, 8, 10] [5, 4, 3, 2, 1] False True\n[10, 3, 4] 22 10 5 [10, 3, 4] 1 ['a', 'b']\n{'a': 1, 'b': 2} 2 1 2 ['a', 'b'] True [('a', 1), ('b', 2)] True {'a': 1, 'b': 2}\n{'a': 2, 'b': 1, 'c': 1} 2\n(3, 4) 3 4 2 True True Point (3, 4)\nTrue\n2.5m 5.0 2.6 3.0\n[1, 2, 3] True 3 {1, 2, 3, 9} True\nhi 5 Dyn Dyn\n8 True True True True\ntype 'bool' is not an acceptable base type\nPlain Flag(9) Z!\nPlain() takes no arguments\n{}\n[1, 2, 1, 2] {1, 3} {'k': 1, 'j': 2} bytearray(b'xy') [1, 2, 1, 2]\n[5, 6] True\n6 (1, 2)\n" ) && ok;

	base::writer walrus;

	walrus.add ( "print(len(y := [1, 2]), y)\nif (n := 3) > 2:\n    print(n)\nprint([z for x in range(3) if (z := x * 2) > 1])\ndata = [3, 8, 1]\nif any((big := x) > 5 for x in data):\n    print(\"big\", big)\nprint([y := 5, y ** 2])\ndef f():\n    if (k := len(data)) > 2:\n        return k\nprint(f())\nwhile (n := n - 1) > 0:\n    print(\"n\", n)\n" );
	walrus.add ( "print({(q := i): q * 2 for i in range(2)}, q)" );
	ok = py_gives ( walrus.get ( ), "2 [1, 2]\n3\n[2, 4]\nbig 8\n[5, 25]\n3\nn 2\nn 1\n{0: 0, 1: 2} 1\n" ) && ok;

	return ok;
}

bool proof::python_runs_metaclasses ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer meta;

	meta.add ( "class Registry(type):\n    classes = []\n    def __new__(mcs, name, bases, namespace, **kwargs):\n        cls = super().__new__(mcs, name, bases, namespace)\n        mcs.classes.append(name)\n        cls.tag = kwargs.get(\"tag\", \"none\")\n        return cls\n    def __init__(cls, name, bases, namespace, **kwargs):\n" );
	meta.add ( "        super().__init__(name, bases, namespace)\n        cls.ready = True\n    def __repr__(cls):\n        return \"<Registered \" + cls.__name__ + \">\"\n    def __len__(cls):\n        return len(cls.__name__)\n    def __iter__(cls):\n        return iter([1, 2, 3])\n    def __getitem__(cls, key):\n        return key * 2\n" );
	meta.add ( "    def __contains__(cls, item):\n        return item == \"yes\"\n    def describe(cls):\n        return \"class \" + cls.__name__\n    @property\n    def upper_name(cls):\n        return cls.__name__.upper()\nclass Base(metaclass=Registry, tag=\"base\"):\n    pass\nclass Child(Base):\n    pass\nprint(Registry.classes, Base.tag, Child.tag, Base.ready, Base, repr(Child), len(Base), list(Child), Child[21], \"yes\" in Base, \"no\" in Base)\n" );
	meta.add ( "print(type(Base).__name__, isinstance(Base, Registry), isinstance(Base, type), Base.describe(), Child.upper_name, type(Child()) is Child)\nclass Counted(type):\n    def __call__(cls, *args, **kwargs):\n        cls.made = getattr(cls, \"made\", 0) + 1\n        return super().__call__(*args, **kwargs)\nclass Widget(metaclass=Counted):\n" );
	meta.add ( "    def __init__(self, size):\n        self.size = size\nw = Widget(3)\nWidget(4)\nprint(w.size, Widget.made, type(w).__name__)\nclass Plugin:\n    found = []\n    def __init_subclass__(cls, kind=\"plain\", **kwargs):\n        super().__init_subclass__(**kwargs)\n        Plugin.found.append((cls.__name__, kind))\n" );
	meta.add ( "class Audio(Plugin, kind=\"audio\"):\n    pass\nclass Video(Plugin):\n    pass\nprint(Plugin.found)\nclass Field:\n    def __set_name__(self, owner, name):\n        self.name = name\n        self.owner = owner.__name__\nclass Model:\n    title = Field()\n    size = Field()\nprint(Model.title.name, Model.size.name, Model.title.owner)\n" );
	meta.add ( "class Box:\n    def __class_getitem__(cls, item):\n        return \"Box of \" + repr(item)\nprint(Box[int], list[int], dict[str, list[int]], tuple[int, ...], type(list[int]).__name__, list[int](range(2)))\nprint(int | None, int | str, (int | str) == (str | int), isinstance(3, int | str), isinstance(None, int | None), isinstance(\"a\", int | float))\n" );
	meta.add ( "Made = Registry(\"Made\", (), {\"x\": 1})\nprint(Made, Made.x, Made.tag, Registry.classes[-1])\nprint(..., Ellipsis is ..., type(...).__name__)\ntry:\n    class Bad(metaclass=Registry, unknown=1):\n        pass\n    print(\"Bad ok\", Bad.tag)\nexcept TypeError as error:\n    print(error)\ntry:\n    class Strict:\n        pass\n" );
	meta.add ( "    class Kid(Strict, flag=1):\n        pass\nexcept TypeError as error:\n    print(error)\ndef deco_meta(name, bases, namespace):\n    namespace[\"made_by\"] = \"function\"\n    return type(name, bases, namespace)\nclass FromFunction(metaclass=deco_meta):\n    pass\nprint(FromFunction.made_by)" );
	ok = py_gives ( meta.get ( ), "['Base', 'Child'] base none True <Registered Base> <Registered Child> 4 [1, 2, 3] 42 True False\nRegistry True True class Base CHILD True\n3 2 Widget\n[('Audio', 'audio'), ('Video', 'plain')]\ntitle size Model\nBox of <class 'int'> list[int] dict[str, list[int]] tuple[int, ...] GenericAlias [0, 1]\nint | None int | str True True True False\n<Registered Made> 1 none Made\nEllipsis True ellipsis\nBad ok none\nKid.__init_subclass__() takes no keyword arguments\nfunction\n" ) && ok;

	base::writer notes;

	notes.add ( "count: int = 3\nlabel: str\nclass Point:\n    x: int\n    y: float = 0.5\n    tags: list[str] = []\n    other: \"Point\" = None\n    later: \"Missing\"\n    def move(self, dx: int, dy: float = 0.0) -> \"Point\":\n        local: int = 5\n        return self\nprint(Point.__annotations__)\nprint(Point.y, Point.tags, hasattr(Point, \"x\"))\n" );
	notes.add ( "print(Point.move.__annotations__)\ndef plain(a, b):\n    return a\nprint(plain.__annotations__)\nclass Child(Point):\n    z: bool = True\nprint(Child.__annotations__, Child.y)\ndef deco(fn):\n    print(\"deco sees\", fn.__annotations__)\n    return fn\n@deco\ndef typed(a: int, *args: str, key: bool = False, **rest: float) -> None:\n" );
	notes.add ( "    pass\nprint(typed.__annotations__[\"return\"], typed.__annotations__[\"args\"])\nclass Empty:\n    pass\nprint(Empty.__annotations__, Point.__annotations__[\"later\"])\nx: int\nprint(\"x\" in globals())\nclass Lazy:\n    b: Later2\ntry:\n    Lazy.__annotations__\nexcept NameError as error:\n    print('class', error)\n" );
	notes.add ( "Later2 = int\nprint(Lazy.__annotations__)" );
	ok = py_gives ( notes.get ( ), "{'x': <class 'int'>, 'y': <class 'float'>, 'tags': list[str], 'other': 'Point', 'later': 'Missing'}\n0.5 [] False\n{'dx': <class 'int'>, 'dy': <class 'float'>, 'return': 'Point'}\n{}\n{'z': <class 'bool'>} 0.5\ndeco sees {'a': <class 'int'>, 'args': <class 'str'>, 'key': <class 'bool'>, 'rest': <class 'float'>, 'return': None}\nNone <class 'str'>\n{} Missing\nFalse\nclass name 'Later2' is not defined\n{'b': <class 'int'>}\n" ) && ok;
	return ok;
}

bool proof::python_runs_enum ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer enums;

	enums.add ( "import enum\nfrom enum import Enum, IntEnum, StrEnum, Flag, IntFlag, auto, unique\nclass Color(Enum):\n    RED = 1\n    GREEN = 2\n    BLUE = 3\n    CRIMSON = 1\n    def describe(self):\n        return self.name.lower() + \"!\"\n    @property\n    def warm(self):\n        return self is Color.RED\nprint(Color.RED, repr(Color.GREEN), Color(3), Color[\"BLUE\"], Color.CRIMSON is Color.RED, list(Color), len(Color))\n" );
	enums.add ( "print(Color.RED.name, Color.RED.value, Color.BLUE.describe(), Color.RED.warm, type(Color.RED).__name__, isinstance(Color.RED, Color), Color)\nprint(Color.RED in Color, 2 in Color, Color.RED == Color.RED, Color.RED != Color.GREEN, Color.RED == 1, hash(Color.RED) == hash(Color.RED), {Color.RED: \"r\"}[Color.CRIMSON])\n" );
	enums.add ( "print(list(Color.__members__), f\"{Color.RED}\", format(Color.GREEN), str(Color.BLUE), [c.value for c in Color])\ntry:\n    Color(9)\nexcept ValueError as error:\n    print(error)\ntry:\n    Color[\"PINK\"]\nexcept KeyError as error:\n    print(\"KeyError\", error)\nclass Step(Enum):\n    ONE = auto()\n    TWO = auto()\n" );
	enums.add ( "    THREE = auto()\nprint(Step.ONE.value, Step.THREE.value, Step(2))\nclass Num(IntEnum):\n    LOW = 1\n    HIGH = 10\nprint(Num.LOW, repr(Num.HIGH), Num.LOW + 1, Num.HIGH > 5, Num.LOW == 1, sorted([Num.HIGH, Num.LOW]), isinstance(Num.LOW, int), f\"{Num.HIGH:03d}\", int(Num.HIGH), Num(10))\nclass Mode(StrEnum):\n" );
	enums.add ( "    READ = auto()\n    WRITE = \"w\"\nprint(Mode.READ, repr(Mode.WRITE), Mode.READ == \"read\", Mode.WRITE.upper(), isinstance(Mode.READ, str), \"-\".join([Mode.READ, Mode.WRITE]))\nclass Perm(Flag):\n    R = auto()\n    W = auto()\n    X = auto()\nrw = Perm.R | Perm.W\nprint(rw, repr(rw), Perm.R in rw, Perm.X in rw, list(rw), bool(Perm(0)), repr(Perm(0)), ~Perm.R, rw & Perm.W, rw ^ Perm.R, Perm(7), len(rw), Perm.R.value, Perm.X.value)\n" );
	enums.add ( "class Bits(IntFlag):\n    A = 1\n    B = 2\n    C = 4\nprint(Bits.A | Bits.C, repr(Bits.A | Bits.B), Bits.A | 8, (Bits.A | Bits.B) == 3, int(Bits.C), Bits(6))\nclass Planet(Enum):\n    MERCURY = (3.303e+23, 2.4397e6)\n    EARTH = (5.976e+24, 6.37814e6)\n    def __init__(self, mass, radius):\n        self.mass = mass\n" );
	enums.add ( "        self.radius = radius\nprint(Planet.EARTH.mass, Planet.MERCURY.radius, Planet.EARTH.value)\ntry:\n    @unique\n    class Dup(Enum):\n        A = 1\n        B = 1\nexcept ValueError as error:\n    print(error)\nAnimal = Enum(\"Animal\", \"ANT BEE CAT\")\nprint(list(Animal), Animal.BEE.value, Animal(3))\nclass Shape(Enum):\n" );
	enums.add ( "    SQUARE = 4\n    @classmethod\n    def _missing_(cls, value):\n        return cls.SQUARE\nprint(Shape(99), Color.RED.__class__ is Color, Color.__members__[\"CRIMSON\"])" );
	ok = py_gives ( enums.get ( ), "Color.RED <Color.GREEN: 2> Color.BLUE Color.BLUE True [<Color.RED: 1>, <Color.GREEN: 2>, <Color.BLUE: 3>] 3\nRED 1 blue! True Color True <enum 'Color'>\nTrue True True True False True r\n['RED', 'GREEN', 'BLUE', 'CRIMSON'] Color.RED Color.GREEN Color.BLUE [1, 2, 3]\n9 is not a valid Color\nKeyError 'PINK'\n1 3 Step.TWO\n1 <Num.HIGH: 10> 2 True True [<Num.LOW: 1>, <Num.HIGH: 10>] True 010 10 10\nread <Mode.WRITE: 'w'> True W True read-w\nPerm.R|W <Perm.R|W: 3> True False [<Perm.R: 1>, <Perm.W: 2>] False <Perm: 0> Perm.W|X Perm.W Perm.W Perm.R|W|X 2 1 4\n5 <Bits.A|B: 3> 9 True 4 6\n5.976e+24 2439700.0 (5.976e+24, 6378140.0)\nduplicate values found in <enum 'Dup'>: B -> A\n[<Animal.ANT: 1>, <Animal.BEE: 2>, <Animal.CAT: 3>] 2 Animal.CAT\nShape.SQUARE True Color.RED\n" ) && ok;

	return ok;
}

bool proof::python_runs_typing_and_dataclasses ( ) {
	comp::project_reset ( );

	bool ok = true;

	base::writer typed;

	typed.add ( "import typing\nfrom typing import Any, Optional, Union, List, Dict, Tuple, Callable, TypeVar, Generic, Protocol, NamedTuple, TypedDict, Literal, Final, ClassVar, Annotated, cast, overload, get_type_hints, get_origin, get_args, NewType, Iterable, Sequence, Mapping, Iterator, Set, Type, Self, NoReturn, runtime_checkable\n" );
	typed.add ( "print(Any, Optional[int], Union[int, str], Union[int], List[int], Dict[str, int], Tuple[int, ...], Callable[[int, str], bool], Callable[..., int])\nprint(Literal[\"a\", 1], Final[int], ClassVar[int], Annotated[int, \"meta\"], Iterable[str], Sequence[int], Mapping[str, int], Type[int], Self, NoReturn, List)\n" );
	typed.add ( "T = TypeVar(\"T\")\nK = TypeVar(\"K\", bound=int)\nprint(T, K, T.__name__, K.__bound__)\nclass Box(Generic[T]):\n    def __init__(self, item: T):\n        self.item = item\nprint(Box[int], Box(3).item, Box.__parameters__ if hasattr(Box, \"__parameters__\") else None)\nclass Point(NamedTuple):\n    x: int\n    y: int = 0\n" );
	typed.add ( "p = Point(1)\nprint(p, p.x, p.y, p._asdict(), Point._fields, p._replace(y=5), isinstance(p, tuple), p == (1, 0))\nPair = NamedTuple(\"Pair\", [(\"a\", int), (\"b\", str)])\nprint(Pair(1, \"z\"))\nclass Movie(TypedDict):\n    title: str\n    year: int\nm = Movie(title=\"Up\", year=2009)\nprint(m, type(m).__name__, Movie.__annotations__)\n" );
	typed.add ( "UserId = NewType(\"UserId\", int)\nprint(UserId(5), UserId)\nprint(cast(int, \"x\"), get_origin(List[int]), get_args(Dict[str, int]), get_origin(int | str), get_args(Optional[int]), get_origin(Literal[1]))\ndef f(a: int, b: \"str\" = \"\") -> List[int]:\n    return []\nprint(get_type_hints(f))\n@runtime_checkable\n" );
	typed.add ( "class Closable(Protocol):\n    def close(self) -> None: ...\nclass File:\n    def close(self):\n        pass\nprint(isinstance(File(), Closable), isinstance(3, Closable))\nprint(typing.TYPE_CHECKING, Optional[int] == Union[int, None], int | None == Optional[int])\n@overload\ndef g(x: int) -> int: ...\n@overload\n" );
	typed.add ( "def g(x: str) -> str: ...\ndef g(x):\n    return x\nprint(g(4))" );
	ok = py_gives ( typed.get ( ), "typing.Any int | None int | str <class 'int'> typing.List[int] typing.Dict[str, int] typing.Tuple[int, ...] typing.Callable[[int, str], bool] typing.Callable[..., int]\ntyping.Literal['a', 1] typing.Final[int] typing.ClassVar[int] typing.Annotated[int, 'meta'] typing.Iterable[str] typing.Sequence[int] typing.Mapping[str, int] typing.Type[int] typing.Self typing.NoReturn typing.List\n~T ~K T <class 'int'>\n__main__.Box[int] 3 (~T,)\nPoint(x=1, y=0) 1 0 {'x': 1, 'y': 0} ('x', 'y') Point(x=1, y=5) True True\nPair(a=1, b='z')\n{'title': 'Up', 'year': 2009} dict {'title': <class 'str'>, 'year': <class 'int'>}\n5 __main__.UserId\nx <class 'list'> (<class 'str'>, <class 'int'>) <class 'typing.Union'> (<class 'int'>, <class 'NoneType'>) typing.Literal\n{'a': <class 'int'>, 'b': <class 'str'>, 'return': typing.List[int]}\nTrue False\nFalse True True\n4\n" ) && ok;

	base::writer abstract;

	abstract.add ( "from abc import ABC, ABCMeta, abstractmethod\nfrom collections import namedtuple\nfrom collections.abc import Sequence, Mapping, Iterable, Iterator, Sized, MutableMapping, Hashable, Callable, Set\nimport collections.abc\nclass Shape(ABC):\n    @abstractmethod\n    def area(self):\n        pass\n    @abstractmethod\n" );
	abstract.add ( "    def name(self):\n        pass\n    def describe(self):\n        return self.name() + \" \" + str(self.area())\nclass Square(Shape):\n    def __init__(self, side):\n        self.side = side\n    def area(self):\n        return self.side ** 2\n    def name(self):\n        return \"square\"\ntry:\n    Shape()\nexcept TypeError as error:\n" );
	abstract.add ( "    print(error)\nclass Half(Shape):\n    def area(self):\n        return 1\ntry:\n    Half()\nexcept TypeError as error:\n    print(error)\nprint(Square(3).describe(), isinstance(Square(2), Shape), issubclass(Square, Shape), sorted(Shape.__abstractmethods__), Square.__abstractmethods__)\nclass Duck:\n    def __len__(self):\n" );
	abstract.add ( "        return 2\n    def __iter__(self):\n        return iter([1, 2])\nprint(isinstance([], Sequence), isinstance((), Sequence), isinstance(\"\", Sequence), isinstance({}, Sequence), isinstance({}, Mapping), isinstance({}, MutableMapping), isinstance(Duck(), Sized), isinstance(Duck(), Iterable), isinstance(Duck(), Iterator), isinstance(iter([]), Iterator))\n" );
	abstract.add ( "print(isinstance(3, Hashable), isinstance([], Hashable), isinstance(frozenset(), Set), issubclass(dict, Mapping), collections.abc.Sequence is Sequence)\nclass Registered(ABC):\n    pass\nRegistered.register(int)\nprint(isinstance(5, Registered), issubclass(int, Registered), issubclass(str, Registered))\nPoint = namedtuple(\"Point\", \"x y\", defaults=[0])\n" );
	abstract.add ( "p = Point(3)\nprint(p, p.x, p[0], tuple(p), p == (3, 0), isinstance(p, tuple), Point._fields, p._replace(x=7), Point._make([1, 2]), hash(p) == hash((3, 0)), len(p), Point.__name__)\nx, y = p\nprint(x + y, Point(1, 2) < Point(1, 3), max(Point(1, 9), Point(2, 0)))\ntry:\n    Point()\nexcept TypeError as error:\n" );
	abstract.add ( "    print(error)\nclass Meta(ABCMeta):\n    pass\nclass Base(metaclass=Meta):\n    @abstractmethod\n    def run(self): ...\nprint(type(Base).__name__, Base.__mro__[0].__name__, [c.__name__ for c in Square.__mro__])" );
	ok = py_gives ( abstract.get ( ), "Can't instantiate abstract class Shape without an implementation for abstract methods 'area', 'name'\nCan't instantiate abstract class Half without an implementation for abstract method 'name'\nsquare 9 True True ['area', 'name'] frozenset()\nTrue True True False True True True True False True\nTrue False True True True\nTrue True False\nPoint(x=3, y=0) 3 3 (3, 0) True True ('x', 'y') Point(x=7, y=0) Point(x=1, y=2) True 2 Point\n3 True Point(x=2, y=0)\nPoint.__new__() missing 1 required positional argument: 'x'\nMeta Base ['Square', 'Shape', 'ABC', 'object']\n" ) && ok;

	base::writer records;

	records.add ( "from dataclasses import dataclass, field, fields, asdict, astuple, replace, is_dataclass, FrozenInstanceError, InitVar, KW_ONLY, MISSING, make_dataclass\nfrom typing import ClassVar\n@dataclass\nclass Point:\n    x: int\n    y: int = 0\n    tags: list = field(default_factory=list)\n    count: ClassVar[int] = 0\n" );
	records.add ( "p = Point(1)\nq = Point(1, 0)\nprint(p, p == q, p != Point(2), repr(Point(3, 4, [\"a\"])), Point.count, [f.name for f in fields(p)], is_dataclass(p), is_dataclass(Point), is_dataclass(3))\nprint(asdict(Point(5, 6, [1])), astuple(Point(7)), replace(p, y=9), Point.__match_args__)\ntry:\n    Point()\nexcept TypeError as error:\n" );
	records.add ( "    print(error)\ntry:\n    Point(1, 2, [], 4)\nexcept TypeError as error:\n    print(error)\ntry:\n    Point(1, z=3)\nexcept TypeError as error:\n    print(error)\ntry:\n    hash(p)\nexcept TypeError as error:\n    print(error)\n@dataclass(frozen=True, order=True)\nclass Version:\n    major: int\n    minor: int = 0\n" );
	records.add ( "v = Version(1, 2)\nprint(v, v < Version(1, 3), sorted([Version(2), Version(1, 5)]), hash(v) == hash(Version(1, 2)), {v: \"x\"}[Version(1, 2)])\ntry:\n    v.major = 3\nexcept FrozenInstanceError as error:\n    print(\"FrozenInstanceError\", error)\n@dataclass\nclass Rect:\n    width: float\n    height: float\n    area: float = field(init=False, repr=False)\n" );
	records.add ( "    scale: InitVar[float] = 1.0\n    def __post_init__(self, scale):\n        self.width *= scale\n        self.height *= scale\n        self.area = self.width * self.height\nr = Rect(2, 3, 2.0)\nprint(r, r.area, [f.name for f in fields(Rect)])\n@dataclass(kw_only=True)\nclass Options:\n    debug: bool = False\n" );
	records.add ( "    level: int = 1\nprint(Options(level=3), Options())\n@dataclass\nclass Mixed:\n    a: int\n    _: KW_ONLY\n    b: int = 2\n    c: int = 3\nprint(Mixed(1, c=5))\n@dataclass\nclass Base:\n    a: int = 1\n@dataclass\nclass Child(Base):\n    b: str = \"x\"\nprint(Child(), Child(5, \"y\"), fields(Child)[0].name, isinstance(Child(), Base))\n" );
	records.add ( "try:\n    @dataclass\n    class Bad:\n        items: list = []\nexcept ValueError as error:\n    print(error)\ntry:\n    @dataclass\n    class Order:\n        a: int = 1\n        b: int\nexcept TypeError as error:\n    print(error)\nDyn = make_dataclass(\"Dyn\", [(\"x\", int), (\"y\", int, field(default=5))])\nprint(Dyn(1), field(default=1, metadata={\"u\": 1}).metadata[\"u\"])\n" );
	records.add ( "@dataclass(eq=False)\nclass Plain:\n    v: int\nprint(Plain(1) == Plain(1), hash(Plain(1)) != 0)\n@dataclass\nclass Node:\n    name: str\n    children: list = field(default_factory=list, compare=False)\nprint(Node(\"a\", [1]) == Node(\"a\", [2]), Node(\"a\"))" );
	ok = py_gives ( records.get ( ), "Point(x=1, y=0, tags=[]) True True Point(x=3, y=4, tags=['a']) 0 ['x', 'y', 'tags'] True True False\n{'x': 5, 'y': 6, 'tags': [1]} (7, 0, []) Point(x=1, y=9, tags=[]) ('x', 'y', 'tags')\nPoint.__init__() missing 1 required positional argument: 'x'\nPoint.__init__() takes from 2 to 4 positional arguments but 5 were given\nPoint.__init__() got an unexpected keyword argument 'z'\nunhashable type: 'Point'\nVersion(major=1, minor=2) True [Version(major=1, minor=5), Version(major=2, minor=0)] True x\nFrozenInstanceError cannot assign to field 'major'\nRect(width=4.0, height=6.0) 24.0 ['width', 'height', 'area']\nOptions(debug=False, level=3) Options(debug=False, level=1)\nMixed(a=1, b=2, c=5)\nChild(a=1, b='x') Child(a=5, b='y') a True\nmutable default <class 'list'> for field items is not allowed: use default_factory\nnon-default argument 'b' follows default argument 'a'\nDyn(x=1, y=5) 1\nFalse True\nTrue Node(name='a', children=[])\n" ) && ok;

	return ok;
}

bool proof::python_runs_contextlib_io_json ( ) {
	comp::project_reset ( );

	bool ok = true;

	base::writer streams;

	streams.add ( "import contextlib, io, json\nfrom contextlib import contextmanager, suppress, ExitStack, redirect_stdout, closing, nullcontext\n@contextmanager\ndef tag(name):\n    print(\"<\" + name + \">\")\n    try:\n        yield name.upper()\n    finally:\n        print(\"</\" + name + \">\")\nwith tag(\"b\") as shown:\n    print(\"inside\", shown)\n" );
	streams.add ( "@contextmanager\ndef guard():\n    try:\n        yield\n    except KeyError as error:\n        print(\"caught\", error)\nwith guard():\n    raise KeyError(\"k\")\nwith suppress(ZeroDivisionError):\n    1 / 0\nprint(\"after suppress\")\nlog = []\nwith ExitStack() as stack:\n    stack.callback(log.append, \"one\")\n    stack.callback(log.append, \"two\")\n" );
	streams.add ( "    value = stack.enter_context(nullcontext(5))\nprint(log, value)\nbuffer = io.StringIO()\nwith redirect_stdout(buffer):\n    print(\"hidden\", 1, 2)\nprint(repr(buffer.getvalue()))\nclass Thing:\n    def close(self):\n        print(\"closed\")\nwith closing(Thing()):\n    pass\n@tag(\"deco\")\ndef run():\n    print(\"running\")\n" );
	streams.add ( "run()\ns = io.StringIO(\"line1\\nline2\\nline3\")\nprint(s.readline(), s.read(3), s.tell(), list(s), s.seek(0), s.readlines())\nw = io.StringIO()\nprint(w.write(\"hello\"), w.seek(1), w.write(\"EY\"), w.getvalue(), w.truncate(2), w.getvalue())\nb = io.BytesIO(b\"abc\")\nb.seek(0, 2)\nb.write(b\"de\")\nprint(b.getvalue(), b.tell(), b.seek(1), b.read(2), isinstance(s, io.TextIOBase), isinstance(b, io.BufferedIOBase))\n" );
	streams.add ( "print(json.dumps({\"a\": [1, 2.5, None, True], \"b\": {\"c\": \"\303\251\\n\"}, 3: \"x\"}), json.dumps([1, 2], indent=2), json.dumps({\"b\": 1, \"a\": 2}, sort_keys=True, separators=(\",\", \":\")))\nprint(json.dumps(\"\360\237\230\200\", ensure_ascii=False), json.dumps(\"\360\237\230\200\"), json.dumps(float(\"nan\")), json.dumps({\"k\": (1, 2)}, indent=\"\\t\"), json.dumps([], indent=4), json.dumps({}))\n" );
	streams.add ( "print(json.loads('{\"a\": [1, 2.5, null, true, false], \"b\": \"\\\\u00e9\\\\n\", \"c\": -0.5e3}'), json.loads(\"[1, 2]\", object_hook=dict), json.loads('{\"x\": 1}', object_pairs_hook=list), json.loads(\"12345678901234567890\"), json.loads(\"NaN\"))\nfor bad in ['{\"a\" 1}', '[1, 2', '{\"a\": 1,}', '[1,]', 'tru', '\"abc', '{1: 2}', '[1] x', '', '\"\\\\q\"']:\n" );
	streams.add ( "    try:\n        json.loads(bad)\n    except json.JSONDecodeError as error:\n        print(type(error).__name__, error, error.pos, error.lineno, error.colno)\ntry:\n    json.dumps({\"a\": object()})\nexcept TypeError as error:\n    print(error)\ntry:\n    json.dumps({(1, 2): 3})\nexcept TypeError as error:\n    print(error)\n" );
	streams.add ( "print(json.dumps({(1, 2): 3}, skipkeys=True), json.dumps(object(), default=lambda o: \"obj\"), json.dumps([1.0, 1e20, -0.0, 3]))\nclass Enc(json.JSONEncoder):\n    def default(self, o):\n        if isinstance(o, set):\n            return sorted(o)\n        return super().default(o)\nprint(json.dumps({\"s\": {3, 1}}, cls=Enc), json.loads('{\"a\": \"1.5\"}', parse_float=str), json.loads(\"1.5\", parse_float=lambda t: \"F\" + t))\n" );
	streams.add ( "out = io.StringIO()\njson.dump({\"z\": 1}, out)\nprint(out.getvalue(), json.load(io.StringIO('[3]')))" );
	ok = py_gives ( streams.get ( ), "<b>\ninside B\n</b>\ncaught 'k'\nafter suppress\n['two', 'one'] 5\n'hidden 1 2\\n'\nclosed\n<deco>\nrunning\n</deco>\nline1\n lin 9 ['e2\\n', 'line3'] 0 ['line1\\n', 'line2\\n', 'line3']\n5 1 2 hEYlo 2 hE\nb'abcde' 5 1 b'bc' True True\n{\"a\": [1, 2.5, null, true], \"b\": {\"c\": \"\\u00e9\\n\"}, \"3\": \"x\"} [\n  1,\n  2\n] {\"a\":2,\"b\":1}\n\"\360\237\230\200\" \"\\ud83d\\ude00\" NaN {\n\011\"k\": [\n\011\0111,\n\011\0112\n\011]\n} [] {}\n{'a': [1, 2.5, None, True, False], 'b': '\303\251\\n', 'c': -500.0} [1, 2] [('x', 1)] 12345678901234567890 nan\nJSONDecodeError Expecting ':' delimiter: line 1 column 6 (char 5) 5 1 6\nJSONDecodeError Expecting ',' delimiter: line 1 column 6 (char 5) 5 1 6\nJSONDecodeError Illegal trailing comma before end of object: line 1 column 8 (char 7) 7 1 8\nJSONDecodeError Illegal trailing comma before end of array: line 1 column 3 (char 2) 2 1 3\nJSONDecodeError Expecting value: line 1 column 1 (char 0) 0 1 1\nJSONDecodeError Unterminated string starting at: line 1 column 1 (char 0) 0 1 1\nJSONDecodeError Expecting property name enclosed in double quotes: line 1 column 2 (char 1) 1 1 2\nJSONDecodeError Extra data: line 1 column 5 (char 4) 4 1 5\nJSONDecodeError Expecting value: line 1 column 1 (char 0) 0 1 1\nJSONDecodeError Invalid \\escape: line 1 column 2 (char 1) 1 1 2\nObject of type object is not JSON serializable\nkeys must be str, int, float, bool or None, not tuple\n{} \"obj\" [1.0, 1e+20, -0.0, 3]\n{\"s\": [1, 3]} {'a': '1.5'} F1.5\n{\"z\": 1} [3]\n" ) && ok;

	base::writer decoding;

	decoding.add ( "import json\nfor bad in ['\"a\\x01b\"', '\"\\\\u12x4\"', '\"\\\\ud800\"', '{\"a\":1 \"b\":2}', '[1 2]', ' ', '{\"a\"', '{\"a\":', '-', '01', '1.', '[-]']:\n    try:\n        print(repr(json.loads(bad)))\n    except json.JSONDecodeError as error:\n        print(error)" );
	ok = py_gives ( decoding.get ( ), "Invalid control character at: line 1 column 3 (char 2)\nInvalid \\uXXXX escape: line 1 column 3 (char 2)\n'\\ud800'\nExpecting ',' delimiter: line 1 column 8 (char 7)\nExpecting ',' delimiter: line 1 column 4 (char 3)\nExpecting value: line 1 column 2 (char 1)\nExpecting ':' delimiter: line 1 column 5 (char 4)\nExpecting value: line 1 column 6 (char 5)\nExpecting value: line 1 column 1 (char 0)\nExtra data: line 1 column 2 (char 1)\nExtra data: line 1 column 2 (char 1)\nExpecting value: line 1 column 2 (char 1)\n" ) && ok;

	return ok;
}

bool proof::python_runs_small_modules ( ) {
	comp::project_reset ( );

	bool ok = true;

	base::writer source;

	source.add ( "import types, numbers, keyword, fnmatch, shlex, fractions, uuid\nfrom fractions import Fraction\nns = types.SimpleNamespace(a=1, b=\"x\")\nns.c = 3\nprint(ns, ns.a, ns == types.SimpleNamespace(a=1, b=\"x\", c=3), vars(ns))\nproxy = types.MappingProxyType({\"k\": 1})\nprint(proxy[\"k\"], len(proxy), list(proxy), \"k\" in proxy)\n" );
	source.add ( "def f():\n    pass\nprint(isinstance(f, types.FunctionType), isinstance(len, types.BuiltinFunctionType), isinstance((x for x in []), types.GeneratorType), types.NoneType is type(None))\nprint(isinstance(3, numbers.Number), isinstance(3, numbers.Integral), isinstance(2.5, numbers.Real), isinstance(2.5, numbers.Integral), isinstance(Fraction(1, 2), numbers.Rational), isinstance(\"x\", numbers.Number))\n" );
	source.add ( "print(keyword.iskeyword(\"for\"), keyword.iskeyword(\"match\"), keyword.issoftkeyword(\"match\"), len(keyword.kwlist), keyword.kwlist[:4])\nprint(fnmatch.fnmatch(\"clip.mov\", \"*.mov\"), fnmatch.fnmatchcase(\"Clip.MOV\", \"*.mov\"), fnmatch.filter([\"a.py\", \"b.txt\", \"c.py\"], \"*.py\"), fnmatch.translate(\"*.py\"), fnmatch.fnmatch(\"x1\", \"x[0-9]\"), fnmatch.fnmatch(\"x!\", \"x[!a-z]\"))\n" );
	source.add ( "print(shlex.split('one \"two three\" four\\\\ five \\'six\\''), shlex.quote(\"a b\"), shlex.quote(\"safe\"), shlex.join([\"a\", \"b c\"]), shlex.split(\"a # comment\", comments=True))\na = Fraction(3, 4)\nb = Fraction(\"1/3\")\nprint(a, repr(b), a + b, a - b, a * b, a / b, a ** 2, -a, abs(Fraction(-1, 2)), a < b, a == Fraction(6, 8), a == 0.75, float(a), int(Fraction(7, 2)), round(Fraction(7, 2)), Fraction(0.5), Fraction(1.1).limit_denominator(10), a.numerator, a.denominator, Fraction(5), Fraction(\"2.5\"), a + 1, 1 + a, a * 0.5, hash(Fraction(1, 2)) == hash(0.5), Fraction(-3, -6), Fraction(1, 3) // Fraction(1, 6), Fraction(5, 3) % 1, divmod(Fraction(7, 2), 1), str(Fraction(3, 1)), a.as_integer_ratio(), Fraction(1, 3).is_integer())\n" );
	source.add ( "try:\n    Fraction(1, 0)\nexcept ZeroDivisionError as error:\n    print(error)\nu = uuid.UUID(\"12345678-1234-5678-1234-567812345678\")\nprint(u, repr(u), u.hex, u.version, u.int, str(uuid.UUID(bytes=b\"\\x00\" * 16)), uuid.uuid5(uuid.NAMESPACE_DNS, \"python.org\"), uuid.uuid3(uuid.NAMESPACE_URL, \"x\"), len(str(uuid.uuid4())), uuid.uuid4().version, u == uuid.UUID(u.hex), u.bytes[:4], uuid.UUID(int=255))\n" );
	source.add ( "x = 0x12345678123456781234567812345678\nprint(\"%032x\" % x, \"%x\" % -x, \"%X\" % x, \"%o\" % x, \"%d\" % x, \"%+d\" % x, \"%40d\" % -x)\nprint(format(x, \"032x\"), format(x, \",\"), format(-x, \"_\"), format(x, \"#x\"), format(x, \"#b\")[:12], format(x, \"e\"), format(x, \".3f\")[-8:], format(x, \">50\"), f\"{x:x}\", f\"{-x:X}\")\nprint(\"%032x\" % 255, \"%5.2f\" % x, \"{:g}\".format(x), format(2**64, \"n\"), format(True, \"x\"))\n" );
	source.add ( "print(format(1234567, \"_\"), format(255, \"_x\"), format(65535, \"_b\"), format(1234.5, \"_.2f\"), format(1.5, \"n\"), format(12345, \"n\"))\nfor spec in (\",x\", \",n\", \"_n\"):\n    try:\n        format(255, spec)\n    except ValueError as error:\n        print(error)" );
	ok = py_gives ( source.get ( ), "namespace(a=1, b='x', c=3) 1 True {'a': 1, 'b': 'x', 'c': 3}\n1 1 ['k'] True\nTrue True True True\nTrue True True False True False\nTrue False True 35 ['False', 'None', 'True', 'and']\nTrue False ['a.py', 'c.py'] (?s:.*\\.py)\\z True True\n['one', 'two three', 'four five', 'six'] 'a b' safe a 'b c' ['a']\n3/4 Fraction(1, 3) 13/12 5/12 1/4 9/4 9/16 -3/4 1/2 False True True 0.75 3 4 1/2 11/10 3 4 5 5/2 7/4 7/4 0.375 True 1/2 2 2/3 (3, Fraction(1, 2)) 3 (3, 4) False\nFraction(1, 0)\n12345678-1234-5678-1234-567812345678 UUID('12345678-1234-5678-1234-567812345678') 12345678123456781234567812345678 None 24197857161011715162171839636988778104 00000000-0000-0000-0000-000000000000 886313e1-3b8a-5372-9b90-0c9aee199e5d 60a7f89c-e446-309c-8b4f-460bfdfd0dee 36 4 True b'\\x124Vx' 00000000-0000-0000-0000-0000000000ff\n12345678123456781234567812345678 -12345678123456781234567812345678 12345678123456781234567812345678 221505317004432126360110642547402215053170 24197857161011715162171839636988778104 +24197857161011715162171839636988778104  -24197857161011715162171839636988778104\n12345678123456781234567812345678 24,197,857,161,011,715,162,171,839,636,988,778,104 -24_197_857_161_011_715_162_171_839_636_988_778_104 0x12345678123456781234567812345678 0b1001000110 2.419786e+37 3072.000             24197857161011715162171839636988778104 12345678123456781234567812345678 -12345678123456781234567812345678\n000000000000000000000000000000ff 24197857161011712947250782326669443072.00 2.41979e+37 18446744073709551616 1\n1_234_567 ff 1111_1111_1111_1111 1_234.50 1.5 12345\nCannot specify ',' with 'x'.\nCannot specify ',' with 'n'.\nCannot specify '_' with 'n'.\n" ) && ok;

	return ok;
}

bool proof::python_runs_builtins ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer values;
	base::writer files;

	values.add ( "print(ascii('h\\u00e9llo \\U0001F600'), bin(10), hex(255), oct(8), bin(-5), hex(2**70), callable(len), callable(5), callable(lambda: 1))\n" );
	values.add ( "class C:\n    def __init__(self):\n        self.a = 1\n        self.b = 2\n    def __call__(self, x):\n        return x * 3\nc = C()\nprint(c(4), callable(c), vars(c), sorted(vars(c)), hasattr(c, 'a'))\ndelattr(c, 'a')\n" );
	values.add ( "print(hasattr(c, 'a'), [n for n in dir(c) if not n.startswith('__')], '__init__' in dir(c), '__class__' in dir(c))\n" );
	values.add ( "print(hash(1), hash(-1), hash(2**61), hash(1.5), hash(0.5), hash(True), hash((1, 2)), hash(()), hash(1.0) == hash(1))\n" );
	values.add ( "it = iter([1, 2, 3])\nprint(next(it), next(it), list(it), list(iter('ab')), list(iter(lambda: 1, 1)))\nsentinel = object()\nprint(sentinel is sentinel, isinstance(5, object), isinstance(c, object), type(sentinel).__name__)" );
	ok = py_gives ( values.get ( ), "'h\\xe9llo \\U0001f600' 0b1010 0xff 0o10 -0b101 0x400000000000000000 True False True\n12 True {'a': 1, 'b': 2} ['a', 'b'] True\nFalse ['b'] True True\n1 -2 1 1152921504606846977 1152921504606846976 1 -3550055125485641917 5740354900026072187 True\n1 2 [3] ['a', 'b'] []\nTrue True True object\n" ) && ok;
	files.add ( "path = 'build/py_open_proof.txt'\nwith open(path, 'w') as f:\n    f.write('line one\\nline two\\n')\nwith open(path) as f:\n    print(repr(f.read()))\nwith open(path) as f:\n    print(f.readlines())\nwith open(path, 'a') as f:\n    print(f.write('three'))\n" );
	files.add ( "print(open(path).read().splitlines(), [line.strip() for line in open(path)])\ntry:\n    open('build/missing_proof_file.txt')\nexcept FileNotFoundError as e:\n    print(type(e).__name__, isinstance(e, OSError))\n" );
	files.add ( "try:\n    input('ask: ')\nexcept EOFError as e:\n    print('eof', e)\ntry:\n    hash([])\nexcept TypeError as e:\n    print(e)" );
	ok = py_gives ( files.get ( ), "'line one\\nline two\\n'\n['line one\\n', 'line two\\n']\n5\n['line one', 'line two', 'three'] ['line one', 'line two', 'three']\nFileNotFoundError True\nask: eof EOF when reading a line\nunhashable type: 'list'\n" ) && ok;
	host::remove_file ( "build/py_open_proof.txt" );

	return ok;
}

bool proof::python_handles_text ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer wide;
	base::writer methods;
	base::writer formats;

	wide.add ( "s = 'h\\u00e9llo w\\u00f6rld \\U0001F600!'\ne = '\\u00e9'\nprint(len(s), s[1], s[-2], s[1:4], s.find('o'), s.index('w'), s.upper(), s.title(), s[::-1], list(s)[:3])\n" );
	wide.add ( "print('\\u00c9t\\u00e9'.lower(), 'stra\\u00dfe'.upper(), e.isalpha(), '\\u0663'.isdigit(), ord(s[12]), chr(233), repr(s))\n" );
	wide.add ( "print(s.count('l'), s.replace('l', 'L', 2), s.split(' '), '-'.join(s[:3]), s.startswith('h\\u00e9'), s.center(20, '*'), s.ljust(18, '.') + '|', s.rjust(18) + '|', f'{s:>20}|', f'{e:*^5}')" );
	ok = py_gives ( wide.get ( ), "14 \xc3\xa9 \xf0\x9f\x98\x80 \xc3\xa9ll 4 6 H\xc3\x89LLO W\xc3\x96RLD \xf0\x9f\x98\x80! H\xc3\xa9llo W\xc3\xb6rld \xf0\x9f\x98\x80! !\xf0\x9f\x98\x80 dlr\xc3\xb6w oll\xc3\xa9h ['h', '\xc3\xa9', 'l']\n\xc3\xa9t\xc3\xa9 STRASSE True True 128512 \xc3\xa9 'h\xc3\xa9llo w\xc3\xb6rld \xf0\x9f\x98\x80!'\n3 h\xc3\xa9LLo w\xc3\xb6rld \xf0\x9f\x98\x80! ['h\xc3\xa9llo', 'w\xc3\xb6rld', '\xf0\x9f\x98\x80!'] h-\xc3\xa9-l True ***h\xc3\xa9llo w\xc3\xb6rld \xf0\x9f\x98\x80!*** h\xc3\xa9llo w\xc3\xb6rld \xf0\x9f\x98\x80!....|     h\xc3\xa9llo w\xc3\xb6rld \xf0\x9f\x98\x80!|       h\xc3\xa9llo w\xc3\xb6rld \xf0\x9f\x98\x80!| **\xc3\xa9**\n" ) && ok;
	methods.add ( "print('a,b,,c'.split(','), ' a  b c '.split(), ' a b c '.split(None, 1), ' a b c '.rsplit(None, 1), 'a-b-c'.rsplit('-', 1), 'aaa'.rsplit('aa'))\n" );
	methods.add ( "print('abc'.find('', 1), 'abc'.rfind(''), 'abc'.find('', 5), 'abc'.count(''), 'ababa'.count('aba'), 'hello'.rfind('l'), 'hello'.find('l', 3), 'hello'.startswith('ll', 2), 'hello'.endswith('ell', 0, 4))\n" );
	methods.add ( "print('key=value=x'.partition('='), 'key=value=x'.rpartition('='), 'nothing'.partition('='), 'a\\nb\\r\\nc\\rd'.splitlines(), 'a\\nb\\n'.splitlines(True), 'a\\tbc\\td'.expandtabs(4))\n" );
	methods.add ( "print('Hello World'.swapcase(), 'Stra\\u00dfe'.casefold(), 'TestHook'.removeprefix('Test'), 'file.txt'.removesuffix('.txt'), 'ABC'.isupper(), 'abc1'.islower(), ' \\t'.isspace(), 'abc123'.isalnum(), '\\u00bd'.isnumeric(), '12'.isdecimal(), '_name1'.isidentifier(), '1x'.isidentifier())\n" );
	methods.add ( "print('Hello World'.istitle(), 'Hello world'.istitle(), 'tab\\there'.isprintable(), 'ok'.isascii(), '\\u00e9'.isascii(), \"they're bill's\".title(), 'hello WORLD'.capitalize(), '3rd place'.title())\n" );
	methods.add ( "print('hello'.translate(str.maketrans('el', 'ip')), 'abc'.translate({97: 'x', 98: None}), str.upper('abc'), '{name} is {age}'.format_map({'name': 'Ann', 'age': 7}), '  x  '.strip(), 'xxhixx'.strip('x'), '\\u3000wide\\u3000'.strip())" );
	ok = py_gives ( methods.get ( ), "['a', 'b', '', 'c'] ['a', 'b', 'c'] ['a', 'b c '] [' a b', 'c'] ['a-b', 'c'] ['a', '']\n1 3 -1 4 1 3 3 True True\n('key', '=', 'value=x') ('key=value', '=', 'x') ('nothing', '', '') ['a', 'b', 'c', 'd'] ['a\\n', 'b\\n'] a   bc  d\nhELLO wORLD strasse Hook file True True True True True True True False\nTrue False False True False They'Re Bill'S Hello world 3Rd Place\nhippo xc ABC Ann is 7 x hi wide\n" ) && ok;
	formats.add ( "print('%5.2f|%-5d|%05d|%x|%#X|%#o|%.3e|%c|%r|%s' % (3.14159, 42, 42, 255, 255, 8, 12345.678, 65, 'q', None))\n" );
	formats.add ( "print('%(name)s is %(age)03d' % {'name': 'Ann', 'age': 7}, '%-6s|%6s|%.2s' % ('ab', 'cd', 'xyz'), '%+d %+.1f % d' % (5, 2.25, 3), '100%% done' % ())\n" );
	formats.add ( "print(f'{2.675:.2f} {0.125:.2f} {1e20:.1f} {12345.6789:,.2f} {255:#010x} {-42:=8d} {3.0:g} {0.0001234:g} {123456789.0:g} {1234.5:e}')" );
	ok = py_gives ( formats.get ( ), " 3.14|42   |00042|ff|0XFF|0o10|1.235e+04|A|'q'|None\nAnn is 007 ab    |    cd|xy +5 +2.2  3 100% done\n2.67 0.12 100000000000000000000.0 12,345.68 0x000000ff -     42 3 0.0001234 1.23457e+08 1.234500e+03\n" ) && ok;
	ok = py_fails_with ( "'%d' % 'x'", "TypeError: %d format: a real number is required, not str" ) && ok;
	ok = py_fails_with ( "'%s %s' % ('a',)", "TypeError: not enough arguments for format string" ) && ok;
	ok = py_fails_with ( "'%s' % ('a', 'b')", "TypeError: not all arguments converted during string formatting" ) && ok;
	ok = py_fails_with ( "'x'.center(5, 'ab')", "TypeError: The fill character must be exactly one character long" ) && ok;
	ok = py_fails_with ( "'abc'.index('z')", "ValueError: substring not found" ) && ok;
	ok = py_fails_with ( "print('\\U00110000')", "SyntaxError: illegal Unicode character" ) && ok;

	return ok;
}

bool proof::python_runs_async ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer tasks;
	base::writer streams;

	tasks.add ( "import asyncio\n\nasync def worker(name, delay, log):\n    log.append(f'{name} start')\n    await asyncio.sleep(delay)\n    log.append(f'{name} done')\n    return name.upper()\n\n" );
	tasks.add ( "async def main():\n    log = []\n    results = await asyncio.gather(worker('a', 2, log), worker('b', 1, log), worker('c', 0, log))\n    print(results)\n    print(log)\n    task = asyncio.create_task(worker('d', 5, log))\n    try:\n        await asyncio.wait_for(task, 1)\n    except asyncio.TimeoutError:\n        print('timed out', task.cancelled())\n" );
	tasks.add ( "    lock = asyncio.Lock()\n    order = []\n    async def guarded(n):\n        async with lock:\n            order.append(n)\n            await asyncio.sleep(0.1)\n            order.append(-n)\n    await asyncio.gather(guarded(1), guarded(2))\n    print(order)\n" );
	tasks.add ( "    queue = asyncio.Queue()\n    async def producer():\n        for i in range(3):\n            await queue.put(i)\n            await asyncio.sleep(0.5)\n        await queue.put(None)\n    async def consumer():\n        got = []\n        while True:\n            item = await queue.get()\n            if item is None:\n                return got\n            got.append(item * 10)\n    _, got = await asyncio.gather(producer(), consumer())\n    print(got)\n    return 'finished'\n\nprint(asyncio.run(main()))" );
	ok = py_gives ( tasks.get ( ), "['A', 'B', 'C']\n['a start', 'b start', 'c start', 'c done', 'b done', 'a done']\ntimed out True\n[1, -1, 2, -2]\n[0, 10, 20]\nfinished\n" ) && ok;
	streams.add ( "import asyncio\n\nasync def countdown(n):\n    while n > 0:\n        yield n\n        await asyncio.sleep(0)\n        n -= 1\n\n" );
	streams.add ( "async def use_generators():\n    print([x async for x in countdown(3)])\n    total = 0\n    async for value in countdown(4):\n        total += value\n    else:\n        print('loop finished', total)\n    print({x: x * x async for x in countdown(2)})\n    squares = [await asyncio.sleep(0, n * n) for n in range(3)]\n    print(squares)\n\nasyncio.run(use_generators())\n\n" );
	streams.add ( "class Resource:\n    async def __aenter__(self):\n        print('open')\n        return self\n    async def __aexit__(self, kind, error, trace):\n        print('close', kind.__name__ if kind else None)\n        return True\n\nasync def guarded():\n    async with Resource() as r:\n        raise ValueError('inside')\n    print('swallowed')\n\nasyncio.run(guarded())\n\n" );
	streams.add ( "async def fails():\n    await asyncio.sleep(1)\n    raise KeyError('missing')\n\nasync def catcher():\n    try:\n        await fails()\n    except KeyError as e:\n        print('caught', e)\n    results = await asyncio.gather(fails(), asyncio.sleep(2, 'ok'), return_exceptions=True)\n    print([type(r).__name__ for r in results])\n\nasyncio.run(catcher())" );
	ok = py_gives ( streams.get ( ), "[3, 2, 1]\nloop finished 10\n{2: 4, 1: 1}\n[0, 1, 4]\nopen\nclose ValueError\nswallowed\ncaught 'missing'\n['KeyError', 'str']\n" ) && ok;
	ok = py_fails_with ( "def f():\n    await g()", "SyntaxError: 'await' outside async function" ) && ok;
	ok = py_fails_with ( "import asyncio\nasyncio.run(5)", "ValueError: a coroutine was expected, got 5" ) && ok;
	ok = py_fails_with ( "import asyncio\nasync def f():\n    await 5\nasyncio.run(f())", "TypeError: object int can't be used in 'await' expression" ) && ok;
	ok = py_fails_with ( "import itertools_missing", "ModuleNotFoundError: No module named 'itertools_missing'" ) && ok;

	return ok;
}

bool proof::python_runs_loop_else_and_unpacking ( ) {
	comp::project_reset ( );

	bool ok = true;
	base::writer loops;
	base::writer kept;

	loops.add ( "for i in range(3):\n    if i == 5:\n        break\nelse:\n    print('no break')\nfor i in range(3):\n    if i == 1:\n        break\nelse:\n    print('never')\nn = 0\nwhile n < 3:\n    n += 1\nelse:\n    print('while done', n)\n" );
	loops.add ( "while True:\n    break\nelse:\n    print('never')\nfor x in []:\n    pass\nelse:\n    print('empty else')\nfor outer in range(2):\n    for inner in range(2):\n        if inner == 5:\n            break\n    else:\n        print('inner else', outer)\n" );
	loops.add ( "a = [1, 2]\nb = (3, 4)\nprint([*a, *b, 5], (*a, 0), {*a, *b} == {1, 2, 3, 4}, [*'hi'], {**{'x': 1}, 'y': 2, **{'x': 3}}, [*range(3)], (*a,), {**{1: 'a'}, 2: 'b'})" );
	ok = py_gives ( loops.get ( ), "no break\nwhile done 3\nempty else\ninner else 0\ninner else 1\n[1, 2, 3, 4, 5] (1, 2, 0) True ['h', 'i'] {'x': 3, 'y': 2} [0, 1, 2] (1, 2) {1: 'a', 2: 'b'}\n" ) && ok;
	kept.add ( "def append(item, into=[]):\n    into.append(item)\n    return into\nprint(append(1), append(2), append(3, []))\nfs = [lambda x=i: x for i in range(3)]\nprint([f() for f in fs])\n" );
	kept.add ( "k = 10\ndef show(v=k):\n    return v\nk = 20\nprint(show())\nclass Box:\n    def put(self, item, into=None, *, tag='t'):\n        return (item, into, tag)\nprint(Box().put(1), Box().put(2, 3, tag='u'))" );
	ok = py_gives ( kept.get ( ), "[1, 2] [1, 2] [3]\n[0, 1, 2]\n10\n(1, None, 't') (2, 3, 'u')\n" ) && ok;

	return ok;
}

bool proof::python_runs_generators ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = py_gives ( "def count_up(n):\n    i = 0\n    while i < n:\n        yield i\n        i += 1\n\ndef squares(items):\n    for x in items:\n        yield x * x\n    yield 'done'\n\ndef chain(a, b):\n    yield from a\n    yield from b\n\ngen = count_up(3)\nprint(next(gen), next(gen), next(gen), next(gen, 'empty'))\nprint(list(count_up(5)), sum(count_up(10)), list(squares([1, 2, 3])))\nprint(list(chain([1, 2], count_up(2))), sorted(squares([3, 1, 2]), key=str))\nfor i, v in enumerate(count_up(3)):\n    print(i, v, end='; ')\nprint()\na, b = count_up(2)\nprint(a, b, type(gen).__name__)", "0 1 2 empty\n[0, 1, 2, 3, 4] 45 [1, 4, 9, 'done']\n[1, 2, 0, 1] [1, 4, 9, 'done']\n0 0; 1 1; 2 2; \n0 1 generator\n" ) && ok;
	ok = py_gives ( "def fib():\n    a, b = 0, 1\n    while True:\n        yield a\n        a, b = b, a + b\n\nout = []\nfor n in fib():\n    if n > 50:\n        break\n    out.append(n)\nprint(out)\ng = fib()\nprint([next(g) for _ in range(5)], next(g))\n\nclass Box:\n    def __init__(self, items):\n        self.items = items\n    def __iter__(self):\n        return [i * 10 for i in self.items]\n    def evens(self):\n        for i in self.items:\n            if i % 2 == 0:\n                yield i\nprint(list(Box([1, 2, 3, 4]).evens()), list(Box([1, 2])))\n\ndef outer():\n    def inner(k):\n        for j in range(k):\n            yield j * k\n    return [list(inner(k)) for k in range(1, 4)]\nprint(outer())", "[0, 1, 1, 2, 3, 5, 8, 13, 21, 34]\n[0, 1, 1, 2, 3] 5\n[2, 4] [10, 20]\n[[0], [0, 2], [0, 3, 6]]\n" ) && ok;

	base::writer control;
	base::writer lazy;

	control.add ( "def gen():\n    try:\n        yield 1\n        yield 2\n    finally:\n        print('cleanup')\ng = gen()\nprint(next(g))\ng.close()\nprint(list(g))\n" );
	control.add ( "def echo():\n    received = yield 'ready'\n    while True:\n        received = yield f'got {received}'\ne = echo()\nprint(next(e), e.send('a'), e.send('b'))\n" );
	control.add ( "def guarded():\n    try:\n        yield 1\n    except ValueError as err:\n        yield f'handled {err}'\nh = guarded()\nprint(next(h), h.throw(ValueError('bad')))\n" );
	control.add ( "def counter():\n    total = 0\n    while True:\n        step = yield total\n        if step is None:\n            break\n        total += step\nc = counter()\nnext(c)\nprint(c.send(5), c.send(2))\n" );
	control.add ( "def pairs():\n    x = yield\n    y = yield x * 2\n    print('y is', y)\np = pairs()\nnext(p)\nprint(p.send(4))\ntry:\n    p.send(9)\nexcept StopIteration:\n    print('stopped')\nfresh = counter()\ntry:\n    fresh.send(1)\nexcept TypeError as err:\n    print(err)" );
	ok = py_gives ( control.get ( ), "1\ncleanup\n[]\nready got a got b\n1 handled bad\n5 7\n8\ny is 9\nstopped\ncan't send non-None value to a just-started generator\n" ) && ok;
	lazy.add ( "squares = (x * x for x in range(3))\nprint(type(squares).__name__, next(squares), list(squares))\n" );
	lazy.add ( "def make():\n    fs = []\n    for i in range(3):\n        fs.append(lambda: i)\n        yield len(fs)\n    yield [f() for f in fs]\nprint(list(make()))\n" );
	lazy.add ( "def inner():\n    got = yield 'inner start'\n    yield f'inner got {got}'\n    return 'inner result'\ndef outer():\n    result = yield from inner()\n    yield f'outer got {result}'\no = outer()\nprint(next(o), o.send('x'), next(o))\n" );
	lazy.add ( "def chain():\n    yield from [1, 2]\n    yield from 'ab'\n    yield from (n * 10 for n in range(2))\nprint(list(chain()), sum(x for x in range(5)), any(x > 2 for x in range(100)))\n" );
	lazy.add ( "touched = (print('touched', n) or n for n in [7])\nprint('before')\nprint(list(touched))" );
	ok = py_gives ( lazy.get ( ), "generator 0 [1, 4]\n[1, 2, 3, [2, 2, 2]]\ninner start inner got x outer got inner result\n[1, 2, 'a', 'b', 0, 10] 10 True\nbefore\ntouched 7\n[7]\n" ) && ok;

	return ok;
}

bool proof::python_spreads_arguments ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = py_gives ( "def total(first, *rest, scale=1, **extra):\n    return (first + sum(rest)) * scale, rest, sorted(extra.items())\nprint(total(1, 2, 3))\nprint(total(1, 2, scale=10, name='x', size=4))", "(6, (2, 3), [])\n(30, (2,), [('name', 'x'), ('size', 4)])\n" ) && ok;
	ok = py_gives ( "def total(first, *rest, scale=1, **extra):\n    return (first + sum(rest)) * scale, sorted(extra)\nnumbers = [4, 5, 6]\noptions = {'scale': 2, 'tag': 't'}\nprint(total(*numbers, **options))\nprint(total(0, *range(3), *numbers))", "(30, ['tag'])\n(18, [])\n" ) && ok;
	ok = py_gives ( "def only(a, *, b, c=3):\n    return a, b, c\nprint(only(1, b=2))\nprint(only(1, c=4, b=5))", "(1, 2, 3)\n(1, 5, 4)\n" ) && ok;
	ok = py_gives ( "class Box:\n    def put(self, *items, **labels):\n        return len(items), sorted(labels)\nprint(Box().put(*'abc', **{'x': 1}))\nprint(max(*[3, 9, 2]))", "(3, ['x'])\n9\n" ) && ok;
	ok = py_gives ( "def keys(**kw):\n    return kw\nprint(keys())\nprint(keys(a=1, **{'b': 2}))", "{}\n{'a': 1, 'b': 2}\n" ) && ok;
	ok = py_fails_with ( "def only(a, *, b):\n    pass\nonly(1, 2)", "TypeError: only() takes 1 positional argument but 2 were given" ) && ok;
	ok = py_fails_with ( "def f(*a):\n    pass\nf(b=1)", "TypeError: f() got an unexpected keyword argument 'b'" ) && ok;
	ok = py_fails_with ( "def f(**a, b):\n    pass", "SyntaxError: arguments cannot follow var-keyword argument" ) && ok;
	ok = py_fails_with ( "def f(*a=1):\n    pass", "SyntaxError: var-positional and var-keyword arguments cannot have default values" ) && ok;

	return ok;
}

bool proof::python_runs_with_blocks ( ) {
	comp::project_reset ( );

	const char* guard = "log = []\nclass Guard:\n    def __init__(self, name):\n        self.name = name\n    def __enter__(self):\n        log.append('enter ' + self.name)\n        return self.name.upper()\n    def __exit__(self, kind, error, trace):\n        log.append('exit ' + self.name + ' ' + ('clean' if kind is None else kind.__name__))\n        return self.name == 'quiet'\n";
	base::writer nested;
	base::writer quiet;
	base::writer loud;
	base::writer early;
	bool ok = true;

	nested.add ( guard ).add ( "with Guard('a') as value, Guard('b') as other:\n    log.append(value + other)\nprint(log)" );
	quiet.add ( guard ).add ( "with Guard('quiet'):\n    raise ValueError('hidden')\nprint(log)" );
	loud.add ( guard ).add ( "try:\n    with Guard('loud'):\n        raise KeyError('shown')\nexcept KeyError:\n    log.append('caught')\nprint(log)" );
	early.add ( guard ).add ( "def early():\n    with Guard('ret'):\n        return 7\nfor i in range(2):\n    with Guard(str(i)):\n        if i == 0:\n            continue\n        break\nprint(early(), log)" );
	ok = py_gives ( nested.get ( ), "['enter a', 'enter b', 'AB', 'exit b clean', 'exit a clean']\n" ) && ok;
	ok = py_gives ( quiet.get ( ), "['enter quiet', 'exit quiet ValueError']\n" ) && ok;
	ok = py_gives ( loud.get ( ), "['enter loud', 'exit loud KeyError', 'caught']\n" ) && ok;
	ok = py_gives ( early.get ( ), "7 ['enter 0', 'exit 0 clean', 'enter 1', 'exit 1 clean', 'enter ret', 'exit ret clean']\n" ) && ok;
	ok = py_fails_with ( "with 5:\n    pass", "AttributeError: 'int' object has no attribute '__enter__'" ) && ok;

	return ok;
}

bool proof::finally_runs_on_every_exit ( ) {
	comp::project_reset ( );

	bool ok = true;
	script::run_report report;

	ok = py_gives ( "log = []\ndef early():\n    try:\n        return 7\n    finally:\n        log.append('finally')\nprint(early(), log)", "7 ['finally']\n" ) && ok;
	ok = py_gives ( "log = []\nfor i in range(3):\n    try:\n        if i == 1:\n            break\n        continue\n    finally:\n        log.append(i)\nprint(log)", "[0, 1]\n" ) && ok;
	ok = py_gives ( "log = []\ndef deep():\n    try:\n        try:\n            return 'in'\n        finally:\n            log.append('inner')\n    finally:\n        log.append('outer')\nprint(deep(), log)", "in ['inner', 'outer']\n" ) && ok;
	ok = py_gives ( "def swallow():\n    try:\n        try:\n            return 1\n        finally:\n            raise ValueError('late')\n    except ValueError as e:\n        return str(e)\nprint(swallow())", "late\n" ) && ok;
	ok = py_gives ( "def g():\n    try:\n        yield 1\n        print('after first')\n        raise ValueError('inside')\n    except ValueError as e:\n        print('inner caught', e)\n    finally:\n        print('finally ran')\n    yield 2\n\nit = g()\nprint(next(it))\ntry:\n    raise KeyError('outer')\nexcept KeyError as e:\n    print('outer caught', e)\nprint(next(it))\nprint(list(it))", "1\nouter caught 'outer'\nafter first\ninner caught inside\nfinally ran\n2\n[]\n" ) && ok;

	bool js_ran = script::run_source ( script::language::JAVASCRIPT, "const log = [];\nfunction early() { try { return 7; } finally { log.push('f'); } }\nfor (let i = 0; i < 3; i++) { try { if (i == 1) break; } finally { log.push(i); } }\nconsole.log(early(), log.join(','));", "case.js", 0, report );

	ok = js_ran && base::equal ( report.output.size ( ) ? report.output.get ( ) : "", "7 0,1,f\n" ) && ok;

	return ok;
}

bool proof::python_runs_sets ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = py_gives ( "a = {1, 2, 3, 3}\nb = set([2, 3, 4])\nprint(a, len(a), set(), frozenset(), frozenset([1]))\nprint(a | b, a & b, a - b, a ^ b)", "{1, 2, 3} 3 set() frozenset() frozenset({1})\n{1, 2, 3, 4} {2, 3} {1} {1, 4}\n" ) && ok;
	ok = py_gives ( "a = {1, 2, 3}\nprint(a <= {1, 2, 3, 9}, a < a, a >= {1}, a == {3, 2, 1}, {1} == frozenset({1}), {1} == {1: None})", "True False True True True False\n" ) && ok;
	ok = py_gives ( "a = {1, 2, 3}\na.add(7)\na.discard(42)\na.remove(1)\nprint(sorted(a), 7 in a, 1 in a)\nprint(a.union([10]), a.intersection({2, 3}, [3]), a.difference({2}), a.symmetric_difference({2, 9}))", "[2, 3, 7] True False\n{2, 3, 7, 10} {3} {3, 7} {3, 7, 9}\n" ) && ok;
	ok = py_gives ( "a = {2, 3}\nprint(a.issubset([1, 2, 3]), a.issuperset([]), a.isdisjoint({100}))\nc = a.copy()\nc.update([1], (5,))\nc.difference_update({3})\nc.intersection_update(range(4))\nprint(sorted(c), type(c).__name__, isinstance(c, set), isinstance(c, dict), isinstance(frozenset(), frozenset))", "True True True\n[1, 2] set True False True\n" ) && ok;
	ok = py_gives ( "print({x % 3 for x in range(10)}, sorted(set('hello')))\ns = {1}\nprint(s.pop(), s, bool(s), bool({0}))\nseen = set()\nfor word in ['a', 'b', 'a']:\n    if word not in seen:\n        seen.add(word)\nprint(len(seen), [x for x in seen])", "{0, 1, 2} ['e', 'h', 'l', 'o']\n1 set() False True\n2 ['a', 'b']\n" ) && ok;
	ok = py_fails_with ( "set().pop()", "KeyError: 'pop from an empty set'" ) && ok;
	ok = py_fails_with ( "x = {[1]}", "TypeError: unhashable type: 'list'" ) && ok;
	ok = py_fails_with ( "{1}.remove(5)", "KeyError: 5" ) && ok;
	ok = py_fails_with ( "frozenset([1]).add(2)", "AttributeError: 'frozenset' object has no attribute 'add'" ) && ok;
	ok = py_fails_with ( "set(5)", "TypeError" ) && ok;

	return ok;
}

bool proof::python_grows_big_integers ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = py_gives ( "f = 1\nfor i in range(1, 31):\n    f *= i\nprint(f)\nprint(2 ** 100, -2 ** 64, 2 ** 64 - 1)\nprint(9223372036854775807 + 1, -9223372036854775808 - 1)", "265252859812191058636308480000000\n1267650600228229401496703205376 -18446744073709551616 18446744073709551615\n9223372036854775808 -9223372036854775809\n" ) && ok;
	ok = py_gives ( "a = 123456789012345678901234567890\nb = 987654321098765432109876543210\nprint(a * b)\nprint(b // a, b % a, -b // a, -b % a, b // -a, b % -a)\nprint(a + b, a - b, a / b, float(a))", "121932631137021795226185032733622923332237463801111263526900\n8 9000000000900000000090 -9 123456780012345678001234567800 -9 -123456780012345678001234567800\n1111111110111111111011111111100 -864197532086419753208641975320 0.1249999988609375 1.2345678901234568e+29\n" ) && ok;
	ok = py_gives ( "print(1 << 100, (1 << 100) >> 99, -(1 << 100) >> 98, ~(1 << 70))\nprint((1 << 70) & ((1 << 70) - 1), (1 << 70) | 1, -(1 << 70) & 0xff, (1 << 70) ^ -1)\nprint(0xffffffffffffffffffff, int('123456789012345678901234567890'), int('ff' * 10, 16), int('-0b101', 0), int('1_000'))", "1267650600228229401496703205376 2 -4 -1180591620717411303425\n0 1180591620717411303425 0 -1180591620717411303425\n1208925819614629174706175 123456789012345678901234567890 1208925819614629174706175 -5 1000\n" ) && ok;
	ok = py_gives ( "a = 10 ** 30\nprint(abs(-a), repr(-a), type(a).__name__, isinstance(a, int), {a: 'big'}[10 ** 30], a in [a], sorted([a, -a, 3]))\nprint(sum([2 ** 63, 2 ** 63]), max(a, 7), f'{a}', a // 10 ** 29, (-3) ** 41, 2 ** 64 - 2 ** 64, type(2 ** 64 - 2 ** 64).__name__)\nprint(a < a + 1, a == 10 ** 30, a > 5, 5 < a, a * 1.5, int(3.5e30), int(-1e20), bool(a), a + 0.5 > a, a == 1e30, 2 ** 53 + 1 == 2.0 ** 53)", "1000000000000000000000000000000 -1000000000000000000000000000000 int True big True [-1000000000000000000000000000000, 3, 1000000000000000000000000000000]\n18446744073709551616 1000000000000000000000000000000 1000000000000000000000000000000 10 -36472996377170786403 0 int\nTrue True True True 1.5000000000000002e+30 3500000000000000210333675290624 -100000000000000000000 True True False False\n" ) && ok;
	ok = py_fails_with ( "(10 ** 30) // 0", "ZeroDivisionError: integer division or modulo by zero" ) && ok;
	ok = py_fails_with ( "float(10 ** 400)", "OverflowError: int too large to convert to float" ) && ok;
	ok = py_fails_with ( "int('12abc')", "ValueError: invalid literal for int() with base 10: '12abc'" ) && ok;
	ok = py_fails_with ( "x = 7 ** (10 ** 12)", "MemoryError" ) && ok;

	return ok;
}

bool proof::floats_read_and_print_exactly ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = py_gives ( "print(1e23, 5e-324, 4.9406564584124654e-324, 1.7976931348623157e308, 2.2250738585072014e-308)\nprint(0.1 + 0.2, 1 / 3, 2 / 3, 1e16, 1e15, 123456.789, 1e-05, 9007199254740993.0, 1.2345678901234568e+29)\nprint(float('0.1') == 0.1, float('1e400'), 2.0 ** 80 == 2 ** 80, (-2.0) ** 3, 2.0 ** -2, int(2.0 ** 80))\nprint(9.999999999500001e-11, 9.9999999995e-11, 99999999999999.99, 9.96e-20)", "1e+23 5e-324 5e-324 1.7976931348623157e+308 2.2250738585072014e-308\n0.30000000000000004 0.3333333333333333 0.6666666666666666 1e+16 1000000000000000.0 123456.789 1e-05 9007199254740992.0 1.2345678901234568e+29\nTrue inf True -8.0 0.25 1208925819614629174706176\n9.999999999500001e-11 9.9999999995e-11 99999999999999.98 9.96e-20\n" ) && ok;

	script::run_report report;
	bool js_ran = script::run_source ( script::language::JAVASCRIPT, "console.log(0.1 + 0.2, 1e21, 5e-324, Math.pow(-2, 3), 2 ** 10, 9.999999999500001e-11);", "case.js", 0, report );

	ok = js_ran && base::equal ( report.output.size ( ) ? report.output.get ( ) : "", "0.30000000000000004 1e+21 5e-324 -8 1024 9.999999999500001e-11\n" ) && ok;

	return ok;
}

bool proof::python_raises_its_own_exceptions ( ) {
	comp::project_reset ( );

	const char* classes = "class AppError(Exception):\n    pass\nclass ClipMissing(AppError, ):\n    def __init__(self, name, frame=0):\n        super().__init__(f'clip {name} is missing')\n        self.name = name\n        self.frame = frame\nclass Tiny(ValueError):\n    def __str__(self):\n        return 'tiny!'\n";
	base::writer caught;
	base::writer kinds;
	base::writer reraised;
	base::writer uncaught;
	bool ok = true;

	caught.add ( classes ).add ( "try:\n    raise ClipMissing('intro.mp4', 12)\nexcept AppError as e:\n    print(type(e).__name__, e, e.name, e.frame, e.args, isinstance(e, Exception), isinstance(e, ClipMissing), isinstance(e, ValueError))" );
	kinds.add ( classes ).add ( "for kind in (AppError, Tiny):\n    try:\n        raise kind('x', 2)\n    except ValueError as e:\n        print('value', e, repr(e))\n    except Exception as e:\n        print('other', e, repr(e), e.args)\ntry:\n    raise AppError\nexcept AppError as e:\n    print('bare', repr(e), e.args, str(e) == '')\nprint([str(e) for e in [AppError('a'), Tiny(), ClipMissing('b')]])" );
	reraised.add ( classes ).add ( "try:\n    try:\n        raise Tiny('negative')\n    except Tiny:\n        print('caught tiny')\n        raise\nexcept LookupError:\n    print('wrong')\nexcept ValueError as e:\n    print('reraised', e)\ntry:\n    raise KeyError('k')\nexcept AppError:\n    print('wrong')\nexcept KeyError as e:\n    print('builtin still', e)" );
	uncaught.add ( classes ).add ( "raise ClipMissing('final.mov')" );
	ok = py_gives ( caught.get ( ), "ClipMissing clip intro.mp4 is missing intro.mp4 12 ('clip intro.mp4 is missing',) True True False\n" ) && ok;
	ok = py_gives ( kinds.get ( ), "other ('x', 2) AppError('x', 2) ('x', 2)\nvalue tiny! Tiny('x', 2)\nbare AppError() () True\n['a', 'tiny!', 'clip b is missing']\n" ) && ok;
	ok = py_gives ( reraised.get ( ), "caught tiny\nreraised tiny!\nbuiltin still 'k'\n" ) && ok;
	ok = py_fails_with ( uncaught.get ( ), "ClipMissing: clip final.mov is missing" ) && ok;

	return ok;
}

bool proof::python_reports_errors ( ) {
	comp::project_reset ( );

	bool ok = true;

	ok = py_fails_with ( "print(1 / 0)", "case.py:1:9: ZeroDivisionError: division by zero" ) && ok;
	ok = py_fails_with ( "x = undefined_name", "NameError: name 'undefined_name' is not defined" ) && ok;
	ok = py_fails_with ( "'a' + 1", "TypeError: can only concatenate str (not \"int\") to str" ) && ok;
	ok = py_fails_with ( "1 + 'a'", "TypeError: unsupported operand type(s) for +: 'int' and 'str'" ) && ok;
	ok = py_fails_with ( "[1][5]", "IndexError: list index out of range" ) && ok;
	ok = py_fails_with ( "{'a': 1}['b']", "KeyError: 'b'" ) && ok;
	ok = py_fails_with ( "int('abc')", "ValueError: invalid literal for int() with base 10: 'abc'" ) && ok;
	ok = py_fails_with ( "def f(a):\n    pass\nf()", "TypeError: f() missing 1 required positional argument: 'a'" ) && ok;
	ok = py_fails_with ( "def f(a):\n    pass\nf(1, 2)", "TypeError: f() takes 1 positional argument but 2 were given" ) && ok;
	ok = py_fails_with ( "def f(a):\n    pass\nf(b=1)", "TypeError: f() got an unexpected keyword argument 'b'" ) && ok;
	ok = py_fails_with ( "None.x", "AttributeError: 'NoneType' object has no attribute 'x'" ) && ok;
	ok = py_fails_with ( "[].push(1)", "AttributeError: 'list' object has no attribute 'push'" ) && ok;
	ok = py_fails_with ( "5()", "TypeError: 'int' object is not callable" ) && ok;
	ok = py_fails_with ( "a, b = [1, 2, 3]", "ValueError: too many values to unpack (expected 2)" ) && ok;
	ok = py_fails_with ( "def f():\n    return f()\nf()", "RecursionError: maximum recursion depth exceeded" ) && ok;
	ok = py_fails_with ( "while True:\n    pass", "steps and was stopped" ) && ok;
	ok = py_fails_with ( "def f(:\n    pass", "case.py:1:6: SyntaxError: '(' was never closed" ) && ok;
	ok = py_fails_with ( "x = (1 +\nprint(2", "case.py:1:5: SyntaxError: '(' was never closed" ) && ok;
	ok = py_fails_with ( "def f():\nreturn 1", "SyntaxError: expected an indented block" ) && ok;
	ok = py_fails_with ( "x = 1 +", "SyntaxError: invalid syntax" ) && ok;
	ok = py_fails_with ( "if True:\nprint(1)", "SyntaxError: expected an indented block" ) && ok;
	ok = py_fails_with ( "import no_such_module", "ModuleNotFoundError: No module named 'no_such_module'" ) && ok;
	ok = py_fails_with ( "1 < 'a'", "TypeError: '<' not supported between instances of 'int' and 'str'" ) && ok;
	ok = py_fails_with ( "def outer():\n    inner()\ndef inner():\n    raise ValueError('deep')\nouter()", "case.py:4:5: ValueError: deep\n  called from outer at case.py:2\n  called from (script) at case.py:5" ) && ok;
	ok = py_fails_with ( "class A:\n    pass\nA().missing", "AttributeError: 'A' object has no attribute 'missing'" ) && ok;
	ok = py_fails_with ( "class A:\n    pass\nA.missing", "AttributeError: type object 'A' has no attribute 'missing'" ) && ok;
	ok = py_fails_with ( "class A:\n    pass\nA(1)", "TypeError: A() takes no arguments" ) && ok;
	ok = py_fails_with ( "class A:\n    def __init__(self, x):\n        self.x = x\nA()", "TypeError: A.__init__() missing 1 required positional argument: 'x'" ) && ok;
	ok = py_fails_with ( "class A:\n    pass\nA() + A()", "TypeError: unsupported operand type(s) for +: 'A' and 'A'" ) && ok;
	ok = py_fails_with ( "class A:\n    pass\nA() < A()", "TypeError: '<' not supported between instances of 'A' and 'A'" ) && ok;
	ok = py_fails_with ( "class A:\n    @property\n    def x(self):\n        return 1\nA().x = 2", "AttributeError: property 'x' of 'A' object has no setter" ) && ok;
	ok = py_fails_with ( "class A:\n    def f(self):\n        return self.g()\nA().f()", "case.py:3:22: AttributeError: 'A' object has no attribute 'g'\n  called from (script) at case.py:4" ) && ok;
	ok = py_fails_with ( "class A:\n    def f(self):\n        raise ValueError('inside')\n    def g(self):\n        self.f()\nA().g()", "case.py:3:9: ValueError: inside\n  called from A.g at case.py:5\n  called from (script) at case.py:6" ) && ok;
	ok = py_fails_with ( "class A:\n    pass\nclass B(A):\n    pass\nclass C(A, B):\n    pass", "TypeError: Cannot create a consistent method resolution order (MRO) for bases A, B" ) && ok;
	ok = py_fails_with ( "class A:\n    pass\nclass B(A, A):\n    pass", "TypeError: duplicate base class A" ) && ok;
	ok = py_fails_with ( "class Once:\n    def __iter__(self):\n        return self\nfor x in Once():\n    pass", "TypeError: iter() returned non-iterator of type 'Once'" ) && ok;
	ok = py_fails_with ( "class E(Exception):\n    pass\nraise E('boom')", "case.py:3:1: E: boom" ) && ok;
	ok = py_fails_with ( "yield 5", "SyntaxError: 'yield' outside function" ) && ok;
	ok = py_fails_with ( "def g():\n    yield 1\nx = g()\nnext(x)\nnext(x)", "case.py:5:5: StopIteration" ) && ok;
	ok = py_fails_with ( "def g():\n    yield 1\n    raise ValueError('inside gen')\nfor v in g():\n    print(v)", "case.py:3:5: ValueError: inside gen\n  called from (script) at case.py:4" ) && ok;
	ok = py_fails_with ( "next([1, 2])", "TypeError: 'list' object is not an iterator" ) && ok;

	return ok;
}

bool proof::languages_build_the_same_project ( ) {
	const char* ssc = "comp_create(name: \"Same\", width: 320, height: 180, duration: 2, rate: 10)\nlayer_add_solid(name: \"Back\", color: \"#203040\")\nlet colors = [\"#e6c34a\", \"#c04848\", \"#38a070\"]\nfor (i in len(colors)) {\n\tlet made = layer_add_shape(name: \"Dot \" + i, shape: \"ellipse\", width: 40 + i * 10, color: colors[i])\n\tkey_add(layer: made.name, property: \"position\", time: 0, value: [40 + i * 100, 50])\n\tkey_add(layer: made.name, property: \"position\", time: 2, value: [40 + i * 100, 130])\n}\nlayer_add_text(name: \"Title\", text: \"Same in every language\", size: 18, color: \"#ffffff\")\nproperty_set(layer: \"Title\", property: \"position\", value: [160, 90])";
	const char* python = "import slate\nslate.comp_create(name='Same', width=320, height=180, duration=2, rate=10)\nslate.layer_add_solid(name='Back', color='#203040')\ncolors = ['#e6c34a', '#c04848', '#38a070']\nfor i, color in enumerate(colors):\n    made = slate.layer_add_shape(name=f'Dot {i}', shape='ellipse', width=40 + i * 10, color=color)\n    slate.key_add(layer=made['name'], property='position', time=0, value=[40 + i * 100, 50])\n    slate.key_add(layer=made['name'], property='position', time=2, value=[40 + i * 100, 130])\nslate.layer_add_text(name='Title', text='Same in every language', size=18, color='#ffffff')\nslate.property_set(layer='Title', property='position', value=[160, 90])";
	const char* javascript = "const comp = app.project.items.addComp('Same', 320, 180, 1, 2, 10);\ncomp.layers.addSolid([32 / 255, 48 / 255, 64 / 255], 'Back');\nconst colors = ['#e6c34a', '#c04848', '#38a070'];\ncolors.forEach((color, i) => {\n  const made = slate.layer_add_shape({ name: `Dot ${i}`, shape: 'ellipse', width: 40 + i * 10, color });\n  const dot = comp.layer(made.name);\n  dot.position.setValueAtTime(0, [40 + i * 100, 50]);\n  dot.position.setValueAtTime(2, [40 + i * 100, 130]);\n});\nslate.layer_add_text({ name: 'Title', text: 'Same in every language', size: 18, color: '#ffffff' });\ncomp.layer('Title').property('Position').setValue([160, 90]);";
	const char* sources [ 3 ] = { ssc, python, javascript };
	const script::language languages [ 3 ] = { script::language::SSC, script::language::PYTHON, script::language::JAVASCRIPT };
	const char* files [ 3 ] = { "same.ssc", "same.py", "same.js" };
	base::writer saved [ 3 ];
	draw::canvas frames [ 3 ];
	bool ran = true;

	for ( int32_t i = 0; i < 3; i++ ) {
		script::run_report report;
		base::json whole;

		comp::project_reset ( );

		if ( !script::run_source ( languages [ i ], sources [ i ], files [ i ], 0, report ) ) {
			host::print ( report.error.size ( ) ? report.error.get ( ) : "run failed" );
			host::print ( "\n" );
			ran = false;
			continue;
		}

		comp::project_write ( whole );

		base::json* history = nullptr;

		for ( int32_t k = 0; k < whole.keys.count ( ); k++ )
			if ( whole.keys [ k ].is ( "history" ) || whole.keys [ k ].is ( "redo" ) )
				history = &whole.items [ k ];

		if ( history )
			*history = base::json ( );

		base::json_write ( whole, saved [ i ] );

		comp::composition* made = comp::project_find ( "Same" );

		if ( made )
			comp::compose_frame ( *made, 1.0, frames [ i ] );
	}

	bool same_project = ran;
	bool same_frame = ran && frames [ 0 ].width == 320;

	for ( int32_t i = 1; i < 3 && ran; i++ ) {
		bool project_matches = base::equal ( saved [ 0 ].get ( ), saved [ i ].get ( ) );

		same_project = same_project && project_matches;
		same_frame = same_frame && frames [ i ].width == 320 && frames [ 0 ].rgba.count ( ) == frames [ i ].rgba.count ( ) && base::same ( frames [ 0 ].rgba.data ( ), frames [ i ].rgba.data ( ), frames [ 0 ].rgba.count ( ) * static_cast < int32_t > ( sizeof ( float ) ) );

		if ( !project_matches ) {
			host::print ( "projects differ:\n" );
			host::print ( saved [ 0 ].get ( ) );
			host::print ( "\n" );
			host::print ( saved [ i ].get ( ) );
			host::print ( "\n" );
		}
	}

	comp::project_reset ( );

	return same_project && same_frame;
}