#include "script/py_modules/py_services/py_services.h"

const char* const script::py_queue_source = R"py(
def __load_queue():
    heapq = __module_heapq
    collections = __module_collections
    class Empty(Exception):
        pass
    class Full(Exception):
        pass
    class ShutDown(Exception):
        pass
    Empty.__module__ = "_queue"
    Full.__module__ = "queue"
    ShutDown.__module__ = "queue"
    def _check_timeout(block, timeout):
        if block and timeout is not None and timeout < 0:
            raise ValueError("'timeout' must be a non-negative number")
    class Queue:
        def __init__(self, maxsize=0):
            self.maxsize = maxsize
            self._init(maxsize)
            self.unfinished_tasks = 0
            self.is_shutdown = False
        def _init(self, maxsize):
            self.queue = collections.deque()
        def _qsize(self):
            return len(self.queue)
        def _put(self, item):
            self.queue.append(item)
        def _get(self):
            return self.queue.popleft()
        def task_done(self):
            if self.unfinished_tasks <= 0:
                raise ValueError("task_done() called too many times")
            self.unfinished_tasks -= 1
        def join(self):
            if self.unfinished_tasks:
                raise RuntimeError("join() would wait forever: Slate scripts run on one thread")
        def qsize(self):
            return self._qsize()
        def empty(self):
            return not self._qsize()
        def full(self):
            return 0 < self.maxsize <= self._qsize()
        def put(self, item, block=True, timeout=None):
            if self.is_shutdown:
                raise ShutDown
            if self.maxsize > 0 and self._qsize() >= self.maxsize:
                _check_timeout(block, timeout)
                raise Full
            self._put(item)
            self.unfinished_tasks += 1
        def get(self, block=True, timeout=None):
            if self.is_shutdown and not self._qsize():
                raise ShutDown
            if not self._qsize():
                _check_timeout(block, timeout)
                raise Empty
            return self._get()
        def put_nowait(self, item):
            return self.put(item, block=False)
        def get_nowait(self):
            return self.get(block=False)
        def shutdown(self, immediate=False):
            self.is_shutdown = True
            if immediate:
                while self._qsize():
                    self._get()
                    if self.unfinished_tasks > 0:
                        self.unfinished_tasks -= 1
    class PriorityQueue(Queue):
        def _init(self, maxsize):
            self.queue = []
        def _put(self, item):
            heapq.heappush(self.queue, item)
        def _get(self):
            return heapq.heappop(self.queue)
    class LifoQueue(Queue):
        def _init(self, maxsize):
            self.queue = []
        def _put(self, item):
            self.queue.append(item)
        def _get(self):
            return self.queue.pop()
    class SimpleQueue:
        def __init__(self):
            self._queue = collections.deque()
        def put(self, item, block=True, timeout=None):
            self._queue.append(item)
        def put_nowait(self, item):
            self.put(item)
        def get(self, block=True, timeout=None):
            if not self._queue:
                _check_timeout(block, timeout)
                raise Empty
            return self._queue.popleft()
        def get_nowait(self):
            return self.get(False)
        def empty(self):
            return not self._queue
        def qsize(self):
            return len(self._queue)
    for kind in (Queue, PriorityQueue, LifoQueue):
        kind.__module__ = "queue"
    SimpleQueue.__module__ = "_queue"
    return __pymodule__("queue", Queue=Queue, PriorityQueue=PriorityQueue, LifoQueue=LifoQueue, SimpleQueue=SimpleQueue, Empty=Empty, Full=Full, ShutDown=ShutDown)

__module_queue = __load_queue()
)py";

