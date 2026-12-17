#include "script/js_scriptui/js_scriptui.h"

const char* const script::js_scriptui_source = R"js(
const ScriptUI = {
  version: "Slate",
  coreVersion: "Slate",
  frameworkName: "Slate",
  environment: { keyboardState: { shiftKey: false, ctrlKey: false, altKey: false, metaKey: false, keyName: "" } },
  Alignment: { LEFT: "left", RIGHT: "right", TOP: "top", BOTTOM: "bottom", CENTER: "center", FILL: "fill" },
  FontStyle: { REGULAR: "REGULAR", BOLD: "BOLD", ITALIC: "ITALIC", BOLDITALIC: "BOLDITALIC" },
  newFont(name, style, size) { return { name: String(name ?? ""), family: String(name ?? ""), style: style ?? "REGULAR", size: size ?? 12 }; },
  getResourceText(text) { return String(text); }
};

const __ui = {
  windows: [],
  next: 1,
  waiting: null,
  closed: false,
  answer: 0,
  line: 20,
  kinds: { dialog: "dialog", palette: "palette", window: "window", panel: "panel", group: "group", button: "button", iconbutton: "button", statictext: "statictext", edittext: "edittext", checkbox: "checkbox", radiobutton: "radiobutton", slider: "slider", scrollbar: "slider", dropdownlist: "dropdownlist", listbox: "listbox", progressbar: "progressbar", item: "item" },
  text(value) { return value === undefined || value === null ? "" : String(value); },
  width(text) {
    let most = 0;
    for (const line of __ui.text(text).split("\n")) most = Math.max(most, __ui_measure__(line));
    return Math.ceil(most);
  },
  lines(text) { return __ui.text(text).split("\n").length; },
  dim(w, h) {
    const made = [w, h];
    made.width = w;
    made.height = h;
    return made;
  },
  point(x, y) {
    const made = [x, y];
    made.x = x;
    made.y = y;
    return made;
  },
  rect(l, t, r, b) {
    const made = [l, t, r, b];
    Object.assign(made, { left: l, top: t, right: r, bottom: b, x: l, y: t, width: r - l, height: b - t });
    return made;
  },
  read(value, index, name, fallback) {
    if (value === null || value === undefined) return fallback;
    if (typeof value[name] === "number") return value[name];
    if (typeof value[index] === "number") return value[index];
    return fallback;
  },
  pair(value, fallback) { return [__ui.read(value, 0, "width", fallback[0]), __ui.read(value, 1, "height", fallback[1])]; },
  box(value) {
    if (value === null || value === undefined) return null;
    const l = __ui.read(value, 0, "left", 0);
    const t = __ui.read(value, 1, "top", 0);
    const r = __ui.read(value, 2, "right", l);
    const b = __ui.read(value, 3, "bottom", t);
    return [l, t, Math.max(0, r - l), Math.max(0, b - t)];
  },
  margins(value) {
    if (typeof value === "number") return [value, value, value, value];
    if (value === null || value === undefined) return [0, 0, 0, 0];
    return [__ui.read(value, 0, "left", 0), __ui.read(value, 1, "top", 0), __ui.read(value, 2, "right", 0), __ui.read(value, 3, "bottom", 0)];
  },
  align(value, fallback) {
    if (value === null || value === undefined) return fallback;
    if (Array.isArray(value)) return [String(value[0] ?? fallback[0]).toLowerCase(), String(value[1] ?? fallback[1]).toLowerCase()];
    const side = String(value).toLowerCase();
    if (side === "left" || side === "right") return [side, fallback[1]];
    if (side === "top" || side === "bottom") return [fallback[0], side];
    return [side, side];
  },
  fills(kid, main) { return Array.isArray(kid.alignment) && String(kid.alignment[main]).toLowerCase() === "fill"; },
  fire(target, name, event) {
    const handler = target["on" + name];
    const made = event ?? { type: name.toLowerCase(), target, bubbles: false };
    let result;
    if (typeof handler === "function") result = handler.call(target, made);
    for (const each of (target.__listeners[name.toLowerCase()] ?? []).slice()) each.call(target, made);
    return result;
  },
  handled(target, name) { return typeof target["on" + name] === "function" || (target.__listeners[name.toLowerCase()] ?? []).length > 0; },
  container(c, orientation, alignChildren, margins) {
    c.children = [];
    c.orientation = orientation;
    c.alignChildren = alignChildren;
    c.margins = margins;
    c.spacing = 10;
  },
  intrinsic(c) {
    const words = __ui.width(c.text);
    if (c.type === "statictext") return [words, __ui.lines(c.text) * __ui.line];
    if (c.type === "button") return [Math.max(72, words + 32), 28];
    if (c.type === "edittext") {
      const chars = c.characters ?? c.properties.characters;
      const wide = chars ? chars * 8 + 16 : Math.max(80, words + 16);
      return [wide, c.properties.multiline ? Math.max(3, __ui.lines(c.text)) * __ui.line + 8 : 28];
    }
    if (c.type === "checkbox" || c.type === "radiobutton") return [24 + words, 24];
    if (c.type === "slider") return [120, 24];
    if (c.type === "progressbar") return [120, 12];
    if (c.type === "dropdownlist" || c.type === "listbox") {
      let most = 0;
      for (const item of c.items) most = Math.max(most, __ui.width(item.text));
      if (c.type === "dropdownlist") return [Math.max(100, most + 44), 28];
      return [Math.max(120, most + 24), Math.max(56, Math.min(8, c.items.length) * 24 + 8)];
    }
    return [0, 0];
  },
  margin(c) {
    const made = __ui.margins(c.margins);
    if (c.type === "panel" && c.parent !== null && c.text.length > 0) made[1] += 10;
    return made;
  },
  measure(c) {
    let w = 0;
    let h = 0;
    if (c.children) {
      const m = __ui.margin(c);
      const gap = typeof c.spacing === "number" ? c.spacing : 10;
      let flowW = 0;
      let flowH = 0;
      let fixedW = 0;
      let fixedH = 0;
      let count = 0;
      for (const kid of c.children) {
        const size = __ui.measure(kid);
        if (kid.__place !== null) {
          fixedW = Math.max(fixedW, kid.__place[0] + size[0]);
          fixedH = Math.max(fixedH, kid.__place[1] + size[1]);
          continue;
        }
        if (c.orientation === "row") {
          flowW += size[0] + (count > 0 ? gap : 0);
          flowH = Math.max(flowH, size[1]);
        } else if (c.orientation === "stack") {
          flowW = Math.max(flowW, size[0]);
          flowH = Math.max(flowH, size[1]);
        } else {
          flowW = Math.max(flowW, size[0]);
          flowH += size[1] + (count > 0 ? gap : 0);
        }
        count++;
      }
      w = Math.max(flowW + m[0] + m[2], fixedW);
      h = Math.max(flowH + m[1] + m[3], fixedH);
      if (c.type === "panel" && c.parent !== null) w = Math.max(w, __ui.width(c.text) + 24);
    } else {
      [w, h] = __ui.intrinsic(c);
    }
    const wanted = __ui.pair(c.preferredSize, [-1, -1]);
    if (wanted[0] >= 0) w = wanted[0];
    if (wanted[1] >= 0) h = wanted[1];
    if (c.__size !== null) [w, h] = c.__size;
    const least = __ui.pair(c.minimumSize, [0, 0]);
    const most = __ui.pair(c.maximumSize, [100000, 100000]);
    w = Math.round(Math.min(Math.max(w, least[0]), most[0]));
    h = Math.round(Math.min(Math.max(h, least[1]), most[1]));
    c.__pref = [w, h];
    return c.__pref;
  },
  cross(side, start, room, size) {
    if (side === "fill") return [start, room];
    if (side === "center") return [start + Math.floor((room - size) / 2), size];
    if (side === "right" || side === "bottom") return [start + room - size, size];
    return [start, size];
  },
  place(c, x, y, w, h) {
    c.__box = [x, y, w, h];
    const px = c.parent !== null ? c.parent.__box[0] : 0;
    const py = c.parent !== null ? c.parent.__box[1] : 0;
    c.__rect = __ui.rect(x - px, y - py, x - px + w, y - py + h);
    if (!c.children) return;
    const m = __ui.margin(c);
    const inner = [x + m[0], y + m[1], Math.max(0, w - m[0] - m[2]), Math.max(0, h - m[1] - m[3])];
    const gap = typeof c.spacing === "number" ? c.spacing : 10;
    const base = __ui.align(c.alignChildren, ["center", "center"]);
    const flow = c.children.filter((kid) => kid.__place === null);
    for (const kid of c.children) if (kid.__place !== null) __ui.place(kid, x + kid.__place[0], y + kid.__place[1], kid.__pref[0], kid.__pref[1]);
    if (c.orientation === "stack") {
      for (const kid of flow) {
        const side = __ui.align(kid.alignment, base);
        const [kx, kw] = __ui.cross(side[0], inner[0], inner[2], kid.__pref[0]);
        const [ky, kh] = __ui.cross(side[1], inner[1], inner[3], kid.__pref[1]);
        __ui.place(kid, kx, ky, kw, kh);
      }
      return;
    }
    const row = c.orientation === "row";
    const main = row ? 0 : 1;
    let total = 0;
    flow.forEach((kid, i) => { total += kid.__pref[main] + (i > 0 ? gap : 0); });
    const extra = Math.max(0, (row ? inner[2] : inner[3]) - total);
    let fillers = flow.filter((kid) => __ui.fills(kid, main));
    if (fillers.length === 0 && base[main] === "fill") fillers = flow;
    let left = extra;
    let at = row ? inner[0] : inner[1];
    if (fillers.length === 0) at += base[main] === "center" ? Math.floor(extra / 2) : base[main] === "right" || base[main] === "bottom" ? extra : 0;
    let filled = 0;
    for (const kid of flow) {
      const side = __ui.align(kid.alignment, base);
      let length = kid.__pref[main];
      if (fillers.includes(kid)) {
        filled++;
        const share = filled === fillers.length ? left : Math.floor(extra / fillers.length);
        length += share;
        left -= share;
      }
      if (row) {
        const [ky, kh] = __ui.cross(side[1], inner[1], inner[3], kid.__pref[1]);
        __ui.place(kid, at, ky, length, kh);
      } else {
        const [kx, kw] = __ui.cross(side[0], inner[0], inner[2], kid.__pref[0]);
        __ui.place(kid, kx, at, kw, length);
      }
      at += length + gap;
    }
  },
  layout(root) {
    const pref = __ui.measure(root);
    let w = pref[0];
    let h = pref[1];
    if (root.__fill && root.__area !== null) {
      w = Math.max(w, root.__area[0]);
      h = Math.max(h, root.__area[1]);
    }
    __ui.place(root, 0, 0, w, h);
    root.__laid = true;
  },
  search(c, test) {
    if (test(c)) return c;
    for (const kid of c.children ?? []) {
      const found = __ui.search(kid, test);
      if (found !== null) return found;
    }
    return null;
  },
  named(c, word) { return c.type === "button" && (new RegExp("^" + word + "$", "i").test(c.name) || new RegExp("^" + word + "$", "i").test(c.text)); },
  defaultOf(root) { return root.defaultElement ?? __ui.search(root, (c) => __ui.named(c, "ok")); },
  cancelOf(root) { return root.cancelElement ?? __ui.search(root, (c) => __ui.named(c, "cancel")); },
  live(c) {
    for (let at = c; at !== null; at = at.parent) if (at.enabled === false || at.visible === false) return false;
    return true;
  },
  make(parent, kind, properties) {
    let made;
    if (kind === "panel") made = new Panel(parent, "", properties);
    else if (kind === "group") made = new Group(parent, properties);
    else if (kind === "button") made = new Button(parent, "", properties);
    else if (kind === "statictext") made = new StaticText(parent, "", properties);
    else if (kind === "edittext") made = new EditText(parent, "", properties);
    else if (kind === "checkbox") made = new Checkbox(parent, "", properties);
    else if (kind === "radiobutton") made = new RadioButton(parent, "", properties);
    else if (kind === "slider") made = new Slider(parent, properties);
    else if (kind === "progressbar") made = new Progressbar(parent, properties);
    else if (kind === "dropdownlist") made = new DropDownList(parent, [], properties);
    else if (kind === "listbox") made = new ListBox(parent, [], properties);
    else throw new Error(`ScriptUI cannot add "${kind}" inside a ${parent.type}`);
    parent.children.push(made);
    return made;
  },
  parse(source) {
    const text = String(source);
    let at = 0;
    const fail = (what) => { throw new SyntaxError(`ScriptUI resource: ${what} at character ${at}`); };
    const space = () => { while (at < text.length && /\s/.test(text[at])) at++; };
    const peek = () => { space(); return text[at]; };
    const expect = (mark) => { if (peek() !== mark) fail(`expected '${mark}'`); at++; };
    const word = () => {
      space();
      const start = at;
      while (at < text.length && /[A-Za-z0-9_$]/.test(text[at])) at++;
      return text.slice(start, at);
    };
    const quoted = () => {
      const mark = text[at];
      let made = "";
      at++;
      while (at < text.length && text[at] !== mark) {
        if (text[at] === "\\" && at + 1 < text.length) {
          at++;
          made += text[at] === "n" ? "\n" : text[at] === "t" ? "\t" : text[at];
        } else {
          made += text[at];
        }
        at++;
      }
      if (at >= text.length) fail("unclosed text");
      at++;
      return made;
    };
    const entries = () => {
      expect("{");
      const made = [];
      while (peek() !== "}") {
        const key = peek() === "'" || peek() === '"' ? quoted() : word();
        if (key === "") fail("expected a name");
        expect(":");
        made.push([key, value()]);
        if (peek() === ",") at++;
        else break;
      }
      expect("}");
      return made;
    };
    const spec = (kind) => ({ __spec: true, kind, entries: peek() === "{" ? entries() : [] });
    const value = () => {
      const next = peek();
      if (next === "'" || next === '"') return quoted();
      if (next === "[") {
        at++;
        const list = [];
        while (peek() !== "]") {
          list.push(value());
          if (peek() === ",") at++;
          else break;
        }
        expect("]");
        return list;
      }
      if (next === "{") {
        const made = {};
        for (const [key, item] of entries()) made[key] = item;
        return made;
      }
      if (next !== undefined && /[-0-9.]/.test(next)) {
        const start = at;
        at++;
        while (at < text.length && /[0-9.eE+-]/.test(text[at])) at++;
        return Number(text.slice(start, at));
      }
      const name = word();
      if (name === "") fail("expected a value");
      if (name === "true") return true;
      if (name === "false") return false;
      if (name === "null") return null;
      if (name === "undefined") return undefined;
      if (peek() === "{" || __ui.kinds[name.toLowerCase()] !== undefined) return spec(name);
      return name;
    };
    const root = spec(word());
    if (root.kind === "") fail("expected an element type");
    space();
    if (at < text.length) fail("unexpected text");
    return root;
  },
  specProperties(spec) {
    const found = spec.entries.find((entry) => entry[0] === "properties");
    return found ? found[1] : undefined;
  },
  apply(target, spec) {
    for (const [key, item] of spec.entries) {
      if (item !== null && typeof item === "object" && item.__spec) {
        const kind = __ui.kinds[item.kind.toLowerCase()];
        if (kind === undefined) throw new Error(`ScriptUI has no element "${item.kind}"`);
        const child = __ui.make(target, kind, __ui.specProperties(item));
        if (!child.name) child.name = key;
        target[key] = child;
        __ui.apply(child, item);
      } else if (key === "properties") {
        Object.assign(target.properties, item);
        if (item && item.name) target.name = item.name;
        if (item && item.resizeable && target.parent === null) target.__fill = true;
      } else if (key === "items" && target instanceof __UIList) {
        for (const each of item) target.add("item", each);
      } else {
        target[key] = item;
      }
    }
  },
  show(root) {
    if (!__ui.windows.includes(root)) __ui.windows.push(root);
    root.__closed = false;
    root.visible = true;
    __ui.layout(root);
    __ui.fire(root, "Show");
    if (root.type !== "dialog") return undefined;
    __ui.waiting = root;
    __ui.closed = false;
    let answer;
    try {
      answer = __ui_wait__();
    } catch (error) {
      __ui.waiting = null;
      __ui.close(root, 2);
      throw error;
    }
    __ui.waiting = null;
    return answer;
  },
  close(root, result) {
    if (root.__closed) return false;
    if (__ui.fire(root, "Close") === false) return false;
    root.__closed = true;
    root.visible = false;
    const at = __ui.windows.indexOf(root);
    if (at >= 0) __ui.windows.splice(at, 1);
    if (__ui.waiting === root) {
      __ui.answer = result === undefined ? 2 : result;
      __ui.closed = true;
    }
    return true;
  },
  press(c) {
    if (c.type === "checkbox") {
      c.value = !c.value;
      __ui.fire(c, "Click");
      return;
    }
    if (c.type === "radiobutton") {
      if (!c.value) {
        for (const kid of c.parent.children) if (kid !== c && kid.type === "radiobutton") kid.value = false;
        c.value = true;
      }
      __ui.fire(c, "Click");
      return;
    }
    if (c.type !== "button") return;
    const root = c.window;
    const handled = __ui.handled(c, "Click");
    __ui.fire(c, "Click");
    if (handled || root.type !== "dialog" || root.__closed) return;
    if (c === __ui.defaultOf(root)) root.close(1);
    else if (c === __ui.cancelOf(root)) root.close(2);
  },
  record(c, on) {
    const box = c.__box;
    let value = 0;
    let extra = null;
    let flags = 0;
    if (c.type === "checkbox" || c.type === "radiobutton") value = c.value ? 1 : 0;
    else if (c.type === "slider" || c.type === "progressbar") {
      value = Number(c.value) || 0;
      extra = [Number(c.minvalue) || 0, Number(c.maxvalue) || 0];
    } else if (c.type === "dropdownlist" || c.type === "listbox") {
      value = c.__sel;
      extra = c.items.map((item) => item.text);
    }
    if (c.properties.multiline) flags |= 1;
    if (c.properties.readonly) flags |= 2;
    if (c.properties.noecho) flags |= 4;
    if (c.type === "button" && c.window.type === "dialog" && c === __ui.defaultOf(c.window)) flags |= 8;
    return [c.__id, c.type, box[0], box[1], box[2], box[3], c.text, value, on, extra, flags, c.name];
  }
};

