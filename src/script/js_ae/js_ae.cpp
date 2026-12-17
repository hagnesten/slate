#include "script/js_ae/js_ae.h"

const char* const script::js_ae_source = R"js(
const KeyframeInterpolationType = { LINEAR: 6612, BEZIER: 6613, HOLD: 6614 };
const MaskMode = { NONE: 6812, ADD: 6813, SUBTRACT: 6814, INTERSECT: 6815, LIGHTEN: 6816, DARKEN: 6817, DIFFERENCE: 6818 };
const ParagraphJustification = { LEFT_JUSTIFY: 7413, RIGHT_JUSTIFY: 7414, CENTER_JUSTIFY: 7415, FULL_JUSTIFY_LASTLINE_LEFT: 7416, FULL_JUSTIFY_LASTLINE_RIGHT: 7417, FULL_JUSTIFY_LASTLINE_CENTER: 7418, FULL_JUSTIFY_LASTLINE_FULL: 7419 };
const LightType = { PARALLEL: 4412, SPOT: 4413, POINT: 4414, AMBIENT: 4415 };
const PropertyValueType = { NO_VALUE: 6412, ThreeD_SPATIAL: 6413, ThreeD: 6414, TwoD_SPATIAL: 6415, TwoD: 6416, OneD: 6417, COLOR: 6418, CUSTOM_VALUE: 6419, MARKER: 6420, LAYER_INDEX: 6421, MASK_INDEX: 6422, SHAPE: 6423, TEXT_DOCUMENT: 6424 };
const RQItemStatus = { WILL_CONTINUE: 3012, NEEDS_OUTPUT: 3013, UNQUEUED: 3014, QUEUED: 3015, RENDERING: 3016, USER_STOPPED: 3017, ERR_STOPPED: 3018, DONE: 3019 };
const ImportAsType = { COMP_CROPPED_LAYERS: 3812, FOOTAGE: 3813, COMP: 3814, PROJECT: 3815 };
const BlendingMode = { NORMAL: "normal", DISSOLVE: "dissolve", DARKEN: "darken", MULTIPLY: "multiply", COLOR_BURN: "color_burn", LINEAR_BURN: "linear_burn", DARKER_COLOR: "darker_color", ADD: "add", LIGHTEN: "lighten", SCREEN: "screen", COLOR_DODGE: "color_dodge", LINEAR_DODGE: "linear_dodge", LIGHTER_COLOR: "lighter_color", OVERLAY: "overlay", SOFT_LIGHT: "soft_light", HARD_LIGHT: "hard_light", LINEAR_LIGHT: "linear_light", VIVID_LIGHT: "vivid_light", PIN_LIGHT: "pin_light", HARD_MIX: "hard_mix", DIFFERENCE: "difference", EXCLUSION: "exclusion", SUBTRACT: "subtract", DIVIDE: "divide", HUE: "hue", SATURATION: "saturation", COLOR: "color", LUMINOSITY: "luminosity" };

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
    "x rotation": "rotation_x", "adbe rotate x": "rotation_x",
    "y rotation": "rotation_y", "adbe rotate y": "rotation_y",
    "opacity": "opacity", "adbe opacity": "opacity",
    "anchor point": "anchor", "anchor": "anchor", "adbe anchor point": "anchor",
    "time remap": "time_remap", "adbe time remapping": "time_remap",
    "audio levels": "volume", "adbe audio levels": "volume",
    "zoom": "zoom", "adbe camera zoom": "zoom",
    "focus distance": "focus_distance", "adbe camera focus distance": "focus_distance",
    "aperture": "aperture", "adbe camera aperture": "aperture",
    "intensity": "intensity", "adbe light intensity": "intensity",
    "color": "color", "adbe light color": "color",
    "cone angle": "cone_angle", "adbe light cone angle": "cone_angle",
    "cone feather": "cone_feather", "adbe light cone feather 2": "cone_feather",
    "font size": "font_size", "tracking": "tracking", "leading": "leading",
    "fill color": "fill", "stroke color": "stroke", "stroke width": "stroke_width",
    "size": "size", "roundness": "roundness"
  },
  shown: {
    position: "Position", scale: "Scale", rotation: "Rotation", rotation_x: "X Rotation", rotation_y: "Y Rotation", opacity: "Opacity", anchor: "Anchor Point",
    time_remap: "Time Remap", volume: "Audio Levels", zoom: "Zoom", focus_distance: "Focus Distance", aperture: "Aperture", intensity: "Intensity", color: "Color",
    cone_angle: "Cone Angle", cone_feather: "Cone Feather", font_size: "Font Size", tracking: "Tracking", leading: "Leading", fill: "Fill Color", stroke: "Stroke Color", stroke_width: "Stroke Width"
  },
  matchNames: { position: "ADBE Position", scale: "ADBE Scale", rotation: "ADBE Rotate Z", rotation_x: "ADBE Rotate X", rotation_y: "ADBE Rotate Y", opacity: "ADBE Opacity", anchor: "ADBE Anchor Point", time_remap: "ADBE Time Remapping", volume: "ADBE Audio Levels" },
  effectNames: {
    "adbe gaussian blur 2": "gaussian_blur", "adbe gaussian blur": "gaussian_blur", "adbe box blur2": "box_blur", "adbe motion blur": "directional_blur",
    "adbe slider control": "slider_control", "adbe angle control": "angle_control", "adbe checkbox control": "checkbox_control", "adbe color control": "color_control",
    "adbe point control": "point_control", "adbe point3d control": "3d_point_control", "adbe dropdown control": "dropdown_control", "adbe layer control": "layer_control",
    "adbe glo2": "glow", "adbe tint": "tint", "adbe fill": "fill", "adbe invert": "invert", "adbe sharpen": "sharpen", "adbe drop shadow": "drop_shadow"
  },
  settingNames: { "blurriness": "radius", "blur radius": "radius", "blur length": "length", "glow radius": "radius", "glow intensity": "intensity", "shadow color": "color" },
  justify: { left: 7413, right: 7414, center: 7415, justify_left: 7416, justify_right: 7417, justify_center: 7418, justify_all: 7419 },
  states: { needs_output: 3013, waiting: 3015, rendering: 3016, done: 3019, failed: 3018, canceled: 3017, paused: 3015 },
  pending: [],
  property(name) {
    const key = String(name).toLowerCase();
    const found = __ae.names[key];
    if (found !== undefined) return found;
    if (/^[a-z_0-9]+$/.test(key)) return key;
    throw new Error(`Property "${name}" is not known; use names such as Position, Scale, Rotation, Opacity or Anchor Point`);
  },
  comps() { return slate.comp_list().compositions; },
  comp(id) {
    const found = __ae.comps().find((each) => each.id === id);
    if (found === undefined) throw new Error("the composition no longer exists");
    return found;
  },
  footage() { return slate.footage_list().footage; },
  footageItem(id) {
    const found = __ae.footage().find((each) => each.id === id);
    if (found === undefined) throw new Error("the footage item no longer exists");
    return found;
  },
  item(id) {
    if (__ae.comps().some((each) => each.id === id)) return new CompItem(id);
    if (__ae.footage().some((each) => each.id === id)) return new FootageItem(id);
    return null;
  },
  items() {
    const all = [...__ae.comps().map((each) => each.id), ...__ae.footage().map((each) => each.id)].sort((a, b) => a - b);
    return all.map((id) => __ae.item(id));
  },
  word(text) { return String(text).toLowerCase().replace(/[\s_]/g, ""); },
  effectKind(name) {
    const key = String(name).toLowerCase();
    if (__ae.effectNames[key] !== undefined) return __ae.effectNames[key];
    const word = __ae.word(name);
    const found = slate.effect_kinds().effects.find((each) => __ae.word(each.effect) === word || __ae.word(each.title) === word);
    if (found === undefined) throw new Error(`there is no effect "${name}"`);
    return found.effect;
  },
  indexed(target) {
    return new Proxy(target, { get(object, key, receiver) { return typeof key === "string" && /^[0-9]+$/.test(key) ? object.__at(Number(key)) : Reflect.get(object, key, receiver); } });
  },
  callable(group) {
    const call = (which) => group.property(which);
    call.property = (which) => group.property(which);
    call.addProperty = (name) => group.addProperty(name);
    Object.defineProperty(call, "numProperties", { get: () => group.numProperties });
    Object.defineProperty(call, "name", { value: group.name });
    call.matchName = group.matchName;
    return call;
  },
  path(file) { return file instanceof __File || file instanceof __Folder ? file.fsName : String(file); }
};

