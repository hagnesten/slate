#include "script/py_modules/py_paths/py_paths.h"

const char* const script::py_glob_source = R"py(
def __load_glob():
    os = __module_os
    re = __module_re
    fnmatch = __module_fnmatch
    _magic = re.compile("([*?[])")
    _magic_bytes = re.compile(b"([*?[])")
    def has_magic(s):
        if isinstance(s, bytes):
            return _magic_bytes.search(s) is not None
        return _magic.search(s) is not None
    def _ishidden(path):
        return path[0] in (".", b"."[0])
    def _isrecursive(pattern):
        return pattern == "**" or pattern == b"**"
    def escape(pathname):
        drive, pathname = os.path.splitdrive(pathname)
        if isinstance(pathname, bytes):
            pathname = _magic_bytes.sub(rb"[\1]", pathname)
        else:
            pathname = _magic.sub(r"[\1]", pathname)
        return drive + pathname
    def _join(dirname, basename):
        if not dirname or not basename:
            return dirname or basename
        return os.path.join(dirname, basename)
    def _iterdir(dirname, dironly):
        try:
            entries = list(os.scandir(dirname or os.curdir))
        except OSError:
            return
        for entry in entries:
            try:
                if not dironly or entry.is_dir():
                    yield entry.name
            except OSError:
                pass
    def _glob1(dirname, pattern, dironly, include_hidden):
        names = list(_iterdir(dirname, dironly))
        if not (include_hidden or _ishidden(pattern)):
            names = [name for name in names if not _ishidden(name)]
        return fnmatch.filter(names, pattern)
    def _glob0(dirname, basename, dironly, include_hidden):
        if basename:
            if os.path.lexists(_join(dirname, basename)):
                return [basename]
        elif os.path.isdir(dirname):
            return [basename]
        return []
    def _rlistdir(dirname, dironly, include_hidden):
        for name in list(_iterdir(dirname, dironly)):
            if include_hidden or not _ishidden(name):
                yield name
                for inner in _rlistdir(_join(dirname, name), dironly, include_hidden):
                    yield os.path.join(name, inner)
    def _glob2(dirname, pattern, dironly, include_hidden):
        if not dirname or os.path.isdir(dirname):
            yield pattern[:0]
        yield from _rlistdir(dirname, dironly, include_hidden)
    def _iglob(pathname, root_dir, recursive, dironly, include_hidden):
        dirname, basename = os.path.split(pathname)
        if not has_magic(pathname):
            if basename:
                if os.path.lexists(_join(root_dir, pathname)):
                    yield pathname
            elif os.path.isdir(_join(root_dir, dirname)):
                yield pathname
            return
        if not dirname:
            if recursive and _isrecursive(basename):
                yield from _glob2(root_dir, basename, dironly, include_hidden)
            else:
                yield from _glob1(root_dir, basename, dironly, include_hidden)
            return
        if dirname != pathname and has_magic(dirname):
            dirs = _iglob(dirname, root_dir, recursive, True, include_hidden)
        else:
            dirs = [dirname]
        if has_magic(basename):
            if recursive and _isrecursive(basename):
                inside = _glob2
            else:
                inside = _glob1
        else:
            inside = _glob0
        for folder in dirs:
            for name in inside(_join(root_dir, folder), basename, dironly, include_hidden):
                yield os.path.join(folder, name)
    def _skip_empty(found):
        for each in found:
            if each:
                yield each
    def iglob(pathname, *, root_dir=None, dir_fd=None, recursive=False, include_hidden=False):
        pathname = os.fspath(pathname)
        root_dir = os.fspath(root_dir) if root_dir is not None else pathname[:0]
        found = _iglob(pathname, root_dir, recursive, False, include_hidden)
        if not pathname or recursive and _isrecursive(pathname[:2]):
            return _skip_empty(found)
        return found
    def glob(pathname, *, root_dir=None, dir_fd=None, recursive=False, include_hidden=False):
        return list(iglob(pathname, root_dir=root_dir, dir_fd=dir_fd, recursive=recursive, include_hidden=include_hidden))
    def translate(pat, *, recursive=False, include_hidden=False, seps=None):
        if not seps:
            seps = (os.path.sep, os.path.altsep) if os.path.altsep else os.path.sep
        escaped_seps = "".join(re.escape(each) for each in seps)
        any_sep = "[%s]" % escaped_seps if len(seps) > 1 else escaped_seps
        not_sep = "[^%s]" % escaped_seps
        if include_hidden:
            one_last_segment = not_sep + "+"
            one_segment = one_last_segment + any_sep
            any_segments = "(?:.+%s)?" % any_sep
            any_last_segments = ".*"
        else:
            one_last_segment = "[^%s.]%s*" % (escaped_seps, not_sep)
            one_segment = one_last_segment + any_sep
            any_segments = "(?:%s)*" % one_segment
            any_last_segments = "%s(?:%s)?" % (any_segments, one_last_segment)
        results = []
        parts = re.split(any_sep, pat)
        last = len(parts) - 1
        for index, part in enumerate(parts):
            if part == "*":
                results.append(one_segment if index < last else one_last_segment)
            elif recursive and part == "**":
                if index < last:
                    if parts[index + 1] != "**":
                        results.append(any_segments)
                else:
                    results.append(any_last_segments)
            else:
                if part:
                    if not include_hidden and part[0] in "*?":
                        results.append(r"(?!\.)")
                    results.extend(fnmatch._translate(part, not_sep + "*", not_sep)[0])
                if index < last:
                    results.append(any_sep)
        return r"(?s:%s)\z" % "".join(results)
    return __pymodule__("glob", glob=glob, iglob=iglob, escape=escape, has_magic=has_magic, translate=translate, magic_check=_magic, magic_check_bytes=_magic_bytes)