class __UILayout {
  constructor(owner) { this.__owner = owner; }
  layout(recalculate) { __ui.layout(this.__owner); }
  resize() { __ui.layout(this.__owner); }
}

class __UIGraphics {
  constructor() {
    this.font = ScriptUI.newFont("Slate", "REGULAR", 12);
    this.foregroundColor = null;
    this.backgroundColor = null;
    this.disabledForegroundColor = null;
    this.disabledBackgroundColor = null;
    this.PenType = { SOLID_COLOR: 0, THEME_COLOR: 1 };
    this.BrushType = { SOLID_COLOR: 0, THEME_COLOR: 1 };
  }
  newPen(type, color, width) { return { penType: type, color, lineWidth: width ?? 1 }; }
  newBrush(type, color) { return { brushType: type, color }; }
  measureString(text) { return __ui.dim(__ui.width(text), __ui.lines(text) * __ui.line); }
}

class __UIElement {
  constructor(type, parent, text, properties) {
    this.type = type;
    this.parent = parent;
    this.window = parent === null ? this : parent.window;
    this.properties = Object.assign({}, properties ?? {});
    this.name = this.properties.name ?? "";
    this.text = __ui.text(text);
    this.enabled = true;
    this.visible = true;
    this.helpTip = "";
    this.alignment = null;
    this.preferredSize = __ui.dim(-1, -1);
    this.minimumSize = __ui.dim(0, 0);
    this.maximumSize = __ui.dim(100000, 100000);
    this.justify = "left";
    this.active = false;
    this.graphics = new __UIGraphics();
    this.__id = __ui.next++;
    this.__box = [0, 0, 0, 0];
    this.__rect = __ui.rect(0, 0, 0, 0);
    this.__pref = [0, 0];
    this.__place = null;
    this.__size = null;
    this.__listeners = {};
  }
  get bounds() { return this.__rect; }
  set bounds(value) {
    const read = __ui.box(value);
    if (read === null) return;
    this.__place = [read[0], read[1]];
    this.__size = [read[2], read[3]];
    this.__rect = __ui.rect(read[0], read[1], read[0] + read[2], read[1] + read[3]);
  }
  get size() { return __ui.dim(this.__box[2], this.__box[3]); }
  set size(value) { this.__size = __ui.pair(value, [0, 0]); }
  get location() { return __ui.point(this.__rect[0], this.__rect[1]); }
  set location(value) { this.__place = [__ui.read(value, 0, "x", 0), __ui.read(value, 1, "y", 0)]; }
  get frameBounds() { return this.__rect; }
  addEventListener(name, handler) {
    const key = String(name).toLowerCase();
    if (!this.__listeners[key]) this.__listeners[key] = [];
    this.__listeners[key].push(handler);
  }
  removeEventListener(name, handler) {
    const list = this.__listeners[String(name).toLowerCase()] ?? [];
    const at = list.indexOf(handler);
    if (at >= 0) list.splice(at, 1);
  }
  dispatchEvent(event) {
    const type = String(event.type ?? event);
    __ui.fire(this, type[0].toUpperCase() + type.slice(1), typeof event === "object" ? event : undefined);
    return true;
  }
  notify(name) {
    const fallback = this.type === "button" || this.type === "checkbox" || this.type === "radiobutton" ? "onClick" : "onChange";
    const wanted = String(name ?? fallback);
    if (wanted === "onClick" && (this.type === "checkbox" || this.type === "radiobutton" || this.type === "button")) __ui.press(this);
    else __ui.fire(this, wanted.replace(/^on/, ""));
  }
  show() { this.visible = true; }
  hide() { this.visible = false; }
  add(type, bounds, a, b, c, d) {
    if (!this.children) throw new Error(`a ${this.type} cannot hold other elements`);
    if (typeof type === "string" && type.includes("{")) {
      const spec = __ui.parse(type);
      const kind = __ui.kinds[spec.kind.toLowerCase()];
      if (kind === undefined) throw new Error(`ScriptUI has no element "${spec.kind}"`);
      const child = __ui.make(this, kind, __ui.specProperties(spec));
      __ui.apply(child, spec);
      return child;
    }
    const kind = __ui.kinds[String(type).toLowerCase()];
    if (kind === undefined) throw new Error(`ScriptUI has no element "${type}"`);
    let properties = b;
    if (kind === "slider") properties = d;
    if (kind === "progressbar") properties = c;
    const child = __ui.make(this, kind, properties);
    if (kind === "slider") {
      if (a !== undefined) child.value = Number(a);
      if (b !== undefined) child.minvalue = Number(b);
      if (c !== undefined) child.maxvalue = Number(c);
    } else if (kind === "progressbar") {
      if (a !== undefined) child.value = Number(a);
      if (b !== undefined) child.maxvalue = Number(b);
    } else if (kind === "dropdownlist" || kind === "listbox") {
      if (Array.isArray(a)) for (const each of a) child.add("item", each);
    } else if (a !== undefined) {
      child.text = __ui.text(a);
    }
    if (bounds !== undefined && bounds !== null) child.bounds = bounds;
    return child;
  }
  remove(which) {
    if (!this.children) throw new Error(`a ${this.type} holds no elements`);
    const at = typeof which === "number" ? which : this.children.findIndex((kid) => kid === which || kid.name === which);
    if (at >= 0 && at < this.children.length) this.children.splice(at, 1);
  }
  findElement(name) { return __ui.search(this, (c) => c !== this && c.name === name); }
}

