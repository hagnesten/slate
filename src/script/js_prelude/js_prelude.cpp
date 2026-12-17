#include "script/js_prelude/js_prelude.h"

const char* const script::js_prelude_source = R"js(
function Object(value) {
  if (value === null || value === undefined) return {};
  return value;
}
Object.prototype = {};
Object.keys = __js_keys;
Object.values = __js_values;
Object.entries = __js_entries;
Object.assign = __js_assign;
Object.freeze = function (target) { return __lock__(target, 3); };
Object.seal = function (target) { return __lock__(target, 2); };
Object.preventExtensions = function (target) { return __lock__(target, 1); };
Object.isFrozen = function (target) { return __locked__(target) >= 3; };
Object.isSealed = function (target) { return __locked__(target) >= 2; };
Object.isExtensible = function (target) { return __locked__(target) < 1; };
Object.create = function (proto, properties) {
  if (proto !== null && typeof proto !== "object" && typeof proto !== "function") throw new TypeError("Object prototype may only be an Object or null: " + String(proto));
  const made = __make_object__(proto);
  if (properties !== undefined) Object.defineProperties(made, properties);
  return made;
};
Object.getPrototypeOf = function (target) {
  if (Array.isArray(target)) return Array.prototype;
  if (typeof target === "string") return String.prototype;
  if (typeof target === "number") return Number.prototype;
  if (typeof target === "boolean") return Boolean.prototype;
  if (typeof target === "function") return Function.prototype;
  const found = __proto_of__(target);
  return found === null ? Object.prototype : found;
};
Object.setPrototypeOf = function (target, proto) { return __set_proto__(target, proto); };
Object.defineProperty = function (target, key, descriptor) {
  if (descriptor === null || typeof descriptor !== "object") throw new TypeError("Property description must be an object: " + String(descriptor));
  const current = __own__(target, key);
  const accessor = "get" in descriptor || "set" in descriptor;
  const enumerable = "enumerable" in descriptor ? !!descriptor.enumerable : current !== undefined && current.enumerable;
  const writable = "writable" in descriptor ? !!descriptor.writable : current !== undefined && current.writable === true;
  const configurable = "configurable" in descriptor ? !!descriptor.configurable : current !== undefined && current.configurable;
  const flags = ("value" in descriptor ? 1 : 0) | (accessor ? 2 : 0) | (enumerable ? 0 : 4) | (accessor || writable ? 0 : 8) | (configurable ? 0 : 16);
  return __define__(target, key, descriptor.get, descriptor.set, descriptor.value, flags);
};
Object.defineProperties = function (target, all) {
  for (const key of Object.keys(all)) Object.defineProperty(target, key, all[key]);
  return target;
};
Object.getOwnPropertyDescriptor = function (target, key) { return __own__(target, key); };
Object.getOwnPropertyNames = function (target) { return __own__(target, false); };
Object.getOwnPropertySymbols = function (target) { return __own__(target, true); };
Object.getOwnPropertyDescriptors = function (target) {
  const out = {};
  for (const key of Object.getOwnPropertyNames(target)) out[key] = __own__(target, key);
  return out;
};
Object.is = function (a, b) {
  if (a !== a && b !== b) return true;
  if (a === 0 && b === 0) return 1 / a === 1 / b;
  return a === b;
};
Object.hasOwn = function (target, key) { return __own__(target, key) !== undefined; };
Object.fromEntries = function (entries) {
  const out = {};
  for (const [key, value] of entries) out[key] = value;
  return out;
};
Object.groupBy = function (items, pick) {
  const out = {};
  let at = 0;
  for (const item of items) {
    const key = pick(item, at++);
    if (!Object.hasOwn(out, key)) out[key] = [];
    out[key].push(item);
  }
  return out;
};
Object.prototype.hasOwnProperty = function (key) { return __own__(this, key) !== undefined; };
Object.prototype.isPrototypeOf = function (other) {
  let walk = __proto_of__(other);
  while (walk !== null) {
    if (walk === this) return true;
    walk = __proto_of__(walk);
  }
  return false;
};
Object.prototype.propertyIsEnumerable = function (key) {
  const found = __own__(this, key);
  return found !== undefined && found.enumerable;
};
Object.prototype.toString = function () {
  if (this === undefined) return "[object Undefined]";
  if (this === null) return "[object Null]";
  if (Array.isArray(this)) return "[object Array]";
  if (typeof this === "string") return "[object String]";
  if (typeof this === "number") return "[object Number]";
  if (typeof this === "boolean") return "[object Boolean]";
  if (typeof this === "function") return "[object Function]";
  if (this instanceof Error) return "[object Error]";
  const tag = this[Symbol.toStringTag];
  return "[object " + (typeof tag === "string" ? tag : this instanceof Date ? "Date" : this instanceof RegExp ? "RegExp" : "Object") + "]";
};
Object.prototype.toLocaleString = function () { return String(this); };
Object.prototype.valueOf = function () { return this; };

function Function() { throw new Error("new Function() is not supported; write the function in the script"); }
Function.prototype = {};
Function.prototype.bind = function (self, ...early) {
  const target = this;
  return function (...late) { return target.apply(self, [...early, ...late]); };
};
Function.prototype.call = function (self, ...given) { return __invoke__(this, "call", [self, ...given]); };
Function.prototype.apply = function (self, given) { return __invoke__(this, "apply", [self, given]); };
Function.prototype.toString = function () { return "function " + this.name + "() { [native code] }"; };

function Boolean(value) { return __js_Boolean(value); }
Boolean.prototype = {};
Boolean.prototype.toString = function () { return this ? "true" : "false"; };
Boolean.prototype.valueOf = function () { return this; };

function Number(value) { return arguments.length === 0 ? 0 : __js_Number(value); }
Number.EPSILON = 2.220446049250313e-16;
Number.MAX_SAFE_INTEGER = 9007199254740991;
Number.MIN_SAFE_INTEGER = -9007199254740991;
Number.MAX_VALUE = 1.7976931348623157e+308;
Number.MIN_VALUE = 5e-324;
Number.POSITIVE_INFINITY = Infinity;
Number.NEGATIVE_INFINITY = -Infinity;
Number.NaN = NaN;
Number.isInteger = __js_isInteger;
Number.isSafeInteger = function (value) { return Number.isInteger(value) && Math.abs(value) <= 9007199254740991; };
Number.isFinite = function (value) { return typeof value === "number" && isFinite(value); };
Number.isNaN = function (value) { return typeof value === "number" && value !== value; };
Number.parseFloat = parseFloat;
Number.parseInt = parseInt;
Number.prototype = {};
Number.prototype.valueOf = function () { return this; };

function BigInt(value) {
  if (new.target !== undefined) throw new TypeError("BigInt is not a constructor");
  return __to_big__(value);
}
BigInt.prototype = {};
BigInt.prototype.toString = function (radix) { return __big_text__(this, radix); };
BigInt.prototype.valueOf = function () { return this; };
BigInt.asUintN = function (bits, value) {
  const size = 2n ** BigInt(bits);
  const rest = value % size;
  return rest < 0n ? rest + size : rest;
};
BigInt.asIntN = function (bits, value) {
  if (bits === 0) return 0n;
  const size = 2n ** BigInt(bits);
  const rest = BigInt.asUintN(bits, value);
  return rest >= size / 2n ? rest - size : rest;
};

function String(value) { return arguments.length === 0 ? "" : __js_String(value); }
String.fromCharCode = function (...codes) { return __from_codes__(codes, false); };
String.fromCodePoint = function (...codes) { return __from_codes__(codes, true); };
String.raw = function (strings, ...values) {
  const raw = strings.raw;
  let out = "";
  for (let i = 0; i < raw.length; i++) {
    out += raw[i];
    if (i < values.length && i + 1 < raw.length) out += String(values[i]);
  }
  return out;
};
String.prototype = {};
String.prototype.at = function (index) {
  const i = Math.trunc(index) || 0;
  const at = i < 0 ? this.length + i : i;
  return at < 0 || at >= this.length ? undefined : this[at];
};
String.prototype.codePointAt = function (index) { return __code_point__(this, index === undefined ? 0 : Math.trunc(index) || 0); };
String.prototype.concat = function (...parts) {
  let out = String(this);
  for (const part of parts) out += String(part);
  return out;
};
String.prototype.substr = function (start, length) {
  const size = this.length;
  let from = Math.trunc(start) || 0;
  from = from < 0 ? Math.max(size + from, 0) : Math.min(from, size);
  const count = length === undefined ? size - from : Math.min(Math.max(Math.trunc(length) || 0, 0), size - from);
  return this.slice(from, from + count);
};
String.prototype.localeCompare = function (other) { return __collate__(String(this), String(other)); };
String.prototype.normalize = function (form) { return __normalize__(String(this), form === undefined ? "NFC" : String(form)); };
String.prototype.toLocaleUpperCase = function () { return this.toUpperCase(); };
String.prototype.toLocaleLowerCase = function () { return this.toLowerCase(); };
String.prototype.trimLeft = function () { return this.trimStart(); };
String.prototype.trimRight = function () { return this.trimEnd(); };
String.prototype.isWellFormed = function () { return true; };
String.prototype.toWellFormed = function () { return String(this); };
String.prototype.toString = function () { return String(this); };
String.prototype.valueOf = function () { return String(this); };

function Array(...items) {
  if (items.length === 1 && typeof items[0] === "number") {
    const size = items[0];
    if (size !== Math.floor(size) || size < 0 || size > 4294967295) throw new RangeError("Invalid array length");
    const made = [];
    made.length = size;
    return made;
  }
  return items;
}
Array.isArray = __js_isArray;
Array.from = __js_from;
Array.of = function (...items) { return items; };
Array.prototype = {};
Array.prototype.at = function (index) {
  const i = Math.trunc(index) || 0;
  return this[i < 0 ? this.length + i : i];
};
Array.prototype.findLast = function (test, self) {
  for (let i = this.length - 1; i >= 0; i--) if (test.call(self, this[i], i, this)) return this[i];
  return undefined;
};
Array.prototype.findLastIndex = function (test, self) {
  for (let i = this.length - 1; i >= 0; i--) if (test.call(self, this[i], i, this)) return i;
  return -1;
};
Array.prototype.flatMap = function (pick, self) {
  const out = [];
  for (let i = 0; i < this.length; i++) {
    const made = pick.call(self, this[i], i, this);
    if (Array.isArray(made)) out.push(...made); else out.push(made);
  }
  return out;
};
Array.prototype.keys = function () { return new __Iterator(this.map((item, i) => i), "Array Iterator"); };
Array.prototype.values = function () { return new __Iterator(this.slice(), "Array Iterator"); };
Array.prototype.entries = function () { return new __Iterator(this.map((item, i) => [i, item]), "Array Iterator"); };
Array.prototype.copyWithin = function (target, start, end) {
  const size = this.length;
  const place = (value, fallback) => {
    const i = value === undefined ? fallback : Math.trunc(value) || 0;
    return i < 0 ? Math.max(size + i, 0) : Math.min(i, size);
  };
  const to = place(target, 0);
  const from = place(start, 0);
  const last = place(end, size);
  const moved = this.slice(from, last);
  for (let i = 0; i < moved.length && to + i < size; i++) this[to + i] = moved[i];
  return this;
};
Array.prototype.toSorted = function (compare) { return this.slice().sort(compare); };
Array.prototype.toReversed = function () { return this.slice().reverse(); };
Array.prototype.toSpliced = function (...given) {
  const copy = this.slice();
  copy.splice(...given);
  return copy;
};
Array.prototype.with = function (index, value) {
  const copy = this.slice();
  const i = index < 0 ? copy.length + index : index;
  if (i < 0 || i >= copy.length) throw new RangeError("Invalid index : " + index);
  copy[i] = value;
  return copy;
};
Array.prototype.reduceRight = function (combine, ...start) {
  let i = this.length - 1;
  let total;
  if (start.length > 0) {
    total = start[0];
  } else {
    if (i < 0) throw new TypeError("Reduce of empty array with no initial value");
    total = this[i--];
  }
  for (; i >= 0; i--) total = combine(total, this[i], i, this);
  return total;
};
Array.prototype.toString = function () { return this.join(","); };
Array.prototype.toLocaleString = function () { return this.map((item) => item === null || item === undefined ? "" : item.toLocaleString()).join(","); };
for (const name of ["push", "pop", "shift", "unshift", "slice", "splice", "concat", "join", "indexOf", "lastIndexOf", "includes", "reverse", "sort", "map", "filter", "forEach", "reduce", "find", "findIndex", "some", "every", "fill", "flat"]) {
  Array.prototype[name] = function (...given) {
    if (__proxy_parts__(this) !== undefined) return __proxy_array_call(this, name, given);
    return __invoke__(Array.isArray(this) ? this : Array.from(this), name, given);
  };
}
for (const name of ["toUpperCase", "toLowerCase", "trim", "trimStart", "trimEnd", "split", "indexOf", "lastIndexOf", "includes", "startsWith", "endsWith", "slice", "substring", "charAt", "charCodeAt", "replace", "replaceAll", "padStart", "padEnd", "repeat", "match", "matchAll", "search"]) {
  String.prototype[name] = function (...given) { return __invoke__(String(this), name, given); };
}
for (const name of ["toFixed", "toPrecision", "toExponential"]) {
  Number.prototype[name] = function (...given) { return __invoke__(Number(this), name, given); };
}
Number.prototype.toString = function (radix) { return __invoke__(Number(this), "toString", [radix]); };