class __File {
  constructor(path) {
    this.__path = String(path ?? "").replace(/\\/g, "/");
    this.__text = undefined;
    this.__mode = "";
    this.__at = 0;
    this.encoding = "UTF-8";
    this.lineFeed = "Unix";
    this.error = "";
  }
  get fsName() { return this.__path; }
  get absoluteURI() { return this.__path; }
  get fullName() { return this.__path; }
  get name() { const cut = this.__path.lastIndexOf("/"); return cut >= 0 ? this.__path.slice(cut + 1) : this.__path; }
  get displayName() { return this.name; }
  get path() { const cut = this.__path.lastIndexOf("/"); return cut >= 0 ? this.__path.slice(0, cut) : ""; }
  get parent() { return new __Folder(this.path); }
  get exists() { return __file_info__(this.__path) === 1; }
  get length() { const text = __file_read__(this.__path); return text === null ? -1 : text.length; }
  get eof() { return this.__text === undefined || this.__at >= this.__text.length; }
  open(mode = "r") {
    this.__mode = String(mode);
    this.__at = 0;
    if (this.__mode === "r" || this.__mode === "e") {
      const text = __file_read__(this.__path);
      if (text === null && this.__mode === "r") { this.error = "the file cannot be read"; return false; }
      this.__text = text ?? "";
      return true;
    }
    this.__text = this.__mode === "a" ? (__file_read__(this.__path) ?? "") : "";
    return true;
  }
  read(chars) {
    if (this.__text === undefined && !this.open("r")) return "";
    const end = chars === undefined ? this.__text.length : Math.min(this.__text.length, this.__at + chars);
    const made = this.__text.slice(this.__at, end);
    this.__at = end;
    return made;
  }
  readln() {
    if (this.__text === undefined && !this.open("r")) return "";
    let end = this.__text.indexOf("\n", this.__at);
    if (end < 0) end = this.__text.length;
    const made = this.__text.slice(this.__at, end).replace(/\r$/, "");
    this.__at = Math.min(this.__text.length, end + 1);
    return made;
  }
  write(...parts) {
    if (this.__text === undefined) this.open("w");
    this.__text += parts.join("");
    return true;
  }
  writeln(...parts) { return this.write(...parts, "\n"); }
  close() {
    if ((this.__mode === "w" || this.__mode === "a" || this.__mode === "e") && this.__text !== undefined) __file_write__(this.__path, this.__text, false);
    this.__text = undefined;
    this.__mode = "";
    return true;
  }
  remove() { return __file_remove__(this.__path); }
  copy(target) {
    const text = __file_read__(this.__path);
    return text !== null && __file_write__(__ae.path(target), text, false);
  }
  toString() { return this.__path; }
}

function File(path) { return new __File(path); }
File.prototype = __File.prototype;

class __Folder {
  constructor(path) { this.__path = String(path ?? "").replace(/\\/g, "/").replace(/\/$/, ""); }
  get fsName() { return this.__path; }
  get absoluteURI() { return this.__path; }
  get fullName() { return this.__path; }
  get name() { const cut = this.__path.lastIndexOf("/"); return cut >= 0 ? this.__path.slice(cut + 1) : this.__path; }
  get path() { const cut = this.__path.lastIndexOf("/"); return cut >= 0 ? this.__path.slice(0, cut) : ""; }
  get parent() { return new __Folder(this.path); }
  get exists() { return __file_info__(this.__path) === 2; }
  create() { return __folder_make__(this.__path) || this.exists; }
  getFiles(mask) {
    let test = () => true;
    if (typeof mask === "string") {
      const pattern = new RegExp("^" + mask.replace(/[.+^${}()|[\]\\]/g, "\\$&").replace(/\*/g, ".*").replace(/\?/g, ".") + "$", "i");
      test = (name) => pattern.test(name);
    } else if (typeof mask === "function") {
      test = null;
    }
    const found = [];
    for (const name of __file_list__(this.__path)) {
      const folder = name.endsWith("/");
      const clean = folder ? name.slice(0, -1) : name;
      const made = folder ? new __Folder(this.__path + "/" + clean) : new __File(this.__path + "/" + clean);
      if (test === null ? mask(made) : (folder || test(clean))) found.push(made);
    }
    return found;
  }
  toString() { return this.__path; }
}

