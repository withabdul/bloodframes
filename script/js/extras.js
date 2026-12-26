(() => {
  const bf = globalThis.__bf;
  const { Array, CustomEvent, Error, Event, EventTarget, JSON, Map, Math, Number, Object, Promise, Set, String, Symbol, TypeError, WeakMap, document, getComputedStyle, parseFloat, parseInt } = globalThis;
  const { nodeAt, CLASSES, dashed, Element, Text, HTMLElement, DocumentFragment, DOMRect, elementsOf, list, make } = bf.dom;

  class LinkElement extends HTMLElement {
    get href() { return this.hasAttribute("href") ? new globalThis.URL(this.getAttribute("href"), document.baseURI).href : ""; }
    set href(url) { this.setAttribute("href", url); }
    toString() { return this.href; }
  }
  CLASSES.a = CLASSES.link = LinkElement;

  const boxOf = (node) => {
    const b = node._box;
    return b ? { width: b[8] ?? b[2], height: b[9] ?? b[3], outerWidth: b[6] ?? b[2], outerHeight: b[7] ?? b[3] } : { width: 0, height: 0, outerWidth: 0, outerHeight: 0 };
  };
  const watchers = new Set();
  class Observer {
    constructor(run) {
      if (typeof run !== "function") throw new TypeError("an observer needs a function");
      this._run = run;
      this._seen = new Map();
    }
    observe(node) {
      if (!(node instanceof Element)) throw new TypeError("an observer needs an element");
      this._seen.set(node, "");
      watchers.add(this);
      Promise.resolve().then(() => this._check());
    }
    unobserve(node) { this._seen.delete(node); }
    disconnect() { this._seen.clear(); watchers.delete(this); }
    takeRecords() { return []; }
    _check() {
      const entries = [];
      for (const [node, before] of this._seen) {
        const [print, entry] = this._look(node);
        if (print === before) continue;
        this._seen.set(node, print);
        entries.push(entry);
      }
      if (entries.length > 0) { try { this._run(entries, this); } catch (e) { bf.fault(e); } }
    }
  }
  class ResizeObserver extends Observer {
    _look(node) {
      const b = boxOf(node);
      const size = (inlineSize, blockSize) => [{ inlineSize, blockSize }];
      return [`${b.width} ${b.height}`, { target: node, contentRect: new DOMRect(0, 0, b.width, b.height), contentBoxSize: size(b.width, b.height), borderBoxSize: size(b.outerWidth, b.outerHeight), devicePixelContentBoxSize: size(b.width, b.height) }];
    }
  }
  class IntersectionObserver extends Observer {
    constructor(run, options = {}) {
      super(run);
      this.root = options.root ?? null;
      this.rootMargin = options.rootMargin ?? "0px";
      this.thresholds = [options.threshold ?? 0].flat();
    }
    _look(node) {
      const rect = node.getBoundingClientRect();
      const frame = this.root instanceof Element ? this.root.getBoundingClientRect() : new DOMRect(0, 0, globalThis.innerWidth, globalThis.innerHeight);
      const left = Math.max(rect.left, frame.left), top = Math.max(rect.top, frame.top);
      const width = Math.min(rect.right, frame.right) - left, height = Math.min(rect.bottom, frame.bottom) - top;
      const isIntersecting = node._box !== null && width >= 0 && height >= 0;
      const area = rect.width * rect.height;
      const ratio = !isIntersecting ? 0 : area > 0 ? width * height / area : 1;
      const passed = this.thresholds.filter((v) => ratio >= v).length;
      return [`${isIntersecting} ${passed}`, { target: node, isIntersecting, intersectionRatio: ratio, boundingClientRect: rect, rootBounds: frame, intersectionRect: isIntersecting ? new DOMRect(left, top, width, height) : new DOMRect(), time: bf.now() }];
    }
  }

  const mutationObservers = new Set();
  class MutationObserver {
    constructor(run) { this._run = run; this._targets = new Map(); this._records = []; }
    observe(node, options = {}) {
      this._targets.set(node, options);
      this._kids = new WeakMap();
      for (const each of [node, ...elementsOf(node, () => true)]) this._kids.set(each, each._kids.slice());
      mutationObservers.add(this);
      bf.noticed = notice;
    }
    disconnect() { this._targets.clear(); this._records = []; mutationObservers.delete(this); if (mutationObservers.size === 0) bf.noticed = null; }
    takeRecords() { return this._records.splice(0); }
    _wants(node, type, name) {
      for (const [target, options] of this._targets) {
        if (target !== node && !(options.subtree && target.contains(node))) continue;
        if (options.attributeFilter && type === "attributes") { if (options.attributeFilter.includes(name)) return true; } else if (options[type]) return true;
      }
      return false;
    }
    _add(record) {
      if (this._records.push(record) > 1) return;
      Promise.resolve().then(() => {
        const records = this.takeRecords();
        if (records.length > 0) { try { this._run(records, this); } catch (e) { bf.fault(e); } }
      });
    }
  }
  const KINDS = { a: "attributes", d: "attributes", t: "characterData", c: "childList" };
  const missingFrom = (known, kids) => {
    const seen = new Set(known);
    return kids.filter((kid) => !seen.has(kid));
  };
  const notice = (fields) => {
    const type = KINDS[fields[0]];
    if (!type) return;
    const target = nodeAt(fields[1]);
    for (const watcher of mutationObservers) {
      const before = watcher._kids.get(target) ?? [];
      if (type === "childList") watcher._kids.set(target, target._kids.slice());
      if (!watcher._wants(target, type, fields[2])) continue;
      const added = type === "childList" ? missingFrom(before, target._kids) : [];
      const removed = type === "childList" ? missingFrom(target._kids, before) : [];
      watcher._add({ type, target, attributeName: type === "attributes" ? fields[2] : null, oldValue: null, addedNodes: list(added), removedNodes: list(removed), previousSibling: null, nextSibling: null });
    }
  };

  const bezier = (x1, y1, x2, y2) => (x) => {
    if (x <= 0 || x >= 1) return Math.max(0, Math.min(1, x));
    const at = (a, b, u) => 3 * (1 - u) * (1 - u) * u * a + 3 * (1 - u) * u * u * b + u * u * u;
    let low = 0, high = 1;
    for (let i = 0; i < 40; i++) { const u = (low + high) / 2; at(x1, x2, u) < x ? (low = u) : (high = u); }
    return at(y1, y2, (low + high) / 2);
  };
  const EASES = { linear: (x) => x, ease: bezier(0.25, 0.1, 0.25, 1), "ease-in": bezier(0.42, 0, 1, 1), "ease-out": bezier(0, 0, 0.58, 1), "ease-in-out": bezier(0.42, 0, 0.58, 1), "step-start": (x) => x > 0 ? 1 : 0, "step-end": (x) => x >= 1 ? 1 : 0 };
  const easeOf = (text = "linear") => {
    const name = String(text).trim();
    if (Object.hasOwn(EASES, name)) return EASES[name];
    const curve = /^cubic-bezier\(([^)]*)\)$/.exec(name);
    if (curve) return bezier(...curve[1].split(",").map(Number));
    const steps = /^steps\(\s*(\d+)\s*(?:,\s*([a-z-]+)\s*)?\)$/.exec(name);
    if (!steps) throw bf.unsupported(`the easing "${name}"`);
    const count = Number(steps[1]);
    const early = /^(start|jump-start)$/.test(steps[2] ?? "");
    return (x) => x >= 1 ? 1 : Math.min(1, (Math.floor(x * count) + (early ? 1 : 0)) / count);
  };

  const NUMBER = /-?(?:\d+\.?\d*|\.\d+)(?:e[-+]?\d+)?/gi;
  const plainColor = (text) => text.replace(/#([0-9a-f]{3,8})\b/gi, (whole, hex) => {
    const full = hex.length < 6 ? [...hex].map((c) => c + c).join("") : hex;
    const part = (i) => parseInt(full.slice(i, i + 2), 16);
    return full.length === 6 ? `rgba(${part(0)}, ${part(2)}, ${part(4)}, 1)` : full.length === 8 ? `rgba(${part(0)}, ${part(2)}, ${part(4)}, ${part(6) / 255})` : whole;
  }).replace(/\brgb\(([^,)]+),([^,)]+),([^,)]+)\)/g, "rgba($1,$2,$3, 1)");
  const mixed = (from, to, k) => {
    if (k === 0) return from;
    if (k === 1) return to;
    let a = plainColor(from), b = plainColor(to);
    const isZero = (text) => /^-?0(\.0+)?$/.test(text.trim());
    if (isZero(a)) a = "0" + b.trim().replace(NUMBER, "");
    if (isZero(b)) b = "0" + a.trim().replace(NUMBER, "");
    const left = a.match(NUMBER) ?? [], right = b.match(NUMBER) ?? [];
    const shape = (text) => text.replace(NUMBER, "#").replace(/\s+/g, "");
    if (left.length === 0 || shape(a) !== shape(b)) return k < 0.5 ? from : to;
    let i = 0;
    const isColor = /^rgba\(/.test(a.trim());
    return a.replace(NUMBER, () => {
      const v = Number(left[i]) + (Number(right[i]) - Number(left[i])) * k;
      return String(isColor && i++ % 4 < 3 ? Math.round(v) : (isColor || i++, v));
    });
  };

  const framesOf = (node, given) => {
    let rows = given;
    if (!Array.isArray(given)) {
      rows = [];
      for (const [name, values] of Object.entries(given ?? {})) {
        if (["offset", "easing", "composite"].includes(name)) continue;
        const each = [values].flat();
        each.forEach((value, i) => rows.push({ [name]: value, offset: each.length === 1 ? 1 : i / (each.length - 1), easing: [given.easing ?? "linear"].flat()[0] }));
      }
      rows.sort((a, b) => a.offset - b.offset);
    }
    const offsets = rows.map((row) => row.offset ?? null);
    if (rows.length > 0) { offsets[offsets.length - 1] ??= 1; if (rows.length > 1) offsets[0] ??= 0; }
    for (let i = 1; i < offsets.length; i++) {
      if (offsets[i] !== null) continue;
      let next = i;
      while (offsets[next] === null) next++;
      const step = (offsets[next] - offsets[i - 1]) / (next - i + 1);
      for (; i < next; i++) offsets[i] = offsets[i - 1] + step;
    }
    const tracks = new Map();
    rows.forEach((row, i) => {
      if (row.composite && row.composite !== "replace") throw bf.unsupported(`Element.animate with composite "${row.composite}"`);
      for (const [name, value] of Object.entries(row)) {
        if (["offset", "easing", "composite", "computedOffset"].includes(name)) continue;
        const property = name === "cssOffset" ? "offset" : name === "cssFloat" ? "float" : dashed(name);
        if (!tracks.has(property)) tracks.set(property, []);
        tracks.get(property).push({ at: offsets[i], value: String(value), ease: easeOf(row.easing) });
      }
    });
    for (const [property, track] of tracks) {
      const own = () => getComputedStyle(node).getPropertyValue(property);
      if (track[0].at > 0) track.unshift({ at: 0, value: own(), ease: EASES.linear });
      if (track[track.length - 1].at < 1) track.push({ at: 1, value: own(), ease: EASES.linear });
    }
    return tracks;
  };

  let animations = [];
  class Animation extends EventTarget {
    constructor(node, keyframes, options) {
      super();
      const given = typeof options === "number" ? { duration: options } : options ?? {};
      this._node = node;
      this._tracks = framesOf(node, keyframes);
      this._timing = { delay: 0, endDelay: 0, iterations: 1, iterationStart: 0, direction: "normal", fill: "none", easing: "linear", ...given, duration: Number(given.duration) || 0 };
      this._ease = easeOf(this._timing.easing);
      this._before = new Map([...this._tracks.keys()].map((name) => [name, node.style.getPropertyValue(name)]));
      this.id = given.id ?? "";
      this.effect = { target: node, getTiming: () => ({ ...this._timing }), getComputedTiming: () => ({ ...this._timing, endTime: this._end, activeDuration: this._active }), getKeyframes: () => [] };
      this._state = { born: bf.now(), held: null, rate: 1, done: false, stopped: false };
      this._renew();
    }
    get _active() { return this._timing.duration * this._timing.iterations; }
    get _end() { return Math.max(0, this._timing.delay + this._active + this._timing.endDelay); }
    _renew() { this.finished = new Promise((resolve) => { this._resolve = resolve; }); this.ready = Promise.resolve(this); }
    get currentTime() { const s = this._state; return s.stopped ? null : s.held ?? Math.min((bf.now() - s.born) * s.rate, this._end); }
    set currentTime(ms) {
      const s = this._state;
      s.stopped = false;
      if (s.held !== null) s.held = Number(ms); else s.born = bf.now() - Number(ms) / s.rate;
      this._show();
    }
    get startTime() { return this._state.held === null ? this._state.born : null; }
    get playbackRate() { return this._state.rate; }
    set playbackRate(rate) { this.updatePlaybackRate(rate); }
    updatePlaybackRate(rate) {
      if (!(rate > 0)) throw bf.unsupported("an animation with a playback rate of zero or less");
      const at = this.currentTime ?? 0;
      this._state.rate = rate;
      this._state.born = bf.now() - at / rate;
    }
    get playState() { const s = this._state; return s.stopped ? "idle" : s.held !== null ? "paused" : this.currentTime >= this._end ? "finished" : "running"; }
    play() {
      const s = this._state;
      const at = s.held ?? this.currentTime ?? 0;
      s.stopped = false;
      s.held = null;
      s.born = bf.now() - (at >= this._end ? 0 : at) / s.rate;
      s.done = false;
      this._show();
    }
    pause() { this._state.held = this.currentTime ?? 0; this._state.stopped = false; }
    finish() { this.currentTime = this._end; }
    cancel() { this._state.stopped = true; this._state.held = null; this._restore(); this.dispatchEvent(new Event("cancel")); }
    reverse() { throw bf.unsupported("Animation.reverse"); }
    commitStyles() { for (const name of this._before.keys()) this._before.set(name, this._node.style.getPropertyValue(name)); }
    persist() {}
    _restore() { for (const [name, value] of this._before) this._node.style.setProperty(name, value); }
    _show() {
      const s = this._state;
      if (s.stopped) return;
      const { delay, duration, iterations, iterationStart, direction, fill } = this._timing;
      const at = this.currentTime;
      const early = at < delay, late = at >= delay + this._active;
      if ((early && !/^(backwards|both)$/.test(fill)) || (late && !/^(forwards|both)$/.test(fill))) this._restore();
      else {
        const inside = Math.max(0, Math.min(at - delay, this._active));
        const turns = (duration > 0 ? inside / duration : early ? 0 : iterations) + iterationStart;
        const last = late && turns > 0 && turns % 1 === 0;
        const turn = last ? turns - 1 : Math.floor(turns);
        let k = last ? 1 : turns - turn;
        if (direction === "reverse" || (direction === "alternate" && turn % 2 === 1) || (direction === "alternate-reverse" && turn % 2 === 0)) k = 1 - k;
        k = this._ease(k);
        for (const [name, track] of this._tracks) {
          let i = track.length - 2;
          while (i > 0 && track[i].at > k) i--;
          const from = track[i], to = track[i + 1];
          const part = to.at > from.at ? (k - from.at) / (to.at - from.at) : 1;
          this._node.style.setProperty(name, mixed(from.value, to.value, from.ease(Math.max(0, Math.min(1, part)))));
        }
      }
      if (at < this._end || s.held !== null || s.done) return;
      s.done = true;
      this._resolve(this);
      this.dispatchEvent(new Event("finish"));
    }
  }
  Element.prototype.animate = function (keyframes, options) {
    const made = new Animation(this, keyframes, options);
    animations.push(made);
    made._show();
    return made;
  };
  const live = (keep) => animations.filter((a) => a.playState !== "idle" && a.playState !== "finished" && keep(a._node));
  Element.prototype.getAnimations = function (options) { return live((node) => node === this || (options?.subtree && this.contains(node))); };
  document.getAnimations = () => live(() => true);

  Element.prototype.checkVisibility = function () { return this._box !== null; };

  class XMLHttpRequest extends EventTarget {
    constructor() { super(); Object.assign(this, { readyState: 0, status: 0, statusText: "", response: null, responseText: "", responseType: "", timeout: 0, withCredentials: false, upload: new EventTarget() }); }
    open(method, url, later = true) {
      if (String(method).toUpperCase() !== "GET") throw bf.unsupported(`XMLHttpRequest with method ${method}`);
      Object.assign(this, { _url: String(url), _later: later, readyState: 1 });
    }
    setRequestHeader() {}
    overrideMimeType() {}
    getResponseHeader() { return null; }
    getAllResponseHeaders() { return ""; }
    abort() { this._stopped = true; }
    send() { if (this._later) Promise.resolve().then(() => this._load()); else this._load(); }
    _load() {
      if (this._stopped) return;
      let bytes = null;
      try { bytes = bf.load(this._url); } catch (e) { bf.report("error", "asset", e.message); }
      this.readyState = 4;
      if (bytes !== null) {
        this.status = 200;
        this.statusText = "OK";
        this.responseURL = this._url;
        const kind = this.responseType;
        const text = kind === "" || kind === "text" || kind === "json" ? new globalThis.TextDecoder().decode(bytes) : "";
        if (kind === "" || kind === "text") this.responseText = text;
        this.response = kind === "arraybuffer" ? bytes : kind === "blob" ? new globalThis.Blob([bytes]) : kind === "json" ? JSON.parse(text) : text;
      }
      for (const type of ["readystatechange", bytes === null ? "error" : "load", "loadend"]) this.dispatchEvent(new Event(type));
    }
  }

  class Storage {
    constructor() { Object.defineProperty(this, "_map", { value: new Map() }); }
    get length() { return this._map.size; }
    key(i) { return [...this._map.keys()][i] ?? null; }
    getItem(name) { return this._map.get(String(name)) ?? null; }
    setItem(name, value) { this._map.set(String(name), String(value)); }
    removeItem(name) { this._map.delete(String(name)); }
    clear() { this._map.clear(); }
  }

  class FontFace {
    constructor(family, source, rules = {}) {
      this.family = String(family).replace(/^["']|["']$/g, "");
      this._source = typeof source === "string" ? source : `url("${bf.dataUrl(new globalThis.Blob([source], { type: "font/ttf" }))}")`;
      Object.assign(this, { style: "normal", weight: "normal", status: "unloaded", ...rules });
      this.loaded = Promise.resolve(this);
    }
    load() { this.status = "loaded"; return this.loaded; }
  }
  const faces = new Map();
  Object.assign(document.fonts, {
    add(face) {
      if (faces.has(face)) return document.fonts;
      const node = make("style", false, bf.newLine());
      node.textContent = `@font-face { font-family: ${JSON.stringify(face.family)}; src: ${face._source}; font-weight: ${face.weight}; font-style: ${face.style}; }`;
      document.head.appendChild(node);
      faces.set(face, node);
      return document.fonts;
    },
    delete(face) { faces.get(face)?.remove(); return faces.delete(face); },
    has: (face) => faces.has(face),
    forEach: (run) => faces.forEach((_, face) => run(face)),
    [Symbol.iterator]: () => faces.keys(),
  });

  class DOMParser {
    parseFromString(text, type) {
      const holder = make(type === "text/html" ? "body" : "div", false, bf.newLine());
      holder.innerHTML = String(text).replace(/<\?xml[^>]*\?>|<!doctype[^>]*>/gi, "");
      const page = new DocumentFragment();
      page.appendChild(holder);
      Object.defineProperties(page, { body: { value: holder }, documentElement: { value: type === "text/html" ? holder : holder.firstElementChild } });
      return page;
    }
  }

  const NodeFilter = { FILTER_ACCEPT: 1, FILTER_REJECT: 2, FILTER_SKIP: 3, SHOW_ALL: 0xffffffff, SHOW_ELEMENT: 1, SHOW_TEXT: 4, SHOW_COMMENT: 128 };
  document.createTreeWalker = (root, show = NodeFilter.SHOW_ALL, filter = null) => {
    const judge = typeof filter === "function" ? filter : filter ? (node) => filter.acceptNode(node) : () => 1;
    const wanted = (node) => (show >>> 0 & (node instanceof Text ? 4 : 1)) !== 0 ? judge(node) : 3;
    const found = [];
    const walk = (node) => {
      for (const kid of node._kids) {
        const answer = wanted(kid);
        if (answer === 1) found.push(kid);
        if (answer !== 2) walk(kid);
      }
    };
    walk(root);
    let at = -1;
    const step = (by) => { const next = at + by; if (next < 0 || next >= found.length) return null; at = next; return found[at]; };
    return { root, whatToShow: show, filter, get currentNode() { return at < 0 ? root : found[at]; }, set currentNode(node) { at = found.indexOf(node); }, nextNode: () => step(1), previousNode: () => step(-1) };
  };
  document.createNodeIterator = document.createTreeWalker;

  class Segmenter {
    constructor(_, options = {}) {
      this._pattern = { grapheme: /\p{RI}\p{RI}|\r\n|[^\p{M}](?:[\p{M}\u200d\ufe0f\u{1f3fb}-\u{1f3ff}]|(?<=\u200d)[^\p{M}])*|\p{M}+/gsu, word: /[\p{L}\p{N}_](?:[\p{L}\p{M}\p{N}_'’.](?=[\p{L}\p{M}\p{N}_])|[\p{L}\p{M}\p{N}_])*|\s+|./gsu, sentence: /[^.!?]*[.!?]*\s*/gsu }[options.granularity ?? "grapheme"];
    }
    segment(text) { return [...String(text).matchAll(this._pattern)].filter((m) => m[0] !== "").map((m) => ({ segment: m[0], index: m.index, input: text, isWordLike: /[\p{L}\p{N}]/u.test(m[0]) })); }
  }
  globalThis.Intl.Segmenter = Segmenter;

  const copyOf = (value, known = new Map()) => {
    if (typeof value === "function") throw new TypeError("a function cannot be cloned");
    if (typeof value !== "object" || value === null) return value;
    if (known.has(value)) return known.get(value);
    if (value instanceof globalThis.Date) return new globalThis.Date(value.getTime());
    if (value instanceof globalThis.ArrayBuffer) return value.slice(0);
    if (globalThis.ArrayBuffer.isView(value)) return value.slice();
    const out = Array.isArray(value) ? [] : value instanceof Map ? new Map() : value instanceof Set ? new Set() : {};
    known.set(value, out);
    if (value instanceof Map) for (const [k, v] of value) out.set(copyOf(k, known), copyOf(v, known));
    else if (value instanceof Set) for (const v of value) out.add(copyOf(v, known));
    else for (const k of Object.keys(value)) out[k] = copyOf(value[k], known);
    return out;
  };

  Object.assign(globalThis, { ResizeObserver, IntersectionObserver, MutationObserver, Animation, XMLHttpRequest, FontFace, DOMParser, NodeFilter, Storage, localStorage: new Storage(), sessionStorage: new Storage() });
  globalThis.structuredClone ??= (value) => copyOf(value);
  globalThis.queueMicrotask ??= (run) => { Promise.resolve().then(run); };
  globalThis.requestIdleCallback = (run) => globalThis.setTimeout(() => run({ didTimeout: false, timeRemaining: () => 50 }), 1);
  globalThis.cancelIdleCallback = globalThis.clearTimeout;

  globalThis.__hyperframes.fitTextFontSize = (text, options = {}) => {
    const { maxWidth, baseFontSize, minFontSize, fontWeight, fontFamily, step } = { maxWidth: 1600, baseFontSize: 78, minFontSize: 42, fontWeight: 900, fontFamily: "Outfit", step: 2, ...options };
    const ruler = make("span", false, 0);
    Object.assign(ruler.style, { position: "absolute", left: "0px", top: "0px", whiteSpace: "nowrap", fontFamily, fontWeight: String(fontWeight) });
    ruler.textContent = String(text);
    document.body.appendChild(ruler);
    const fits = (size) => { ruler.style.fontSize = `${size}px`; return ruler.getBoundingClientRect().width <= maxWidth; };
    let size = baseFontSize;
    while (size > minFontSize && !fits(size)) size = Math.max(minFontSize, size - step);
    const ok = fits(size);
    ruler.remove();
    return { fontSize: size, fits: ok };
  };

  const waiting = [];
  bf.primed = false;
  const isCode = (node) => { const kind = (node.getAttribute("type") ?? "").trim().toLowerCase(); return kind === "" || kind === "module" || /(java|ecma)script$/.test(kind); };
  bf.scriptAdded = (node) => {
    if (node._inert || node._ran || !isCode(node)) return;
    if (bf.primed) return void bf.report("error", "unsupported-script", "A script that is added after the first frame does not run");
    const isModule = node.getAttribute("type")?.trim() === "module";
    if (!node.hasAttribute("src") && node.textContent === "") return;
    node._ran = true;
    if (node.hasAttribute("src") || isModule) return void waiting.push(node);
    try { (0, globalThis.eval)(node.textContent); } catch (e) { bf.fault(e); }
  };
  bf.nextScript = () => waiting.shift()?._id;
  bf.ran = (text) => { const [id, ok] = text.split(" "); nodeAt(Number(id)).dispatchEvent(new Event(ok === "1" ? "load" : "error")); };

  globalThis.__hf = { buildReady: {} };
  const known = new Map();
  bf.isBuilding = () => {
    for (const each of Object.values(globalThis.__hf?.buildReady ?? {})) {
      if (typeof each?.then !== "function" || known.has(each)) continue;
      known.set(each, true);
      each.then(() => known.set(each, false), (e) => { known.set(each, false); bf.fault(e); });
    }
    return [...known.values()].includes(true);
  };

  let frameWork = 0;
  bf.isDrawing = () => frameWork > 0;
  const takeReports = bf.takeReports;
  bf.takeReports = () => {
    bf.flushPens();
    if (frameWork > 0) bf.report("error", "slow-frame", "The work that `hf-seek` waits for does not end without a timer or the network", "");
    frameWork = 0;
    return takeReports();
  };
  bf.announce = (time) => {
    let open = true;
    const waitUntil = (work) => {
      if (!open) throw new Error("waitUntil() must be called while the `hf-seek` listener runs");
      frameWork++;
      const done = () => { frameWork = Math.max(0, frameWork - 1); };
      Promise.resolve(work).then(done, (e) => { done(); bf.fault(e); });
    };
    globalThis.dispatchEvent(new CustomEvent("hf-seek", { detail: { time, waitUntil } }));
    open = false;
  };

  const attempt = (run) => { try { run(); } catch (e) { bf.fault(e); } };
  const enroll = (name, found) => {
    if (!Array.isArray(found) || found.length === 0) return;
    const known = (globalThis[name] ??= []);
    for (const each of found) if (!known.includes(each)) known.push(each);
  };
  const startOf = (node) => {
    const host = node?.isConnected ? node.closest("[data-composition-id]") : null;
    return host ? Number(bf.askBlood("clip", host._id).split(" ")[0]) : 0;
  };
  const wrapped = (at, total) => {
    const rest = at % total;
    return total - rest < 1e-6 ? 0 : rest;
  };
  const placed = (at, total, loops) => Math.min(loops ? wrapped(at, total) : at, total - 1);
  const showLottie = (each, time) => {
    const total = Number(each.totalFrames), frame = time * each.frameRate;
    if (total > 0 && (each.loop === true || frame >= total)) each.goToAndStop(placed(frame, total, each.loop === true), true);
    else each.goToAndStop(time * 1000, false);
  };
  const showDotLottie = (each, time) => {
    const total = Number(each.totalFrames), length = Number(each.duration), loops = each.loop === true;
    each.pause?.();
    if (typeof each.setFrame === "function") {
      if (total > 0 && length > 0) each.setFrame(placed((time * total) / length, total, loops));
    } else if (typeof each.setCurrentRawFrameValue === "function") {
      if (total > 0) each.setCurrentRawFrameValue(placed(time * (each.frameRate ?? 30), total, loops));
    } else if (length > 0) each.seek?.(Math.min(100, ((loops ? time % length : time) / length) * 100));
  };
  const players = (time) => {
    enroll("__hfAnime", globalThis.anime?.running);
    attempt(() => enroll("__hfLottie", globalThis.lottie?.getRegisteredAnimations?.()));
    for (const each of globalThis.__hfAnime ?? []) attempt(() => { each.pause?.(); each.seek?.(time * 1000); });
    for (const each of globalThis.__hfLottie ?? []) attempt(() => {
      const byLottieWeb = typeof each.goToAndStop === "function";
      const own = Math.max(0, time - startOf(byLottieWeb ? each.wrapper : each.canvas));
      byLottieWeb ? showLottie(each, own) : showDotLottie(each, own);
    });
  };
  bf.rewindPlayers = () => players(0);
  bf.showExtras = (time) => {
    players(time);
    for (const each of animations) attempt(() => each._show());
    for (const each of watchers) each._check();
  };
  bf.saveExtras = () => ({ animations: animations.map((a) => [a, { ...a._state }]), watchers: [...watchers].map((w) => [w, new Map(w._seen)]) });
  bf.loadExtras = (saved) => {
    animations = saved.animations.map(([a, state]) => { if (a._state.done && !state.done) a._renew(); a._state = { ...state }; return a; });
    watchers.clear();
    for (const [w, seen] of saved.watchers) { w._seen = new Map(seen); watchers.add(w); }
  };
})();