const __ae = {
  clean(given) {
    for (const key of Object.keys(given)) {
      if (given[key] === undefined) delete given[key];
    }
    return given;
  },
  hex(color) {
    if (color === undefined || typeof color === "string") return color;
    const digits = "0123456789abcdef";
    let out = "#";
    for (let i = 0; i < 3; i++) {
      const part = Math.round(Math.min(1, Math.max(0, color[i] ?? 0)) * 255);
      out += digits[Math.floor(part / 16)] + digits[part % 16];
    }
    return out;
  },
  names: {
    "position": "position", "adbe position": "position",
    "scale": "scale", "adbe scale": "scale",
    "rotation": "rotation", "z rotation": "rotation", "adbe rotate z": "rotation",
    "opacity": "opacity", "adbe opacity": "opacity",
    "anchor point": "anchor", "anchor": "anchor", "adbe anchor point": "anchor"
  },
  property(name) {
    const found = __ae.names[String(name).toLowerCase()];
    if (found === undefined) throw new Error(`Property "${name}" is not supported yet; use position, scale, rotation, opacity or anchor point`);
    return found;
  },
  comps() {
    return slate.comp_list().compositions;
  },
  comp(name) {
    const found = __ae.comps().find((each) => each.name === name);
    if (found === undefined) throw new Error(`Composition "${name}" no longer exists`);
    return found;
  }
};

class Property {
  constructor(layer, name, shown) {
    this.layer = layer;
    this.matchName = name;
    this.name = shown;
  }
  where(extra) {
    return __ae.clean({ comp: this.layer.containingComp.name, layer: this.layer.name, property: this.matchName, ...extra });
  }
  get value() {
    return this.valueAtTime(undefined);
  }
  get numKeys() {
    return slate.property_get(this.where({})).keys;
  }
  valueAtTime(time) {
    const read = slate.property_get(this.where({ time })).value;
    return read.length === 1 ? read[0] : read;
  }
  setValue(value) {
    slate.property_set(this.where({ value }));
  }
  setValueAtTime(time, value) {
    slate.key_add(this.where({ time, value }));
  }
  setValuesAtTimes(times, values) {
    times.forEach((time, i) => this.setValueAtTime(time, values[i]));
  }
}

class PropertyGroup {
  constructor(layer) {
    this.layer = layer;
    this.name = "Transform";
    this.matchName = "ADBE Transform Group";
  }
  property(name) {
    return new Property(this.layer, __ae.property(name), String(name));
  }
  get position() { return this.property("Position"); }
  get scale() { return this.property("Scale"); }
  get rotation() { return this.property("Rotation"); }
  get opacity() { return this.property("Opacity"); }
  get anchorPoint() { return this.property("Anchor Point"); }
}

class Layer {
  constructor(comp, name) {
    this.containingComp = comp;
    this.__name = name;
  }
  get name() {
    return this.__name;
  }
  set name(next) {
    slate.layer_rename({ comp: this.containingComp.name, layer: this.__name, name: next });
    this.__name = next;
  }
  get index() {
    return slate.layer_list({ comp: this.containingComp.name }).layers.find((each) => each.name === this.__name).index;
  }
  get transform() {
    return new PropertyGroup(this);
  }
  get position() { return this.transform.position; }
  get scale() { return this.transform.scale; }
  get rotation() { return this.transform.rotation; }
  get opacity() { return this.transform.opacity; }
  get anchorPoint() { return this.transform.anchorPoint; }
  property(name) {
    const key = String(name).toLowerCase();
    if (key === "transform" || key === "adbe transform group") return this.transform;
    return this.transform.property(name);
  }
  remove() {
    slate.layer_remove({ comp: this.containingComp.name, layer: this.__name });
  }
}

class LayerCollection {
  constructor(comp) {
    this.comp = comp;
  }
  get length() {
    return slate.layer_list({ comp: this.comp.name }).layers.length;
  }
  addSolid(color, name, width, height) {
    const made = slate.layer_add_solid(__ae.clean({ comp: this.comp.name, name, color: __ae.hex(color), width, height }));
    return new Layer(this.comp, made.name);
  }
  addText(text) {
    const made = slate.layer_add_text({ comp: this.comp.name, text: String(text ?? "") });
    return new Layer(this.comp, made.name);
  }
  addShape() {
    const made = slate.layer_add_shape({ comp: this.comp.name });
    return new Layer(this.comp, made.name);
  }
}

class CompItem {
  constructor(name) {
    this.name = name;
    this.layers = new LayerCollection(this);
    this.typeName = "Composition";
  }
  get width() { return __ae.comp(this.name).width; }
  get height() { return __ae.comp(this.name).height; }
  get duration() { return __ae.comp(this.name).duration; }
  get frameRate() { return __ae.comp(this.name).rate; }
  get time() { return __ae.comp(this.name).time; }
  get numLayers() { return this.layers.length; }
  layer(which) {
    const all = slate.layer_list({ comp: this.name }).layers;
    const found = typeof which === "number" ? all[which - 1] : all.find((each) => each.name === which);
    return found === undefined ? null : new Layer(this, found.name);
  }
  openInViewer() {
    slate.comp_open({ comp: this.name });
  }
}

class ItemCollection {
  get length() {
    return __ae.comps().length;
  }
  addComp(name, width, height, pixelAspect, duration, frameRate) {
    const made = slate.comp_create(__ae.clean({ name, width, height, duration, rate: frameRate }));
    return new CompItem(made.name ?? name);
  }
}

class Project {
  constructor() {
    this.items = new ItemCollection();
  }
  get numItems() {
    return this.items.length;
  }
  item(index) {
    const found = __ae.comps()[index - 1];
    return found === undefined ? null : new CompItem(found.name);
  }
  get activeItem() {
    const found = __ae.comps().find((each) => each.open);
    return found === undefined ? null : new CompItem(found.name);
  }
}

let __symbol_count = 0;
const __symbol_registry = {};

function Symbol(description) {
  if (new.target !== undefined) throw new TypeError("Symbol is not a constructor");
  __symbol_count++;
  return description === undefined ? __symbol_make__(String(__symbol_count) + "\x03") : __symbol_make__(String(__symbol_count), String(description));
}
Symbol.iterator = __symbol_make__("Symbol.iterator");
Symbol.asyncIterator = __symbol_make__("Symbol.asyncIterator");
Symbol.hasInstance = __symbol_make__("Symbol.hasInstance");
Symbol.toPrimitive = __symbol_make__("Symbol.toPrimitive");
Symbol.toStringTag = __symbol_make__("Symbol.toStringTag");
Symbol.for = function (key) {
  const name = String(key);
  if (!__symbol_registry.hasOwnProperty(name)) __symbol_registry[name] = __symbol_make__("for:" + name, name);
  return __symbol_registry[name];
};
Symbol.keyFor = function (symbol) {
  if (typeof symbol !== "symbol") throw new TypeError(String(symbol) + " is not a symbol");
  for (const name of Object.keys(__symbol_registry)) if (__symbol_registry[name] === symbol) return name;
  return undefined;
};

class __Iterator {
  constructor(items, kind) {
    this.__items = items;
    this.__at = 0;
    this.__kind = kind;
  }
  next() {
    if (this.__at < this.__items.length) return { value: this.__items[this.__at++], done: false };
    this.__at = this.__items.length;
    return { value: undefined, done: true };
  }
  [Symbol.iterator]() { return this; }
  toString() { return "[object " + this.__kind + "]"; }
}

function __list_iterator() {
  return typeof this === "string" ? new __Iterator([...this], "String Iterator") : new __Iterator(this, "Array Iterator");
}

function __self_iterator() { return this; }
function __generator_next(value) { return this.next(value); }
function __generator_return(value) { return this.return(value); }
function __generator_throw(error) { return this.throw(error); }

function* __iterate_object(iterator) {
  let open = false;
  try {
    while (true) {
      const step = iterator.next();
      if (step === null || typeof step !== "object") throw new TypeError("Iterator result " + String(step) + " is not an object");
      if (step.done) return step.value;
      open = true;
      yield step.value;
      open = false;
    }
  } finally {
    if (open && typeof iterator.return === "function") iterator.return();
  }
}

function __take__(source, count, rest) {
  if (Array.isArray(source)) return source;
  if (source === null || source === undefined || typeof source[Symbol.iterator] !== "function") throw new TypeError(String(source) + " is not iterable");
  if (typeof source === "string") return [...source];
  const iterator = source[Symbol.iterator]();
  const out = [];
  while (rest || out.length < count) {
    const step = iterator.next();
    if (step.done) return out;
    out.push(step.value);
  }
  if (typeof iterator.return === "function") iterator.return();
  return out;
}

function __class_init__(made, ...blocks) {
  for (const block of blocks) block.call(made);
  return made;
}

class Map {
  constructor(entries) {
    this.__keys = [];
    this.__values = [];
    if (entries !== undefined && entries !== null) {
      for (const pair of entries) this.set(pair[0], pair[1]);
    }
  }
  __find(key) {
    for (let i = 0; i < this.__keys.length; i++) {
      const held = this.__keys[i];
      if (held === key || (held !== held && key !== key)) return i;
    }
    return -1;
  }
  get size() { return this.__keys.length; }
  get(key) {
    const at = this.__find(key);
    return at < 0 ? undefined : this.__values[at];
  }
  set(key, value) {
    const at = this.__find(key);
    if (at < 0) {
      this.__keys.push(key);
      this.__values.push(value);
    } else {
      this.__values[at] = value;
    }
    return this;
  }
  has(key) { return this.__find(key) >= 0; }
  delete(key) {
    const at = this.__find(key);
    if (at < 0) return false;
    this.__keys.splice(at, 1);
    this.__values.splice(at, 1);
    return true;
  }
  clear() {
    this.__keys = [];
    this.__values = [];
  }
  forEach(callback, self) {
    for (let i = 0; i < this.__keys.length; i++) callback.call(self, this.__values[i], this.__keys[i], this);
  }
  keys() { return new __Iterator(this.__keys.slice(), "Map Iterator"); }
  values() { return new __Iterator(this.__values.slice(), "Map Iterator"); }
  entries() { return new __Iterator(this.__keys.map((key, i) => [key, this.__values[i]]), "Map Entries"); }
  [Symbol.iterator]() { return this.entries(); }
}

Map.groupBy = function (items, pick) {
  const out = new Map();
  let at = 0;
  for (const item of items) {
    const key = pick(item, at++);
    if (!out.has(key)) out.set(key, []);
    out.get(key).push(item);
  }
  return out;
};

const __json_parse = JSON.parse;
const __json_stringify = JSON.stringify;

JSON.parse = function (text, reviver) {
  const made = __json_parse(text);
  if (typeof reviver !== "function") return made;
  const walk = (holder, key) => {
    const item = holder[key];
    if (item !== null && typeof item === "object") {
      for (const inner of Array.isArray(item) ? item.map((each, i) => String(i)) : Object.keys(item)) {
        const changed = walk(item, inner);
        if (changed === undefined) delete item[inner]; else item[inner] = changed;
      }
    }
    return reviver.call(holder, key, item);
  };
  return walk({ "": made }, "");
};

JSON.stringify = function (value, replacer, space) {
  if (typeof replacer !== "function" && !Array.isArray(replacer)) return __json_stringify(value, replacer, space);
  const allowed = Array.isArray(replacer) ? replacer.map((each) => String(each)) : null;
  const walk = (holder, key, item) => {
    if (item !== null && typeof item === "object" && typeof item.toJSON === "function") item = item.toJSON(key);
    if (allowed === null) item = replacer.call(holder, key, item);
    if (item === null || typeof item !== "object") return item;
    if (Array.isArray(item)) return item.map((each, i) => walk(item, String(i), each));
    const out = {};
    for (const inner of allowed === null ? Object.keys(item) : allowed.filter((each) => Object.hasOwn(item, each))) {
      const changed = walk(item, inner, item[inner]);
      if (changed !== undefined && typeof changed !== "function") out[inner] = changed;
    }
    return out;
  };
  return __json_stringify(walk({ "": value }, "", value), null, space);
};

class Set {
  constructor(items) {
    this.__items = [];
    if (items !== undefined && items !== null) {
      for (const item of items) this.add(item);
    }
  }
  __find(item) {
    for (let i = 0; i < this.__items.length; i++) {
      const held = this.__items[i];
      if (held === item || (held !== held && item !== item)) return i;
    }
    return -1;
  }
  get size() { return this.__items.length; }
  add(item) {
    if (this.__find(item) < 0) this.__items.push(item);
    return this;
  }
  has(item) { return this.__find(item) >= 0; }
  delete(item) {
    const at = this.__find(item);
    if (at < 0) return false;
    this.__items.splice(at, 1);
    return true;
  }
  clear() { this.__items = []; }
  forEach(callback, self) {
    for (const item of this.__items.slice()) callback.call(self, item, item, this);
  }
  keys() { return new __Iterator(this.__items.slice(), "Set Iterator"); }
  values() { return new __Iterator(this.__items.slice(), "Set Iterator"); }
  entries() { return new __Iterator(this.__items.map((item) => [item, item]), "Set Entries"); }
  [Symbol.iterator]() { return this.values(); }
}