const char* const script::py_warnings_source = R"py(
def __load_warnings():
    sys = __module_sys
    re = __module_re
    _actions = ("error", "ignore", "always", "all", "default", "module", "once")
    filters = [("default", None, DeprecationWarning, "__main__", 0), ("ignore", None, DeprecationWarning, None, 0), ("ignore", None, PendingDeprecationWarning, None, 0), ("ignore", None, ImportWarning, None, 0), ("ignore", None, ResourceWarning, None, 0)]
    _state = {"default": "default", "registry": {}, "once": {}}
    def _caller(stacklevel):
        callers = list(__frames__())[:-2]
        index = len(callers) - max(stacklevel, 1)
        if index < 0:
            return "sys", 1, "sys"
        filename, lineno, name = callers[index]
        return filename, lineno, "__main__" if filename != "(lib)" else "lib"
    class WarningMessage:
        _WARNING_DETAILS = ("message", "category", "filename", "lineno", "file", "line", "source")
        def __init__(self, message, category, filename, lineno, file=None, line=None, source=None):
            self.message = message
            self.category = category
            self.filename = filename
            self.lineno = lineno
            self.file = file
            self.line = line
            self.source = source
            self._category_name = category.__name__ if category else None
        def __str__(self):
            return "{message : %r, category : %r, filename : %r, lineno : %s, line : %r}" % (self.message, self._category_name, self.filename, self.lineno, self.line)
    def formatwarning(message, category, filename, lineno, line=None):
        text = "%s:%s: %s: %s\n" % (filename, lineno, category.__name__, message)
        if line is None:
            line = __module_linecache.getline(filename, lineno) if filename != "(lib)" else ""
        if line:
            text += "  %s\n" % line.strip()
        return text
    def _showwarning_default(message, category, filename, lineno, file=None, line=None):
        if file is None:
            file = sys.stderr
            if file is None:
                return
        try:
            file.write(formatwarning(message, category, filename, lineno, line))
        except OSError:
            pass
    def _check_action(action):
        if action not in _actions:
            raise ValueError("invalid action: %r" % (action,))
    def _add_filter(item, append):
        if not append:
            if item in filters:
                filters.remove(item)
            filters.insert(0, item)
        elif item not in filters:
            filters.append(item)
        _state["registry"].clear()
    def filterwarnings(action, message="", category=Warning, module="", lineno=0, append=False):
        _check_action(action)
        if not isinstance(message, str):
            raise TypeError("message must be a string")
        if not (isinstance(category, type) and issubclass(category, Warning)):
            raise TypeError("category must be a Warning subclass")
        if not isinstance(module, str):
            raise TypeError("module must be a string")
        if not isinstance(lineno, int) or lineno < 0:
            raise ValueError("lineno must be an int >= 0")
        _add_filter((action, re.compile(message, re.I) if message else None, category, re.compile(module) if module else None, lineno), append)
    def simplefilter(action, category=Warning, lineno=0, append=False):
        _check_action(action)
        if not isinstance(lineno, int) or lineno < 0:
            raise ValueError("lineno must be an int >= 0")
        _add_filter((action, None, category, None, lineno), append)
    def resetwarnings():
        filters[:] = []
        _state["registry"].clear()
    def _matches(pattern, text):
        if pattern is None:
            return True
        if isinstance(pattern, str):
            return pattern == text
        return pattern.match(text) is not None
    def warn_explicit(message, category, filename, lineno, module=None, registry=None, module_globals=None, source=None):
        lineno = int(lineno)
        if module is None:
            module = filename or "<unknown>"
            if module[-3:].lower() == ".py":
                module = module[:-3]
        if registry is None:
            registry = _state["registry"]
        if isinstance(message, Warning):
            text = str(message)
            category = message.__class__
        else:
            text = message
            message = category(message)
        key = (text, category, lineno)
        if registry.get(key):
            return
        for item in filters:
            action, pattern, kind, place, line = item
            if _matches(pattern, text) and issubclass(category, kind) and _matches(place, module) and (line == 0 or lineno == line):
                break
        else:
            action = _state["default"]
        if action == "ignore":
            return
        if action == "error":
            raise message
        if action == "once":
            registry[key] = 1
            once = (text, category)
            if _state["once"].get(once):
                return
            _state["once"][once] = 1
        elif action in ("always", "all"):
            pass
        elif action == "module":
            registry[key] = 1
            alternative = (text, category, 0)
            if registry.get(alternative):
                return
            registry[alternative] = 1
        elif action == "default":
            registry[key] = 1
        else:
            raise RuntimeError("Unrecognized action (%r) in warnings.filters:\n %s" % (action, item))
        __module_warnings._showwarnmsg(WarningMessage(message, category, filename, lineno, None, None, source))
    def warn(message, category=None, stacklevel=1, source=None, *, skip_file_prefixes=()):
        if isinstance(message, Warning):
            category = message.__class__
        if category is None:
            category = UserWarning
        if not (isinstance(category, type) and issubclass(category, Warning)):
            raise TypeError("category must be a Warning subclass, not '%s'" % type(category).__name__)
        filename, lineno, module = _caller(stacklevel)
        warn_explicit(message, category, filename, lineno, module, None, None, source)
    def _showwarnmsg(msg):
        __module_warnings.showwarning(msg.message, msg.category, msg.filename, msg.lineno, msg.file, msg.line)
    class catch_warnings:
        def __init__(self, *, record=False, module=None, action=None, category=Warning, lineno=0, append=False):
            self._record = record
            self._module = __module_warnings if module is None else module
            self._entered = False
            self._filter = (action, category, lineno, append) if action is not None else None
        def __repr__(self):
            args = []
            if self._record:
                args.append("record=True")
            return "%s(%s)" % (type(self).__name__, ", ".join(args))
        def __enter__(self):
            if self._entered:
                raise RuntimeError("Cannot enter %r twice" % self)
            self._entered = True
            self._filters = list(filters)
            self._showwarning = self._module.showwarning
            self._showwarnmsg = self._module._showwarnmsg
            self._registry = dict(_state["registry"])
            _state["registry"].clear()
            if self._filter is not None:
                simplefilter(*self._filter)
            if self._record:
                log = []
                def keep(msg):
                    log.append(msg)
                self._module._showwarnmsg = keep
                self._module.showwarning = _showwarning_default
                return log
            return None
        def __exit__(self, *exc_info):
            if not self._entered:
                raise RuntimeError("Cannot exit %r without entering first" % self)
            filters[:] = self._filters
            _state["registry"].clear()
            _state["registry"].update(self._registry)
            self._module.showwarning = self._showwarning
            self._module._showwarnmsg = self._showwarnmsg
    class deprecated:
        def __init__(self, message, /, *, category=DeprecationWarning, stacklevel=1):
            if not isinstance(message, str):
                raise TypeError("Expected an object of type str for 'message', not %r" % (type(message).__name__,))
            self.message = message
            self.category = category
            self.stacklevel = stacklevel
        def __call__(self, arg):
            message = self.message
            category = self.category
            stacklevel = self.stacklevel
            if category is None:
                arg.__deprecated__ = message
                return arg
            if isinstance(arg, type):
                original = arg.__init__
                def __init__(self, *args, **kwargs):
                    warn(message, category=category, stacklevel=stacklevel + 1)
                    original(self, *args, **kwargs)
                arg.__init__ = __init__
                arg.__deprecated__ = message
                return arg
            if callable(arg):
                def wrapper(*args, **kwargs):
                    warn(message, category=category, stacklevel=stacklevel + 1)
                    return arg(*args, **kwargs)
                wrapper.__name__ = getattr(arg, "__name__", "wrapper")
                wrapper.__wrapped__ = arg
                wrapper.__deprecated__ = message
                arg.__deprecated__ = message
                return wrapper
            raise TypeError("@deprecated decorator with non-None category must be applied to a class or callable, not %r" % (arg,))
    WarningMessage.__module__ = "warnings"
    catch_warnings.__module__ = "warnings"
    return __pymodule__("warnings", warn=warn, warn_explicit=warn_explicit, showwarning=_showwarning_default, _showwarnmsg=_showwarnmsg, formatwarning=formatwarning, filterwarnings=filterwarnings, simplefilter=simplefilter, resetwarnings=resetwarnings, catch_warnings=catch_warnings, deprecated=deprecated, filters=filters, WarningMessage=WarningMessage, defaultaction="default", onceregistry=_state["once"])

