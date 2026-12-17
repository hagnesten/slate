#include "script/py_modules/py_platform/py_platform.h"

const char* const script::py_posixpath_source = R"py(
def __load_posixpath():
    sep = "/"
    altsep = None
    def _text(p):
        if isinstance(p, str):
            return p
        if hasattr(p, "__fspath__"):
            return p.__fspath__()
        raise TypeError("expected str, bytes or os.PathLike object, not " + type(p).__name__)
    def normcase(s):
        return _text(s)
    def isabs(s):
        return _text(s).startswith("/")
    def join(a, *p):
        path = _text(a)
        for b in p:
            b = _text(b)
            if b.startswith("/"):
                path = b
            elif not path or path.endswith("/"):
                path += b
            else:
                path += "/" + b
        return path
    def split(p):
        p = _text(p)
        i = p.rfind("/") + 1
        head, tail = p[:i], p[i:]
        if head and head != "/" * len(head):
            head = head.rstrip("/")
        return head, tail
    def splitext(p):
        p = _text(p)
        cut = p.rfind("/")
        dot = p.rfind(".")
        if dot > cut:
            start = cut + 1
            while start < dot:
                if p[start] != ".":
                    return p[:dot], p[dot:]
                start += 1
        return p, ""
    def splitdrive(p):
        return p[:0], _text(p)
    def splitroot(p):
        p = _text(p)
        if not p.startswith("/"):
            return "", "", p
        if not p.startswith("//") or p.startswith("///"):
            return "", "/", p.lstrip("/")
        return "", "//", p[2:]
    def basename(p):
        return split(p)[1]
    def dirname(p):
        return split(p)[0]
    def normpath(path):
        path = _text(path)
        if not path:
            return "."
        initial = 1 if path.startswith("/") else 0
        if initial and path.startswith("//") and not path.startswith("///"):
            initial = 2
        parts = []
        for comp in path.split("/"):
            if comp in ("", "."):
                continue
            if comp != ".." or (not initial and not parts) or (parts and parts[-1] == ".."):
                parts.append(comp)
            elif parts:
                parts.pop()
        path = "/".join(parts)
        if initial:
            path = "/" * initial + path
        return path or "."
    def abspath(path):
        path = _text(path)
        if not isabs(path):
            path = join(__system__(0), path)
        return normpath(path)
    def realpath(path, *, strict=False):
        return abspath(path)
    def relpath(path, start=None):
        if not path:
            raise ValueError("no path specified")
        start = "." if start is None else start
        start_list = [x for x in abspath(start).split("/") if x]
        path_list = [x for x in abspath(path).split("/") if x]
        i = len(commonprefix([start_list, path_list]))
        rel = [".."] * (len(start_list) - i) + path_list[i:]
        return join(*rel) if rel else "."
    def commonprefix(m):
        if not m:
            return ""
        s1 = min(m)
        s2 = max(m)
        for i, c in enumerate(s1):
            if c != s2[i]:
                return s1[:i]
        return s1
    def commonpath(paths):
        paths = [_text(p) for p in paths]
        if not paths:
            raise ValueError("commonpath() arg is an empty sequence")
        absolute = {p.startswith("/") for p in paths}
        if len(absolute) > 1:
            raise ValueError("Can't mix absolute and relative paths")
        split_paths = [[c for c in p.split("/") if c and c != "."] for p in paths]
        common = commonprefix(split_paths)
        prefix = "/" if paths[0].startswith("/") else ""
        return prefix + "/".join(common)
    def expanduser(path):
        path = _text(path)
        if not path.startswith("~"):
            return path
        cut = path.find("/", 1)
        cut = len(path) if cut < 0 else cut
        if cut != 1:
            return path
        home = __system__(9).get("HOME")
        if home is None:
            return path
        home = home.rstrip("/")
        return (home + path[cut:]) or "/"
    def expandvars(path):
        path = _text(path)
        if "$" not in path:
            return path
        names = __system__(9)
        out = ""
        i = 0
        while i < len(path):
            c = path[i]
            if c == "$" and i + 1 < len(path):
                if path[i + 1] == "{":
                    end = path.find("}", i + 2)
                    if end > 0:
                        name = path[i + 2:end]
                        out += names[name] if name in names else path[i:end + 1]
                        i = end + 1
                        continue
                else:
                    end = i + 1
                    while end < len(path) and (path[end].isalnum() or path[end] == "_"):
                        end += 1
                    name = path[i + 1:end]
                    if name:
                        out += names[name] if name in names else path[i:end]
                        i = end
                        continue
            out += c
            i += 1
        return out
    def _stat(path, follow=True):
        try:
            return __system__(3, _text(path), follow)
        except (OSError, ValueError):
            return None
    def exists(path):
        return _stat(path) is not None
    def lexists(path):
        return _stat(path, False) is not None
    def isdir(path):
        made = _stat(path)
        return made is not None and (made[0] & 0o170000) == 0o040000
    def isfile(path):
        made = _stat(path)
        return made is not None and (made[0] & 0o170000) == 0o100000
    def islink(path):
        made = _stat(path, False)
        return made is not None and (made[0] & 0o170000) == 0o120000
    def ismount(path):
        return abspath(path) == "/"
    def getsize(path):
        return __system__(3, _text(path), True)[4]
    def getatime(path):
        return __system__(3, _text(path), True)[5] / 1e9
    def getmtime(path):
        return __system__(3, _text(path), True)[6] / 1e9
    def getctime(path):
        return __system__(3, _text(path), True)[7] / 1e9
    def samefile(a, b):
        return abspath(a) == abspath(b)
    return __pymodule__("posixpath", sep=sep, altsep=altsep, curdir=".", pardir="..", extsep=".", pathsep=":", defpath="/bin:/usr/bin", devnull="/dev/null", normcase=normcase, isabs=isabs, join=join, split=split, splitext=splitext, splitdrive=splitdrive, splitroot=splitroot, basename=basename, dirname=dirname, normpath=normpath, abspath=abspath, realpath=realpath, relpath=relpath, commonprefix=commonprefix, commonpath=commonpath, expanduser=expanduser, expandvars=expandvars, exists=exists, lexists=lexists, isdir=isdir, isfile=isfile, islink=islink, ismount=ismount, getsize=getsize, getatime=getatime, getmtime=getmtime, getctime=getctime, samefile=samefile)

