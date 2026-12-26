(() => {
  const bf = globalThis.__bf;
  const { Map, Number, Object, Promise, Set, String } = globalThis;
  const dom = bf.dom;
  const { all, nodeAt, loosen, dirty, reflowed, safe, touch, throwing, dropChanges, SVG, NodeList, Node, Text, DocumentFragment, DOMTokenList, Element, HTMLElement, Parent, elementsOf, build, make, CSSStyleDeclaration, DOMRect, DOMPoint, DOMMatrix, HTMLImageElement, HTMLCanvasElement, HTMLMediaElement, HTMLTemplateElement, OffscreenCanvas, SVGElement } = dom;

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
  for (const name of ["createRange", "elementFromPoint", "execCommand", "write", "getSelection"]) Document.prototype[name] = throwing(`document.${name}`);
  const document = (globalThis.document = new Document());
  document.readyState = "loading";
  document.currentScript = null;
  const fonts = { status: "loaded", load: () => Promise.resolve([]), check: () => true, addEventListener() {}, removeEventListener() {}, forEach() {} };
  fonts.ready = Promise.resolve(fonts);
  document.fonts = fonts;

  Object.assign(globalThis, {
    Node, Text, Element, HTMLElement, HTMLImageElement, HTMLCanvasElement, OffscreenCanvas, HTMLMediaElement, HTMLVideoElement: HTMLMediaElement, HTMLTemplateElement, SVGElement, SVGPathElement: SVGElement, SVGGraphicsElement: SVGElement,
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
    dropChanges();
  };
  bf.nodeOf = nodeAt;
  const branchOf = (node, out) => {
    out.add(node);
    for (const kid of node._kids) branchOf(kid, out);
    return out;
  };
  bf.loosenNodes = () => loosen(branchOf(document, new Set()));
  const rowOf = (n) => n === undefined ? "" : n instanceof Text ? n._data : { kids: n._kids.slice(), attrs: new Map(n._attrs), style: n._style && new Map(n._style._values) };
  bf.saveDocument = () => all.map((_, id) => rowOf(nodeAt(id)));
  const sameMap = (a, b) => { if (a.size !== b.size) return false; const it = b.entries(); for (const [k, v] of a) { const e = it.next().value; if (e[0] !== k || e[1] !== v) return false; } return true; };
  bf.loadDocument = (saved) => {
    for (let id = saved.length; id < all.length; id++) { const n = nodeAt(id); if (n) n._parent = null; }
    saved.forEach((was, id) => {
      const n = nodeAt(id);
      if (!n) return;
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
    for (let id = 0; id < saved.length; id++) if (typeof saved[id] !== "string") { const n = nodeAt(id); for (const k of n?._kids ?? []) k._parent = n; }
  };
})();
