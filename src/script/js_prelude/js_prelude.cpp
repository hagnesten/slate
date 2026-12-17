#include "script/js_prelude/js_prelude.h"

const char* const script::js_prelude_source = R"js(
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

function* __iterate_object(iterator) {
  while (true) {
    const step = iterator.next();
    if (step === null || typeof step !== "object") throw new TypeError("Iterator result " + String(step) + " is not an object");
    if (step.done) return step.value;
    yield step.value;
  }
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

function __drain() {
  let ran = 0;
  while (__jobs.length > 0 && ran < 1000000) {
    const job = __jobs.shift();
    job();
    ran++;
  }
  const left = __unhandled.filter((p) => !p.__handled);
  __unhandled.length = 0;
  if (left.length > 0) return { __unhandled: left[0].__value };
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
)js";