__module_warnings = __load_warnings()
)py";

const char* const script::py_weakref_source = R"py(
def __load_weakref():
    class ref:
        def __init__(self, obj, callback=None):
            self._obj = obj
            self.__callback__ = callback
        def __call__(self):
            return self._obj
        def __eq__(self, other):
            if not isinstance(other, ref):
                return NotImplemented
            return self._obj is other._obj
        def __hash__(self):
            return hash(id(self._obj))
        def __repr__(self):
            return "<weakref at %#x; to '%s' at %#x>" % (id(self), type(self._obj).__name__, id(self._obj))
    class WeakMethod(ref):
        def __init__(self, method, callback=None):
            ref.__init__(self, method, callback)
    def proxy(obj, callback=None):
        return obj
    def getweakrefcount(obj):
        return 0
    def getweakrefs(obj):
        return []
    class WeakValueDictionary(dict):
        pass
    class WeakKeyDictionary(dict):
        pass
    class WeakSet(set):
        pass
    class finalize:
        _registry = []
        def __init__(self, obj, func, /, *args, **kwargs):
            self._obj = obj
            self._call = (func, args, kwargs)
            self.atexit = True
            finalize._registry.append(self)
        def __call__(self, _=None):
            if self._call is None:
                return None
            func, args, kwargs = self._call
            self._call = None
            return func(*args, **kwargs)
        def detach(self):
            if self._call is None:
                return None
            func, args, kwargs = self._call
            self._call = None
            return (self._obj, func, args, kwargs)
        def peek(self):
            if self._call is None:
                return None
            func, args, kwargs = self._call
            return (self._obj, func, args, kwargs)
        @property
        def alive(self):
            return self._call is not None
    for kind in (ref, WeakMethod, WeakValueDictionary, WeakKeyDictionary, WeakSet, finalize):
        kind.__module__ = "weakref"
    return __pymodule__("weakref", ref=ref, ReferenceType=ref, WeakMethod=WeakMethod, proxy=proxy, getweakrefcount=getweakrefcount, getweakrefs=getweakrefs, WeakValueDictionary=WeakValueDictionary, WeakKeyDictionary=WeakKeyDictionary, WeakSet=WeakSet, finalize=finalize, ProxyTypes=())

__module_weakref = __load_weakref()
)py";

const char* const script::py_linecache_source = R"py(
def __load_linecache():
    cache = {}
    def getlines(filename, module_globals=None):
        if filename in cache:
            return cache[filename]
        return updatecache(filename, module_globals)
    def updatecache(filename, module_globals=None):
        if not filename or (filename.startswith("<") and filename.endswith(">")) or filename == "(lib)" or not __file_exists__(filename):
            return []
        try:
            text = __file_read__(filename, True).decode("utf-8", "replace")
        except OSError:
            cache.pop(filename, None)
            return []
        lines = text.splitlines(True)
        if lines and not lines[-1].endswith("\n"):
            lines[-1] += "\n"
        cache[filename] = lines
        return lines
    def getline(filename, lineno, module_globals=None):
        lines = getlines(filename, module_globals)
        if 1 <= lineno <= len(lines):
            return lines[lineno - 1]
        return ""
    def clearcache():
        cache.clear()
    def checkcache(filename=None):
        if filename is None:
            cache.clear()
        else:
            cache.pop(filename, None)
    def lazycache(filename, module_globals):
        return False
    return __pymodule__("linecache", cache=cache, getline=getline, getlines=getlines, updatecache=updatecache, clearcache=clearcache, checkcache=checkcache, lazycache=lazycache)

__module_linecache = __load_linecache()
)py";