class Window extends __UIElement {
  constructor(type, title, bounds, properties) {
    const spec = typeof type === "string" && type.includes("{") ? __ui.parse(type) : null;
    const kind = String(spec ? spec.kind : type ?? "window").toLowerCase();
    if (kind !== "dialog" && kind !== "palette" && kind !== "window") throw new Error(`a Window is a dialog, palette or window, not "${spec ? spec.kind : type}"`);
    super(kind, null, spec ? "" : title, spec ? __ui.specProperties(spec) : properties);
    __ui.container(this, "column", ["center", "top"], 15);
    this.layout = new __UILayout(this);
    this.defaultElement = null;
    this.cancelElement = null;
    this.opacity = 1;
    this.__closed = false;
    this.__laid = false;
    this.__fill = !!this.properties.resizeable;
    this.__area = null;
    if (bounds !== undefined && bounds !== null) this.bounds = bounds;
    if (spec) __ui.apply(this, spec);
  }
  show() { return __ui.show(this); }
  hide() { __ui.close(this, 0); }
  close(result) { return __ui.close(this, result); }
  center() {}
  update() {}
}

Window.alert = function (text) { alert(text); };

Window.confirm = function (message, noAsDefault, title) {
  const box = new Window("dialog", title ?? "Confirm");
  box.add("statictext", undefined, message);
  const row = box.add("group");
  const yes = row.add("button", undefined, "Yes");
  const no = row.add("button", undefined, "No");
  yes.onClick = () => box.close(1);
  no.onClick = () => box.close(2);
  box.defaultElement = noAsDefault ? no : yes;
  box.cancelElement = no;
  return box.show() === 1;
};

