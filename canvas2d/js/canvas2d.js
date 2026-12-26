(() => {
  const bf = globalThis.__bf;
  const { Array, ArrayBuffer, Float64Array, ImageBitmap, ImageData, JSON, Map, Math, Number, Object, RangeError, String, TypeError, Uint8Array, Uint8ClampedArray, WeakMap } = globalThis;
  const { HTMLCanvasElement, HTMLImageElement, HTMLMediaElement, OffscreenCanvas, DOMMatrix, ask, safe } = bf.dom;
  const { record, recordBytes, recordColor } = bf;
  const OP = {
    save: 21, restore: 22, setTransform: 25, color: 26, gradient: 27, pattern: 28, alpha: 29, mode: 30, width: 31, cap: 32, join: 33, miter: 34, dash: 35,
    shadowBlur: 37, shadowX: 38, shadowY: 39, smooth: 40, filter: 41, font: 42, spacing: 43, align: 44, baseline: 45, reset: 49,
    text: 59, image: 60, pixels: 61, make: 70, resize: 71, free: 72, picture: 73, dropPicture: 74, copy: 75, roundRect: 10, push: 11, pop: 12,
  };
  const MODES = ["source-over", "source-in", "source-out", "source-atop", "destination-over", "destination-in", "destination-out", "destination-atop", "lighter", "copy", "xor", "multiply", "screen", "overlay", "darken", "lighten", "color-dodge", "color-burn", "hard-light", "soft-light", "difference", "exclusion", "hue", "saturation", "color", "luminosity"];
  const LARGEST_SIDE = 16384, MOST_PIXELS = 16777216, MOST_BYTES = 536870912, MOST_KNOWN = 4096, MOST_SAVES = 65536, COLLECT_AFTER = 67108864;
  const FILL = 0, STROKE = 1, SHADOW = 2;

  let nextId = 1;
  let used = 0;
  let added = 0;
  const cleaners = new Map();
  const sweep = () => {
    for (const id of bf.takeDead()) {
      const clean = cleaners.get(id);
      cleaners.delete(id);
      clean();
    }
  };
  const cleanAfter = (owner, id, clean) => {
    cleaners.set(id, clean);
    Object.defineProperty(owner, "_token", { value: bf.makeToken(id) });
  };
  const reserve = (bytes, what) => {
    sweep();
    added += bytes;
    if (added > COLLECT_AFTER || used + bytes > MOST_BYTES) {
      added = 0;
      bf.loosenNodes();
      bf.collect();
      sweep();
    }
    if (used + bytes > MOST_BYTES) {
      const error = new RangeError(`${what} needs too much memory. All 2D canvases and pictures together can have ${MOST_BYTES >> 20} MB`);
      error.bfCode = "canvas-memory";
      throw error;
    }
    used += bytes;
  };
  const remembered = (make) => {
    const known = new Map();
    return (text) => {
      let value = known.get(text);
      if (value !== undefined) return value;
      if (known.size >= MOST_KNOWN) known.clear();
      known.set(text, (value = make(text)));
      return value;
    };
  };

  const named = remembered((text) => {
    const found = ask("pen-color", safe(text));
    return found === "" ? null : found.split(" ").map(Number);
  });
  const colorOf = (text) => bf.plainColor(text) ?? named(text);
  const byteOf = (v) => Math.round(v * 255);
  const colorText = ([r, g, b, a]) => a >= 1
    ? "#" + [r, g, b].map((v) => byteOf(v).toString(16).padStart(2, "0")).join("")
    : `rgba(${byteOf(r)}, ${byteOf(g)}, ${byteOf(b)}, ${Number(a.toFixed(3))})`;
  const badValue = (name, value) => bf.report("warning", "canvas-value", `The canvas ignores \`${name} = ${JSON.stringify(value)}\`, because it cannot read this value`);

  const UNITS = { px: () => 1, pt: () => 4 / 3, em: (size) => size, rem: () => 16 };
  const lengthOf = (text, size) => {
    const found = /^\s*([+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?)(px|pt|em|rem)\s*$/i.exec(text);
    return found ? Number(found[1]) * UNITS[found[2].toLowerCase()](size) : null;
  };
  const fontOf = remembered((text) => {
    const found = ask("pen-font", safe(text));
    if (found === "") return null;
    const [id, shown, ...notices] = found.split("\x1f");
    return { id: Number(id), text: shown, size: Number(/([\d.e+-]+)px /.exec(shown)[1]), notices: pairs(notices) };
  });
  const pairs = (list) => list.map((_, i) => i).filter((i) => i % 2 === 0).map((i) => [list[i], list[i + 1]]);
  const filterOf = remembered((text) => Number(ask("pen-filter", safe(text)) || -1));
  const checked = new Map();
  const checkWords = (font, text) => {
    if (!/[^\x20-\u024f\s]/.test(text)) return;
    const key = `${font}|${text}`;
    if (checked.size >= MOST_KNOWN) checked.clear();
    if (!checked.has(key)) checked.set(key, ask("pen-notices", font, safe(text)).split("\x1e").filter(Boolean).map((row) => row.split("\x1f")));
    for (const [code, message] of checked.get(key)) bf.report("warning", code, message);
  };

  const START = {
    fillStyle: "#000000", strokeStyle: "#000000", globalAlpha: 1, globalCompositeOperation: "source-over", lineWidth: 1, lineCap: "butt", lineJoin: "miter", miterLimit: 10,
    lineDashOffset: 0, dash: [], shadowColor: "rgba(0, 0, 0, 0)", shadowBlur: 0, shadowOffsetX: 0, shadowOffsetY: 0, filter: "none", imageSmoothingEnabled: true, imageSmoothingQuality: "low",
    font: "10px sans-serif", fontId: 0, fontSize: 10, textAlign: "start", textBaseline: "alphabetic", direction: "ltr", letterSpacing: "0px", wordSpacing: "0px", fontKerning: "auto", fontStretch: "normal", fontVariantCaps: "normal", textRendering: "auto",
  };

  class CanvasGradient {
    addColorStop(offset, color) {
      offset = Number(offset);
      if (!(offset >= 0 && offset <= 1)) throw new RangeError(`addColorStop: the offset ${offset} is not from 0 to 1`);
      const rgba = colorOf(String(color));
      if (!rgba) throw new TypeError(`addColorStop: the color "${color}" is not supported`);
      const stops = this._stops;
      let at = stops.length;
      while (at > 0 && stops[at - 5] > offset) at -= 5;
      if (at === stops.length) stops.push(offset, rgba[0], rgba[1], rgba[2], rgba[3]); else stops.splice(at, 0, offset, ...rgba);
      if (this._user) sendStyle(this._user, this);
    }
  }
  const gradient = (kind, numbers, name) => {
    const values = numbers.map(Number);
    if (values.some((v) => !Number.isFinite(v))) throw new TypeError(`${name} needs finite numbers`);
    const made = Object.create(CanvasGradient.prototype);
    made._head = [kind, ...values];
    made._stops = [];
    made._user = null;
    return made;
  };
  class CanvasPattern {
    setTransform(matrix) {
      this._matrix = matrixOf([matrix]);
      if (this._user) sendStyle(this._user, this);
    }
  }
  const sendStyle = (pen, style) => {
    if (pen._now.fillStyle === style) send(pen, FILL, style);
    if (pen._now.strokeStyle === style) send(pen, STROKE, style);
  };
  const send = (pen, which, style) => {
    style._user = pen;
    if (style instanceof CanvasGradient) record(pen, OP.gradient, which, ...style._head, ...style._stops);
    else record(pen, OP.pattern, which, style._picture, style._repeat, ...style._matrix);
  };
  const matrixOf = (args) => {
    if (args.length >= 6) return args.slice(0, 6).map(Number);
    const m = args[0] ?? {};
    return [m.a ?? m.m11 ?? 1, m.b ?? m.m12 ?? 0, m.c ?? m.m21 ?? 0, m.d ?? m.m22 ?? 1, m.e ?? m.m41 ?? 0, m.f ?? m.m42 ?? 0].map(Number);
  };

  const dropPicture = (id, bytes) => () => {
    used -= bytes;
    record(null, OP.dropPicture, id);
  };
  const upload = (owner, { data, width, height, premultiplied }) => {
    const bytes = width * height * 4, id = nextId++;
    reserve(bytes, "The picture");
    recordBytes(null, OP.picture, data, id, width, height, premultiplied ? 1 : 0);
    if (owner) cleanAfter(owner, id, dropPicture(id, bytes));
    return { id, width, height, bytes };
  };
  const loaded = new Map();
  const imagePicture = (image) => {
    const size = image._size();
    if (!size) return null;
    const url = bf.assetUrl(image.src);
    if (!loaded.has(url)) {
      const [width, height] = size, id = nextId++;
      reserve(width * height * 4, "The image");
      bf.flushPens();
      ask("pen-picture", id, safe(url));
      loaded.set(url, { id, width, height });
    }
    return loaded.get(url);
  };
  const videos = new WeakMap();
  const videoPicture = (video) => {
    if (video._tag !== "video") throw new TypeError("a canvas cannot draw `<audio>`");
    const { width, height } = video._size();
    if (!(width > 0)) return null;
    let own = videos.get(video);
    if (!own) {
      own = { id: nextId++, width, height, at: -1 };
      reserve(width * height * 4, "The video picture");
      videos.set(video, own);
    }
    if (own.at !== bf.now()) {
      bf.flushPens();
      ask("pen-video", video._id, own.id);
      own.at = bf.now();
    }
    return own;
  };
  bf.videoPixels = (video) => {
    const { id, width, height } = videoPicture(video) ?? { id: 0, width: 0, height: 0 };
    return { data: new Uint8Array(id ? ask("pen-picture-bytes", id) : 0), width, height };
  };
  const pictureFrom = (source) => {
    if (source instanceof HTMLImageElement) {
      const found = imagePicture(source);
      return found && { kind: 0, ...found };
    }
    if (source instanceof HTMLCanvasElement || source instanceof OffscreenCanvas) {
      const { width, height } = source;
      if (!width || !height) throw new TypeError("the source canvas has no size");
      if (!source._context) return null;
      if (source._contextKind === "2d") return { kind: 1, id: source._context._id, width, height };
      const picture = upload(null, { data: source._context.bfPixels(), width, height });
      return { kind: 0, ...picture, done: dropPicture(picture.id, picture.bytes) };
    }
    if (source instanceof ImageBitmap) {
      if (!source._picture) throw new TypeError("the ImageBitmap is closed");
      source._upload ??= upload(source, source._picture);
      return { kind: 0, ...source._upload };
    }
    if (source instanceof HTMLMediaElement) {
      const found = videoPicture(source);
      return found && { kind: 0, id: found.id, width: found.width, height: found.height };
    }
    throw new TypeError("the canvas cannot draw this source. Use an image, a canvas, a video or an ImageBitmap");
  };

  const boardBytes = (width, height) => {
    if (width > LARGEST_SIDE || height > LARGEST_SIDE || width * height > MOST_PIXELS) {
      const error = new RangeError(`a canvas of ${width} x ${height} is too large. The limit is ${LARGEST_SIDE} for each side and ${MOST_PIXELS} pixels`);
      error.bfCode = "canvas-size";
      throw error;
    }
    return width * height * 4;
  };
  bf.context2d = (canvas, options) => {
    const { width, height } = canvas;
    const bytes = boardBytes(width, height);
    reserve(bytes, "The canvas");
    const id = nextId++;
    const pen = bf.makePen(id);
    const share = { bytes };
    const hidden = { _id: id, _now: Object.create(START), _depth: 0, _share: share, _alpha: options?.alpha !== false };
    for (const [name, value] of Object.entries(hidden)) Object.defineProperty(pen, name, { value, writable: true });
    Object.defineProperty(pen, "canvas", { value: canvas, enumerable: true });
    record(null, OP.make, id, width, height, canvas instanceof HTMLCanvasElement || Number(canvas._id) < 2 ** 40 ? canvas._id : 0, pen._alpha ? 0 : 1);
    cleanAfter(pen, id, () => {
      used -= share.bytes;
      record(null, OP.free, id);
    });
    return pen;
  };

  const proto = bf.penPrototype;
  const attribute = (name, set) => Object.defineProperty(proto, name, { get() { return this._now[name]; }, set, configurable: true, enumerable: true });
  const numeric = (name, op, fits) => attribute(name, function (v) {
    v = Number(v);
    if (!Number.isFinite(v) || !fits(v) || v === this._now[name]) return;
    this._now[name] = v;
    record(this, op, v);
  });
  const choice = (name, values, op, codeOf = (v) => values.indexOf(v)) => attribute(name, function (v) {
    v = String(v);
    if (v === this._now[name]) return;
    if (!values.includes(v)) return void badValue(name, v);
    this._now[name] = v;
    if (op) record(this, op, codeOf(v));
  });
  const paint = (name, which) => Object.defineProperty(proto, name, {
    get() {
      const now = this._now[name];
      return typeof now === "string" ? colorText(colorOf(now)) : now;
    },
    set(v) {
      if (v === this._now[name]) return;
      if (typeof v === "object" && (v instanceof CanvasGradient || v instanceof CanvasPattern)) {
        this._now[name] = v;
        send(this, which, v);
        return;
      }
      setColor(this, name, which, String(v));
    },
    configurable: true, enumerable: true,
  });
  const setColor = (pen, name, which, text) => {
    if (!recordColor(pen, which, text)) {
      const rgba = named(text);
      if (!rgba) return void badValue(name, text);
      record(pen, OP.color, which, ...rgba);
    }
    pen._now[name] = text;
  };
  paint("fillStyle", FILL);
  paint("strokeStyle", STROKE);
  Object.defineProperty(proto, "shadowColor", {
    get() { return colorText(colorOf(this._now.shadowColor)); },
    set(v) { if (v !== this._now.shadowColor) setColor(this, "shadowColor", SHADOW, String(v)); },
    configurable: true, enumerable: true,
  });
  const any = () => true, positive = (v) => v > 0, notNegative = (v) => v >= 0;
  numeric("globalAlpha", OP.alpha, (v) => v >= 0 && v <= 1);
  numeric("lineWidth", OP.width, positive);
  numeric("miterLimit", OP.miter, positive);
  numeric("shadowBlur", OP.shadowBlur, notNegative);
  numeric("shadowOffsetX", OP.shadowX, any);
  numeric("shadowOffsetY", OP.shadowY, any);
  choice("globalCompositeOperation", MODES, OP.mode);
  choice("lineCap", ["butt", "round", "square"], OP.cap);
  choice("lineJoin", ["miter", "round", "bevel"], OP.join);
  choice("textAlign", ["left", "right", "center", "start", "end"], OP.align, (v) => ({ right: 1, end: 1, center: 2 })[v] ?? 0);
  choice("textBaseline", ["alphabetic", "top", "hanging", "middle", "ideographic", "bottom"], OP.baseline);
  choice("imageSmoothingQuality", ["low", "medium", "high"]);
  choice("textRendering", ["auto", "optimizeSpeed", "optimizeLegibility", "geometricPrecision"]);
  attribute("imageSmoothingEnabled", function (v) {
    v = Boolean(v);
    if (v === this._now.imageSmoothingEnabled) return;
    this._now.imageSmoothingEnabled = v;
    record(this, OP.smooth, v ? 1 : 0);
  });
  attribute("lineDashOffset", function (v) {
    v = Number(v);
    if (!Number.isFinite(v)) return;
    this._now.lineDashOffset = v;
    record(this, OP.dash, v, ...this._now.dash);
  });
  attribute("filter", function (v) {
    v = String(v).trim();
    if (v === this._now.filter) return;
    const id = v === "none" ? 0 : filterOf(v);
    if (id < 0) return void bf.report("error", "unsupported-canvas", `The canvas filter \`${v}\` is not supported. Use blur, drop-shadow, brightness, contrast, saturate, grayscale, hue-rotate, sepia, invert or opacity`);
    this._now.filter = v;
    record(this, OP.filter, id);
  });
  attribute("font", function (v) {
    v = String(v);
    if (v === this._now.font) return;
    const found = fontOf(v);
    if (!found) return void badValue("font", v);
    for (const [code, message] of found.notices) bf.report("warning", code, message);
    this._now.font = found.text;
    this._now.fontId = found.id;
    this._now.fontSize = found.size;
    record(this, OP.font, found.id);
    if (this._now.letterSpacing !== "0px") record(this, OP.spacing, lengthOf(this._now.letterSpacing, found.size));
  });
  attribute("letterSpacing", function (v) {
    const px = lengthOf(String(v), this._now.fontSize);
    if (px === null) return void bf.report("error", "unsupported-canvas", `The canvas letterSpacing \`${v}\` is not supported. Use px, pt, em or rem`);
    this._now.letterSpacing = String(v);
    record(this, OP.spacing, px);
  });
  const fixed = (name, normal) => attribute(name, function (v) {
    if (!normal.includes(String(v))) bf.report("error", "unsupported-canvas", `The canvas property \`${name} = "${v}"\` is not supported`);
  });
  fixed("wordSpacing", ["0px", "0", "normal"]);
  fixed("direction", ["ltr", "inherit"]);
  fixed("fontKerning", ["auto", "normal"]);
  fixed("fontStretch", ["normal"]);
  fixed("fontVariantCaps", ["normal"]);

  const finite = (values) => values.every((v) => Number.isFinite(v));
  const words = (text) => String(text).toWellFormed().replace(/[\t\n\f\r]/g, " ");
  const write = (pen, mode, args) => {
    if (args.length < 3) throw new TypeError("a canvas text needs a text, x and y");
    const text = words(args[0]), x = Number(args[1]), y = Number(args[2]), most = args[3] === undefined ? -1 : Number(args[3]);
    if (!finite([x, y, most]) || text === "") return;
    checkWords(pen._now.fontId, text);
    recordBytes(pen, OP.text, text, mode, x, y, args[3] === undefined ? -1 : Math.max(most, 0));
  };
  const corner = (v) => {
    const point = typeof v === "object" && v !== null;
    const pair = point ? [Number(v.x ?? 0), Number(v.y ?? 0)] : [Number(v), Number(v)];
    if (pair.some((n) => n < 0)) throw new RangeError("roundRect: a radius is negative");
    return pair;
  };
  const roundRect = (args) => {
    const box = args.slice(0, 4).map(Number);
    const given = args[4] === undefined ? [0] : typeof args[4] === "object" && args[4] !== null && typeof args[4].length === "number" ? Array.from(args[4]) : [args[4]];
    if (given.length < 1 || given.length > 4) throw new RangeError("roundRect needs 1 to 4 radii");
    const r = given.map(corner);
    const four = r.length === 1 ? [r[0], r[0], r[0], r[0]] : r.length === 2 ? [r[0], r[1], r[0], r[1]] : r.length === 3 ? [r[0], r[1], r[2], r[1]] : r;
    const all = [...box, ...four.flat()];
    return box.length === 4 && finite(all) ? all : null;
  };
  const whole = (v) => {
    const n = Math.trunc(Number(v));
    if (!Number.isFinite(n) || Math.abs(n) > 2 ** 31) throw new TypeError("the canvas needs whole numbers for pixels");
    return n;
  };
  const upright = (at, size) => size < 0 ? [at + size, -size] : [at, size];
  const isInside = (pen, args, stroke) => {
    const own = typeof args[0] === "object" && args[0] !== null ? args.shift() : null;
    const x = Number(args[0]), y = Number(args[1]), odd = args[2] === "evenodd";
    if (!finite([x, y])) return false;
    if (own) pen.bfTrace(own);
    bf.flushPens();
    return ask("pen-point", pen._id, x, y, odd ? 1 : 0, stroke ? 1 : 0, own ? 1 : 0) === "1";
  };

  const methods = {
    save() {
      if (this._depth >= MOST_SAVES) throw new RangeError(`a canvas can keep ${MOST_SAVES} saved states at most`);
      this._depth++;
      this._now = Object.create(this._now);
      record(this, OP.save);
    },
    restore() {
      if (this._depth === 0) return;
      this._depth--;
      this._now = Object.getPrototypeOf(this._now);
      record(this, OP.restore);
    },
    reset() {
      this._now = Object.create(START);
      this._depth = 0;
      record(this, OP.reset);
    },
    isContextLost() { return false; },
    getContextAttributes() { return { alpha: this._alpha, colorSpace: "srgb", desynchronized: false, willReadFrequently: false }; },
    drawFocusIfNeeded() {},
    drawElementImage() { throw bf.unsupported("drawElementImage"); },
    setTransform(...args) {
      const m = args.length === 0 ? [1, 0, 0, 1, 0, 0] : matrixOf(args);
      if (finite(m)) record(this, OP.setTransform, ...m);
    },
    resetTransform() { record(this, OP.setTransform, 1, 0, 0, 1, 0, 0); },
    getTransform() {
      bf.flushPens();
      return new DOMMatrix(ask("pen-matrix", this._id).split(" ").map(Number));
    },
    setLineDash(list) {
      const dash = Array.from(list, Number);
      if (!finite(dash) || dash.some((v) => v < 0)) return;
      this._now.dash = dash.length % 2 ? [...dash, ...dash] : dash;
      record(this, OP.dash, this._now.lineDashOffset, ...this._now.dash);
    },
    getLineDash() { return this._now.dash.slice(); },
    roundRect(...args) {
      const all = roundRect(args);
      if (all) record(this, OP.roundRect, ...all);
    },
    isPointInPath(...args) { return isInside(this, args, false); },
    isPointInStroke(...args) { return isInside(this, args, true); },
    fillText(...args) { write(this, 0, args); },
    strokeText(...args) { write(this, 1, args); },
    measureText(text) {
      text = words(text);
      checkWords(this._now.fontId, text);
      bf.flushPens();
      const v = ask("pen-measure", this._id, safe(text)).split(" ").map(Number);
      const out = Object.create(TextMetrics.prototype);
      METRICS.forEach((name, i) => { out[name] = v[i]; });
      return out;
    },
    createLinearGradient(...args) {
      const [x0, y0, x1, y1] = args;
      return gradient(0, [x0, y0, 0, x1, y1, 0], "createLinearGradient");
    },
    createRadialGradient(...args) {
      const [x0, y0, r0, x1, y1, r1] = args;
      if (r0 < 0 || r1 < 0) throw new RangeError("createRadialGradient: a radius is negative");
      return gradient(1, [x0, y0, r0, x1, y1, r1], "createRadialGradient");
    },
    createConicGradient(...args) {
      const [angle, x, y] = args;
      return gradient(2, [x, y, angle, 0, 0, 0], "createConicGradient");
    },
    createPattern(source, repeat) {
      const kinds = { repeat: 3, "repeat-x": 1, "repeat-y": 2, "no-repeat": 0 };
      const name = repeat === null || repeat === "" ? "repeat" : String(repeat);
      if (!(name in kinds)) throw new TypeError(`createPattern: "${name}" is not known`);
      const from = pictureFrom(source);
      if (!from) return null;
      const made = Object.create(CanvasPattern.prototype);
      made._repeat = kinds[name];
      made._matrix = [1, 0, 0, 1, 0, 0];
      made._user = null;
      made._picture = from.id;
      made._source = source;
      if (from.kind === 1) {
        const bytes = from.width * from.height * 4;
        reserve(bytes, "The pattern");
        made._picture = nextId++;
        record(null, OP.copy, made._picture, from.id);
        cleanAfter(made, made._picture, dropPicture(made._picture, bytes));
      } else if (from.done) cleanAfter(made, from.id, from.done);
      return made;
    },
    drawImage(source, ...args) {
      if (args.length !== 2 && args.length !== 4 && args.length !== 8) throw new TypeError("drawImage needs 3, 5 or 9 arguments");
      const n = args.map(Number);
      const from = pictureFrom(source);
      if (!from || !finite(n)) return void from?.done?.();
      const cut = n.length === 8 ? n.slice(0, 4) : [0, 0, from.width, from.height];
      const place = n.length === 8 ? n.slice(4) : n.length === 4 ? n : [n[0], n[1], from.width, from.height];
      const [sx, sw] = upright(cut[0], cut[2]), [sy, sh] = upright(cut[1], cut[3]);
      const [dx, dw] = upright(place[0], place[2]), [dy, dh] = upright(place[1], place[3]);
      record(this, OP.image, from.kind, from.id, sx, sy, sw, sh, dx, dy, dw, dh);
      from.done?.();
    },
    createImageData(first, second) {
      return typeof first === "object" ? new ImageData(first.width, first.height) : new ImageData(Math.abs(whole(first)), Math.abs(whole(second)));
    },
    getImageData(...args) {
      const v = args.slice(0, 4).map(whole);
      const [x, w] = upright(v[0], v[2]), [y, h] = upright(v[1], v[3]);
      if (!(w > 0 && h > 0)) throw new RangeError("getImageData needs a width and a height");
      if (w * h > MOST_PIXELS) throw new RangeError(`getImageData can read ${MOST_PIXELS} pixels at most`);
      bf.flushPens();
      return new ImageData(new Uint8ClampedArray(ask("pen-read", this._id, x, y, w, h)), w, h);
    },
    putImageData(image, ...args) {
      const v = args.slice(0, 6).map(whole);
      const { width, height, data } = image;
      const [x, w] = upright(v[2] ?? 0, v[4] ?? width), [y, h] = upright(v[3] ?? 0, v[5] ?? height);
      const left = Math.max(x, 0), top = Math.max(y, 0), right = Math.min(x + w, width), bottom = Math.min(y + h, height);
      if (!ArrayBuffer.isView(data) || data.byteLength < width * height * 4) throw new TypeError("putImageData needs an ImageData with its pixels");
      if (right > left && bottom > top) recordBytes(this, OP.pixels, data, v[0], v[1], left, top, right - left, bottom - top, width, height);
    },
    bfResize(width, height) {
      const bytes = boardBytes(width, height);
      reserve(bytes - this._share.bytes, "The canvas");
      this._share.bytes = bytes;
      this._now = Object.create(START);
      this._depth = 0;
      record(null, OP.resize, this._id, width, height);
    },
    bfPixels() {
      const { width, height } = this.canvas;
      bf.flushPens();
      return ask("pen-read", this._id, 0, 0, width, height);
    },
  };
  for (const [name, value] of Object.entries(methods)) Object.defineProperty(proto, name, { value, writable: true, configurable: true });

  const METRICS = ["width", "actualBoundingBoxLeft", "actualBoundingBoxRight", "actualBoundingBoxAscent", "actualBoundingBoxDescent", "fontBoundingBoxAscent", "fontBoundingBoxDescent", "emHeightAscent", "emHeightDescent", "hangingBaseline", "alphabeticBaseline", "ideographicBaseline"];
  class TextMetrics { constructor() { throw new TypeError("Illegal constructor"); } }

  const pathProto = bf.pathPrototype;
  function Path2D(from) {
    if (!new.target) throw new TypeError("Path2D needs `new`");
    const path = bf.makePath();
    if (from === undefined) return path;
    if (typeof from === "object") bf.extendPath(path, from); else {
      const code = new Float64Array(ask("path-code", safe(String(from))));
      if (code[0] >= 0) bf.report("warning", "canvas-value", `The Path2D data has a mistake at character ${code[0]}. The canvas uses the part before it`);
      bf.extendPath(path, code.subarray(1));
    }
    return path;
  }
  Object.defineProperties(pathProto, {
    constructor: { value: Path2D, writable: true, configurable: true },
    roundRect: { value(...args) { const all = roundRect(args); if (all) bf.pathNumbers(this, OP.roundRect, ...all); }, writable: true, configurable: true },
    addPath: {
      value(path, matrix) {
        const m = matrixOf([matrix]);
        if (!finite(m)) return;
        bf.pathNumbers(this, OP.push, ...m);
        bf.extendPath(this, path);
        bf.pathNumbers(this, OP.pop);
      }, writable: true, configurable: true,
    },
  });
  Path2D.prototype = pathProto;
  const illegal = (name, own) => {
    const type = { [name]: function () { throw new TypeError("Illegal constructor"); } }[name];
    type.prototype = own;
    Object.defineProperty(own, "constructor", { value: type, writable: true, configurable: true });
    return type;
  };
  Object.assign(globalThis, { Path2D, CanvasGradient, CanvasPattern, TextMetrics });
  globalThis.CanvasRenderingContext2D = illegal("CanvasRenderingContext2D", proto);
  globalThis.OffscreenCanvasRenderingContext2D = globalThis.CanvasRenderingContext2D;
})();
