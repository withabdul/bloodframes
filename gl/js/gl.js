(() => {
  const bf = globalThis.__bf;
  const { ArrayBuffer, Blob, Math, Number, Object, RangeError, Set, TypeError, Uint32Array, Uint8Array, Uint8ClampedArray } = globalThis;
  const { HTMLCanvasElement, HTMLImageElement, HTMLMediaElement, OffscreenCanvas, ask } = bf.dom;
  const contexts = [];

  const MOST_PIXELS = 16777216;
  class ImageData {
    constructor(first, second, third) {
      const given = typeof first === "object";
      this.width = (given ? second : first) >>> 0;
      this.height = (given ? third ?? first.length / 4 / second : second) >>> 0;
      if (this.width === 0 || this.height === 0) throw new RangeError("ImageData needs a width and a height");
      if (this.width * this.height > MOST_PIXELS) throw new RangeError(`ImageData can have ${MOST_PIXELS} pixels at most`);
      if (given && first.length !== this.width * this.height * 4) throw new RangeError("ImageData needs four bytes for each pixel");
      this.data = given ? first : new Uint8ClampedArray(this.width * this.height * 4);
      this.colorSpace = "srgb";
    }
  }
  class ImageBitmap {
    constructor(picture) { this._picture = picture; this.width = picture.width; this.height = picture.height; }
    close() { this._picture = null; this.width = this.height = 0; }
  }

  bf.decodePixels = (url) => {
    const answer = ask("pixels", url);
    const [width, height] = new Uint32Array(answer, 0, 2);
    return { data: new Uint8Array(answer, 8), width, height };
  };
  const canvasPixels = (canvas) => {
    if (!canvas._context) return { data: new Uint8Array(canvas.width * canvas.height * 4), width: canvas.width, height: canvas.height };
    return { data: new Uint8Array(canvas._context.bfPixels()), width: canvas.width, height: canvas.height };
  };
  bf.pixelsOf = (source) => {
    if (source instanceof ImageBitmap) {
      if (!source._picture) throw new TypeError("the ImageBitmap is closed");
      return { ...source._picture, raw: 1 };
    }
    if (source instanceof HTMLImageElement) return source._pixels();
    if (source instanceof HTMLCanvasElement || source instanceof OffscreenCanvas) return canvasPixels(source);
    if (source instanceof HTMLMediaElement) return bf.videoPixels(source);
    return source;
  };

  const cropped = (from, x, y, width, height) => {
    const data = new Uint8Array(width * height * 4);
    const left = Math.max(0, x), right = Math.min(from.width, x + width);
    for (let row = Math.max(0, y); row < Math.min(from.height, y + height) && right > left; row++) {
      data.set(from.data.subarray((row * from.width + left) * 4, (row * from.width + right) * 4), ((row - y) * width + left - x) * 4);
    }
    return { data, width, height };
  };
  const flipped = ({ data, width, height }) => {
    const out = new Uint8Array(data.length);
    for (let row = 0; row < height; row++) out.set(data.subarray(row * width * 4, (row + 1) * width * 4), (height - 1 - row) * width * 4);
    return { data: out, width, height };
  };
  globalThis.createImageBitmap = async (source, ...rest) => {
    const options = rest[rest.length - 1] && typeof rest[rest.length - 1] === "object" ? rest.pop() : {};
    if (options.resizeWidth || options.resizeHeight) throw bf.unsupported("createImageBitmap with a new size");
    const all = source instanceof Blob ? bf.decodePixels(bf.dataUrl(source)) : bf.pixelsOf(source);
    if (!(all?.width > 0 && all?.height > 0 && ArrayBuffer.isView(all.data))) throw new TypeError("createImageBitmap needs an image");
    let picture = rest.length >= 4 ? cropped(all, ...rest.map((v) => Math.trunc(v))) : cropped(all, 0, 0, all.width, all.height);
    if (options.imageOrientation === "flipY") picture = flipped(picture);
    picture.premultiplied = source instanceof ImageBitmap ? source._picture.premultiplied : options.premultiplyAlpha !== "none";
    if (picture.premultiplied && !(source instanceof ImageBitmap)) bf.premultiply(picture.data.buffer);
    return new ImageBitmap(picture);
  };
  bf.bitmapOf = (canvas) => {
    const picture = { ...canvasPixels(canvas), premultiplied: true };
    bf.premultiply(picture.data.buffer);
    return new ImageBitmap(picture);
  };

  bf.shaderFault = (kind, log, source) => {
    const found = /ERROR: \d+:(\d+): ([^\n\0]*)/.exec(log);
    const line = found ? source.split("\n")[Number(found[1]) - 1]?.trim() ?? "" : "";
    const reason = (found ? found[2] : log.trim().split("\n")[0]).trim();
    const text = `The ${kind} shader does not compile: ${reason}${line ? `. The shader line is \`${line}\`` : ""}`;
    bf.report("error", "webgl-shader", text, placeOf(line));
  };
  const placeOf = (line) => {
    if (line.length < 4) return undefined;
    for (const script of document.getElementsByTagName("script")) {
      const code = script.textContent;
      const at = code.indexOf(line);
      if (at >= 0 && code.indexOf(line, at + 1) < 0) return `film-page:${script._line + code.slice(0, at).split("\n").length - 1}`;
    }
    return undefined;
  };

  bf.shaderPlace = placeOf;

  const NAMES = { webgl: "WebGLRenderingContext", webgl2: "WebGL2RenderingContext" };
  const shapes = {};
  const shapeOf = (kind) => {
    if (shapes[kind]) return shapes[kind];
    const proto = (shapes[kind] = bf.webglPrototype(kind === "webgl"));
    Object.defineProperties(proto, {
      drawingBufferWidth: { get() { return this.canvas.width; }, configurable: true },
      drawingBufferHeight: { get() { return this.canvas.height; }, configurable: true },
    });
    proto.drawingBufferColorSpace = "srgb";
    proto.unpackColorSpace = "srgb";
    const type = { [NAMES[kind]]: function () { throw new TypeError("Illegal constructor"); } }[NAMES[kind]];
    type.prototype = proto;
    proto.constructor = type;
    for (const name of Object.getOwnPropertyNames(proto)) if (/^[A-Z][A-Z0-9_]+$/.test(name)) type[name] = proto[name];
    return proto;
  };
  for (const [kind, name] of Object.entries(NAMES)) Object.defineProperty(globalThis, name, { get: () => shapeOf(kind).constructor, configurable: true });
  Object.assign(globalThis, { ImageData, ImageBitmap });

  const refused = (kind) => {
    const error = bf.unsupported(`\`canvas.getContext("${kind}")\``);
    error.bfCode = "unsupported-canvas";
    return error;
  };
  bf.context = (canvas, kind, options) => {
    if (kind === "2d") return bf.context2d(canvas, options);
    if (kind === "webgpu") return bf.contextGpu(canvas);
    if (!Object.hasOwn(NAMES, kind)) throw refused(kind);
    shapeOf(kind);
    let gl;
    try { gl = bf.createWebGL(canvas.width, canvas.height, canvas._id, options, kind === "webgl"); } catch (error) {
      bf.report("error", /^WebGL needs/.test(error.message) ? "webgl-missing" : "webgl-error", error.message);
      error.bfReported = true;
      throw error;
    }
    Object.defineProperty(gl, "canvas", { value: canvas, enumerable: true });
    contexts.push(gl);
    return gl;
  };
  bf.presentCanvases = () => { for (const gl of contexts) gl.bfPresent(); };
  bf.keepTexturePixels = () => {
    const images = contexts.length > 0 || bf.hasGpuCanvas() ? new Set([...bf.loadedImages, ...document.getElementsByTagName("img")]) : [];
    for (const image of images) if (image._size()) { try { image._pixels(); } catch (error) { bf.fault(error); } }
    bf.loadedImages.clear();
  };
})();