function Folder(path) { return new __Folder(path); }
Folder.prototype = __Folder.prototype;

function ImportOptions(file) {
  if (!(this instanceof ImportOptions)) return new ImportOptions(file);
  this.file = file;
  this.importAs = ImportAsType.FOOTAGE;
  this.sequence = false;
  this.forceAlphabetical = false;
}
ImportOptions.prototype.canImportAs = function (kind) { return kind === ImportAsType.FOOTAGE; };

class Shape {
  constructor() {
    this.vertices = [];
    this.inTangents = [];
    this.outTangents = [];
    this.closed = true;
    this.featherSegLocs = [];
    this.featherRelSegLocs = [];
    this.featherRadii = [];
  }
}

class MarkerValue {
  constructor(comment = "", chapter = "", url = "", frameTarget = "", cuePointName = "", params) {
    this.comment = String(comment);
    this.chapter = String(chapter);
    this.url = String(url);
    this.frameTarget = String(frameTarget);
    this.cuePointName = String(cuePointName);
    this.eventCuePoint = false;
    this.duration = 0;
    this.label = 0;
    this.protectedRegion = false;
    this.__params = Object.assign({}, params ?? {});
  }
  getParameters() { return Object.assign({}, this.__params); }
  setParameters(params) { this.__params = Object.assign({}, params ?? {}); }
}

class TextDocument {
  constructor(text = "") {
    this.text = String(text);
    this.fontSize = 72;
    this.font = "";
    this.fillColor = [1, 1, 1];
    this.strokeColor = [0, 0, 0];
    this.strokeWidth = 0;
    this.applyFill = true;
    this.applyStroke = false;
    this.justification = ParagraphJustification.CENTER_JUSTIFY;
    this.tracking = 0;
    this.leading = 120;
    this.fauxBold = false;
    this.fauxItalic = false;
    this.underline = false;
    this.allCaps = false;
    this.smallCaps = false;
    this.baselineShift = 0;
    this.boxText = false;
    this.pointText = true;
    this.boxTextSize = [0, 0];
  }
  resetCharStyle() { Object.assign(this, { fontSize: 72, fillColor: [1, 1, 1], strokeColor: [0, 0, 0], strokeWidth: 0, tracking: 0, fauxBold: false, fauxItalic: false, allCaps: false, smallCaps: false, baselineShift: 0 }); }
  resetParagraphStyle() { this.justification = ParagraphJustification.CENTER_JUSTIFY; this.leading = 120; }
}

class Property {
  constructor(layer, name, shown, scope) {
    this.layer = layer;
    this.__slate = name;
    this.__scope = scope ?? {};
    this.__path = this.__scope.effect !== undefined ? `fx${this.__scope.effect}.${name}` : this.__scope.mask !== undefined ? `mask${this.__scope.mask}.${name}` : name;
    this.name = shown ?? __ae.shown[name] ?? String(name);
    this.matchName = __ae.matchNames[name] ?? this.name;
  }
  where(extra) {
    return __ae.clean({ comp: this.layer.containingComp.name, layer: this.layer.__key, ...this.__scope, property: this.__slate, ...extra });
  }
  get __keys() { return slate.key_list(this.where({})).keys; }
  get value() { return this.valueAtTime(undefined); }
  get numKeys() { return slate.property_get(this.where({})).keys; }
  get propertyValueType() {
    const size = slate.property_get(this.where({})).value.length;
    return size === 1 ? PropertyValueType.OneD : size === 2 ? PropertyValueType.TwoD : size === 4 ? PropertyValueType.COLOR : this.__slate === "position" || this.__slate === "anchor" ? PropertyValueType.ThreeD_SPATIAL : PropertyValueType.ThreeD;
  }
  get isTimeVarying() { return this.numKeys > 0 || this.expressionEnabled; }
  get canSetExpression() { return true; }
  get canVaryOverTime() { return true; }
  get parentProperty() { return this.__scope.effect !== undefined ? new Effect(this.layer, Number(this.__scope.effect)) : this.__scope.mask !== undefined ? new MaskProperty(this.layer, Number(this.__scope.mask)) : this.layer.transform; }
  valueAtTime(time, preExpression) {
    const read = slate.property_get(this.where({ time })).value;
    return read.length === 1 ? read[0] : read;
  }
  setValue(value) { slate.property_set(this.where({ value })); }
  setValueAtTime(time, value) { slate.key_add(this.where({ time, value })); }
  setValuesAtTimes(times, values) { times.forEach((time, i) => this.setValueAtTime(time, values[i])); }
  addKey(time) { slate.key_add(this.where({ time, value: this.valueAtTime(time) })); return this.nearestKeyIndex(time); }
  keyTime(index) {
    const key = this.__keys[index - 1];
    if (key === undefined) throw new Error(`there is no keyframe ${index}`);
    return key.time;
  }
  keyValue(index) {
    const key = this.__keys[index - 1];
    if (key === undefined) throw new Error(`there is no keyframe ${index}`);
    return key.value.length === 1 ? key.value[0] : key.value;
  }
  removeKey(index) { slate.key_remove(this.where({ time: this.keyTime(index) })); }
  nearestKeyIndex(time) {
    const keys = this.__keys;
    if (keys.length === 0) throw new Error("the property has no keyframes");
    let best = 0;
    for (let i = 1; i < keys.length; i++) if (Math.abs(keys[i].time - time) < Math.abs(keys[best].time - time)) best = i;
    return best + 1;
  }
  keyInInterpolationType(index) { const key = this.__keys[index - 1]; return key.in === "hold" ? KeyframeInterpolationType.HOLD : key.in === "bezier" ? KeyframeInterpolationType.BEZIER : KeyframeInterpolationType.LINEAR; }
  keyOutInterpolationType(index) { const key = this.__keys[index - 1]; return key.out === "hold" ? KeyframeInterpolationType.HOLD : key.out === "bezier" ? KeyframeInterpolationType.BEZIER : KeyframeInterpolationType.LINEAR; }
  setInterpolationTypeAtKey(index, inType, outType = inType) {
    const time = this.keyTime(index);
    const value = this.keyValue(index);
    const name = (kind) => kind === KeyframeInterpolationType.HOLD ? "hold" : kind === KeyframeInterpolationType.BEZIER ? "ease" : "linear";
    slate.key_add(this.where({ time, value, ease: name(outType === undefined ? inType : outType) }));
  }
  get __expression() {
    const name = this.layer.name;
    return slate.expression_list({ comp: this.layer.containingComp.name }).expressions.find((each) => each.layer === name && each.property === this.__path);
  }
  get expression() {
    const found = this.__expression;
    return found === undefined ? "" : found.expression;
  }
  set expression(source) {
    if (String(source).length === 0) slate.expression_clear(this.where({}));
    else slate.expression_set(this.where({ expression: String(source) }));
  }
  get expressionEnabled() { return this.expression.length > 0; }
  get expressionError() {
    const found = this.__expression;
    return found === undefined || found.error === undefined ? "" : found.error;
  }
}

