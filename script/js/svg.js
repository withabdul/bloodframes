(() => {
  const bf = globalThis.__bf;
  const dom = bf.dom;
  const { safe, asked, Element, DOMRect, DOMPoint, DOMMatrix, matrixOf } = dom;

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

  Object.assign(dom, { SVGElement });
})();
