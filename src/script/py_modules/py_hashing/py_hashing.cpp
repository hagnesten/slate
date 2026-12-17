#include "script/py_modules/py_hashing/py_hashing.h"

const char* const script::py_hashlib_source = R"py(
def __load_hashlib():
    _sizes = {"md5": (16, 64), "sha1": (20, 64), "sha224": (28, 64), "sha256": (32, 64), "sha384": (48, 128), "sha512": (64, 128), "sha3_224": (28, 144), "sha3_256": (32, 136), "sha3_384": (48, 104), "sha3_512": (64, 72), "shake_128": (0, 168), "shake_256": (0, 136), "blake2b": (64, 128), "blake2s": (32, 64)}
    def _bytes(data):
        if isinstance(data, str):
            raise TypeError("Strings must be encoded before hashing")
        if not isinstance(data, (bytes, bytearray)):
            raise TypeError("object supporting the buffer API required")
        return bytes(data)
    class _Hash:
        def __init__(self, name, data=b"", digest_size=None, key=b"", salt=b"", person=b""):
            self.name = name
            self.digest_size = _sizes[name][0] if digest_size is None else digest_size
            self.block_size = _sizes[name][1]
            self._key = bytes(key)
            self._salt = bytes(salt)
            self._person = bytes(person)
            self._data = b""
            if data is not None:
                self.update(data)
        def update(self, data):
            self._data += _bytes(data)
        def digest(self):
            return __digest__(self.name, self._data, self.digest_size, self._key, self._salt, self._person)
        def hexdigest(self):
            return self.digest().hex()
        def copy(self):
            other = _Hash(self.name, None, self.digest_size, self._key, self._salt, self._person)
            other._data = self._data
            return other
        def __repr__(self):
            return "<" + self.name + " _hashlib.HASH object @ " + hex(id(self)) + ">"
    class _Shake(_Hash):
        def digest(self, length):
            if length < 0:
                raise ValueError("length must be non-negative")
            return __digest__(self.name, self._data, length)
        def hexdigest(self, length):
            return self.digest(length).hex()
        def copy(self):
            other = _Shake(self.name, None)
            other._data = self._data
            return other
    def _blake(name, data, digest_size, key, salt, person):
        most = 64 if name == "blake2b" else 32
        if not 1 <= digest_size <= most:
            raise ValueError("digest_size for " + name.capitalize() + " must be between 1 and " + str(most) + " bytes, here it is " + str(digest_size))
        if len(key) > most:
            raise ValueError("maximum key length is " + str(most) + " bytes")
        if len(salt) > most // 4:
            raise ValueError("maximum salt length is " + str(most // 4) + " bytes")
        if len(person) > most // 4:
            raise ValueError("maximum person length is " + str(most // 4) + " bytes")
        return _Hash(name, data, digest_size, key, salt, person)
    def new(name, data=b"", **options):
        if not isinstance(name, str):
            raise TypeError("new() argument 'name' must be str, not " + type(name).__name__)
        found = name.lower()
        if found not in _sizes:
            raise ValueError("unsupported hash type " + name)
        if found.startswith("shake"):
            return _Shake(found, data)
        if found.startswith("blake2"):
            return _blake(found, data, options.get("digest_size", _sizes[found][0]), options.get("key", b""), options.get("salt", b""), options.get("person", b""))
        return _Hash(found, data)
    def md5(data=b"", *, usedforsecurity=True, string=None):
        return _Hash("md5", data)
    def sha1(data=b"", *, usedforsecurity=True, string=None):
        return _Hash("sha1", data)
    def sha224(data=b"", *, usedforsecurity=True, string=None):
        return _Hash("sha224", data)
    def sha256(data=b"", *, usedforsecurity=True, string=None):
        return _Hash("sha256", data)
    def sha384(data=b"", *, usedforsecurity=True, string=None):
        return _Hash("sha384", data)
    def sha512(data=b"", *, usedforsecurity=True, string=None):
        return _Hash("sha512", data)
    def sha3_224(data=b"", *, usedforsecurity=True, string=None):
        return _Hash("sha3_224", data)
    def sha3_256(data=b"", *, usedforsecurity=True, string=None):
        return _Hash("sha3_256", data)
    def sha3_384(data=b"", *, usedforsecurity=True, string=None):
        return _Hash("sha3_384", data)
    def sha3_512(data=b"", *, usedforsecurity=True, string=None):
        return _Hash("sha3_512", data)
    def shake_128(data=b"", *, usedforsecurity=True, string=None):
        return _Shake("shake_128", data)
    def shake_256(data=b"", *, usedforsecurity=True, string=None):
        return _Shake("shake_256", data)
    def blake2b(data=b"", *, digest_size=64, key=b"", salt=b"", person=b"", usedforsecurity=True):
        return _blake("blake2b", data, digest_size, key, salt, person)
    def blake2s(data=b"", *, digest_size=32, key=b"", salt=b"", person=b"", usedforsecurity=True):
        return _blake("blake2s", data, digest_size, key, salt, person)
    def pbkdf2_hmac(hash_name, password, salt, iterations, dklen=None):
        return __pbkdf2__(hash_name, _bytes(password), _bytes(salt), iterations, dklen)
    def file_digest(fileobj, digest):
        made = new(digest) if isinstance(digest, str) else digest()
        made.update(fileobj.read())
        return made
    names = frozenset(_sizes)
    return __pymodule__("hashlib", new=new, md5=md5, sha1=sha1, sha224=sha224, sha256=sha256, sha384=sha384, sha512=sha512, sha3_224=sha3_224, sha3_256=sha3_256, sha3_384=sha3_384, sha3_512=sha3_512, shake_128=shake_128, shake_256=shake_256, blake2b=blake2b, blake2s=blake2s, pbkdf2_hmac=pbkdf2_hmac, file_digest=file_digest, algorithms_guaranteed=names, algorithms_available=names)

__module_hashlib = __load_hashlib()
)py";

const char* const script::py_hmac_source = R"py(
def __load_hmac():
    import hashlib as _hashlib
    _outer = bytes((x ^ 0x5C) for x in range(256))
    _inner = bytes((x ^ 0x36) for x in range(256))
    class HMAC:
        def __init__(self, key, msg=None, digestmod=""):
            if not isinstance(key, (bytes, bytearray)):
                raise TypeError("key: expected bytes or bytearray, but got '" + type(key).__name__ + "'")
            if not digestmod:
                raise TypeError("Missing required argument 'digestmod'.")
            name = digestmod if isinstance(digestmod, str) else digestmod().name
            self._outer = _hashlib.new(name)
            self._inner = _hashlib.new(name)
            self.digest_size = self._inner.digest_size
            self.block_size = self._inner.block_size
            key = bytes(key)
            if len(key) > self.block_size:
                key = _hashlib.new(name, key).digest()
            key = key.ljust(self.block_size, b"\0")
            self._outer.update(key.translate(_outer))
            self._inner.update(key.translate(_inner))
            self.name = "hmac-" + self._inner.name
            if msg is not None:
                self.update(msg)
        def update(self, msg):
            self._inner.update(msg)
        def copy(self):
            other = __blank_instance__(HMAC)
            other._outer = self._outer.copy()
            other._inner = self._inner.copy()
            other.digest_size = self.digest_size
            other.block_size = self.block_size
            other.name = self.name
            return other
        def digest(self):
            outer = self._outer.copy()
            outer.update(self._inner.digest())
            return outer.digest()
        def hexdigest(self):
            return self.digest().hex()
    def new(key, msg=None, digestmod=""):
        return HMAC(key, msg, digestmod)
    def digest(key, msg, digest):
        return HMAC(key, msg, digest).digest()
    def compare_digest(a, b):
        if isinstance(a, str) != isinstance(b, str):
            raise TypeError("unsupported operand types(s) or combination of types: '" + type(a).__name__ + "' and '" + type(b).__name__ + "'")
        if isinstance(a, str) and (not a.isascii() or not b.isascii()):
            raise TypeError("comparing strings with non-ASCII characters is not supported")
        left = a.encode() if isinstance(a, str) else bytes(a)
        right = b.encode() if isinstance(b, str) else bytes(b)
        same = len(left) == len(right)
        result = 0
        for x, y in zip(left, right if same else left):
            result |= x ^ y
        return same and result == 0
    return __pymodule__("hmac", HMAC=HMAC, new=new, digest=digest, compare_digest=compare_digest, digest_size=None)

__module_hmac = __load_hmac()
)py";