class TextProperty extends Property {
  constructor(layer) { super(layer, "text", "Source Text"); this.matchName = "ADBE Text Document"; }
  get propertyValueType() { return PropertyValueType.TEXT_DOCUMENT; }
  get numKeys() { return 0; }
  valueAtTime(time) {
    const layer = this.layer.__data;
    const read = (name) => slate.property_get(__ae.clean({ comp: this.layer.containingComp.name, layer: this.layer.__key, property: name, time })).value;
    const doc = new TextDocument(layer.text ?? "");
    doc.fontSize = read("font_size")[0];
    doc.tracking = read("tracking")[0];
    doc.leading = read("leading")[0];
    doc.fillColor = read("fill").slice(0, 3);
    doc.strokeColor = read("stroke").slice(0, 3);
    doc.strokeWidth = read("stroke_width")[0];
    doc.applyStroke = doc.strokeWidth > 0;
    doc.font = layer.font ?? "";
    doc.fauxBold = layer.bold ?? false;
    doc.underline = layer.underline ?? false;
    doc.justification = __ae.justify[layer.align ?? "center"] ?? ParagraphJustification.CENTER_JUSTIFY;
    if (layer.box_width > 0) {
      doc.boxText = true;
      doc.pointText = false;
      doc.boxTextSize = [layer.box_width, layer.box_height ?? 0];
    }
    return doc;
  }
  setValue(value) {
    const base = { comp: this.layer.containingComp.name, layer: this.layer.__key };
    if (!(value instanceof TextDocument)) {
      slate.layer_set({ ...base, text: String(value) });
      return;
    }
    const doc = value;
    const align = Object.keys(__ae.justify).find((key) => __ae.justify[key] === doc.justification) ?? "center";
    slate.layer_set({ ...base, text: doc.text, bold: !!doc.fauxBold, underline: !!doc.underline, align });
    slate.property_set({ ...base, property: "font_size", value: doc.fontSize });
    slate.property_set({ ...base, property: "tracking", value: doc.tracking });
    slate.property_set({ ...base, property: "leading", value: doc.leading });
    slate.property_set({ ...base, property: "fill", value: [...doc.fillColor.slice(0, 3), doc.applyFill ? 1 : 0] });
    slate.property_set({ ...base, property: "stroke", value: [...doc.strokeColor.slice(0, 3), 1] });
    slate.property_set({ ...base, property: "stroke_width", value: doc.applyStroke ? doc.strokeWidth : 0 });
    if (doc.font) slate.text_font({ ...base, family: doc.font });
  }
  setValueAtTime(time, value) { this.setValue(value); }
}

class MaskPathProperty extends Property {
  constructor(layer, index) {
    super(layer, "path", "Mask Path", { mask: String(index) });
    this.matchName = "ADBE Mask Shape";
    this.__mask = index;
  }
  get propertyValueType() { return PropertyValueType.SHAPE; }
  get numKeys() { return 0; }
  valueAtTime(time) {
    const data = slate.mask_list(__ae.clean({ comp: this.layer.containingComp.name, layer: this.layer.__key, time })).masks[this.__mask - 1];
    if (data === undefined) throw new Error("the mask no longer exists");
    const shape = new Shape();
    const values = data.points ?? [];
    for (let i = 0; i + 5 < values.length; i += 6) {
      shape.vertices.push([values[i], values[i + 1]]);
      shape.inTangents.push([values[i + 2], values[i + 3]]);
      shape.outTangents.push([values[i + 4], values[i + 5]]);
    }
    shape.closed = data.closed ?? true;
    return shape;
  }
  __points(shape) {
    if (!(shape instanceof Shape) || shape.vertices.length < 2) throw new Error("a mask path needs a Shape with at least two vertices");
    return shape.vertices.map((point, i) => [point[0], point[1], ...(shape.inTangents[i] ?? [0, 0]), ...(shape.outTangents[i] ?? [0, 0])].join(",")).join(" ");
  }
  setValue(shape) {
    slate.mask_set({ comp: this.layer.containingComp.name, layer: this.layer.__key, mask: String(this.__mask), points: this.__points(shape), closed: shape.closed !== false });
  }
  setValueAtTime(time, shape) {
    const data = slate.mask_list({ comp: this.layer.containingComp.name, layer: this.layer.__key }).masks[this.__mask - 1];
    if (data !== undefined && data.shape !== "path") this.setValue(shape);
    slate.mask_path_key({ comp: this.layer.containingComp.name, layer: this.layer.__key, mask: String(this.__mask), time, points: this.__points(shape) });
  }
}

class PropertyGroup {
  constructor(layer) {
    this.layer = layer;
    this.name = "Transform";
    this.matchName = "ADBE Transform Group";
  }
  property(name) {
    const slateName = __ae.property(name);
    const known = slate.property_list({ comp: this.layer.containingComp.name, layer: this.layer.__key }).properties.some((each) => each.name === slateName);
    if (!known) throw new Error(`Property "${name}" is not on this layer; use names such as Position, Scale, Rotation, Opacity or Anchor Point`);
    return new Property(this.layer, slateName, __ae.shown[slateName] ?? String(name));
  }
  get numProperties() { return 5; }
  get position() { return this.property("Position"); }
  get scale() { return this.property("Scale"); }
  get rotation() { return this.property("Rotation"); }
  get xRotation() { return this.property("X Rotation"); }
  get yRotation() { return this.property("Y Rotation"); }
  get zRotation() { return this.property("Rotation"); }
  get opacity() { return this.property("Opacity"); }
  get anchorPoint() { return this.property("Anchor Point"); }
}

