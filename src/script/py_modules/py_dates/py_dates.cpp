#include "script/py_modules/py_dates/py_dates.h"

const char* const script::py_datetime_source = R"py(
def __load_datetime():
    import time as _time
    MINYEAR = 1
    MAXYEAR = 9999
    _days_in = [0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]
    _day_names = ["Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"]
    _month_names = ["January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"]
    def _leap(y):
        return y % 4 == 0 and (y % 100 != 0 or y % 400 == 0)
    def _month_days(y, m):
        return 29 if m == 2 and _leap(y) else _days_in[m]
    def _ordinal(y, m, d):
        return _time._days_from_civil(y, m, d) + 719163
    def _from_ordinal(n):
        return _time._civil_from_days(n - 719163)
    def _check_date(y, m, d):
        for name, value in (("year", y), ("month", m), ("day", d)):
            if not isinstance(value, int):
                raise TypeError("'" + type(value).__name__ + "' object cannot be interpreted as an integer")
        if not MINYEAR <= y <= MAXYEAR:
            raise ValueError("year must be in " + str(MINYEAR) + ".." + str(MAXYEAR) + ", not " + str(y))
        if not 1 <= m <= 12:
            raise ValueError("month must be in 1..12, not " + str(m))
        if not 1 <= d <= _month_days(y, m):
            raise ValueError("day " + str(d) + " must be in range 1.." + str(_month_days(y, m)) + " for month " + str(m) + " in year " + str(y))
    def _check_time(h, mi, s, us, fold):
        if not 0 <= h <= 23:
            raise ValueError("hour must be in 0..23, not " + str(h))
        if not 0 <= mi <= 59:
            raise ValueError("minute must be in 0..59, not " + str(mi))
        if not 0 <= s <= 59:
            raise ValueError("second must be in 0..59, not " + str(s))
        if not 0 <= us <= 999999:
            raise ValueError("microsecond must be in 0..999999, not " + str(us))
        if fold not in (0, 1):
            raise ValueError("fold must be either 0 or 1")
    def _two(n):
        return ("0" + str(n))[-2:]
    def _pad(n, width):
        text = str(n)
        return "0" * (width - len(text)) + text
    def _offset_text(td, sep=":"):
        if td is None:
            return ""
        sign = "+"
        if td.days < 0:
            sign = "-"
            td = -td
        hh, rest = divmod(td.seconds, 3600)
        mm, ss = divmod(rest, 60)
        made = sign + _two(hh) + sep + _two(mm)
        if ss or td.microseconds:
            made += sep + _two(ss)
            if td.microseconds:
                made += "." + _pad(td.microseconds, 6)
        return made
    class timedelta:
        def __init__(self, days=0, seconds=0, microseconds=0, milliseconds=0, minutes=0, hours=0, weeks=0):
            total = days * 86400000000 + seconds * 1000000 + microseconds + milliseconds * 1000 + minutes * 60000000 + hours * 3600000000 + weeks * 604800000000
            if isinstance(total, float):
                total = round(total)
            d, rest = divmod(total, 86400000000)
            s, us = divmod(rest, 1000000)
            if abs(d) > 999999999:
                raise OverflowError("days=" + str(d) + "; must have magnitude <= 999999999")
            self._days = d
            self._seconds = s
            self._microseconds = us
        days = property(lambda self: self._days)
        seconds = property(lambda self: self._seconds)
        microseconds = property(lambda self: self._microseconds)
        def _total(self):
            return (self._days * 86400 + self._seconds) * 1000000 + self._microseconds
        def total_seconds(self):
            return self._total() / 10 ** 6
        def __repr__(self):
            parts = []
            if self._days:
                parts.append("days=" + str(self._days))
            if self._seconds:
                parts.append("seconds=" + str(self._seconds))
            if self._microseconds:
                parts.append("microseconds=" + str(self._microseconds))
            return "datetime.timedelta(" + (", ".join(parts) if parts else "0") + ")"
        def __str__(self):
            mm, ss = divmod(self._seconds, 60)
            hh, mm = divmod(mm, 60)
            made = str(hh) + ":" + _two(mm) + ":" + _two(ss)
            if self._days:
                made = str(self._days) + (" day, " if abs(self._days) == 1 else " days, ") + made
            if self._microseconds:
                made += "." + _pad(self._microseconds, 6)
            return made
        def __add__(self, other):
            if isinstance(other, timedelta):
                return timedelta(microseconds=self._total() + other._total())
            return NotImplemented
        def __radd__(self, other):
            return self.__add__(other)
        def __sub__(self, other):
            if isinstance(other, timedelta):
                return timedelta(microseconds=self._total() - other._total())
            return NotImplemented
        def __neg__(self):
            return timedelta(microseconds=-self._total())
        def __pos__(self):
            return self
        def __abs__(self):
            return -self if self._days < 0 else self
        def __mul__(self, other):
            if isinstance(other, int):
                return timedelta(microseconds=self._total() * other)
            if isinstance(other, float):
                return timedelta(microseconds=round(self._total() * other))
            return NotImplemented
        def __rmul__(self, other):
            return self.__mul__(other)
        def __truediv__(self, other):
            if isinstance(other, timedelta):
                return self._total() / other._total()
            if isinstance(other, (int, float)):
                return timedelta(microseconds=round(self._total() / other))
            return NotImplemented
        def __floordiv__(self, other):
            if isinstance(other, timedelta):
                return self._total() // other._total()
            if isinstance(other, int):
                return timedelta(microseconds=self._total() // other)
            return NotImplemented
        def __mod__(self, other):
            if isinstance(other, timedelta):
                return timedelta(microseconds=self._total() % other._total())
            return NotImplemented
        def __divmod__(self, other):
            q, r = divmod(self._total(), other._total())
            return q, timedelta(microseconds=r)
        def __eq__(self, other):
            return isinstance(other, timedelta) and self._total() == other._total()
        def __ne__(self, other):
            return not self.__eq__(other)
        def __lt__(self, other):
            return self._total() < other._total()
        def __le__(self, other):
            return self._total() <= other._total()
        def __gt__(self, other):
            return self._total() > other._total()
        def __ge__(self, other):
            return self._total() >= other._total()
        def __hash__(self):
            return hash(self._total())
        def __bool__(self):
            return self._total() != 0
    timedelta.min = timedelta(-999999999)
    timedelta.max = timedelta(days=999999999, hours=23, minutes=59, seconds=59, microseconds=999999)
    timedelta.resolution = timedelta(microseconds=1)
    class tzinfo:
        def utcoffset(self, dt):
            raise NotImplementedError("tzinfo subclass must override utcoffset()")
        def dst(self, dt):
            raise NotImplementedError("tzinfo subclass must override dst()")
        def tzname(self, dt):
            raise NotImplementedError("tzinfo subclass must override tzname()")
        def fromutc(self, dt):
            return dt + self.utcoffset(dt)
    class timezone(tzinfo):
        def __init__(self, offset, name=None):
            if not isinstance(offset, timedelta):
                raise TypeError("timezone() argument 1 must be datetime.timedelta, not " + type(offset).__name__)
            if not -timedelta(hours=24) < offset < timedelta(hours=24):
                raise ValueError("offset must be a timedelta strictly between -timedelta(hours=24) and timedelta(hours=24), not " + repr(offset))
            self._offset = offset
            self._name = name
        def utcoffset(self, dt):
            return self._offset
        def dst(self, dt):
            return None
        def tzname(self, dt):
            if self._name is not None:
                return self._name
            if not self._offset:
                return "UTC"
            return "UTC" + _offset_text(self._offset)
        def fromutc(self, dt):
            return dt + self._offset
        def __repr__(self):
            if self is timezone.utc:
                return "datetime.timezone.utc"
            if self._name is None:
                return "datetime.timezone(" + repr(self._offset) + ")"
            return "datetime.timezone(" + repr(self._offset) + ", " + repr(self._name) + ")"
        def __str__(self):
            return self.tzname(None)
        def __eq__(self, other):
            return isinstance(other, timezone) and self._offset == other._offset
        def __hash__(self):
            return hash(self._offset)
    timezone.utc = timezone(timedelta(0))
    timezone.min = timezone(-timedelta(hours=23, minutes=59))
    timezone.max = timezone(timedelta(hours=23, minutes=59))
    UTC = timezone.utc
    def _format(fmt, y, m, d, hh, mi, ss, us, tz, dt):
        out = ""
        i = 0
        while i < len(fmt):
            c = fmt[i]
            if c != "%" or i + 1 >= len(fmt):
                out += c
                i += 1
                continue
            code = fmt[i + 1]
            i += 2
            if code == "f":
                out += _pad(us, 6)
            elif code == "z":
                out += _offset_text(tz.utcoffset(dt), "") if tz is not None else ""
            elif code == ":" and i < len(fmt) and fmt[i] == "z":
                i += 1
                out += _offset_text(tz.utcoffset(dt)) if tz is not None else ""
            elif code == "Z":
                out += (tz.tzname(dt) or "") if tz is not None else ""
            else:
                days = _ordinal(y, m, d)
                yday = days - _ordinal(y, 1, 1) + 1
                out += _time.strftime("%" + code, _time.struct_time((y, m, d, hh, mi, ss, (days + 6) % 7, yday, -1)))
        return out
    class date:
        def __init__(self, year, month, day):
            _check_date(year, month, day)
            self._year = year
            self._month = month
            self._day = day
        year = property(lambda self: self._year)
        month = property(lambda self: self._month)
        day = property(lambda self: self._day)
        @classmethod
        def today(cls):
            t = _time.localtime()
            return cls(t.tm_year, t.tm_mon, t.tm_mday)
        @classmethod
        def fromtimestamp(cls, t):
            s = _time.localtime(t)
            return cls(s.tm_year, s.tm_mon, s.tm_mday)
        @classmethod
        def fromordinal(cls, n):
            if not 1 <= n <= 3652059:
                raise ValueError("ordinal must be >= 1")
            return cls(*_from_ordinal(n))
        @classmethod
        def fromisoformat(cls, text):
            if not isinstance(text, str):
                raise TypeError("fromisoformat: argument must be str")
            parts = text.split("-")
            if len(text) == 8 and text.isdigit():
                return cls(int(text[:4]), int(text[4:6]), int(text[6:]))
            if len(parts) != 3 or len(parts[0]) != 4 or len(parts[1]) != 2 or len(parts[2]) != 2 or not all(p.isdigit() for p in parts):
                raise ValueError("Invalid isoformat string: " + repr(text))
            return cls(int(parts[0]), int(parts[1]), int(parts[2]))
        @classmethod
        def fromisocalendar(cls, year, week, day):
            first = _ordinal(year, 1, 4)
            monday = first - (first + 6) % 7
            return cls.fromordinal(monday + (week - 1) * 7 + day - 1)
        def toordinal(self):
            return _ordinal(self._year, self._month, self._day)
        def weekday(self):
            return (self.toordinal() + 6) % 7
        def isoweekday(self):
            return self.weekday() + 1
        def isocalendar(self):
            year = self._year
            first = _ordinal(year, 1, 4)
            monday = first - (first + 6) % 7
            today = self.toordinal()
            if today < monday:
                year -= 1
                first = _ordinal(year, 1, 4)
                monday = first - (first + 6) % 7
            else:
                following = _ordinal(year + 1, 1, 4)
                if today >= following - (following + 6) % 7:
                    year += 1
                    monday = following - (following + 6) % 7
            return _IsoCalendarDate(year, (today - monday) // 7 + 1, self.isoweekday())
        def isoformat(self):
            return _pad(self._year, 4) + "-" + _two(self._month) + "-" + _two(self._day)
        def __str__(self):
            return self.isoformat()
        def __repr__(self):
            return "datetime.date(" + str(self._year) + ", " + str(self._month) + ", " + str(self._day) + ")"
        def strftime(self, fmt):
            return _format(fmt, self._year, self._month, self._day, 0, 0, 0, 0, None, None)
        def __format__(self, spec):
            return self.strftime(spec) if spec else str(self)
        def ctime(self):
            return self.strftime("%a %b %e 00:00:00 %Y")
        def timetuple(self):
            yday = self.toordinal() - _ordinal(self._year, 1, 1) + 1
            return _time.struct_time((self._year, self._month, self._day, 0, 0, 0, self.weekday(), yday, -1))
        def replace(self, year=None, month=None, day=None):
            return type(self)(self._year if year is None else year, self._month if month is None else month, self._day if day is None else day)
        def __add__(self, other):
            if isinstance(other, timedelta):
                return date.fromordinal(self.toordinal() + other.days)
            return NotImplemented
        def __radd__(self, other):
            return self.__add__(other)
        def __sub__(self, other):
            if isinstance(other, timedelta):
                return date.fromordinal(self.toordinal() - other.days)
            if isinstance(other, date) and not isinstance(other, datetime):
                return timedelta(days=self.toordinal() - other.toordinal())
            return NotImplemented
        def _key(self):
            return (self._year, self._month, self._day)
        def __eq__(self, other):
            return isinstance(other, date) and not isinstance(other, datetime) and self._key() == other._key()
        def __ne__(self, other):
            return not self.__eq__(other)
        def __lt__(self, other):
            return self._key() < other._key()
        def __le__(self, other):
            return self._key() <= other._key()
        def __gt__(self, other):
            return self._key() > other._key()
        def __ge__(self, other):
            return self._key() >= other._key()
        def __hash__(self):
            return hash(self._key())
    class _IsoCalendarDate:
        def __init__(self, year, week, weekday):
            self.year = year
            self.week = week
            self.weekday = weekday
        def __getitem__(self, index):
            return (self.year, self.week, self.weekday)[index]
        def __iter__(self):
            return iter((self.year, self.week, self.weekday))
        def __eq__(self, other):
            return tuple(self) == tuple(other)
        def __repr__(self):
            return "datetime.IsoCalendarDate(year=" + str(self.year) + ", week=" + str(self.week) + ", weekday=" + str(self.weekday) + ")"
    date.min = date(1, 1, 1)
    date.max = date(9999, 12, 31)
    date.resolution = timedelta(days=1)
    class time:
        def __init__(self, hour=0, minute=0, second=0, microsecond=0, tzinfo=None, *, fold=0):
            _check_time(hour, minute, second, microsecond, fold)
            self._hour, self._minute, self._second, self._microsecond, self._tzinfo, self._fold = hour, minute, second, microsecond, tzinfo, fold
        hour = property(lambda self: self._hour)
        minute = property(lambda self: self._minute)
        second = property(lambda self: self._second)
        microsecond = property(lambda self: self._microsecond)
        tzinfo = property(lambda self: self._tzinfo)
        fold = property(lambda self: self._fold)
        def utcoffset(self):
            return None if self._tzinfo is None else self._tzinfo.utcoffset(None)
        def tzname(self):
            return None if self._tzinfo is None else self._tzinfo.tzname(None)
        def dst(self):
            return None if self._tzinfo is None else self._tzinfo.dst(None)
        def isoformat(self, timespec="auto"):
            made = _two(self._hour)
            if timespec == "hours":
                pass
            elif timespec == "minutes":
                made += ":" + _two(self._minute)
            else:
                made += ":" + _two(self._minute) + ":" + _two(self._second)
                if timespec == "milliseconds":
                    made += "." + _pad(self._microsecond // 1000, 3)
                elif timespec == "microseconds" or (timespec == "auto" and self._microsecond):
                    made += "." + _pad(self._microsecond, 6)
                elif timespec not in ("auto", "seconds"):
                    raise ValueError("Unknown timespec value")
            if self._tzinfo is not None:
                made += _offset_text(self.utcoffset())
            return made
        def __str__(self):
            return self.isoformat()
        def __repr__(self):
            parts = [str(self._hour), str(self._minute)]
            if self._second or self._microsecond:
                parts.append(str(self._second))
            if self._microsecond:
                parts.append(str(self._microsecond))
            made = "datetime.time(" + ", ".join(parts)
            if self._tzinfo is not None:
                made += ", tzinfo=" + repr(self._tzinfo)
            return made + ")"
        def strftime(self, fmt):
            return _format(fmt, 1900, 1, 1, self._hour, self._minute, self._second, self._microsecond, self._tzinfo, None)
        def __format__(self, spec):
            return self.strftime(spec) if spec else str(self)
        def replace(self, hour=None, minute=None, second=None, microsecond=None, tzinfo=True, *, fold=None):
            return time(self._hour if hour is None else hour, self._minute if minute is None else minute, self._second if second is None else second, self._microsecond if microsecond is None else microsecond, self._tzinfo if tzinfo is True else tzinfo, fold=self._fold if fold is None else fold)
        @classmethod
        def fromisoformat(cls, text):
            core = text
            zone = None
            for mark in ("+", "-", "Z"):
                cut = core.find(mark)
                if cut > 0:
                    zone = core[cut:]
                    core = core[:cut]
                    break
            pieces = core.split(":")
            seconds = pieces[2] if len(pieces) > 2 else "0"
            whole, _, fraction = seconds.partition(".")
            us = int((fraction + "000000")[:6]) if fraction else 0
            tz = None
            if zone:
                tz = timezone.utc if zone == "Z" else timezone((-1 if zone[0] == "-" else 1) * timedelta(hours=int(zone[1:3]), minutes=int(zone[4:6] or 0) if len(zone) > 4 else 0))
            return cls(int(pieces[0]), int(pieces[1]) if len(pieces) > 1 else 0, int(whole), us, tz)
        def _key(self):
            return (self._hour, self._minute, self._second, self._microsecond)
        def __eq__(self, other):
            return isinstance(other, time) and self._key() == other._key() and self.utcoffset() == other.utcoffset()
        def __lt__(self, other):
            return self._key() < other._key()
        def __le__(self, other):
            return self._key() <= other._key()
        def __gt__(self, other):
            return self._key() > other._key()
        def __ge__(self, other):
            return self._key() >= other._key()
        def __hash__(self):
            return hash(self._key())
        def __bool__(self):
            return True
    time.min = time(0, 0, 0)
    time.max = time(23, 59, 59, 999999)
    time.resolution = timedelta(microseconds=1)
    class datetime(date):
        def __init__(self, year, month, day, hour=0, minute=0, second=0, microsecond=0, tzinfo=None, *, fold=0):
            _check_date(year, month, day)
            _check_time(hour, minute, second, microsecond, fold)
            self._year, self._month, self._day = year, month, day
            self._hour, self._minute, self._second, self._microsecond, self._tzinfo, self._fold = hour, minute, second, microsecond, tzinfo, fold
        hour = property(lambda self: self._hour)
        minute = property(lambda self: self._minute)
        second = property(lambda self: self._second)
        microsecond = property(lambda self: self._microsecond)
        tzinfo = property(lambda self: self._tzinfo)
        fold = property(lambda self: self._fold)
        @classmethod
        def _from_seconds(cls, t, utc, tz=None):
            whole = int(t // 1)
            us = round((t - whole) * 1000000)
            if us >= 1000000:
                whole += 1
                us -= 1000000
            s = _time.gmtime(whole) if utc else _time.localtime(whole)
            return cls(s.tm_year, s.tm_mon, s.tm_mday, s.tm_hour, s.tm_min, s.tm_sec, us, tz)
        @classmethod
        def fromtimestamp(cls, t, tz=None):
            if tz is None:
                return cls._from_seconds(t, False)
            made = cls._from_seconds(t, True, tz)
            return tz.fromutc(made)
        @classmethod
        def utcfromtimestamp(cls, t):
            return cls._from_seconds(t, True)
        @classmethod
        def now(cls, tz=None):
            return cls.fromtimestamp(_time.time(), tz)
        @classmethod
        def utcnow(cls):
            return cls.utcfromtimestamp(_time.time())
        @classmethod
        def today(cls):
            return cls.now()
        @classmethod
        def combine(cls, d, t, tzinfo=True):
            return cls(d.year, d.month, d.day, t.hour, t.minute, t.second, t.microsecond, t.tzinfo if tzinfo is True else tzinfo, fold=t.fold)
        @classmethod
        def fromordinal(cls, n):
            y, m, d = _from_ordinal(n)
            return cls(y, m, d)
        @classmethod
        def fromisoformat(cls, text):
            if not isinstance(text, str):
                raise TypeError("fromisoformat: argument must be str")
            if len(text) < 10:
                raise ValueError("Invalid isoformat string: " + repr(text))
            d = date.fromisoformat(text[:10])
            if len(text) == 10:
                return cls(d.year, d.month, d.day)
            try:
                t = time.fromisoformat(text[11:])
            except (ValueError, IndexError):
                raise ValueError("Invalid isoformat string: " + repr(text))
            return cls.combine(d, t)
        @classmethod
        def strptime(cls, text, fmt):
            if "%f" in fmt or "%z" in fmt:
                s, us, tz = cls._parse_extended(text, fmt)
            else:
                s, us, tz = _time.strptime(text, fmt), 0, None
            return cls(s.tm_year, s.tm_mon, s.tm_mday, s.tm_hour, s.tm_min, s.tm_sec, us, tz)
        @classmethod
        def _parse_extended(cls, text, fmt):
            us = 0
            tz = None
            simple = ""
            out_text = ""
            i = 0
            at = 0
            while i < len(fmt):
                if fmt[i] == "%" and i + 1 < len(fmt) and fmt[i + 1] in "fz":
                    code = fmt[i + 1]
                    start = at
                    if code == "f":
                        while at < len(text) and at - start < 6 and text[at].isdigit():
                            at += 1
                        us = int((text[start:at] + "000000")[:6])
                    else:
                        if text[at:at + 1] == "Z":
                            tz = timezone.utc
                            at += 1
                        else:
                            sign = -1 if text[at:at + 1] == "-" else 1
                            digits = text[at + 1:at + 7].replace(":", "")
                            at += 1
                            while at < len(text) and (text[at].isdigit() or text[at] == ":"):
                                at += 1
                            tz = timezone(sign * timedelta(hours=int(digits[0:2]), minutes=int(digits[2:4] or 0)))
                    i += 2
                    continue
                if fmt[i] == "%" and i + 1 < len(fmt):
                    simple += fmt[i:i + 2]
                    code = fmt[i + 1]
                    start = at
                    width = 4 if code == "Y" else 3 if code == "j" else 2
                    if code in "bBaAp":
                        while at < len(text) and text[at].isalpha():
                            at += 1
                    else:
                        while at < len(text) and at - start < width and text[at].isdigit():
                            at += 1
                    out_text += text[start:at]
                    i += 2
                    continue
                simple += fmt[i]
                out_text += text[at:at + 1]
                at += 1
                i += 1
            if at < len(text):
                raise ValueError("unconverted data remains: " + text[at:])
            return _time.strptime(out_text, simple), us, tz
        def date(self):
            return date(self._year, self._month, self._day)
        def time(self):
            return time(self._hour, self._minute, self._second, self._microsecond, fold=self._fold)
        def timetz(self):
            return time(self._hour, self._minute, self._second, self._microsecond, self._tzinfo, fold=self._fold)
        def utcoffset(self):
            return None if self._tzinfo is None else self._tzinfo.utcoffset(self)
        def dst(self):
            return None if self._tzinfo is None else self._tzinfo.dst(self)
        def tzname(self):
            return None if self._tzinfo is None else self._tzinfo.tzname(self)
        def _seconds(self):
            return (self.toordinal() - 719163) * 86400 + self._hour * 3600 + self._minute * 60 + self._second
        def timestamp(self):
            if self._tzinfo is None:
                return _time.mktime((self._year, self._month, self._day, self._hour, self._minute, self._second, -1, -1, -1)) + self._microsecond / 1e6
            return (self - datetime(1970, 1, 1, tzinfo=timezone.utc)).total_seconds()
        def astimezone(self, tz=None):
            if tz is None:
                stamp = self.timestamp()
                offset, dst, name = __system__(12, int(stamp // 1))
                tz = timezone(timedelta(seconds=offset), name)
            base = self if self._tzinfo is not None else self.replace(tzinfo=timezone(timedelta(seconds=__system__(12, int(self.timestamp() // 1))[0])))
            utc = (base - base.utcoffset()).replace(tzinfo=tz)
            return tz.fromutc(utc)
        def replace(self, year=None, month=None, day=None, hour=None, minute=None, second=None, microsecond=None, tzinfo=True, *, fold=None):
            return datetime(self._year if year is None else year, self._month if month is None else month, self._day if day is None else day, self._hour if hour is None else hour, self._minute if minute is None else minute, self._second if second is None else second, self._microsecond if microsecond is None else microsecond, self._tzinfo if tzinfo is True else tzinfo, fold=self._fold if fold is None else fold)
        def isoformat(self, sep="T", timespec="auto"):
            return date.isoformat(self) + sep + time.isoformat(self.timetz(), timespec)
        def __str__(self):
            return self.isoformat(" ")
        def __repr__(self):
            parts = [str(self._year), str(self._month), str(self._day), str(self._hour), str(self._minute)]
            if self._second or self._microsecond:
                parts.append(str(self._second))
            if self._microsecond:
                parts.append(str(self._microsecond))
            made = "datetime.datetime(" + ", ".join(parts)
            if self._tzinfo is not None:
                made += ", tzinfo=" + repr(self._tzinfo)
            return made + ")"
        def strftime(self, fmt):
            return _format(fmt, self._year, self._month, self._day, self._hour, self._minute, self._second, self._microsecond, self._tzinfo, self)
        def ctime(self):
            return self.strftime("%a %b %e %H:%M:%S %Y")
        def timetuple(self):
            yday = self.toordinal() - _ordinal(self._year, 1, 1) + 1
            dst = self.dst()
            return _time.struct_time((self._year, self._month, self._day, self._hour, self._minute, self._second, self.weekday(), yday, -1 if dst is None else 1 if dst else 0))
        def _micro(self):
            return self._seconds() * 1000000 + self._microsecond
        def __add__(self, other):
            if not isinstance(other, timedelta):
                return NotImplemented
            total = self._micro() + other._total()
            days, rest = divmod(total, 86400000000)
            y, m, d = _from_ordinal(days + 719163)
            if not MINYEAR <= y <= MAXYEAR:
                raise OverflowError("date value out of range")
            s, us = divmod(rest, 1000000)
            return datetime(y, m, d, s // 3600, s // 60 % 60, s % 60, us, self._tzinfo)
        def __radd__(self, other):
            return self.__add__(other)
        def __sub__(self, other):
            if isinstance(other, timedelta):
                return self + (-other)
            if isinstance(other, datetime):
                left = self._micro()
                right = other._micro()
                if (self._tzinfo is None) != (other._tzinfo is None):
                    raise TypeError("can't subtract offset-naive and offset-aware datetimes")
                if self._tzinfo is not None and self._tzinfo is not other._tzinfo:
                    left -= self.utcoffset()._total()
                    right -= other.utcoffset()._total()
                return timedelta(microseconds=left - right)
            return NotImplemented
        def _cmp(self, other, name):
            if not isinstance(other, datetime):
                if isinstance(other, date):
                    raise TypeError("'" + name + "' not supported between instances of 'datetime.datetime' and 'datetime.date'")
                raise TypeError("'" + name + "' not supported between instances of 'datetime.datetime' and '" + type(other).__name__ + "'")
            if (self._tzinfo is None) != (other._tzinfo is None):
                raise TypeError("can't compare offset-naive and offset-aware datetimes")
            left = self._micro() - (self.utcoffset()._total() if self._tzinfo is not None else 0)
            right = other._micro() - (other.utcoffset()._total() if other._tzinfo is not None else 0)
            return (left > right) - (left < right)
        def __eq__(self, other):
            if not isinstance(other, datetime):
                return False
            if (self._tzinfo is None) != (other._tzinfo is None):
                return False
            return self._cmp(other, "==") == 0
        def __ne__(self, other):
            return not self.__eq__(other)
        def __lt__(self, other):
            return self._cmp(other, "<") < 0
        def __le__(self, other):
            return self._cmp(other, "<=") <= 0
        def __gt__(self, other):
            return self._cmp(other, ">") > 0
        def __ge__(self, other):
            return self._cmp(other, ">=") >= 0
        def __hash__(self):
            return hash(self._micro() - (self.utcoffset()._total() if self._tzinfo is not None else 0))
    datetime.min = datetime(1, 1, 1)
    datetime.max = datetime(9999, 12, 31, 23, 59, 59, 999999)
    datetime.resolution = timedelta(microseconds=1)
    return __pymodule__("datetime", MINYEAR=MINYEAR, MAXYEAR=MAXYEAR, timedelta=timedelta, date=date, time=time, datetime=datetime, tzinfo=tzinfo, timezone=timezone, UTC=UTC)

__module_datetime = __load_datetime()
)py";