const char* const script::py_traceback_source = R"py(
def __load_traceback():
    sys = __module_sys
    linecache = __module_linecache
    _missing = object()
    def _function_name(name):
        return "<module>" if name == "(script)" else name
    class FrameSummary:
        def __init__(self, filename, lineno, name, *, lookup_line=True, locals=None, line=None, end_lineno=None, colno=None, end_colno=None):
            self.filename = filename
            self.lineno = lineno
            self.end_lineno = lineno if end_lineno is None else end_lineno
            self.colno = colno
            self.end_colno = end_colno
            self.name = name
            self._line = line
            self.locals = None
            if lookup_line:
                self.line
        @property
        def line(self):
            if self._line is None:
                if self.lineno is None:
                    return None
                self._line = linecache.getline(self.filename, self.lineno)
            return self._line.strip()
        def __eq__(self, other):
            if isinstance(other, FrameSummary):
                return self.filename == other.filename and self.lineno == other.lineno and self.name == other.name and self.locals == other.locals
            if isinstance(other, tuple):
                return (self.filename, self.lineno, self.name, self.line) == other
            return NotImplemented
        def __getitem__(self, pos):
            return (self.filename, self.lineno, self.name, self.line)[pos]
        def __iter__(self):
            return iter([self.filename, self.lineno, self.name, self.line])
        def __repr__(self):
            return "<FrameSummary file {filename}, line {lineno} in {name}>".format(filename=self.filename, lineno=self.lineno, name=self.name)
        def __len__(self):
            return 4
    class StackSummary(list):
        @classmethod
        def from_list(cls, a_list):
            result = StackSummary()
            for frame in a_list:
                if isinstance(frame, FrameSummary):
                    result.append(frame)
                else:
                    filename, lineno, name, line = frame
                    result.append(FrameSummary(filename, lineno, name, line=line))
            return result
        def format_frame_summary(self, frame_summary):
            row = '  File "{}", line {}, in {}\n'.format(frame_summary.filename, frame_summary.lineno, frame_summary.name)
            if frame_summary.line:
                row += "    {}\n".format(frame_summary.line)
            return row
        def format(self):
            result = []
            last = None
            count = 0
            for frame in self:
                key = (frame.filename, frame.lineno, frame.name)
                if last is None or last != key:
                    if count > 3:
                        count -= 3
                        result.append("  [Previous line repeated {} more time{}]\n".format(count, "s" if count > 1 else ""))
                    last = key
                    count = 0
                count += 1
                if count > 3:
                    continue
                result.append(self.format_frame_summary(frame))
            if count > 3:
                count -= 3
                result.append("  [Previous line repeated {} more time{}]\n".format(count, "s" if count > 1 else ""))
            return result
    def _limited(frames, limit):
        if limit is None:
            limit = getattr(sys, "tracebacklimit", None)
            if limit is not None and limit < 0:
                limit = 0
        if limit is not None:
            if limit >= 0:
                frames = frames[:limit]
            else:
                frames = frames[limit:]
        return frames
    def _summary(raw, limit):
        frames = [FrameSummary(filename, lineno, _function_name(name)) for filename, lineno, name in raw if filename != "(lib)"]
        return StackSummary(_limited(frames, limit))
    def extract_tb(tb, limit=None):
        return _summary(list(tb) if tb else [], limit)
    def extract_stack(f=None, limit=None):
        frames = list(__frames__())[:-1]
        if limit is not None and limit >= 0:
            frames = frames[-limit:] if limit else []
        return _summary(frames, None)
    def format_list(extracted_list):
        return StackSummary.from_list(extracted_list).format()
    def print_list(extracted_list, file=None):
        if file is None:
            file = sys.stderr
        for item in format_list(extracted_list):
            print(item, file=file, end="")
    def format_tb(tb, limit=None):
        return extract_tb(tb, limit=limit).format()
    def print_tb(tb, limit=None, file=None):
        print_list(extract_tb(tb, limit=limit), file=file)
    def format_stack(f=None, limit=None):
        return format_list(extract_stack(f, limit=limit))
    def print_stack(f=None, limit=None, file=None):
        print_list(extract_stack(f, limit=limit), file=file)
    def _exception_name(kind):
        name = getattr(kind, "__qualname__", None) or getattr(kind, "__name__", str(kind))
        module = getattr(kind, "__module__", "builtins")
        if module not in ("__main__", "builtins", None):
            name = module + "." + name
        return name
    def _value_text(value):
        try:
            return str(value)
        except Exception:
            return "<exception str() failed>"
    def format_exception_only(exc, /, value=_missing, *, show_group=False):
        if value is _missing:
            value = exc
        if value is None:
            return ["NoneType: None\n"]
        text = _value_text(value)
        name = _exception_name(type(value))
        made = [name + ": " + text + "\n" if text else name + "\n"]
        for note in getattr(value, "__notes__", None) or []:
            made.append(str(note) + "\n")
        return made
    def format_exception(exc, /, value=_missing, tb=_missing, limit=None, chain=True):
        if value is _missing:
            value = exc
            tb = getattr(exc, "__traceback__", None) if exc is not None else None
        elif tb is _missing:
            tb = getattr(value, "__traceback__", None)
        made = []
        if chain and value is not None:
            cause = getattr(value, "__cause__", None)
            context = getattr(value, "__context__", None)
            if cause is not None:
                made.extend(format_exception(cause, limit=limit, chain=chain))
                made.append("\nThe above exception was the direct cause of the following exception:\n\n")
            elif context is not None and not getattr(value, "__suppress_context__", False):
                made.extend(format_exception(context, limit=limit, chain=chain))
                made.append("\nDuring handling of the above exception, another exception occurred:\n\n")
        if tb:
            made.append("Traceback (most recent call last):\n")
            made.extend(format_tb(tb, limit))
        made.extend(format_exception_only(value))
        return made
    def print_exception(exc, /, value=_missing, tb=_missing, limit=None, file=None, chain=True):
        if file is None:
            file = sys.stderr
        for line in format_exception(exc, value, tb, limit=limit, chain=chain):
            print(line, file=file, end="")
    def format_exc(limit=None, chain=True):
        error = sys.exception()
        return "".join(format_exception(error, limit=limit, chain=chain))
    def print_exc(limit=None, file=None, chain=True):
        print_exception(sys.exception(), limit=limit, file=file, chain=chain)
    def print_last(limit=None, file=None, chain=True):
        error = getattr(sys, "last_exc", None)
        if error is None:
            raise ValueError("no last exception")
        print_exception(error, limit=limit, file=file, chain=chain)
    class TracebackException:
        def __init__(self, exc_type, exc_value, exc_traceback, *, limit=None, lookup_lines=True, capture_locals=False, compact=False, max_group_width=15, max_group_depth=10):
            self.exc_type = exc_type
            self._value = exc_value
            self.stack = extract_tb(exc_traceback, limit)
            self._str = _value_text(exc_value)
            self.__notes__ = getattr(exc_value, "__notes__", None)
            self.__cause__ = None
            self.__context__ = None
            self.__suppress_context__ = False
        @classmethod
        def from_exception(cls, exc, *args, **kwargs):
            return cls(type(exc), exc, getattr(exc, "__traceback__", None), *args, **kwargs)
        @property
        def exc_type_str(self):
            return _exception_name(self.exc_type)
        def __eq__(self, other):
            if isinstance(other, TracebackException):
                return self.exc_type is other.exc_type and self._str == other._str and list(self.stack) == list(other.stack)
            return NotImplemented
        def __str__(self):
            return self._str
        def format_exception_only(self, *, show_group=False):
            return format_exception_only(self._value)
        def format(self, *, chain=True):
            made = []
            if self.stack:
                made.append("Traceback (most recent call last):\n")
                made.extend(self.stack.format())
            made.extend(self.format_exception_only())
            return iter(made)
        def print(self, *, file=None, chain=True):
            if file is None:
                file = sys.stderr
            for line in self.format(chain=chain):
                print(line, file=file, end="")
    def walk_tb(tb):
        for filename, lineno, name in (tb or []):
            yield (None, lineno)
    def walk_stack(f):
        for filename, lineno, name in reversed(list(__frames__())[:-1]):
            yield (None, lineno)
    def clear_frames(tb):
        pass
    for kind in (FrameSummary, StackSummary, TracebackException):
        kind.__module__ = "traceback"
    return __pymodule__("traceback", extract_tb=extract_tb, extract_stack=extract_stack, format_list=format_list, print_list=print_list, format_tb=format_tb, print_tb=print_tb, format_stack=format_stack, print_stack=print_stack, format_exception_only=format_exception_only, format_exception=format_exception, print_exception=print_exception, format_exc=format_exc, print_exc=print_exc, print_last=print_last, FrameSummary=FrameSummary, StackSummary=StackSummary, TracebackException=TracebackException, walk_tb=walk_tb, walk_stack=walk_stack, clear_frames=clear_frames)