__module_posixpath = __load_posixpath()
)py";

const char* const script::py_ntpath_source = R"py(
def __load_ntpath():
    import posixpath as _posix
    def _text(p):
        if isinstance(p, str):
            return p
        if hasattr(p, "__fspath__"):
            return p.__fspath__()
        raise TypeError("expected str, bytes or os.PathLike object, not " + type(p).__name__)
    def normcase(s):
        return _text(s).replace("/", "\\").lower()
    def splitroot(p):
        p = _text(p)
        normp = p.replace("/", "\\")
        if normp[:1] == "\\":
            if normp[1:2] == "\\":
                start = 8 if normp[:8].upper() == "\\\\?\\UNC\\" else 2
                index = normp.find("\\", start)
                if index == -1:
                    return p, "", ""
                index2 = normp.find("\\", index + 1)
                if index2 == -1:
                    return p, "", ""
                return p[:index2], p[index2:index2 + 1], p[index2 + 1:]
            return "", p[:1], p[1:]
        if normp[1:2] == ":":
            if normp[2:3] == "\\":
                return p[:2], p[2:3], p[3:]
            return p[:2], "", p[2:]
        return "", "", p
    def splitdrive(p):
        drive, root, tail = splitroot(p)
        return drive, root + tail
    def isabs(s):
        s = _text(s)[:3].replace("/", "\\")
        return s.startswith("\\\\") or s.startswith(":\\", 1)
    def relpath(path, start=None):
        path = _text(path)
        if not path:
            raise ValueError("no path specified")
        start = "." if start is None else _text(start)
        start_drive, _, start_rest = splitroot(abspath(normpath(start)))
        path_drive, _, path_rest = splitroot(abspath(normpath(path)))
        if normcase(start_drive) != normcase(path_drive):
            raise ValueError("path is on mount %r, start on mount %r" % (path_drive, start_drive))
        start_list = start_rest.split("\\") if start_rest else []
        path_list = path_rest.split("\\") if path_rest else []
        same = 0
        for first, second in zip(start_list, path_list):
            if normcase(first) != normcase(second):
                break
            same += 1
        made = [".."] * (len(start_list) - same) + path_list[same:]
        return "\\".join(made) if made else "."
    def commonpath(paths):
        paths = [_text(each) for each in paths]
        if not paths:
            raise ValueError("commonpath() arg is an empty sequence")
        split_paths = [splitroot(each.replace("/", "\\").lower()) for each in paths]
        drive, root, tail = splitroot(paths[0].replace("/", "\\"))
        if len(set(each[1] for each in split_paths)) != 1:
            raise ValueError("Can't mix absolute and relative paths")
        if len(set(each[0] for each in split_paths)) != 1:
            raise ValueError("Paths don't have the same drive")
        lists = [[part for part in each[2].split("\\") if part and part != "."] for each in split_paths]
        common = [part for part in tail.split("\\") if part and part != "."]
        low = min(lists)
        high = max(lists)
        for index, part in enumerate(low):
            if part != high[index]:
                common = common[:index]
                break
        else:
            common = common[:len(low)]
        return drive + root + "\\".join(common)
    def ismount(path):
        drive, root, rest = splitroot(abspath(_text(path)))
        return bool(drive) and bool(root) and not rest
    _reserved_chars = frozenset([chr(code) for code in range(32)] + ['"', "*", ":", "<", ">", "?", "|", "/", "\\"])
    _reserved_names = frozenset(["CON", "PRN", "AUX", "NUL", "CONIN$", "CONOUT$"] + [kind + digit for kind in ("COM", "LPT") for digit in "123456789" + chr(0xb9) + chr(0xb2) + chr(0xb3)])
    def _isreservedname(name):
        if name[-1:] in (".", " "):
            return name not in (".", "..")
        if _reserved_chars.intersection(name):
            return True
        return name.partition(".")[0].rstrip(" ").upper() in _reserved_names
    def isreserved(path):
        path = splitroot(_text(path))[2].replace("/", "\\")
        return any(_isreservedname(name) for name in reversed(path.split("\\")))
    def _variable(name):
        found = __system__(9)
        if name in found:
            return found[name]
        for key in found:
            if key.upper() == name.upper():
                return found[key]
        raise KeyError(name)
    def expanduser(path):
        path = _text(path)
        if not path.startswith("~"):
            return path
        index = 1
        while index < len(path) and path[index] not in "\\/":
            index += 1
        try:
            home = _variable("USERPROFILE")
        except KeyError:
            try:
                home = join(_variable("HOMEDRIVE") if "HOMEDRIVE" in [key.upper() for key in __system__(9)] else "", _variable("HOMEPATH"))
            except KeyError:
                return path
        if index != 1:
            wanted = path[1:index]
            try:
                current = _variable("USERNAME")
            except KeyError:
                current = None
            if wanted != current:
                if current != basename(home):
                    return path
                home = join(dirname(home), wanted)
        return home + path[index:]
    def expandvars(path):
        path = _text(path)
        if "$" not in path and "%" not in path:
            return path
        varchars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-"
        made = ""
        index = 0
        size = len(path)
        while index < size:
            letter = path[index:index + 1]
            if letter == "'":
                path = path[index + 1:]
                size = len(path)
                found = path.find(letter)
                if found >= 0:
                    index = found
                    made += letter + path[:index + 1]
                else:
                    made += letter + path
                    index = size - 1
            elif letter == "%":
                if path[index + 1:index + 2] == "%":
                    made += letter
                    index += 1
                else:
                    path = path[index + 1:]
                    size = len(path)
                    found = path.find("%")
                    if found < 0:
                        made += "%" + path
                        index = size - 1
                    else:
                        index = found
                        name = path[:index]
                        try:
                            made += _variable(name)
                        except KeyError:
                            made += "%" + name + "%"
            elif letter == "$":
                if path[index + 1:index + 2] == "$":
                    made += letter
                    index += 1
                elif path[index + 1:index + 2] == "{":
                    path = path[index + 2:]
                    size = len(path)
                    found = path.find("}")
                    if found < 0:
                        made += "${" + path
                        index = size - 1
                    else:
                        index = found
                        name = path[:index]
                        try:
                            made += _variable(name)
                        except KeyError:
                            made += "${" + name + "}"
                else:
                    name = ""
                    index += 1
                    letter = path[index:index + 1]
                    while letter and letter in varchars:
                        name += letter
                        index += 1
                        letter = path[index:index + 1]
                    try:
                        made += _variable(name)
                    except KeyError:
                        made += "$" + name
                    if letter:
                        index -= 1
            else:
                made += letter
            index += 1
        return made
    def join(path, *paths):
        path = _text(path)
        result_drive, result_path = splitdrive(path)
        for p in paths:
            p = _text(p)
            p_drive, p_path = splitdrive(p)
            if p_path and p_path[0] in "\\/":
                if p_drive or not result_drive:
                    result_drive = p_drive
                result_path = p_path
                continue
            elif p_drive and p_drive != result_drive:
                if p_drive.lower() != result_drive.lower():
                    result_drive = p_drive
                    result_path = p_path
                    continue
                result_drive = p_drive
            if result_path and result_path[-1] not in "\\/":
                result_path = result_path + "\\"
            result_path = result_path + p_path
        if result_path and result_path[0] not in "\\/" and result_drive and result_drive[-1:] != ":":
            return result_drive + "\\" + result_path
        return result_drive + result_path
    def split(p):
        p = _text(p)
        d, p = splitdrive(p)
        i = len(p)
        while i and p[i - 1] not in "/\\":
            i -= 1
        head, tail = p[:i], p[i:]
        stripped = head.rstrip("/\\")
        return d + (stripped or head), tail
    def splitext(p):
        p = _text(p)
        cut = max(p.rfind("/"), p.rfind("\\"))
        dot = p.rfind(".")
        if dot > cut:
            start = cut + 1
            while start < dot:
                if p[start] != ".":
                    return p[:dot], p[dot:]
                start += 1
        return p, ""
    def basename(p):
        return split(p)[1]
    def dirname(p):
        return split(p)[0]
    def normpath(path):
        path = _text(path).replace("/", "\\")
        prefix, path = splitdrive(path)
        if path.startswith("\\"):
            prefix += "\\"
            path = path.lstrip("\\")
        comps = path.split("\\")
        i = 0
        while i < len(comps):
            if not comps[i] or comps[i] == ".":
                del comps[i]
            elif comps[i] == "..":
                if i > 0 and comps[i - 1] != "..":
                    del comps[i - 1:i + 1]
                    i -= 1
                elif i == 0 and prefix.endswith("\\"):
                    del comps[i]
                else:
                    i += 1
            else:
                i += 1
        if not prefix and not comps:
            comps.append(".")
        return prefix + "\\".join(comps)
    def abspath(path):
        path = _text(path)
        if not isabs(path):
            path = join(__system__(0), path)
        return normpath(path)
    return __pymodule__("ntpath", sep="\\", altsep="/", curdir=".", pardir="..", extsep=".", pathsep=";", defpath=".;C:\\bin", devnull="nul", normcase=normcase, splitdrive=splitdrive, splitroot=splitroot, isabs=isabs, join=join, split=split, splitext=splitext, basename=basename, dirname=dirname, normpath=normpath, abspath=abspath, realpath=abspath, relpath=relpath, commonpath=commonpath, ismount=ismount, isreserved=isreserved, commonprefix=_posix.commonprefix, expanduser=expanduser, expandvars=expandvars, exists=_posix.exists, lexists=_posix.lexists, isdir=_posix.isdir, isfile=_posix.isfile, islink=_posix.islink, getsize=_posix.getsize, getatime=_posix.getatime, getmtime=_posix.getmtime, getctime=_posix.getctime, samefile=_posix.samefile)