__module_glob = __load_glob()
)py";

const char* const script::py_pathlib_source = R"py(
def __load_pathlib():
    os = __module_os
    re = __module_re
    posixpath = __module_posixpath
    ntpath = __module_ntpath
    glob = __module_glob
    urlparse = __module_urllib_parse
    class UnsupportedOperation(NotImplementedError):
        pass
    UnsupportedOperation.__module__ = "pathlib"
    _patterns = {}
    def _compile(pattern, sep, case_sensitive, recursive):
        key = (pattern, sep, case_sensitive, recursive)
        if key not in _patterns:
            _patterns[key] = re.compile(glob.translate(pattern, recursive=recursive, include_hidden=True, seps=sep), 0 if case_sensitive else re.IGNORECASE)
        return _patterns[key]
    class _PathParents:
        def __init__(self, path):
            self._path = path
            self._drv = path.drive
            self._root = path.root
            self._tail = path._tail
        def __len__(self):
            return len(self._tail)
        def __getitem__(self, index):
            if isinstance(index, slice):
                return tuple(self[each] for each in range(*index.indices(len(self))))
            if index >= len(self) or index < -len(self):
                raise IndexError(index)
            if index < 0:
                index += len(self)
            return self._path._from_parsed_parts(self._drv, self._root, self._tail[:-index - 1])
        def __iter__(self):
            for index in range(len(self)):
                yield self[index]
        def __contains__(self, item):
            return any(each == item for each in self)
        def __repr__(self):
            return "<%s.parents>" % type(self._path).__name__
    class PurePath:
        parser = posixpath
        def __new__(cls, *args, **kwargs):
            if cls is PurePath:
                cls = PureWindowsPath if os.name == "nt" else PurePosixPath
            return object.__new__(cls)
        def __init__(self, *args):
            paths = []
            for arg in args:
                if isinstance(arg, PurePath):
                    if arg.parser is not self.parser:
                        paths.extend(each.replace(arg.parser.sep, self.parser.sep) for each in arg._raw_paths)
                    else:
                        paths.extend(arg._raw_paths)
                else:
                    try:
                        path = os.fspath(arg)
                    except TypeError:
                        path = arg
                    if not isinstance(path, str):
                        raise TypeError("argument should be a str or an os.PathLike object where __fspath__ returns a str, not %r" % type(path).__name__)
                    paths.append(path)
            self._raw_paths = paths
            self._parsed = False
        def with_segments(self, *pathsegments):
            return type(self)(*pathsegments)
        @property
        def _raw_path(self):
            paths = self._raw_paths
            if len(paths) == 1:
                return paths[0]
            if paths:
                joined = self.parser.join(*paths)
                self._raw_paths = [joined]
                return joined
            self._raw_paths = [""]
            return ""
        @classmethod
        def _parse_path(cls, path):
            if not path:
                return "", "", []
            sep = cls.parser.sep
            altsep = cls.parser.altsep
            if altsep:
                path = path.replace(altsep, sep)
            drv, root, rel = cls.parser.splitroot(path)
            if not root and drv.startswith(sep) and not drv.endswith(sep):
                drv_parts = drv.split(sep)
                if len(drv_parts) == 4 and drv_parts[2] not in "?.":
                    root = sep
                elif len(drv_parts) == 6:
                    root = sep
            return drv, root, [part for part in rel.split(sep) if part and part != "."]
        @classmethod
        def _format_parsed_parts(cls, drv, root, tail):
            if drv or root:
                return drv + root + cls.parser.sep.join(tail)
            if tail and cls.parser.splitdrive(tail[0])[0]:
                tail = ["."] + tail
            return cls.parser.sep.join(tail)
        def _load(self):
            if not self._parsed:
                self._drv, self._root, self._tail_cached = self._parse_path(self._raw_path)
                self._parsed = True
        def _from_parsed_string(self, text):
            made = self.with_segments(text)
            made._str = text or "."
            return made
        def _from_parsed_parts(self, drv, root, tail):
            made = self._from_parsed_string(self._format_parsed_parts(drv, root, tail))
            made._drv = drv
            made._root = root
            made._tail_cached = tail
            made._parsed = True
            return made
        @property
        def drive(self):
            self._load()
            return self._drv
        @property
        def root(self):
            self._load()
            return self._root
        @property
        def _tail(self):
            self._load()
            return self._tail_cached
        @property
        def anchor(self):
            return self.drive + self.root
        @property
        def parts(self):
            if self.drive or self.root:
                return (self.drive + self.root,) + tuple(self._tail)
            return tuple(self._tail)
        def __str__(self):
            text = getattr(self, "_str", None)
            if text is None:
                text = self._format_parsed_parts(self.drive, self.root, self._tail) or "."
                self._str = text
            return text
        def __fspath__(self):
            return str(self)
        def __bytes__(self):
            return os.fsencode(str(self))
        def as_posix(self):
            return str(self).replace(self.parser.sep, "/")
        def __repr__(self):
            return "%s(%r)" % (type(self).__name__, self.as_posix())
        @property
        def _str_normcase(self):
            return str(self) if self.parser is posixpath else str(self).lower()
        @property
        def _parts_normcase(self):
            return self._str_normcase.split(self.parser.sep)
        def __eq__(self, other):
            if not isinstance(other, PurePath):
                return NotImplemented
            return self._str_normcase == other._str_normcase and self.parser is other.parser
        def __hash__(self):
            return hash(self._str_normcase)
        def __lt__(self, other):
            if not isinstance(other, PurePath) or self.parser is not other.parser:
                return NotImplemented
            return self._parts_normcase < other._parts_normcase
        def __le__(self, other):
            if not isinstance(other, PurePath) or self.parser is not other.parser:
                return NotImplemented
            return self._parts_normcase <= other._parts_normcase
        def __gt__(self, other):
            if not isinstance(other, PurePath) or self.parser is not other.parser:
                return NotImplemented
            return self._parts_normcase > other._parts_normcase
        def __ge__(self, other):
            if not isinstance(other, PurePath) or self.parser is not other.parser:
                return NotImplemented
            return self._parts_normcase >= other._parts_normcase
        def __truediv__(self, key):
            try:
                return self.with_segments(self, key)
            except TypeError:
                return NotImplemented
        def __rtruediv__(self, key):
            try:
                return self.with_segments(key, self)
            except TypeError:
                return NotImplemented
        def joinpath(self, *pathsegments):
            return self.with_segments(self, *pathsegments)
        @property
        def name(self):
            tail = self._tail
            return tail[-1] if tail else ""
        @property
        def suffix(self):
            name = self.name.lstrip(".")
            at = name.rfind(".")
            return name[at:] if at != -1 else ""
        @property
        def suffixes(self):
            name = self.name.lstrip(".")
            return ["." + each for each in name.split(".")[1:]]
        @property
        def stem(self):
            name = self.name
            at = name.rfind(".")
            if at != -1:
                stem = name[:at]
                if stem.lstrip("."):
                    return stem
            return name
        @property
        def parent(self):
            tail = self._tail
            if not tail:
                return self
            return self._from_parsed_parts(self.drive, self.root, tail[:-1])
        @property
        def parents(self):
            return _PathParents(self)
        def with_name(self, name):
            parser = self.parser
            if not name or parser.sep in name or (parser.altsep and parser.altsep in name) or name == ".":
                raise ValueError("Invalid name %r" % (name,))
            tail = list(self._tail)
            if not tail:
                raise ValueError("%r has an empty name" % (self,))
            tail[-1] = name
            return self._from_parsed_parts(self.drive, self.root, tail)
        def with_stem(self, stem):
            suffix = self.suffix
            if not suffix:
                return self.with_name(stem)
            if not stem:
                raise ValueError("%r has a non-empty suffix" % (self,))
            return self.with_name(stem + suffix)
        def with_suffix(self, suffix):
            stem = self.stem
            if not stem:
                raise ValueError("%r has an empty name" % (self,))
            if suffix and not suffix.startswith("."):
                raise ValueError("Invalid suffix %r" % (suffix,))
            return self.with_name(stem + suffix)
        def relative_to(self, other, *, walk_up=False):
            if not isinstance(other, PurePath):
                other = self.with_segments(other)
            chain = [other] + list(other.parents)
            for step, path in enumerate(chain):
                if path == self or path in self.parents:
                    break
                if not walk_up:
                    raise ValueError("%r is not in the subpath of %r" % (str(self), str(other)))
                if path.name == "..":
                    raise ValueError("'..' segment in %r cannot be walked" % (str(other),))
            else:
                raise ValueError("%r and %r have different anchors" % (str(self), str(other)))
            parts = [".."] * step + self._tail[len(path._tail):]
            return self._from_parsed_parts("", "", parts)
        def is_relative_to(self, other):
            if not isinstance(other, PurePath):
                other = self.with_segments(other)
            return other == self or other in self.parents
        def is_absolute(self):
            if self.parser is posixpath:
                return any(each.startswith("/") for each in self._raw_paths)
            return self.parser.isabs(str(self))
        def is_reserved(self):
            if self.parser is ntpath:
                return ntpath.isreserved(str(self))
            return False
        def _uri(self, message):
            if not self.is_absolute():
                raise ValueError(message)
            drive = self.drive
            if len(drive) == 2 and drive[1] == ":":
                prefix = "file:///" + drive
                path = self.as_posix()[2:]
            elif drive:
                prefix = "file:"
                path = self.as_posix()
            else:
                prefix = "file://"
                path = str(self)
            return prefix + urlparse.quote_from_bytes(os.fsencode(path))
        def as_uri(self):
            return self._uri("relative path can't be expressed as a file URI")
        def full_match(self, pattern, *, case_sensitive=None):
            if not isinstance(pattern, PurePath):
                pattern = self.with_segments(pattern)
            if case_sensitive is None:
                case_sensitive = self.parser is posixpath
            path = str(self) if self.parts else ""
            pattern = str(pattern) if pattern.parts else ""
            return _compile(pattern, self.parser.sep, case_sensitive, True).match(path) is not None
        def match(self, path_pattern, *, case_sensitive=None):
            if not isinstance(path_pattern, PurePath):
                path_pattern = self.with_segments(path_pattern)
            if case_sensitive is None:
                case_sensitive = self.parser is posixpath
            path_parts = self.parts[::-1]
            pattern_parts = path_pattern.parts[::-1]
            if not pattern_parts:
                raise ValueError("empty pattern")
            if len(path_parts) < len(pattern_parts):
                return False
            if len(path_parts) > len(pattern_parts) and path_pattern.anchor:
                return False
            for path_part, pattern_part in zip(path_parts, pattern_parts):
                if _compile(pattern_part, self.parser.sep, case_sensitive, False).match(path_part) is None:
                    return False
            return True
    class PurePosixPath(PurePath):
        parser = posixpath
    class PureWindowsPath(PurePath):
        parser = ntpath
)py" R"py(
    class _Info:
        def __init__(self, path):
            self._path = str(path)
        def exists(self, *, follow_symlinks=True):
            return os.path.exists(self._path) if follow_symlinks else os.path.lexists(self._path)
        def is_dir(self, *, follow_symlinks=True):
            return os.path.isdir(self._path)
        def is_file(self, *, follow_symlinks=True):
            return os.path.isfile(self._path)
        def is_symlink(self):
            return os.path.islink(self._path)
    class Path(PurePath):
        def __new__(cls, *args, **kwargs):
            if cls is Path:
                cls = WindowsPath if os.name == "nt" else PosixPath
            return object.__new__(cls)
        @property
        def info(self):
            return _Info(self)
        def stat(self, *, follow_symlinks=True):
            return os.stat(self, follow_symlinks=follow_symlinks)
        def lstat(self):
            return os.lstat(self)
        def exists(self, *, follow_symlinks=True):
            return os.path.exists(self) if follow_symlinks else os.path.lexists(self)
        def is_dir(self, *, follow_symlinks=True):
            return os.path.isdir(self)
        def is_file(self, *, follow_symlinks=True):
            return os.path.isfile(self)
        def is_symlink(self):
            return os.path.islink(self)
        def is_mount(self):
            return os.path.ismount(self)
        def is_junction(self):
            return False
        def is_block_device(self):
            return False
        def is_char_device(self):
            return False
        def is_fifo(self):
            return False
        def is_socket(self):
            return False
        def samefile(self, other_path):
            return os.path.samefile(self, other_path)
        def open(self, mode="r", buffering=-1, encoding=None, errors=None, newline=None):
            return open(str(self), mode, buffering, encoding, errors, newline)
        def read_bytes(self):
            with self.open(mode="rb") as handle:
                return handle.read()
        def read_text(self, encoding=None, errors=None, newline=None):
            with self.open(mode="r", encoding=encoding, errors=errors, newline=newline) as handle:
                return handle.read()
        def write_bytes(self, data):
            with self.open(mode="wb") as handle:
                return handle.write(bytes(data))
        def write_text(self, data, encoding=None, errors=None, newline=None):
            if not isinstance(data, str):
                raise TypeError("data must be str, not %s" % type(data).__name__)
            length = len(data)
            if newline not in (None, "", "\n"):
                data = data.replace("\n", newline)
            with self.open(mode="w", encoding=encoding, errors=errors) as handle:
                handle.write(data)
                return length
        def iterdir(self):
            root = str(self)
            for name in os.listdir(root):
                yield self._from_parsed_string(name if root == "." else self.parser.join(root, name))
        def _glob_parts(self, pattern):
            if not isinstance(pattern, PurePath):
                pattern = self.with_segments(pattern)
            if pattern.anchor:
                raise NotImplementedError("Non-relative patterns are unsupported")
            parts = list(pattern._tail)
            if not parts:
                raise ValueError("Unacceptable pattern: %r" % (pattern,))
            raw = pattern._raw_path
            if raw[-1] in (self.parser.sep, self.parser.altsep):
                parts.append("")
            return parts
        def _select(self, text, parts, index, case_sensitive):
            join = self.parser.join
            if index == len(parts):
                yield text
                return
            part = parts[index]
            if part == "":
                if os.path.isdir(text):
                    yield join(text, "")
                return
            if part == "**":
                following = index + 1
                while following < len(parts) and parts[following] == "**":
                    following += 1
                pending = [text]
                while pending:
                    current = pending.pop(0)
                    if following == len(parts):
                        yield current if current != text else join(current, "")
                    else:
                        yield from self._select(current, parts, following, case_sensitive)
                    try:
                        names = os.listdir(current)
                    except OSError:
                        continue
                    found = []
                    for name in names:
                        child = join(current, name)
                        if os.path.isdir(child) and not os.path.islink(child):
                            found.append(child)
                        elif following == len(parts):
                            yield child
                    pending = found + pending
                return
            if glob.has_magic(part):
                compiled = _compile(part, self.parser.sep, case_sensitive, False)
                try:
                    names = os.listdir(text)
                except OSError:
                    return
                for name in names:
                    if compiled.match(name) is None:
                        continue
                    child = join(text, name)
                    if index + 1 < len(parts) and not os.path.isdir(child):
                        continue
                    yield from self._select(child, parts, index + 1, case_sensitive)
                return
            child = join(text, part)
            if index + 1 == len(parts):
                if os.path.lexists(child):
                    yield child
            elif os.path.isdir(child):
                yield from self._select(child, parts, index + 1, case_sensitive)
        def glob(self, pattern, *, case_sensitive=None, recurse_symlinks=False):
            parts = self._glob_parts(pattern)
            if case_sensitive is None:
                case_sensitive = self.parser is posixpath
            root = str(self)
            start = "" if root == "." else root
            for found in self._select(start or ".", parts, 0, case_sensitive):
                if not start and found.startswith("." + self.parser.sep):
                    found = found[2:]
                yield self._from_parsed_string(found) if found else self
        def rglob(self, pattern, *, case_sensitive=None, recurse_symlinks=False):
            return self.glob(self.parser.join("**", str(pattern) if isinstance(pattern, PurePath) else pattern), case_sensitive=case_sensitive, recurse_symlinks=recurse_symlinks)
        def walk(self, top_down=True, on_error=None, follow_symlinks=False):
            for root, dirs, files in os.walk(str(self), top_down, on_error, follow_symlinks):
                yield self._from_parsed_string(root), dirs, files
        def absolute(self):
            if self.is_absolute():
                return self
            return self.with_segments(os.getcwd(), self)
        def resolve(self, strict=False):
            return self.with_segments(os.path.realpath(str(self)))
        @classmethod
        def cwd(cls):
            return cls(os.getcwd())
        @classmethod
        def home(cls):
            return cls(os.path.expanduser("~"))
        def expanduser(self):
            if not (self.drive or self.root) and self._tail and self._tail[0][:1] == "~":
                home = os.path.expanduser(self._tail[0])
                if home[:1] == "~":
                    raise RuntimeError("Could not determine home directory.")
                drv, root, tail = self._parse_path(home)
                return self._from_parsed_parts(drv, root, tail + self._tail[1:])
            return self
        def touch(self, mode=0o666, exist_ok=True):
            if os.path.exists(self):
                if not exist_ok:
                    raise FileExistsError(17, "File exists", str(self))
                return
            open(str(self), "a").close()
        def mkdir(self, mode=0o777, parents=False, exist_ok=False):
            try:
                os.mkdir(self, mode)
            except FileNotFoundError:
                if not parents or self.parent == self:
                    raise
                self.parent.mkdir(parents=True, exist_ok=True)
                self.mkdir(mode, parents=False, exist_ok=exist_ok)
            except OSError:
                if not exist_ok or not self.is_dir():
                    raise
        def chmod(self, mode, *, follow_symlinks=True):
            raise UnsupportedOperation("chmod() is not supported here")
        def lchmod(self, mode):
            raise UnsupportedOperation("lchmod() is not supported here")
        def owner(self, *, follow_symlinks=True):
            raise UnsupportedOperation("owner() is not supported here")
        def group(self, *, follow_symlinks=True):
            raise UnsupportedOperation("group() is not supported here")
        def readlink(self):
            raise UnsupportedOperation("readlink() is not supported here")
        def symlink_to(self, target, target_is_directory=False):
            raise UnsupportedOperation("symlink_to() is not supported here")
        def hardlink_to(self, target):
            raise UnsupportedOperation("hardlink_to() is not supported here")
        def unlink(self, missing_ok=False):
            try:
                os.unlink(self)
            except FileNotFoundError:
                if not missing_ok:
                    raise
        def rmdir(self):
            os.rmdir(self)
        def rename(self, target):
            os.rename(self, target)
            return self.with_segments(target)
        def replace(self, target):
            os.replace(self, target)
            return self.with_segments(target)
        def copy(self, target, *, follow_symlinks=True, preserve_metadata=False):
            if not isinstance(target, PurePath):
                target = self.with_segments(target)
            if self.is_dir():
                target.mkdir(exist_ok=False)
                for child in self.iterdir():
                    child.copy(target / child.name)
            else:
                target.write_bytes(self.read_bytes())
            return target
        def copy_into(self, target_dir, *, follow_symlinks=True, preserve_metadata=False):
            if not self.name:
                raise ValueError("%r has an empty name" % (self,))
            if not isinstance(target_dir, PurePath):
                target_dir = self.with_segments(target_dir)
            return self.copy(target_dir / self.name)
        def move(self, target):
            if not isinstance(target, PurePath):
                target = self.with_segments(target)
            try:
                os.replace(self, target)
            except OSError:
                self.copy(target)
                if self.is_dir():
                    __module_shutil.rmtree(str(self))
                else:
                    self.unlink()
            return target
        def move_into(self, target_dir):
            if not self.name:
                raise ValueError("%r has an empty name" % (self,))
            if not isinstance(target_dir, PurePath):
                target_dir = self.with_segments(target_dir)
            return self.move(target_dir / self.name)
        def as_uri(self):
            return self._uri("relative paths can't be expressed as file URIs")
        @classmethod
        def from_uri(cls, uri):
            if not uri.startswith("file:"):
                raise ValueError("URI does not start with 'file:': %r" % (uri,))
            rest = uri[5:]
            if rest[:2] == "//":
                authority, slash, rest = rest[2:].partition("/")
                rest = slash + rest
                if authority not in ("", "localhost"):
                    rest = "//" + authority + rest
            if os.name == "nt" and len(rest) >= 3 and rest[0] == "/" and rest[2] in ":|":
                rest = rest[1] + ":" + rest[3:]
            path = cls(urlparse.unquote(rest))
            if not path.is_absolute():
                raise ValueError("URI is not absolute: %r" % (uri,))
            return path
    class PosixPath(Path, PurePosixPath):
        def __new__(cls, *args, **kwargs):
            if os.name == "nt":
                raise UnsupportedOperation("cannot instantiate %r on your system" % cls.__name__)
            return object.__new__(cls)
    class WindowsPath(Path, PureWindowsPath):
        def __new__(cls, *args, **kwargs):
            if os.name != "nt":
                raise UnsupportedOperation("cannot instantiate %r on your system" % cls.__name__)
            return object.__new__(cls)
    for kind in (PurePath, PurePosixPath, PureWindowsPath, Path, PosixPath, WindowsPath):
        kind.__module__ = "pathlib"
    return __pymodule__("pathlib", PurePath=PurePath, PurePosixPath=PurePosixPath, PureWindowsPath=PureWindowsPath, Path=Path, PosixPath=PosixPath, WindowsPath=WindowsPath, UnsupportedOperation=UnsupportedOperation)

__module_pathlib = __load_pathlib()
)py";

