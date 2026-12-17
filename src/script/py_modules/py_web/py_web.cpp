#include "script/py_modules/py_web/py_web.h"

const char* const script::py_html_source = R"py(
def __load_html():
    re = __module_re
    _html5 = __module_html_entities.html5
    _invalid_charrefs = {}
    for code, made in ((0x00, 0xfffd), (0x0d, 0x0d), (0x80, 0x20ac), (0x81, 0x81), (0x82, 0x201a), (0x83, 0x192), (0x84, 0x201e), (0x85, 0x2026), (0x86, 0x2020), (0x87, 0x2021), (0x88, 0x2c6), (0x89, 0x2030), (0x8a, 0x160), (0x8b, 0x2039), (0x8c, 0x152), (0x8d, 0x8d), (0x8e, 0x17d), (0x8f, 0x8f), (0x90, 0x90), (0x91, 0x2018), (0x92, 0x2019), (0x93, 0x201c), (0x94, 0x201d), (0x95, 0x2022), (0x96, 0x2013), (0x97, 0x2014), (0x98, 0x2dc), (0x99, 0x2122), (0x9a, 0x161), (0x9b, 0x203a), (0x9c, 0x153), (0x9d, 0x9d), (0x9e, 0x17e), (0x9f, 0x178)):
        _invalid_charrefs[code] = chr(made)
    def _invalid_codepoint(number):
        return 1 <= number <= 8 or number == 0x0b or 0x0e <= number <= 0x1f or 0x7f <= number <= 0x9f or 0xfdd0 <= number <= 0xfdef or (number & 0xfffe) == 0xfffe
    _charref = re.compile(r"&(#[0-9]+;?|#[xX][0-9a-fA-F]+;?|[^\t\n\f <&#;]{1,32};?)")
    def _replace_charref(match):
        text = match.group(1)
        if text[0] == "#":
            if text[1] in "xX":
                number = int(text[2:].rstrip(";"), 16)
            else:
                number = int(text[1:].rstrip(";"))
            if number in _invalid_charrefs:
                return _invalid_charrefs[number]
            if 0xD800 <= number <= 0xDFFF or number > 0x10FFFF:
                return chr(0xFFFD)
            if _invalid_codepoint(number):
                return ""
            return chr(number)
        if text in _html5:
            return _html5[text]
        for cut in range(len(text) - 1, 1, -1):
            if text[:cut] in _html5:
                return _html5[text[:cut]] + text[cut:]
        return "&" + text
    def escape(s, quote=True):
        s = s.replace("&", "&amp;")
        s = s.replace("<", "&lt;")
        s = s.replace(">", "&gt;")
        if quote:
            s = s.replace('"', "&quot;")
            s = s.replace("'", "&#x27;")
        return s
    def unescape(s):
        if "&" not in s:
            return s
        return _charref.sub(_replace_charref, s)
    return __pymodule__("html", escape=escape, unescape=unescape, entities=__module_html_entities)

__module_html = __load_html()
)py";