__module_ntpath = __load_ntpath()
)py";

const char* const script::py_os_source = R"py(
def __load_os():
    import posixpath, ntpath
    windows = __system__(16) == "win32"
    path = ntpath if windows else posixpath
    class stat_result:
        def __init__(self, raw):
            self.st_mode, self.st_ino, self.st_dev, self.st_nlink, self.st_size, self.st_atime_ns, self.st_mtime_ns, self.st_ctime_ns = raw
            self.st_uid = 0
            self.st_gid = 0
            self.st_atime = self.st_atime_ns / 1e9
            self.st_mtime = self.st_mtime_ns / 1e9
            self.st_ctime = self.st_ctime_ns / 1e9
        def __getitem__(self, index):
            return (self.st_mode, self.st_ino, self.st_dev, self.st_nlink, self.st_uid, self.st_gid, self.st_size, int(self.st_atime), int(self.st_mtime), int(self.st_ctime))[index]
        def __repr__(self):
            return "os.stat_result(st_mode=" + str(self.st_mode) + ", st_ino=" + str(self.st_ino) + ", st_dev=" + str(self.st_dev) + ", st_nlink=" + str(self.st_nlink) + ", st_uid=0, st_gid=0, st_size=" + str(self.st_size) + ", st_atime=" + str(int(self.st_atime)) + ", st_mtime=" + str(int(self.st_mtime)) + ", st_ctime=" + str(int(self.st_ctime)) + ")"
    class DirEntry:
        def __init__(self, folder, name):
            self.name = name
            self.path = path.join(folder, name)
        def is_dir(self, *, follow_symlinks=True):
            return path.isdir(self.path)
        def is_file(self, *, follow_symlinks=True):
            return path.isfile(self.path)
        def is_symlink(self):
            return path.islink(self.path)
        def stat(self, *, follow_symlinks=True):
            return stat_result(__system__(3, self.path, follow_symlinks))
        def __fspath__(self):
            return self.path
        def __repr__(self):
            return "<DirEntry " + repr(self.name) + ">"
    class _Scan:
        def __init__(self, folder):
            self._items = [DirEntry(folder, name) for name in __system__(2, folder)]
        def __iter__(self):
            return iter(self._items)
        def __enter__(self):
            return self
        def __exit__(self, *rest):
            return False
        def close(self):
            pass
    def fspath(p):
        if isinstance(p, (str, bytes)):
            return p
        if hasattr(p, "__fspath__"):
            return p.__fspath__()
        raise TypeError("expected str, bytes or os.PathLike object, not " + type(p).__name__)
    def getcwd():
        return __system__(0)
    def chdir(p):
        __system__(1, fspath(p))
    def listdir(p="."):
        return __system__(2, fspath(p))
    def scandir(p="."):
        return _Scan(fspath(p))
    def stat(p, *, follow_symlinks=True):
        return stat_result(__system__(3, fspath(p), follow_symlinks))
    def lstat(p):
        return stat(p, follow_symlinks=False)
    def mkdir(p, mode=0o777, *, exist_ok=False):
        __system__(4, fspath(p))
    def makedirs(name, mode=0o777, exist_ok=False):
        name = fspath(name)
        head, tail = path.split(name)
        if not tail:
            head, tail = path.split(head)
        if head and tail and not path.exists(head):
            try:
                makedirs(head, exist_ok=exist_ok)
            except FileExistsError:
                pass
        try:
            __system__(4, name)
        except OSError:
            if not exist_ok or not path.isdir(name):
                raise
    def rmdir(p):
        __system__(5, fspath(p))
    def removedirs(name):
        rmdir(name)
        head, tail = path.split(name)
        if not tail:
            head, tail = path.split(head)
        while head and tail:
            try:
                rmdir(head)
            except OSError:
                break
            head, tail = path.split(head)
    def remove(p):
        __system__(6, fspath(p))
    def rename(a, b):
        __system__(7, fspath(a), fspath(b), not windows)
    def replace(a, b):
        __system__(7, fspath(a), fspath(b), True)
    def walk(top, topdown=True, onerror=None, followlinks=False):
        top = fspath(top)
        try:
            names = __system__(2, top)
        except OSError as error:
            if onerror is not None:
                onerror(error)
            return
        dirs = []
        files = []
        for name in names:
            (dirs if path.isdir(path.join(top, name)) else files).append(name)
        if topdown:
            yield top, dirs, files
            for name in dirs:
                yield from walk(path.join(top, name), topdown, onerror, followlinks)
        else:
            for name in dirs:
                yield from walk(path.join(top, name), topdown, onerror, followlinks)
            yield top, dirs, files
    environ = __system__(9)
    def getenv(key, default=None):
        return environ.get(key, default)
    def putenv(key, value):
        environ[key] = value
    def unsetenv(key):
        environ.pop(key, None)
    def getpid():
        return __system__(8)
    def urandom(size):
        return __system__(14, size)
    def cpu_count():
        return __system__(15)
    def fsencode(name):
        return fspath(name).encode("utf-8") if isinstance(fspath(name), str) else name
    def fsdecode(name):
        name = fspath(name)
        return name.decode("utf-8") if isinstance(name, bytes) else name
    def access(p, mode):
        return path.exists(p)
    O_RDONLY = 0
    O_WRONLY = 1
    O_RDWR = 2
    O_APPEND = 8 if windows else 1024
    O_CREAT = 256 if windows else 64
    O_EXCL = 1024 if windows else 128
    O_TRUNC = 512
    _fd_next = [3]
    def _open_fd(file, flags, mode=0o777, *, dir_fd=None):
        name = fspath(file)
        exists = path.exists(name)
        if flags & O_CREAT and flags & O_EXCL and exists:
            raise FileExistsError(17, "File exists", name)
        if not exists and not flags & O_CREAT:
            raise FileNotFoundError(2, "No such file or directory", name)
        if not exists or flags & O_TRUNC:
            __file_write__(name, b"", False)
        fd = _fd_next[0]
        _fd_next[0] += 1
        __fd_table[fd] = [name, 0, flags]
        return fd
    def _fd_entry(fd):
        if fd not in __fd_table:
            raise OSError(9, "Bad file descriptor")
        return __fd_table[fd]
    def close(fd):
        _fd_entry(fd)
        del __fd_table[fd]
    def write(fd, data):
        entry = _fd_entry(fd)
        if entry[2] & 3 == O_RDONLY:
            raise OSError(9, "Bad file descriptor")
        data = bytes(data)
        __file_write__(entry[0], data, True)
        entry[1] += len(data)
        return len(data)
    def read(fd, n):
        entry = _fd_entry(fd)
        part = __file_read__(entry[0], True)[entry[1]:entry[1] + n]
        entry[1] += len(part)
        return part
    def lseek(fd, position, how):
        entry = _fd_entry(fd)
        size = len(__file_read__(entry[0], True))
        entry[1] = position if how == 0 else entry[1] + position if how == 1 else size + position
        return entry[1]
    def fdopen(fd, mode="r", *args, **kwargs):
        _fd_entry(fd)
        return open(fd, mode, *args, **kwargs)
    class terminal_size(tuple):
        def __new__(cls, sequence):
            return tuple.__new__(cls, tuple(sequence))
        @property
        def columns(self):
            return self[0]
        @property
        def lines(self):
            return self[1]
        def __repr__(self):
            return "os.terminal_size(columns=%d, lines=%d)" % (self[0], self[1])
    def get_terminal_size(fd=1):
        raise OSError(25, "Inappropriate ioctl for device")
    return __pymodule__("os", O_RDONLY=O_RDONLY, O_WRONLY=O_WRONLY, O_RDWR=O_RDWR, O_APPEND=O_APPEND, O_CREAT=O_CREAT, O_EXCL=O_EXCL, O_TRUNC=O_TRUNC, open=_open_fd, close=close, read=read, write=write, lseek=lseek, fdopen=fdopen, terminal_size=terminal_size, get_terminal_size=get_terminal_size, name="nt" if windows else "posix", path=path, sep=path.sep, altsep=path.altsep, curdir=".", pardir="..", extsep=".", pathsep=path.pathsep, linesep="\r\n" if windows else "\n", devnull=path.devnull, defpath=path.defpath, SEEK_SET=0, SEEK_CUR=1, SEEK_END=2, F_OK=0, R_OK=4, W_OK=2, X_OK=1, error=OSError, stat_result=stat_result, DirEntry=DirEntry, fspath=fspath, getcwd=getcwd, chdir=chdir, listdir=listdir, scandir=scandir, stat=stat, lstat=lstat, mkdir=mkdir, makedirs=makedirs, rmdir=rmdir, removedirs=removedirs, remove=remove, unlink=remove, rename=rename, replace=replace, walk=walk, environ=environ, getenv=getenv, putenv=putenv, unsetenv=unsetenv, getpid=getpid, urandom=urandom, cpu_count=cpu_count, fsencode=fsencode, fsdecode=fsdecode, access=access)