Window.prompt = function (message, preset, title) {
  const box = new Window("dialog", title ?? "Prompt");
  box.alignChildren = ["fill", "top"];
  box.add("statictext", undefined, message);
  const field = box.add("edittext", undefined, preset ?? "");
  field.characters = 30;
  const row = box.add("group");
  row.alignment = "right";
  row.add("button", undefined, "OK", { name: "ok" });
  row.add("button", undefined, "Cancel", { name: "cancel" });
  return box.show() === 1 ? field.text : null;
};

class Panel extends __UIElement {
  constructor(parent, text, properties) {
    super("panel", parent ?? null, text, properties);
    if (parent === null || parent === undefined) {
      __ui.container(this, "column", ["left", "top"], 10);
      this.layout = new __UILayout(this);
      this.__closed = false;
      this.__laid = false;
      this.__fill = true;
      this.__area = null;
    } else {
      __ui.container(this, "column", ["center", "top"], 12);
    }
  }
  show() {
    if (this.parent === null) return __ui.show(this);
    this.visible = true;
  }
  hide() {
    if (this.parent === null) __ui.close(this, 0);
    else this.visible = false;
  }
  close(result) { return this.parent === null ? __ui.close(this, result) : false; }
}

class Group extends __UIElement {
  constructor(parent, properties) {
    super("group", parent, "", properties);
    __ui.container(this, "row", ["center", "center"], 0);
  }
}

