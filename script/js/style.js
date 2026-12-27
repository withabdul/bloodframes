(() => {
  const bf = globalThis.__bf;
  const { Map, Object, RegExp, Set, String, TypeError } = globalThis;
  const dom = bf.dom;
  const { dirty, reflowed, touch, asked } = dom;

  const PAINT = new Set("transform translate rotate scale will-change opacity visibility color background-color fill stroke stroke-dasharray stroke-dashoffset stroke-width filter box-shadow text-shadow transform-origin mix-blend-mode border-color clip-path mask-image mask-size mask-position background-position background-size background-image stroke-linejoin stop-color flood-color flood-opacity -webkit-mask-image -webkit-mask-size -webkit-mask-position -webkit-clip-path".split(" "));
  const camel = (name) => name.replace(/^-(?=[a-z]+-)/, "").replace(/-([a-z])/g, (_, c) => c.toUpperCase());
  const dashed = (name) => name.startsWith("--") ? name : name.replace(/[A-Z]/g, (c) => "-" + c.toLowerCase()).replace(/^(webkit|moz|ms)-/, "-$1-");

  const PROPERTIES = `align-content align-items align-self animation animation-delay animation-direction animation-duration animation-fill-mode animation-iteration-count animation-name animation-play-state animation-timing-function appearance aspect-ratio backdrop-filter backface-visibility background background-clip background-color background-image background-position background-repeat background-size border border-bottom border-bottom-color border-bottom-left-radius border-bottom-right-radius border-bottom-style border-bottom-width border-color border-left border-left-color border-left-style border-left-width border-radius border-right border-right-color border-right-style border-right-width border-style border-top border-top-color border-top-left-radius border-top-right-radius border-top-style border-top-width border-width bottom box-shadow box-sizing clear clip-path color column-gap contain content cursor direction display fill fill-opacity fill-rule filter flex flex-basis flex-direction flex-flow flex-grow flex-shrink flex-wrap float font font-family font-size font-style font-variant font-weight gap grid-template-columns grid-template-rows height hyphens inset isolation justify-content justify-items justify-self left letter-spacing line-height list-style list-style-type margin margin-bottom margin-left margin-right margin-top mask max-height max-width min-height min-width mix-blend-mode object-fit object-position opacity order outline overflow overflow-wrap overflow-x overflow-y padding padding-bottom padding-left padding-right padding-top perspective perspective-origin place-content place-items place-self pointer-events position right rotate row-gap scale stroke stroke-dasharray stroke-dashoffset stroke-linecap stroke-linejoin stroke-opacity stroke-width text-align text-decoration text-decoration-line text-indent text-overflow text-rendering text-shadow text-transform top touch-action transform transform-origin transform-style transition translate user-select vertical-align visibility white-space width will-change word-break word-spacing z-index background-origin background-position-x background-position-y caption-side clip-rule column-count container container-name container-type font-feature-settings font-kerning font-variant-ligatures font-variant-numeric grid grid-area grid-auto-columns grid-auto-flow grid-auto-rows grid-column grid-column-end grid-column-start grid-gap grid-row grid-row-end grid-row-start grid-template grid-template-areas inset-block inset-inline margin-block margin-inline mask-clip mask-composite mask-image mask-mode mask-origin mask-position mask-repeat mask-size outline-color outline-offset outline-style outline-width padding-block padding-inline paint-order stop-color stop-opacity flood-color flood-opacity color-interpolation-filters stroke-miterlimit tab-size text-anchor text-decoration-color text-decoration-style text-decoration-thickness text-underline-offset text-wrap word-wrap zoom -webkit-backdrop-filter -webkit-clip-path -webkit-line-clamp -webkit-mask -webkit-mask-composite -webkit-mask-image -webkit-mask-position -webkit-mask-repeat -webkit-mask-size -webkit-text-stroke-color -webkit-text-stroke-width -webkit-text-fill-color -webkit-background-clip -webkit-text-stroke -webkit-font-smoothing -webkit-user-select`.split(" ");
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

  const valuesOf = (text) => {
    const values = new Map();
    for (const part of splitTop(String(text ?? "").replace(/\/\*[\s\S]*?\*\//g, " "), ";")) {
      const colon = part.indexOf(":");
      if (colon < 0) continue;
      const raw = part.slice(0, colon).trim();
      const name = raw.startsWith("--") ? raw : raw.toLowerCase();
      values.delete(name);
      values.set(name, part.slice(colon + 1).trim());
    }
    return values;
  };

  const LENGTHS = /^(?:(?:box|text)-shadow|(?:min-|max-)?(?:width|height)|top|right|bottom|left|inset|(?:margin|padding)(?:-(?:top|right|bottom|left))?|font-size|(?:letter|word)-spacing|text-indent|(?:row-|column-)?gap|border(?:-(?:top|right|bottom|left))?-width|border(?:-(?:top|bottom)-(?:left|right))?-radius)$/;
  const hasBareNumber = (value) => {
    let flat = value, last;
    do { last = flat; flat = flat.replace(/[\w-]*\([^()]*\)/g, "x"); } while (flat !== last);
    return flat.split(/[\s,/]+/).some((word) => /^[-+]?(?:\d+\.?\d*|\.\d+)(?:e[-+]?\d+)?$/i.test(word) && Number(word) !== 0);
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
      if (LENGTHS.test(name) && hasBareNumber(value)) return void bf.report("warning", "missing-unit", `\`${name}: ${value}\` has a number without a unit, so the old value stays, as in a browser`);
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
      this._values = valuesOf(text);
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

  const INITIAL = { "will-change": "auto", cursor: "auto", "pointer-events": "auto", "user-select": "auto", float: "none", clear: "none", outline: "none", "text-indent": "0px", "word-spacing": "0px", transition: "all", contain: "none", "text-rendering": "auto", "touch-action": "auto", appearance: "none", hyphens: "manual", "word-break": "normal", "font-variant": "normal", content: "normal", "-webkit-text-stroke": "0px" };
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
    if (!(node instanceof dom.Element)) throw new TypeError("getComputedStyle needs an element");
    if (pseudo) throw bf.unsupported(`getComputedStyle with "${pseudo}"`);
    return new ComputedStyle(node);
  };

  Object.assign(dom, { camel, dashed, valuesOf, CSSStyleDeclaration });
})();
