#include "anim/expressions/library/library.h"

const char* const anim::expression_library_source = R"js(
const colorDepth = 32;
const thisProject = { bitsPerChannel: 32, linearBlending: false, fullPath: "" };

function __ae_list(v) { return Array.isArray(v) ? v : [v]; }
function __ae_num(v) { return v !== null && typeof v === "object" && !Array.isArray(v) ? v.valueOf() : v; }
function __ae_pad(number, size) { return String(Math.trunc(number)).padStart(size, "0"); }

function add(a, b) { return __ae_add(a, b); }
function sub(a, b) { return __ae_sub(a, b); }
function mul(a, b) { return __ae_mul(a, b); }
function div(a, b) { return __ae_div(a, b); }

function clamp(value, low, high) {
  value = __ae_num(value);
  low = __ae_num(low);
  high = __ae_num(high);
  if (Array.isArray(value)) return value.map((v, i) => clamp(v, Array.isArray(low) ? low[i] : low, Array.isArray(high) ? high[i] : high));
  if (Array.isArray(low)) low = low[0];
  if (Array.isArray(high)) high = high[0];
  return Math.min(Math.max(value, low), high);
}

function dot(a, b) {
  a = __ae_list(__ae_num(a));
  b = __ae_list(__ae_num(b));
  let sum = 0;
  for (let i = 0; i < Math.min(a.length, b.length); i++) sum += a[i] * b[i];
  return sum;
}

function cross(a, b) {
  a = __ae_list(__ae_num(a));
  b = __ae_list(__ae_num(b));
  const x = [a[0] ?? 0, a[1] ?? 0, a[2] ?? 0];
  const y = [b[0] ?? 0, b[1] ?? 0, b[2] ?? 0];
  return [x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]];
}

function length(a, b) {
  let v = __ae_list(__ae_num(a));
  if (b !== undefined) v = __ae_list(__ae_sub(v, __ae_list(__ae_num(b))));
  let sum = 0;
  for (const x of v) sum += x * x;
  return Math.sqrt(sum);
}

function normalize(v) {
  v = __ae_list(__ae_num(v));
  const far = length(v);
  return v.map((x) => far > 0 ? x / far : 0);
}

function lookAt(from, at) {
  from = __ae_list(__ae_num(from));
  at = __ae_list(__ae_num(at));
  if (from.length < 3 || at.length < 3) return radiansToDegrees(Math.atan2((at[1] ?? 0) - (from[1] ?? 0), (at[0] ?? 0) - (from[0] ?? 0)));
  const v = [at[0] - from[0], at[1] - from[1], at[2] - from[2]];
  const pitch = radiansToDegrees(Math.atan2(v[0], Math.sqrt(v[1] * v[1] + v[2] * v[2])));
  const yaw = -radiansToDegrees(Math.atan2(v[1], v[2]));
  return [yaw, pitch, 0];
}

function degreesToRadians(degrees) { return __ae_num(degrees) * Math.PI / 180; }
function radiansToDegrees(radians) { return __ae_num(radians) * 180 / Math.PI; }

function __ae_bezier(x1, y1, x2, y2, x) {
  if (x <= 0) return 0;
  if (x >= 1) return 1;
  let low = 0;
  let high = 1;
  let s = x;
  for (let i = 0; i < 40; i++) {
    s = (low + high) / 2;
    const at = 3 * (1 - s) * (1 - s) * s * x1 + 3 * (1 - s) * s * s * x2 + s * s * s;
    if (at < x) low = s; else high = s;
  }
  return 3 * (1 - s) * (1 - s) * s * y1 + 3 * (1 - s) * s * s * y2 + s * s * s;
}

function __ae_ramp(kind, given) {
  let t;
  let low = 0;
  let high = 1;
  let from;
  let to;
  if (given.length === 3) [t, from, to] = given;
  else if (given.length === 5) [t, low, high, from, to] = given;
  else throw new Error(`${kind} takes 3 or 5 values`);
  t = __ae_num(t);
  low = __ae_num(low);
  high = __ae_num(high);
  from = __ae_num(from);
  to = __ae_num(to);
  if (low > high) [low, high] = [high, low];
  let p = high === low ? (t >= high ? 1 : 0) : Math.min(1, Math.max(0, (t - low) / (high - low)));
  if (kind === "ease") p = __ae_bezier(0.33, 0, 0.667, 1, p);
  if (kind === "easeIn") p = __ae_bezier(0.333, 0, 1, 1, p);
  if (kind === "easeOut") p = __ae_bezier(0, 0, 0.667, 1, p);
  if (Array.isArray(from) || Array.isArray(to)) {
    const a = __ae_list(from);
    const b = __ae_list(to);
    return a.map((x, i) => x + ((b[i] ?? 0) - x) * p);
  }
  return from + (to - from) * p;
}