class Button extends __UIElement {
  constructor(parent, text, properties) { super("button", parent, text, properties); }
}

class StaticText extends __UIElement {
  constructor(parent, text, properties) { super("statictext", parent, text, properties); }
}

class EditText extends __UIElement {
  constructor(parent, text, properties) {
    super("edittext", parent, text, properties);
    this.characters = this.properties.characters;
    this.textselection = "";
  }
}

class Checkbox extends __UIElement {
  constructor(parent, text, properties) {
    super("checkbox", parent, text, properties);
    this.value = false;
  }
}

class RadioButton extends __UIElement {
  constructor(parent, text, properties) {
    super("radiobutton", parent, text, properties);
    this.value = false;
  }
}

class Slider extends __UIElement {
  constructor(parent, properties) {
    super("slider", parent, "", properties);
    this.value = 0;
    this.minvalue = 0;
    this.maxvalue = 100;
  }
}

class Progressbar extends __UIElement {
  constructor(parent, properties) {
    super("progressbar", parent, "", properties);
    this.value = 0;
    this.minvalue = 0;
    this.maxvalue = 100;
  }
}

class ListItem {
  constructor(list, text, index) {
    this.parent = list;
    this.type = "item";
    this.text = __ui.text(text);
    this.index = index;
    this.image = null;
    this.checked = false;
    this.subItems = [];
  }
  get selected() { return this.parent.__sel === this.index; }
  set selected(on) {
    if (on) this.parent.selection = this.index;
    else if (this.parent.__sel === this.index) this.parent.selection = null;
  }
  toString() { return this.text; }
}

