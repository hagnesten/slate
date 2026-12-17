#include "script/py_modules/py_random/py_random.h"

const char* const script::py_random_source = R"py(
def __load_random():
    import math as _m
    _twopi = 2.0 * _m.pi
    _log4 = _m.log(4.0)
    _sg_magic = 1.0 + _m.log(4.5)
    _nv_magic = 4 * _m.exp(-0.5) / _m.sqrt(2.0)
    def _index(x):
        if isinstance(x, bool):
            return int(x)
        if isinstance(x, int):
            return x
        if hasattr(x, "__index__"):
            return x.__index__()
        raise TypeError(f"'{type(x).__name__}' object cannot be interpreted as an integer")
    def _bisect(items, x, lo, hi):
        while lo < hi:
            mid = (lo + hi) // 2
            if x < items[mid]:
                hi = mid
            else:
                lo = mid + 1
        return lo
    def _running(items):
        total = None
        out = []
        for item in items:
            total = item if total is None else total + item
            out.append(total)
        return out
    class Random:
        VERSION = 3
        def __init__(self, x=None):
            self.seed(x)
        def seed(self, a=None, version=2):
            if version == 1 and isinstance(a, str):
                x = ord(a[0]) << 7 if a else 0
                for c in a:
                    x = ((1000003 * x) ^ ord(c)) & 0xFFFFFFFFFFFFFFFF
                x ^= len(a)
                a = -2 if x == -1 else x
            elif a is not None and not isinstance(a, (int, float, str)):
                raise TypeError("The only supported seed types are:\nNone, int, float, str, bytes, and bytearray.")
            self._state = __mt_seed__(a)
            self.gauss_next = None
        def getstate(self):
            return self.VERSION, tuple(self._state), self.gauss_next
        def setstate(self, state):
            version = state[0]
            if version == 3 or version == 2:
                version, internal, self.gauss_next = state
                if not isinstance(internal, tuple):
                    raise TypeError("state vector must be a tuple")
                if len(internal) != 625:
                    raise ValueError("state vector is the wrong size")
                words = [x % (2 ** 32) for x in internal[:624]] if version == 2 else list(internal[:624])
                for word in words:
                    if not isinstance(word, int) or word < 0 or word >= 2 ** 32:
                        raise OverflowError("Python int too large to convert to C unsigned long")
                index = internal[624]
                if index < 0 or index > 624:
                    raise ValueError("invalid state")
                self._state = words + [index]
            else:
                raise ValueError("state with version %s passed to Random.setstate() of version %s" % (version, self.VERSION))
        def random(self):
            return __mt_random__(self._state)
        def getrandbits(self, k):
            return __mt_bits__(self._state, k)
        def _randbelow(self, n):
            k = n.bit_length()
            r = self.getrandbits(k)
            while r >= n:
                r = self.getrandbits(k)
            return r
        def randrange(self, start, stop=None, step=1):
            istart = _index(start)
            if stop is None:
                if not (type(step) is int and step == 1):
                    raise TypeError("Missing a non-None stop argument")
                if istart > 0:
                    return self._randbelow(istart)
                raise ValueError("empty range for randrange()")
            istop = _index(stop)
            width = istop - istart
            istep = _index(step)
            if istep == 1:
                if width > 0:
                    return istart + self._randbelow(width)
                raise ValueError(f"empty range in randrange({start}, {stop})")
            if istep > 0:
                n = (width + istep - 1) // istep
            elif istep < 0:
                n = (width + istep + 1) // istep
            else:
                raise ValueError("zero step for randrange()")
            if n <= 0:
                raise ValueError(f"empty range in randrange({start}, {stop}, {step})")
            return istart + istep * self._randbelow(n)
        def randint(self, a, b):
            a = _index(a)
            b = _index(b)
            if b < a:
                raise ValueError(f"empty range in randint({a}, {b})")
            return a + self._randbelow(b - a + 1)
        def choice(self, seq):
            if not len(seq):
                raise IndexError("Cannot choose from an empty sequence")
            return seq[self._randbelow(len(seq))]
        def shuffle(self, x):
            for i in reversed(range(1, len(x))):
                j = self._randbelow(i + 1)
                x[i], x[j] = x[j], x[i]
        def sample(self, population, k, *, counts=None):
            if isinstance(population, (set, frozenset, dict)):
                raise TypeError("Population must be a sequence.  For dicts or sets, use sorted(d).")
            n = len(population)
            if counts is not None:
                cum_counts = _running(counts)
                if len(cum_counts) != n:
                    raise ValueError("The number of counts does not match the population")
                total = cum_counts.pop() if cum_counts else 0
                if not isinstance(total, int):
                    raise TypeError("Counts must be integers")
                if total < 0:
                    raise ValueError("Counts must be non-negative")
                selections = self.sample(range(total), k=k)
                return [population[_bisect(cum_counts, s, 0, len(cum_counts))] for s in selections]
            if not 0 <= k <= n:
                raise ValueError("Sample larger than population or is negative")
            result = [None] * k
            setsize = 21
            if k > 5:
                setsize += 4 ** _m.ceil(_m.log(k * 3, 4))
            if n <= setsize:
                pool = list(population)
                for i in range(k):
                    j = self._randbelow(n - i)
                    result[i] = pool[j]
                    pool[j] = pool[n - i - 1]
            else:
                selected = set()
                for i in range(k):
                    j = self._randbelow(n)
                    while j in selected:
                        j = self._randbelow(n)
                    selected.add(j)
                    result[i] = population[j]
            return result
        def choices(self, population, weights=None, *, cum_weights=None, k=1):
            n = len(population)
            if cum_weights is None:
                if weights is None:
                    size = n + 0.0
                    return [population[_m.floor(self.random() * size)] for i in range(k)]
                if isinstance(weights, int):
                    raise TypeError(f"The number of choices must be a keyword argument: k={weights}")
                cum_weights = _running(weights)
            elif weights is not None:
                raise TypeError("Cannot specify both weights and cumulative weights")
            if len(cum_weights) != n:
                raise ValueError("The number of weights does not match the population")
            total = cum_weights[-1] + 0.0
            if total <= 0.0:
                raise ValueError("Total of weights must be greater than zero")
            if not _m.isfinite(total):
                raise ValueError("Total of weights must be finite")
            hi = n - 1
            return [population[_bisect(cum_weights, self.random() * total, 0, hi)] for i in range(k)]
        def uniform(self, a, b):
            return a + (b - a) * self.random()
        def triangular(self, low=0.0, high=1.0, mode=None):
            u = self.random()
            try:
                c = 0.5 if mode is None else (mode - low) / (high - low)
            except ZeroDivisionError:
                return low
            if u > c:
                u = 1.0 - u
                c = 1.0 - c
                low, high = high, low
            return low + (high - low) * _m.sqrt(u * c)
        def normalvariate(self, mu=0.0, sigma=1.0):
            while True:
                u1 = self.random()
                u2 = 1.0 - self.random()
                z = _nv_magic * (u1 - 0.5) / u2
                zz = z * z / 4.0
                if zz <= -_m.log(u2):
                    break
            return mu + z * sigma
        def gauss(self, mu=0.0, sigma=1.0):
            z = self.gauss_next
            self.gauss_next = None
            if z is None:
                x2pi = self.random() * _twopi
                g2rad = _m.sqrt(-2.0 * _m.log(1.0 - self.random()))
                z = _m.cos(x2pi) * g2rad
                self.gauss_next = _m.sin(x2pi) * g2rad
            return mu + z * sigma
        def lognormvariate(self, mu, sigma):
            return _m.exp(self.normalvariate(mu, sigma))
        def expovariate(self, lambd=1.0):
            return -_m.log(1.0 - self.random()) / lambd
        def vonmisesvariate(self, mu, kappa):
            if kappa <= 1e-6:
                return _twopi * self.random()
            s = 0.5 / kappa
            r = s + _m.sqrt(1.0 + s * s)
            while True:
                u1 = self.random()
                z = _m.cos(_m.pi * u1)
                d = z / (r + z)
                u2 = self.random()
                if u2 < 1.0 - d * d or u2 <= (1.0 - d) * _m.exp(d):
                    break
            q = 1.0 / r
            f = (q + z) / (1.0 + q * z)
            u3 = self.random()
            if u3 > 0.5:
                return (mu + _m.acos(f)) % _twopi
            return (mu - _m.acos(f)) % _twopi
        def gammavariate(self, alpha, beta):
            if alpha <= 0.0 or beta <= 0.0:
                raise ValueError("gammavariate: alpha and beta must be > 0.0")
            if alpha > 1.0:
                ainv = _m.sqrt(2.0 * alpha - 1.0)
                bbb = alpha - _log4
                ccc = alpha + ainv
                while True:
                    u1 = self.random()
                    if not 1e-7 < u1 < 0.9999999:
                        continue
                    u2 = 1.0 - self.random()
                    v = _m.log(u1 / (1.0 - u1)) / ainv
                    x = alpha * _m.exp(v)
                    z = u1 * u1 * u2
                    r = bbb + ccc * v - x
                    if r + _sg_magic - 4.5 * z >= 0.0 or r >= _m.log(z):
                        return x * beta
            if alpha == 1.0:
                return -_m.log(1.0 - self.random()) * beta
            while True:
                u = self.random()
                b = (_m.e + alpha) / _m.e
                p = b * u
                if p <= 1.0:
                    x = p ** (1.0 / alpha)
                else:
                    x = -_m.log((b - p) / alpha)
                u1 = self.random()
                if p > 1.0:
                    if u1 <= x ** (alpha - 1.0):
                        break
                elif u1 <= _m.exp(-x):
                    break
            return x * beta
        def betavariate(self, alpha, beta):
            y = self.gammavariate(alpha, 1.0)
            if y:
                return y / (y + self.gammavariate(beta, 1.0))
            return 0.0
        def paretovariate(self, alpha):
            u = 1.0 - self.random()
            return u ** (-1.0 / alpha)
        def weibullvariate(self, alpha, beta):
            u = 1.0 - self.random()
            return alpha * (-_m.log(u)) ** (1.0 / beta)
        def binomialvariate(self, n=1, p=0.5):
            if n < 0:
                raise ValueError("n must be non-negative")
            if p <= 0.0 or p >= 1.0:
                if p == 0.0:
                    return 0
                if p == 1.0:
                    return n
                raise ValueError("p must be in the range 0.0 <= p <= 1.0")
            if n == 1:
                return _index(self.random() < p)
            if p > 0.5:
                return n - self.binomialvariate(n, 1.0 - p)
            if n * p < 10.0:
                x = y = 0
                c = _m.log2(1.0 - p)
                if not c:
                    return x
                while True:
                    y += _m.floor(_m.log2(self.random()) / c) + 1
                    if y > n:
                        return x
                    x += 1
            ready = False
            spq = _m.sqrt(n * p * (1.0 - p))
            b = 1.15 + 2.53 * spq
            a = -0.0873 + 0.0248 * b + 0.01 * p
            c = n * p + 0.5
            vr = 0.92 - 4.2 / b
            while True:
                u = self.random()
                u -= 0.5
                us = 0.5 - _m.fabs(u)
                k = _m.floor((2.0 * a / us + b) * u + c)
                if k < 0 or k > n:
                    continue
                v = self.random()
                if us >= 0.07 and v <= vr:
                    return k
                if not ready:
                    alpha = (2.83 + 5.1 / b) * spq
                    lpq = _m.log(p / (1.0 - p))
                    mode = _m.floor((n + 1) * p)
                    h = _m.lgamma(mode + 1) + _m.lgamma(n - mode + 1)
                    ready = True
                v *= alpha / (a / (us * us) + b)
                if _m.log(v) <= h - _m.lgamma(k + 1) - _m.lgamma(n - k + 1) + (k - mode) * lpq:
                    return k
    class SystemRandom(Random):
        def random(self):
            return (__entropy_bits__(56) >> 3) * 2 ** -53
        def getrandbits(self, k):
            if k < 0:
                raise ValueError("number of bits must be non-negative")
            return __entropy_bits__(k)
        def seed(self, *args, **kwds):
            self.gauss_next = None
        def _notimplemented(self, *args, **kwds):
            raise NotImplementedError("System entropy source does not have state.")
        getstate = setstate = _notimplemented
    _inst = Random()
    return __pymodule__("random", Random=Random, SystemRandom=SystemRandom, seed=_inst.seed, random=_inst.random, uniform=_inst.uniform, triangular=_inst.triangular, randint=_inst.randint, choice=_inst.choice, randrange=_inst.randrange, sample=_inst.sample, shuffle=_inst.shuffle, choices=_inst.choices, normalvariate=_inst.normalvariate, lognormvariate=_inst.lognormvariate, expovariate=_inst.expovariate, vonmisesvariate=_inst.vonmisesvariate, gammavariate=_inst.gammavariate, gauss=_inst.gauss, betavariate=_inst.betavariate, binomialvariate=_inst.binomialvariate, paretovariate=_inst.paretovariate, weibullvariate=_inst.weibullvariate, getstate=_inst.getstate, setstate=_inst.setstate, getrandbits=_inst.getrandbits)

__module_random = __load_random()
)py";