__module_os = __load_os()
__module_os_path = __module_os.path
)py";

const char* const script::py_sys_source = R"py(
def __load_sys():
    class _version_info:
        def __init__(self):
            self.major, self.minor, self.micro, self.releaselevel, self.serial = 3, 14, 0, "final", 0
        def __getitem__(self, index):
            return (self.major, self.minor, self.micro, self.releaselevel, self.serial)[index]
        def __iter__(self):
            return iter((self.major, self.minor, self.micro, self.releaselevel, self.serial))
        def __len__(self):
            return 5
        def __lt__(self, other):
            return tuple(self) < tuple(other)
        def __le__(self, other):
            return tuple(self) <= tuple(other)
        def __gt__(self, other):
            return tuple(self) > tuple(other)
        def __ge__(self, other):
            return tuple(self) >= tuple(other)
        def __eq__(self, other):
            return tuple(self) == tuple(other)
        def __repr__(self):
            return "sys.version_info(major=3, minor=14, micro=0, releaselevel='final', serial=0)"
    class _Stream:
        def __init__(self, name):
            self.name = name
        def write(self, text):
            print(text, end="")
            return len(text)
        def flush(self):
            pass
        def isatty(self):
            return False
    class _float_info:
        max = 1.7976931348623157e+308
        min = 2.2250738585072014e-308
        epsilon = 2.220446049250313e-16
        dig = 15
        mant_dig = 53
        max_exp = 1024
        min_exp = -1021
        max_10_exp = 308
        min_10_exp = -307
        radix = 2
        rounds = 1
    def exit(code=None):
        raise SystemExit(code)
    def getrecursionlimit():
        return 1000
    def setrecursionlimit(limit):
        pass
    def intern(text):
        return text
    def getdefaultencoding():
        return "utf-8"
    def getfilesystemencoding():
        return "utf-8"
    def exception():
        return __handled__()
    def exc_info():
        error = __handled__()
        if error is None:
            return (None, None, None)
        return (type(error), error, getattr(error, "__traceback__", None))
    platform = __system__(16)
    return __pymodule__("sys", exception=exception, exc_info=exc_info, platform=platform, version="3.14.0 (Slate)", version_info=_version_info(), hexversion=0x030E00F0, implementation=__pymodule__("implementation", name="slate", cache_tag=None), argv=[""], path=[], modules={}, maxsize=9223372036854775807, maxunicode=1114111, byteorder="little", executable="", prefix="", float_info=_float_info(), stdout=_Stream("<stdout>"), stderr=_Stream("<stderr>"), exit=exit, getrecursionlimit=getrecursionlimit, setrecursionlimit=setrecursionlimit, intern=intern, getdefaultencoding=getdefaultencoding, getfilesystemencoding=getfilesystemencoding)