const char* const script::py_shutil_source = R"py(
def __load_shutil():
    os = __module_os
    fnmatch = __module_fnmatch
    class Error(OSError):
        pass
    class SameFileError(Error):
        pass
    class SpecialFileError(OSError):
        pass
    class ReadError(OSError):
        pass
    class RegistryError(Exception):
        pass
    for kind in (Error, SameFileError, SpecialFileError, ReadError, RegistryError):
        kind.__module__ = "shutil"
    COPY_BUFSIZE = 1024 * 1024 if os.name == "nt" else 64 * 1024
    def copyfileobj(fsrc, fdst, length=0):
        if not length:
            length = COPY_BUFSIZE
        while True:
            buffer = fsrc.read(length)
            if not buffer:
                break
            fdst.write(buffer)
    def _samefile(src, dst):
        try:
            return os.path.samefile(src, dst)
        except OSError:
            return False
    def copyfile(src, dst, *, follow_symlinks=True):
        if _samefile(src, dst):
            raise SameFileError("%r and %r are the same file" % (src, dst))
        if os.path.isdir(src):
            raise IsADirectoryError(21, "Is a directory", os.fspath(src))
        with open(src, "rb") as source, open(dst, "wb") as target:
            copyfileobj(source, target)
        return dst
    def copymode(src, dst, *, follow_symlinks=True):
        os.stat(src)
    def copystat(src, dst, *, follow_symlinks=True):
        os.stat(src)
    def copy(src, dst, *, follow_symlinks=True):
        if os.path.isdir(dst):
            dst = os.path.join(dst, os.path.basename(src))
        copyfile(src, dst, follow_symlinks=follow_symlinks)
        copymode(src, dst, follow_symlinks=follow_symlinks)
        return dst
    def copy2(src, dst, *, follow_symlinks=True):
        if os.path.isdir(dst):
            dst = os.path.join(dst, os.path.basename(src))
        copyfile(src, dst, follow_symlinks=follow_symlinks)
        copystat(src, dst, follow_symlinks=follow_symlinks)
        return dst
    def ignore_patterns(*patterns):
        def _ignore_patterns(path, names):
            ignored = []
            for pattern in patterns:
                ignored.extend(fnmatch.filter(names, pattern))
            return set(ignored)
        return _ignore_patterns
    def copytree(src, dst, symlinks=False, ignore=None, copy_function=copy2, ignore_dangling_symlinks=False, dirs_exist_ok=False):
        names = os.listdir(src)
        ignored = ignore(os.fspath(src), names) if ignore is not None else set()
        os.makedirs(dst, exist_ok=dirs_exist_ok)
        errors = []
        for name in names:
            if name in ignored:
                continue
            srcname = os.path.join(src, name)
            dstname = os.path.join(dst, name)
            try:
                if os.path.isdir(srcname):
                    copytree(srcname, dstname, symlinks, ignore, copy_function, ignore_dangling_symlinks, dirs_exist_ok)
                else:
                    copy_function(srcname, dstname)
            except Error as error:
                errors.extend(error.args[0])
            except OSError as why:
                errors.append((srcname, dstname, str(why)))
        if errors:
            raise Error(errors)
        return dst
    def _rmtree(path, onexc):
        try:
            names = os.listdir(path)
        except OSError as error:
            onexc(os.listdir, path, error)
            names = []
        for name in names:
            child = os.path.join(path, name)
            if os.path.isdir(child) and not os.path.islink(child):
                _rmtree(child, onexc)
            else:
                try:
                    os.unlink(child)
                except FileNotFoundError:
                    pass
                except OSError as error:
                    onexc(os.unlink, child, error)
        try:
            os.rmdir(path)
        except FileNotFoundError:
            pass
        except OSError as error:
            onexc(os.rmdir, path, error)
    def rmtree(path, ignore_errors=False, onerror=None, *, onexc=None, dir_fd=None):
        if ignore_errors:
            def onexc(*args):
                pass
        elif onerror is not None and onexc is None:
            def onexc(function, failed, error):
                onerror(function, failed, (type(error), error, error.__traceback__))
        elif onexc is None:
            def onexc(function, failed, error):
                raise error
        path = os.fspath(path)
        if os.path.islink(path):
            try:
                raise OSError("Cannot call rmtree on a symbolic link")
            except OSError as error:
                onexc(os.path.islink, path, error)
                return
        if not os.path.exists(path):
            try:
                os.listdir(path)
            except OSError as error:
                onexc(os.lstat, path, error)
            return
        _rmtree(path, onexc)
    rmtree.avoids_symlink_attacks = False
    def _destinsrc(src, dst):
        src = os.path.abspath(src)
        dst = os.path.abspath(dst)
        if not src.endswith(os.path.sep):
            src += os.path.sep
        if not dst.endswith(os.path.sep):
            dst += os.path.sep
        return dst.startswith(src)
    def move(src, dst, copy_function=copy2):
        real_dst = dst
        if os.path.isdir(dst):
            if _samefile(src, dst) and not os.path.islink(src):
                os.rename(src, dst)
                return
            real_dst = os.path.join(dst, os.path.basename(os.fspath(src).rstrip("/\\")))
            if os.path.exists(real_dst):
                raise Error("Destination path '%s' already exists" % real_dst)
        try:
            os.rename(src, real_dst)
        except OSError:
            if os.path.isdir(src):
                if _destinsrc(src, dst):
                    raise Error("Cannot move a directory '%s' into itself '%s'." % (src, dst))
                copytree(src, real_dst, copy_function=copy_function, symlinks=True)
                rmtree(src)
            else:
                copy_function(src, real_dst)
                os.unlink(src)
        return real_dst
    def which(cmd, mode=1 | 0, path=None):
        cmd = os.fspath(cmd)
        folder, name = os.path.split(cmd)
        if folder:
            paths = [folder]
        else:
            if path is None:
                path = os.environ.get("PATH", None)
                if path is None:
                    path = os.defpath
            if not path:
                return None
            paths = os.fspath(path).split(os.pathsep)
            if os.name == "nt" and os.curdir not in paths:
                paths.insert(0, os.curdir)
        if os.name == "nt":
            pathext = [ext for ext in (os.environ.get("PATHEXT") or ".COM;.EXE;.BAT;.CMD;.VBS;.JS;.WS;.MSC").split(os.pathsep) if ext]
            if any(name.lower().endswith(ext.lower()) for ext in pathext):
                files = [name]
            else:
                files = [name + ext for ext in pathext]
        else:
            files = [name]
        seen = set()
        for each in paths:
            normal = os.path.normcase(each)
            if normal in seen:
                continue
            seen.add(normal)
            for one in files:
                full = os.path.join(each, one)
                if os.path.exists(full) and not os.path.isdir(full):
                    return full
        return None
    def get_terminal_size(fallback=(80, 24)):
        try:
            columns = int(os.environ["COLUMNS"])
        except (KeyError, ValueError):
            columns = 0
        try:
            lines = int(os.environ["LINES"])
        except (KeyError, ValueError):
            lines = 0
        if columns <= 0 or lines <= 0:
            try:
                size = os.get_terminal_size(1)
            except (AttributeError, ValueError, OSError):
                size = os.terminal_size(fallback)
            if columns <= 0:
                columns = size.columns or fallback[0]
            if lines <= 0:
                lines = size.lines or fallback[1]
        return os.terminal_size((columns, lines))
    return __pymodule__("shutil", Error=Error, SameFileError=SameFileError, SpecialFileError=SpecialFileError, ReadError=ReadError, RegistryError=RegistryError, COPY_BUFSIZE=COPY_BUFSIZE, copyfileobj=copyfileobj, copyfile=copyfile, copymode=copymode, copystat=copystat, copy=copy, copy2=copy2, ignore_patterns=ignore_patterns, copytree=copytree, rmtree=rmtree, move=move, which=which, get_terminal_size=get_terminal_size)