const __time = {
  months: ["Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"],
  weekdays: ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"],
  pad(number, size) {
    let text = String(Math.abs(number));
    while (text.length < size) text = "0" + text;
    return number < 0 ? "-" + text : text;
  },
  days(year, month, date) {
    const y = month <= 2 ? year - 1 : year;
    const era = Math.floor(y / 400);
    const yoe = y - era * 400;
    const doy = Math.floor((153 * ((month + 9) % 12) + 2) / 5) + date - 1;
    return era * 146097 + yoe * 365 + Math.floor(yoe / 4) - Math.floor(yoe / 100) + doy - 719468;
  },
  civil(day) {
    const z = day + 719468;
    const era = Math.floor(z / 146097);
    const doe = z - era * 146097;
    const yoe = Math.floor((doe - Math.floor(doe / 1460) + Math.floor(doe / 36524) - Math.floor(doe / 146096)) / 365);
    const doy = doe - (365 * yoe + Math.floor(yoe / 4) - Math.floor(yoe / 100));
    const mp = Math.floor((5 * doy + 2) / 153);
    const month = mp < 10 ? mp + 3 : mp - 9;
    return [yoe + era * 400 + (month <= 2 ? 1 : 0), month, doy - Math.floor((153 * mp + 2) / 5) + 1];
  },
  make(year, month, date, hours, minutes, seconds, ms) {
    const parts = [year, month, date, hours, minutes, seconds, ms].map(Number);
    if (parts.some((each) => !isFinite(each))) return NaN;
    const whole = parts.map(Math.trunc);
    const y = whole[0] + Math.floor(whole[1] / 12);
    const m = ((whole[1] % 12) + 12) % 12;
    return __time.days(y, m + 1, 1) * 86400000 + (whole[2] - 1) * 86400000 + whole[3] * 3600000 + whole[4] * 60000 + whole[5] * 1000 + whole[6];
  },
  clip(time) {
    if (!isFinite(time) || Math.abs(time) > 8.64e15) return NaN;
    return Math.trunc(time) + 0;
  },
  fields(time) {
    const day = Math.floor(time / 86400000);
    const rest = time - day * 86400000;
    const [year, month, date] = __time.civil(day);
    return { year, month: month - 1, date, day: (((day + 4) % 7) + 7) % 7, hours: Math.floor(rest / 3600000), minutes: Math.floor(rest / 60000) % 60, seconds: Math.floor(rest / 1000) % 60, ms: rest % 1000 };
  },
  zone() {
    return __date_zone() * 60000;
  },
  parse(text) {
    const found = /^([+-]\d{6}|\d{4})(?:-(\d{2})(?:-(\d{2}))?)?(?:[T ](\d{2}):(\d{2})(?::(\d{2})(?:\.(\d{1,3})\d*)?)?)?\s*(Z|[+-]\d{2}:?\d{2})?$/i.exec(String(text).trim());
    if (found === null) return NaN;
    const year = found[1];
    const month = found[2] ?? "01";
    const date = found[3] ?? "01";
    const hours = found[4];
    const minutes = found[5] ?? "00";
    const seconds = found[6] ?? "00";
    const ms = found[7] ?? "0";
    const zone = found[8];
    const fraction = Number((ms + "00").slice(0, 3));
    const time = __time.make(Number(year), Number(month) - 1, Number(date), Number(hours ?? 0), Number(minutes), Number(seconds), fraction);
    if (Number(month) > 12 || Number(date) > 31 || Number(hours ?? 0) > 24 || Number(minutes) > 59 || Number(seconds) > 59) return NaN;
    if (zone === undefined) return __time.clip(hours === undefined ? time : time - __time.zone());
    if (zone.toUpperCase() === "Z") return __time.clip(time);
    const sign = zone[0] === "-" ? -1 : 1;
    const digits = zone.slice(1).replace(":", "");
    return __time.clip(time - sign * (Number(digits.slice(0, 2)) * 60 + Number(digits.slice(2))) * 60000);
  },
  offset(minutes) {
    const sign = minutes >= 0 ? "+" : "-";
    const size = Math.abs(minutes);
    return sign + __time.pad(Math.floor(size / 60), 2) + __time.pad(size % 60, 2);
  }
};

class Date {
  constructor(...given) {
    if (given.length === 0) {
      this.__t = __date_now();
    } else if (given.length === 1) {
      const one = given[0];
      if (one instanceof Date) this.__t = one.__t;
      else if (typeof one === "string") this.__t = __time.parse(one);
      else this.__t = __time.clip(Number(one));
    } else {
      const [year, month, date = 1, hours = 0, minutes = 0, seconds = 0, ms = 0] = given;
      const full = Number(year) >= 0 && Number(year) <= 99 ? 1900 + Math.trunc(Number(year)) : year;
      this.__t = __time.clip(__time.make(full, month, date, hours, minutes, seconds, ms) - __time.zone());
    }
  }
  static now() { return __date_now(); }
  static UTC(year, month = 0, date = 1, hours = 0, minutes = 0, seconds = 0, ms = 0) {
    const full = Number(year) >= 0 && Number(year) <= 99 ? 1900 + Math.trunc(Number(year)) : year;
    return __time.clip(__time.make(full, month, date, hours, minutes, seconds, ms));
  }
  static parse(text) { return __time.parse(text); }
  getTime() { return this.__t; }
  valueOf() { return this.__t; }
  __local() { return __time.fields(this.__t + __time.zone()); }
  __utc() { return __time.fields(this.__t); }
  __read(local, name) { return isNaN(this.__t) ? NaN : (local ? this.__local() : this.__utc())[name]; }
  getFullYear() { return this.__read(true, "year"); }
  getMonth() { return this.__read(true, "month"); }
  getDate() { return this.__read(true, "date"); }
  getDay() { return this.__read(true, "day"); }
  getHours() { return this.__read(true, "hours"); }
  getMinutes() { return this.__read(true, "minutes"); }
  getSeconds() { return this.__read(true, "seconds"); }
  getMilliseconds() { return this.__read(true, "ms"); }
  getUTCFullYear() { return this.__read(false, "year"); }
  getUTCMonth() { return this.__read(false, "month"); }
  getUTCDate() { return this.__read(false, "date"); }
  getUTCDay() { return this.__read(false, "day"); }
  getUTCHours() { return this.__read(false, "hours"); }
  getUTCMinutes() { return this.__read(false, "minutes"); }
  getUTCSeconds() { return this.__read(false, "seconds"); }
  getUTCMilliseconds() { return this.__read(false, "ms"); }
  getTimezoneOffset() { return isNaN(this.__t) ? NaN : -__date_zone(); }
  setTime(time) { this.__t = __time.clip(Number(time)); return this.__t; }
  __write(local, changes) {
    const now = local ? this.__local() : this.__utc();
    const next = { ...now, ...changes };
    const made = __time.make(next.year, next.month, next.date, next.hours, next.minutes, next.seconds, next.ms);
    this.__t = __time.clip(local ? made - __time.zone() : made);
    return this.__t;
  }
  setFullYear(year, month, date) { return this.__write(true, __ae.clean({ year, month, date })); }
  setMonth(month, date) { return this.__write(true, __ae.clean({ month, date })); }
  setDate(date) { return this.__write(true, { date }); }
  setHours(hours, minutes, seconds, ms) { return this.__write(true, __ae.clean({ hours, minutes, seconds, ms })); }
  setMinutes(minutes, seconds, ms) { return this.__write(true, __ae.clean({ minutes, seconds, ms })); }
  setSeconds(seconds, ms) { return this.__write(true, __ae.clean({ seconds, ms })); }
  setMilliseconds(ms) { return this.__write(true, { ms }); }
  setUTCFullYear(year, month, date) { return this.__write(false, __ae.clean({ year, month, date })); }
  setUTCMonth(month, date) { return this.__write(false, __ae.clean({ month, date })); }
  setUTCDate(date) { return this.__write(false, { date }); }
  setUTCHours(hours, minutes, seconds, ms) { return this.__write(false, __ae.clean({ hours, minutes, seconds, ms })); }
  setUTCMinutes(minutes, seconds, ms) { return this.__write(false, __ae.clean({ minutes, seconds, ms })); }
  setUTCSeconds(seconds, ms) { return this.__write(false, __ae.clean({ seconds, ms })); }
  setUTCMilliseconds(ms) { return this.__write(false, { ms }); }
  toISOString() {
    if (isNaN(this.__t)) throw new RangeError("Invalid time value");
    const f = this.__utc();
    const year = f.year >= 0 && f.year <= 9999 ? __time.pad(f.year, 4) : (f.year < 0 ? "-" : "+") + __time.pad(Math.abs(f.year), 6);
    return `${year}-${__time.pad(f.month + 1, 2)}-${__time.pad(f.date, 2)}T${__time.pad(f.hours, 2)}:${__time.pad(f.minutes, 2)}:${__time.pad(f.seconds, 2)}.${__time.pad(f.ms, 3)}Z`;
  }
  toJSON() { return isNaN(this.__t) ? null : this.toISOString(); }
  toDateString() {
    if (isNaN(this.__t)) return "Invalid Date";
    const f = this.__local();
    return `${__time.weekdays[f.day]} ${__time.months[f.month]} ${__time.pad(f.date, 2)} ${__time.pad(f.year, 4)}`;
  }
  toTimeString() {
    if (isNaN(this.__t)) return "Invalid Date";
    const f = this.__local();
    return `${__time.pad(f.hours, 2)}:${__time.pad(f.minutes, 2)}:${__time.pad(f.seconds, 2)} GMT${__time.offset(__date_zone())}`;
  }
  toString() { return isNaN(this.__t) ? "Invalid Date" : `${this.toDateString()} ${this.toTimeString()}`; }
  toUTCString() {
    if (isNaN(this.__t)) return "Invalid Date";
    const f = this.__utc();
    return `${__time.weekdays[f.day]}, ${__time.pad(f.date, 2)} ${__time.months[f.month]} ${__time.pad(f.year, 4)} ${__time.pad(f.hours, 2)}:${__time.pad(f.minutes, 2)}:${__time.pad(f.seconds, 2)} GMT`;
  }
  toLocaleDateString() {
    if (isNaN(this.__t)) return "Invalid Date";
    const f = this.__local();
    return `${f.month + 1}/${f.date}/${f.year}`;
  }
  toLocaleTimeString() {
    if (isNaN(this.__t)) return "Invalid Date";
    const f = this.__local();
    const hour = f.hours % 12 === 0 ? 12 : f.hours % 12;
    return `${hour}:${__time.pad(f.minutes, 2)}:${__time.pad(f.seconds, 2)} ${f.hours < 12 ? "AM" : "PM"}`;
  }
  toLocaleString() { return isNaN(this.__t) ? "Invalid Date" : `${this.toLocaleDateString()}, ${this.toLocaleTimeString()}`; }
}

const app = {
  project: new Project(),
  version: "Slate",
  beginUndoGroup(name) {},
  endUndoGroup() {}
};

const __jobs = [];
const __unhandled = [];

const __timers = [];
let __timer_count = 0;
let __timer_now = 0;

function __timer_add(callback, delay, given, repeat, immediate) {
  if (typeof callback !== "function") throw new TypeError("The \"callback\" argument must be of type function. Received " + (callback === null ? "null" : typeof callback));
  const wait = immediate ? 0 : Math.max(1, Math.trunc(Number(delay)) || 1);
  __timer_count++;
  __timers.push({ id: __timer_count, due: __timer_now + wait, order: __timer_count, callback, given, repeat, wait });
  return __timer_count;
}

function setTimeout(callback, delay, ...given) { return __timer_add(callback, delay, given, false, false); }
function setInterval(callback, delay, ...given) { return __timer_add(callback, delay, given, true, false); }
function setImmediate(callback, ...given) { return __timer_add(callback, 0, given, false, true); }
function clearTimeout(id) {
  const at = __timers.findIndex((timer) => timer.id === id);
  if (at >= 0) __timers.splice(at, 1);
}
function clearInterval(id) { clearTimeout(id); }
function clearImmediate(id) { clearTimeout(id); }

function __drain() {
  let ran = 0;
  while (ran < 1000000) {
    while (__jobs.length > 0 && ran < 1000000) {
      const job = __jobs.shift();
      job();
      ran++;
    }
    const left = __unhandled.filter((p) => !p.__handled);
    __unhandled.length = 0;
    if (left.length > 0) return { __unhandled: left[0].__value };
    if (__timers.length === 0) break;
    let next = 0;
    for (let i = 1; i < __timers.length; i++) {
      const one = __timers[i];
      const best = __timers[next];
      if (one.due < best.due || (one.due === best.due && one.order < best.order)) next = i;
    }
    const timer = __timers[next];
    __timer_now = Math.max(__timer_now, timer.due);
    if (timer.repeat) {
      __timer_count++;
      timer.due = __timer_now + timer.wait;
      timer.order = __timer_count;
    } else {
      __timers.splice(next, 1);
    }
    timer.callback(...timer.given);
    ran++;
  }
  return ran;
}

function __object_rest__(source, taken) {
  if (source === null || source === undefined) throw new TypeError("Cannot destructure '" + source + "' as it is " + source + ".");
  const out = {};
  for (const key of Object.keys(source)) if (!taken.includes(key)) out[key] = source[key];
  return out;
}

function __template__(cooked, raw) {
  const strings = cooked.slice();
  strings.raw = raw;
  return strings;
}

function queueMicrotask(job) {
  if (typeof job !== "function") throw new TypeError("The callback must be a function");
  __jobs.push(job);
}

class AggregateError extends Error {
  constructor(errors, message) {
    super(message === undefined ? "" : String(message));
    this.name = "AggregateError";
    this.errors = [...errors];
  }
}

