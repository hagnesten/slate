#include "script/py_modules/py_itertools/py_itertools.h"

const char* const script::py_itertools_source = R"py(
def __load_itertools():
    missing = object()

    def count(start=0, step=1):
        value = start
        while True:
            yield value
            value += step

    def cycle(items):
        kept = []
        for item in items:
            yield item
            kept.append(item)
        while kept:
            for item in kept:
                yield item

    def repeat(item, times=None):
        if times is None:
            while True:
                yield item
        else:
            for _ in range(times):
                yield item

    def accumulate(items, func=None, *, initial=None):
        total = initial
        started = initial is not None
        if started:
            yield total
        for item in items:
            if not started:
                total = item
                started = True
            elif func is None:
                total = total + item
            else:
                total = func(total, item)
            yield total

    def chain(*groups):
        for group in groups:
            for item in group:
                yield item

    def from_iterable(groups):
        for group in groups:
            for item in group:
                yield item

    chain.from_iterable = from_iterable

    def compress(data, selectors):
        for item, keep in zip(data, selectors):
            if keep:
                yield item

    def dropwhile(test, items):
        dropping = True
        for item in items:
            if dropping and test(item):
                continue
            dropping = False
            yield item

    def takewhile(test, items):
        for item in items:
            if not test(item):
                return
            yield item

    def filterfalse(test, items):
        for item in items:
            if not (bool(item) if test is None else test(item)):
                yield item

    def islice(items, *spec):
        if len(spec) == 1:
            start, stop, step = 0, spec[0], 1
        else:
            start = spec[0] or 0
            stop = spec[1]
            step = spec[2] if len(spec) > 2 and spec[2] is not None else 1
        if step < 1:
            raise ValueError("Step for islice() must be a positive integer or None.")
        at = 0
        wanted = start
        for item in items:
            if stop is not None and at >= stop:
                return
            if at == wanted:
                yield item
                wanted += step
            at += 1

    def starmap(func, groups):
        for group in groups:
            yield func(*group)

    def tee(items, n=2):
        cache = list(items)
        return tuple(__tee_one(cache) for _ in range(n))

    def __tee_one(cache):
        for item in cache:
            yield item

    def zip_longest(*groups, fillvalue=None):
        walkers = [iter(group) for group in groups]
        while True:
            row = []
            alive = 0
            for walker in walkers:
                got = next(walker, missing)
                if got is missing:
                    row.append(fillvalue)
                else:
                    alive += 1
                    row.append(got)
            if alive == 0:
                return
            yield tuple(row)

    def pairwise(items):
        before = missing
        for item in items:
            if before is not missing:
                yield (before, item)
            before = item

    def batched(items, n):
        if n < 1:
            raise ValueError("n must be at least one")
        batch = []
        for item in items:
            batch.append(item)
            if len(batch) == n:
                yield tuple(batch)
                batch = []
        if batch:
            yield tuple(batch)

    def groupby(items, key=None):
        group = []
        current = missing
        for item in items:
            mark = item if key is None else key(item)
            if current is not missing and mark != current:
                yield (current, __group_items(group))
                group = []
            current = mark
            group.append(item)
        if current is not missing:
            yield (current, __group_items(group))

    def __group_items(group):
        for item in group:
            yield item

    def product(*groups, repeat=1):
        pools = [tuple(group) for group in groups] * repeat
        result = [()]
        for pool in pools:
            result = [row + (item,) for row in result for item in pool]
        for row in result:
            yield row

    def permutations(items, r=None):
        pool = tuple(items)
        n = len(pool)
        r = n if r is None else r
        if r > n:
            return
        indices = list(range(n))
        cycles = list(range(n, n - r, -1))
        yield tuple(pool[i] for i in indices[:r])
        while n:
            done = True
            for i in reversed(range(r)):
                cycles[i] -= 1
                if cycles[i] == 0:
                    indices[i:] = indices[i + 1:] + indices[i:i + 1]
                    cycles[i] = n - i
                else:
                    j = cycles[i]
                    indices[i], indices[-j] = indices[-j], indices[i]
                    yield tuple(pool[k] for k in indices[:r])
                    done = False
                    break
            if done:
                return

    def combinations(items, r):
        pool = tuple(items)
        n = len(pool)
        if r > n:
            return
        indices = list(range(r))
        yield tuple(pool[i] for i in indices)
        while True:
            found = -1
            for i in reversed(range(r)):
                if indices[i] != i + n - r:
                    found = i
                    break
            if found < 0:
                return
            indices[found] += 1
            for j in range(found + 1, r):
                indices[j] = indices[j - 1] + 1
            yield tuple(pool[i] for i in indices)

    def combinations_with_replacement(items, r):
        pool = tuple(items)
        n = len(pool)
        if not n and r:
            return
        indices = [0] * r
        yield tuple(pool[i] for i in indices)
        while True:
            found = -1
            for i in reversed(range(r)):
                if indices[i] != n - 1:
                    found = i
                    break
            if found < 0:
                return
            indices[found:] = [indices[found] + 1] * (r - found)
            yield tuple(pool[i] for i in indices)

    return __pymodule__("itertools", count=count, cycle=cycle, repeat=repeat, accumulate=accumulate, chain=chain, compress=compress, dropwhile=dropwhile, takewhile=takewhile, filterfalse=filterfalse, islice=islice, starmap=starmap, tee=tee, zip_longest=zip_longest, pairwise=pairwise, batched=batched, groupby=groupby, product=product, permutations=permutations, combinations=combinations, combinations_with_replacement=combinations_with_replacement)

__module_itertools = __load_itertools()
)py";