const char* const script::py_urllib_parse_source = R"py(
def __load_urllib_parse():
    re = __module_re
    namedtuple = __module_collections.namedtuple
    uses_relative = ["", "ftp", "http", "gopher", "nntp", "imap", "wais", "file", "https", "shttp", "mms", "prospero", "rtsp", "rtsps", "rtspu", "sftp", "svn", "svn+ssh", "ws", "wss"]
    uses_netloc = ["", "ftp", "http", "gopher", "nntp", "telnet", "imap", "wais", "file", "mms", "https", "shttp", "snews", "prospero", "rtsp", "rtsps", "rtspu", "rsync", "svn", "svn+ssh", "sftp", "nfs", "git", "git+ssh", "ws", "wss", "itms-services"]
    uses_params = ["", "ftp", "hdl", "prospero", "http", "imap", "https", "shttp", "rtsp", "rtsps", "rtspu", "sip", "sips", "mms", "sftp", "tel"]
    non_hierarchical = ["gopher", "hdl", "mailto", "news", "telnet", "wais", "imap", "snews", "sip", "sips"]
    uses_query = ["", "http", "wais", "imap", "https", "shttp", "mms", "gopher", "rtsp", "rtsps", "rtspu", "sip", "sips"]
    uses_fragment = ["", "ftp", "hdl", "http", "gopher", "news", "nntp", "wais", "https", "shttp", "snews", "file", "prospero"]
    scheme_chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+-."
    _control_or_space = "".join(chr(code) for code in range(33))
    _unsafe_bytes = ["\t", "\r", "\n"]
    _always_safe = frozenset(b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.-~")
    _always_safe_bytes = bytes(sorted(_always_safe))
    _hex_digits = "0123456789abcdefABCDEF"
    class _NetlocMixin:
        @property
        def _userinfo(self):
            userinfo, have_info, hostinfo = self.netloc.rpartition(self._at)
            if have_info:
                username, have_password, password = userinfo.partition(self._colon)
                if not have_password:
                    password = None
            else:
                username = password = None
            return username, password
        @property
        def _hostinfo(self):
            _, _, hostinfo = self.netloc.rpartition(self._at)
            _, have_open, bracketed = hostinfo.partition(self._open)
            if have_open:
                hostname, _, port = bracketed.partition(self._close)
                _, _, port = port.partition(self._colon)
            else:
                hostname, _, port = hostinfo.partition(self._colon)
            if not port:
                port = None
            return hostname, port
        @property
        def username(self):
            return self._userinfo[0]
        @property
        def password(self):
            return self._userinfo[1]
        @property
        def hostname(self):
            hostname = self._hostinfo[0]
            if not hostname:
                return None
            hostname, percent, zone = hostname.partition(self._percent)
            return hostname.lower() + percent + zone
        @property
        def port(self):
            port = self._hostinfo[1]
            if port is not None:
                text = port.decode("ascii", "replace") if isinstance(port, bytes) else port
                if text.isdigit() and text.isascii():
                    port = int(text)
                else:
                    raise ValueError("Port could not be cast to integer value as %r" % (port,))
                if not 0 <= port <= 65535:
                    raise ValueError("Port out of range 0-65535")
            return port
    class _TextParts(_NetlocMixin):
        _at = "@"
        _colon = ":"
        _open = "["
        _close = "]"
        _percent = "%"
        def encode(self, encoding="ascii", errors="strict"):
            return self._encoded(*(part.encode(encoding, errors) for part in self))
    class _BytesParts(_NetlocMixin):
        _at = b"@"
        _colon = b":"
        _open = b"["
        _close = b"]"
        _percent = b"%"
        def decode(self, encoding="ascii", errors="strict"):
            return self._decoded(*(part.decode(encoding, errors) for part in self))
    _DefragBase = namedtuple("DefragResult", "url fragment")
    _SplitBase = namedtuple("SplitResult", "scheme netloc path query fragment")
    _ParseBase = namedtuple("ParseResult", "scheme netloc path params query fragment")
    class DefragResult(_DefragBase):
        def encode(self, encoding="ascii", errors="strict"):
            return DefragResultBytes(*(part.encode(encoding, errors) for part in self))
        def geturl(self):
            if self.fragment:
                return self.url + "#" + self.fragment
            return self.url
    class SplitResult(_SplitBase, _TextParts):
        def geturl(self):
            return urlunsplit(self)
    class ParseResult(_ParseBase, _TextParts):
        def geturl(self):
            return urlunparse(self)
    class DefragResultBytes(_DefragBase):
        def decode(self, encoding="ascii", errors="strict"):
            return DefragResult(*(part.decode(encoding, errors) for part in self))
        def geturl(self):
            if self.fragment:
                return self.url + b"#" + self.fragment
            return self.url
    class SplitResultBytes(_SplitBase, _BytesParts):
        def geturl(self):
            return urlunsplit(self)
    class ParseResultBytes(_ParseBase, _BytesParts):
        def geturl(self):
            return urlunparse(self)
    SplitResult._encoded = SplitResultBytes
    ParseResult._encoded = ParseResultBytes
    SplitResultBytes._decoded = SplitResult
    ParseResultBytes._decoded = ParseResult
    for kind in (DefragResult, SplitResult, ParseResult, DefragResultBytes, SplitResultBytes, ParseResultBytes):
        kind.__module__ = "urllib.parse"
    def _coerce_args(*args):
        text = isinstance(args[0], str)
        for each in args[1:]:
            if each and isinstance(each, str) != text:
                raise TypeError("Cannot mix str and non-str arguments")
        if text:
            return args + (False,)
        made = []
        for each in args:
            if not each:
                made.append("")
            elif isinstance(each, (bytes, bytearray)):
                made.append(bytes(each).decode("ascii", "strict"))
            else:
                raise TypeError("Cannot mix str and non-str arguments")
        return tuple(made) + (True,)
    def _splitnetloc(url, start=0):
        delim = len(url)
        for letter in "/?#":
            found = url.find(letter, start)
            if found >= 0:
                delim = min(delim, found)
        return url[start:delim], url[delim:]
    def _check_bracketed_host(hostname):
        if hostname.startswith("v"):
            if not re.match(r"\Av[a-fA-F0-9]+\..+\z", hostname):
                raise ValueError("IPvFuture address is invalid")
            return
        address = hostname.partition("%")[0]
        parts = address.split(".")
        if len(parts) == 4 and all(part.isdigit() and part.isascii() and int(part) < 256 and (part == "0" or part[0] != "0") for part in parts):
            raise ValueError("An IPv4 address cannot be in brackets")
        if ":" not in address or address.count("::") > 1 or any(letter not in "0123456789abcdefABCDEF:." for letter in address):
            raise ValueError("%r does not appear to be an IPv4 or IPv6 address" % (hostname,))
        groups = address.split(":")
        if len(groups) > 8 or any(len(group) > 4 for group in groups if "." not in group):
            raise ValueError("%r does not appear to be an IPv4 or IPv6 address" % (hostname,))
    def _check_bracketed_netloc(netloc):
        hostname_and_port = netloc.rpartition("@")[2]
        before, have_open, bracketed = hostname_and_port.partition("[")
        if have_open:
            if before:
                raise ValueError("Invalid IPv6 URL")
            hostname, _, port = bracketed.partition("]")
            if port and not port.startswith(":"):
                raise ValueError("Invalid IPv6 URL")
        else:
            hostname, _, port = hostname_and_port.partition(":")
        _check_bracketed_host(hostname)
    def _urlsplit(url, scheme=None, allow_fragments=True):
        url = url.lstrip(_control_or_space)
        for each in _unsafe_bytes:
            url = url.replace(each, "")
        if scheme is not None:
            scheme = scheme.strip(_control_or_space)
            for each in _unsafe_bytes:
                scheme = scheme.replace(each, "")
        netloc = query = fragment = None
        colon = url.find(":")
        if colon > 0 and url[0].isascii() and url[0].isalpha():
            for letter in url[:colon]:
                if letter not in scheme_chars:
                    break
            else:
                scheme, url = url[:colon].lower(), url[colon + 1:]
        if url[:2] == "//":
            netloc, url = _splitnetloc(url, 2)
            if ("[" in netloc and "]" not in netloc) or ("]" in netloc and "[" not in netloc):
                raise ValueError("Invalid IPv6 URL")
            if "[" in netloc and "]" in netloc:
                _check_bracketed_netloc(netloc)
        if allow_fragments and "#" in url:
            url, fragment = url.split("#", 1)
        if "?" in url:
            url, query = url.split("?", 1)
        return (scheme, netloc, url, query, fragment)
    def _splitparams(url, allow_none=False):
        if "/" in url:
            at = url.find(";", url.rfind("/"))
            if at < 0:
                return url, None if allow_none else ""
        else:
            at = url.find(";")
        return url[:at], url[at + 1:]
    def _urlparse(url, scheme=None, allow_fragments=True):
        scheme, netloc, url, query, fragment = _urlsplit(url, scheme, allow_fragments)
        if (scheme or "") in uses_params and ";" in url:
            url, params = _splitparams(url, True)
        else:
            params = None
        return (scheme, netloc, url, params, query, fragment)
    def urlsplit(url, scheme="", allow_fragments=True):
        url, scheme, raw = _coerce_args(url, scheme)
        scheme, netloc, url, query, fragment = _urlsplit(url, scheme, allow_fragments)
        made = SplitResult(scheme or "", netloc or "", url, query or "", fragment or "")
        return made.encode("ascii") if raw else made
    def urlparse(url, scheme="", allow_fragments=True):
        url, scheme, raw = _coerce_args(url, scheme)
        scheme, netloc, url, params, query, fragment = _urlparse(url, scheme, allow_fragments)
        made = ParseResult(scheme or "", netloc or "", url, params or "", query or "", fragment or "")
        return made.encode("ascii") if raw else made
    def _urlunsplit(scheme, netloc, url, query, fragment):
        if netloc is not None:
            if url and url[:1] != "/":
                url = "/" + url
            url = "//" + netloc + url
        elif url[:2] == "//":
            url = "//" + url
        if scheme:
            url = scheme + ":" + url
        if query is not None:
            url = url + "?" + query
        if fragment is not None:
            url = url + "#" + fragment
        return url
    def urlunsplit(components):
        scheme, netloc, url, query, fragment, raw = _coerce_args(*components)
        if not netloc:
            if scheme and scheme in uses_netloc and (not url or url[:1] == "/"):
                netloc = ""
            else:
                netloc = None
        made = _urlunsplit(scheme or None, netloc, url, query or None, fragment or None)
        return made.encode("ascii") if raw else made
    def urlunparse(components):
        scheme, netloc, url, params, query, fragment, raw = _coerce_args(*components)
        if not netloc:
            if scheme and scheme in uses_netloc and (not url or url[:1] == "/"):
                netloc = ""
            else:
                netloc = None
        if params:
            url = "%s;%s" % (url, params)
        made = _urlunsplit(scheme or None, netloc, url, query or None, fragment or None)
        return made.encode("ascii") if raw else made
    def urljoin(base, url, allow_fragments=True):
        if not base:
            return url
        if not url:
            return base
        base, url, raw = _coerce_args(base, url)
        def done(text):
            return text.encode("ascii") if raw else text
        bscheme, bnetloc, bpath, bquery, bfragment = _urlsplit(base, None, allow_fragments)
        scheme, netloc, path, query, fragment = _urlsplit(url, None, allow_fragments)
        if scheme is None:
            scheme = bscheme
        if scheme != bscheme or (scheme and scheme not in uses_relative):
            return done(url)
        if not scheme or scheme in uses_netloc:
            if netloc:
                return done(_urlunsplit(scheme, netloc, path, query, fragment))
            netloc = bnetloc
        if not path:
            path = bpath
            if query is None:
                query = bquery
                if fragment is None:
                    fragment = bfragment
            return done(_urlunsplit(scheme, netloc, path, query, fragment))
        base_parts = bpath.split("/")
        if base_parts[-1] != "":
            del base_parts[-1]
        if path[:1] == "/":
            segments = path.split("/")
        else:
            segments = base_parts + path.split("/")
            segments[1:-1] = [each for each in segments[1:-1] if each]
        resolved = []
        for segment in segments:
            if segment == "..":
                if resolved:
                    resolved.pop()
            elif segment == ".":
                continue
            else:
                resolved.append(segment)
        if segments[-1] in (".", ".."):
            resolved.append("")
        return done(_urlunsplit(scheme, netloc, "/".join(resolved) or "/", query, fragment))
    def urldefrag(url):
        url, raw = _coerce_args(url)
        if "#" in url:
            s, n, p, a, q, frag = _urlparse(url)
            defrag = urlunparse((s or "", n or "", p, a or "", q or "", ""))
            frag = frag or ""
        else:
            frag = ""
            defrag = url
        made = DefragResult(defrag, frag)
        return made.encode("ascii") if raw else made
)py" R"py(
    def unquote_to_bytes(string):
        if not string:
            string.split
            return b""
        if isinstance(string, str):
            string = string.encode("utf-8")
        bits = string.split(b"%")
        if len(bits) == 1:
            return string
        made = bytearray(bits[0])
        for item in bits[1:]:
            if len(item) >= 2 and chr(item[0]) in _hex_digits and chr(item[1]) in _hex_digits:
                made.append(int(item[:2], 16))
                made += item[2:]
            else:
                made += b"%"
                made += item
        return bytes(made)
    _ascii_runs = re.compile(r"([\x00-\x7f]+)")
    def unquote(string, encoding="utf-8", errors="replace"):
        if isinstance(string, (bytes, bytearray)):
            return unquote_to_bytes(bytes(string)).decode(encoding, errors)
        if "%" not in string:
            string.split
            return string
        if encoding is None:
            encoding = "utf-8"
        if errors is None:
            errors = "replace"
        made = []
        for part in _ascii_runs.split(string):
            if part and part[0] <= "\x7f" and "%" in part:
                made.append(unquote_to_bytes(part).decode(encoding, errors))
            else:
                made.append(part)
        return "".join(made)
    def unquote_plus(string, encoding="utf-8", errors="replace"):
        return unquote(string.replace("+", " "), encoding, errors)
    def quote_from_bytes(bs, safe="/"):
        if not isinstance(bs, (bytes, bytearray)):
            raise TypeError("quote_from_bytes() expected bytes")
        if not bs:
            return ""
        if isinstance(safe, str):
            safe = safe.encode("ascii", "ignore")
        else:
            safe = bytes([letter for letter in safe if letter < 128])
        if not bytes(bs).rstrip(_always_safe_bytes + safe):
            return bytes(bs).decode()
        allowed = _always_safe | frozenset(safe)
        return "".join([chr(letter) if letter in allowed else "%%%02X" % letter for letter in bs])
    def quote(string, safe="/", encoding=None, errors=None):
        if isinstance(string, str):
            if not string:
                return string
            if encoding is None:
                encoding = "utf-8"
            if errors is None:
                errors = "strict"
            string = string.encode(encoding, errors)
        else:
            if encoding is not None:
                raise TypeError("quote() doesn't support 'encoding' for bytes")
            if errors is not None:
                raise TypeError("quote() doesn't support 'errors' for bytes")
        return quote_from_bytes(string, safe)
    def quote_plus(string, safe="", encoding=None, errors=None):
        if (isinstance(string, str) and " " not in string) or (isinstance(string, (bytes, bytearray)) and b" " not in string):
            return quote(string, safe, encoding, errors)
        space = " " if isinstance(safe, str) else b" "
        return quote(string, safe + space, encoding, errors).replace(" ", "+")
    def urlencode(query, doseq=False, safe="", encoding=None, errors=None, quote_via=quote_plus):
        if hasattr(query, "items"):
            query = query.items()
        else:
            try:
                if len(query) and not isinstance(query[0], tuple):
                    raise TypeError
            except TypeError:
                raise TypeError("not a valid non-string sequence or mapping object") from None
        def one(item):
            if isinstance(item, (bytes, bytearray)):
                return quote_via(item, safe)
            return quote_via(str(item), safe, encoding, errors)
        made = []
        for key, value in query:
            key = one(key)
            if not doseq or isinstance(value, (str, bytes, bytearray)):
                made.append(key + "=" + one(value))
                continue
            try:
                len(value)
            except TypeError:
                made.append(key + "=" + one(value))
                continue
            for item in value:
                made.append(key + "=" + one(item))
        return "&".join(made)
    def parse_qsl(qs, keep_blank_values=False, strict_parsing=False, encoding="utf-8", errors="replace", max_num_fields=None, separator="&"):
        if not qs:
            return []
        if isinstance(qs, str):
            if not isinstance(separator, str):
                raise TypeError("Separator must be of type string or bytes.")
            eq = "="
            def _unquote(text):
                return unquote_plus(text, encoding=encoding, errors=errors)
        else:
            qs = bytes(qs)
            if isinstance(separator, str):
                separator = bytes(separator, "ascii")
            eq = b"="
            def _unquote(text):
                return unquote_to_bytes(text.replace(b"+", b" "))
        if not separator or not isinstance(separator, (str, bytes)):
            raise ValueError("Separator must be of type string or bytes.")
        if max_num_fields is not None:
            if max_num_fields < 1 + qs.count(separator):
                raise ValueError("Max number of fields exceeded")
        made = []
        for name_value in qs.split(separator):
            if name_value or strict_parsing:
                name, has_eq, value = name_value.partition(eq)
                if not has_eq and strict_parsing:
                    raise ValueError("bad query field: %r" % (name_value,))
                if value or keep_blank_values:
                    made.append((_unquote(name), _unquote(value)))
        return made
    def parse_qs(qs, keep_blank_values=False, strict_parsing=False, encoding="utf-8", errors="replace", max_num_fields=None, separator="&"):
        made = {}
        for name, value in parse_qsl(qs, keep_blank_values, strict_parsing, encoding=encoding, errors=errors, max_num_fields=max_num_fields, separator=separator):
            if name in made:
                made[name].append(value)
            else:
                made[name] = [value]
        return made
    def unwrap(url):
        url = str(url).strip()
        if url[:1] == "<" and url[-1:] == ">":
            url = url[1:-1].strip()
        if url[:4] == "URL:":
            url = url[4:].strip()
        return url
    return __pymodule__("urllib.parse", urlparse=urlparse, urlunparse=urlunparse, urljoin=urljoin, urldefrag=urldefrag, urlsplit=urlsplit, urlunsplit=urlunsplit, urlencode=urlencode, parse_qs=parse_qs, parse_qsl=parse_qsl, quote=quote, quote_plus=quote_plus, quote_from_bytes=quote_from_bytes, unquote=unquote, unquote_plus=unquote_plus, unquote_to_bytes=unquote_to_bytes, unwrap=unwrap, DefragResult=DefragResult, ParseResult=ParseResult, SplitResult=SplitResult, DefragResultBytes=DefragResultBytes, ParseResultBytes=ParseResultBytes, SplitResultBytes=SplitResultBytes, uses_relative=uses_relative, uses_netloc=uses_netloc, uses_params=uses_params, non_hierarchical=non_hierarchical, uses_query=uses_query, uses_fragment=uses_fragment, scheme_chars=scheme_chars)

__module_urllib_parse = __load_urllib_parse()
)py";

const char* const script::py_urllib_source = R"py(
__module_urllib = __pymodule__("urllib", parse=__module_urllib_parse)
)py";