__module_traceback = __load_traceback()
)py";

const char* const script::py_difflib_source = R"py(
def __load_difflib():
    heapq = __module_heapq
    Match = __module_collections.namedtuple("Match", "a b size")
    def _calculate_ratio(matches, length):
        if length:
            return 2.0 * matches / length
        return 1.0
    class SequenceMatcher:
        def __init__(self, isjunk=None, a="", b="", autojunk=True):
            self.isjunk = isjunk
            self.a = self.b = None
            self.autojunk = autojunk
            self.set_seqs(a, b)
        def set_seqs(self, a, b):
            self.set_seq1(a)
            self.set_seq2(b)
        def set_seq1(self, a):
            if a is self.a:
                return
            self.a = a
            self.matching_blocks = self.opcodes = None
        def set_seq2(self, b):
            if b is self.b:
                return
            self.b = b
            self.matching_blocks = self.opcodes = None
            self.fullbcount = None
            self._chain_b()
        def _chain_b(self):
            b = self.b
            self.b2j = b2j = {}
            for i, elt in enumerate(b):
                indices = b2j.setdefault(elt, [])
                indices.append(i)
            junk = set()
            isjunk = self.isjunk
            if isjunk:
                for elt in list(b2j.keys()):
                    if isjunk(elt):
                        junk.add(elt)
                for elt in junk:
                    del b2j[elt]
            popular = set()
            n = len(b)
            if self.autojunk and n >= 200:
                ntest = n // 100 + 1
                for elt, idxs in b2j.items():
                    if len(idxs) > ntest:
                        popular.add(elt)
                for elt in popular:
                    del b2j[elt]
            self.bjunk = junk
            self.bpopular = popular
        def find_longest_match(self, alo=0, ahi=None, blo=0, bhi=None):
            a, b, b2j, bjunk = self.a, self.b, self.b2j, self.bjunk
            if ahi is None:
                ahi = len(a)
            if bhi is None:
                bhi = len(b)
            besti, bestj, bestsize = alo, blo, 0
            j2len = {}
            nothing = []
            for i in range(alo, ahi):
                newj2len = {}
                for j in b2j.get(a[i], nothing):
                    if j < blo:
                        continue
                    if j >= bhi:
                        break
                    k = newj2len[j] = j2len.get(j - 1, 0) + 1
                    if k > bestsize:
                        besti, bestj, bestsize = i - k + 1, j - k + 1, k
                j2len = newj2len
            while besti > alo and bestj > blo and b[bestj - 1] not in bjunk and a[besti - 1] == b[bestj - 1]:
                besti, bestj, bestsize = besti - 1, bestj - 1, bestsize + 1
            while besti + bestsize < ahi and bestj + bestsize < bhi and b[bestj + bestsize] not in bjunk and a[besti + bestsize] == b[bestj + bestsize]:
                bestsize += 1
            while besti > alo and bestj > blo and b[bestj - 1] in bjunk and a[besti - 1] == b[bestj - 1]:
                besti, bestj, bestsize = besti - 1, bestj - 1, bestsize + 1
            while besti + bestsize < ahi and bestj + bestsize < bhi and b[bestj + bestsize] in bjunk and a[besti + bestsize] == b[bestj + bestsize]:
                bestsize = bestsize + 1
            return Match(besti, bestj, bestsize)
        def get_matching_blocks(self):
            if self.matching_blocks is not None:
                return self.matching_blocks
            la, lb = len(self.a), len(self.b)
            queue = [(0, la, 0, lb)]
            matching_blocks = []
            while queue:
                alo, ahi, blo, bhi = queue.pop()
                found = self.find_longest_match(alo, ahi, blo, bhi)
                i, j, k = found
                if k:
                    matching_blocks.append(found)
                    if alo < i and blo < j:
                        queue.append((alo, i, blo, j))
                    if i + k < ahi and j + k < bhi:
                        queue.append((i + k, ahi, j + k, bhi))
            matching_blocks.sort()
            i1 = j1 = k1 = 0
            non_adjacent = []
            for i2, j2, k2 in matching_blocks:
                if i1 + k1 == i2 and j1 + k1 == j2:
                    k1 += k2
                else:
                    if k1:
                        non_adjacent.append((i1, j1, k1))
                    i1, j1, k1 = i2, j2, k2
            if k1:
                non_adjacent.append((i1, j1, k1))
            non_adjacent.append((la, lb, 0))
            self.matching_blocks = [Match._make(each) for each in non_adjacent]
            return self.matching_blocks
        def get_opcodes(self):
            if self.opcodes is not None:
                return self.opcodes
            i = j = 0
            self.opcodes = answer = []
            for ai, bj, size in self.get_matching_blocks():
                tag = ""
                if i < ai and j < bj:
                    tag = "replace"
                elif i < ai:
                    tag = "delete"
                elif j < bj:
                    tag = "insert"
                if tag:
                    answer.append((tag, i, ai, j, bj))
                i, j = ai + size, bj + size
                if size:
                    answer.append(("equal", ai, i, bj, j))
            return answer
        def get_grouped_opcodes(self, n=3):
            codes = list(self.get_opcodes())
            if not codes:
                codes = [("equal", 0, 1, 0, 1)]
            if codes[0][0] == "equal":
                tag, i1, i2, j1, j2 = codes[0]
                codes[0] = tag, max(i1, i2 - n), i2, max(j1, j2 - n), j2
            if codes[-1][0] == "equal":
                tag, i1, i2, j1, j2 = codes[-1]
                codes[-1] = tag, i1, min(i2, i1 + n), j1, min(j2, j1 + n)
            nn = n + n
            group = []
            for tag, i1, i2, j1, j2 in codes:
                if tag == "equal" and i2 - i1 > nn:
                    group.append((tag, i1, min(i2, i1 + n), j1, min(j2, j1 + n)))
                    yield group
                    group = []
                    i1, j1 = max(i1, i2 - n), max(j1, j2 - n)
                group.append((tag, i1, i2, j1, j2))
            if group and not (len(group) == 1 and group[0][0] == "equal"):
                yield group
        def ratio(self):
            matches = sum(triple[-1] for triple in self.get_matching_blocks())
            return _calculate_ratio(matches, len(self.a) + len(self.b))
        def quick_ratio(self):
            if self.fullbcount is None:
                self.fullbcount = fullbcount = {}
                for elt in self.b:
                    fullbcount[elt] = fullbcount.get(elt, 0) + 1
            fullbcount = self.fullbcount
            avail = {}
            matches = 0
            for elt in self.a:
                if elt in avail:
                    numb = avail[elt]
                else:
                    numb = fullbcount.get(elt, 0)
                avail[elt] = numb - 1
                if numb > 0:
                    matches = matches + 1
            return _calculate_ratio(matches, len(self.a) + len(self.b))
        def real_quick_ratio(self):
            la, lb = len(self.a), len(self.b)
            return _calculate_ratio(min(la, lb), la + lb)
    def get_close_matches(word, possibilities, n=3, cutoff=0.6):
        if not n > 0:
            raise ValueError("n must be > 0: %r" % (n,))
        if not 0.0 <= cutoff <= 1.0:
            raise ValueError("cutoff must be in [0.0, 1.0]: %r" % (cutoff,))
        result = []
        s = SequenceMatcher()
        s.set_seq2(word)
        for x in possibilities:
            s.set_seq1(x)
            if s.real_quick_ratio() >= cutoff and s.quick_ratio() >= cutoff and s.ratio() >= cutoff:
                result.append((s.ratio(), x))
        result = heapq.nlargest(n, result)
        return [x for score, x in result]
    def _keep_original_ws(s, tag_s):
        return "".join(c if tag_c == " " and c.isspace() else tag_c for c, tag_c in zip(s, tag_s))
    def IS_LINE_JUNK(line, pat=None):
        if pat is None:
            return line.strip() in "#"
        return pat(line) is not None
    def IS_CHARACTER_JUNK(ch, ws=" \t"):
        return ch in ws
)py" R"py(
    class Differ:
        def __init__(self, linejunk=None, charjunk=None):
            self.linejunk = linejunk
            self.charjunk = charjunk
        def compare(self, a, b):
            cruncher = SequenceMatcher(self.linejunk, a, b)
            for tag, alo, ahi, blo, bhi in cruncher.get_opcodes():
                if tag == "replace":
                    g = self._fancy_replace(a, alo, ahi, b, blo, bhi)
                elif tag == "delete":
                    g = self._dump("-", a, alo, ahi)
                elif tag == "insert":
                    g = self._dump("+", b, blo, bhi)
                elif tag == "equal":
                    g = self._dump(" ", a, alo, ahi)
                else:
                    raise ValueError("unknown tag %r" % (tag,))
                yield from g
        def _dump(self, tag, x, lo, hi):
            for i in range(lo, hi):
                yield "%s %s" % (tag, x[i])
        def _plain_replace(self, a, alo, ahi, b, blo, bhi):
            if bhi - blo < ahi - alo:
                first = self._dump("+", b, blo, bhi)
                second = self._dump("-", a, alo, ahi)
            else:
                first = self._dump("-", a, alo, ahi)
                second = self._dump("+", b, blo, bhi)
            yield from first
            yield from second
        def _fancy_replace(self, a, alo, ahi, b, blo, bhi):
            cutoff = 0.74999
            cruncher = SequenceMatcher(self.charjunk)
            window = 10
            best_i = best_j = None
            dump_i, dump_j = alo, blo
            for j in range(blo, bhi):
                cruncher.set_seq2(b[j])
                aequiv = alo + (j - blo)
                arange = range(max(aequiv - window, dump_i), min(aequiv + window + 1, ahi))
                if not arange:
                    break
                best_ratio = cutoff
                for i in arange:
                    cruncher.set_seq1(a[i])
                    if cruncher.real_quick_ratio() > best_ratio and cruncher.quick_ratio() > best_ratio and cruncher.ratio() > best_ratio:
                        best_i, best_j, best_ratio = i, j, cruncher.ratio()
                if best_i is None:
                    continue
                yield from self._fancy_helper(a, dump_i, best_i, b, dump_j, best_j)
                aelt, belt = a[best_i], b[best_j]
                if aelt != belt:
                    atags = btags = ""
                    cruncher.set_seqs(aelt, belt)
                    for tag, ai1, ai2, bj1, bj2 in cruncher.get_opcodes():
                        la, lb = ai2 - ai1, bj2 - bj1
                        if tag == "replace":
                            atags += "^" * la
                            btags += "^" * lb
                        elif tag == "delete":
                            atags += "-" * la
                        elif tag == "insert":
                            btags += "+" * lb
                        elif tag == "equal":
                            atags += " " * la
                            btags += " " * lb
                        else:
                            raise ValueError("unknown tag %r" % (tag,))
                    yield from self._qformat(aelt, belt, atags, btags)
                else:
                    yield "  " + aelt
                dump_i, dump_j = best_i + 1, best_j + 1
                best_i = best_j = None
            yield from self._fancy_helper(a, dump_i, ahi, b, dump_j, bhi)
        def _fancy_helper(self, a, alo, ahi, b, blo, bhi):
            g = []
            if alo < ahi:
                if blo < bhi:
                    g = self._plain_replace(a, alo, ahi, b, blo, bhi)
                else:
                    g = self._dump("-", a, alo, ahi)
            elif blo < bhi:
                g = self._dump("+", b, blo, bhi)
            yield from g
        def _qformat(self, aline, bline, atags, btags):
            atags = _keep_original_ws(aline, atags).rstrip()
            btags = _keep_original_ws(bline, btags).rstrip()
            yield "- " + aline
            if atags:
                yield "? %s\n" % atags
            yield "+ " + bline
            if btags:
                yield "? %s\n" % btags
    def _format_range_unified(start, stop):
        beginning = start + 1
        length = stop - start
        if length == 1:
            return "{}".format(beginning)
        if not length:
            beginning -= 1
        return "{},{}".format(beginning, length)
    def _check_types(a, b, *args):
        if a and not isinstance(a[0], str):
            raise TypeError("lines to compare must be str, not %s (%r)" % (type(a[0]).__name__, a[0]))
        if b and not isinstance(b[0], str):
            raise TypeError("lines to compare must be str, not %s (%r)" % (type(b[0]).__name__, b[0]))
        if isinstance(a, str):
            raise TypeError("input must be a sequence of strings, not %s" % type(a).__name__)
        if isinstance(b, str):
            raise TypeError("input must be a sequence of strings, not %s" % type(b).__name__)
        for arg in args:
            if not isinstance(arg, str):
                raise TypeError("all arguments must be str, not: %r" % (arg,))
    def unified_diff(a, b, fromfile="", tofile="", fromfiledate="", tofiledate="", n=3, lineterm="\n"):
        _check_types(a, b, fromfile, tofile, fromfiledate, tofiledate, lineterm)
        started = False
        for group in SequenceMatcher(None, a, b).get_grouped_opcodes(n):
            if not started:
                started = True
                fromdate = "\t{}".format(fromfiledate) if fromfiledate else ""
                todate = "\t{}".format(tofiledate) if tofiledate else ""
                yield "--- {}{}{}".format(fromfile, fromdate, lineterm)
                yield "+++ {}{}{}".format(tofile, todate, lineterm)
            first, last = group[0], group[-1]
            yield "@@ -{} +{} @@{}".format(_format_range_unified(first[1], last[2]), _format_range_unified(first[3], last[4]), lineterm)
            for tag, i1, i2, j1, j2 in group:
                if tag == "equal":
                    for line in a[i1:i2]:
                        yield " " + line
                    continue
                if tag in ("replace", "delete"):
                    for line in a[i1:i2]:
                        yield "-" + line
                if tag in ("replace", "insert"):
                    for line in b[j1:j2]:
                        yield "+" + line
    def _format_range_context(start, stop):
        beginning = start + 1
        length = stop - start
        if not length:
            beginning -= 1
        if length <= 1:
            return "{}".format(beginning)
        return "{},{}".format(beginning, beginning + length - 1)
    def context_diff(a, b, fromfile="", tofile="", fromfiledate="", tofiledate="", n=3, lineterm="\n"):
        _check_types(a, b, fromfile, tofile, fromfiledate, tofiledate, lineterm)
        prefix = {"insert": "+ ", "delete": "- ", "replace": "! ", "equal": "  "}
        started = False
        for group in SequenceMatcher(None, a, b).get_grouped_opcodes(n):
            if not started:
                started = True
                fromdate = "\t{}".format(fromfiledate) if fromfiledate else ""
                todate = "\t{}".format(tofiledate) if tofiledate else ""
                yield "*** {}{}{}".format(fromfile, fromdate, lineterm)
                yield "--- {}{}{}".format(tofile, todate, lineterm)
            first, last = group[0], group[-1]
            yield "***************" + lineterm
            yield "*** {} ****{}".format(_format_range_context(first[1], last[2]), lineterm)
            if any(each[0] in ("replace", "delete") for each in group):
                for tag, i1, i2, _, _ in group:
                    if tag != "insert":
                        for line in a[i1:i2]:
                            yield prefix[tag] + line
            yield "--- {} ----{}".format(_format_range_context(first[3], last[4]), lineterm)
            if any(each[0] in ("replace", "insert") for each in group):
                for tag, _, _, j1, j2 in group:
                    if tag != "delete":
                        for line in b[j1:j2]:
                            yield prefix[tag] + line
    def diff_bytes(dfunc, a, b, fromfile=b"", tofile=b"", fromfiledate=b"", tofiledate=b"", n=3, lineterm=b"\n"):
        def decode(s):
            if not isinstance(s, (bytes, bytearray)):
                raise TypeError("all arguments must be bytes, not %s (%r)" % (type(s).__name__, s))
            return bytes(s).decode("latin-1")
        lines = dfunc([decode(each) for each in a], [decode(each) for each in b], decode(fromfile), decode(tofile), decode(fromfiledate), decode(tofiledate), n, decode(lineterm))
        for line in lines:
            yield line.encode("latin-1")
    def ndiff(a, b, linejunk=None, charjunk=IS_CHARACTER_JUNK):
        return Differ(linejunk, charjunk).compare(a, b)
    def restore(delta, which):
        try:
            tag = {1: "- ", 2: "+ "}[int(which)]
        except KeyError:
            raise ValueError("unknown delta choice (must be 1 or 2): %r" % which) from None
        prefixes = ("  ", tag)
        for line in delta:
            if line[:2] in prefixes:
                yield line[2:]
    for kind in (SequenceMatcher, Differ):
        kind.__module__ = "difflib"
    return __pymodule__("difflib", SequenceMatcher=SequenceMatcher, Differ=Differ, Match=Match, get_close_matches=get_close_matches, ndiff=ndiff, restore=restore, unified_diff=unified_diff, context_diff=context_diff, diff_bytes=diff_bytes, IS_LINE_JUNK=IS_LINE_JUNK, IS_CHARACTER_JUNK=IS_CHARACTER_JUNK)

__module_difflib = __load_difflib()
)py";