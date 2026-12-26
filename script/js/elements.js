(() => {
  const bf = globalThis.__bf;
  const { Error, Event, Math, Number, Object, Promise, Set, String, TypeError, parseInt } = globalThis;
  const dom = bf.dom;
  bf.loadedImages = new Set();
  const { safe, ask, throwing, HTMLElement, DocumentFragment, CLASSES } = dom;

  class HTMLImageElement extends HTMLElement {
    get src() { return this.getAttribute("src") ?? ""; }
    set src(url) {
      this.setAttribute("src", url);
      this._asked = new Error().stack;
      bf.loadedImages.add(this);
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
      try { size = url ? ask("image", safe(bf.assetUrl(url))).split(" ").map(Number) : null; } catch (e) { bf.report("error", "asset", e.message, this._asked); }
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
    _pixels() {
      const url = this.src;
      if (this._drawn?.url !== url) this._drawn = { url, picture: bf.decodePixels(bf.assetUrl(url)) };
      return this._drawn.picture;
    }
    decode() { return this._loading ?? Promise.resolve(); }
  }
  const sizeOf = (text, normal) => { const n = parseInt(text, 10); return Number.isFinite(n) && n >= 0 ? n : normal; };
  class HTMLCanvasElement extends HTMLElement {
    get width() { return sizeOf(this.getAttribute("width"), 300); }
    set width(v) { this.setAttribute("width", v >>> 0); this._resize(); }
    get height() { return sizeOf(this.getAttribute("height"), 150); }
    set height(v) { this.setAttribute("height", v >>> 0); this._resize(); }
    _resize() { this._context?.bfResize?.(this.width, this.height); }
    _changed(name, change) {
      const before = this.getAttribute(name);
      change();
      if (/^(width|height)$/i.test(name) && this.getAttribute(name) !== before) this._resize();
    }
    setAttribute(name, value) { this._changed(name, () => super.setAttribute(name, value)); }
    removeAttribute(name) { this._changed(name, () => super.removeAttribute(name)); }
    getContext(kind, options) {
      kind = String(kind);
      if (this._context) return this._contextKind === kind ? this._context : null;
      this._context = bf.context(this, kind, options);
      this._contextKind = kind;
      return this._context;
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

  Object.assign(CLASSES, { img: HTMLImageElement, canvas: HTMLCanvasElement, video: HTMLMediaElement, audio: HTMLMediaElement, template: HTMLTemplateElement });

  Object.assign(dom, { HTMLImageElement, HTMLCanvasElement, HTMLMediaElement, HTMLTemplateElement });
})();