class __UIList extends __UIElement {
  constructor(type, parent, items, properties) {
    super(type, parent, "", properties);
    this.items = [];
    this.__sel = -1;
    for (const each of Array.isArray(items) ? items : this.properties.items ?? []) this.add("item", each);
  }
  add(kind, text) {
    const what = String(kind).toLowerCase();
    if (what !== "item" && what !== "separator") throw new Error(`a ${this.type} holds items, not "${kind}"`);
    const item = new ListItem(this, what === "separator" ? "-" : text, this.items.length);
    this.items.push(item);
    return item;
  }
  remove(which) {
    const at = typeof which === "number" ? which : which instanceof ListItem ? which.index : this.items.findIndex((item) => item.text === String(which));
    if (at < 0 || at >= this.items.length) return;
    this.items.splice(at, 1);
    this.items.forEach((item, i) => { item.index = i; });
    if (this.__sel === at) this.__sel = -1;
    else if (this.__sel > at) this.__sel--;
  }
  removeAll() {
    this.items = [];
    this.__sel = -1;
  }
  find(text) { return this.items.find((item) => item.text === String(text)) ?? null; }
  get selection() { return this.__sel >= 0 && this.__sel < this.items.length ? this.items[this.__sel] : null; }
  set selection(value) {
    let index = -1;
    if (typeof value === "number") index = value;
    else if (value instanceof ListItem) index = value.index;
    else if (value !== null && value !== undefined) {
      const found = this.find(value);
      index = found ? found.index : -1;
    }
    if (index < 0 || index >= this.items.length) index = -1;
    if (index === this.__sel) return;
    this.__sel = index;
    __ui.fire(this, "Change");
  }
}