class Effect {
  constructor(layer, index) {
    this.layer = layer;
    this.__index = index;
  }
  get __data() {
    const found = slate.effect_list({ comp: this.layer.containingComp.name, layer: this.layer.__key }).effects[this.__index - 1];
    if (found === undefined) throw new Error("the effect no longer exists");
    return found;
  }
  get name() { return this.__data.title; }
  get matchName() { return this.__data.effect; }
  get propertyIndex() { return this.__index; }
  get enabled() { return this.__data.on; }
  set enabled(on) { slate.effect_set({ comp: this.layer.containingComp.name, layer: this.layer.__key, effect: String(this.__index), on: !!on }); }
  get active() { return this.enabled; }
  get __settings() { return Object.keys(this.__data).filter((key) => !["index", "effect", "title", "on"].includes(key)); }
  get numProperties() { return this.__settings.length; }
  property(which) {
    const settings = this.__settings;
    const alias = typeof which === "string" ? __ae.settingNames[which.toLowerCase()] : undefined;
    const name = typeof which === "number" ? settings[which - 1] : settings.find((each) => __ae.word(each) === __ae.word(which)) ?? settings.find((each) => each === alias);
    if (name === undefined) throw new Error(`the effect has no setting "${which}"; it has ${settings.join(", ")}`);
    return new Property(this.layer, name, name.split("_").map((word) => word.length > 0 ? word[0].toUpperCase() + word.slice(1) : word).join(" "), { effect: String(this.__index) });
  }
  remove() { slate.effect_remove({ comp: this.layer.containingComp.name, layer: this.layer.__key, effect: String(this.__index) }); }
  moveTo(index) { slate.effect_move({ comp: this.layer.containingComp.name, layer: this.layer.__key, effect: String(this.__index), to: index }); this.__index = index; }
}

class EffectGroup {
  constructor(layer) {
    this.layer = layer;
    this.name = "Effects";
    this.matchName = "ADBE Effect Parade";
  }
  get __list() { return slate.effect_list({ comp: this.layer.containingComp.name, layer: this.layer.__key }).effects; }
  get numProperties() { return this.__list.length; }
  property(which) {
    const list = this.__list;
    const at = typeof which === "number" ? which - 1 : list.findIndex((each) => __ae.word(each.title) === __ae.word(which) || __ae.word(each.effect) === __ae.word(which) || __ae.word(each.effect) === __ae.word(__ae.effectNames[String(which).toLowerCase()] ?? ""));
    if (at < 0 || at >= list.length) throw new Error(`the layer has no effect "${which}"`);
    return new Effect(this.layer, at + 1);
  }
  canAddProperty(name) { try { __ae.effectKind(name); return true; } catch (error) { return false; } }
  addProperty(name) {
    const made = slate.effect_add({ comp: this.layer.containingComp.name, layer: this.layer.__key, effect: __ae.effectKind(name) });
    return new Effect(this.layer, made.index);
  }
}

class MaskProperty {
  constructor(layer, index) {
    this.layer = layer;
    this.__index = index;
    this.matchName = "ADBE Mask Atom";
  }
  get __where() { return { comp: this.layer.containingComp.name, layer: this.layer.__key, mask: String(this.__index) }; }
  get __data() {
    const found = slate.mask_list({ comp: this.layer.containingComp.name, layer: this.layer.__key }).masks[this.__index - 1];
    if (found === undefined) throw new Error("the mask no longer exists");
    return found;
  }
  get name() { return this.__data.name; }
  set name(next) { slate.mask_set({ ...this.__where, name: String(next) }); }
  get propertyIndex() { return this.__index; }
  get maskMode() { return MaskMode[this.__data.mode.toUpperCase()] ?? MaskMode.ADD; }
  set maskMode(mode) { slate.mask_set({ ...this.__where, mode: Object.keys(MaskMode).find((key) => MaskMode[key] === mode).toLowerCase() }); }
  get inverted() { return this.__data.inverted; }
  set inverted(on) { slate.mask_set({ ...this.__where, inverted: !!on }); }
  get maskShape() { return new MaskPathProperty(this.layer, this.__index); }
  get maskFeather() { return new Property(this.layer, "feather", "Mask Feather", { mask: String(this.__index) }); }
  get maskOpacity() { return new Property(this.layer, "opacity", "Mask Opacity", { mask: String(this.__index) }); }
  get maskExpansion() { return new Property(this.layer, "expansion", "Mask Expansion", { mask: String(this.__index) }); }
  property(name) {
    const key = __ae.word(name);
    if (key === "maskpath" || key === "adbemaskshape" || key === "maskshape") return this.maskShape;
    if (key === "maskfeather" || key === "adbemaskfeather") return this.maskFeather;
    if (key === "maskopacity" || key === "adbemaskopacity") return this.maskOpacity;
    if (key === "maskexpansion" || key === "adbemaskoffset") return this.maskExpansion;
    throw new Error(`a mask has no property "${name}"`);
  }
  remove() { slate.mask_remove(this.__where); }
}

class MaskGroup {
  constructor(layer) {
    this.layer = layer;
    this.name = "Masks";
    this.matchName = "ADBE Mask Parade";
  }
  get __list() { return slate.mask_list({ comp: this.layer.containingComp.name, layer: this.layer.__key }).masks; }
  get numProperties() { return this.__list.length; }
  property(which) {
    const list = this.__list;
    const at = typeof which === "number" ? which - 1 : list.findIndex((each) => each.name === String(which));
    if (at < 0 || at >= list.length) throw new Error(`the layer has no mask "${which}"`);
    return new MaskProperty(this.layer, at + 1);
  }
  addProperty(name) {
    const made = slate.mask_add({ comp: this.layer.containingComp.name, layer: this.layer.__key });
    return new MaskProperty(this.layer, made.index);
  }
}

class TextGroup {
  constructor(layer) {
    this.layer = layer;
    this.name = "Text";
    this.matchName = "ADBE Text Properties";
  }
  get sourceText() { return new TextProperty(this.layer); }
  property(name) {
    const key = __ae.word(name);
    if (key === "sourcetext" || key === "adbetextdocument") return this.sourceText;
    throw new Error(`text has no property "${name}"`);
  }
}

