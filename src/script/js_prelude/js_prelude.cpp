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
  keys() { return this.__keys.slice(); }
  values() { return this.__values.slice(); }
  entries() { return this.__keys.map((key, i) => [key, this.__values[i]]); }
  __iterate() { return this.entries(); }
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
  keys() { return this.__items.slice(); }
  values() { return this.__items.slice(); }
  entries() { return this.__items.map((item) => [item, item]); }
  __iterate() { return this.__items.slice(); }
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
)js";