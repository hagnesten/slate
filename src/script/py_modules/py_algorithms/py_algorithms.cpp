#include "script/py_modules/py_algorithms/py_algorithms.h"

const char* const script::py_bisect_source = R"py(
def __load_bisect():
    def bisect_left(items, x, lo=0, hi=None, *, key=None):
        if lo < 0:
            raise ValueError("lo must be non-negative")
        hi = len(items) if hi is None else hi
        while lo < hi:
            mid = (lo + hi) // 2
            value = items[mid] if key is None else key(items[mid])
            if value < x:
                lo = mid + 1
            else:
                hi = mid
        return lo
    def bisect_right(items, x, lo=0, hi=None, *, key=None):
        if lo < 0:
            raise ValueError("lo must be non-negative")
        hi = len(items) if hi is None else hi
        while lo < hi:
            mid = (lo + hi) // 2
            value = items[mid] if key is None else key(items[mid])
            if x < value:
                hi = mid
            else:
                lo = mid + 1
        return lo
    def insort_left(items, x, lo=0, hi=None, *, key=None):
        items.insert(bisect_left(items, x if key is None else key(x), lo, hi, key=key), x)
    def insort_right(items, x, lo=0, hi=None, *, key=None):
        items.insert(bisect_right(items, x if key is None else key(x), lo, hi, key=key), x)
    return __pymodule__("bisect", bisect_left=bisect_left, bisect_right=bisect_right, bisect=bisect_right, insort_left=insort_left, insort_right=insort_right, insort=insort_right)

__module_bisect = __load_bisect()
)py";

const char* const script::py_heapq_source = R"py(
def __load_heapq():
    def _down(heap, start, at):
        item = heap[at]
        while at > start:
            parent = (at - 1) >> 1
            if item < heap[parent]:
                heap[at] = heap[parent]
                at = parent
                continue
            break
        heap[at] = item
    def _up(heap, at):
        end = len(heap)
        start = at
        item = heap[at]
        child = 2 * at + 1
        while child < end:
            right = child + 1
            if right < end and not heap[child] < heap[right]:
                child = right
            heap[at] = heap[child]
            at = child
            child = 2 * at + 1
        heap[at] = item
        _down(heap, start, at)
    def heappush(heap, item):
        heap.append(item)
        _down(heap, 0, len(heap) - 1)
    def heappop(heap):
        last = heap.pop()
        if heap:
            top = heap[0]
            heap[0] = last
            _up(heap, 0)
            return top
        return last
    def heapify(heap):
        for at in reversed(range(len(heap) // 2)):
            _up(heap, at)
    def heapreplace(heap, item):
        top = heap[0]
        heap[0] = item
        _up(heap, 0)
        return top
    def heappushpop(heap, item):
        if heap and heap[0] < item:
            item, heap[0] = heap[0], item
            _up(heap, 0)
        return item
    def nlargest(n, items, key=None):
        return sorted(items, key=key, reverse=True)[:n]
    def nsmallest(n, items, key=None):
        return sorted(items, key=key)[:n]
    def merge(*groups, key=None, reverse=False):
        return iter(sorted([item for group in groups for item in group], key=key, reverse=reverse))
    return __pymodule__("heapq", heappush=heappush, heappop=heappop, heapify=heapify, heapreplace=heapreplace, heappushpop=heappushpop, nlargest=nlargest, nsmallest=nsmallest, merge=merge)

__module_heapq = __load_heapq()
)py";

const char* const script::py_copy_source = R"py(
def __load_copy():
    class Error(Exception):
        pass
    def copy(thing):
        if isinstance(thing, list):
            return list(thing)
        if isinstance(thing, dict):
            return dict(thing)
        if isinstance(thing, set):
            return set(thing)
        if hasattr(thing, "__copy__"):
            return thing.__copy__()
        if type(thing).__name__ in ("int", "float", "str", "bool", "NoneType", "tuple", "frozenset", "function", "type"):
            return thing
        made = __blank_instance__(type(thing))
        for key, value in vars(thing).items():
            setattr(made, key, value)
        return made
    def deepcopy(thing, memo=None):
        if memo is None:
            memo = {}
        marker = id(thing)
        if marker in memo:
            return memo[marker]
        if isinstance(thing, list):
            made = []
            memo[marker] = made
            for item in thing:
                made.append(deepcopy(item, memo))
            return made
        if isinstance(thing, tuple):
            return tuple(deepcopy(item, memo) for item in thing)
        if isinstance(thing, dict):
            made = {}
            memo[marker] = made
            for key, value in thing.items():
                made[deepcopy(key, memo)] = deepcopy(value, memo)
            return made
        if isinstance(thing, set):
            return set(deepcopy(item, memo) for item in thing)
        if hasattr(thing, "__deepcopy__"):
            return thing.__deepcopy__(memo)
        if type(thing).__name__ in ("int", "float", "str", "bool", "NoneType", "frozenset", "function", "type", "generator"):
            return thing
        made = __blank_instance__(type(thing))
        memo[marker] = made
        for key, value in vars(thing).items():
            setattr(made, key, deepcopy(value, memo))
        return made
    return __pymodule__("copy", copy=copy, deepcopy=deepcopy, Error=Error)

__module_copy = __load_copy()
)py";