function linear(...given) { return __ae_ramp("linear", given); }
function ease(...given) { return __ae_ramp("ease", given); }
function easeIn(...given) { return __ae_ramp("easeIn", given); }
function easeOut(...given) { return __ae_ramp("easeOut", given); }

function seedRandom(offset, timeless = false) { __ae_seed(__ae_num(offset), timeless); }

function __ae_draw(kind) {
  if (kind === 0) return __ae_random();
  let u = __ae_random();
  const v = __ae_random();
  if (u < 1e-12) u = 1e-12;
  return 0.5 + 0.304 * Math.sqrt(-2 * Math.log(u)) * Math.cos(2 * Math.PI * v);
}

function __ae_pick(kind, a, b) {
  if (a === undefined) return __ae_draw(kind);
  a = __ae_num(a);
  if (b === undefined) return Array.isArray(a) ? a.map((x) => __ae_draw(kind) * x) : __ae_draw(kind) * a;
  b = __ae_num(b);
  if (Array.isArray(a) || Array.isArray(b)) {
    const low = __ae_list(a);
    const high = __ae_list(b);
    const out = [];
    for (let i = 0; i < Math.max(low.length, high.length); i++) out.push((low[i] ?? 0) + __ae_draw(kind) * ((high[i] ?? 0) - (low[i] ?? 0)));
    return out;
  }
  return a + __ae_draw(kind) * (b - a);
}

function random(a, b) { return __ae_pick(0, a, b); }
function gaussRandom(a, b) { return __ae_pick(1, a, b); }
function noise(v) { return __ae_noise(__ae_num(v)); }

function rgbToHsl(rgba) {
  const [r, g, b, a = 1] = __ae_list(__ae_num(rgba));
  const high = Math.max(r, g, b);
  const low = Math.min(r, g, b);
  const l = (high + low) / 2;
  let h = 0;
  let s = 0;
  if (high !== low) {
    const d = high - low;
    s = l > 0.5 ? d / (2 - high - low) : d / (high + low);
    if (high === r) h = (g - b) / d + (g < b ? 6 : 0);
    else if (high === g) h = (b - r) / d + 2;
    else h = (r - g) / d + 4;
    h /= 6;
  }
  return [h, s, l, a];
}

function __ae_hue(p, q, t) {
  if (t < 0) t += 1;
  if (t > 1) t -= 1;
  if (t < 1 / 6) return p + (q - p) * 6 * t;
  if (t < 1 / 2) return q;
  if (t < 2 / 3) return p + (q - p) * (2 / 3 - t) * 6;
  return p;
}

function hslToRgb(hsla) {
  const [h, s, l, a = 1] = __ae_list(__ae_num(hsla));
  if (s === 0) return [l, l, l, a];
  const q = l < 0.5 ? l * (1 + s) : l + s - l * s;
  const p = 2 * l - q;
  return [__ae_hue(p, q, h + 1 / 3), __ae_hue(p, q, h), __ae_hue(p, q, h - 1 / 3), a];
}