class MarkerProperty {
  constructor(comp) {
    this.__comp = comp;
    this.name = "Marker";
    this.matchName = "ADBE Marker";
  }
  get __list() { return slate.marker_list({ comp: this.__comp.name }).markers; }
  get numKeys() { return this.__list.length; }
  get propertyValueType() { return PropertyValueType.MARKER; }
  keyTime(index) {
    const found = this.__list[index - 1];
    if (found === undefined) throw new Error(`there is no marker ${index}`);
    return found.time;
  }
  keyValue(index) {
    const found = this.__list[index - 1];
    if (found === undefined) throw new Error(`there is no marker ${index}`);
    return new MarkerValue(found.text ?? "");
  }
  setValueAtTime(time, value) {
    const text = value instanceof MarkerValue ? value.comment : String(value ?? "");
    slate.marker_add(__ae.clean({ comp: this.__comp.name, time, text: text.length > 0 ? text : undefined }));
  }
  removeKey(index) { slate.marker_remove({ comp: this.__comp.name, time: this.keyTime(index) }); }
  nearestKeyIndex(time) {
    const list = this.__list;
    if (list.length === 0) throw new Error("the composition has no markers");
    let best = 0;
    for (let i = 1; i < list.length; i++) if (Math.abs(list[i].time - time) < Math.abs(list[best].time - time)) best = i;
    return best + 1;
  }
}

class Layer {
  constructor(comp, id) {
    this.containingComp = comp;
    this.__id = id;
  }
  get __key() { return `id:${this.__id}`; }
  get __where() { return { comp: this.containingComp.name, layer: this.__key }; }
  get __data() {
    const found = slate.layer_list({ comp: this.containingComp.name }).layers.find((each) => each.id === this.__id);
    if (found === undefined) throw new Error("the layer no longer exists");
    return found;
  }
  get id() { return this.__id; }
  get name() { return this.__data.name; }
  set name(next) { slate.layer_rename({ ...this.__where, name: String(next) }); }
  get index() { return this.__data.index; }
  get enabled() { return this.__data.shown; }
  set enabled(on) { slate.layer_set({ ...this.__where, shown: !!on }); }
  get solo() { return this.__data.solo; }
  set solo(on) { slate.layer_set({ ...this.__where, solo: !!on }); }
  get shy() { return this.__data.shy; }
  set shy(on) { slate.layer_set({ ...this.__where, shy: !!on }); }
  get locked() { return this.__data.locked; }
  set locked(on) { slate.layer_set({ ...this.__where, locked: !!on }); }
  get label() { return this.__data.label; }
  set label(value) { slate.layer_set({ ...this.__where, label: value }); }
  get inPoint() { return this.__data.in; }
  set inPoint(time) { slate.layer_set({ ...this.__where, in: time }); }
  get outPoint() { return this.__data.out; }
  set outPoint(time) { slate.layer_set({ ...this.__where, out: time }); }
  get startTime() { return this.__data.start ?? 0; }
  set startTime(time) { slate.layer_set({ ...this.__where, start: time }); }
  get threeDLayer() { return this.__data.three_d; }
  set threeDLayer(on) { slate.layer_3d({ ...this.__where, on: !!on }); }
  get guideLayer() { return this.__data.guide ?? false; }
  set guideLayer(on) { slate.layer_set({ ...this.__where, guide: !!on }); }
  get adjustmentLayer() { return this.__data.kind === "adjustment"; }
  get audioEnabled() { return !(this.__data.muted ?? false); }
  set audioEnabled(on) { slate.layer_set({ ...this.__where, muted: !on }); }
  get quality() { return this.__data.quality; }
  get effectsActive() { return this.__data.effects; }
  set effectsActive(on) { slate.layer_set({ ...this.__where, effects: !!on }); }
  get preserveTransparency() { return this.__data.preserve_transparency; }
  set preserveTransparency(on) { slate.layer_set({ ...this.__where, preserve_transparency: !!on }); }
  get collapseTransformation() { return this.__data.collapse; }
  set collapseTransformation(on) { slate.layer_set({ ...this.__where, collapse: !!on }); }
  get hasAudio() { return this.__data.kind === "audio" || this.__data.kind === "nested" || (this.source instanceof FootageItem && this.source.hasAudio); }
  get motionBlur() { return this.__data.motion_blur ?? false; }
  set motionBlur(on) { slate.layer_set({ ...this.__where, motion_blur: !!on }); }
  get blendingMode() { return this.__data.blend; }
  set blendingMode(mode) { slate.layer_set({ ...this.__where, blend: String(mode) }); }
  get nullLayer() { return this.__data.kind === "null"; }
  get hasVideo() { return this.__data.kind !== "audio"; }
  get parent() { const id = this.__data.parent; return id ? new Layer(this.containingComp, id) : null; }
  set parent(layer) { slate.layer_set({ ...this.__where, parent: layer === null || layer === undefined ? "" : layer.__key }); }
  setParentWithJump(layer) { this.parent = layer ?? null; }
  get source() {
    const data = this.__data;
    return data.source ? __ae.item(data.source) : null;
  }
  get transform() { return new PropertyGroup(this); }
  get position() { return this.transform.position; }
  get scale() { return this.transform.scale; }
  get rotation() { return this.transform.rotation; }
  get opacity() { return this.transform.opacity; }
  get anchorPoint() { return this.transform.anchorPoint; }
  get Effects() { return new EffectGroup(this); }
  get Masks() { return new MaskGroup(this); }
  get effect() { return __ae.callable(new EffectGroup(this)); }
  get mask() { return __ae.callable(new MaskGroup(this)); }
  get text() { return new TextGroup(this); }
  get sourceText() { return new TextProperty(this); }
  get marker() { throw new Error("Slate keeps markers on compositions; use comp.markerProperty"); }
  property(name) {
    const key = __ae.word(name);
    if (key === "transform" || key === "adbetransformgroup") return this.transform;
    if (key === "effects" || key === "adbeeffectparade") return this.Effects;
    if (key === "masks" || key === "adbemaskparade") return this.Masks;
    if (key === "text" || key === "adbetextproperties") return this.text;
    if (key === "sourcetext" || key === "adbetextdocument") return this.sourceText;
    if (key === "marker" || key === "adbemarker") return this.marker;
    return this.transform.property(name);
  }
  moveToBeginning() { slate.layer_move({ ...this.__where, to: 1 }); }
  moveToEnd() { slate.layer_move({ ...this.__where, to: this.containingComp.numLayers }); }
  moveBefore(layer) { const target = layer.index; slate.layer_move({ ...this.__where, to: this.index < target ? target - 1 : target }); }
  moveAfter(layer) { const target = layer.index; slate.layer_move({ ...this.__where, to: this.index < target ? target : target + 1 }); }
  duplicate() { const made = slate.layer_duplicate(this.__where); return new Layer(this.containingComp, made.id); }
  remove() { slate.layer_remove(this.__where); }
}