class Promise {
  constructor(start) {
    if (typeof start !== "function") throw new TypeError("Promise resolver is not a function");
    this.__state = "pending";
    this.__value = undefined;
    this.__waiting = [];
    this.__handled = false;
    const self = this;
    let settled = false;
    const resolve = (value) => { if (!settled) { settled = true; self.__adopt(value); } };
    const reject = (reason) => { if (!settled) { settled = true; self.__finish("rejected", reason); } };
    try { start(resolve, reject); } catch (e) { reject(e); }
  }
  __adopt(value) {
    if (value === this) { this.__finish("rejected", new TypeError("Chaining cycle detected for promise")); return; }
    if (value !== null && (typeof value === "object" || typeof value === "function")) {
      let then;
      try { then = value.then; } catch (e) { this.__finish("rejected", e); return; }
      if (typeof then === "function") {
        let called = false;
        __jobs.push(() => {
          try {
            then.call(value, (v) => { if (!called) { called = true; this.__adopt(v); } }, (e) => { if (!called) { called = true; this.__finish("rejected", e); } });
          } catch (e) { if (!called) { called = true; this.__finish("rejected", e); } }
        });
        return;
      }
    }
    this.__finish("fulfilled", value);
  }
  __finish(state, value) {
    if (this.__state !== "pending") return;
    this.__state = state;
    this.__value = value;
    const waiting = this.__waiting;
    this.__waiting = [];
    if (state === "rejected" && !this.__handled) __unhandled.push(this);
    for (const each of waiting) this.__schedule(each);
  }
  __schedule(each) {
    __jobs.push(() => {
      const handler = this.__state === "fulfilled" ? each.done : each.failed;
      if (typeof handler !== "function") {
        if (this.__state === "fulfilled") each.resolve(this.__value); else each.reject(this.__value);
        return;
      }
      try { each.resolve(handler(this.__value)); } catch (e) { each.reject(e); }
    });
  }
  then(done, failed) {
    this.__handled = true;
    return new Promise((resolve, reject) => {
      const each = { done, failed, resolve, reject };
      if (this.__state === "pending") this.__waiting.push(each); else this.__schedule(each);
    });
  }
  catch(failed) { return this.then(undefined, failed); }
  finally(last) {
    return this.then(
      (value) => Promise.resolve(typeof last === "function" ? last() : undefined).then(() => value),
      (reason) => Promise.resolve(typeof last === "function" ? last() : undefined).then(() => { throw reason; })
    );
  }
  toString() { return "[object Promise]"; }
  static resolve(value) { return value instanceof Promise ? value : new Promise((resolve) => resolve(value)); }
  static reject(reason) { return new Promise((resolve, reject) => reject(reason)); }
  static all(items) {
    return new Promise((resolve, reject) => {
      const list = [...items];
      const results = list.map(() => undefined);
      let left = list.length;
      if (left === 0) { resolve(results); return; }
      list.forEach((item, i) => Promise.resolve(item).then((v) => { results[i] = v; left--; if (left === 0) resolve(results); }, reject));
    });
  }
  static allSettled(items) {
    return new Promise((resolve, reject) => {
      const list = [...items];
      const results = list.map(() => undefined);
      let left = list.length;
      if (left === 0) { resolve(results); return; }
      const settle = (i, entry) => { results[i] = entry; left--; if (left === 0) resolve(results); };
      list.forEach((item, i) => Promise.resolve(item).then((value) => settle(i, { status: "fulfilled", value }), (reason) => settle(i, { status: "rejected", reason })));
    });
  }
  static race(items) {
    return new Promise((resolve, reject) => { for (const item of items) Promise.resolve(item).then(resolve, reject); });
  }
  static any(items) {
    return new Promise((resolve, reject) => {
      const list = [...items];
      const reasons = list.map(() => undefined);
      let left = list.length;
      if (left === 0) { reject(new AggregateError([], "All promises were rejected")); return; }
      list.forEach((item, i) => Promise.resolve(item).then(resolve, (e) => { reasons[i] = e; left--; if (left === 0) reject(new AggregateError(reasons, "All promises were rejected")); }));
    });
  }
  static withResolvers() {
    const out = {};
    out.promise = new Promise((resolve, reject) => { out.resolve = resolve; out.reject = reject; });
    return out;
  }
}

function __async_run(gen) {
  return new Promise((resolve, reject) => {
    const step = (thrown, input) => {
      let next;
      try { next = thrown ? gen.throw(input) : gen.next(input); } catch (e) { reject(e); return; }
      if (next.done) { resolve(next.value); return; }
      Promise.resolve(next.value).then((v) => step(false, v), (e) => step(true, e));
    };
    step(false, undefined);
  });
}

class __Await { constructor(value) { this.value = value; } }
function __await_box(value) { return new __Await(value); }
class __Delegate { constructor(source) { this.source = source; } }
function __delegate_box(source) { return new __Delegate(source); }

function __async_from_sync(iterator) {
  return {
    next(value) {
      try {
        const step = iterator.next(value);
        return Promise.resolve(step.value).then((v) => ({ value: v, done: step.done === true }));
      } catch (e) { return Promise.reject(e); }
    },
    return(value) {
      try {
        if (typeof iterator.return !== "function") return Promise.resolve({ value, done: true });
        const step = iterator.return(value);
        return Promise.resolve(step.value).then((v) => ({ value: v, done: true }));
      } catch (e) { return Promise.reject(e); }
    }
  };
}

function __async_iterator(source) {
  if (source === null || source === undefined) throw new TypeError(String(source) + " is not async iterable");
  if (typeof source[Symbol.asyncIterator] === "function") return source[Symbol.asyncIterator]();
  if (typeof source[Symbol.iterator] === "function") return __async_from_sync(source[Symbol.iterator]());
  throw new TypeError(String(source) + " is not async iterable");
}

class AsyncGenerator {
  constructor(gen) {
    this.__gen = gen;
    this.__queue = [];
    this.__busy = false;
    this.__over = false;
    this.__inner = null;
  }
  next(value) { return this.__ask("next", value); }
  return(value) { return this.__ask("return", value); }
  throw(error) { return this.__ask("throw", error); }
  [Symbol.asyncIterator]() { return this; }
  toString() { return "[object AsyncGenerator]"; }
  __ask(how, value) {
    return new Promise((resolve, reject) => {
      this.__queue.push({ how, value, resolve, reject });
      if (!this.__busy) this.__pump();
    });
  }
  __pump() {
    while (!this.__busy && this.__queue.length > 0) {
      const ask = this.__queue[0];
      if (!this.__over) {
        this.__busy = true;
        if (this.__inner) this.__forward(ask.how, ask.value); else this.__run(ask.how, ask.value);
        return;
      }
      if (ask.how === "return") {
        this.__busy = true;
        Promise.resolve(ask.value).then((v) => this.__answer(true, { value: v, done: true }), (e) => this.__answer(false, e));
        return;
      }
      this.__queue.shift();
      if (ask.how === "throw") ask.reject(ask.value); else ask.resolve({ value: undefined, done: true });
    }
  }
  __run(how, value) {
    let step;
    try {
      step = how === "next" ? this.__gen.next(value) : how === "throw" ? this.__gen.throw(value) : this.__gen.return(value);
    } catch (e) {
      this.__over = true;
      this.__answer(false, e);
      return;
    }
    if (step.done) {
      this.__over = true;
      Promise.resolve(step.value).then((v) => this.__answer(true, { value: v, done: true }), (e) => this.__answer(false, e));
      return;
    }
    const got = step.value;
    if (got instanceof __Await) {
      Promise.resolve(got.value).then((v) => this.__run("next", v), (e) => this.__run("throw", e));
      return;
    }
    if (got instanceof __Delegate) {
      try { this.__inner = __async_iterator(got.source); } catch (e) { this.__run("throw", e); return; }
      this.__forward("next", undefined);
      return;
    }
    Promise.resolve(got).then((v) => this.__answer(true, { value: v, done: false }), (e) => this.__run("throw", e));
  }
  __forward(how, value) {
    const inner = this.__inner;
    let asked;
    try {
      if (how === "next") {
        asked = inner.next(value);
      } else if (how === "throw") {
        if (typeof inner.throw !== "function") {
          this.__inner = null;
          if (typeof inner.return === "function") inner.return();
          this.__run("throw", new TypeError("The iterator does not provide a 'throw' method"));
          return;
        }
        asked = inner.throw(value);
      } else {
        if (typeof inner.return !== "function") {
          this.__inner = null;
          this.__run("return", value);
          return;
        }
        asked = inner.return(value);
      }
    } catch (e) {
      this.__inner = null;
      this.__run("throw", e);
      return;
    }
    Promise.resolve(asked).then((r) => {
      if (!r.done) { this.__answer(true, { value: r.value, done: false }); return; }
      this.__inner = null;
      this.__run(how === "return" ? "return" : "next", r.value);
    }, (e) => {
      this.__inner = null;
      this.__run("throw", e);
    });
  }
  __answer(ok, result) {
    const ask = this.__queue.shift();
    this.__busy = false;
    if (ok) ask.resolve(result); else ask.reject(result);
    this.__pump();
  }
}

function __async_generator(gen) { return new AsyncGenerator(gen); }

class ArrayBuffer {
  constructor(length) {
    const size = length === undefined ? 0 : Math.trunc(Number(length));
    if (!(size >= 0)) throw new RangeError("Invalid array buffer length");
    return __buffer_make__(size, new.target === undefined ? ArrayBuffer.prototype : new.target.prototype);
  }
  get byteLength() { return __buffer_size__(this); }
  slice(start, end) {
    const size = this.byteLength;
    const place = (value, fallback) => {
      const i = value === undefined ? fallback : Math.trunc(value) || 0;
      return i < 0 ? Math.max(size + i, 0) : Math.min(i, size);
    };
    const from = place(start, 0);
    const count = Math.max(place(end, size) - from, 0);
    const out = new ArrayBuffer(count);
    __buffer_copy__(this, from, out, 0, count);
    return out;
  }
  static isView(value) { return __view_info__(value) !== null; }
}

const __typed_names = ["Int8Array", "Uint8Array", "Uint8ClampedArray", "Int16Array", "Uint16Array", "Int32Array", "Uint32Array", "Float32Array", "Float64Array", "BigInt64Array", "BigUint64Array"];
const __typed_sizes = [1, 1, 1, 2, 2, 4, 4, 4, 8, 8, 8];

function __typed_new__(kind, first, second, third, target) {
  const size = __typed_sizes[kind];
  const proto = target.prototype;
  if (first instanceof ArrayBuffer) {
    const offset = second === undefined ? 0 : Math.trunc(Number(second)) || 0;
    if (offset % size !== 0) throw new RangeError("start offset of " + __typed_names[kind] + " should be a multiple of " + size);
    const room = first.byteLength - offset;
    if (third === undefined && room % size !== 0) throw new RangeError("byte length of " + __typed_names[kind] + " should be a multiple of " + size);
    const length = third === undefined ? room / size : Math.trunc(Number(third)) || 0;
    if (offset < 0 || length < 0 || offset + length * size > first.byteLength) throw new RangeError("Invalid typed array length: " + length);
    return __view_make__(kind, first, offset, length, proto);
  }
  if (first === undefined || first === null || typeof first !== "object") {
    const length = first === undefined || first === null ? 0 : Number(first);
    if (!(length >= 0) || length !== Math.trunc(length)) throw new RangeError("Invalid typed array length: " + String(first));
    return __view_make__(kind, new ArrayBuffer(length * size), 0, length, proto);
  }
  const items = Array.from(first);
  const made = __view_make__(kind, new ArrayBuffer(items.length * size), 0, items.length, proto);
  for (let i = 0; i < items.length; i++) made[i] = items[i];
  return made;
}