class DropDownList extends __UIList {
  constructor(parent, items, properties) { super("dropdownlist", parent, items, properties); }
}

class ListBox extends __UIList {
  constructor(parent, items, properties) { super("listbox", parent, items, properties); }
}

function __ui_windows() { return __ui.windows.slice(); }

function __ui_draw(root) {
  if (!root.__laid) __ui.layout(root);
  const out = [];
  const walk = (c, live) => {
    if (c.visible === false) return;
    const on = live && c.enabled !== false;
    out.push(__ui.record(c, on));
    for (const kid of c.children ?? []) walk(kid, on);
  };
  walk(root, true);
  out[0][7] = __ui.waiting === root ? 1 : 0;
  return out;
}

function __ui_find(root, key) {
  const word = String(key);
  const found = __ui.search(root, (c) => c !== root && (c.name === word || c.text === word || "#" + c.__id === word));
  return found === null ? -1 : found.__id;
}

function __ui_event(root, id, kind, data) {
  const c = __ui.search(root, (each) => each.__id === id);
  if (c === null || !__ui.live(c) || root.__closed) return false;
  if (kind === "press") __ui.press(c);
  else if (kind === "check") {
    if (!!c.value !== !!data) __ui.press(c);
  } else if (kind === "text") {
    c.text = __ui.text(data);
    __ui.fire(c, "Changing");
  } else if (kind === "commit") {
    if (data !== undefined) c.text = __ui.text(data);
    __ui.fire(c, "Change");
  } else if (kind === "value") {
    const low = Math.min(Number(c.minvalue) || 0, Number(c.maxvalue) || 0);
    const high = Math.max(Number(c.minvalue) || 0, Number(c.maxvalue) || 0);
    c.value = Math.min(high, Math.max(low, Number(data)));
    __ui.fire(c, "Changing");
  } else if (kind === "release") __ui.fire(c, "Change");
  else if (kind === "set") {
    if (c.type === "checkbox" || c.type === "radiobutton") {
      const on = data === true || data === 1 || data === "true" || data === "1";
      if (!!c.value !== on) {
        if (on || c.type === "checkbox") __ui.press(c);
        else c.value = false;
      }
    } else if (c.type === "slider") {
      __ui_event(root, id, "value", data);
      __ui.fire(c, "Change");
    } else if (c.type === "progressbar") c.value = Number(data);
    else if (c.type === "dropdownlist" || c.type === "listbox") {
      c.selection = typeof data === "string" && /^[0-9]+$/.test(data) && c.find(data) === null ? Number(data) : data;
    } else if (c.type === "edittext") {
      c.text = __ui.text(data);
      __ui.fire(c, "Changing");
      __ui.fire(c, "Change");
    } else c.text = __ui.text(data);
  }
  else if (kind === "pick") c.selection = data;
  else if (kind === "double") __ui.fire(c, "DoubleClick");
  else return false;
  return true;
}