class LayerCollection {
  constructor(comp) {
    this.comp = comp;
    return __ae.indexed(this);
  }
  __at(index) { return this.comp.layer(index); }
  get length() { return slate.layer_list({ comp: this.comp.name }).layers.length; }
  __layer(made) { return new Layer(this.comp, made.id); }
  add(item, duration) {
    if (item instanceof FootageItem) return this.__layer(slate.layer_add_footage({ comp: this.comp.name, footage: `id:${item.id}` }));
    if (item instanceof CompItem) return this.__layer(slate.layer_add_comp({ comp: this.comp.name, source: `id:${item.id}` }));
    throw new Error("layers.add takes a footage item or a composition");
  }
  addSolid(color, name, width, height, pixelAspect, duration) {
    return this.__layer(slate.layer_add_solid(__ae.clean({ comp: this.comp.name, name, color: __ae.hex(color), width, height })));
  }
  addText(text) {
    const value = text instanceof TextDocument ? text.text : String(text ?? "");
    const made = this.__layer(slate.layer_add_text({ comp: this.comp.name, text: value }));
    if (text instanceof TextDocument) made.sourceText.setValue(text);
    return made;
  }
  addBoxText(size, text) {
    const made = this.addText(text ?? "");
    slate.text_box({ comp: this.comp.name, layer: made.__key, width: size[0], height: size[1] });
    return made;
  }
  addShape() { return this.__layer(slate.layer_add_shape({ comp: this.comp.name })); }
  addNull(duration) { return this.__layer(slate.layer_add_null({ comp: this.comp.name })); }
  addCamera(name, centerPoint) { return this.__layer(slate.layer_add_camera(__ae.clean({ comp: this.comp.name, name }))); }
  addLight(name, centerPoint) { return this.__layer(slate.layer_add_light(__ae.clean({ comp: this.comp.name, name }))); }
  byName(name) {
    const found = slate.layer_list({ comp: this.comp.name }).layers.find((each) => each.name === name);
    return found === undefined ? null : new Layer(this.comp, found.id);
  }
  precompose(indices, name) {
    if (indices.length !== 1) throw new Error("Slate precomposes one layer at a time; give one index");
    const layer = this.comp.layer(indices[0]);
    slate.layer_precompose(__ae.clean({ comp: this.comp.name, layer: layer.__key, name }));
    const made = __ae.comps().find((each) => each.name === name);
    return made === undefined ? null : new CompItem(made.id);
  }
}

class __Item {
  constructor(id) { this.id = id; }
  get parentFolder() { return app.project.rootFolder; }
}

class CompItem extends __Item {
  constructor(id) {
    super(id);
    this.layers = new LayerCollection(this);
    this.typeName = "Composition";
  }
  get __data() { return __ae.comp(this.id); }
  get name() { return this.__data.name; }
  set name(next) { slate.comp_set({ comp: this.name, name: String(next) }); }
  get width() { return this.__data.width; }
  set width(value) { slate.comp_set({ comp: this.name, width: value }); }
  get height() { return this.__data.height; }
  set height(value) { slate.comp_set({ comp: this.name, height: value }); }
  get duration() { return this.__data.duration; }
  set duration(value) { slate.comp_set({ comp: this.name, duration: value }); }
  get frameRate() { return this.__data.rate; }
  set frameRate(value) { slate.comp_set({ comp: this.name, rate: value }); }
  get frameDuration() { return 1 / this.__data.rate; }
  set frameDuration(value) { slate.comp_set({ comp: this.name, rate: 1 / value }); }
  get pixelAspect() { return 1; }
  get time() { return this.__data.time; }
  set time(value) { slate.comp_time({ comp: this.name, time: value }); }
  get hideShyLayers() { return this.__data.hide_shy; }
  set hideShyLayers(on) { slate.comp_set({ comp: this.name, hide_shy: !!on }); }
  get motionBlur() { return this.__data.motion_blur; }
  set motionBlur(on) { slate.comp_set({ comp: this.name, motion_blur: !!on }); }
  get frameBlending() { return this.__data.frame_blend; }
  set frameBlending(on) { slate.comp_set({ comp: this.name, frame_blend: !!on }); }
  get bgColor() { return this.__data.background; }
  set bgColor(color) { slate.comp_set({ comp: this.name, background: __ae.hex(color) }); }
  get workAreaStart() { return this.__data.work_from; }
  set workAreaStart(time) { const span = this.workAreaDuration; slate.comp_work_area({ comp: this.name, from: time, to: Math.min(this.duration, time + span) }); }
  get workAreaDuration() { const data = this.__data; return data.work_to - data.work_from; }
  set workAreaDuration(span) { slate.comp_work_area({ comp: this.name, from: this.workAreaStart, to: this.workAreaStart + span }); }
  get displayStartTime() { return 0; }
  get numLayers() { return this.layers.length; }
  get markerProperty() { return new MarkerProperty(this); }
  layer(which, offset) {
    const all = slate.layer_list({ comp: this.name }).layers;
    let found;
    if (which instanceof Layer) found = all.find((each) => each.index === which.index + (offset ?? 0));
    else if (typeof which === "number") found = all[which - 1];
    else found = all.find((each) => each.name === which);
    return found === undefined ? null : new Layer(this, found.id);
  }
  openInViewer() { slate.comp_open({ comp: this.name }); }
  duplicate() { return new CompItem(slate.comp_duplicate({ comp: this.name }).id); }
  remove() { slate.comp_remove({ comp: this.name }); }
}

