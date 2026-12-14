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

const app = {
  project: new Project(),
  version: "Slate",
  beginUndoGroup(name) {},
  endUndoGroup() {}
};
)js";