class __TypedArray {
  get length() { const info = __view_info__(this); return info === null ? 0 : info[3]; }
  get byteLength() { const info = __view_info__(this); return info === null ? 0 : info[3] * __typed_sizes[info[0]]; }
  get byteOffset() { const info = __view_info__(this); return info === null ? 0 : info[2]; }
  get buffer() { const info = __view_info__(this); return info === null ? undefined : info[1]; }
  get BYTES_PER_ELEMENT() { return __typed_sizes[__view_info__(this)[0]]; }
  __like(length) { return new this.constructor(length); }
  [Symbol.iterator]() { return this.values(); }
  values() { return new __Iterator(Array.from({ length: this.length }, (item, i) => this[i]), "Array Iterator"); }
  keys() { return new __Iterator(Array.from({ length: this.length }, (item, i) => i), "Array Iterator"); }
  entries() { return new __Iterator(Array.from({ length: this.length }, (item, i) => [i, this[i]]), "Array Iterator"); }
  at(index) { const i = Math.trunc(index) || 0; return this[i < 0 ? this.length + i : i]; }
  set(source, offset) {
    const start = offset === undefined ? 0 : Math.trunc(offset);
    const items = Array.from(source);
    if (start < 0 || start + items.length > this.length) throw new RangeError("offset is out of bounds");
    for (let i = 0; i < items.length; i++) this[start + i] = items[i];
  }
  subarray(begin, end) {
    const size = this.length;
    const place = (value, fallback) => {
      const i = value === undefined ? fallback : Math.trunc(value) || 0;
      return i < 0 ? Math.max(size + i, 0) : Math.min(i, size);
    };
    const from = place(begin, 0);
    const count = Math.max(place(end, size) - from, 0);
    return new this.constructor(this.buffer, this.byteOffset + from * this.BYTES_PER_ELEMENT, count);
  }
  slice(begin, end) {
    const part = this.subarray(begin, end);
    const out = this.__like(part.length);
    for (let i = 0; i < part.length; i++) out[i] = part[i];
    return out;
  }
  fill(value, begin, end) {
    const size = this.length;
    const from = begin === undefined ? 0 : begin < 0 ? Math.max(size + begin, 0) : Math.min(begin, size);
    const to = end === undefined ? size : end < 0 ? Math.max(size + end, 0) : Math.min(end, size);
    for (let i = from; i < to; i++) this[i] = value;
    return this;
  }
  map(pick, self) {
    const out = this.__like(this.length);
    for (let i = 0; i < this.length; i++) out[i] = pick.call(self, this[i], i, this);
    return out;
  }
  filter(test, self) {
    const kept = [];
    for (let i = 0; i < this.length; i++) if (test.call(self, this[i], i, this)) kept.push(this[i]);
    return new this.constructor(kept);
  }
  forEach(visit, self) { for (let i = 0; i < this.length; i++) visit.call(self, this[i], i, this); }
  reduce(combine, ...start) { return Array.from(this).reduce(combine, ...start); }
  reduceRight(combine, ...start) { return Array.from(this).reduceRight(combine, ...start); }
  join(gap) { return Array.from(this).join(gap); }
  indexOf(item, from) { return Array.from(this).indexOf(item, from); }
  lastIndexOf(item, ...from) { return Array.from(this).lastIndexOf(item, ...from); }
  includes(item, from) { return Array.from(this).includes(item, from); }
  find(test, self) { return Array.from(this).find(test, self); }
  findIndex(test, self) { return Array.from(this).findIndex(test, self); }
  findLast(test, self) { return Array.from(this).findLast(test, self); }
  findLastIndex(test, self) { return Array.from(this).findLastIndex(test, self); }
  some(test, self) { return Array.from(this).some(test, self); }
  every(test, self) { return Array.from(this).every(test, self); }
  reverse() {
    const items = Array.from(this).reverse();
    for (let i = 0; i < items.length; i++) this[i] = items[i];
    return this;
  }
  sort(compare) {
    const items = Array.from(this).sort(compare === undefined ? (a, b) => (a < b ? -1 : a > b ? 1 : 0) : compare);
    for (let i = 0; i < items.length; i++) this[i] = items[i];
    return this;
  }
  copyWithin(target, start, end) {
    const items = Array.from(this).copyWithin(target, start, end);
    for (let i = 0; i < items.length; i++) this[i] = items[i];
    return this;
  }
  toSorted(compare) { return this.slice().sort(compare); }
  toReversed() { return this.slice().reverse(); }
  with(index, value) {
    const copy = this.slice();
    const i = index < 0 ? copy.length + index : index;
    if (i < 0 || i >= copy.length) throw new RangeError("Invalid typed array index");
    copy[i] = value;
    return copy;
  }
  toString() { return this.join(","); }
  toLocaleString() { return Array.from(this).toLocaleString(); }
}

class Int8Array extends __TypedArray { constructor(a, b, c) { return __typed_new__(0, a, b, c, new.target ?? Int8Array); } }
class Uint8Array extends __TypedArray { constructor(a, b, c) { return __typed_new__(1, a, b, c, new.target ?? Uint8Array); } }
class Uint8ClampedArray extends __TypedArray { constructor(a, b, c) { return __typed_new__(2, a, b, c, new.target ?? Uint8ClampedArray); } }
class Int16Array extends __TypedArray { constructor(a, b, c) { return __typed_new__(3, a, b, c, new.target ?? Int16Array); } }
class Uint16Array extends __TypedArray { constructor(a, b, c) { return __typed_new__(4, a, b, c, new.target ?? Uint16Array); } }
class Int32Array extends __TypedArray { constructor(a, b, c) { return __typed_new__(5, a, b, c, new.target ?? Int32Array); } }
class Uint32Array extends __TypedArray { constructor(a, b, c) { return __typed_new__(6, a, b, c, new.target ?? Uint32Array); } }
class Float32Array extends __TypedArray { constructor(a, b, c) { return __typed_new__(7, a, b, c, new.target ?? Float32Array); } }
class Float64Array extends __TypedArray { constructor(a, b, c) { return __typed_new__(8, a, b, c, new.target ?? Float64Array); } }
class BigInt64Array extends __TypedArray { constructor(a, b, c) { return __typed_new__(9, a, b, c, new.target ?? BigInt64Array); } }
class BigUint64Array extends __TypedArray { constructor(a, b, c) { return __typed_new__(10, a, b, c, new.target ?? BigUint64Array); } }
const __typed_classes = [Int8Array, Uint8Array, Uint8ClampedArray, Int16Array, Uint16Array, Int32Array, Uint32Array, Float32Array, Float64Array, BigInt64Array, BigUint64Array];
for (let i = 0; i < __typed_classes.length; i++) {
  __typed_classes[i].BYTES_PER_ELEMENT = __typed_sizes[i];
  __typed_classes[i].from = function (items, pick) { return new this(pick === undefined ? Array.from(items) : Array.from(items, pick)); };
  __typed_classes[i].of = function (...items) { return new this(items); };
}

class DataView {
  constructor(buffer, offset, length) {
    if (!(buffer instanceof ArrayBuffer)) throw new TypeError("First argument to DataView constructor must be an ArrayBuffer");
    const start = offset === undefined ? 0 : Math.trunc(Number(offset)) || 0;
    const size = length === undefined ? buffer.byteLength - start : Math.trunc(Number(length)) || 0;
    if (start < 0 || start > buffer.byteLength) throw new RangeError("Start offset " + start + " is outside the bounds of the buffer");
    if (size < 0 || start + size > buffer.byteLength) throw new RangeError("Invalid DataView length " + size);
    return __view_make__(-1, buffer, start, size, new.target === undefined ? DataView.prototype : new.target.prototype);
  }
  get buffer() { return __view_info__(this)[1]; }
  get byteOffset() { return __view_info__(this)[2]; }
  get byteLength() { return __view_info__(this)[3]; }
  getInt8(at) { return __typed_read__(this, at, 0, false); }
  getUint8(at) { return __typed_read__(this, at, 1, false); }
  getInt16(at, little) { return __typed_read__(this, at, 3, !!little); }
  getUint16(at, little) { return __typed_read__(this, at, 4, !!little); }
  getInt32(at, little) { return __typed_read__(this, at, 5, !!little); }
  getUint32(at, little) { return __typed_read__(this, at, 6, !!little); }
  getFloat32(at, little) { return __typed_read__(this, at, 7, !!little); }
  getFloat64(at, little) { return __typed_read__(this, at, 8, !!little); }
  getBigInt64(at, little) { return __typed_read__(this, at, 9, !!little); }
  getBigUint64(at, little) { return __typed_read__(this, at, 10, !!little); }
  setInt8(at, value) { __typed_write__(this, at, 0, value, false); }
  setUint8(at, value) { __typed_write__(this, at, 1, value, false); }
  setInt16(at, value, little) { __typed_write__(this, at, 3, value, !!little); }
  setUint16(at, value, little) { __typed_write__(this, at, 4, value, !!little); }
  setInt32(at, value, little) { __typed_write__(this, at, 5, value, !!little); }
  setUint32(at, value, little) { __typed_write__(this, at, 6, value, !!little); }
  setFloat32(at, value, little) { __typed_write__(this, at, 7, value, !!little); }
  setFloat64(at, value, little) { __typed_write__(this, at, 8, value, !!little); }
  setBigInt64(at, value, little) { __typed_write__(this, at, 9, value, !!little); }
  setBigUint64(at, value, little) { __typed_write__(this, at, 10, value, !!little); }
}

class TextEncoder {
  get encoding() { return "utf-8"; }
  encode(text) { return new Uint8Array(__text_buffer__(text === undefined ? "" : String(text), ArrayBuffer.prototype)); }
  encodeInto(text, target) {
    const bytes = this.encode(text);
    const written = Math.min(bytes.length, target.length);
    for (let i = 0; i < written; i++) target[i] = bytes[i];
    return { read: String(text).length, written };
  }
}

class TextDecoder {
  constructor(label) {
    const name = label === undefined ? "utf-8" : String(label).toLowerCase();
    if (name !== "utf-8" && name !== "utf8") throw new RangeError("The \"" + label + "\" encoding is not supported");
  }
  get encoding() { return "utf-8"; }
  decode(bytes) { return bytes === undefined ? "" : __bytes_text__(bytes); }
}

function __capture_stack(target) {
  if (target !== null && typeof target === "object") target.stack = String(target);
}

class DOMException extends Error {
  constructor(message, name) {
    super(message === undefined ? "" : String(message));
    this.name = name === undefined ? "Error" : String(name);
  }
}

