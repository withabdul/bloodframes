(() => {
  const bf = globalThis.__bf;
  const { Math, Object, parseFloat } = globalThis;
  const dom = bf.dom;

  class DOMRect {
    constructor(x = 0, y = 0, width = 0, height = 0) { Object.assign(this, { x, y, width, height }); }
    get left() { return Math.min(this.x, this.x + this.width); }
    get top() { return Math.min(this.y, this.y + this.height); }
    get right() { return Math.max(this.x, this.x + this.width); }
    get bottom() { return Math.max(this.y, this.y + this.height); }
    toJSON() { const { x, y, width, height, left, top, right, bottom } = this; return { x, y, width, height, left, top, right, bottom }; }
  }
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

  Object.assign(dom, { DOMRect, DOMPoint, DOMMatrix, matrixOf });
})();
