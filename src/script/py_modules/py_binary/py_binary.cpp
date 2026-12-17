#include "script/py_modules/py_binary/py_binary.h"

const char* const script::py_struct_source = R"py(
def __load_struct():
    class error(Exception):
        pass
    def _format(fmt):
        if isinstance(fmt, (bytes, bytearray)):
            return bytes(fmt).decode("ascii")
        if not isinstance(fmt, str):
            raise TypeError("Struct() argument 1 must be a str or bytes object, not " + type(fmt).__name__)
        return fmt
    def _done(made):
        if made[0]:
            return made[1]
        raise error(made[1])
    def calcsize(fmt):
        return _done(__struct__(0, _format(fmt), None))
    def pack(fmt, *values):
        return _done(__struct__(1, _format(fmt), values))
    def pack_into(fmt, buffer, offset, *values):
        return _done(__struct__(3, _format(fmt), buffer, offset, values))
    def unpack(fmt, buffer):
        return _done(__struct__(2, _format(fmt), bytes(buffer) if isinstance(buffer, bytearray) else buffer, 0, True))
    def unpack_from(fmt, buffer, offset=0):
        return _done(__struct__(2, _format(fmt), bytes(buffer) if isinstance(buffer, bytearray) else buffer, offset, False))
    def iter_unpack(fmt, buffer):
        size = calcsize(fmt)
        if size == 0:
            raise error("cannot iteratively unpack with a struct of length 0")
        if len(buffer) % size:
            raise error("iterative unpacking requires a buffer of a multiple of " + str(size) + " bytes")
        def walk():
            for at in range(0, len(buffer), size):
                yield unpack_from(fmt, buffer, at)
        return walk()
    class Struct:
        def __init__(self, format):
            self.format = _format(format)
            self.size = calcsize(self.format)
        def pack(self, *values):
            return pack(self.format, *values)
        def pack_into(self, buffer, offset, *values):
            return pack_into(self.format, buffer, offset, *values)
        def unpack(self, buffer):
            return unpack(self.format, buffer)
        def unpack_from(self, buffer, offset=0):
            return unpack_from(self.format, buffer, offset)
        def iter_unpack(self, buffer):
            return iter_unpack(self.format, buffer)
        def __repr__(self):
            return "Struct(" + repr(self.format) + ")"
    return __pymodule__("struct", error=error, calcsize=calcsize, pack=pack, pack_into=pack_into, unpack=unpack, unpack_from=unpack_from, iter_unpack=iter_unpack, Struct=Struct)

__module_struct = __load_struct()
)py";

const char* const script::py_binascii_source = R"py(
def __load_binascii():
    class Error(ValueError):
        pass
    class Incomplete(Exception):
        pass
    def _data(data):
        if isinstance(data, str):
            if not data.isascii():
                raise ValueError("string argument should contain only ASCII characters")
            return data.encode("ascii")
        if isinstance(data, (bytes, bytearray)):
            return bytes(data)
        raise TypeError("a bytes-like object is required, not '" + type(data).__name__ + "'")
    def _raw(data):
        if isinstance(data, (bytes, bytearray)):
            return bytes(data)
        raise TypeError("a bytes-like object is required, not '" + type(data).__name__ + "'")
    def b2a_base64(data, *, newline=True):
        made = __binascii__(0, _raw(data))
        return made + b"\n" if newline else made
    def a2b_base64(data, *, strict_mode=False):
        made = __binascii__(1, _data(data), strict_mode)
        if not made[0]:
            raise Error(made[1])
        return made[1]
    def hexlify(data, sep=None, bytes_per_sep=1):
        data = _raw(data)
        text = data.hex() if sep is None else data.hex(sep, bytes_per_sep)
        return text.encode("ascii")
    def unhexlify(hexstr):
        hexstr = _data(hexstr)
        if len(hexstr) % 2:
            raise Error("Odd-length string")
        made = bytearray()
        digits = b"0123456789abcdef0123456789ABCDEF"
        for at in range(0, len(hexstr), 2):
            high = digits.find(hexstr[at])
            low = digits.find(hexstr[at + 1])
            if high < 0 or low < 0:
                raise Error("Non-hexadecimal digit found")
            made.append((high % 16) * 16 + low % 16)
        return bytes(made)
    def crc32(data, value=0):
        return __binascii__(2, _raw(data), value & 0xFFFFFFFF)
    def crc_hqx(data, value):
        return __binascii__(3, _raw(data), value)
    return __pymodule__("binascii", Error=Error, Incomplete=Incomplete, b2a_base64=b2a_base64, a2b_base64=a2b_base64, hexlify=hexlify, b2a_hex=hexlify, unhexlify=unhexlify, a2b_hex=unhexlify, crc32=crc32, crc_hqx=crc_hqx)