class WeakMap {
  #items = new Map();
  constructor(entries) {
    if (entries !== undefined && entries !== null) for (const [key, value] of entries) this.set(key, value);
  }
  #check(key) {
    if (key === null || (typeof key !== "object" && typeof key !== "function" && typeof key !== "symbol")) throw new TypeError("Invalid value used as weak map key");
  }
  get(key) { return this.#items.get(key); }
  set(key, value) {
    this.#check(key);
    this.#items.set(key, value);
    return this;
  }
  has(key) { return this.#items.has(key); }
  delete(key) { return this.#items.delete(key); }
}

class WeakSet {
  #items = new Set();
  constructor(items) {
    if (items !== undefined && items !== null) for (const item of items) this.add(item);
  }
  add(item) {
    if (item === null || (typeof item !== "object" && typeof item !== "function" && typeof item !== "symbol")) throw new TypeError("Invalid value used in weak set");
    this.#items.add(item);
    return this;
  }
  has(item) { return this.#items.has(item); }
  delete(item) { return this.#items.delete(item); }
}

class WeakRef {
  #target;
  constructor(target) {
    if (target === null || (typeof target !== "object" && typeof target !== "function" && typeof target !== "symbol")) throw new TypeError("WeakRef: invalid target");
    this.#target = target;
  }
  deref() { return this.#target; }
}

class FinalizationRegistry {
  #cleanup;
  constructor(cleanup) {
    if (typeof cleanup !== "function") throw new TypeError("FinalizationRegistry: cleanup must be callable");
    this.#cleanup = cleanup;
  }
  register(target, held, token) {}
  unregister(token) { return false; }
}

function structuredClone(value) {
  const seen = new Map();
  const copy = (item) => {
    if (typeof item === "function" || typeof item === "symbol") throw new DOMException(String(item) + " could not be cloned.", "DataCloneError");
    if (item === null || typeof item !== "object") return item;
    if (seen.has(item)) return seen.get(item);
    if (Array.isArray(item)) {
      const out = [];
      seen.set(item, out);
      for (const each of item) out.push(copy(each));
      return out;
    }
    if (item instanceof Date) return new Date(item.getTime());
    if (item instanceof Map) {
      const out = new Map();
      seen.set(item, out);
      for (const [key, each] of item) out.set(copy(key), copy(each));
      return out;
    }
    if (item instanceof Set) {
      const out = new Set();
      seen.set(item, out);
      for (const each of item) out.add(copy(each));
      return out;
    }
    if (item instanceof Error) {
      const out = new Error(item.message);
      out.name = item.name;
      return out;
    }
    if (typeof item.source === "string" && typeof item.flags === "string" && typeof item.test === "function") return new RegExp(item.source, item.flags);
    const out = {};
    seen.set(item, out);
    for (const key of Object.keys(item)) out[key] = copy(item[key]);
    return out;
  };
  return copy(value);
}

function encodeURIComponent(text) { return __uri__(String(text), 0); }
function encodeURI(text) { return __uri__(String(text), 1); }
function decodeURIComponent(text) { return __uri__(String(text), 2); }
function decodeURI(text) { return __uri__(String(text), 3); }
function escape(text) { return __uri__(String(text), 4); }
function unescape(text) { return __uri__(String(text), 5); }
function btoa(text) {
  const made = __base64__(String(text), 0);
  if (made === null) throw new DOMException("Invalid character", "InvalidCharacterError");
  return made;
}
function atob(text) {
  const made = __base64__(String(text), 1);
  if (made === null) throw new DOMException("The string to be decoded is not correctly encoded.", "InvalidCharacterError");
  return made;
}

const __char = String.fromCharCode;
const __nbsp = __char(0xa0);
const __narrow = __char(0x202f);
const __en_months = ["January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"];
const __en_days = ["Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"];
const __locales = {
  en: { group: ",", decimal: ".", before: true, gap: "", and: "and", or: "or", comma: true, date: "mdy", sep: "/", pad: false, h12: true, months: __en_months, days: __en_days },
  "en-GB": { group: ",", decimal: ".", before: true, gap: "", and: "and", or: "or", comma: false, date: "dmy", sep: "/", pad: true, h12: false, months: __en_months, days: __en_days },
  "en-IN": { group: ",", decimal: ".", before: true, gap: "", and: "and", or: "or", comma: true, date: "dmy", sep: "/", pad: false, h12: true, months: __en_months, days: __en_days, lakh: true },
  de: { group: ".", decimal: ",", before: false, gap: __nbsp, and: "und", or: "oder", comma: false, date: "dmy", sep: ".", pad: false, h12: false, months: ["Januar", "Februar", "M" + __char(0xe4) + "rz", "April", "Mai", "Juni", "Juli", "August", "September", "Oktober", "November", "Dezember"], days: ["Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"] },
  fr: { group: __narrow, decimal: ",", before: false, gap: __nbsp, and: "et", or: "ou", comma: false, date: "dmy", sep: "/", pad: true, h12: false, months: ["janvier", "f" + __char(0xe9) + "vrier", "mars", "avril", "mai", "juin", "juillet", "ao" + __char(0xfb) + "t", "septembre", "octobre", "novembre", "d" + __char(0xe9) + "cembre"], days: ["dimanche", "lundi", "mardi", "mercredi", "jeudi", "vendredi", "samedi"] },
  es: { group: ".", decimal: ",", before: false, gap: __nbsp, and: "y", or: "o", comma: false, date: "dmy", sep: "/", pad: false, h12: false, months: ["enero", "febrero", "marzo", "abril", "mayo", "junio", "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"], days: ["domingo", "lunes", "martes", "mi" + __char(0xe9) + "rcoles", "jueves", "viernes", "s" + __char(0xe1) + "bado"] },
  it: { group: ".", decimal: ",", before: false, gap: __nbsp, and: "e", or: "o", comma: false, date: "dmy", sep: "/", pad: false, h12: false, months: __en_months, days: __en_days },
  pt: { group: ".", decimal: ",", before: true, gap: __nbsp, and: "e", or: "ou", comma: false, date: "dmy", sep: "/", pad: true, h12: false, months: __en_months, days: __en_days },
  nl: { group: ".", decimal: ",", before: true, gap: __nbsp, and: "en", or: "of", comma: false, date: "dmy", sep: "-", pad: false, h12: false, months: __en_months, days: __en_days },
  sv: { group: __nbsp, decimal: ",", before: false, gap: __nbsp, and: "och", or: "eller", comma: false, date: "ymd", sep: "-", pad: true, h12: false, months: __en_months, days: __en_days },
  ja: { group: ",", decimal: ".", before: true, gap: "", and: "and", or: "or", comma: true, date: "ymd", sep: "/", pad: false, h12: false, months: __en_months, days: __en_days },
  zh: { group: ",", decimal: ".", before: true, gap: "", and: "and", or: "or", comma: true, date: "ymd", sep: "/", pad: false, h12: false, months: __en_months, days: __en_days }
};

function __canonical_locale(given) {
  const pieces = String(given).split(/[-_]/);
  if (pieces[0] === "" || !/^[a-zA-Z]{2,8}$/.test(pieces[0])) throw new RangeError("Incorrect locale information provided");
  return pieces.map((piece, index) => {
    if (index === 0) return piece.toLowerCase();
    if (/^[a-zA-Z]{2}$/.test(piece)) return piece.toUpperCase();
    if (/^[a-zA-Z]{4}$/.test(piece)) return piece[0].toUpperCase() + piece.slice(1).toLowerCase();
    return piece.toLowerCase();
  }).join("-");
}

function __locale_name(locales) {
  const asked = Array.isArray(locales) ? locales[0] : locales;
  if (asked === undefined) return "en-US";
  const name = __canonical_locale(asked);
  if (__locales[name] !== undefined) return name;
  const language = name.split("-")[0].toLowerCase();
  if (__locales[language] !== undefined) return name;
  return "en-US";
}

function __locale_data(name) {
  if (__locales[name] !== undefined) return __locales[name];
  const language = name.split("-")[0].toLowerCase();
  return __locales[language] !== undefined ? __locales[language] : __locales.en;
}

function __group_digits(whole, data) {
  if (data.lakh && whole.length > 3) {
    const tail = whole.slice(-3);
    let head = whole.slice(0, -3);
    const parts = [];
    while (head.length > 2) {
      parts.unshift(head.slice(-2));
      head = head.slice(0, -2);
    }
    if (head.length > 0) parts.unshift(head);
    return parts.join(data.group) + data.group + tail;
  }
  let out = "";
  for (let i = 0; i < whole.length; i++) {
    if (i > 0 && (whole.length - i) % 3 === 0) out += data.group;
    out += whole[i];
  }
  return out;
}

const __currency_signs = { USD: "$", EUR: __char(0x20ac), GBP: __char(0xa3), JPY: __char(0xa5), CNY: "CN" + __char(0xa5), INR: __char(0x20b9), CAD: "CA$", AUD: "A$", CHF: "CHF", SEK: "SEK", KRW: __char(0x20a9), BRL: "R$", MXN: "MX$" };
const __currency_names = { USD: ["US dollar", "US dollars"], EUR: ["euro", "euros"], GBP: ["British pound", "British pounds"], JPY: ["Japanese yen", "Japanese yen"] };
const __local_currency_signs = { ja: { JPY: __char(0xffe5) }, zh: { CNY: __char(0xa5) }, sv: { SEK: "kr" }, "en-IN": { INR: __char(0x20b9) }, "en-CA": { CAD: "$" }, "en-AU": { AUD: "$" } };
const __unit_marks = { kilometer: [" km"], meter: [" m"], centimeter: [" cm"], millimeter: [" mm"], mile: [" mi"], foot: [" ft"], inch: [" in"], kilogram: [" kg"], gram: [" g"], pound: [" lb"], liter: [" L"], milliliter: [" mL"], second: [" sec"], millisecond: [" ms"], minute: [" min"], hour: [" hr"], day: [" day", " days"], week: [" wk", " wks"], month: [" mth", " mths"], year: [" yr", " yrs"], byte: [" byte"], kilobyte: [" kB"], megabyte: [" MB"], gigabyte: [" GB"], terabyte: [" TB"], percent: ["%"], degree: [" deg"], celsius: [__char(0xb0) + "C"], fahrenheit: [__char(0xb0) + "F"], "kilometer-per-hour": [" km/h"], "mile-per-hour": [" mph"], "meter-per-second": [" m/s"] };
function __unit_text(unit, size, display) {
  if (display === "long") {
    const words = unit.split("-per-");
    const first = Math.abs(size) === 1 ? words[0] : words[0] + "s";
    return " " + (words.length > 1 ? first + " per " + words[1] : first);
  }
  if (display === "narrow") {
    const mark = __unit_marks[unit];
    return mark === undefined ? " " + unit : mark[0].trim();
  }
  const mark = __unit_marks[unit];
  if (mark === undefined) return " " + unit;
  return Math.abs(size) !== 1 && mark.length > 1 ? mark[1] : mark[0];
}

class __NumberFormat {
  constructor(locales, options) {
    const given = options === undefined ? {} : options;
    this.__locale = __locale_name(locales);
    this.__data = __locale_data(this.__locale);
    this.__style = given.style === undefined ? "decimal" : given.style;
    this.__currency = given.currency === undefined ? undefined : String(given.currency).toUpperCase();
    if (this.__style === "currency" && this.__currency === undefined) throw new TypeError("Currency code is required with currency style.");
    this.__display = given.currencyDisplay === undefined ? "symbol" : given.currencyDisplay;
    this.__notation = given.notation === undefined ? "standard" : given.notation;
    this.__grouping = given.useGrouping === undefined ? true : given.useGrouping !== false;
    this.__sign = given.signDisplay === undefined ? "auto" : given.signDisplay;
    this.__unit = given.unit;
    this.__unit_display = given.unitDisplay === undefined ? "short" : given.unitDisplay;
    if (this.__style === "unit" && this.__unit === undefined) throw new TypeError("Unit is required with unit style.");
    const money = this.__style === "currency" ? (this.__currency === "JPY" || this.__currency === "KRW" ? 0 : 2) : -1;
    this.__least = given.minimumFractionDigits !== undefined ? given.minimumFractionDigits : money >= 0 ? money : 0;
    this.__most = given.maximumFractionDigits !== undefined ? Math.max(given.maximumFractionDigits, this.__least) : money >= 0 ? Math.max(money, this.__least) : this.__style === "percent" ? Math.max(0, this.__least) : Math.max(3, this.__least);
    this.__integers = given.minimumIntegerDigits === undefined ? 1 : given.minimumIntegerDigits;
    this.__significant = given.maximumSignificantDigits;
  }
  __digits(size, big) {
    if (big !== undefined) {
      let whole = big;
      while (whole.length < this.__integers) whole = "0" + whole;
      return this.__least > 0 ? whole + "." + "0".repeat(this.__least) : whole;
    }
    if (this.__significant !== undefined && size !== 0) {
      const text = Math.abs(size).toPrecision(this.__significant);
      return Number(text).toString().includes("e") ? text : String(Number(text));
    }
    const fixed = Math.abs(size).toFixed(this.__most);
    let [whole, fraction] = fixed.split(".");
    fraction = fraction === undefined ? "" : fraction;
    while (fraction.length > this.__least && fraction.endsWith("0")) fraction = fraction.slice(0, -1);
    while (whole.length < this.__integers) whole = "0" + whole;
    return fraction.length > 0 ? whole + "." + fraction : whole;
  }
  formatToParts(number) {
    const data = this.__data;
    const parts = [];
    let size = Number(number);
    let big = undefined;
    if (typeof number === "bigint" && this.__style !== "percent" && this.__notation !== "compact") big = (number < 0n ? -number : number).toString();
    else if (Math.abs(size) >= 1e21 && isFinite(size) && this.__notation !== "compact") big = BigInt(Math.abs(size) * (this.__style === "percent" ? 100 : 1)).toString();
    if (this.__style === "percent") size *= 100;
    const negative = size < 0 || Object.is(size, -0);
    let suffix = "";
    if (this.__notation === "compact" && isFinite(size) && Math.abs(size) >= 1000) {
      const steps = [[1e12, "T"], [1e9, "B"], [1e6, "M"], [1e3, "K"]];
      for (const [limit, letter] of steps) {
        if (Math.abs(size) >= limit) {
          size = size / limit;
          suffix = letter;
          break;
        }
      }
      const scaled = Math.abs(size);
      size = (size < 0 ? -1 : 1) * Number(scaled >= 100 ? scaled.toFixed(0) : scaled.toPrecision(2));
    }
    const zero = isFinite(size) && /^[0.]*$/.test(this.__digits(size, big));
    const quiet = this.__sign === "never" || (zero && (this.__sign === "exceptZero" || this.__sign === "negative"));
    const showSign = quiet ? "" : negative ? "-" : this.__sign === "always" || (this.__sign === "exceptZero" && !zero) ? "+" : "";
    if (showSign !== "") parts.push({ type: showSign === "-" ? "minusSign" : "plusSign", value: showSign });
    const symbol = this.__style === "currency" ? (this.__display === "code" ? this.__currency : this.__display === "name" ? "" : this.__sign_for()) : "";
    if (symbol !== "" && data.before) {
      parts.push({ type: "currency", value: symbol });
      if (this.__display === "code") parts.push({ type: "literal", value: __nbsp });
    }
    if (!isFinite(size)) {
      parts.push(size !== size ? { type: "nan", value: "NaN" } : { type: "infinity", value: __char(0x221e) });
    } else {
      const text = this.__digits(size, big);
      const [whole, fraction] = text.split(".");
      const grouped = this.__grouping && whole.length > (this.__locale.startsWith("es") ? 4 : 3) ? __group_digits(whole, data) : whole;
      const chunks = grouped.split(data.group);
      for (let i = 0; i < chunks.length; i++) {
        if (i > 0) parts.push({ type: "group", value: data.group });
        parts.push({ type: "integer", value: chunks[i] });
      }
      if (fraction !== undefined) {
        parts.push({ type: "decimal", value: data.decimal });
        parts.push({ type: "fraction", value: fraction });
      }
    }
    if (suffix !== "") parts.push({ type: "compact", value: suffix });
    if (this.__style === "percent") {
      if (data.gap !== "") parts.push({ type: "literal", value: data.gap });
      parts.push({ type: "percentSign", value: "%" });
    }
    if (this.__style === "unit") {
      const mark = __unit_text(this.__unit, size, this.__unit_display);
      if (mark.startsWith(" ")) parts.push({ type: "literal", value: " " }, { type: "unit", value: mark.slice(1) });
      else parts.push({ type: "unit", value: mark });
    }
    if (symbol !== "" && !data.before) parts.push({ type: "literal", value: data.gap }, { type: "currency", value: symbol });
    if (this.__style === "currency" && this.__display === "name") {
      const names = __currency_names[this.__currency] ?? [this.__currency, this.__currency];
      parts.push({ type: "literal", value: " " }, { type: "currency", value: Math.abs(size) === 1 ? names[0] : names[1] });
    }
    return parts;
  }
  __sign_for() {
    const local = __local_currency_signs[this.__locale] ?? __local_currency_signs[this.__locale.split("-")[0]];
    if (local !== undefined && local[this.__currency] !== undefined) return local[this.__currency];
    return __currency_signs[this.__currency] ?? this.__currency;
  }
  format(number) { return this.formatToParts(number).map((part) => part.value).join(""); }
  formatRange(start, end) { return this.format(start) + __char(0x2013) + this.format(end); }
  resolvedOptions() {
    return { locale: this.__locale, numberingSystem: "latn", style: this.__style, currency: this.__currency, minimumIntegerDigits: this.__integers, minimumFractionDigits: this.__least, maximumFractionDigits: this.__most, useGrouping: this.__grouping ? "auto" : false, notation: this.__notation, signDisplay: this.__sign };
  }
}

class __DateTimeFormat {
  constructor(locales, options) {
    this.__locale = __locale_name(locales);
    this.__data = __locale_data(this.__locale);
    const given = options === undefined ? {} : options;
    const any = ["weekday", "year", "month", "day", "hour", "minute", "second", "dateStyle", "timeStyle"].some((key) => given[key] !== undefined);
    this.__options = any ? { ...given } : { ...given, year: "numeric", month: "numeric", day: "numeric" };
    this.__utc = given.timeZone !== undefined && String(given.timeZone).toUpperCase() === "UTC";
  }
  __fields(date) {
    const when = date === undefined ? new Date() : date instanceof Date ? date : new Date(date);
    if (isNaN(when.getTime())) throw new RangeError("Invalid time value");
    const utc = this.__utc;
    return { year: utc ? when.getUTCFullYear() : when.getFullYear(), month: utc ? when.getUTCMonth() : when.getMonth(), day: utc ? when.getUTCDate() : when.getDate(), weekday: utc ? when.getUTCDay() : when.getDay(), hour: utc ? when.getUTCHours() : when.getHours(), minute: utc ? when.getUTCMinutes() : when.getMinutes(), second: utc ? when.getUTCSeconds() : when.getSeconds() };
  }
  formatToParts(date) {
    const f = this.__fields(date);
    const data = this.__data;
    const o = { ...this.__options };
    if (o.dateStyle !== undefined) {
      if (o.dateStyle === "full") Object.assign(o, { weekday: "long", year: "numeric", month: "long", day: "numeric" });
      else if (o.dateStyle === "long") Object.assign(o, { year: "numeric", month: "long", day: "numeric" });
      else if (o.dateStyle === "medium") Object.assign(o, { year: "numeric", month: "short", day: "numeric" });
      else Object.assign(o, { year: "2-digit", month: "numeric", day: "numeric" });
    }
    if (o.timeStyle !== undefined) Object.assign(o, o.timeStyle === "short" ? { hour: "numeric", minute: "2-digit" } : { hour: "numeric", minute: "2-digit", second: "2-digit" });
    const pad = (n) => (n < 10 ? "0" + n : String(n));
    const parts = [];
    const add = (type, value) => parts.push({ type, value });
    const named = o.month === "long" || o.month === "short" || o.month === "narrow";
    const monthText = o.month === "long" ? data.months[f.month] : o.month === "short" ? data.months[f.month].slice(0, 3) : o.month === "narrow" ? data.months[f.month][0] : o.month === "2-digit" || data.pad ? pad(f.month + 1) : String(f.month + 1);
    const dayText = o.day === "2-digit" || (data.pad && !named) ? pad(f.day) : String(f.day);
    const yearText = o.year === "2-digit" ? pad(f.year % 100) : String(f.year);
    if (o.weekday !== undefined) {
      const day = data.days[f.weekday];
      add("weekday", o.weekday === "long" ? day : o.weekday === "short" ? day.slice(0, 3) : day[0]);
      if (o.year !== undefined || o.month !== undefined || o.day !== undefined) add("literal", ", ");
    }
    if (named) {
      const english = data === __locales.en || data.months === __en_months && data.date === "mdy";
      if (english) {
        if (o.month !== undefined) add("month", monthText);
        if (o.day !== undefined) { add("literal", " "); add("day", dayText); }
        if (o.year !== undefined) { add("literal", o.day !== undefined ? ", " : " "); add("year", yearText); }
      } else {
        if (o.day !== undefined) { add("day", dayText); add("literal", data.sep === "." ? ". " : " "); }
        if (o.month !== undefined) add("month", monthText);
        if (o.year !== undefined) { add("literal", " "); add("year", yearText); }
      }
    } else if (o.year !== undefined || o.month !== undefined || o.day !== undefined) {
      const order = data.date.split("");
      const pieces = { y: ["year", yearText, o.year], m: ["month", monthText, o.month], d: ["day", dayText, o.day] };
      let first = true;
      for (const letter of order) {
        const [type, value, wanted] = pieces[letter];
        if (wanted === undefined) continue;
        if (!first) add("literal", data.sep);
        add(type, value);
        first = false;
      }
    }
    if (o.hour !== undefined || o.minute !== undefined || o.second !== undefined) {
      if (parts.length > 0) add("literal", ", ");
      const h12 = o.hour12 !== undefined ? o.hour12 : data.h12;
      const hour = h12 ? (f.hour % 12 === 0 ? 12 : f.hour % 12) : f.hour;
      if (o.hour !== undefined) add("hour", o.hour === "2-digit" || (!h12 && o.minute !== undefined) ? pad(hour) : String(hour));
      if (o.minute !== undefined) { add("literal", ":"); add("minute", pad(f.minute)); }
      if (o.second !== undefined) { add("literal", ":"); add("second", pad(f.second)); }
      if (h12 && o.hour !== undefined) { add("literal", __narrow); add("dayPeriod", f.hour < 12 ? "AM" : "PM"); }
    }
    return parts;
  }
  format(date) { return this.formatToParts(date).map((part) => part.value).join(""); }
  resolvedOptions() { return { locale: this.__locale, calendar: "gregory", numberingSystem: "latn", timeZone: this.__utc ? "UTC" : "local", ...this.__options }; }
}

class __Collator {
  constructor(locales, options) {
    const given = options === undefined ? {} : options;
    this.__locale = __locale_name(locales);
    this.__numeric = given.numeric === true;
    this.__sensitivity = given.sensitivity === undefined ? "variant" : given.sensitivity;
    this.compare = (a, b) => this.__compare(String(a), String(b));
  }
  __segments(a, b) {
    if (!this.__numeric) return __collate__(a, b);
    const left = a.match(/\d+|\D+/g) ?? [];
    const right = b.match(/\d+|\D+/g) ?? [];
    for (let i = 0; i < Math.min(left.length, right.length); i++) {
      const x = left[i];
      const y = right[i];
      if (/^\d/.test(x) && /^\d/.test(y)) {
        const difference = Number(x) - Number(y);
        if (difference !== 0) return difference < 0 ? -1 : 1;
      } else {
        const order = __collate__(x, y);
        if (order !== 0) return order;
      }
    }
    return left.length === right.length ? 0 : left.length < right.length ? -1 : 1;
  }
  __compare(a, b) {
    const bare = (text) => text.normalize("NFD").replace(/\p{M}/gu, "");
    const order = this.__segments(bare(a).toLowerCase(), bare(b).toLowerCase());
    if (order !== 0 || this.__sensitivity === "base") return order;
    if (this.__sensitivity === "case") return this.__segments(bare(a), bare(b));
    const accent = this.__segments(a.toLowerCase(), b.toLowerCase());
    if (accent !== 0 || this.__sensitivity === "accent") return accent;
    return this.__segments(a, b);
  }
  resolvedOptions() { return { locale: this.__locale, usage: "sort", sensitivity: this.__sensitivity, numeric: this.__numeric }; }
}

class __PluralRules {
  constructor(locales, options) {
    this.__locale = __locale_name(locales);
    this.__type = options !== undefined && options.type === "ordinal" ? "ordinal" : "cardinal";
  }
  select(number) {
    const n = Math.abs(Number(number));
    const language = this.__locale.split("-")[0];
    if (language === "ja" || language === "zh") return "other";
    if (this.__type === "ordinal") {
      if (language !== "en") return "other";
      const tens = n % 100;
      if (tens >= 11 && tens <= 13) return "other";
      return n % 10 === 1 ? "one" : n % 10 === 2 ? "two" : n % 10 === 3 ? "few" : "other";
    }
    if (language === "fr") return n < 2 ? "one" : "other";
    return n === 1 ? "one" : "other";
  }
  resolvedOptions() { return { locale: this.__locale, type: this.__type }; }
}

class __ListFormat {
  constructor(locales, options) {
    this.__locale = __locale_name(locales);
    this.__data = __locale_data(this.__locale);
    const given = options === undefined ? {} : options;
    this.__type = given.type === undefined ? "conjunction" : given.type;
    this.__style = given.style === undefined ? "long" : given.style;
  }
  format(items) {
    const list = Array.from(items, (item) => String(item));
    if (list.length === 0) return "";
    if (list.length === 1) return list[0];
    if (this.__type === "unit") return list.join(this.__style === "narrow" ? " " : ", ");
    const word = this.__type === "disjunction" ? this.__data.or : this.__style === "long" ? this.__data.and : "&";
    if (list.length === 2) return list[0] + " " + word + " " + list[1];
    return list.slice(0, -1).join(", ") + (this.__data.comma && this.__type === "conjunction" ? ", " : this.__data.comma ? ", " : " ") + word + " " + list[list.length - 1];
  }
}

class __RelativeTimeFormat {
  constructor(locales, options) {
    this.__locale = __locale_name(locales);
    this.__numeric = options !== undefined && options.numeric === "auto" ? "auto" : "always";
  }
  format(value, unit) {
    const name = String(unit).replace(/s$/, "");
    const units = ["second", "minute", "hour", "day", "week", "month", "quarter", "year"];
    if (!units.includes(name)) throw new RangeError("Invalid unit argument for format() '" + unit + "'");
    const n = Number(value);
    if (this.__numeric === "auto") {
      if (n === 0) return name === "day" ? "today" : name === "second" ? "now" : "this " + name;
      if (n === 1) return name === "day" ? "tomorrow" : "next " + name;
      if (n === -1) return name === "day" ? "yesterday" : "last " + name;
    }
    const size = Math.abs(n);
    const label = size === 1 ? name : name + "s";
    const shown = new __NumberFormat(this.__locale).format(size);
    return n < 0 || Object.is(n, -0) ? shown + " " + label + " ago" : "in " + shown + " " + label;
  }
}

const Intl = {
  NumberFormat: function (locales, options) { return new __NumberFormat(locales, options); },
  DateTimeFormat: function (locales, options) { return new __DateTimeFormat(locales, options); },
  Collator: function (locales, options) { return new __Collator(locales, options); },
  PluralRules: function (locales, options) { return new __PluralRules(locales, options); },
  ListFormat: function (locales, options) { return new __ListFormat(locales, options); },
  RelativeTimeFormat: function (locales, options) { return new __RelativeTimeFormat(locales, options); },
  getCanonicalLocales(locales) {
    const names = (Array.isArray(locales) ? locales : locales === undefined ? [] : [locales]).map(__canonical_locale);
    return names.filter((name, index) => names.indexOf(name) === index);
  },
  supportedValuesOf(key) {
    if (key === "currency") return Object.keys(__currency_signs).sort();
    if (key === "unit") return Object.keys(__unit_marks).sort();
    if (key === "timeZone") return ["UTC"];
    if (key === "calendar") return ["gregory"];
    if (key === "numberingSystem") return ["latn"];
    if (key === "collation") return ["default"];
    throw new RangeError("Invalid key : " + key);
  }
};

Number.prototype.toLocaleString = function (locales, options) { return new __NumberFormat(locales, options).format(Number(this)); };
BigInt.prototype.toLocaleString = function (locales, options) { return new __NumberFormat(locales, options).format(this); };
Date.prototype.toLocaleDateString = function (locales, options) {
  if (isNaN(this.getTime())) return "Invalid Date";
  return new __DateTimeFormat(locales, options === undefined ? { year: "numeric", month: "numeric", day: "numeric" } : options).format(this);
};
Date.prototype.toLocaleTimeString = function (locales, options) {
  if (isNaN(this.getTime())) return "Invalid Date";
  return new __DateTimeFormat(locales, options === undefined ? { hour: "numeric", minute: "2-digit", second: "2-digit" } : options).format(this);
};
Date.prototype.toLocaleString = function (locales, options) {
  if (isNaN(this.getTime())) return "Invalid Date";
  return new __DateTimeFormat(locales, options === undefined ? { year: "numeric", month: "numeric", day: "numeric", hour: "numeric", minute: "2-digit", second: "2-digit" } : options).format(this);
};

function __is_object(value) { return (typeof value === "object" && value !== null) || typeof value === "function"; }
function __property_key(key) { return typeof key === "symbol" ? key : String(key); }
function __reflect_check(target, verb) {
  if (!__is_object(target)) throw new TypeError("Reflect." + verb + " called on non-object");
}
function __prototype_walk(walk, wanted) {
  for (let depth = 0; depth < 1000 && walk !== null && walk !== undefined; depth++) {
    if (walk === wanted) return true;
    if (walk === Object.prototype) return false;
    walk = Object.getPrototypeOf(walk);
  }
  return false;
}

function Proxy(target, handler) {
  if (new.target === undefined) throw new TypeError("Constructor Proxy requires 'new'");
  if (!__is_object(target) || !__is_object(handler)) throw new TypeError("Cannot create proxy with a non-object as target or handler");
  return __proxy_make__(target, handler);
}
Proxy.revocable = function (target, handler) {
  const proxy = new Proxy(target, handler);
  return { proxy, revoke() { __proxy_revoke__(proxy); } };
};

const __boolean_traps = ["has", "set", "deleteProperty", "defineProperty", "isExtensible", "preventExtensions", "setPrototypeOf"];
const __array_mutators = ["push", "pop", "shift", "unshift", "splice", "reverse", "sort", "fill", "copyWithin"];

function __proxy_run(proxy, verb, a, b, c) {
  const checked = verb === "keys" || verb === "plain" ? "ownKeys" : verb === "iterate" || verb === "hasInstance" ? "get" : verb === "instanceOf" ? "getPrototypeOf" : verb;
  const [target, handler] = __proxy_parts__(proxy, checked);
  if (verb === "keys") {
    const out = [];
    for (const key of __proxy_run(proxy, "ownKeys")) {
      if (typeof key !== "string") continue;
      const found = __proxy_run(proxy, "getOwnPropertyDescriptor", key);
      if (found === undefined || !found.enumerable) continue;
      out.push(a === 0 ? key : a === 1 ? proxy[key] : [key, proxy[key]]);
    }
    return out;
  }
  if (verb === "plain") {
    if (Array.isArray(target)) {
      const out = [];
      for (let i = 0; i < proxy.length; i++) out.push(proxy[i]);
      return out;
    }
    const out = {};
    for (const [key, value] of __proxy_run(proxy, "keys", 2)) out[key] = value;
    return out;
  }
  if (verb === "iterate") {
    const method = proxy[Symbol.iterator];
    if (typeof method !== "function") return proxy;
    if (!Array.isArray(target)) return method.call(proxy);
    const out = [];
    for (let i = 0; i < proxy.length; i++) out.push(proxy[i]);
    return out;
  }
  if (verb === "instanceOf") {
    if (typeof a !== "function") throw new TypeError("Right-hand side of 'instanceof' is not callable");
    return __prototype_walk(__proxy_run(proxy, "getPrototypeOf"), a.prototype);
  }
  if (verb === "hasInstance") {
    if (typeof proxy !== "function") throw new TypeError("Right-hand side of 'instanceof' is not callable");
    return __is_object(a) && __prototype_walk(Object.getPrototypeOf(a), proxy.prototype);
  }
  const trap = handler[verb];
  if (trap !== undefined && trap !== null) {
    if (typeof trap !== "function") throw new TypeError(String(trap) + " returned for property '" + verb + "' of object '#<Object>' is not a function");
    const result = trap.call(handler, target, a, b, c);
    if (verb === "get") {
      const own = Object.getOwnPropertyDescriptor(target, a);
      if (own !== undefined && own.configurable === false && own.writable === false && !Object.is(own.value, result)) throw new TypeError("'get' on proxy: property '" + String(a) + "' is a read-only and non-configurable data property on the proxy target but the proxy did not return its actual value (expected '" + String(own.value) + "' but got '" + String(result) + "')");
      return result;
    }
    if (verb === "has" && !result) {
      const own = Object.getOwnPropertyDescriptor(target, a);
      if (own !== undefined && own.configurable === false) throw new TypeError("'has' on proxy: trap returned falsish for property '" + String(a) + "' which exists in the proxy target as non-configurable");
    }
    if (__boolean_traps.includes(verb)) return !!result;
    if (verb === "ownKeys") {
      if (!__is_object(result)) throw new TypeError("CreateListFromArrayLike called on non-object");
      const keys = Array.from(result);
      for (const key of keys) if (typeof key !== "string" && typeof key !== "symbol") throw new TypeError(String(key) + " is not a valid property name");
      return keys;
    }
    if (verb === "construct" && !__is_object(result)) throw new TypeError("proxy [[Construct]] must return an object");
    if (verb === "getPrototypeOf" && result !== null && !__is_object(result)) throw new TypeError("'getPrototypeOf' on proxy: trap returned neither object nor null");
    if (verb === "getOwnPropertyDescriptor") {
      if (result === undefined) return undefined;
      if (!__is_object(result)) throw new TypeError("'getOwnPropertyDescriptor' on proxy: trap returned neither object nor undefined for property '" + String(a) + "'");
      if ("get" in result || "set" in result) return { get: result.get, set: result.set, enumerable: !!result.enumerable, configurable: !!result.configurable };
      return { value: result.value, writable: !!result.writable, enumerable: !!result.enumerable, configurable: !!result.configurable };
    }
    return result;
  }
  switch (verb) {
    case "get": return Reflect.get(target, a, b);
    case "set": return Reflect.set(target, a, b, c);
    case "has": return a in target;
    case "deleteProperty": return delete target[a];
    case "ownKeys": return Reflect.ownKeys(target);
    case "apply": return Reflect.apply(target, a, b);
    case "construct": return Reflect.construct(target, a, b === proxy ? target : b);
    case "getPrototypeOf": return Object.getPrototypeOf(target);
    case "setPrototypeOf": return Reflect.setPrototypeOf(target, a);
    case "getOwnPropertyDescriptor": return Object.getOwnPropertyDescriptor(target, a);
    case "defineProperty": return Reflect.defineProperty(target, a, b);
    case "isExtensible": return Object.isExtensible(target);
    case "preventExtensions": return Reflect.preventExtensions(target);
  }
  return undefined;
}

function __proxy_array_call(proxy, name, given) {
  const copy = Array.from(proxy);
  const result = __invoke__(copy, name, given);
  if (!__array_mutators.includes(name)) return result;
  for (let i = 0; i < copy.length; i++) proxy[i] = copy[i];
  proxy.length = copy.length;
  return result === copy ? proxy : result;
}

const Reflect = {
  get(target, key, receiver) {
    __reflect_check(target, "get");
    const name = __property_key(key);
    if (__proxy_parts__(target) !== undefined) return __proxy_run(target, "get", name, receiver === undefined ? target : receiver);
    if (receiver === undefined || receiver === target) return target[name];
    let walk = target;
    for (let depth = 0; depth < 1000 && __is_object(walk) && !Array.isArray(walk) && typeof walk !== "function"; depth++) {
      if (__proxy_parts__(walk) !== undefined) return __proxy_run(walk, "get", name, receiver);
      const found = __own__(walk, name);
      if (found !== undefined) return "get" in found || "set" in found ? (found.get === undefined ? undefined : found.get.call(receiver)) : found.value;
      walk = __proto_of__(walk);
    }
    return target[name];
  },
  set(target, key, value, receiver) {
    __reflect_check(target, "set");
    const name = __property_key(key);
    const self = receiver === undefined ? target : receiver;
    if (__proxy_parts__(target) !== undefined) return __proxy_run(target, "set", name, value, self);
    let walk = target;
    for (let depth = 0; depth < 1000 && __is_object(walk) && !Array.isArray(walk) && typeof walk !== "function"; depth++) {
      if (__proxy_parts__(walk) !== undefined) return __proxy_run(walk, "set", name, value, self);
      const found = __own__(walk, name);
      if (found !== undefined) {
        if ("get" in found || "set" in found) {
          if (found.set === undefined) return false;
          found.set.call(self, value);
          return true;
        }
        if (found.writable === false) return false;
        break;
      }
      walk = __proto_of__(walk);
    }
    const into = __proxy_parts__(self) !== undefined ? target : self;
    if (!__is_object(into) || Object.isFrozen(into)) return false;
    if (!Object.isExtensible(into) && __own__(into, name) === undefined) return false;
    into[name] = value;
    return true;
  },
  has(target, key) {
    __reflect_check(target, "has");
    return __property_key(key) in target;
  },
  deleteProperty(target, key) {
    __reflect_check(target, "deleteProperty");
    return delete target[__property_key(key)];
  },
  ownKeys(target) {
    __reflect_check(target, "ownKeys");
    if (__proxy_parts__(target) !== undefined) return __proxy_run(target, "ownKeys");
    return [...__own__(target, false), ...__own__(target, true)];
  },
  apply(target, self, args) {
    if (typeof target !== "function") throw new TypeError("Function.prototype.apply was called on " + (__is_object(target) ? "#<Object>" : String(target)) + ", which is " + (target === null ? "null" : typeof target) + " and not a function");
    if (!__is_object(args)) throw new TypeError("CreateListFromArrayLike called on non-object");
    const list = Array.from(args);
    if (__proxy_parts__(target) !== undefined) return __proxy_run(target, "apply", self, list);
    return __invoke__(target, "apply", [self, list]);
  },
  construct(target, args, newTarget) {
    if (typeof target !== "function") throw new TypeError(String(target) + " is not a constructor");
    if (!__is_object(args)) throw new TypeError("CreateListFromArrayLike called on non-object");
    const list = Array.from(args);
    const wanted = newTarget === undefined ? target : newTarget;
    if (__proxy_parts__(target) !== undefined) return __proxy_run(target, "construct", list, wanted);
    const made = new target(...list);
    if (wanted !== target && __is_object(made)) Object.setPrototypeOf(made, wanted.prototype);
    return made;
  },
  getPrototypeOf(target) {
    __reflect_check(target, "getPrototypeOf");
    return Object.getPrototypeOf(target);
  },
  setPrototypeOf(target, proto) {
    __reflect_check(target, "setPrototypeOf");
    if (proto !== null && !__is_object(proto)) throw new TypeError("Object prototype may only be an Object or null: " + String(proto));
    if (__proxy_parts__(target) !== undefined) return __proxy_run(target, "setPrototypeOf", proto);
    if (!Object.isExtensible(target)) return Object.getPrototypeOf(target) === proto;
    Object.setPrototypeOf(target, proto);
    return true;
  },
  defineProperty(target, key, descriptor) {
    __reflect_check(target, "defineProperty");
    if (!__is_object(descriptor)) throw new TypeError("Property description must be an object: " + String(descriptor));
    const name = __property_key(key);
    if (__proxy_parts__(target) !== undefined) return __proxy_run(target, "defineProperty", name, descriptor);
    try {
      Object.defineProperty(target, name, descriptor);
      return true;
    } catch (error) {
      if (error instanceof TypeError) return false;
      throw error;
    }
  },
  getOwnPropertyDescriptor(target, key) {
    __reflect_check(target, "getOwnPropertyDescriptor");
    return Object.getOwnPropertyDescriptor(target, __property_key(key));
  },
  isExtensible(target) {
    __reflect_check(target, "isExtensible");
    return Object.isExtensible(target);
  },
  preventExtensions(target) {
    __reflect_check(target, "preventExtensions");
    if (__proxy_parts__(target) !== undefined) return __proxy_run(target, "preventExtensions");
    Object.preventExtensions(target);
    return true;
  }
};

const __plain_get_prototype_of = Object.getPrototypeOf;
const __plain_set_prototype_of = Object.setPrototypeOf;
const __plain_define_property = Object.defineProperty;
const __plain_own_descriptor = Object.getOwnPropertyDescriptor;
const __plain_is_extensible = Object.isExtensible;
const __plain_prevent_extensions = Object.preventExtensions;
Object.getPrototypeOf = function (target) { return __proxy_parts__(target) !== undefined ? __proxy_run(target, "getPrototypeOf") : __plain_get_prototype_of(target); };
Object.setPrototypeOf = function (target, proto) {
  if (__proxy_parts__(target) === undefined) return __plain_set_prototype_of(target, proto);
  if (!__proxy_run(target, "setPrototypeOf", proto)) throw new TypeError("'setPrototypeOf' on proxy: trap returned falsish for property 'undefined'");
  return target;
};
Object.defineProperty = function (target, key, descriptor) {
  if (__proxy_parts__(target) === undefined) return __plain_define_property(target, key, descriptor);
  if (!__is_object(descriptor)) throw new TypeError("Property description must be an object: " + String(descriptor));
  const name = __property_key(key);
  if (!__proxy_run(target, "defineProperty", name, descriptor)) throw new TypeError("'defineProperty' on proxy: trap returned falsish for property '" + String(name) + "'");
  return target;
};
Object.getOwnPropertyDescriptor = function (target, key) { return __proxy_parts__(target) !== undefined ? __proxy_run(target, "getOwnPropertyDescriptor", __property_key(key)) : __plain_own_descriptor(target, key); };
Object.getOwnPropertyNames = function (target) { return __proxy_parts__(target) !== undefined ? __proxy_run(target, "ownKeys").filter((key) => typeof key === "string") : __own__(target, false); };
Object.getOwnPropertySymbols = function (target) { return __proxy_parts__(target) !== undefined ? __proxy_run(target, "ownKeys").filter((key) => typeof key === "symbol") : __own__(target, true); };
Object.getOwnPropertyDescriptors = function (target) {
  const out = {};
  for (const key of Reflect.ownKeys(target)) {
    const found = Object.getOwnPropertyDescriptor(target, key);
    if (found !== undefined) out[key] = found;
  }
  return out;
};
Object.hasOwn = function (target, key) { return Object.getOwnPropertyDescriptor(target, key) !== undefined; };
Object.prototype.hasOwnProperty = function (key) { return Object.getOwnPropertyDescriptor(this, key) !== undefined; };
Object.prototype.propertyIsEnumerable = function (key) {
  const found = Object.getOwnPropertyDescriptor(this, key);
  return found !== undefined && found.enumerable;
};
Object.isExtensible = function (target) { return __proxy_parts__(target) !== undefined ? __proxy_run(target, "isExtensible") : __plain_is_extensible(target); };
Object.preventExtensions = function (target) {
  if (__proxy_parts__(target) === undefined) return __plain_prevent_extensions(target);
  if (!__proxy_run(target, "preventExtensions")) throw new TypeError("'preventExtensions' on proxy: trap returned falsish");
  return target;
};
for (const [name, level] of [["freeze", 3], ["seal", 2]]) {
  const plain = Object[name];
  Object[name] = function (target) {
    if (__proxy_parts__(target) === undefined) return plain(target);
    Object.preventExtensions(target);
    for (const key of Reflect.ownKeys(target)) {
      const found = Object.getOwnPropertyDescriptor(target, key);
      if (found !== undefined) Object.defineProperty(target, key, level === 3 && "value" in found ? { configurable: false, writable: false } : { configurable: false });
    }
    return target;
  };
}
for (const [name, level] of [["isFrozen", 3], ["isSealed", 2]]) {
  const plain = Object[name];
  Object[name] = function (target) {
    if (__proxy_parts__(target) === undefined) return plain(target);
    if (Object.isExtensible(target)) return false;
    for (const key of Reflect.ownKeys(target)) {
      const found = Object.getOwnPropertyDescriptor(target, key);
      if (found !== undefined && (found.configurable || (level === 3 && found.writable))) return false;
    }
    return true;
  };
}
Function.prototype.call = function (self, ...given) { return __proxy_parts__(this) !== undefined ? __proxy_run(this, "apply", self, given) : __invoke__(this, "call", [self, ...given]); };
Function.prototype.apply = function (self, given) { return __proxy_parts__(this) !== undefined ? __proxy_run(this, "apply", self, given === undefined || given === null ? [] : Array.from(given)) : __invoke__(this, "apply", [self, given]); };
)js";