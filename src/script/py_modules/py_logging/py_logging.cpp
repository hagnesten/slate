#include "script/py_modules/py_logging/py_logging.h"

const char* const script::py_logging_source = R"py(
def __load_logging():
    sys = __module_sys
    os = __module_os
    io = __module_io
    re = __module_re
    time = __module_time
    traceback = __module_traceback
    string = __module_string
    CRITICAL = 50
    FATAL = CRITICAL
    ERROR = 40
    WARNING = 30
    WARN = WARNING
    INFO = 20
    DEBUG = 10
    NOTSET = 0
    _levelToName = {CRITICAL: "CRITICAL", ERROR: "ERROR", WARNING: "WARNING", INFO: "INFO", DEBUG: "DEBUG", NOTSET: "NOTSET"}
    _nameToLevel = {"CRITICAL": CRITICAL, "FATAL": FATAL, "ERROR": ERROR, "WARN": WARNING, "WARNING": WARNING, "INFO": INFO, "DEBUG": DEBUG, "NOTSET": NOTSET}
    _startTime = time.time_ns()
    _settings = {"raiseExceptions": True, "logRecordFactory": None, "loggerClass": None}
    BASIC_FORMAT = "%(levelname)s:%(name)s:%(message)s"
    def getLevelNamesMapping():
        return _nameToLevel.copy()
    def getLevelName(level):
        result = _levelToName.get(level)
        if result is not None:
            return result
        result = _nameToLevel.get(level)
        if result is not None:
            return result
        return "Level %s" % level
    def addLevelName(level, levelName):
        _levelToName[level] = levelName
        _nameToLevel[levelName] = level
    def _checkLevel(level):
        if isinstance(level, int):
            return level
        if str(level) == level:
            if level not in _nameToLevel:
                raise ValueError("Unknown level: %r" % level)
            return _nameToLevel[level]
        raise TypeError("Level not an integer or a valid string: %r" % (level,))
    def _caller_name(name):
        return "<module>" if name == "(script)" else name
    class LogRecord:
        def __init__(self, name, level, pathname, lineno, msg, args, exc_info, func=None, sinfo=None, **kwargs):
            moment = time.time_ns()
            self.name = name
            self.msg = msg
            if args and len(args) == 1 and isinstance(args[0], dict) and args[0]:
                args = args[0]
            self.args = args
            self.levelname = getLevelName(level)
            self.levelno = level
            self.pathname = pathname
            try:
                self.filename = os.path.basename(pathname)
                self.module = os.path.splitext(self.filename)[0]
            except (TypeError, ValueError, AttributeError):
                self.filename = pathname
                self.module = "Unknown module"
            self.exc_info = exc_info
            self.exc_text = None
            self.stack_info = sinfo
            self.lineno = lineno
            self.funcName = func
            self.created = moment / 1e9
            self.msecs = float(moment % 1000000000 // 1000000)
            self.relativeCreated = (moment - _startTime) / 1e6
            self.thread = 1
            self.threadName = "MainThread"
            self.processName = "MainProcess"
            self.process = os.getpid()
            self.taskName = None
        def __repr__(self):
            return '<LogRecord: %s, %s, %s, %s, "%s">' % (self.name, self.levelno, self.pathname, self.lineno, self.msg)
        def getMessage(self):
            msg = str(self.msg)
            if self.args:
                msg = msg % self.args
            return msg
    def makeLogRecord(dict):
        made = LogRecord(None, None, "", 0, "", (), None, None)
        for key, value in dict.items():
            setattr(made, key, value)
        return made
    def setLogRecordFactory(factory):
        _settings["logRecordFactory"] = factory
    def getLogRecordFactory():
        return _settings["logRecordFactory"] or LogRecord
    class PercentStyle:
        default_format = "%(message)s"
        asctime_format = "%(asctime)s"
        asctime_search = "%(asctime)"
        validation_pattern = re.compile(r"%\(\w+\)[#0+ -]*(\*|\d+)?(\.(\*|\d+))?[diouxefgcrsa%]", re.I)
        def __init__(self, fmt, *, defaults=None):
            self._fmt = fmt or self.default_format
            self._defaults = defaults
        def usesTime(self):
            return self._fmt.find(self.asctime_search) >= 0
        def validate(self):
            if not self.validation_pattern.search(self._fmt):
                raise ValueError("Invalid format '%s' for '%s' style" % (self._fmt, self.default_format[0]))
        def _values(self, record):
            values = dict(vars(record))
            if self._defaults:
                merged = dict(self._defaults)
                merged.update(values)
                values = merged
            return values
        def _format(self, record):
            return self._fmt % self._values(record)
        def format(self, record):
            try:
                return self._format(record)
            except KeyError as error:
                raise ValueError("Formatting field not found in record: %s" % error)
    class StrFormatStyle(PercentStyle):
        default_format = "{message}"
        asctime_format = "{asctime}"
        asctime_search = "{asctime"
        def _format(self, record):
            return self._fmt.format(**self._values(record))
        def validate(self):
            if "{" not in self._fmt:
                raise ValueError("invalid format: no fields")
    class StringTemplateStyle(PercentStyle):
        default_format = "${message}"
        asctime_format = "${asctime}"
        asctime_search = "${asctime}"
        def __init__(self, *args, **kwargs):
            PercentStyle.__init__(self, *args, **kwargs)
            self._tpl = string.Template(self._fmt)
        def usesTime(self):
            fmt = self._fmt
            return fmt.find("$asctime") >= 0 or fmt.find(self.asctime_search) >= 0
        def validate(self):
            if "$" not in self._fmt:
                raise ValueError("invalid format: no fields")
        def _format(self, record):
            return self._tpl.substitute(**self._values(record))
    _STYLES = {"%": (PercentStyle, BASIC_FORMAT), "{": (StrFormatStyle, "{levelname}:{name}:{message}"), "$": (StringTemplateStyle, "${levelname}:${name}:${message}")}
    class Formatter:
        converter = staticmethod(time.localtime)
        default_time_format = "%Y-%m-%d %H:%M:%S"
        default_msec_format = "%s,%03d"
        def __init__(self, fmt=None, datefmt=None, style="%", validate=True, *, defaults=None):
            if style not in _STYLES:
                raise ValueError("Style must be one of: %s" % ",".join(_STYLES.keys()))
            self._style = _STYLES[style][0](fmt, defaults=defaults)
            if validate:
                self._style.validate()
            self._fmt = self._style._fmt
            self.datefmt = datefmt
        def formatTime(self, record, datefmt=None):
            moment = self.converter(record.created)
            if datefmt:
                return time.strftime(datefmt, moment)
            text = time.strftime(self.default_time_format, moment)
            if self.default_msec_format:
                text = self.default_msec_format % (text, record.msecs)
            return text
        def formatException(self, ei):
            out = io.StringIO()
            traceback.print_exception(ei[0], ei[1], ei[2], None, out)
            text = out.getvalue()
            if text[-1:] == "\n":
                text = text[:-1]
            return text
        def usesTime(self):
            return self._style.usesTime()
        def formatMessage(self, record):
            return self._style.format(record)
        def formatStack(self, stack_info):
            return stack_info
        def format(self, record):
            record.message = record.getMessage()
            if self.usesTime():
                record.asctime = self.formatTime(record, self.datefmt)
            text = self.formatMessage(record)
            if record.exc_info:
                if not record.exc_text:
                    record.exc_text = self.formatException(record.exc_info)
            if record.exc_text:
                if text[-1:] != "\n":
                    text = text + "\n"
                text = text + record.exc_text
            if record.stack_info:
                if text[-1:] != "\n":
                    text = text + "\n"
                text = text + self.formatStack(record.stack_info)
            return text
    _defaultFormatter = Formatter()
    class BufferingFormatter:
        def __init__(self, linefmt=None):
            self.linefmt = linefmt or _defaultFormatter
        def formatHeader(self, records):
            return ""
        def formatFooter(self, records):
            return ""
        def format(self, records):
            made = ""
            if len(records) > 0:
                made = made + self.formatHeader(records)
                for record in records:
                    made = made + self.linefmt.format(record)
                made = made + self.formatFooter(records)
            return made
    class Filter:
        def __init__(self, name=""):
            self.name = name
            self.nlen = len(name)
        def filter(self, record):
            if self.nlen == 0:
                return True
            if self.name == record.name:
                return True
            if record.name.find(self.name, 0, self.nlen) != 0:
                return False
            return record.name[self.nlen] == "."
    class Filterer:
        def __init__(self):
            self.filters = []
        def addFilter(self, filter):
            if filter not in self.filters:
                self.filters.append(filter)
        def removeFilter(self, filter):
            if filter in self.filters:
                self.filters.remove(filter)
        def filter(self, record):
            for each in self.filters:
                if hasattr(each, "filter"):
                    result = each.filter(record)
                else:
                    result = each(record)
                if not result:
                    return False
                if isinstance(result, LogRecord):
                    record = result
            return record
    _handlers = {}
    _handlerList = []
    class Handler(Filterer):
        def __init__(self, level=NOTSET):
            Filterer.__init__(self)
            self._name = None
            self.level = _checkLevel(level)
            self.formatter = None
            self._closed = False
            _handlerList.append(self)
        def get_name(self):
            return self._name
        def set_name(self, name):
            if self._name in _handlers:
                del _handlers[self._name]
            self._name = name
            if name:
                _handlers[name] = self
        name = property(get_name, set_name)
        def createLock(self):
            self.lock = None
        def acquire(self):
            pass
        def release(self):
            pass
        def setLevel(self, level):
            self.level = _checkLevel(level)
        def format(self, record):
            return (self.formatter or _defaultFormatter).format(record)
        def emit(self, record):
            raise NotImplementedError("emit must be implemented by Handler subclasses")
        def handle(self, record):
            result = self.filter(record)
            if isinstance(result, LogRecord):
                record = result
            if result:
                self.emit(record)
            return result
        def setFormatter(self, fmt):
            self.formatter = fmt
        def flush(self):
            pass
        def close(self):
            self._closed = True
            if self._name and self._name in _handlers:
                del _handlers[self._name]
        def handleError(self, record):
            if _settings["raiseExceptions"] and sys.stderr:
                error = sys.exception()
                sys.stderr.write("--- Logging error ---\n")
                if error is not None:
                    traceback.print_exception(error, file=sys.stderr)
                sys.stderr.write("Message: %r\nArguments: %s\n" % (record.msg, record.args))
        def __repr__(self):
            return "<%s (%s)>" % (self.__class__.__name__, getLevelName(self.level))
    class StreamHandler(Handler):
        terminator = "\n"
        def __init__(self, stream=None):
            Handler.__init__(self)
            if stream is None:
                stream = sys.stderr
            self.stream = stream
        def flush(self):
            if self.stream and hasattr(self.stream, "flush"):
                self.stream.flush()
        def emit(self, record):
            try:
                msg = self.format(record)
                self.stream.write(msg + self.terminator)
                self.flush()
            except RecursionError:
                raise
            except Exception:
                self.handleError(record)
        def setStream(self, stream):
            if stream is self.stream:
                return None
            result = self.stream
            self.flush()
            self.stream = stream
            return result
        def __repr__(self):
            name = str(getattr(self.stream, "name", ""))
            if name:
                name += " "
            return "<%s %s(%s)>" % (self.__class__.__name__, name, getLevelName(self.level))
    class FileHandler(StreamHandler):
        def __init__(self, filename, mode="a", encoding=None, delay=False, errors=None):
            filename = os.fspath(filename)
            self.baseFilename = os.path.abspath(filename)
            self.mode = mode
            self.encoding = encoding
            self.errors = errors
            self.delay = delay
            if delay:
                Handler.__init__(self)
                self.stream = None
            else:
                StreamHandler.__init__(self, self._open())
        def _open(self):
            return open(self.baseFilename, self.mode, encoding=self.encoding, errors=self.errors)
        def close(self):
            if self.stream:
                self.flush()
                self.stream.close()
                self.stream = None
            StreamHandler.close(self)
        def emit(self, record):
            if self.stream is None:
                if self.mode != "w" or not self._closed:
                    self.stream = self._open()
            if self.stream:
                StreamHandler.emit(self, record)
        def __repr__(self):
            return "<%s %s (%s)>" % (self.__class__.__name__, self.baseFilename, getLevelName(self.level))
    class _StderrHandler(StreamHandler):
        def __init__(self, level=NOTSET):
            Handler.__init__(self, level)
        @property
        def stream(self):
            return sys.stderr
    class NullHandler(Handler):
        def handle(self, record):
            pass
        def emit(self, record):
            pass
        def createLock(self):
            self.lock = None
    _defaultLastResort = _StderrHandler(WARNING)
    class PlaceHolder:
        def __init__(self, alogger):
            self.loggerMap = {alogger: None}
        def append(self, alogger):
            if alogger not in self.loggerMap:
                self.loggerMap[alogger] = None
)py" R"py(
    class Manager:
        def __init__(self, rootnode):
            self.root = rootnode
            self.disable = 0
            self.emittedNoHandlerWarning = False
            self.loggerDict = {}
            self.loggerClass = None
            self.logRecordFactory = None
        def getLogger(self, name):
            if not isinstance(name, str):
                raise TypeError("A logger name must be a string")
            made = None
            if name in self.loggerDict:
                made = self.loggerDict[name]
                if isinstance(made, PlaceHolder):
                    holder = made
                    made = (self.loggerClass or _settings["loggerClass"] or Logger)(name)
                    made.manager = self
                    self.loggerDict[name] = made
                    self._fixupChildren(holder, made)
                    self._fixupParents(made)
            else:
                made = (self.loggerClass or _settings["loggerClass"] or Logger)(name)
                made.manager = self
                self.loggerDict[name] = made
                self._fixupParents(made)
            return made
        def setLoggerClass(self, klass):
            self.loggerClass = klass
        def setLogRecordFactory(self, factory):
            self.logRecordFactory = factory
        def _fixupParents(self, alogger):
            name = alogger.name
            at = name.rfind(".")
            found = None
            while at > 0 and not found:
                part = name[:at]
                if part not in self.loggerDict:
                    self.loggerDict[part] = PlaceHolder(alogger)
                else:
                    item = self.loggerDict[part]
                    if isinstance(item, Logger):
                        found = item
                    else:
                        item.append(alogger)
                at = name.rfind(".", 0, at - 1)
            if not found:
                found = self.root
            alogger.parent = found
        def _fixupChildren(self, holder, alogger):
            name = alogger.name
            size = len(name)
            for child in holder.loggerMap.keys():
                if child.parent.name[:size] != name:
                    alogger.parent = child.parent
                    child.parent = alogger
        def _clear_cache(self):
            pass
    class Logger(Filterer):
        def __init__(self, name, level=NOTSET):
            Filterer.__init__(self)
            self.name = name
            self.level = _checkLevel(level)
            self.parent = None
            self.propagate = True
            self.handlers = []
            self.disabled = False
        def setLevel(self, level):
            self.level = _checkLevel(level)
        def debug(self, msg, *args, **kwargs):
            if self.isEnabledFor(DEBUG):
                self._log(DEBUG, msg, args, **kwargs)
        def info(self, msg, *args, **kwargs):
            if self.isEnabledFor(INFO):
                self._log(INFO, msg, args, **kwargs)
        def warning(self, msg, *args, **kwargs):
            if self.isEnabledFor(WARNING):
                self._log(WARNING, msg, args, **kwargs)
        def warn(self, msg, *args, **kwargs):
            self.warning(msg, *args, **kwargs)
        def error(self, msg, *args, **kwargs):
            if self.isEnabledFor(ERROR):
                self._log(ERROR, msg, args, **kwargs)
        def exception(self, msg, *args, exc_info=True, **kwargs):
            self.error(msg, *args, exc_info=exc_info, **kwargs)
        def critical(self, msg, *args, **kwargs):
            if self.isEnabledFor(CRITICAL):
                self._log(CRITICAL, msg, args, **kwargs)
        def fatal(self, msg, *args, **kwargs):
            self.critical(msg, *args, **kwargs)
        def log(self, level, msg, *args, **kwargs):
            if not isinstance(level, int):
                if _settings["raiseExceptions"]:
                    raise TypeError("level must be an integer")
                return
            if self.isEnabledFor(level):
                self._log(level, msg, args, **kwargs)
        def findCaller(self, stack_info=False, stacklevel=1):
            frames = [each for each in __frames__() if each[0] != "(lib)"]
            if not frames:
                return "(unknown file)", 0, "(unknown function)", None
            index = max(len(frames) - stacklevel, 0)
            filename, lineno, name = frames[index]
            info = None
            if stack_info:
                info = "Stack (most recent call last):\n" + "".join(traceback.format_list(traceback.extract_stack()[:-1])).rstrip("\n")
            return filename, lineno, _caller_name(name), info
        def makeRecord(self, name, level, fn, lno, msg, args, exc_info, func=None, extra=None, sinfo=None):
            factory = self.manager.logRecordFactory or _settings["logRecordFactory"] or LogRecord
            made = factory(name, level, fn, lno, msg, args, exc_info, func, sinfo)
            if extra is not None:
                for key in extra:
                    if key in ("message", "asctime") or hasattr(made, key) and key in vars(made):
                        raise KeyError("Attempt to overwrite %r in LogRecord" % key)
                    setattr(made, key, extra[key])
            return made
        def _log(self, level, msg, args, exc_info=None, extra=None, stack_info=False, stacklevel=1):
            fn, lno, func, sinfo = self.findCaller(stack_info, stacklevel)
            if exc_info:
                if isinstance(exc_info, BaseException):
                    exc_info = (type(exc_info), exc_info, getattr(exc_info, "__traceback__", None))
                elif not isinstance(exc_info, tuple):
                    exc_info = sys.exc_info()
            record = self.makeRecord(self.name, level, fn, lno, msg, args, exc_info, func, extra, sinfo)
            self.handle(record)
        def handle(self, record):
            if self.disabled:
                return
            result = self.filter(record)
            if not result:
                return
            if isinstance(result, LogRecord):
                record = result
            self.callHandlers(record)
        def addHandler(self, hdlr):
            if hdlr not in self.handlers:
                self.handlers.append(hdlr)
        def removeHandler(self, hdlr):
            if hdlr in self.handlers:
                self.handlers.remove(hdlr)
        def hasHandlers(self):
            current = self
            while current:
                if current.handlers:
                    return True
                if not current.propagate:
                    break
                current = current.parent
            return False
        def callHandlers(self, record):
            current = self
            found = 0
            while current:
                for hdlr in current.handlers:
                    found = found + 1
                    if record.levelno >= hdlr.level:
                        hdlr.handle(record)
                if not current.propagate:
                    current = None
                else:
                    current = current.parent
            if found == 0:
                resort = __module_logging.lastResort
                if resort:
                    if record.levelno >= resort.level:
                        resort.handle(record)
                elif _settings["raiseExceptions"] and not self.manager.emittedNoHandlerWarning:
                    sys.stderr.write("No handlers could be found for logger \"%s\"\n" % self.name)
                    self.manager.emittedNoHandlerWarning = True
        def getEffectiveLevel(self):
            current = self
            while current:
                if current.level:
                    return current.level
                current = current.parent
            return NOTSET
        def isEnabledFor(self, level):
            if self.disabled:
                return False
            if self.manager.disable >= level:
                return False
            return level >= self.getEffectiveLevel()
        def getChild(self, suffix):
            if self.root is not self:
                suffix = ".".join((self.name, suffix))
            return self.manager.getLogger(suffix)
        def getChildren(self):
            prefix = "" if self is self.root else self.name + "."
            found = set()
            for name, item in self.manager.loggerDict.items():
                if isinstance(item, Logger) and name.startswith(prefix) and "." not in name[len(prefix):] and name != self.name:
                    found.add(item)
            return found
        def __repr__(self):
            return "<%s %s (%s)>" % (self.__class__.__name__, self.name, getLevelName(self.getEffectiveLevel()))
    class RootLogger(Logger):
        def __init__(self, level):
            Logger.__init__(self, "root", level)
    root = RootLogger(WARNING)
    Logger.root = root
    Logger.manager = Manager(root)
    root.manager = Logger.manager
    class LoggerAdapter:
        def __init__(self, logger, extra=None, merge_extra=False):
            self.logger = logger
            self.extra = extra
            self.merge_extra = merge_extra
        def process(self, msg, kwargs):
            if self.merge_extra and "extra" in kwargs:
                kwargs["extra"] = dict(self.extra or {}, **kwargs["extra"])
            else:
                kwargs["extra"] = self.extra
            return msg, kwargs
        def debug(self, msg, *args, **kwargs):
            self.log(DEBUG, msg, *args, **kwargs)
        def info(self, msg, *args, **kwargs):
            self.log(INFO, msg, *args, **kwargs)
        def warning(self, msg, *args, **kwargs):
            self.log(WARNING, msg, *args, **kwargs)
        def warn(self, msg, *args, **kwargs):
            self.warning(msg, *args, **kwargs)
        def error(self, msg, *args, **kwargs):
            self.log(ERROR, msg, *args, **kwargs)
        def exception(self, msg, *args, exc_info=True, **kwargs):
            self.log(ERROR, msg, *args, exc_info=exc_info, **kwargs)
        def critical(self, msg, *args, **kwargs):
            self.log(CRITICAL, msg, *args, **kwargs)
        def log(self, level, msg, *args, **kwargs):
            if self.isEnabledFor(level):
                msg, kwargs = self.process(msg, kwargs)
                self.logger.log(level, msg, *args, **kwargs)
        def isEnabledFor(self, level):
            return self.logger.isEnabledFor(level)
        def setLevel(self, level):
            self.logger.setLevel(level)
        def getEffectiveLevel(self):
            return self.logger.getEffectiveLevel()
        def hasHandlers(self):
            return self.logger.hasHandlers()
        @property
        def name(self):
            return self.logger.name
        def __repr__(self):
            return "<%s %s (%s)>" % (self.__class__.__name__, self.logger.name, getLevelName(self.logger.getEffectiveLevel()))
    def basicConfig(**kwargs):
        force = kwargs.pop("force", False)
        encoding = kwargs.pop("encoding", None)
        errors = kwargs.pop("errors", "backslashreplace")
        if force:
            for hdlr in list(root.handlers):
                root.removeHandler(hdlr)
                hdlr.close()
        if len(root.handlers) == 0:
            handlers = kwargs.pop("handlers", None)
            if handlers is None:
                if "stream" in kwargs and "filename" in kwargs:
                    raise ValueError("'stream' and 'filename' should not be specified together")
            elif "stream" in kwargs or "filename" in kwargs:
                raise ValueError("'stream' or 'filename' should not be specified together with 'handlers'")
            if handlers is None:
                filename = kwargs.pop("filename", None)
                mode = kwargs.pop("filemode", "a")
                if filename:
                    handlers = [FileHandler(filename, mode, encoding=encoding, errors=errors)]
                else:
                    handlers = [StreamHandler(kwargs.pop("stream", None))]
            dfs = kwargs.pop("datefmt", None)
            style = kwargs.pop("style", "%")
            if style not in _STYLES:
                raise ValueError("Style must be one of: %s" % ",".join(_STYLES.keys()))
            fs = kwargs.pop("format", _STYLES[style][1])
            fmt = Formatter(fs, dfs, style)
            for hdlr in handlers:
                if hdlr.formatter is None:
                    hdlr.setFormatter(fmt)
                root.addHandler(hdlr)
            level = kwargs.pop("level", None)
            if level is not None:
                root.setLevel(level)
            if kwargs:
                raise ValueError("Unrecognised argument(s): %s" % ", ".join(kwargs.keys()))
    def getLogger(name=None):
        if not name or isinstance(name, str) and name == root.name:
            return root
        return Logger.manager.getLogger(name)
    def _module_log(method, msg, args, kwargs):
        if len(root.handlers) == 0:
            basicConfig()
        getattr(root, method)(msg, *args, **kwargs)
    def critical(msg, *args, **kwargs):
        _module_log("critical", msg, args, kwargs)
    def fatal(msg, *args, **kwargs):
        _module_log("critical", msg, args, kwargs)
    def error(msg, *args, **kwargs):
        _module_log("error", msg, args, kwargs)
    def exception(msg, *args, exc_info=True, **kwargs):
        kwargs["exc_info"] = exc_info
        _module_log("error", msg, args, kwargs)
    def warning(msg, *args, **kwargs):
        _module_log("warning", msg, args, kwargs)
    def warn(msg, *args, **kwargs):
        _module_log("warning", msg, args, kwargs)
    def info(msg, *args, **kwargs):
        _module_log("info", msg, args, kwargs)
    def debug(msg, *args, **kwargs):
        _module_log("debug", msg, args, kwargs)
    def log(level, msg, *args, **kwargs):
        if len(root.handlers) == 0:
            basicConfig()
        root.log(level, msg, *args, **kwargs)
    def disable(level=CRITICAL):
        root.manager.disable = level
    def shutdown(handlerList=None):
        for hdlr in reversed(list(_handlerList if handlerList is None else handlerList)):
            try:
                hdlr.flush()
                hdlr.close()
            except (OSError, ValueError):
                pass
    def setLoggerClass(klass):
        if klass != Logger and not issubclass(klass, Logger):
            raise TypeError("logger not derived from logging.Logger: " + klass.__name__)
        _settings["loggerClass"] = klass
    def getLoggerClass():
        return _settings["loggerClass"] or Logger
    def getHandlerByName(name):
        return _handlers.get(name)
    def getHandlerNames():
        return frozenset(_handlers)
    def captureWarnings(capture):
        warnings = __module_warnings
        if capture:
            if "_saved" not in _settings:
                _settings["_saved"] = warnings.showwarning
                def showwarning(message, category, filename, lineno, file=None, line=None):
                    if file is not None:
                        _settings["_saved"](message, category, filename, lineno, file, line)
                        return
                    text = warnings.formatwarning(message, category, filename, lineno, line)
                    logger = getLogger("py.warnings")
                    if not logger.handlers:
                        logger.addHandler(NullHandler())
                    logger.warning(str(text))
                warnings.showwarning = showwarning
        elif "_saved" in _settings:
            warnings.showwarning = _settings.pop("_saved")
    for kind in (LogRecord, Formatter, BufferingFormatter, Filter, Filterer, Handler, StreamHandler, FileHandler, NullHandler, PlaceHolder, Manager, Logger, RootLogger, LoggerAdapter, PercentStyle, StrFormatStyle, StringTemplateStyle):
        kind.__module__ = "logging"
    return __pymodule__("logging", CRITICAL=CRITICAL, FATAL=FATAL, ERROR=ERROR, WARNING=WARNING, WARN=WARN, INFO=INFO, DEBUG=DEBUG, NOTSET=NOTSET, BASIC_FORMAT=BASIC_FORMAT, raiseExceptions=True, getLevelName=getLevelName, getLevelNamesMapping=getLevelNamesMapping, addLevelName=addLevelName, LogRecord=LogRecord, makeLogRecord=makeLogRecord, setLogRecordFactory=setLogRecordFactory, getLogRecordFactory=getLogRecordFactory, PercentStyle=PercentStyle, StrFormatStyle=StrFormatStyle, StringTemplateStyle=StringTemplateStyle, Formatter=Formatter, BufferingFormatter=BufferingFormatter, Filter=Filter, Filterer=Filterer, Handler=Handler, StreamHandler=StreamHandler, FileHandler=FileHandler, NullHandler=NullHandler, PlaceHolder=PlaceHolder, Manager=Manager, Logger=Logger, RootLogger=RootLogger, LoggerAdapter=LoggerAdapter, root=root, lastResort=_defaultLastResort, basicConfig=basicConfig, getLogger=getLogger, critical=critical, fatal=fatal, error=error, exception=exception, warning=warning, warn=warn, info=info, debug=debug, log=log, disable=disable, shutdown=shutdown, setLoggerClass=setLoggerClass, getLoggerClass=getLoggerClass, getHandlerByName=getHandlerByName, getHandlerNames=getHandlerNames, captureWarnings=captureWarnings)

__module_logging = __load_logging()
)py";