__module_binascii = __load_binascii()
)py";

const char* const script::py_base64_source = R"py(
def __load_base64():
    import binascii
    _b32 = b"ABCDEFGHIJKLMNOPQRSTUVWXYZ234567"
    _b32_hex = b"0123456789ABCDEFGHIJKLMNOPQRSTUV"
    _a85 = bytes(range(33, 118))
    _b85 = b"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!#$%&()*+-;<=>?@^_`{|}~"
    _z85 = b"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-:+=^!/*?&<>()[]{}@%$#"
    def _decodable(s):
        if isinstance(s, str):
            if not s.isascii():
                raise ValueError("string argument should contain only ASCII characters")
            return s.encode("ascii")
        if isinstance(s, (bytes, bytearray)):
            return bytes(s)
        raise TypeError("argument should be a bytes-like object or ASCII string, not '" + type(s).__name__ + "'")
    def _encodable(s):
        if isinstance(s, (bytes, bytearray)):
            return bytes(s)
        raise TypeError("a bytes-like object is required, not '" + type(s).__name__ + "'")
    def b64encode(s, altchars=None):
        made = binascii.b2a_base64(s, newline=False)
        if altchars is not None:
            return made.translate(bytes.maketrans(b"+/", _encodable(altchars)))
        return made
    def b64decode(s, altchars=None, validate=False):
        s = _decodable(s)
        if altchars is not None:
            s = s.translate(bytes.maketrans(_decodable(altchars), b"+/"))
        return binascii.a2b_base64(s, strict_mode=validate)
    def standard_b64encode(s):
        return b64encode(s)
    def standard_b64decode(s):
        return b64decode(s)
    def urlsafe_b64encode(s):
        return b64encode(s).translate(bytes.maketrans(b"+/", b"-_"))
    def urlsafe_b64decode(s):
        return b64decode(_decodable(s).translate(bytes.maketrans(b"-_", b"+/")))
    def _b32encode(alphabet, s):
        s = _encodable(s)
        left = len(s) % 5
        if left:
            s = s + bytes(5 - left)
        made = bytearray()
        for at in range(0, len(s), 5):
            chunk = int.from_bytes(s[at:at + 5])
            for k in range(8):
                made.append(alphabet[(chunk >> (35 - 5 * k)) & 31])
        if left:
            cut = {1: 6, 2: 4, 3: 3, 4: 1}[left]
            made[-cut:] = b"=" * cut
        return bytes(made)
    def _b32decode(alphabet, s, casefold=False, map01=None):
        s = _decodable(s)
        if len(s) % 8:
            raise binascii.Error("Incorrect padding")
        if map01 is not None:
            s = s.translate(bytes.maketrans(b"01", b"O" + _decodable(map01)))
        if casefold:
            s = s.upper()
        whole = len(s)
        s = s.rstrip(b"=")
        pads = whole - len(s)
        made = bytearray()
        chunk = 0
        for at in range(0, len(s), 8):
            chunk = 0
            for letter in s[at:at + 8]:
                digit = alphabet.find(bytes([letter]))
                if digit < 0:
                    raise binascii.Error("Non-base32 digit found")
                chunk = chunk * 32 + digit
            made += chunk.to_bytes(5)
        if whole % 8 or pads not in (0, 1, 3, 4, 6):
            raise binascii.Error("Incorrect padding")
        if pads and made:
            chunk <<= 5 * pads
            last = chunk.to_bytes(5)
            keep = (43 - 5 * pads) // 8
            made[-5:] = last[:keep]
        return bytes(made)
    def b32encode(s):
        return _b32encode(_b32, s)
    def b32decode(s, casefold=False, map01=None):
        return _b32decode(_b32, s, casefold, map01)
    def b32hexencode(s):
        return _b32encode(_b32_hex, s)
    def b32hexdecode(s, casefold=False):
        return _b32decode(_b32_hex, s, casefold)
    def b16encode(s):
        return binascii.hexlify(s).upper()
    def b16decode(s, casefold=False):
        s = _decodable(s)
        if casefold:
            s = s.upper()
        for letter in s:
            if letter not in b"0123456789ABCDEF":
                raise binascii.Error("Non-base16 digit found")
        return binascii.unhexlify(s)
    def _85encode(b, alphabet, pad=False, nuls=False, spaces=False):
        b = _encodable(b)
        padding = (-len(b)) % 4
        if padding:
            b = b + bytes(padding)
        chunks = []
        for at in range(0, len(b), 4):
            word = int.from_bytes(b[at:at + 4])
            if nuls and not word:
                chunks.append(b"z")
            elif spaces and word == 0x20202020:
                chunks.append(b"y")
            else:
                digits = bytearray(5)
                for k in range(4, -1, -1):
                    digits[k] = alphabet[word % 85]
                    word //= 85
                chunks.append(bytes(digits))
        if padding and not pad:
            if chunks[-1] == b"z":
                chunks[-1] = alphabet[0:1] * 5
            chunks[-1] = chunks[-1][:-padding]
        return b"".join(chunks)
    def a85encode(b, *, foldspaces=False, wrapcol=0, pad=False, adobe=False):
        made = _85encode(b, _a85, pad, True, foldspaces)
        if adobe:
            made = b"<~" + made
        if wrapcol:
            wrapcol = max(2 if adobe else 1, wrapcol)
            lines = [made[at:at + wrapcol] for at in range(0, len(made), wrapcol)]
            if adobe and len(lines[-1]) + 2 > wrapcol:
                lines.append(b"")
            made = b"\n".join(lines)
        if adobe:
            made += b"~>"
        return made
    def a85decode(b, *, foldspaces=False, adobe=False, ignorechars=b" \t\n\r\x0b"):
        b = _decodable(b)
        if adobe:
            if not b.endswith(b"~>"):
                raise ValueError("Ascii85 encoded byte sequences must end with " + repr(b"~>"))
            b = b[2:-2] if b.startswith(b"<~") else b[:-2]
        made = []
        group = []
        for letter in b + b"u" * 4:
            if 33 <= letter <= 117:
                group.append(letter)
                if len(group) == 5:
                    word = 0
                    for x in group:
                        word = 85 * word + (x - 33)
                    if word > 0xFFFFFFFF:
                        raise ValueError("Ascii85 overflow")
                    made.append(word.to_bytes(4))
                    group = []
            elif letter == 122:
                if group:
                    raise ValueError("z inside Ascii85 5-tuple")
                made.append(b"\0\0\0\0")
            elif foldspaces and letter == 121:
                if group:
                    raise ValueError("y inside Ascii85 5-tuple")
                made.append(b"    ")
            elif letter in ignorechars:
                continue
            else:
                raise ValueError("Non-Ascii85 digit found: " + chr(letter))
        result = b"".join(made)
        padding = 4 - len(group)
        if padding:
            result = result[:-padding]
        return result
    def b85encode(b, pad=False):
        return _85encode(b, _b85, pad)
    def _85decode(b, alphabet, name):
        b = _decodable(b)
        padding = (-len(b)) % 5
        b = b + alphabet[84:85] * padding
        made = []
        for at in range(0, len(b), 5):
            word = 0
            for k, letter in enumerate(b[at:at + 5]):
                digit = alphabet.find(bytes([letter]))
                if digit < 0:
                    raise ValueError("bad " + name + " character at position " + str(at + k))
                word = word * 85 + digit
            if word > 0xFFFFFFFF:
                raise ValueError(name + " overflow in hunk starting at byte " + str(at))
            made.append(word.to_bytes(4))
        result = b"".join(made)
        if padding:
            result = result[:-padding]
        return result
    def b85decode(b):
        return _85decode(b, _b85, "base85")
    def z85encode(s, pad=False):
        return _85encode(s, _z85, pad)
    def z85decode(s):
        return _85decode(s, _z85, "z85")
    def encodebytes(s):
        s = _encodable(s)
        return b"".join(binascii.b2a_base64(s[at:at + 57]) for at in range(0, len(s), 57))
    def decodebytes(s):
        return binascii.a2b_base64(_encodable(s))
    return __pymodule__("base64", b64encode=b64encode, b64decode=b64decode, standard_b64encode=standard_b64encode, standard_b64decode=standard_b64decode, urlsafe_b64encode=urlsafe_b64encode, urlsafe_b64decode=urlsafe_b64decode, b32encode=b32encode, b32decode=b32decode, b32hexencode=b32hexencode, b32hexdecode=b32hexdecode, b16encode=b16encode, b16decode=b16decode, a85encode=a85encode, a85decode=a85decode, b85encode=b85encode, b85decode=b85decode, z85encode=z85encode, z85decode=z85decode, encodebytes=encodebytes, decodebytes=decodebytes)

__module_base64 = __load_base64()
)py";