class FootageItem extends __Item {
  constructor(id) {
    super(id);
    this.typeName = "Footage";
  }
  get __data() { return __ae.footageItem(this.id); }
  get name() { return this.__data.name; }
  get file() { return new __File(this.__data.path); }
  get mainSource() { const data = this.__data; const rate = data.kind === "video" ? data.rate : 0; return { file: new __File(data.path), isStill: data.kind === "picture", nativeFrameRate: rate, conformFrameRate: rate, displayFrameRate: rate }; }
  get width() { return this.__data.width ?? 0; }
  get height() { return this.__data.height ?? 0; }
  get duration() { return this.__data.seconds ?? 0; }
  get frameRate() { const data = this.__data; return data.kind === "video" ? data.rate : 0; }
  get frameDuration() { const rate = this.frameRate; return rate > 0 ? 1 / rate : 0; }
  get pixelAspect() { return 1; }
  get hasVideo() { const kind = this.__data.kind; return kind === "video" || kind === "picture"; }
  get hasAudio() { const data = this.__data; return data.kind === "sound" || data.sound === true; }
  get footageMissing() { return !!this.__data.missing; }
  get missingFootagePath() { const data = this.__data; return data.missing ? data.path : ""; }
  get usedIn() { return __ae.comps().filter((comp) => slate.layer_list({ comp: comp.name }).layers.some((each) => each.source === this.id)).map((comp) => new CompItem(comp.id)); }
}

class FolderItem extends __Item {
  constructor() {
    super(0);
    this.name = "Root";
    this.typeName = "Folder";
  }
  get items() { return app.project.items; }
  get numItems() { return __ae.items().length; }
  item(index) { return __ae.items()[index - 1] ?? null; }
}

class ItemCollection {
  constructor() { return __ae.indexed(this); }
  __at(index) { return __ae.items()[index - 1] ?? null; }
  get length() { return __ae.items().length; }
  addComp(name, width, height, pixelAspect, duration, frameRate) {
    const made = slate.comp_create(__ae.clean({ name, width, height, duration, rate: frameRate }));
    return new CompItem(made.id);
  }
  addFolder(name) { throw new Error("Slate's project has no folders yet; every item lives in the root folder"); }
}

class OutputModule {
  constructor(item) {
    this.__item = item;
    this.name = "Output Module";
  }
  get file() { const path = this.__item.__data.path; return path ? new __File(path) : null; }
  set file(target) {
    const item = this.__item;
    const comp = item.__data.comp;
    if (item.__job === null) __ae.pending.splice(__ae.pending.indexOf(item), 1);
    else slate.render_remove({ job: item.__job });
    item.__job = slate.render_add({ comp, path: __ae.path(target) }).job;
    item.__comp = undefined;
  }
  get format() { return this.__item.__data.format; }
}

class RenderQueueItem {
  constructor(job, comp) {
    this.__job = job;
    this.__comp = comp;
  }
  get __data() {
    if (this.__job === null) return { comp: __ae.comp(this.__comp).name, path: "", format: "", state: "needs_output" };
    const found = slate.render_list().jobs.find((each) => each.job === this.__job);
    if (found === undefined) throw new Error("the render queue item no longer exists");
    return found;
  }
  get comp() { const name = this.__data.comp; return new CompItem(__ae.comps().find((each) => each.name === name).id); }
  get status() { return __ae.states[this.__data.state] ?? RQItemStatus.QUEUED; }
  get numOutputModules() { return 1; }
  outputModule(index) { return new OutputModule(this); }
  remove() {
    if (this.__job === null) __ae.pending.splice(__ae.pending.indexOf(this), 1);
    else slate.render_remove({ job: this.__job });
  }
}

class RQItemCollection {
  constructor() { return __ae.indexed(this); }
  __all() { return [...slate.render_list().jobs.map((each) => new RenderQueueItem(each.job)), ...__ae.pending]; }
  __at(index) { return this.__all()[index - 1] ?? null; }
  get length() { return slate.render_list().jobs.length + __ae.pending.length; }
  add(comp) {
    if (!(comp instanceof CompItem)) throw new Error("the render queue takes a composition");
    try {
      return new RenderQueueItem(slate.render_add({ comp: comp.name }).job);
    } catch (error) {
      if (!String(error.message).includes("give a path")) throw error;
    }
    const waiting = new RenderQueueItem(null, comp.id);
    __ae.pending.push(waiting);
    return waiting;
  }
}

class RenderQueue {
  constructor() { this.items = new RQItemCollection(); }
  get numItems() { return this.items.length; }
  item(index) { return this.items[index]; }
  get rendering() { return slate.render_list().jobs.some((each) => each.state === "rendering"); }
  render() {
    if (__ae.pending.length > 0) throw new Error("a render queue item has no output file yet; set its outputModule(1).file");
    slate.render_start({ wait: true, here: true });
  }
  stopRendering() { slate.render_cancel({}); }
  pauseRendering(paused) { if (paused) slate.render_pause({}); else slate.render_resume({}); }
  showWindow(show) {}
}

class Project {
  constructor() {
    this.items = new ItemCollection();
    this.rootFolder = new FolderItem();
    this.renderQueue = new RenderQueue();
    this.bitsPerChannel = 32;
  }
  get numItems() { return this.items.length; }
  item(index) { return __ae.items()[index - 1] ?? null; }
  get activeItem() {
    const found = __ae.comps().find((each) => each.open);
    return found === undefined ? null : new CompItem(found.id);
  }
  get file() { const path = slate.project_info().path; return path ? new __File(path) : null; }
  importFile(options) {
    const file = options instanceof ImportOptions ? options.file : options;
    const made = slate.footage_import({ path: __ae.path(file) });
    return new FootageItem(made.id);
  }
  save(file) {
    const path = file === undefined ? slate.project_info().path : __ae.path(file);
    if (!path) throw new Error("give a file to save the project to");
    slate.project_save({ path });
    return true;
  }
  close() { slate.project_new({}); return true; }
}

const app = {
  project: new Project(),
  version: "Slate",
  buildName: "Slate",
  language: "en_US",
  isRenderEngine: false,
  newProject() { slate.project_new({}); return app.project; },
  open(file) { slate.project_open({ path: __ae.path(file) }); return app.project; },
  beginUndoGroup(name) {},
  endUndoGroup() {},
  purge() {},
  scheduleTask() { throw new Error("Slate runs scripts to the end; there are no tasks to schedule"); }
};
)js";