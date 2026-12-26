(() => {
  const bf = globalThis.__bf;
  const all = [];
  let ops = [];
  let dirty = new Set();
  let reflowed = new Set();
  const PAINT = new Set("transform translate rotate scale will-change opacity visibility color background-color fill stroke stroke-dasharray stroke-dashoffset stroke-width filter box-shadow text-shadow transform-origin mix-blend-mode border-color".split(" "));
  let version = 0;
  const cache = new Map();
  const safe = (text) => {
    text = String(text);
    return text.includes("\x1e") || text.includes("\x1f") ? text.replace(/[\x1e\x1f]/g, "") : text;
  };
  const touch = () => { version++; cache.clear(); };
  const op = (...fields) => { ops.push(fields.join("\x1f")); touch(); };
  bf.mark = (t) => op("m", t);
  bf.flush = () => {
    for (const node of dirty) {
      const text = safe(node.style.cssText);
      ops.push(`${text === "" || reflowed.has(node) ? "s" : "p"}\x1f${node._id}\x1f${text}`);
    }
    dirty = new Set();
    reflowed = new Set();
    const text = ops.join("\x1e");
    ops = [];
    return text;
  };
  const ask = (kind, ...fields) => {
    const changes = bf.flush();
    if (changes) bf.ask("sync\x1f" + changes);
    return bf.ask([kind, ...fields].join("\x1f"));
  };
  const asked = (kind, ...fields) => {
    const key = kind + "\x1f" + fields.join("\x1f");
    let known = cache.get(key);
    if (known === undefined) cache.set(key, (known = ask(kind, ...fields)));
    return known;
  };
  const throwing = (name) => () => { throw bf.unsupported(name); };
  const camel = (name) => name.replace(/^-(?=[a-z]+-)/, "").replace(/-([a-z])/g, (_, c) => c.toUpperCase());
  const dashed = (name) => name.startsWith("--") ? name : name.replace(/[A-Z]/g, (c) => "-" + c.toLowerCase()).replace(/^(webkit|moz|ms)-/, "-$1-");

  const PROPERTIES = `align-content align-items align-self animation animation-delay animation-direction animation-duration animation-fill-mode animation-iteration-count animation-name animation-play-state animation-timing-function appearance aspect-ratio backdrop-filter backface-visibility background background-clip background-color background-image background-position background-repeat background-size border border-bottom border-bottom-color border-bottom-left-radius border-bottom-right-radius border-bottom-style border-bottom-width border-color border-left border-left-color border-left-style border-left-width border-radius border-right border-right-color border-right-style border-right-width border-style border-top border-top-color border-top-left-radius border-top-right-radius border-top-style border-top-width border-width bottom box-shadow box-sizing clear clip-path color column-gap contain content cursor direction display fill fill-opacity fill-rule filter flex flex-basis flex-direction flex-flow flex-grow flex-shrink flex-wrap float font font-family font-size font-style font-variant font-weight gap grid-template-columns grid-template-rows height hyphens inset isolation justify-content justify-items justify-self left letter-spacing line-height list-style list-style-type margin margin-bottom margin-left margin-right margin-top mask max-height max-width min-height min-width mix-blend-mode object-fit object-position opacity order outline overflow overflow-wrap overflow-x overflow-y padding padding-bottom padding-left padding-right padding-top perspective perspective-origin place-content place-items place-self pointer-events position right rotate row-gap scale stroke stroke-dasharray stroke-dashoffset stroke-linecap stroke-linejoin stroke-opacity stroke-width text-align text-decoration text-decoration-line text-indent text-overflow text-rendering text-shadow text-transform top touch-action transform transform-origin transform-style transition translate user-select vertical-align visibility white-space width will-change word-break word-spacing z-index -webkit-text-fill-color -webkit-background-clip -webkit-text-stroke -webkit-font-smoothing -webkit-user-select`.split(" ");
  const NAMES = new Map();
  for (const name of PROPERTIES) {
    NAMES.set(name, name);
    NAMES.set(camel(name), name);
    if (name.startsWith("-webkit-")) NAMES.set("webkit" + camel(name).replace(/^webkit/, "").replace(/^./, (c) => c.toUpperCase()), name);
  }
  NAMES.set("cssFloat", "float");

  const ZERO = "-?0(?:\\.0+)?(?:px|deg|rad|turn|%)?";
  const FLAT = [
    [/translate3d\(\s*([^,]+),\s*([^,]+),\s*-?0(?:\.0+)?(?:px)?\s*\)/g, "translate($1,$2)"],
    [/scale3d\(\s*([^,]+),\s*([^,]+),\s*1\s*\)/g, "scale($1,$2)"],
    [new RegExp(`(?:translateZ|rotateX|rotateY)\\(\\s*${ZERO}\\s*\\)|scaleZ\\(\\s*1\\s*\\)`, "g"), ""],
    [/rotateZ\(/g, "rotate("],
    [/rotate3d\(\s*0\s*,\s*0\s*,\s*1\s*,/g, "rotate("],
  ];
  const flattened = (value) => {
    if (value.includes("translate3d(")) value = value.replace(FLAT[0][0], FLAT[0][1]);
    if (!/3d|[XYZ]\(/.test(value)) return value;
    for (const [from, to] of FLAT.slice(1)) value = value.replace(from, to);
    return value.trim() || "none";
  };
  const splitTop = (text, mark) => {
    const out = [];
    let depth = 0, quote = "", from = 0;
    for (let i = 0; i < text.length; i++) {
      const c = text[i];
      if (quote) { if (c === "\\") i++; else if (c === quote) quote = ""; } else if (c === '"' || c === "'") quote = c;
      else if (c === "(") depth++; else if (c === ")") depth--;
      else if (c === mark && depth === 0) { out.push(text.slice(from, i)); from = i + 1; }
    }
    out.push(text.slice(from));
    return out;
  };

  class CSSStyleDeclaration {
    constructor(node) { Object.defineProperty(this, "_node", { value: node }); Object.defineProperty(this, "_values", { value: new Map(), writable: true }); }
    setProperty(name, value, priority = "") {
      name = name.startsWith("--") ? name : NAMES.get(name) ?? dashed(name);
      value = value === null || value === undefined ? "" : String(value).trim();
      if (value === "") return void this.removeProperty(name);
      const bang = /\s*!important$/i.exec(value);
      if (bang) { value = value.slice(0, bang.index); priority = "important"; }
      if (name === "transform") value = flattened(value);
      if (priority) value += " !important";
      const known = this._values.get(name);
      if (known === value) return;
      if (known !== undefined && this._values.size > 1) this._values.delete(name);
      this._values.set(name, value);
      dirty.add(this._node);
      if (!PAINT.has(name)) reflowed.add(this._node);
      touch();
    }
    removeProperty(name) {
      name = name.startsWith("--") ? name : NAMES.get(name) ?? dashed(name);
      const old = this._values.get(name);
      if (old === undefined) return "";
      this._values.delete(name);
      dirty.add(this._node);
      if (!PAINT.has(name)) reflowed.add(this._node);
      touch();
      return old;
    }
    getPropertyValue(name) { return (this._values.get(name.startsWith("--") ? name : NAMES.get(name) ?? name) ?? "").replace(/ !important$/, ""); }
    getPropertyPriority(name) { return (this._values.get(NAMES.get(name) ?? name) ?? "").endsWith(" !important") ? "important" : ""; }
    get cssText() {
      let out = "";
      for (const [name, value] of this._values) out += (out ? " " : "") + name + ": " + value + ";";
      return out;
    }
    set cssText(text) {
      this._values = new Map();
      for (const part of splitTop(String(text ?? "").replace(/\/\*[\s\S]*?\*\//g, " "), ";")) {
        const colon = part.indexOf(":");
        if (colon < 0) continue;
        const raw = part.slice(0, colon).trim();
        const name = raw.startsWith("--") ? raw : raw.toLowerCase();
        this._values.delete(name);
        this._values.set(name, part.slice(colon + 1).trim());
      }
      dirty.add(this._node);
      reflowed.add(this._node);
      touch();
    }
    get length() { return this._values.size; }
    item(i) { return [...this._values.keys()][i] ?? ""; }
  }
  for (const [name, target] of NAMES) {
    Object.defineProperty(CSSStyleDeclaration.prototype, name, {
      get() { return this.getPropertyValue(target); },
      set(value) { this.setProperty(target, value); },
      enumerable: true, configurable: true,
    });
  }

  const INITIAL = { perspective: "none", "perspective-origin": "50% 50%", "backface-visibility": "visible", "transform-style": "flat", "will-change": "auto", cursor: "auto", "pointer-events": "auto", "user-select": "auto", float: "none", clear: "none", outline: "none", "text-indent": "0px", "word-spacing": "0px", direction: "ltr", "aspect-ratio": "auto", "clip-path": "none", mask: "none", "backdrop-filter": "none", "object-position": "50% 50%", "vertical-align": "baseline", transition: "all", contain: "none", "text-rendering": "auto", "touch-action": "auto", appearance: "none", "stroke-linejoin": "miter", hyphens: "manual", "word-break": "normal", "overflow-wrap": "normal", "font-variant": "normal", "text-overflow": "clip", content: "normal", "-webkit-text-stroke": "0px" };
  const readComputed = (node, name) => {
    if (!node.isConnected) return "";
    if (!name.startsWith("--") && name in INITIAL) return node.style.getPropertyValue(name) || INITIAL[name];
    const answer = asked("style", node._id, name);
    if (answer !== "\x00") return answer;
    bf.report("warning", "unsupported-computed-style", `getComputedStyle cannot read \`${name}\``);
    return "";
  };
  class ComputedStyle {
    constructor(node) { Object.defineProperty(this, "_node", { value: node }); }
    getPropertyValue(name) { return name.startsWith("--") ? readComputed(this._node, name) : NAMES.has(name) ? readComputed(this._node, NAMES.get(name)) : ""; }
    setProperty() { throw new TypeError("a computed style is read-only"); }
    get cssText() { return ""; }
  }
  for (const [name, target] of NAMES) {
    Object.defineProperty(ComputedStyle.prototype, name, { get() { return readComputed(this._node, target); }, enumerable: true });
  }
  globalThis.getComputedStyle = (node, pseudo) => {
    if (!(node instanceof Element)) throw new TypeError("getComputedStyle needs an element");
    if (pseudo) throw bf.unsupported(`getComputedStyle with "${pseudo}"`);
    return new ComputedStyle(node);
  };

  class NodeList extends Array {
    static get [Symbol.species]() { return Array; }
    item(i) { return this[i] ?? null; }
    namedItem(id) { return this.find((n) => n.id === id) ?? null; }
  }
  const list = (items) => { const out = new NodeList(); for (const item of items) out.push(item); return out; };

  class Node extends EventTarget {
    constructor() { super(); this._parent = null; this._kids = []; }
    get parentNode() { return this._parent; }
    get parentElement() { return this._parent instanceof Element ? this._parent : null; }
    get childNodes() { return list(this._kids); }
    get firstChild() { return this._kids[0] ?? null; }
    get lastChild() { return this._kids[this._kids.length - 1] ?? null; }
    get nextSibling() { return this._parent?._kids[this._parent._kids.indexOf(this) + 1] ?? null; }
    get previousSibling() { return this._parent?._kids[this._parent._kids.indexOf(this) - 1] ?? null; }
    get ownerDocument() { return document; }
    get isConnected() {
      let at = this;
      while (at._parent) at = at._parent;
      return at === document;
    }
    hasChildNodes() { return this._kids.length > 0; }
    getRootNode() { let at = this; while (at._parent) at = at._parent; return at; }
    contains(other) { for (let at = other; at; at = at._parent) if (at === this) return true; return false; }
    appendChild(child) { return this.insertBefore(child, null); }
    insertBefore(child, before) {
      if (!(child instanceof Node)) throw new TypeError("the new child is not a node");
      if (child.contains(this)) throw new TypeError("a node cannot be put inside itself");
      if (before && before._parent !== this) throw new TypeError("the reference node is not a child of this node");
      const items = child instanceof DocumentFragment ? child._kids.slice() : [child];
      for (const item of items) item._detach();
      const at = before ? this._kids.indexOf(before) : this._kids.length;
      this._kids.splice(at, 0, ...items);
      for (const item of items) {
        item._parent = this;
        if (bf.ready && item._tag === "script" && this.isConnected) bf.report("error", "unsupported-script", "A script that is added by JavaScript does not run");
      }
      this._keep();
      return child;
    }
    removeChild(child) {
      if (child._parent !== this) throw new TypeError("the node to remove is not a child of this node");
      child._detach();
      return child;
    }
    replaceChild(next, old) {
      const after = old.nextSibling === next ? next.nextSibling : old.nextSibling;
      this.removeChild(old);
      this.insertBefore(next, after);
      return old;
    }
    _detach() {
      const from = this._parent;
      if (!from) return;
      from._kids.splice(from._kids.indexOf(this), 1);
      this._parent = null;
      from._keep();
    }
    _keep() { if (this._id !== undefined) op("c", this._id, this._kids.map((k) => k._id).join(",")); }
    normalize() {}
    compareDocumentPosition(other) {
      if (other === this) return 0;
      if (this.contains(other)) return 20;
      if (other.contains(this)) return 10;
      const path = (n) => { const out = []; for (; n._parent; n = n._parent) out.unshift(n._parent._kids.indexOf(n)); return out; };
      const a = path(this), b = path(other);
      for (let i = 0; i < a.length && i < b.length; i++) if (a[i] !== b[i]) return a[i] < b[i] ? 4 : 2;
      return 1;
    }
  }
  Object.assign(Node, { ELEMENT_NODE: 1, TEXT_NODE: 3, COMMENT_NODE: 8, DOCUMENT_NODE: 9, DOCUMENT_FRAGMENT_NODE: 11 });

  const register = (node) => { node._id = all.length; all.push(node); };
  class Text extends Node {
    constructor(data = "") {
      super();
      this._data = String(data);
      register(this);
      if (bf.ready) op("x", this._id, bf.newLine(), safe(this._data));
    }
    get nodeType() { return 3; }
    get nodeName() { return "#text"; }
    get data() { return this._data; }
    set data(value) {
      value = value === null ? "" : String(value);
      if (value === this._data) return;
      this._data = value;
      op("t", this._id, safe(value));
    }
    get nodeValue() { return this._data; }
    set nodeValue(v) { this.data = v; }
    get textContent() { return this._data; }
    set textContent(v) { this.data = v; }
    get length() { return this._data.length; }
    splitText(at) {
      const rest = new Text(this._data.slice(at));
      this.data = this._data.slice(0, at);
      this._parent?.insertBefore(rest, this.nextSibling);
      return rest;
    }
    cloneNode() { return new Text(this._data); }
    remove() { this._detach(); }
  }

  const elementsOf = (node, keep, out = []) => {
    for (const kid of node._kids) if (kid instanceof Element) { if (keep(kid)) out.push(kid); elementsOf(kid, keep, out); }
    return out;
  };
  const nodesOf = (items) => items.map((item) => item instanceof Node ? item : new Text(item));
  const Parent = (Base) => class extends Base {
    get children() { return list(this._kids.filter((k) => k instanceof Element)); }
    get childElementCount() { return this.children.length; }
    get firstElementChild() { return this.children[0] ?? null; }
    get lastElementChild() { const c = this.children; return c[c.length - 1] ?? null; }
    append(...items) { for (const n of nodesOf(items)) this.appendChild(n); }
    prepend(...items) { const first = this.firstChild; for (const n of nodesOf(items)) this.insertBefore(n, first); }
    replaceChildren(...items) { for (const k of this._kids.slice()) k._detach(); this.append(...items); }
    querySelectorAll(selector) {
      const scope = this === document ? "" : this._id;
      if (scope !== "" && !this.isConnected) {
        const found = elementsOf(this, () => true).filter((n) => n.matches(selector));
        return list(found);
      }
      const ids = asked("query", scope, safe(selector));
      return list(ids === "" ? [] : ids.split(",").map((id) => all[id]));
    }
    querySelector(selector) { return this.querySelectorAll(selector)[0] ?? null; }
    getElementsByTagName(tag) { tag = tag.toLowerCase(); return list(elementsOf(this, (n) => tag === "*" || n._tag === tag)); }
    getElementsByClassName(names) { const all = names.trim().split(/\s+/); return list(elementsOf(this, (n) => all.every((c) => n.classList.contains(c)))); }
    get textContent() { return this._kids.map((k) => k.textContent).join(""); }
    set textContent(value) {
      value = value === null || value === undefined ? "" : String(value);
      if (this._kids.length === 1 && this._kids[0] instanceof Text && value !== "") return void (this._kids[0].data = value);
      for (const k of this._kids.slice()) k._detach();
      if (value !== "") this.appendChild(new Text(value));
    }
  };
  class DocumentFragment extends Parent(Node) {
    get nodeType() { return 11; }
    get nodeName() { return "#document-fragment"; }
    cloneNode(deep) { const out = new DocumentFragment(); if (deep) for (const k of this._kids) out.appendChild(k.cloneNode(true)); return out; }
  }

  class DOMTokenList {
    constructor(node) { this._node = node; }
    get _all() { return (this._node.getAttribute("class") ?? "").split(/\s+/).filter(Boolean); }
    get length() { return this._all.length; }
    get value() { return this._node.getAttribute("class") ?? ""; }
    contains(name) { return this._all.includes(name); }
    add(...names) { const all = this._all; const more = names.filter((n) => !all.includes(n)); if (more.length) this._node.setAttribute("class", [...all, ...more].join(" ")); }
    remove(...names) { const all = this._all; const kept = all.filter((n) => !names.includes(n)); if (kept.length !== all.length) this._node.setAttribute("class", kept.join(" ")); }
    toggle(name, force) { const on = force ?? !this.contains(name); on ? this.add(name) : this.remove(name); return on; }
    replace(from, to) { if (!this.contains(from)) return false; this.remove(from); this.add(to); return true; }
    item(i) { return this._all[i] ?? null; }
    forEach(run) { this._all.forEach(run); }
    [Symbol.iterator]() { return this._all[Symbol.iterator](); }
    toString() { return this.value; }
  }
  class DOMRect {
    constructor(x = 0, y = 0, width = 0, height = 0) { Object.assign(this, { x, y, width, height }); }
    get left() { return Math.min(this.x, this.x + this.width); }
    get top() { return Math.min(this.y, this.y + this.height); }
    get right() { return Math.max(this.x, this.x + this.width); }
    get bottom() { return Math.max(this.y, this.y + this.height); }
    toJSON() { const { x, y, width, height, left, top, right, bottom } = this; return { x, y, width, height, left, top, right, bottom }; }
  }

  const escaped = (text) => text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
  const VOID = new Set("area base br col embed hr img input link meta source track wbr".split(" "));
  const htmlOf = (node) => {
    if (node instanceof Text) return ["script", "style"].includes(node._parent?._tag) ? node._data : escaped(node._data);
    let attrs = "";
    for (const name of node.getAttributeNames()) attrs += ` ${name}="${escaped(node.getAttribute(name)).replace(/"/g, "&quot;")}"`;
    return VOID.has(node._tag) ? `<${node._tag}${attrs}>` : `<${node._tag}${attrs}>${node._kids.map(htmlOf).join("")}</${node._tag}>`;
  };
  const SVG = "http://www.w3.org/2000/svg";
  const build = (rows, fresh) => {
    const byId = new Map();
    const tops = [];
    for (const row of rows ? rows.split("\x1e") : []) {
      const [kind, id, line, parent, ...rest] = row.split("\x1f");
      const above = byId.get(parent);
      let node;
      if (kind === "t") {
        node = new Text(rest[0]);
      } else {
        const svg = rest[0] === "svg" || above?._svg === true;
        node = make(rest[0], svg, fresh ? bf.newLine() : Number(line));
        for (let i = 1; i < rest.length; i += 2) fresh ? node.setAttribute(rest[i], rest[i + 1]) : node._attrs.set(rest[i], rest[i + 1]);
      }
      byId.set(id, node);
      if (!above) { tops.push(node); continue; }
      node._parent = above;
      above._kids.push(node);
    }
    if (fresh) for (const node of byId.values()) if (node._kids.length) node._keep();
    return tops;
  };
  const fragmentOf = (html, svg = false) => {
    const out = new DocumentFragment();
    let made = build(ask("html", safe(svg ? `<svg>${html}</svg>` : html)), true);
    if (svg) { made = made[0]._kids.slice(); for (const node of made) node._detach(); }
    for (const node of made) { node._parent = out; out._kids.push(node); }
    return out;
  };

  class Element extends Parent(Node) {
    constructor(tag, svg, line) {
      super();
      this._tag = tag;
      this._svg = svg;
      this._attrs = new Map();
      this._line = line;
      register(this);
      if (bf.ready) op("n", this._id, line, tag);
    }
    get nodeType() { return 1; }
    get tagName() { return this._svg ? this._tag : this._tag.toUpperCase(); }
    get nodeName() { return this.tagName; }
    get localName() { return this._tag; }
    get namespaceURI() { return this._svg ? SVG : "http://www.w3.org/1999/xhtml"; }
    get style() {
      if (!this._style) {
        const style = new CSSStyleDeclaration(this);
        Object.defineProperty(this, "_style", { value: style, configurable: true });
        const text = this._attrs.get("style");
        if (text) {
          const clean = !dirty.has(this);
          style.cssText = text;
          if (clean) dirty.delete(this);
        }
      }
      return this._style;
    }
    set style(text) { this.style.cssText = text; }
    getAttribute(name) {
      name = String(name).toLowerCase();
      if (name === "style" && this._style) return this._style.cssText || null;
      return this._attrs.get(name) ?? null;
    }
    getAttributeNS(_, name) { return this.getAttribute(name); }
    hasAttribute(name) { return this.getAttribute(name) !== null; }
    hasAttributes() { return this.getAttributeNames().length > 0; }
    getAttributeNames() { const names = [...this._attrs.keys()].filter((n) => n !== "style"); if (this.getAttribute("style")) names.push("style"); return names; }
    get attributes() { return list(this.getAttributeNames().map((name) => ({ name, nodeName: name, value: this.getAttribute(name) }))); }
    setAttribute(name, value) {
      name = safe(name).toLowerCase();
      value = String(value);
      if (name === "style") return void (this.style.cssText = value);
      if (this._attrs.get(name) === value) return;
      this._attrs.set(name, value);
      op("a", this._id, name, safe(value));
    }
    setAttributeNS(_, name, value) { this.setAttribute(name, value); }
    removeAttribute(name) {
      name = String(name).toLowerCase();
      if (name === "style") return void (this.style.cssText = "");
      if (!this._attrs.delete(name)) return;
      op("d", this._id, name);
    }
    removeAttributeNS(_, name) { this.removeAttribute(name); }
    toggleAttribute(name, force) { const on = force ?? !this.hasAttribute(name); on ? this.setAttribute(name, "") : this.removeAttribute(name); return on; }
    get id() { return this.getAttribute("id") ?? ""; }
    set id(v) { this.setAttribute("id", v); }
    get className() { return this._svg ? { baseVal: this.getAttribute("class") ?? "", animVal: this.getAttribute("class") ?? "" } : this.getAttribute("class") ?? ""; }
    set className(v) { this.setAttribute("class", v); }
    get classList() { return new DOMTokenList(this); }
    get dataset() {
      return new Proxy(this, {
        get: (node, key) => typeof key === "string" ? node.getAttribute("data-" + dashed(key)) ?? undefined : undefined,
        set: (node, key, value) => { node.setAttribute("data-" + dashed(key), value); return true; },
        has: (node, key) => typeof key === "string" && node.hasAttribute("data-" + dashed(key)),
        deleteProperty: (node, key) => { node.removeAttribute("data-" + dashed(key)); return true; },
        ownKeys: (node) => node.getAttributeNames().filter((n) => n.startsWith("data-")).map((n) => camel(n.slice(5))),
        getOwnPropertyDescriptor: (node, key) => node.hasAttribute("data-" + dashed(key)) ? { value: node.getAttribute("data-" + dashed(key)), enumerable: true, configurable: true, writable: true } : undefined,
      });
    }
    get innerHTML() { return this._kids.map(htmlOf).join(""); }
    set innerHTML(html) {
      const made = fragmentOf(String(html), this._svg);
      for (const k of this._kids.slice()) k._detach();
      this.appendChild(made);
    }
    get outerHTML() { return htmlOf(this); }
    set outerHTML(html) { this.replaceWith(fragmentOf(String(html), this._parent?._svg)); }
    get innerText() { return this.textContent; }
    set innerText(v) { this.textContent = v; }
    get nextElementSibling() { let n = this.nextSibling; while (n && !(n instanceof Element)) n = n.nextSibling; return n; }
    get previousElementSibling() { let n = this.previousSibling; while (n && !(n instanceof Element)) n = n.previousSibling; return n; }
    remove() { this._detach(); }
    before(...items) { for (const n of nodesOf(items)) this._parent?.insertBefore(n, this); }
    after(...items) { const next = this.nextSibling; for (const n of nodesOf(items)) this._parent?.insertBefore(n, next); }
    replaceWith(...items) { this.before(...items); this.remove(); }
    insertAdjacentElement(where, node) {
      const spot = { beforebegin: () => this.before(node), afterbegin: () => this.prepend(node), beforeend: () => this.append(node), afterend: () => this.after(node) }[String(where).toLowerCase()];
      if (!spot) throw new TypeError(`unknown position "${where}"`);
      spot();
      return node;
    }
    insertAdjacentHTML(where, html) { this.insertAdjacentElement(where, fragmentOf(String(html), (/^(afterbegin|beforeend)$/i.test(where) ? this : this._parent)?._svg)); }
    insertAdjacentText(where, text) { this.insertAdjacentElement(where, new Text(text)); }
    cloneNode(deep) {
      const out = make(this._tag, this._svg, this._line);
      for (const name of this.getAttributeNames()) out.setAttribute(name, this.getAttribute(name));
      if (deep) for (const k of this._kids) out.appendChild(k.cloneNode(true));
      return out;
    }
    matches(selector) { return ask("matches", this._id, safe(selector)) === "1"; }
    closest(selector) { for (let at = this; at instanceof Element; at = at._parent) if (at.matches(selector)) return at; return null; }
    get _box() {
      if (!this.isConnected) return null;
      if (this._svg && this._tag !== "svg") return this._svgBox();
      const text = asked("box", this._id);
      return text === "" ? null : text.split(" ").map(Number);
    }
    getBoundingClientRect() { const b = this._box; return b ? new DOMRect(b[0], b[1], b[2], b[3]) : new DOMRect(); }
    getClientRects() { const b = this._box; return list(b ? [new DOMRect(b[0], b[1], b[2], b[3])] : []); }
    get offsetParent() {
      if (this._svg) return undefined;
      if (!this._box) return null;
      for (let at = this._parent; at instanceof Element; at = at._parent) if (at._tag === "body" || getComputedStyle(at).position !== "static" || getComputedStyle(at).transform !== "none") return at;
      return null;
    }
    _offset(i) {
      const b = this._box;
      if (!b) return 0;
      const above = this.offsetParent?._box;
      return Math.round(above ? b[i] - above[i] - above[i + 6] : b[i]);
    }
    get offsetLeft() { return this._offset(4); }
    get offsetTop() { return this._offset(5); }
    get offsetWidth() { return this._svg ? undefined : Math.round(this._box?.[6] ?? 0); }
    get offsetHeight() { return this._svg ? undefined : Math.round(this._box?.[7] ?? 0); }
    get clientLeft() { return Math.round(this._box?.[10] ?? 0); }
    get clientTop() { return Math.round(this._box?.[11] ?? 0); }
    get clientWidth() { return Math.round(this._box?.[8] ?? 0); }
    get clientHeight() { return Math.round(this._box?.[9] ?? 0); }
    get scrollWidth() { return this.clientWidth; }
    get scrollHeight() { return this.clientHeight; }
    get scrollTop() { return 0; }
    get scrollLeft() { return 0; }
    set scrollTop(_) { throw bf.unsupported("scrolling"); }
    set scrollLeft(_) { throw bf.unsupported("scrolling"); }
    focus() {}
    blur() {}
    click() { this.dispatchEvent(new Event("click", { bubbles: true })); }
    get title() { return this.getAttribute("title") ?? ""; }
    get hidden() { return this.hasAttribute("hidden"); }
    set hidden(v) { this.toggleAttribute("hidden", Boolean(v)); }
  }
  for (const name of ["animate", "getAnimations", "attachShadow", "scrollIntoView", "scrollTo", "scrollBy", "requestFullscreen", "setPointerCapture", "checkVisibility"]) Element.prototype[name] = throwing(`Element.${name}`);

  class HTMLElement extends Element {}
  class HTMLImageElement extends HTMLElement {
    get src() { return this.getAttribute("src") ?? ""; }
    set src(url) {
      this.setAttribute("src", url);
      this._asked = new Error().stack;
      this._loading = Promise.resolve().then(() => {
        const failed = this._size() === null;
        this.dispatchEvent(new Event(failed ? "error" : "load"));
        if (failed) throw new TypeError(`the image ${url} cannot be loaded`);
      });
      this._loading.catch(() => {});
    }
    _size() {
      const url = this.src;
      if (this._known?.url === url) return this._known.size;
      let size = null;
      try { size = url ? ask("image", safe(url)).split(" ").map(Number) : null; } catch (e) { bf.report("error", "asset", e.message, this._asked); }
      this._known = { url, size };
      return size;
    }
    get naturalWidth() { return this._size()?.[0] ?? 0; }
    get naturalHeight() { return this._size()?.[1] ?? 0; }
    get width() { return Number(this.getAttribute("width")) || (this.isConnected ? this.offsetWidth : this.naturalWidth); }
    set width(v) { this.setAttribute("width", v); }
    get height() { return Number(this.getAttribute("height")) || (this.isConnected ? this.offsetHeight : this.naturalHeight); }
    set height(v) { this.setAttribute("height", v); }
    get complete() { return true; }
    decode() { return this._loading ?? Promise.resolve(); }
  }
  class HTMLCanvasElement extends HTMLElement {
    get width() { return Number(this.getAttribute("width") ?? 300); }
    set width(v) { this.setAttribute("width", v | 0); this._context?.bfResize?.(this.width, this.height); }
    get height() { return Number(this.getAttribute("height") ?? 150); }
    set height(v) { this.setAttribute("height", v | 0); this._context?.bfResize?.(this.width, this.height); }
    getContext(kind, options) {
      if (this._context) return this._contextKind === kind ? this._context : null;
      const made = bf.context?.(this, kind, options);
      if (!made) throw bf.unsupported(`canvas.getContext("${kind}")`);
      this._contextKind = kind;
      return (this._context = made);
    }
  }
  for (const name of ["toDataURL", "toBlob", "captureStream", "transferControlToOffscreen"]) HTMLCanvasElement.prototype[name] = throwing(`HTMLCanvasElement.${name}`);
  class HTMLMediaElement extends HTMLElement {
    get src() { return this.getAttribute("src") ?? ""; }
    set src(v) { this.setAttribute("src", v); }
    get paused() { return true; }
    get readyState() { return 4; }
    get currentTime() { return Math.max(0, bf.now() / 1000 - Number(ask("clip", this._id).split(" ")[0])); }
    set currentTime(_) { bf.report("error", "media-control", "JavaScript cannot seek media. Use `data-start` and `data-media-start`"); }
    play() { bf.report("warning", "media-control", "`play()` has no effect. Media follows `data-start`"); return Promise.resolve(); }
    pause() {}
    load() {}
  }
  class HTMLTemplateElement extends HTMLElement {
    get content() { const out = new DocumentFragment(); for (const k of this._kids) out.appendChild(k.cloneNode(true)); return out; }
  }
  class SVGElement extends Element {
    get ownerSVGElement() { for (let at = this._parent; at instanceof Element; at = at._parent) if (at._tag === "svg") return at; return null; }
    get viewportElement() { return this.ownerSVGElement; }
    get transform() {
      const node = this;
      const consolidate = () => { const m = matrixOf(node.getAttribute("transform") ?? ""); return m && { matrix: m }; };
      return { baseVal: { consolidate, get numberOfItems() { return consolidate() ? 1 : 0; }, getItem: consolidate } };
    }
    getBBox() {
      let found = null;
      const add = (node) => {
        const d = shapeOf(node);
        if (d === null) { for (const k of node._kids) if (k instanceof SVGElement) add(k); return; }
        const text = asked("bounds", safe(d));
        if (text === "") return;
        const [x0, y0, x1, y1] = text.split(" ").map(Number);
        found = found ? [Math.min(found[0], x0), Math.min(found[1], y0), Math.max(found[2], x1), Math.max(found[3], y1)] : [x0, y0, x1, y1];
      };
      add(this);
      return found ? new DOMRect(found[0], found[1], found[2] - found[0], found[3] - found[1]) : new DOMRect();
    }
    getCTM() {
      let m = new DOMMatrix();
      for (let at = this; at instanceof SVGElement && at._tag !== "svg"; at = at._parent) m = (at.transform.baseVal.consolidate()?.matrix ?? new DOMMatrix()).multiply(m);
      return m;
    }
    getScreenCTM() {
      const svg = this._tag === "svg" ? this : this.ownerSVGElement;
      const box = svg?._box;
      if (!box) return null;
      const [vx, vy, vw, vh] = (svg.getAttribute("viewBox") ?? "").split(/[\s,]+/).map(Number);
      const own = this._tag === "svg" ? new DOMMatrix() : this.getCTM();
      if (!(vw > 0 && vh > 0)) return new DOMMatrix([1, 0, 0, 1, box[0], box[1]]).multiply(own);
      const k = Math.min(box[2] / vw, box[3] / vh);
      return new DOMMatrix([k, 0, 0, k, box[0] + (box[2] - vw * k) / 2 - vx * k, box[1] + (box[3] - vh * k) / 2 - vy * k]).multiply(own);
    }
    _svgBox() {
      const m = this.getScreenCTM();
      if (!m) return null;
      const b = this.getBBox();
      const corners = [[b.x, b.y], [b.x + b.width, b.y], [b.x, b.y + b.height], [b.x + b.width, b.y + b.height]].map(([x, y]) => new DOMPoint(x, y).matrixTransform(m));
      const xs = corners.map((p) => p.x), ys = corners.map((p) => p.y);
      const x = Math.min(...xs), y = Math.min(...ys), w = Math.max(...xs) - x, h = Math.max(...ys) - y;
      return [x, y, w, h, x, y, w, h, w, h, 0, 0];
    }
    createSVGPoint() { return new DOMPoint(); }
    createSVGMatrix() { return new DOMMatrix(); }
    getTotalLength() { return Number(asked("length", safe(outline(this)))); }
    getPointAtLength(at) { const [x, y] = asked("point", Number(at) || 0, safe(outline(this))).split(" ").map(Number); return new DOMPoint(x, y); }
  }
  const outline = (node) => { const d = shapeOf(node); if (d === null) throw new TypeError(`<${node._tag}> has no outline`); return d; };
  const shapeOf = (node) => {
    const n = (name) => parseFloat(node.getAttribute(name)) || 0;
    const oval = (rx, ry) => { const x = n("cx"), y = n("cy"); return `M${x + rx} ${y}A${rx} ${ry} 0 0 1 ${x} ${y + ry}A${rx} ${ry} 0 0 1 ${x - rx} ${y}A${rx} ${ry} 0 0 1 ${x} ${y - ry}A${rx} ${ry} 0 0 1 ${x + rx} ${y}Z`; };
    switch (node._tag) {
      case "path": return node.getAttribute("d") ?? "";
      case "line": return `M${n("x1")} ${n("y1")}L${n("x2")} ${n("y2")}`;
      case "circle": return oval(n("r"), n("r"));
      case "ellipse": return oval(n("rx"), n("ry"));
      case "polyline": case "polygon": { const p = node.getAttribute("points")?.trim(); return p ? `M${p}${node._tag === "polygon" ? "Z" : ""}` : ""; }
      case "rect": {
        const x = n("x"), y = n("y"), w = n("width"), h = n("height");
        const rx = Math.min(node.hasAttribute("rx") ? n("rx") : n("ry"), w / 2), ry = Math.min(node.hasAttribute("ry") ? n("ry") : n("rx"), h / 2);
        if (!rx || !ry) return `M${x} ${y}H${x + w}V${y + h}H${x}Z`;
        const turn = (a, b) => `A${rx} ${ry} 0 0 1 ${a} ${b}`;
        return `M${x + rx} ${y}H${x + w - rx}${turn(x + w, y + ry)}V${y + h - ry}${turn(x + w - rx, y + h)}H${x + rx}${turn(x, y + h - ry)}V${y + ry}${turn(x + rx, y)}Z`;
      }
      default: return null;
    }
  };
  class DOMPoint {
    constructor(x = 0, y = 0) { this.x = x; this.y = y; }
    matrixTransform(m) { return new DOMPoint(m.a * this.x + m.c * this.y + m.e, m.b * this.x + m.d * this.y + m.f); }
  }
  class DOMMatrix {
    constructor(init) {
      const v = typeof init === "string" ? (({ a, b, c, d, e, f }) => [a, b, c, d, e, f])(matrixOf(init) ?? new DOMMatrix()) : init ?? [1, 0, 0, 1, 0, 0];
      if (v.length !== 6) throw bf.unsupported("a 3D DOMMatrix");
      [this.a, this.b, this.c, this.d, this.e, this.f] = v;
    }
    multiply(n) { return new DOMMatrix([this.a * n.a + this.c * n.b, this.b * n.a + this.d * n.b, this.a * n.c + this.c * n.d, this.b * n.c + this.d * n.d, this.a * n.e + this.c * n.f + this.e, this.b * n.e + this.d * n.f + this.f]); }
    inverse() { const q = this.a * this.d - this.b * this.c; return new DOMMatrix([this.d / q, -this.b / q, -this.c / q, this.a / q, (this.c * this.f - this.d * this.e) / q, (this.b * this.e - this.a * this.f) / q]); }
    translate(x = 0, y = 0) { return this.multiply(new DOMMatrix([1, 0, 0, 1, x, y])); }
    scale(x = 1, y = x) { return this.multiply(new DOMMatrix([x, 0, 0, y, 0, 0])); }
    rotate(deg = 0) { const r = deg * Math.PI / 180; return this.multiply(new DOMMatrix([Math.cos(r), Math.sin(r), -Math.sin(r), Math.cos(r), 0, 0])); }
    get isIdentity() { return this.a === 1 && this.b === 0 && this.c === 0 && this.d === 1 && this.e === 0 && this.f === 0; }
    toString() { return `matrix(${this.a}, ${this.b}, ${this.c}, ${this.d}, ${this.e}, ${this.f})`; }
  }
  const matrixOf = (text) => {
    let m = null;
    for (const [, name, args] of text.matchAll(/([a-zA-Z]+)\s*\(([^)]*)\)/g)) {
      const v = args.split(/[\s,]+/).filter(Boolean).map(parseFloat);
      const skew = (a, b) => new DOMMatrix([1, Math.tan(b * Math.PI / 180), Math.tan(a * Math.PI / 180), 1, 0, 0]);
      const step = {
        matrix: () => new DOMMatrix(v), translate: () => new DOMMatrix([1, 0, 0, 1, v[0], v[1] ?? 0]), scale: () => new DOMMatrix([v[0], 0, 0, v[1] ?? v[0], 0, 0]),
        rotate: () => v.length === 3 ? new DOMMatrix().translate(v[1], v[2]).rotate(v[0]).translate(-v[1], -v[2]) : new DOMMatrix().rotate(v[0]),
        skewX: () => skew(v[0], 0), skewY: () => skew(0, v[0]),
      }[name];
      if (!step) throw bf.unsupported(`the transform ${name}()`);
      m = (m ?? new DOMMatrix()).multiply(step());
    }
    return m;
  };

  const CLASSES = { img: HTMLImageElement, canvas: HTMLCanvasElement, video: HTMLMediaElement, audio: HTMLMediaElement, template: HTMLTemplateElement };
  const make = (tag, svg, line) => new (svg ? SVGElement : CLASSES[tag] ?? HTMLElement)(tag, svg, line);
  bf.newLine = () => { const spot = bf.where(new Error().stack); return spot.file === bf.filmFile ? spot.line : 0; };

  class Document extends Parent(Node) {
    get nodeType() { return 9; }
    get nodeName() { return "#document"; }
    get ownerDocument() { return null; }
    get documentElement() { return this._kids[0] ?? null; }
    get body() { return this.documentElement._kids.find((k) => k._tag === "body") ?? this.documentElement; }
    get head() { return this.documentElement._kids.find((k) => k._tag === "head") ?? this.documentElement; }
    get defaultView() { return globalThis; }
    get scrollingElement() { return this.documentElement; }
    get compatMode() { return "CSS1Compat"; }
    get visibilityState() { return "visible"; }
    get hidden() { return false; }
    get activeElement() { return this.body; }
    get cookie() { return ""; }
    get title() { return this.getElementsByTagName("title")[0]?.textContent ?? ""; }
    getElementById(id) { return elementsOf(this, (n) => n._attrs.get("id") === String(id))[0] ?? null; }
    createElement(tag) { return make(safe(tag).toLowerCase(), false, bf.newLine()); }
    createElementNS(space, tag) { return make(safe(tag).toLowerCase(), space === SVG, bf.newLine()); }
    createTextNode(text) { return new Text(text); }
    createDocumentFragment() { return new DocumentFragment(); }
    createComment() { return new Text(""); }
    importNode(node, deep) { return node.cloneNode(deep); }
    hasFocus() { return true; }
  }
  for (const name of ["createRange", "createTreeWalker", "createNodeIterator", "elementFromPoint", "execCommand", "write", "getSelection"]) Document.prototype[name] = throwing(`document.${name}`);
  const document = (globalThis.document = new Document());
  document.readyState = "loading";
  document.currentScript = null;
  const fonts = { status: "loaded", load: () => Promise.resolve([]), check: () => true, addEventListener() {}, removeEventListener() {}, forEach() {}, add: throwing("document.fonts.add") };
  fonts.ready = Promise.resolve(fonts);
  document.fonts = fonts;

  Object.assign(globalThis, {
    Node, Text, Element, HTMLElement, HTMLImageElement, HTMLCanvasElement, HTMLMediaElement, HTMLVideoElement: HTMLMediaElement, HTMLTemplateElement, SVGElement, SVGPathElement: SVGElement, SVGGraphicsElement: SVGElement,
    Document, DocumentFragment, NodeList, HTMLCollection: NodeList, CSSStyleDeclaration, DOMTokenList, DOMRect, DOMPoint, DOMMatrix,
    Image: function (width, height) { const node = make("img", false, bf.newLine()); if (width) node.width = width; if (height) node.height = height; return node; },
    navigator: { userAgent: "bloodframes", platform: "bloodframes", language: "en-US", languages: ["en-US"], hardwareConcurrency: 1, maxTouchPoints: 0, onLine: false },
    devicePixelRatio: 1, scrollX: 0, scrollY: 0, pageXOffset: 0, pageYOffset: 0,
    CSS: { supports: () => true, escape: (s) => String(s).replace(/[^\w-]/g, "\\$&") },
  });
  globalThis.matchMedia = (query) => {
    const size = { width: innerWidth, height: innerHeight };
    let known = true;
    const matches = query.split(",").some((part) => part.split(/\band\b/).every((test) => {
      const m = /^\s*\(\s*(min|max)-(width|height)\s*:\s*([\d.]+)px\s*\)\s*$/.exec(test);
      if (m) return m[1] === "min" ? size[m[2]] >= Number(m[3]) : size[m[2]] <= Number(m[3]);
      if (/^\s*(all|screen|\(\s*prefers-reduced-motion\s*:\s*no-preference\s*\))\s*$/.test(test)) return true;
      if (!/prefers-reduced-motion/.test(test)) known = false;
      return false;
    }));
    if (!known) bf.report("warning", "unsupported-media-query", `matchMedia cannot read "${query}"`);
    return { matches, media: query, addListener() {}, removeListener() {}, addEventListener() {}, removeEventListener() {} };
  };

  bf.ready = false;
  bf.load_document = (rows) => {
    const [root] = build(rows, false);
    document._kids.push(root);
    root._parent = document;
    bf.ready = true;
    ops = [];
    touch();
  };
  bf.nodeOf = (id) => all[id];
  bf.askBlood = ask;
  bf.saveDocument = () => all.map((n) => n instanceof Text ? n._data : { kids: n._kids.slice(), attrs: new Map(n._attrs), style: n._style && new Map(n._style._values) });
  const sameMap = (a, b) => { if (a.size !== b.size) return false; const it = b.entries(); for (const [k, v] of a) { const e = it.next().value; if (e[0] !== k || e[1] !== v) return false; } return true; };
  bf.loadDocument = (saved) => {
    for (let id = saved.length; id < all.length; id++) { all[id]._parent = null; }
    saved.forEach((was, id) => {
      const n = all[id];
      if (typeof was === "string") return void (n.data = was);
      if (n._kids.length !== was.kids.length || n._kids.some((k, i) => k !== was.kids[i])) {
        for (const k of n._kids) if (k._parent === n) k._parent = null;
        n._kids = was.kids.slice();
        n._keep();
      }
      for (const name of [...n._attrs.keys()]) if (!was.attrs.has(name)) n.removeAttribute(name);
      for (const [name, value] of was.attrs) if (name !== "style") n.setAttribute(name, value);
      if (n._style && !sameMap(n._style._values, was.style ?? new Map())) {
        if (was.style) n._style._values = new Map(was.style); else n._style.cssText = was.attrs.get("style") ?? "";
        dirty.add(n);
        reflowed.add(n);
        touch();
      }
    });
    for (let id = 0; id < saved.length; id++) if (typeof saved[id] !== "string") for (const k of all[id]._kids) k._parent = all[id];
  };
})();
