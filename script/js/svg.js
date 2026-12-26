(() => {
  const bf = globalThis.__bf;
  const { Math, Number, Object, Set, TypeError } = globalThis;
  const dom = bf.dom;
  const { asked, Element, DOMRect, DOMPoint, DOMMatrix, matrixOf } = dom;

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
        if (!SHAPES.has(node._tag)) { for (const k of node._kids) if (k instanceof SVGElement) add(k); return; }
        const text = asked("bounds", node._id);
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
    getTotalLength() { return Number(asked("length", shape(this))); }
    getPointAtLength(at) { const [x, y] = asked("point", Number(at) || 0, shape(this)).split(" ").map(Number); return new DOMPoint(x, y); }
  }
  const SHAPES = new Set(["path", "line", "circle", "ellipse", "polyline", "polygon", "rect"]);
  const shape = (node) => { if (!SHAPES.has(node._tag)) throw new TypeError(`<${node._tag}> has no outline`); return node._id; };

  Object.assign(dom, { SVGElement });
})();