function hexToRgb(hex) {
  let text = String(hex).trim().replace(/^#|^0x/i, "");
  if (text.length === 3) text = text.split("").map((c) => c + c).join("");
  const alpha = text.length === 8 ? parseInt(text.slice(0, 2), 16) / 255 : 1;
  if (text.length === 8) text = text.slice(2);
  if (!/^[0-9a-fA-F]{6}$/.test(text)) throw new Error(`hexToRgb needs a color such as "#FF8800", not "${hex}"`);
  return [parseInt(text.slice(0, 2), 16) / 255, parseInt(text.slice(2, 4), 16) / 255, parseInt(text.slice(4, 6), 16) / 255, alpha];
}

function timeToFrames(t = time + thisComp.displayStartTime, fps = 1.0 / thisComp.frameDuration, isDuration = false) {
  t = __ae_num(t);
  if (isDuration && t < 0) return -Math.floor(-t * fps + 0.0001);
  return Math.floor(t * fps + 0.0001);
}

function framesToTime(frames, fps = 1.0 / thisComp.frameDuration) { return __ae_num(frames) / fps; }

function __ae_timecode(frames, base, mark) {
  const negative = frames < 0;
  frames = Math.abs(frames);
  const f = frames % base;
  const s = Math.floor(frames / base) % 60;
  const m = Math.floor(frames / (base * 60)) % 60;
  const h = Math.floor(frames / (base * 3600));
  return (negative ? "-" : "") + __ae_pad(h, 2) + ":" + __ae_pad(m, 2) + ":" + __ae_pad(s, 2) + mark + __ae_pad(f, base > 100 ? 3 : 2);
}

function timeToTimecode(t = time + thisComp.displayStartTime, timecodeBase = 30, isDuration = false) {
  const base = Math.max(1, Math.round(timecodeBase));
  return __ae_timecode(timeToFrames(t, base, isDuration), base, ":");
}

function timeToNTSCTimecode(t = time + thisComp.displayStartTime, ntscDropFrame = false, isDuration = false) {
  let frames = timeToFrames(t, 30000 / 1001, isDuration);
  if (!ntscDropFrame) return __ae_timecode(frames, 30, ":");
  const negative = frames < 0;
  frames = Math.abs(frames);
  const tens = Math.floor(frames / 17982);
  const rest = frames % 17982;
  frames += 18 * tens + (rest > 1 ? 2 * Math.floor((rest - 2) / 1798) : 0);
  return __ae_timecode(negative ? -frames : frames, 30, ";");
}

function timeToFeetAndFrames(t = time + thisComp.displayStartTime, fps = 1.0 / thisComp.frameDuration, framesPerFoot = 16, isDuration = false) {
  const frames = timeToFrames(t, fps, isDuration);
  const negative = frames < 0;
  const whole = Math.abs(frames);
  return (negative ? "-" : "") + Math.floor(whole / framesPerFoot) + "+" + __ae_pad(whole % framesPerFoot, 2);
}

function timeToCurrentFormat(t = time + thisComp.displayStartTime, fps = 1.0 / thisComp.frameDuration, isDuration = false) {
  return timeToTimecode(t, Math.round(fps), isDuration);
}

function posterizeTime(framesPerSecond) {
  time = __ae_posterize(__ae_num(framesPerSecond));
  value = thisProperty.valueAtTime(time);
}

const __ae_display_names = { anchor: "Anchor Point", position: "Position", scale: "Scale", rotation: "Rotation", rotation_x: "X Rotation", rotation_y: "Y Rotation", opacity: "Opacity", time_remap: "Time Remap", volume: "Audio Levels", text: "Source Text", font_size: "Font Size", stroke_width: "Stroke Width", focus_distance: "Focus Distance", cone_angle: "Cone Angle", cone_feather: "Cone Feather" };
const __ae_mask_names = { opacity: "Mask Opacity", feather: "Mask Feather", expansion: "Mask Expansion", path: "Mask Path" };

function __ae_display(path) {
  const cut = path.lastIndexOf(".");
  const tail = cut >= 0 ? path.slice(cut + 1) : path;
  if (cut < 0 && __ae_display_names[tail] !== undefined) return __ae_display_names[tail];
  if (path.startsWith("mask") && __ae_mask_names[tail] !== undefined) return __ae_mask_names[tail];
  return tail.split("_").map((word) => word.length > 0 ? word[0].toUpperCase() + word.slice(1) : word).join(" ");
}

class Key {
  constructor(index, time, value) {
    this.index = index;
    this.time = time;
    this.value = value;
  }
}

class MarkerKey {
  constructor(index, data) {
    this.index = index;
    this.time = data.time;
    this.duration = data.duration ?? 0;
    this.comment = data.comment ?? "";
    this.chapter = data.chapter ?? "";
    this.url = data.url ?? "";
    this.frameTarget = data.frameTarget ?? "";
    this.eventCuePoint = data.eventCuePoint ?? false;
    this.cuePointName = data.cuePointName ?? "";
    this.parameters = data.parameters ?? {};
    this.protectedRegion = data.protectedRegion ?? false;
  }
}

class MarkerProperty {
  constructor(c, l) {
    this.__c = c;
    this.__l = l;
  }
  get __list() { return this.__k ??= __ae_markers(this.__c, this.__l); }
  get name() { return "Marker"; }
  get numKeys() { return this.__list.length; }
  key(which) {
    const list = this.__list;
    if (typeof which === "string") {
      const at = list.findIndex((each) => each.comment === which);
      if (at < 0) throw new Error(`there is no marker '${which}'`);
      return new MarkerKey(at + 1, list[at]);
    }
    const at = Math.round(__ae_num(which)) - 1;
    if (at < 0 || at >= list.length) throw new Error("there is no marker with that number");
    return new MarkerKey(at + 1, list[at]);
  }
  nearestKey(t) {
    const list = this.__list;
    if (list.length === 0) throw new Error("there are no markers");
    let best = 0;
    for (let i = 1; i < list.length; i++) if (Math.abs(list[i].time - t) < Math.abs(list[best].time - t)) best = i;
    return new MarkerKey(best + 1, list[best]);
  }
}

function __ae_loop(prop, type, count, forward, byDuration) {
  const keys = __ae_keys(prop.__c, prop.__l, prop.__p);
  const raw = (at) => __ae_raw(prop.__c, prop.__l, prop.__p, at);
  const now = time;
  if (keys.length < 2) return raw(now);
  let first = keys[0][0];
  let last = keys[keys.length - 1][0];
  count = Math.max(0, __ae_num(count) || 0);
  if (count > 0 && !byDuration) {
    if (forward) first = keys[Math.max(0, keys.length - 1 - Math.round(count))][0];
    else last = keys[Math.min(keys.length - 1, Math.round(count))][0];
  }
  if (count > 0 && byDuration) {
    if (forward) first = Math.max(first, last - count);
    else last = Math.min(last, first + count);
  }
  const span = last - first;
  const outside = forward ? now > last : now < first;
  if (!outside || span <= 0) return raw(now);
  const kind = String(type).toLowerCase();
  const past = forward ? now - last : first - now;
  if (kind === "continue") {
    const step = 0.001;
    const edge = raw(forward ? last : first);
    const near = raw(forward ? last - step : first + step);
    return __ae_add(edge, __ae_mul(__ae_div(__ae_sub(edge, near), step), past));
  }
  const laps = Math.floor(past / span);
  const within = past - laps * span;
  let at = forward ? first + within : last - within;
  if (kind === "pingpong" && laps % 2 === 0) at = forward ? last - within : first + within;
  let made = raw(at);
  if (kind === "offset") made = __ae_add(made, __ae_mul(__ae_sub(raw(last), raw(first)), (laps + 1) * (forward ? 1 : -1)));
  return made;
}

class Property {
  constructor(c, l, p, n) {
    this.__c = c;
    this.__l = l;
    this.__p = p;
    if (n !== undefined) this.__n = n;
  }
  get name() { return this.__n ?? __ae_display(this.__p); }
  get value() { return __ae_value(this.__c, this.__l, this.__p, time); }
  valueAtTime(t) { return __ae_value(this.__c, this.__l, this.__p, __ae_num(t)); }
  valueOf() { return this.value; }
  toString() { return String(this.value); }
  get active() { return true; }
  get enabled() { return true; }
  get numKeys() { return __ae_keys(this.__c, this.__l, this.__p).length; }
  key(which) {
    const keys = __ae_keys(this.__c, this.__l, this.__p);
    const at = Math.round(__ae_num(which)) - 1;
    if (!(at >= 0 && at < keys.length)) throw new Error("there is no keyframe with that number");
    return new Key(at + 1, keys[at][0], keys[at][1]);
  }
  nearestKey(t) {
    const keys = __ae_keys(this.__c, this.__l, this.__p);
    if (keys.length === 0) throw new Error("the property has no keyframes");
    t = __ae_num(t);
    let best = 0;
    for (let i = 1; i < keys.length; i++) if (Math.abs(keys[i][0] - t) < Math.abs(keys[best][0] - t)) best = i;
    return new Key(best + 1, keys[best][0], keys[best][1]);
  }
  velocityAtTime(t) {
    const step = 0.01;
    return __ae_div(__ae_sub(this.valueAtTime(t + step), this.valueAtTime(t - step)), 2 * step);
  }
  get velocity() { return this.velocityAtTime(time); }
  speedAtTime(t) { return length(this.velocityAtTime(t)); }
  get speed() { return this.speedAtTime(time); }
  wiggle(freq, amp, octaves = 1, amp_mult = 0.5, t = time) {
    t = __ae_num(t);
    const base = this.valueAtTime(t);
    const size = Array.isArray(base) ? base.length : 1;
    const amount = __ae_num(amp);
    const shake = __ae_wiggle(this.__c, this.__l, this.__p, __ae_num(freq), 1, __ae_num(octaves), __ae_num(amp_mult), t, size);
    const part = (i) => shake[i] * (Array.isArray(amount) ? (amount[i] ?? 0) : amount);
    return Array.isArray(base) ? base.map((v, i) => v + part(i)) : base + part(0);
  }
  temporalWiggle(freq, amp, octaves = 1, amp_mult = 0.5, t = time) {
    t = __ae_num(t);
    const shake = __ae_wiggle(this.__c, this.__l, this.__p, __ae_num(freq), 1, __ae_num(octaves), __ae_num(amp_mult), t, 1);
    return this.valueAtTime(t + shake[0] * __ae_num(amp));
  }
  smooth(width = 0.2, samples = 5, t = time) {
    const count = Math.max(1, Math.round(__ae_num(samples)));
    let sum;
    for (let i = 0; i < count; i++) {
      const at = count === 1 ? t : t - width / 2 + width * i / (count - 1);
      const v = this.valueAtTime(at);
      sum = sum === undefined ? v : __ae_add(sum, v);
    }
    return __ae_div(sum, count);
  }
  loopOut(type = "cycle", numKeyframes = 0) { return __ae_loop(this, type, numKeyframes, true, false); }
  loopIn(type = "cycle", numKeyframes = 0) { return __ae_loop(this, type, numKeyframes, false, false); }
  loopOutDuration(type = "cycle", duration = 0) { return __ae_loop(this, type, duration, true, true); }
  loopInDuration(type = "cycle", duration = 0) { return __ae_loop(this, type, duration, false, true); }
  get propertyIndex() { return 1; }
  propertyGroup(countUp = 1) {
    const layer = new Layer(this.__c, this.__l);
    if (countUp > 1) return layer;
    const match = /^(fx|mask)(\d+)\./.exec(this.__p);
    if (match && match[1] === "fx") return layer.effect(Number(match[2]));
    if (match) return layer.mask(Number(match[2]));
    return layer.transform;
  }
}

for (let i = 0; i < 4; i++) {
  Object.defineProperty(Property.prototype, i, { get() { return __ae_list(this.value)[i]; } });
}

function __ae_cubic(a, b, c, d, u) {
  const v = 1 - u;
  return [v * v * v * a[0] + 3 * v * v * u * b[0] + 3 * v * u * u * c[0] + u * u * u * d[0], v * v * v * a[1] + 3 * v * v * u * b[1] + 3 * v * u * u * c[1] + u * u * u * d[1]];
}

function __ae_path_point(shape, percentage, kind) {
  const count = shape.points.length;
  if (count === 0) return [0, 0];
  if (count === 1) return kind === 0 ? shape.points[0].slice() : [1, 0];
  const segments = shape.closed ? count : count - 1;
  const samples = [{ at: 0, point: shape.points[0] }];
  let total = 0;
  let previous = shape.points[0];
  for (let s = 0; s < segments; s++) {
    const a = shape.points[s];
    const b = shape.points[(s + 1) % count];
    const out = shape.outTangents[s] ?? [0, 0];
    const into = shape.inTangents[(s + 1) % count] ?? [0, 0];
    const c1 = [a[0] + out[0], a[1] + out[1]];
    const c2 = [b[0] + into[0], b[1] + into[1]];
    for (let k = 1; k <= 32; k++) {
      const point = __ae_cubic(a, c1, c2, b, k / 32);
      total += Math.hypot(point[0] - previous[0], point[1] - previous[1]);
      samples.push({ at: total, point });
      previous = point;
    }
  }
  const want = Math.min(1, Math.max(0, __ae_num(percentage))) * total;
  let i = 1;
  while (i < samples.length - 1 && samples[i].at < want) i++;
  const before = samples[i - 1];
  const after = samples[i];
  const span = after.at - before.at;
  const share = span > 0 ? (want - before.at) / span : 0;
  if (kind === 0) return [before.point[0] + (after.point[0] - before.point[0]) * share, before.point[1] + (after.point[1] - before.point[1]) * share];
  const dx = after.point[0] - before.point[0];
  const dy = after.point[1] - before.point[1];
  const far = Math.hypot(dx, dy) || 1;
  return kind === 1 ? [dx / far, dy / far] : [-dy / far, dx / far];
}

function createPath(points = [[0, 0], [100, 0], [100, 100], [0, 100]], inTangents = [], outTangents = [], isClosed = true) {
  const zero = () => [0, 0];
  return { points: points.map((p) => [p[0], p[1]]), inTangents: points.map((p, i) => inTangents[i] ?? zero()), outTangents: points.map((p, i) => outTangents[i] ?? zero()), closed: isClosed };
}

class PathProperty extends Property {
  constructor(c, l, index, name) {
    super(c, l, index === 0 ? "path" : `mask${index}.path`, name);
    this.__m = index;
  }
  __shape(t) { return __ae_path(this.__c, this.__l, this.__m, __ae_num(t)); }
  get value() { return this.__shape(time); }
  valueAtTime(t) { return this.__shape(t); }
  get numKeys() { return 0; }
  points(t = time) { return this.__shape(t).points; }
  inTangents(t = time) { return this.__shape(t).inTangents; }
  outTangents(t = time) { return this.__shape(t).outTangents; }
  isClosed() { return this.__shape(time).closed; }
  pointOnPath(percentage = 0.5, t = time) { return __ae_path_point(this.__shape(t), percentage, 0); }
  tangentOnPath(percentage = 0.5, t = time) { return __ae_path_point(this.__shape(t), percentage, 1); }
  normalOnPath(percentage = 0.5, t = time) { return __ae_path_point(this.__shape(t), percentage, 2); }
  createPath(...given) { return createPath(...given); }
}

class TextStyle {
  constructor(data, words) {
    this.__d = data;
    if (words !== undefined) this.__t = words;
  }
  __with(key, value) {
    const next = Object.assign({}, this.__d);
    if (key !== undefined) next[key] = value;
    return new TextStyle(next, this.__t);
  }
  get font() { return this.__d.font || "Arial"; }
  get fontSize() { return this.__d.fontSize ?? 72; }
  get fillColor() { return this.__d.fillColor ?? [1, 1, 1]; }
  get strokeColor() { return this.__d.strokeColor ?? [0, 0, 0]; }
  get strokeWidth() { return this.__d.strokeWidth ?? 0; }
  get tracking() { return this.__d.tracking ?? 0; }
  get leading() { return this.__d.leading ?? 120; }
  get autoLeading() { return this.__d.autoLeading ?? false; }
  get baselineShift() { return this.__d.baselineShift ?? 0; }
  get isFauxBold() { return this.__d.isFauxBold ?? false; }
  get isFauxItalic() { return this.__d.isFauxItalic ?? false; }
  get isAllCaps() { return this.__d.isAllCaps ?? false; }
  get isSmallCaps() { return this.__d.isSmallCaps ?? false; }
  get applyFill() { return this.__d.applyFill ?? true; }
  get applyStroke() { return this.__d.applyStroke ?? false; }
  get underline() { return this.__d.underline ?? false; }
  get justification() { return this.__d.justification ?? "center"; }
  get horizontalScale() { return this.__d.horizontalScale ?? 100; }
  get verticalScale() { return this.__d.verticalScale ?? 100; }
  get text() { return this.__t ?? this.__d.text ?? ""; }
  setFont(v) { return this.__with("font", String(v)); }
  setFontSize(v) { return this.__with("fontSize", __ae_num(v)); }
  setFillColor(v) { return this.__with("fillColor", __ae_list(__ae_num(v)).slice(0, 3)); }
  setStrokeColor(v) { return this.__with("strokeColor", __ae_list(__ae_num(v)).slice(0, 3)); }
  setStrokeWidth(v) { return this.__with("strokeWidth", __ae_num(v)); }
  setTracking(v) { return this.__with("tracking", __ae_num(v)); }
  setLeading(v) { return this.__with("leading", __ae_num(v)); }
  setAutoLeading(v) { return this.__with("autoLeading", !!v); }
  setBaselineShift(v) { return this.__with("baselineShift", __ae_num(v)); }
  setFauxBold(v) { return this.__with("isFauxBold", !!v); }
  setFauxItalic(v) { return this.__with("isFauxItalic", !!v); }
  setAllCaps(v) { return this.__with("isAllCaps", !!v); }
  setSmallCaps(v) { return this.__with("isSmallCaps", !!v); }
  setApplyFill(v) { return this.__with("applyFill", !!v); }
  setApplyStroke(v) { return this.__with("applyStroke", !!v); }
  setUnderline(v) { return this.__with("underline", !!v); }
  setJustification(v) { return this.__with("justification", String(v)); }
  setHorizontalScale(v) { return this.__with("horizontalScale", __ae_num(v)); }
  setVerticalScale(v) { return this.__with("verticalScale", __ae_num(v)); }
  setText(v) { const made = this.__with(); made.__t = String(v); return made; }
  toString() { return this.text; }
  valueOf() { return this.text; }
}

class TextProperty extends Property {
  constructor(c, l) { super(c, l, "text", "Source Text"); }
  get style() { return new TextStyle(__ae_text(this.__c, this.__l, time), this.value); }
  getStyleAt(index, t = time) { return new TextStyle(__ae_text(this.__c, this.__l, __ae_num(t)), this.valueAtTime(t)); }
  createStyle() { return new TextStyle({}); }
  get length() { return String(this.value).length; }
}

for (const name of ["toUpperCase", "toLowerCase", "trim", "trimStart", "trimEnd", "split", "indexOf", "lastIndexOf", "includes", "startsWith", "endsWith", "slice", "substring", "substr", "charAt", "charCodeAt", "replace", "replaceAll", "padStart", "padEnd", "repeat", "match", "search", "concat", "at"]) {
  TextProperty.prototype[name] = function (...given) { return String(this.value)[name](...given); };
}

class TextGroup {
  constructor(layer) { this.__layer = layer; }
  get name() { return "Text"; }
  get sourceText() { return new TextProperty(this.__layer.__c, this.__layer.__l); }
}

class Mask {
  constructor(c, l, index) {
    this.__c = c;
    this.__l = l;
    this.__m = index;
  }
  get __info() { return this.__i ??= __ae_mask_info(this.__c, this.__l, this.__m); }
  get name() { return this.__info.name; }
  get mode() { return this.__info.mode; }
  get invert() { return this.__info.inverted; }
  get active() { return true; }
  get maskOpacity() { return new Property(this.__c, this.__l, `mask${this.__m}.opacity`, "Mask Opacity"); }
  get maskFeather() { return new Property(this.__c, this.__l, `mask${this.__m}.feather`, "Mask Feather"); }
  get maskExpansion() { return new Property(this.__c, this.__l, `mask${this.__m}.expansion`, "Mask Expansion"); }
  get maskPath() { return new PathProperty(this.__c, this.__l, this.__m, "Mask Path"); }
}

function __ae_effect_handle(c, l, index) {
  const info = __ae_effect_info(c, l, index);
  const handle = function (which) { return new Property(c, l, __ae_effect(c, l, index, which)); };
  handle.param = handle;
  handle.active = info.active;
  handle.index = info.index;
  handle.numProperties = info.params.length;
  handle.matchName = info.kind;
  handle.effectName = info.name;
  Object.defineProperty(handle, "name", { value: info.name });
  return handle;
}

class Footage {
  constructor(info) { this.__f = info; }
  get name() { return this.__f.name; }
  get width() { return this.__f.width; }
  get height() { return this.__f.height; }
  get duration() { return this.__f.duration; }
  get frameDuration() { return this.__f.frameDuration; }
  get pixelAspect() { return 1; }
  get ntscDropFrame() { return false; }
}

function footage(name) { return new Footage(__ae_footage(String(name))); }

class Transform {
  constructor(layer) { this.__layer = layer; }
  get name() { return "Transform"; }
  get anchorPoint() { return this.__layer.anchorPoint; }
  get position() { return this.__layer.position; }
  get scale() { return this.__layer.scale; }
  get rotation() { return this.__layer.rotation; }
  get zRotation() { return this.__layer.rotation; }
  get xRotation() { return this.__layer.xRotation; }
  get yRotation() { return this.__layer.yRotation; }
  get opacity() { return this.__layer.opacity; }
}

class Layer {
  constructor(c, l) {
    this.__c = c;
    this.__l = l;
  }
  get __info() { return this.__i ??= __ae_layer_info(this.__c, this.__l); }
  __property(path, name) {
    if (__ae_has(this.__c, this.__l, path) === 0) throw new Error(`the layer has no property '${name}'`);
    return new Property(this.__c, this.__l, path, name);
  }
  get name() { return this.__info.name; }
  get index() { return this.__info.index; }
  get width() { return this.__info.width; }
  get height() { return this.__info.height; }
  get inPoint() { return this.__info.inPoint; }
  get outPoint() { return this.__info.outPoint; }
  get startTime() { return this.__info.startTime; }
  get hasVideo() { return this.__info.hasVideo; }
  get hasAudio() { return this.__info.hasAudio; }
  get active() { return this.__info.active; }
  get enabled() { return this.__info.enabled; }
  get audioActive() { return this.__info.audioActive; }
  get hasParent() { return this.__info.parent !== 0; }
  get parent() {
    if (this.__info.parent === 0) throw new Error("the layer has no parent");
    return new Layer(this.__c, this.__info.parent);
  }
  get source() {
    const info = this.__info;
    if (info.kind === "nested") return new Comp(info.source);
    if (info.kind === "footage" || info.kind === "audio") return new Footage(__ae_footage(info.source));
    throw new Error("the layer has no source");
  }
  sourceTime(t = time) {
    t = __ae_num(t);
    if (__ae_has(this.__c, this.__l, "time_remap") > 0) return __ae_value(this.__c, this.__l, "time_remap", t);
    return (t - this.__info.startTime) * 100 / this.__info.stretch;
  }
  sourceRectAtTime(t = time, includeExtents = false) { return __ae_rect(this.__c, this.__l, __ae_num(t), includeExtents); }
  effect(which) { return __ae_effect_handle(this.__c, this.__l, __ae_effect(this.__c, this.__l, __ae_num(which))); }
  mask(which) { return new Mask(this.__c, this.__l, __ae_mask(this.__c, this.__l, __ae_num(which))); }
  get marker() { return new MarkerProperty(this.__c, this.__l); }
  get transform() { return new Transform(this); }
  get text() {
    if (__ae_has(this.__c, this.__l, "text") === 0) throw new Error("the layer has no text");
    return new TextGroup(this);
  }
  get anchorPoint() { return this.__property("anchor", "Anchor Point"); }
  get position() { return this.__property("position", "Position"); }
  get scale() { return this.__property("scale", "Scale"); }
  get rotation() { return this.__property("rotation", "Rotation"); }
  get zRotation() { return this.__property("rotation", "Z Rotation"); }
  get xRotation() { return this.__property("rotation_x", "X Rotation"); }
  get yRotation() { return this.__property("rotation_y", "Y Rotation"); }
  get opacity() { return this.__property("opacity", "Opacity"); }
  get timeRemap() { return this.__property("time_remap", "Time Remap"); }
  get audioLevels() { return this.__property("volume", "Audio Levels"); }
  get zoom() { return this.__property("zoom", "Zoom"); }
  get focusDistance() { return this.__property("focus_distance", "Focus Distance"); }
  get aperture() { return this.__property("aperture", "Aperture"); }
  get intensity() { return this.__property("intensity", "Intensity"); }
  get color() { return this.__property("color", "Color"); }
  get coneAngle() { return this.__property("cone_angle", "Cone Angle"); }
  get coneFeather() { return this.__property("cone_feather", "Cone Feather"); }
  get ambient() { return this.__property("ambient", "Ambient"); }
  get size() { return this.__property("size", "Size"); }
  get roundness() { return this.__property("roundness", "Roundness"); }
  get fill() { return this.__property("fill", "Fill Color"); }
  get stroke() { return this.__property("stroke", "Stroke Color"); }
  get strokeWidth() { return this.__property("stroke_width", "Stroke Width"); }
  get fontSize() { return this.__property("font_size", "Font Size"); }
  get tracking() { return this.__property("tracking", "Tracking"); }
  get leading() { return this.__property("leading", "Leading"); }
  get volume() { return this.__property("volume", "Volume"); }
  get pan() { return this.__property("pan", "Pan"); }
  get maskPath() { return new PathProperty(this.__c, this.__l, 0, "Path"); }
  toComp(point, t = time) { return __ae_space(this.__c, this.__l, 0, point, __ae_num(t)); }
  fromComp(point, t = time) { return __ae_space(this.__c, this.__l, 1, point, __ae_num(t)); }
  toWorld(point, t = time) { return __ae_space(this.__c, this.__l, 2, point, __ae_num(t)); }
  fromWorld(point, t = time) { return __ae_space(this.__c, this.__l, 3, point, __ae_num(t)); }
  toCompVec(vec, t = time) { return __ae_space(this.__c, this.__l, 4, vec, __ae_num(t)); }
  fromCompVec(vec, t = time) { return __ae_space(this.__c, this.__l, 5, vec, __ae_num(t)); }
  toWorldVec(vec, t = time) { return __ae_space(this.__c, this.__l, 6, vec, __ae_num(t)); }
  fromWorldVec(vec, t = time) { return __ae_space(this.__c, this.__l, 7, vec, __ae_num(t)); }
  fromCompToSurface(point, t = time) { return this.fromComp(point, t); }
  sampleImage(point, radius = [0.5, 0.5], postEffect = true, t = time) { return __ae_sample(this.__c, this.__l, __ae_num(point), __ae_num(radius), postEffect, __ae_num(t)); }
}

class Comp {
  constructor(c) { this.__c = c; }
  get __info() { return this.__i ??= __ae_comp_info(this.__c); }
  layer(which, offset) {
    if (which instanceof Layer) which = which.index + (offset ?? 0);
    return new Layer(this.__c, __ae_layer(this.__c, __ae_num(which)));
  }
  get name() { return this.__info.name; }
  get width() { return this.__info.width; }
  get height() { return this.__info.height; }
  get duration() { return this.__info.duration; }
  get frameDuration() { return this.__info.frameDuration; }
  get numLayers() { return this.__info.numLayers; }
  get bgColor() { return this.__info.bgColor; }
  get shutterAngle() { return this.__info.shutterAngle; }
  get shutterPhase() { return this.__info.shutterPhase; }
  get pixelAspect() { return 1; }
  get displayStartTime() { return 0; }
  get ntscDropFrame() { return false; }
  get marker() { return new MarkerProperty(this.__c, 0); }
  get activeCamera() {
    for (let i = 1; i <= this.numLayers; i++) {
      const layer = this.layer(i);
      if (layer.__info.kind === "camera" && layer.__info.enabled && layer.__info.active) return layer;
    }
    throw new Error("the composition has no active camera");
  }
}

function comp(name) {
  const info = __ae_comp(String(name));
  const made = new Comp(info.id);
  made.__i = info;
  return made;
}

const __ae_property_words = ["valueAtTime", "velocityAtTime", "speedAtTime", "velocity", "speed", "numKeys", "key", "nearestKey", "loopIn", "loopOut", "loopInDuration", "loopOutDuration", "wiggle", "temporalWiggle", "smooth", "propertyGroup", "propertyIndex", "points", "inTangents", "outTangents", "isClosed", "pointOnPath", "tangentOnPath", "normalOnPath", "createPath"];
const __ae_layer_words = Object.getOwnPropertyNames(Layer.prototype).filter((name) => name !== "constructor" && !name.startsWith("__"));
)js";