__module_shutil = __load_shutil()
)py";

const char* const script::py_tempfile_source = R"py(
def __load_tempfile():
    os = __module_os
    random = __module_random
    shutil = __module_shutil
    TMP_MAX = 10000
    template = "tmp"
    _letters = "abcdefghijklmnopqrstuvwxyz0123456789_"
    _source = random.SystemRandom()
    def _name():
        return "".join(_source.choice(_letters) for _ in range(8))
    def _candidates():
        found = []
        for variable in ("TMPDIR", "TEMP", "TMP"):
            value = os.getenv(variable)
            if value:
                found.append(value)
        if os.name == "nt":
            found.extend([os.path.expanduser("~\\AppData\\Local\\Temp"), os.path.expandvars("%SYSTEMROOT%\\Temp"), "c:\\temp", "c:\\tmp", "\\temp", "\\tmp"])
        else:
            found.extend(["/tmp", "/var/tmp", "/usr/tmp"])
        try:
            found.append(os.getcwd())
        except OSError:
            found.append(os.curdir)
        return found
    def _gettempdir():
        chosen = __module_tempfile.tempdir
        if chosen is None:
            for each in _candidates():
                if os.path.isdir(each):
                    chosen = os.path.abspath(each)
                    break
            else:
                raise FileNotFoundError(2, "No usable temporary directory found in %s" % _candidates())
            __module_tempfile.tempdir = chosen
        return chosen
    def gettempdir():
        return _gettempdir()
    def gettempdirb():
        return os.fsencode(_gettempdir())
    def gettempprefix():
        return template
    def gettempprefixb():
        return os.fsencode(template)
    def _params(suffix, prefix, dir):
        return ("" if suffix is None else suffix), (template if prefix is None else prefix), (_gettempdir() if dir is None else os.fspath(dir))
    def mkdtemp(suffix=None, prefix=None, dir=None):
        suffix, prefix, dir = _params(suffix, prefix, dir)
        for _ in range(TMP_MAX):
            path = os.path.join(dir, prefix + _name() + suffix)
            if os.path.exists(path):
                continue
            os.mkdir(path, 0o700)
            return os.path.abspath(path)
        raise FileExistsError(17, "No usable temporary directory name found")
    def mkstemp(suffix=None, prefix=None, dir=None, text=False):
        suffix, prefix, dir = _params(suffix, prefix, dir)
        for _ in range(TMP_MAX):
            path = os.path.join(dir, prefix + _name() + suffix)
            try:
                fd = os.open(path, os.O_RDWR | os.O_CREAT | os.O_EXCL, 0o600)
            except FileExistsError:
                continue
            return fd, os.path.abspath(path)
        raise FileExistsError(17, "No usable temporary file name found")
    def mktemp(suffix="", prefix=template, dir=None):
        if dir is None:
            dir = _gettempdir()
        for _ in range(TMP_MAX):
            path = os.path.join(dir, prefix + _name() + suffix)
            if not os.path.exists(path):
                return path
        raise FileExistsError(17, "No usable temporary filename found")
    class _TemporaryFileWrapper:
        def __init__(self, file, name, delete=True, delete_on_close=True):
            self.file = file
            self.name = name
            self.delete = delete
            self._delete_on_close = delete_on_close
            self._removed = False
        def _cleanup(self):
            if self.delete and not self._removed:
                self._removed = True
                try:
                    os.unlink(self.name)
                except FileNotFoundError:
                    pass
        def close(self):
            self.file.close()
            if self._delete_on_close:
                self._cleanup()
        @property
        def closed(self):
            return self.file.closed
        @property
        def mode(self):
            return self.file.mode
        def __enter__(self):
            return self
        def __exit__(self, kind, error, trace):
            self.file.close()
            self._cleanup()
            return False
        def __iter__(self):
            return iter(self.file)
        def read(self, *args):
            return self.file.read(*args)
        def readline(self, *args):
            return self.file.readline(*args)
        def write(self, data):
            return self.file.write(data)
        def writelines(self, lines):
            return self.file.writelines(lines)
        def seek(self, *args):
            return self.file.seek(*args)
        def tell(self):
            return self.file.tell()
        def flush(self):
            return self.file.flush()
    def NamedTemporaryFile(mode="w+b", buffering=-1, encoding=None, newline=None, suffix=None, prefix=None, dir=None, delete=True, *, errors=None, delete_on_close=True):
        fd, path = mkstemp(suffix, prefix, dir, "b" not in mode)
        os.close(fd)
        handle = open(path, mode.replace("x", "w"), buffering, encoding, errors, newline)
        return _TemporaryFileWrapper(handle, path, delete, delete_on_close)
    def TemporaryFile(mode="w+b", buffering=-1, encoding=None, newline=None, suffix=None, prefix=None, dir=None, *, errors=None):
        return NamedTemporaryFile(mode, buffering, encoding, newline, suffix, prefix, dir, True, errors=errors)
    class SpooledTemporaryFile:
        def __init__(self, max_size=0, mode="w+b", buffering=-1, encoding=None, newline=None, suffix=None, prefix=None, dir=None, *, errors=None):
            self._file = __module_io.BytesIO() if "b" in mode else __module_io.StringIO(newline="\n")
            self._max_size = max_size
            self._rolled = False
            self._settings = (mode, buffering, encoding, newline, suffix, prefix, dir, errors)
        def rollover(self):
            if self._rolled:
                return
            mode, buffering, encoding, newline, suffix, prefix, dir, errors = self._settings
            data = self._file.getvalue()
            at = self._file.tell()
            self._file = NamedTemporaryFile(mode, buffering, encoding, newline, suffix, prefix, dir, True, errors=errors)
            self._file.write(data)
            self._file.seek(at)
            self._rolled = True
        def _check(self):
            if self._max_size and not self._rolled and self._file.tell() > self._max_size:
                self.rollover()
        def write(self, data):
            made = self._file.write(data)
            self._check()
            return made
        def writelines(self, lines):
            for line in lines:
                self.write(line)
        def read(self, *args):
            return self._file.read(*args)
        def readline(self, *args):
            return self._file.readline(*args)
        def seek(self, *args):
            return self._file.seek(*args)
        def tell(self):
            return self._file.tell()
        def flush(self):
            return self._file.flush()
        def close(self):
            self._file.close()
        @property
        def closed(self):
            return self._file.closed
        @property
        def name(self):
            return self._file.name if self._rolled else None
        def __enter__(self):
            return self
        def __exit__(self, *rest):
            self._file.close()
            return False
        def __iter__(self):
            return iter(self._file)
    class TemporaryDirectory:
        def __init__(self, suffix=None, prefix=None, dir=None, ignore_cleanup_errors=False, *, delete=True):
            self.name = mkdtemp(suffix, prefix, dir)
            self._ignore = ignore_cleanup_errors
            self._delete = delete
            self._done = False
        def __repr__(self):
            return "<%s %r>" % (type(self).__name__, self.name)
        def __enter__(self):
            return self.name
        def cleanup(self):
            if not self._done and os.path.exists(self.name):
                self._done = True
                shutil.rmtree(self.name, ignore_errors=self._ignore)
        def __exit__(self, kind, error, trace):
            if self._delete:
                self.cleanup()
            return False
    for kind in (SpooledTemporaryFile, TemporaryDirectory):
        kind.__module__ = "tempfile"
    return __pymodule__("tempfile", TMP_MAX=TMP_MAX, template=template, tempdir=None, gettempdir=gettempdir, gettempdirb=gettempdirb, gettempprefix=gettempprefix, gettempprefixb=gettempprefixb, mkdtemp=mkdtemp, mkstemp=mkstemp, mktemp=mktemp, NamedTemporaryFile=NamedTemporaryFile, TemporaryFile=TemporaryFile, SpooledTemporaryFile=SpooledTemporaryFile, TemporaryDirectory=TemporaryDirectory)

__module_tempfile = __load_tempfile()
)py";