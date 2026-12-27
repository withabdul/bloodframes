(() => {
  const bf = globalThis.__bf;
  const { Blob, Error, Event, EventTarget, Math, Number, Object, Promise, Set, String, TypeError, parseInt } = globalThis;
  const dom = bf.dom;
  const { safe, ask, throwing, HTMLElement, DocumentFragment, CLASSES } = dom;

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
      let size = null, address = "";
      try {
        address = safe(bf.assetUrl(url));
        size = url ? ask("image", address).split(" ").map(Number) : null;
      } catch (e) { bf.report("error", "asset", e.message, this._asked); }
      this._known = { url, size, address };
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
      if (this._drawn?.url !== url) this._drawn = { url, picture: bf.decodePixels(this._size() ? this._known.address : bf.assetUrl(url)) };
      return this._drawn.picture;
    }
    decode() { return this._loading ?? Promise.resolve(); }
  }
  const sizeOf = (text, normal) => { const n = parseInt(text, 10); return Number.isFinite(n) && n >= 0 ? n : normal; };
  const PNG = "image/png";
  const pictureOf = (canvas, type) => {
    if (type !== undefined && String(type).toLowerCase() !== PNG) bf.report("warning", "canvas-format", `A canvas picture is always PNG here, not "${type}"`);
    const { data, width, height } = bf.pixelsOf(canvas);
    return width > 0 && height > 0 ? bf.png(data, width, height) : null;
  };
  const blobOf = (canvas, type) => {
    const bytes = pictureOf(canvas, type);
    return bytes && new Blob([bytes], { type: PNG });
  };
  const contextOf = (canvas, kind, options) => {
    kind = String(kind);
    if (kind === "experimental-webgl") kind = "webgl";
    if (canvas._context) return canvas._contextKind === kind ? canvas._context : null;
    canvas._context = bf.context(canvas, kind, options);
    canvas._contextKind = kind;
    return canvas._context;
  };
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
      if (this._sent) throw new TypeError("the canvas was sent to an OffscreenCanvas");
      return contextOf(this, kind, options);
    }
    toDataURL(type) {
      const bytes = pictureOf(this, type);
      return bytes ? `data:${PNG};base64,${bf.base64(bytes)}` : "data:,";
    }
    toBlob(run, type) {
      const blob = blobOf(this, type);
      Promise.resolve().then(() => run(blob));
    }
    transferControlToOffscreen() {
      if (this._context || this._sent) throw new TypeError("the canvas has a context already");
      this._sent = new OffscreenCanvas(this.width, this.height);
      this._sent._id = this._id;
      return this._sent;
    }
  }
  let nextOffscreen = 2 ** 40;
  class OffscreenCanvas extends EventTarget {
    constructor(width, height) {
      super();
      this._id = nextOffscreen++;
      this._width = width >>> 0;
      this._height = height >>> 0;
    }
    get width() { return this._width; }
    set width(v) { this._width = v >>> 0; this._context?.bfResize?.(this._width, this._height); }
    get height() { return this._height; }
    set height(v) { this._height = v >>> 0; this._context?.bfResize?.(this._width, this._height); }
    getContext(kind, options) { return contextOf(this, kind, options); }
    async convertToBlob(options) { return blobOf(this, options?.type); }
    transferToImageBitmap() {
      if (!this._context) throw new TypeError("the OffscreenCanvas has no context");
      const bitmap = bf.bitmapOf(this);
      this._context.bfResize(this._width, this._height);
      return bitmap;
    }
  }
  HTMLCanvasElement.prototype.captureStream = throwing("HTMLCanvasElement.captureStream");
  class HTMLMediaElement extends HTMLElement {
    get src() { return this.getAttribute("src") ?? ""; }
    set src(v) { this.setAttribute("src", v); }
    get paused() { return true; }
    get readyState() { return 4; }
    get videoWidth() { return this._size().width; }
    get videoHeight() { return this._size().height; }
    _size() {
      const [width, height] = this._tag === "video" ? ask("video-size", this._id).split(" ").map(Number) : [0, 0];
      return { width, height };
    }
    get currentTime() { return Number(ask("media-time", this._id, bf.now() / 1000)); }
    set currentTime(_) { bf.report("error", "media-control", "JavaScript cannot seek media. Use `data-start` and `data-media-start`"); }
    play() { bf.report("warning", "media-control", "`play()` has no effect. Media follows `data-start`"); return Promise.resolve(); }
    pause() {}
    load() {}
  }
  class HTMLTemplateElement extends HTMLElement {
    get content() { const out = new DocumentFragment(); for (const k of this._kids) out.appendChild(k.cloneNode(true)); return out; }
  }

  class HTMLInputElement extends HTMLElement {
    get value() { return this.getAttribute("value") ?? ""; }
    set value(v) { this.setAttribute("value", v); }
  }
  globalThis.HTMLInputElement = HTMLInputElement;

  Object.assign(CLASSES, { input: HTMLInputElement, img: HTMLImageElement, canvas: HTMLCanvasElement, video: HTMLMediaElement, audio: HTMLMediaElement, template: HTMLTemplateElement });

  Object.assign(dom, { HTMLImageElement, HTMLCanvasElement, OffscreenCanvas, HTMLMediaElement, HTMLTemplateElement });
})();
