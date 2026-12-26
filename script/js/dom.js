(() => {
  const bf = globalThis.__bf;
  const { Array, Error, Event, EventTarget, Map, Math, Number, Object, Proxy, Set, String, Symbol, TypeError, getComputedStyle } = globalThis;
  const dom = bf.dom;
  const { all, nodeAt, dirty, safe, op, keep, ask, asked, throwing, camel, dashed, valuesOf, CSSStyleDeclaration, DOMRect } = dom;

  class NodeList extends Array {
    static get [Symbol.species]() { return Array; }
    item(i) { return this[i] ?? null; }
    namedItem(id) { return this.find((n) => n.id === id) ?? null; }
  }
  const list = (items) => { const out = new NodeList(); for (const item of items) out.push(item); return out; };

  const MOST_LEVELS = 512;
  const levelOf = (node) => {
    let level = 0;
    for (let at = node; at; at = at._parent) if (at instanceof Element) level++;
    return level;
  };
  const fits = (node, room) => {
    if (node instanceof Element) room--;
    if (room < 0) return false;
    for (const kid of node._kids) if (!fits(kid, room)) return false;
    return true;
  };
  const tooDeep = () => {
    const error = new TypeError(`Elements can be nested ${MOST_LEVELS} levels deep at most. Put this element higher in the document`);
    error.bfCode = "too-deep";
    return error;
  };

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
      if (!fits(child, MOST_LEVELS - levelOf(this))) throw tooDeep();
      const items = child instanceof DocumentFragment ? child._empty() : [child];
      for (const item of items) item._detach();
      const at = before ? this._kids.indexOf(before) : this._kids.length;
      if (items.length === 1) this._kids.splice(at, 0, items[0]);
      else this._kids = this._kids.slice(0, at).concat(items, this._kids.slice(at));
      for (const item of items) item._parent = this;
      this._keep();
      if (bf.ready && this.isConnected) {
        for (const item of items) for (const node of item._tag === "script" ? [item] : item instanceof Element ? elementsOf(item, (n) => n._tag === "script") : []) bf.scriptAdded(node);
      }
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
    _empty() {
      const kids = this._kids;
      if (kids.length === 0) return kids;
      this._kids = [];
      for (const kid of kids) kid._parent = null;
      this._keep();
      return kids;
    }
    _keep() { if (this._id !== undefined) keep(this); }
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
    replaceChildren(...items) { this._empty(); this.append(...items); }
    querySelectorAll(selector) {
      const scope = this === document ? "" : this._id;
      if (scope !== "" && !this.isConnected) {
        const found = elementsOf(this, () => true).filter((n) => n.matches(selector));
        return list(found);
      }
      const ids = asked("query", scope, safe(selector));
      return list(ids === "" ? [] : ids.split(",").map(nodeAt));
    }
    querySelector(selector) { return this.querySelectorAll(selector)[0] ?? null; }
    getElementsByTagName(tag) { tag = tag.toLowerCase(); return list(elementsOf(this, (n) => tag === "*" || n._tag === tag)); }
    getElementsByClassName(names) { const all = names.trim().split(/\s+/); return list(elementsOf(this, (n) => all.every((c) => n.classList.contains(c)))); }
    get textContent() { return this._kids.map((k) => k.textContent).join(""); }
    set textContent(value) {
      value = value === null || value === undefined ? "" : String(value);
      if (this._kids.length === 1 && this._kids[0] instanceof Text && value !== "") return void (this._kids[0].data = value);
      this._empty();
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

  const escaped = (text) => text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
  const VOID = new Set("area base br col embed hr img input link meta source track wbr".split(" "));
  const htmlOf = (node) => {
    if (node instanceof Text) return ["script", "style"].includes(node._parent?._tag) ? node._data : escaped(node._data);
    let attrs = "";
    for (const name of node.getAttributeNames()) attrs += ` ${name}="${escaped(node.getAttribute(name)).replace(/"/g, "&quot;")}"`;
    return VOID.has(node._tag) ? `<${node._tag}${attrs}>` : `<${node._tag}${attrs}>${node._kids.map(htmlOf).join("")}</${node._tag}>`;
  };
  const styleParts = (node) => [...(node._style?._values ?? valuesOf(node._attrs.get("style")))].map(([name, value]) => `${name}:${value}`).sort().join(";");
  bf.printOf = (node) => {
    if (node instanceof Text) return node._data;
    if (node._tag === "script") return "";
    let out = node._tag ?? "";
    if (node instanceof Element) {
      for (const name of node.getAttributeNames().sort()) out += `\x1f${name}=${name === "style" ? styleParts(node) : node.getAttribute(name)}`;
    }
    for (const kid of node._kids) out += `\x1e${bf.printOf(kid)}`;
    return `${out}\x1d`;
  };
  const traitsOf = (node) => [
    ...node.getAttributeNames().filter((name) => name !== "style").map((name) => [name, node.getAttribute(name)]),
    ...styleParts(node).split(";").map((part) => [`style ${part.slice(0, part.indexOf(":"))}`, part]),
    ["text", `${node._kids.length} ${node._kids.map((kid) => kid instanceof Text ? kid._data : "").join("")}`],
  ];
  bf.traits = () => document.querySelectorAll("*").filter((node) => node._tag !== "script")
    .flatMap((node) => traitsOf(node).map((trait) => [node._id, ...trait].join("\x1f"))).join("\x1e");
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
    for (const node of elementsOf(out, (n) => n._tag === "script")) node._inert = true;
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
      this._empty();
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
  for (const name of ["attachShadow", "scrollIntoView", "scrollTo", "scrollBy", "requestFullscreen", "setPointerCapture"]) Element.prototype[name] = throwing(`Element.${name}`);
  class HTMLElement extends Element {}
  const CLASSES = {};
  const make = (tag, svg, line) => new (svg ? dom.SVGElement : CLASSES[tag] ?? HTMLElement)(tag, svg, line);
  bf.newLine = () => { const spot = bf.where(new Error().stack); return spot.file === bf.filmFile ? spot.line : 0; };

  Object.assign(dom, { SVG, NodeList, Node, Text, DocumentFragment, DOMTokenList, Element, HTMLElement, Parent, CLASSES, list, elementsOf, build, make });
})();