__module_sys = __load_sys()
)py";

const char* const script::py_time_source = R"py(
def __load_time():
    _days_before = [0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334]
    _day_names = ["Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"]
    _month_names = ["January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"]
    def _leap(y):
        return y % 4 == 0 and (y % 100 != 0 or y % 400 == 0)
    def _days_from_civil(y, m, d):
        y -= m <= 2
        era = (y if y >= 0 else y - 399) // 400
        yoe = y - era * 400
        doy = (153 * (m + (-3 if m > 2 else 9)) + 2) // 5 + d - 1
        doe = yoe * 365 + yoe // 4 - yoe // 100 + doy
        return era * 146097 + doe - 719468
    def _civil_from_days(z):
        z += 719468
        era = (z if z >= 0 else z - 146096) // 146097
        doe = z - era * 146097
        yoe = (doe - doe // 1460 + doe // 36524 - doe // 146096) // 365
        y = yoe + era * 400
        doy = doe - (365 * yoe + yoe // 4 - yoe // 100)
        mp = (5 * doy + 2) // 153
        d = doy - (153 * mp + 2) // 5 + 1
        m = mp + (3 if mp < 10 else -9)
        return y + (m <= 2), m, d
    class struct_time:
        n_fields = 11
        n_sequence_fields = 9
        n_unnamed_fields = 0
        def __init__(self, values, zone=None, offset=None):
            values = tuple(values)
            if len(values) < 9:
                raise TypeError("time.struct_time() takes an at least 9-sequence (" + str(len(values)) + "-sequence given)")
            self.tm_year, self.tm_mon, self.tm_mday, self.tm_hour, self.tm_min, self.tm_sec, self.tm_wday, self.tm_yday, self.tm_isdst = values[:9]
            self.tm_zone = values[9] if len(values) > 9 else zone
            self.tm_gmtoff = values[10] if len(values) > 10 else offset
        def _tuple(self):
            return (self.tm_year, self.tm_mon, self.tm_mday, self.tm_hour, self.tm_min, self.tm_sec, self.tm_wday, self.tm_yday, self.tm_isdst)
        def __getitem__(self, index):
            return self._tuple()[index]
        def __iter__(self):
            return iter(self._tuple())
        def __len__(self):
            return 9
        def __eq__(self, other):
            return self._tuple() == (other._tuple() if isinstance(other, struct_time) else tuple(other))
        def __repr__(self):
            return "time.struct_time(tm_year=" + str(self.tm_year) + ", tm_mon=" + str(self.tm_mon) + ", tm_mday=" + str(self.tm_mday) + ", tm_hour=" + str(self.tm_hour) + ", tm_min=" + str(self.tm_min) + ", tm_sec=" + str(self.tm_sec) + ", tm_wday=" + str(self.tm_wday) + ", tm_yday=" + str(self.tm_yday) + ", tm_isdst=" + str(self.tm_isdst) + ")"
    def time():
        return __system__(10) / 1e9
    def time_ns():
        return __system__(10)
    def monotonic():
        return __system__(11)
    def monotonic_ns():
        return int(__system__(11) * 1e9)
    def sleep(seconds):
        __system__(13, seconds)
    def _breakdown(seconds, zone, offset, dst):
        whole = int(seconds // 1)
        days = whole // 86400
        rest = whole - days * 86400
        y, m, d = _civil_from_days(days)
        yday = _days_before[m - 1] + d + (1 if m > 2 and _leap(y) else 0)
        return struct_time((y, m, d, rest // 3600, rest // 60 % 60, rest % 60, (days + 3) % 7, yday, dst), zone, offset)
    def gmtime(secs=None):
        secs = time() if secs is None else secs
        return _breakdown(secs, "UTC", 0, 0)
    def localtime(secs=None):
        secs = time() if secs is None else secs
        offset, dst, zone = __system__(12, int(secs // 1))
        return _breakdown(secs + offset, zone, offset, 1 if dst else 0)
    def _timegm(t):
        y, m, d, hh, mm, ss = t[0], t[1], t[2], t[3], t[4], t[5]
        y += (m - 1) // 12
        m = (m - 1) % 12 + 1
        return _days_from_civil(y, m, 1) + d - 1, hh * 3600 + mm * 60 + ss
    def mktime(t):
        days, rest = _timegm(t)
        guess = days * 86400 + rest
        offset = __system__(12, guess)[0]
        offset = __system__(12, guess - offset)[0]
        return float(guess - offset)
    def _pad(n, width=2, fill="0"):
        text = str(n)
        return fill * (width - len(text)) + text
    def strftime(format, t=None):
        t = localtime() if t is None else t
        if not isinstance(t, struct_time):
            t = struct_time(t)
        out = ""
        i = 0
        while i < len(format):
            c = format[i]
            if c != "%" or i + 1 >= len(format):
                out += c
                i += 1
                continue
            code = format[i + 1]
            i += 2
            hour12 = t.tm_hour % 12 or 12
            sunday_week = (t.tm_yday + 6 - (t.tm_wday + 1) % 7) // 7
            monday_week = (t.tm_yday + 6 - t.tm_wday) // 7
            if code == "Y":
                out += str(t.tm_year)
            elif code == "y":
                out += _pad(t.tm_year % 100)
            elif code == "m":
                out += _pad(t.tm_mon)
            elif code == "d":
                out += _pad(t.tm_mday)
            elif code == "e":
                out += _pad(t.tm_mday, 2, " ")
            elif code == "H":
                out += _pad(t.tm_hour)
            elif code == "I":
                out += _pad(hour12)
            elif code == "M":
                out += _pad(t.tm_min)
            elif code == "S":
                out += _pad(t.tm_sec)
            elif code == "p":
                out += "AM" if t.tm_hour < 12 else "PM"
            elif code == "j":
                out += _pad(t.tm_yday, 3)
            elif code == "a":
                out += _day_names[t.tm_wday][:3]
            elif code == "A":
                out += _day_names[t.tm_wday]
            elif code == "b" or code == "h":
                out += _month_names[t.tm_mon - 1][:3]
            elif code == "B":
                out += _month_names[t.tm_mon - 1]
            elif code == "w":
                out += str((t.tm_wday + 1) % 7)
            elif code == "u":
                out += str(t.tm_wday + 1)
            elif code == "U":
                out += _pad(sunday_week)
            elif code == "W":
                out += _pad(monday_week)
            elif code == "c":
                out += strftime("%a %b %e %H:%M:%S %Y", t)
            elif code == "x":
                out += strftime("%m/%d/%y", t)
            elif code == "X":
                out += strftime("%H:%M:%S", t)
            elif code == "D":
                out += strftime("%m/%d/%y", t)
            elif code == "F":
                out += strftime("%Y-%m-%d", t)
            elif code == "T":
                out += strftime("%H:%M:%S", t)
            elif code == "R":
                out += strftime("%H:%M", t)
            elif code == "n":
                out += "\n"
            elif code == "t":
                out += "\t"
            elif code == "z":
                offset = t.tm_gmtoff or 0
                sign = "-" if offset < 0 else "+"
                offset = abs(offset)
                out += sign + _pad(offset // 3600) + _pad(offset // 60 % 60)
            elif code == "Z":
                out += t.tm_zone or ""
            elif code == "%":
                out += "%"
            else:
                out += "%" + code
        return out
    def asctime(t=None):
        t = localtime() if t is None else t
        return strftime("%a %b %e %H:%M:%S %Y", t if isinstance(t, struct_time) else struct_time(t))
    def ctime(secs=None):
        return asctime(localtime(secs))
    def strptime(string, format="%a %b %d %H:%M:%S %Y"):
        values = {"Y": 1900, "m": 1, "d": 1, "H": 0, "M": 0, "S": 0, "p": None, "j": None}
        at = 0
        i = 0
        while i < len(format):
            c = format[i]
            if c == "%" and i + 1 < len(format):
                code = format[i + 1]
                i += 2
                if code in "YmdHMSjyIe":
                    width = 4 if code == "Y" else 3 if code == "j" else 2
                    start = at
                    if code == "e" and at < len(string) and string[at] == " ":
                        at += 1
                        start = at
                    while at < len(string) and at - start < width and string[at].isdigit():
                        at += 1
                    if at == start:
                        raise ValueError("time data " + repr(string) + " does not match format " + repr(format))
                    number = int(string[start:at])
                    if code == "y":
                        values["Y"] = number + (2000 if number < 69 else 1900)
                    elif code == "I":
                        values["H"] = number
                    else:
                        values["d" if code == "e" else code] = number
                elif code in "bBhaA":
                    names = _month_names if code in "bBh" else _day_names
                    found = False
                    for index, name in enumerate(names):
                        for candidate in (name, name[:3]):
                            if string[at:at + len(candidate)].lower() == candidate.lower():
                                if code in "bBh":
                                    values["m"] = index + 1
                                at += len(candidate)
                                found = True
                                break
                        if found:
                            break
                    if not found:
                        raise ValueError("time data " + repr(string) + " does not match format " + repr(format))
                elif code == "p":
                    word = string[at:at + 2].upper()
                    if word not in ("AM", "PM"):
                        raise ValueError("time data " + repr(string) + " does not match format " + repr(format))
                    values["p"] = word
                    at += 2
                elif code == "%":
                    if string[at:at + 1] != "%":
                        raise ValueError("time data " + repr(string) + " does not match format " + repr(format))
                    at += 1
                else:
                    raise ValueError("'" + code + "' is a bad directive in format '" + format + "'")
            elif c.isspace():
                while at < len(string) and string[at].isspace():
                    at += 1
                i += 1
            else:
                if string[at:at + 1] != c:
                    raise ValueError("time data " + repr(string) + " does not match format " + repr(format))
                at += 1
                i += 1
        if at < len(string):
            raise ValueError("unconverted data remains: " + string[at:])
        hour = values["H"]
        if values["p"] == "PM" and hour < 12:
            hour += 12
        elif values["p"] == "AM" and hour == 12:
            hour = 0
        y, m, d = values["Y"], values["m"], values["d"]
        if values["j"] is not None:
            y, m, d = _civil_from_days(_days_from_civil(y, 1, 1) + values["j"] - 1)
        days = _days_from_civil(y, m, d)
        yday = days - _days_from_civil(y, 1, 1) + 1
        return struct_time((y, m, d, hour, values["M"], values["S"], (days + 3) % 7, yday, -1))
    zone_now = __system__(12)
    january = __system__(12, int(_days_from_civil(2024, 1, 15) * 86400))
    july = __system__(12, int(_days_from_civil(2024, 7, 15) * 86400))
    standard = january if not january[1] else july
    summer = july if july[1] else january
    return __pymodule__("time", time=time, time_ns=time_ns, monotonic=monotonic, monotonic_ns=monotonic_ns, perf_counter=monotonic, perf_counter_ns=monotonic_ns, process_time=monotonic, process_time_ns=monotonic_ns, thread_time=monotonic, sleep=sleep, gmtime=gmtime, localtime=localtime, mktime=mktime, strftime=strftime, strptime=strptime, asctime=asctime, ctime=ctime, struct_time=struct_time, timezone=-standard[0], altzone=-summer[0], daylight=1 if january[1] != july[1] else 0, tzname=(standard[2], summer[2]), _days_from_civil=_days_from_civil, _civil_from_days=_civil_from_days)

__module_time = __load_time()
)py";