const char* const script::py_textwrap_source = R"py(
def __load_textwrap():
    def _words(text):
        return text.split()
    def wrap(text, width=70, *, initial_indent="", subsequent_indent="", break_long_words=True, max_lines=None, placeholder=" [...]"):
        lines = []
        line = initial_indent
        empty = True
        for word in _words(text.expandtabs()):
            indent = initial_indent if not lines else subsequent_indent
            if empty:
                candidate = indent + word
            else:
                candidate = line + " " + word
            if len(candidate) <= width or empty and len(indent + word) > width and not break_long_words:
                line = candidate
                empty = False
                continue
            if empty and break_long_words:
                room = width - len(indent)
                while len(word) > room:
                    lines.append(indent + word[:room])
                    word = word[room:]
                    indent = subsequent_indent
                    room = width - len(indent)
                line = indent + word
                empty = False
                continue
            lines.append(line)
            indent = subsequent_indent
            line = indent + word
            while break_long_words and len(line) > width:
                lines.append(line[:width])
                line = indent + line[width:]
            empty = False
        if not empty:
            lines.append(line)
        if max_lines is not None and len(lines) > max_lines:
            kept = lines[:max_lines]
            last = kept[-1]
            while len(last) + len(placeholder) > width and " " in last.strip():
                last = last[:last.rstrip().rfind(" ")]
            kept[-1] = last.rstrip() + placeholder
            lines = kept
        return lines
    def fill(text, width=70, **options):
        return "\n".join(wrap(text, width, **options))
    def shorten(text, width, *, placeholder=" [...]"):
        joined = " ".join(text.split())
        if len(joined) <= width:
            return joined
        words = joined.split()
        out = ""
        for word in words:
            candidate = word if not out else out + " " + word
            if len(candidate) + len(placeholder) > width:
                break
            out = candidate
        return (out + placeholder).lstrip()
    def dedent(text):
        lines = text.split("\n")
        margin = None
        for line in lines:
            if not line.strip():
                continue
            lead = line[:len(line) - len(line.lstrip())]
            if margin is None:
                margin = lead
            else:
                common = 0
                while common < len(margin) and common < len(lead) and margin[common] == lead[common]:
                    common += 1
                margin = margin[:common]
        if not margin:
            return "\n".join(line if line.strip() else "" for line in lines)
        return "\n".join(line[len(margin):] if line.strip() else "" for line in lines)
    def indent(text, prefix, predicate=None):
        out = []
        for line in text.splitlines(True):
            if (predicate(line) if predicate is not None else line.strip()):
                out.append(prefix + line)
            else:
                out.append(line)
        return "".join(out)
    return __pymodule__("textwrap", wrap=wrap, fill=fill, shorten=shorten, dedent=dedent, indent=indent)

__module_textwrap = __load_textwrap()
)py";

const char* const script::py_statistics_source = R"py(
def __load_statistics():
    import math
    class StatisticsError(ValueError):
        pass
    def _values(data):
        items = list(data)
        if not items:
            raise StatisticsError("no data points")
        return items
    def mean(data):
        items = _values(data)
        total = sum(items)
        value = total / len(items)
        if all(isinstance(item, int) for item in items) and total % len(items) == 0:
            return total // len(items)
        return value
    def fmean(data):
        items = _values(data)
        return sum(float(item) for item in items) / len(items)
    def median(data):
        items = sorted(_values(data))
        n = len(items)
        if n % 2 == 1:
            return items[n // 2]
        return (items[n // 2 - 1] + items[n // 2]) / 2
    def median_low(data):
        items = sorted(_values(data))
        n = len(items)
        return items[(n - 1) // 2]
    def median_high(data):
        items = sorted(_values(data))
        return items[len(items) // 2]
    def mode(data):
        items = _values(data)
        counts = {}
        for item in items:
            counts[item] = counts.get(item, 0) + 1
        best = max(counts.values())
        for item in items:
            if counts[item] == best:
                return item
    def multimode(data):
        items = list(data)
        counts = {}
        for item in items:
            counts[item] = counts.get(item, 0) + 1
        if not counts:
            return []
        best = max(counts.values())
        return [item for item, count in counts.items() if count == best]
    def _spread(items, center):
        return sum((item - center) ** 2 for item in items)
    def pvariance(data, mu=None):
        items = _values(data)
        center = mean(items) if mu is None else mu
        return _spread(items, center) / len(items)
    def variance(data, xbar=None):
        items = list(data)
        if len(items) < 2:
            raise StatisticsError("variance requires at least two data points")
        center = mean(items) if xbar is None else xbar
        return _spread(items, center) / (len(items) - 1)
    def pstdev(data, mu=None):
        return math.sqrt(pvariance(data, mu))
    def stdev(data, xbar=None):
        return math.sqrt(variance(data, xbar))
    def geometric_mean(data):
        items = _values(data)
        return math.exp(sum(math.log(item) for item in items) / len(items))
    def harmonic_mean(data):
        items = _values(data)
        if any(item == 0 for item in items):
            return 0
        return len(items) / sum(1 / item for item in items)
    def quantiles(data, *, n=4, method="exclusive"):
        items = sorted(data)
        m = len(items)
        if n < 1:
            raise StatisticsError("n must be at least 1")
        out = []
        if method == "inclusive":
            for i in range(1, n):
                j = i * (m - 1) // n
                delta = i * (m - 1) - j * n
                out.append((items[j] * (n - delta) + items[j + 1] * delta) / n)
            return out
        for i in range(1, n):
            j = i * (m + 1) // n
            delta = i * (m + 1) - j * n
            j = max(1, min(j, m - 1))
            out.append((items[j - 1] * (n - delta) + items[j] * delta) / n)
        return out
    return __pymodule__("statistics", mean=mean, fmean=fmean, median=median, median_low=median_low, median_high=median_high, mode=mode, multimode=multimode, pvariance=pvariance, variance=variance, pstdev=pstdev, stdev=stdev, geometric_mean=geometric_mean, harmonic_mean=harmonic_mean, quantiles=quantiles, StatisticsError=StatisticsError)

__module_statistics = __load_statistics()
)py";