function __ui_key(root, key) {
  if (root.__closed) return false;
  if (key === "enter" && root.type === "dialog") {
    const found = __ui.defaultOf(root);
    if (found !== null && __ui.live(found)) __ui.press(found);
    return found !== null;
  }
  if (key === "escape" && root.type === "dialog") {
    const found = __ui.cancelOf(root);
    if (found !== null && __ui.live(found)) __ui.press(found);
    else root.close(2);
    return true;
  }
  return false;
}

function __ui_fit(root, w, h) {
  if (!root.__fill) return false;
  if (root.__area !== null && root.__area[0] === w && root.__area[1] === h && root.__laid) return false;
  root.__area = [w, h];
  __ui.layout(root);
  __ui.fire(root, "Resize");
  return true;
}

function __ui_close(root, result) { return root.close(result); }

function __ui_settle() {
  if (!__ui.closed) return null;
  __ui.closed = false;
  return [__ui.answer];
}

function __ui_describe() {
  return JSON.stringify(__ui.windows.map((root) => ({
    title: root.text,
    type: root.type,
    waiting: __ui.waiting === root,
    size: [root.__box[2], root.__box[3]],
    controls: __ui_draw(root).slice(1).map((row) => {
      const made = { id: row[0], type: row[1], name: row[11], text: row[6], enabled: row[8], box: [row[2], row[3], row[4], row[5]] };
      if (row[1] === "checkbox" || row[1] === "radiobutton") made.value = row[7] === 1;
      if (row[1] === "slider" || row[1] === "progressbar") made.value = row[7];
      if (row[9] !== null && (row[1] === "dropdownlist" || row[1] === "listbox")) {
        made.items = row[9];
        made.selection = row[7];
      }
      return made;
    })
  })));
}

{
  let docked = null;
  try {
    docked = __ui_dock__();
  } catch (error) {
    docked = null;
  }
  if (docked !== null && docked !== undefined) {
    const panel = new Panel(null, docked);
    __ui.windows.push(panel);
    __ui_this__(panel);
  }
}
)js";