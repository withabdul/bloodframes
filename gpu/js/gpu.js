(() => {
  const bf = globalThis.__bf;
  const { Array, ArrayBuffer, DOMException, Error, Event, EventTarget, Map, Math, Number, Object, Promise, RangeError, Set, String, Symbol, TypeError } = globalThis;
  const native = bf.gpu;
  delete bf.gpu;

  const OP = {
    destroy: 2, use: 3, mark: 4, push: 5, pop: 6, fail: 7, device: 8, buffer: 9, texture: 10, view: 11, sampler: 12, shader: 13, groupLayout: 14,
    pipelineLayout: 15, group: 16, computePipeline: 17, renderPipeline: 18, layoutOf: 19, queries: 20, writeBuffer: 21, writeTexture: 22, encode: 23, bundle: 24, submit: 25, bad: 26,
    copyBuffer: 40, bufferToTexture: 41, textureToBuffer: 42, copyTexture: 43, clearBuffer: 44, resolveQueries: 45, renderPass: 46, computePass: 47,
    end: 60, pipeline: 61, bind: 62, vertices: 63, indices: 64, draw: 65, drawIndexed: 66, drawIndirect: 67, drawIndexedIndirect: 68, viewport: 69, scissor: 70,
    blend: 71, stencil: 72, beginQuery: 73, endQuery: 74, bundles: 75, dispatch: 76, dispatchIndirect: 77,
  };
  const EVENT = { error: 1, scope: 2, shader: 3, adapter: 4, device: 5, crash: 6 };
  const KIND = { device: 1, buffer: 2, texture: 3, view: 4, sampler: 5, shader: 6, groupLayout: 7, pipelineLayout: 8, group: 9, computePipeline: 10, renderPipeline: 11, queries: 12, commands: 13, bundle: 14 };
  const INTERFACES = ["", "GPUDevice", "GPUBuffer", "GPUTexture", "GPUTextureView", "GPUSampler", "GPUShaderModule", "GPUBindGroupLayout", "GPUPipelineLayout", "GPUBindGroup", "GPUComputePipeline", "GPURenderPipeline", "GPUQuerySet", "GPUCommandBuffer", "GPURenderBundle"];
  const FILTER = { validation: 1, "out-of-memory": 2, internal: 3 };
  const VALIDATION = 2, OUT_OF_MEMORY = 3;
  const LARGE_BATCH = 33554432, MOST_ROWS = 4096, MOST_DEVICES = 16, MOST_MARKS = 4000, FRESH_ENOUGH = 536870912, U32 = 4294967295, SAFE = 9007199254740991;

  const listed = (text, first = 1) => new Map(text.split(" ").map((name, i) => [name, i + first]));
  const FORMAT = listed("r8unorm r8snorm r8uint r8sint r16unorm r16snorm r16uint r16sint r16float rg8unorm rg8snorm rg8uint rg8sint r32float r32uint r32sint rg16unorm rg16snorm rg16uint rg16sint rg16float rgba8unorm rgba8unorm-srgb rgba8snorm rgba8uint rgba8sint bgra8unorm bgra8unorm-srgb rgb10a2uint rgb10a2unorm rg11b10ufloat rgb9e5ufloat rg32float rg32uint rg32sint rgba16unorm rgba16snorm rgba16uint rgba16sint rgba16float rgba32float rgba32uint rgba32sint stencil8 depth16unorm depth24plus depth24plus-stencil8 depth32float depth32float-stencil8 bc1-rgba-unorm bc1-rgba-unorm-srgb bc2-rgba-unorm bc2-rgba-unorm-srgb bc3-rgba-unorm bc3-rgba-unorm-srgb bc4-r-unorm bc4-r-snorm bc5-rg-unorm bc5-rg-snorm bc6h-rgb-ufloat bc6h-rgb-float bc7-rgba-unorm bc7-rgba-unorm-srgb etc2-rgb8unorm etc2-rgb8unorm-srgb etc2-rgb8a1unorm etc2-rgb8a1unorm-srgb etc2-rgba8unorm etc2-rgba8unorm-srgb eac-r11unorm eac-r11snorm eac-rg11unorm eac-rg11snorm astc-4x4-unorm astc-4x4-unorm-srgb astc-5x4-unorm astc-5x4-unorm-srgb astc-5x5-unorm astc-5x5-unorm-srgb astc-6x5-unorm astc-6x5-unorm-srgb astc-6x6-unorm astc-6x6-unorm-srgb astc-8x5-unorm astc-8x5-unorm-srgb astc-8x6-unorm astc-8x6-unorm-srgb astc-8x8-unorm astc-8x8-unorm-srgb astc-10x5-unorm astc-10x5-unorm-srgb astc-10x6-unorm astc-10x6-unorm-srgb astc-10x8-unorm astc-10x8-unorm-srgb astc-10x10-unorm astc-10x10-unorm-srgb astc-12x10-unorm astc-12x10-unorm-srgb astc-12x12-unorm astc-12x12-unorm-srgb");
  const VERTEX_FORMAT = listed("uint8 uint8x2 uint8x4 sint8 sint8x2 sint8x4 unorm8 unorm8x2 unorm8x4 snorm8 snorm8x2 snorm8x4 uint16 uint16x2 uint16x4 sint16 sint16x2 sint16x4 unorm16 unorm16x2 unorm16x4 snorm16 snorm16x2 snorm16x4 float16 float16x2 float16x4 float32 float32x2 float32x3 float32x4 uint32 uint32x2 uint32x3 uint32x4 sint32 sint32x2 sint32x3 sint32x4 unorm10-10-10-2 unorm8x4-bgra");
  const FORMAT_FEATURE = [[/^bc/, "texture-compression-bc"], [/^(etc2|eac)/, "texture-compression-etc2"], [/^astc/, "texture-compression-astc"], [/^depth32float-stencil8$/, "depth32float-stencil8"], [/^(r|rg|rgba)16[us]norm$/, "texture-formats-tier1"]];
  const ADDRESS = listed("clamp-to-edge repeat mirror-repeat");
  const FILTERS = listed("nearest linear");
  const COMPARE = listed("never less equal less-equal greater not-equal greater-equal always");
  const FACTOR = listed("zero one src one-minus-src src-alpha one-minus-src-alpha dst one-minus-dst dst-alpha one-minus-dst-alpha src-alpha-saturated constant one-minus-constant src1 one-minus-src1 src1-alpha one-minus-src1-alpha");
  const BLEND = listed("add subtract reverse-subtract min max");
  const STENCIL = listed("keep zero replace invert increment-clamp decrement-clamp increment-wrap decrement-wrap");
  const TOPOLOGY = listed("point-list line-list line-strip triangle-list triangle-strip");
  const FRONT = listed("ccw cw"), CULL = listed("none front back"), INDEX = listed("uint16 uint32"), STEP = listed("vertex instance"), LOAD = listed("load clear"), STORE = listed("store discard");
  const ASPECT = listed("all stencil-only depth-only"), DIMENSION = listed("1d 2d 3d"), VIEW = listed("1d 2d 2d-array cube cube-array 3d");
  const BUFFER_TYPE = listed("uniform storage read-only-storage", 2), SAMPLER_TYPE = listed("filtering non-filtering comparison", 2);
  const SAMPLE_TYPE = listed("float unfilterable-float depth sint uint", 2), ACCESS = listed("write-only read-only read-write", 2);
  const CANVAS_FORMATS = new Set(["bgra8unorm", "rgba8unorm", "rgba16float"]);
  const PICTURE_FORMATS = new Set(["r8unorm", "rg8unorm", "rgba8unorm", "rgba8unorm-srgb", "bgra8unorm", "bgra8unorm-srgb", "rgb10a2unorm", "r16float", "rg16float", "rgba16float", "r32float", "rg32float", "rgba32float"]);
  const DEFAULT_LIMITS = {
    maxTextureDimension1D: 8192, maxTextureDimension2D: 8192, maxTextureDimension3D: 2048, maxTextureArrayLayers: 256, maxBindGroups: 4, maxBindGroupsPlusVertexBuffers: 24,
    maxBindingsPerBindGroup: 1000, maxDynamicUniformBuffersPerPipelineLayout: 8, maxDynamicStorageBuffersPerPipelineLayout: 4, maxSampledTexturesPerShaderStage: 16,
    maxSamplersPerShaderStage: 16, maxStorageBuffersPerShaderStage: 8, maxStorageTexturesPerShaderStage: 4, maxUniformBuffersPerShaderStage: 12, maxUniformBufferBindingSize: 65536,
    maxStorageBufferBindingSize: 134217728, minUniformBufferOffsetAlignment: 256, minStorageBufferOffsetAlignment: 256, maxVertexBuffers: 8, maxBufferSize: 268435456,
    maxVertexAttributes: 16, maxVertexBufferArrayStride: 2048, maxInterStageShaderVariables: 16, maxColorAttachments: 8, maxColorAttachmentBytesPerSample: 32,
    maxComputeWorkgroupStorageSize: 16384, maxComputeInvocationsPerWorkgroup: 256, maxComputeWorkgroupSizeX: 256, maxComputeWorkgroupSizeY: 256, maxComputeWorkgroupSizeZ: 64,
    maxComputeWorkgroupsPerDimension: 65535,
  };
  const FLAGS = {
    GPUBufferUsage: { MAP_READ: 1, MAP_WRITE: 2, COPY_SRC: 4, COPY_DST: 8, INDEX: 16, VERTEX: 32, UNIFORM: 64, STORAGE: 128, INDIRECT: 256, QUERY_RESOLVE: 512 },
    GPUTextureUsage: { COPY_SRC: 1, COPY_DST: 2, TEXTURE_BINDING: 4, STORAGE_BINDING: 8, RENDER_ATTACHMENT: 16, TRANSIENT_ATTACHMENT: 32 },
    GPUShaderStage: { VERTEX: 1, FRAGMENT: 2, COMPUTE: 4 },
    GPUColorWrite: { RED: 1, GREEN: 2, BLUE: 4, ALPHA: 8, ALL: 15 },
    GPUMapMode: { READ: 1, WRITE: 2 },
  };

  const S = Symbol("gpu"), KEY = Symbol("key");
  const failure = (name, text) => new DOMException(text, name);
  const pick = (map, value, what, fallback) => {
    const found = map.get(value === undefined ? fallback : String(value));
    if (found === undefined) throw new TypeError(`"${value}" is not a value for ${what}`);
    return found;
  };
  const whole = (value, what, most = U32) => {
    const n = Number(value);
    if (!Number.isFinite(n) || Math.trunc(n) < 0 || Math.trunc(n) > most) throw new TypeError(`${what} must be a whole number from 0 to ${most}`);
    return Math.trunc(n) + 0;
  };
  const wholeOr = (value, what, fallback, most) => value === undefined ? fallback : whole(value, what, most);
  const real = (value, what) => {
    const n = Number(value);
    if (!Number.isFinite(n)) throw new TypeError(`${what} must be a finite number`);
    return n;
  };
  const labelOf = (descriptor) => descriptor?.label === undefined ? "" : String(descriptor.label);
  const dictionary = (value, what) => {
    if (value === null || (typeof value !== "object" && typeof value !== "function")) throw new TypeError(`${what} needs an object`);
    return value;
  };
  const listOf = (value, what) => {
    if (typeof value?.[Symbol.iterator] !== "function") throw new TypeError(`${what} must be a list`);
    return [...value];
  };
  const extent = (value) => {
    if (typeof value?.[Symbol.iterator] === "function") {
      const v = [...value];
      if (v.length < 1 || v.length > 3) throw new TypeError("a size needs one to three numbers");
      return [whole(v[0], "the width"), wholeOr(v[1], "the height", 1), wholeOr(v[2], "the depth", 1)];
    }
    dictionary(value, "a size");
    return [whole(value.width, "the width"), wholeOr(value.height, "the height", 1), wholeOr(value.depthOrArrayLayers, "depthOrArrayLayers", 1)];
  };
  const origin = (value) => {
    if (value === undefined) return [0, 0, 0];
    const v = typeof value?.[Symbol.iterator] === "function" ? [...value] : [value?.x, value?.y, value?.z];
    if (v.length > 3) throw new TypeError("an origin needs three numbers at most");
    return [0, 1, 2].map((i) => wholeOr(v[i], "the origin", 0));
  };
  const color = (value) => {
    if (value === undefined) return [0, 0, 0, 0];
    const v = typeof value?.[Symbol.iterator] === "function" ? [...value] : [value?.r, value?.g, value?.b, value?.a];
    if (v.length !== 4) throw new TypeError("a color needs four numbers");
    return v.map((each) => real(each, "a color"));
  };
  const partOf = (value, kind) => {
    const found = value?.[S];
    if (!found || found.kind !== kind) throw new TypeError(`the value is not a ${INTERFACES[kind]}`);
    return found;
  };
  const kindOf = (value) => value?.[S]?.kind;

  let stream = [], bytes = 0, current = null, stacks = [], started = false, crashed = false, slowShown = false;
  const devices = new Map(), popping = new Map(), shaders = new Map(), uncaptured = [];
  let nextToken = 1, answer = null, marked = 0, fresh = 0, isMarkEmpty = false;

  const loseAll = (text) => {
    if (crashed) return;
    crashed = true;
    bf.report("error", "webgpu-lost", `WebGPU stopped: ${text}`, "");
    for (const d of devices.values()) d.lose("unknown", text);
    for (const done of popping.values()) done(0, "");
    popping.clear();
  };
  const take = (events) => {
    for (const [kind, a, b, text, mark] of events ?? []) {
      if (kind === EVENT.error) uncaptured.push({ type: a, d: devices.get(b), text, stack: stacks[mark] });
      else if (kind === EVENT.scope) {
        popping.get(a)?.(b, text);
        popping.delete(a);
      } else if (kind === EVENT.shader) shaders.get(a)?.(text, stacks[mark]);
      else if (kind === EVENT.crash) loseAll(text);
      else answer = { kind, good: a, flag: b, text };
    }
  };
  const flush = () => {
    if (stream.length === 0) return;
    const rows = stream;
    stream = [];
    bytes = 0;
    if (!crashed) take(native.run(rows, false));
  };
  const sync = () => {
    if (!started || crashed) return;
    const rows = stream;
    stream = [];
    bytes = 0;
    take(native.run(rows, true));
    stacks = [];
    shaders.clear();
  };
  const emit = (d, row) => {
    if (d.gone || crashed) return;
    if (current !== d) {
      current = d;
      stream.push([OP.use, d.id]);
    }
    stream.push(row);
    if (stream.length >= MOST_ROWS || bytes >= LARGE_BATCH) flush();
  };
  const mark = (d, always = false) => {
    if (d.gone || crashed) return;
    if (marked >= MOST_MARKS && !always) {
      if (isMarkEmpty) return;
      isMarkEmpty = true;
      stream.push([OP.mark, -1]);
      return;
    }
    marked++;
    isMarkEmpty = false;
    stacks.push(new Error().stack);
    stream.push([OP.mark, stacks.length - 1]);
  };
  const reserve = (size) => {
    fresh += size;
    if (fresh < FRESH_ENOUGH) return;
    fresh = 0;
    bf.collect();
    flush();
  };
  const refuse = (d, text, type = VALIDATION) => {
    mark(d, true);
    emit(d, [OP.fail, type, text]);
  };

  const names = {};
  const shape = (type) => { names[type.name] = type; return type; };
  class Made {
    constructor(key) { if (key !== KEY) throw new TypeError("Illegal constructor"); }
  }
  const born = (Type, kind, d, label, more) => {
    const made = new Type(KEY);
    const token = native.token();
    made.label = label;
    Object.defineProperty(made, S, { value: { kind, d, token, id: token.id, ...more } });
    return made;
  };

  const GPUError = shape(class GPUError {
    constructor(message) { this.message = String(message); }
  });
  const GPUValidationError = shape(class GPUValidationError extends GPUError {});
  const GPUOutOfMemoryError = shape(class GPUOutOfMemoryError extends GPUError {});
  const GPUInternalError = shape(class GPUInternalError extends GPUError {});
  const errorOf = (type, text) => new (type === VALIDATION ? GPUValidationError : type === OUT_OF_MEMORY ? GPUOutOfMemoryError : GPUInternalError)(text);
  const GPUUncapturedErrorEvent = shape(class GPUUncapturedErrorEvent extends Event {
    constructor(type, init) { super(type, { cancelable: true, ...init }); this.error = init?.error; }
  });
  const GPUPipelineError = shape(class GPUPipelineError extends DOMException {
    constructor(message, options) { super(message, "GPUPipelineError"); Object.defineProperty(this, "reason", { value: options?.reason, enumerable: true }); }
  });
  const GPUDeviceLostInfo = shape(class GPUDeviceLostInfo extends Made {});
  const GPUAdapterInfo = shape(class GPUAdapterInfo extends Made {});
  const GPUSupportedLimits = shape(class GPUSupportedLimits extends Made {});
  const GPUSupportedFeatures = shape(class GPUSupportedFeatures extends Set {});
  const WGSLLanguageFeatures = shape(class WGSLLanguageFeatures extends Set {});
  const GPUCompilationInfo = shape(class GPUCompilationInfo extends Made {});
  const GPUCompilationMessage = shape(class GPUCompilationMessage extends Made {});
  const filled = (Type, values) => Object.assign(new Type(KEY), values);

  const GPUSampler = shape(class GPUSampler extends Made {});
  const GPUTextureView = shape(class GPUTextureView extends Made {});
  const GPUBindGroupLayout = shape(class GPUBindGroupLayout extends Made {});
  const GPUBindGroup = shape(class GPUBindGroup extends Made {});
  const GPUPipelineLayout = shape(class GPUPipelineLayout extends Made {});
  const GPUCommandBuffer = shape(class GPUCommandBuffer extends Made {});
  const GPURenderBundle = shape(class GPURenderBundle extends Made {});

  const reasonOf = (text) => {
    const rows = text.split("\n").map((row) => row.trim()).filter((row) => row && !/^(Validation Error|Caused by:|In wgpu\w*|[│┌]|\d+ │)/.test(row)).map((row) => row.replace(/^= /, "").replace(/^Shader '.*?' parsing error: /, ""));
    return [...new Set(rows)].join(". ").slice(0, 500) || text;
  };
  const GPUShaderModule = shape(class GPUShaderModule extends Made {
    async getCompilationInfo() {
      const s = partOf(this, KIND.shader);
      sync();
      return filled(GPUCompilationInfo, { messages: s.log ? [filled(GPUCompilationMessage, { message: s.log.message, type: "error", lineNum: s.log.line, linePos: s.log.column, offset: 0, length: 0 })] : [] });
    }
  });
  const readShaderLog = (s, code) => (text, stack) => {
    const place = /┌─ [^:\n]*:(\d+):(\d+)/.exec(text);
    const line = place ? code.split("\n")[Number(place[1]) - 1]?.trim() ?? "" : "";
    s.log = { message: reasonOf(text), line: place ? Number(place[1]) : 0, column: place ? Number(place[2]) : 0 };
    const shown = line.length > 160 ? `${line.slice(0, 160)}...` : line;
    bf.report("error", "webgpu-shader", `The WGSL shader does not compile: ${s.log.message}${line ? `. The shader line is \`${shown}\`` : ""}`, bf.shaderPlace(line) ?? stack);
  };

  const GPUBuffer = shape(class GPUBuffer extends Made {
    get mapState() { return partOf(this, KIND.buffer).state; }
    mapAsync(mode, offset, size) {
      const s = partOf(this, KIND.buffer);
      const refused = (text) => {
        refuse(s.d, `mapAsync(): ${text}`);
        return Promise.reject(failure("OperationError", text));
      };
      mode = whole(mode, "the mode");
      const from = wholeOr(offset, "the offset", 0, SAFE);
      const count = wholeOr(size, "the size", Math.max(0, this.size - from), SAFE);
      if (s.d.gone || crashed) return Promise.reject(failure("AbortError", "the device is lost"));
      if (s.state !== "unmapped") return refused("the buffer is mapped already");
      if (s.destroyed) return refused("the buffer is destroyed");
      if (mode !== 1 && mode !== 2) return refused("the mode must be GPUMapMode.READ or GPUMapMode.WRITE");
      if (!(this.usage & mode)) return refused(`the buffer does not have the usage ${mode === 1 ? "MAP_READ" : "MAP_WRITE"}`);
      if (from % 8 !== 0 || count % 4 !== 0 || from + count > this.size) return refused("the range is not valid");
      s.state = "pending";
      const turn = (s.turn = {});
      let data = null;
      if (mode === 1 && count > 0) {
        sync();
        data = native.read(s.id, from, count);
        if (!data) {
          s.state = "unmapped";
          sync();
          return Promise.reject(failure("OperationError", "the buffer cannot be read"));
        }
      }
      return Promise.resolve().then(() => {
        if (s.turn !== turn) throw failure("AbortError", "the buffer was unmapped before the end of mapAsync()");
        s.state = "mapped";
        s.mapped = { from, count, data, writes: mode === 2, ranges: [] };
      });
    }
    getMappedRange(offset, size) {
      const s = partOf(this, KIND.buffer);
      const from = wholeOr(offset, "the offset", 0, SAFE);
      const count = wholeOr(size, "the size", Math.max(0, this.size - from), SAFE);
      const m = s.mapped;
      if (!m || s.state !== "mapped") throw failure("OperationError", "the buffer is not mapped");
      if (from % 8 !== 0 || count % 4 !== 0) throw failure("OperationError", "the offset must be a multiple of 8, and the size a multiple of 4");
      if (from < m.from || from + count > m.from + m.count) throw failure("OperationError", "the range is outside the mapped part");
      if (m.ranges.some((r) => from < r.from + r.count && r.from < from + count)) throw failure("OperationError", "the range was given already");
      const out = m.data ? m.data.slice(from - m.from, from - m.from + count) : s.shadow ? s.shadow.slice(from, from + count) : new ArrayBuffer(count);
      m.ranges.push({ from, count, out });
      return out;
    }
    unmap() {
      const s = partOf(this, KIND.buffer);
      const m = s.mapped;
      s.turn = s.mapped = null;
      s.state = "unmapped";
      if (!m) return;
      for (const { from, count, out } of m.ranges) {
        if (out.byteLength !== count) continue;
        const data = out.transfer();
        if (!m.writes || count === 0 || s.destroyed) continue;
        if (this.usage & 2) copyBytes(s, data, from, this.size);
        bytes += count;
        emit(s.d, [OP.writeBuffer, s.id, from, data]);
      }
    }
    destroy() {
      const s = partOf(this, KIND.buffer);
      if (s.destroyed) return;
      this.unmap();
      s.destroyed = true;
      s.shadow = null;
      emit(s.d, [OP.destroy, s.id]);
    }
  });
  const copyBytes = (s, data, from, size) => {
    s.shadow ??= new ArrayBuffer(size);
    new globalThis.Uint8Array(s.shadow).set(new globalThis.Uint8Array(data), from);
  };

  const GPUTexture = shape(class GPUTexture extends Made {
    createView(descriptor = {}) {
      const s = partOf(this, KIND.texture);
      const o = descriptor ?? {};
      const layers = this.dimension === "3d" ? 1 : this.depthOrArrayLayers;
      const dimension = o.dimension ?? (this.dimension !== "2d" ? this.dimension : layers === 1 ? "2d" : "2d-array");
      const baseMip = wholeOr(o.baseMipLevel, "baseMipLevel", 0), baseLayer = wholeOr(o.baseArrayLayer, "baseArrayLayer", 0);
      const aspect = pick(ASPECT, o.aspect, "aspect", "all");
      const wanted = o.format ?? (aspect === 1 ? this.format : aspect === 2 ? "stencil8" : { "depth24plus-stencil8": "depth24plus", "depth32float-stencil8": "depth32float" }[this.format] ?? this.format);
      const format = formatOf(s.d, wanted);
      const fallback = dimension === "cube" ? 6 : dimension === "2d-array" || dimension === "cube-array" ? Math.max(1, layers - baseLayer) : 1;
      const row = [pick(VIEW, dimension, "dimension"), baseMip, wholeOr(o.mipLevelCount, "mipLevelCount", Math.max(1, this.mipLevelCount - baseMip)), baseLayer, wholeOr(o.arrayLayerCount, "arrayLayerCount", fallback), aspect];
      wholeOr(o.usage, "usage", 0);
      const view = born(GPUTextureView, KIND.view, s.d, labelOf(o), { from: this });
      if (o.usage !== undefined && (o.usage & ~this.usage)) return spoil(view, "createView(): the texture does not have this usage");
      if (row[2] === 0 || row[4] === 0) return spoil(view, "createView(): a view needs one mip level and one layer or more");
      mark(s.d);
      emit(s.d, [OP.view, view[S].id, s.id, view.label, FORMAT.get(this.format) !== format && aspect !== 1 ? FORMAT.get(this.format) : format, ...row]);
      return view;
    }
    destroy() {
      const s = partOf(this, KIND.texture);
      if (s.destroyed) return;
      s.destroyed = true;
      emit(s.d, [OP.destroy, s.id]);
    }
  });
  const spoil = (made, text) => {
    const s = made[S];
    mark(s.d);
    emit(s.d, [OP.bad, s.id, s.kind, text]);
    return made;
  };
  const formatOf = (d, name) => {
    const found = pick(FORMAT, name, "a texture format");
    for (const [pattern, feature] of FORMAT_FEATURE) if (pattern.test(name) && !d.features.has(feature)) throw new TypeError(`the format "${name}" needs the feature "${feature}"`);
    return found;
  };
  const viewOf = (value) => kindOf(value) === KIND.texture ? value.createView() : value;

  const GPUQuerySet = shape(class GPUQuerySet extends Made {
    destroy() {
      const s = partOf(this, KIND.queries);
      emit(s.d, [OP.destroy, s.id]);
    }
  });
  const layoutFrom = (kind) => function getBindGroupLayout(index) {
    const s = partOf(this, kind);
    const at = whole(index, "the index");
    const layout = born(GPUBindGroupLayout, KIND.groupLayout, s.d, "", {});
    mark(s.d);
    emit(s.d, [OP.layoutOf, layout[S].id, s.id, at]);
    return layout;
  };
  const GPUComputePipeline = shape(class GPUComputePipeline extends Made {});
  GPUComputePipeline.prototype.getBindGroupLayout = layoutFrom(KIND.computePipeline);
  const GPURenderPipeline = shape(class GPURenderPipeline extends Made {});
  GPURenderPipeline.prototype.getBindGroupLayout = layoutFrom(KIND.renderPipeline);

  const blame = (recorder, text) => { recorder.fault ??= text; };
  const passOf = (pass) => {
    const p = pass?.[S];
    if (!p || p.list === undefined) throw new TypeError("the value is not a pass encoder");
    if (p.open) return p;
    blame(p.recorder, "a call came after the end of the pass");
    return { list: [], keep: new Set(), recorder: p.recorder, d: p.d };
  };
  const used = (p, value, kind) => {
    const s = partOf(value, kind);
    if (s.d !== p.d) blame(p.recorder, `a ${INTERFACES[kind]} comes from a different GPUDevice`);
    p.keep.add(value);
    return s.id;
  };
  const restOf = (value, what) => value === undefined ? -1 : whole(value, what, SAFE);
  const bindMethods = {
    setBindGroup(index, group, offsets, start, length) {
      const p = passOf(this);
      const at = whole(index, "the index");
      const id = group === null || group === undefined ? 0 : used(p, group, KIND.group);
      if (offsets === undefined || offsets.length === 0) {
        p.list.push(OP.bind, at, id, 0);
        return;
      }
      let all = listOf(offsets, "the dynamic offsets");
      if (start !== undefined) {
        const from = whole(start, "the start"), count = whole(length, "the length");
        if (from + count > all.length) throw new RangeError("the dynamic offsets are outside the array");
        all = all.slice(from, from + count);
      }
      if (all.length > 32) return void blame(p.recorder, "a bind group has too many dynamic offsets");
      p.list.push(OP.bind, at, id, all.length, ...all.map((v) => whole(v, "a dynamic offset")));
    },
    pushDebugGroup(label) {
      const p = passOf(this);
      p.groups = (p.groups ?? 0) + 1;
      String(label);
    },
    popDebugGroup() {
      const p = passOf(this);
      if (!p.groups) return void blame(p.recorder, "popDebugGroup() has no pushDebugGroup()");
      p.groups--;
    },
    insertDebugMarker(label) { passOf(this); String(label); },
  };
  const drawMethods = {
    setPipeline(pipeline) {
      const p = passOf(this);
      p.list.push(OP.pipeline, used(p, pipeline, KIND.renderPipeline));
    },
    setVertexBuffer(slot, buffer, offset, size) {
      const p = passOf(this);
      const at = whole(slot, "the slot");
      const id = buffer === null || buffer === undefined ? 0 : used(p, buffer, KIND.buffer);
      p.list.push(OP.vertices, at, id, wholeOr(offset, "the offset", 0, SAFE), restOf(size, "the size"));
    },
    setIndexBuffer(buffer, format, offset, size) {
      const p = passOf(this);
      p.list.push(OP.indices, used(p, buffer, KIND.buffer), pick(INDEX, format, "an index format"), wholeOr(offset, "the offset", 0, SAFE), restOf(size, "the size"));
    },
    draw(vertices, instances, firstVertex, firstInstance) {
      passOf(this).list.push(OP.draw, whole(vertices, "the vertex count"), wholeOr(instances, "the instance count", 1), wholeOr(firstVertex, "the first vertex", 0), wholeOr(firstInstance, "the first instance", 0));
    },
    drawIndexed(indices, instances, firstIndex, baseVertex, firstInstance) {
      const base = Math.trunc(Number(baseVertex ?? 0));
      if (!(base >= -2147483648 && base <= 2147483647)) throw new TypeError("the base vertex is not valid");
      passOf(this).list.push(OP.drawIndexed, whole(indices, "the index count"), wholeOr(instances, "the instance count", 1), wholeOr(firstIndex, "the first index", 0), base, wholeOr(firstInstance, "the first instance", 0));
    },
    drawIndirect(buffer, offset) {
      const p = passOf(this);
      p.list.push(OP.drawIndirect, used(p, buffer, KIND.buffer), whole(offset, "the offset", SAFE));
    },
    drawIndexedIndirect(buffer, offset) {
      const p = passOf(this);
      p.list.push(OP.drawIndexedIndirect, used(p, buffer, KIND.buffer), whole(offset, "the offset", SAFE));
    },
  };
  const endPass = (pass) => {
    const p = passOf(pass);
    if (!p.open) return;
    if (p.groups) blame(p.recorder, "a pass ended before popDebugGroup()");
    p.open = false;
    p.list.push(OP.end);
    p.recorder.busy = false;
  };
  const GPURenderPassEncoder = shape(class GPURenderPassEncoder extends Made {
    setViewport(x, y, width, height, near, far) { passOf(this).list.push(OP.viewport, ...[x, y, width, height, near, far].map((v) => real(v, "the viewport"))); }
    setScissorRect(x, y, width, height) { passOf(this).list.push(OP.scissor, ...[x, y, width, height].map((v) => whole(v, "the scissor rectangle"))); }
    setBlendConstant(value) { passOf(this).list.push(OP.blend, ...color(value)); }
    setStencilReference(value) { passOf(this).list.push(OP.stencil, whole(value, "the stencil reference")); }
    beginOcclusionQuery(index) { passOf(this).list.push(OP.beginQuery, whole(index, "the query index")); }
    endOcclusionQuery() { passOf(this).list.push(OP.endQuery); }
    executeBundles(bundles) {
      const p = passOf(this);
      const ids = listOf(bundles, "the bundles").map((each) => used(p, each, KIND.bundle));
      p.list.push(OP.bundles, ids.length, ...ids);
    }
    end() { endPass(this); }
  });
  Object.assign(GPURenderPassEncoder.prototype, bindMethods, drawMethods);
  const GPUComputePassEncoder = shape(class GPUComputePassEncoder extends Made {
    setPipeline(pipeline) {
      const p = passOf(this);
      p.list.push(OP.pipeline, used(p, pipeline, KIND.computePipeline));
    }
    dispatchWorkgroups(x, y, z) { passOf(this).list.push(OP.dispatch, whole(x, "the workgroup count"), wholeOr(y, "the workgroup count", 1), wholeOr(z, "the workgroup count", 1)); }
    dispatchWorkgroupsIndirect(buffer, offset) {
      const p = passOf(this);
      p.list.push(OP.dispatchIndirect, used(p, buffer, KIND.buffer), whole(offset, "the offset", SAFE));
    }
    end() { endPass(this); }
  });
  Object.assign(GPUComputePassEncoder.prototype, bindMethods);
  const GPURenderBundleEncoder = shape(class GPURenderBundleEncoder extends Made {
    finish(descriptor) {
      const p = passOf(this);
      const bundle = born(GPURenderBundle, KIND.bundle, p.d, labelOf(descriptor), { keep: p.keep });
      if (!p.open) blame(p.recorder, "the GPURenderBundleEncoder is finished already");
      if (p.open) p.open = false;
      if (p.recorder.fault) return spoil(bundle, `finish(): ${p.recorder.fault}`);
      mark(p.d);
      emit(p.d, [OP.bundle, bundle[S].id, p.list.length, p.list]);
      return bundle;
    }
  });
  Object.assign(GPURenderBundleEncoder.prototype, bindMethods, drawMethods);

  const openPass = (Type, r, label) => {
    const pass = new Type(KEY);
    pass.label = label;
    Object.defineProperty(pass, S, { value: { kind: 0, d: r.d, list: r.list, keep: r.keep, recorder: r, open: !r.busy && !r.ended, groups: 0 } });
    if (r.busy || r.ended) blame(r, r.ended ? "the GPUCommandEncoder is finished already" : "a pass is open already");
    else r.busy = true;
    return pass;
  };
  const recorderOf = (encoder) => {
    const r = encoder?.[S];
    if (!r?.isEncoder) throw new TypeError("the value is not a GPUCommandEncoder");
    if (r.busy) blame(r, "a pass is open, so the GPUCommandEncoder cannot be used");
    if (r.ended) refuse(r.d, "the GPUCommandEncoder is finished already");
    return r.busy || r.ended ? { ...r, list: [], keep: new Set(), recorder: r } : r;
  };
  const strideOf = (value, what) => {
    const n = value === undefined ? -1 : whole(value, what);
    return n;
  };
  const rowsOf = (o) => [wholeOr(o.offset, "the offset", 0, SAFE), strideOf(o.bytesPerRow, "bytesPerRow"), strideOf(o.rowsPerImage, "rowsPerImage")];
  const placeOf = (r, o) => [used(r, dictionary(o, "a copy").texture, KIND.texture), wholeOr(o.mipLevel, "mipLevel", 0), ...origin(o.origin), pick(ASPECT, o.aspect, "aspect", "all")];
  const copies = (r, op, row) => {
    if (row.some((v) => v === 0) && (op === OP.bufferToTexture || op === OP.textureToBuffer) && (row[2] === 0 || row[3] === 0)) return void blame(r.recorder, "bytesPerRow and rowsPerImage must be more than zero");
    r.list.push(op, ...row);
  };
  const GPUCommandEncoder = shape(class GPUCommandEncoder extends Made {
    beginRenderPass(descriptor) {
      const r = this[S];
      if (!r?.isEncoder) throw new TypeError("the value is not a GPUCommandEncoder");
      const o = dictionary(descriptor, "beginRenderPass()");
      const colors = listOf(o.colorAttachments, "colorAttachments");
      if (colors.length > 8) blame(r, "a render pass can have 8 color attachments at most");
      const row = [OP.renderPass, Math.min(colors.length, 8)];
      const keep = { keep: new Set(), d: r.d, recorder: r };
      for (const c of colors.slice(0, 8)) {
        if (c === null || c === undefined) {
          row.push(0, -1, 0, 1, 1, 0, 0, 0, 0);
          continue;
        }
        row.push(used(keep, viewOf(c.view), KIND.view), c.depthSlice === undefined ? -1 : whole(c.depthSlice, "depthSlice"), c.resolveTarget === undefined ? 0 : used(keep, viewOf(c.resolveTarget), KIND.view));
        row.push(pick(LOAD, c.loadOp, "loadOp"), pick(STORE, c.storeOp, "storeOp"), ...color(c.clearValue));
      }
      const z = o.depthStencilAttachment;
      if (z === undefined || z === null) row.push(0);
      else {
        const op = (map, value, what) => value === undefined ? 0 : pick(map, value, what);
        row.push(1, used(keep, viewOf(z.view), KIND.view), op(LOAD, z.depthLoadOp, "depthLoadOp"), op(STORE, z.depthStoreOp, "depthStoreOp"), z.depthClearValue === undefined ? 0 : real(z.depthClearValue, "depthClearValue"), z.depthReadOnly ? 1 : 0);
        row.push(op(LOAD, z.stencilLoadOp, "stencilLoadOp"), op(STORE, z.stencilStoreOp, "stencilStoreOp"), wholeOr(z.stencilClearValue, "stencilClearValue", 0), z.stencilReadOnly ? 1 : 0);
        if (z.depthLoadOp === "clear" && !(z.depthClearValue >= 0 && z.depthClearValue <= 1)) blame(r, "depthClearValue must be from 0 to 1");
      }
      row.push(o.occlusionQuerySet === undefined ? 0 : used(keep, o.occlusionQuerySet, KIND.queries));
      const pass = openPass(GPURenderPassEncoder, r, labelOf(o));
      if (pass[S].open) {
        r.list.push(...row);
        for (const each of keep.keep) r.keep.add(each);
      }
      return pass;
    }
    beginComputePass(descriptor) {
      const r = this[S];
      if (!r?.isEncoder) throw new TypeError("the value is not a GPUCommandEncoder");
      const pass = openPass(GPUComputePassEncoder, r, labelOf(descriptor));
      if (pass[S].open) r.list.push(OP.computePass);
      return pass;
    }
    copyBufferToBuffer(source, second, third, fourth, fifth) {
      const r = recorderOf(this);
      const whole64 = (v, fallback) => wholeOr(v, "the copy range", fallback, SAFE);
      const short = kindOf(second) === KIND.buffer;
      const [from, target, to, size] = short ? [0, second, 0, whole64(third, -1)] : [whole64(second, 0), third, whole64(fourth, 0), whole64(fifth, -1)];
      if (!short && kindOf(target) !== KIND.buffer) throw new TypeError("copyBufferToBuffer() needs two buffers");
      r.list.push(OP.copyBuffer, used(r, source, KIND.buffer), from, used(r, target, KIND.buffer), to, size);
    }
    copyBufferToTexture(source, target, size) {
      const r = recorderOf(this);
      copies(r, OP.bufferToTexture, [used(r, dictionary(source, "the source").buffer, KIND.buffer), ...rowsOf(source), ...placeOf(r, target), ...extent(size)]);
    }
    copyTextureToBuffer(source, target, size) {
      const r = recorderOf(this);
      const place = placeOf(r, source);
      copies(r, OP.textureToBuffer, [used(r, dictionary(target, "the target").buffer, KIND.buffer), ...rowsOf(target), ...place, ...extent(size)]);
    }
    copyTextureToTexture(source, target, size) {
      const r = recorderOf(this);
      r.list.push(OP.copyTexture, ...placeOf(r, source), ...placeOf(r, target), ...extent(size));
    }
    clearBuffer(buffer, offset, size) {
      const r = recorderOf(this);
      r.list.push(OP.clearBuffer, used(r, buffer, KIND.buffer), wholeOr(offset, "the offset", 0, SAFE), restOf(size, "the size"));
    }
    resolveQuerySet(queries, first, count, target, offset) {
      const r = recorderOf(this);
      r.list.push(OP.resolveQueries, used(r, queries, KIND.queries), whole(first, "the first query"), whole(count, "the query count"), used(r, target, KIND.buffer), whole(offset, "the offset", SAFE));
    }
    pushDebugGroup(label) { recorderOf(this).recorder.groups++; String(label); }
    popDebugGroup() {
      const r = recorderOf(this).recorder;
      if (r.groups) r.groups--;
      else blame(r, "popDebugGroup() has no pushDebugGroup()");
    }
    insertDebugMarker(label) { recorderOf(this); String(label); }
    finish(descriptor) {
      const r = this[S];
      if (!r?.isEncoder) throw new TypeError("the value is not a GPUCommandEncoder");
      const commands = born(GPUCommandBuffer, KIND.commands, r.d, labelOf(descriptor), {});
      if (r.ended) blame(r, "the GPUCommandEncoder is finished already");
      else if (r.busy) blame(r, "a pass is open. Call end() before finish()");
      else if (r.groups) blame(r, "pushDebugGroup() has no popDebugGroup()");
      r.ended = true;
      if (r.fault) return spoil(commands, `finish(): ${r.fault}`);
      mark(r.d);
      emit(r.d, [OP.encode, commands[S].id, r.list.length, r.list]);
      r.list = [];
      r.keep = new Set();
      return commands;
    }
  });

  const GPUQueue = shape(class GPUQueue extends Made {
    submit(commands) {
      const { d } = this[S];
      const all = listOf(commands, "submit()").map((each) => partOf(each, KIND.commands).id);
      if (d.gone) return;
      mark(d);
      emit(d, [OP.submit, all.length, all]);
      flush();
    }
    onSubmittedWorkDone() { return Promise.resolve(undefined); }
    writeBuffer(buffer, offset, data, dataOffset, size) {
      const { d } = this[S];
      const s = partOf(buffer, KIND.buffer);
      const to = whole(offset, "the offset", SAFE);
      const view = ArrayBuffer.isView(data);
      if (!view && !(data instanceof ArrayBuffer)) throw new TypeError("writeBuffer() needs an ArrayBuffer or a typed array");
      const unit = view ? data.BYTES_PER_ELEMENT ?? 1 : 1;
      const from = wholeOr(dataOffset, "the data offset", 0, SAFE) * unit;
      const count = size === undefined ? data.byteLength - from : whole(size, "the size", SAFE) * unit;
      if (count < 0 || from + count > data.byteLength) throw failure("OperationError", "writeBuffer(): the data is outside the array");
      if (count % 4 !== 0) throw failure("OperationError", "writeBuffer(): the size must be a multiple of 4 bytes");
      if (d.gone || crashed) return;
      if (!(buffer.usage & 8)) return refuse(d, "writeBuffer(): the buffer does not have the usage COPY_DST");
      if (s.state !== "unmapped") return refuse(d, "writeBuffer(): the buffer is mapped");
      const start = (view ? data.byteOffset : 0) + from;
      mark(d);
      bytes += count;
      emit(d, [OP.writeBuffer, s.id, to, (view ? data.buffer : data).slice(start, start + count)]);
    }
    writeTexture(target, data, layout, size) {
      const { d } = this[S];
      const keep = { keep: new Set(), d, recorder: {} };
      const place = placeOf(keep, target);
      const view = ArrayBuffer.isView(data);
      if (!view && !(data instanceof ArrayBuffer)) throw new TypeError("writeTexture() needs an ArrayBuffer or a typed array");
      const [from, row, rows] = rowsOf(dictionary(layout, "the data layout"));
      const area = extent(size);
      if (d.gone || crashed) return;
      if (from > data.byteLength || row === 0 || rows === 0) return refuse(d, "writeTexture(): the data layout is not valid");
      const start = (view ? data.byteOffset : 0) + from;
      const part = (view ? data.buffer : data).slice(start, start + data.byteLength - from);
      mark(d);
      bytes += part.byteLength;
      emit(d, [OP.writeTexture, ...place, 0, row, rows, ...area, part]);
    }
    copyExternalImageToTexture(source, target, size) {
      const { d } = this[S];
      const keep = { keep: new Set(), d, recorder: {} };
      const from = dictionary(source, "the source");
      const place = placeOf(keep, target);
      const [width, height, layers] = extent(size);
      const start = from.origin === undefined ? [0, 0] : origin(from.origin);
      const texture = target.texture;
      if (from.source === null || typeof from.source !== "object") throw new TypeError("copyExternalImageToTexture() needs an image, a canvas, a video or an ImageBitmap");
      const picture = bf.pixelsOf(from.source);
      if (!picture || !(picture.width > 0 && picture.height > 0) || !ArrayBuffer.isView(picture.data)) throw failure("InvalidStateError", "copyExternalImageToTexture(): the source has no picture");
      if (start[0] + width > picture.width || start[1] + height > picture.height || layers > 1) throw failure("OperationError", "copyExternalImageToTexture(): the copy is larger than the source");
      if (width === 0 || height === 0 || layers === 0 || d.gone || crashed) return;
      if (!PICTURE_FORMATS.has(texture.format)) return refuse(d, `copyExternalImageToTexture(): the format "${texture.format}" cannot take a picture`);
      if (~texture.usage & 18) return refuse(d, "copyExternalImageToTexture(): the texture needs the usages COPY_DST and RENDER_ATTACHMENT");
      const { data } = picture;
      const texels = native.texels(data.buffer, data.byteOffset, picture.width, picture.height, start[0], start[1], width, height, from.flipY ? 1 : 0, picture.premultiplied ? 1 : 0, target.premultipliedAlpha ? 1 : 0, FORMAT.get(texture.format));
      mark(d);
      bytes += texels.byteLength;
      emit(d, [OP.writeTexture, ...place, 0, texels.byteLength / height, -1, width, height, 1, texels]);
    }
  });

  const constantsOf = (given) => {
    const all = Object.entries(given ?? {});
    return [all.length, ...all.flatMap(([name, value]) => [name, real(typeof value === "boolean" ? Number(value) : value, `the constant "${name}"`)])];
  };
  const stageOf = (stage, what, keep) => {
    dictionary(stage, what);
    return [used(keep, stage.module, KIND.shader), stage.entryPoint === undefined || stage.entryPoint === null ? null : String(stage.entryPoint), ...constantsOf(stage.constants)];
  };
  const layoutIdOf = (layout, keep) => {
    if (layout === "auto") return 0;
    return used(keep, layout, KIND.pipelineLayout);
  };
  const faceOf = (face = {}) => [pick(COMPARE, face.compare, "compare", "always"), pick(STENCIL, face.failOp, "failOp", "keep"), pick(STENCIL, face.depthFailOp, "depthFailOp", "keep"), pick(STENCIL, face.passOp, "passOp", "keep")];
  const blendOf = (part = {}) => [pick(BLEND, part.operation, "a blend operation", "add"), pick(FACTOR, part.srcFactor, "srcFactor", "one"), pick(FACTOR, part.dstFactor, "dstFactor", "zero")];
  const renderRow = (d, o, keep) => {
    dictionary(o, "createRenderPipeline()");
    const row = [layoutIdOf(o.layout, keep), ...stageOf(o.vertex, "the vertex stage", keep)];
    const buffers = o.vertex.buffers === undefined ? [] : listOf(o.vertex.buffers, "the vertex buffers");
    row.push(buffers.length);
    for (const each of buffers) {
      if (each === null || each === undefined) {
        row.push(1, 0, 0);
        continue;
      }
      const attributes = listOf(each.attributes, "the vertex attributes");
      row.push(pick(STEP, each.stepMode, "stepMode", "vertex"), whole(each.arrayStride, "arrayStride", SAFE), attributes.length);
      for (const a of attributes) row.push(pick(VERTEX_FORMAT, a.format, "a vertex format"), whole(a.offset, "the attribute offset", SAFE), whole(a.shaderLocation, "shaderLocation"));
    }
    const p = o.primitive ?? {};
    row.push(pick(TOPOLOGY, p.topology, "topology", "triangle-list"), p.stripIndexFormat === undefined ? 0 : pick(INDEX, p.stripIndexFormat, "stripIndexFormat"), pick(FRONT, p.frontFace, "frontFace", "ccw"), pick(CULL, p.cullMode, "cullMode", "none"), p.unclippedDepth ? 1 : 0);
    let fault = null;
    const z = o.depthStencil;
    if (z === undefined || z === null) row.push(0);
    else {
      const hasDepth = /^depth/.test(z.format);
      const format = formatOf(d, z.format);
      if (!/^(depth|stencil)/.test(z.format)) fault = `the format "${z.format}" has no depth and no stencil`;
      else if (hasDepth && z.depthWriteEnabled === undefined) fault = "depthStencil needs depthWriteEnabled";
      else if (!hasDepth && z.depthWriteEnabled) fault = "stencil8 has no depth, so depthWriteEnabled must be false";
      const bias = Math.trunc(Number(z.depthBias ?? 0));
      if (!(Math.abs(bias) <= 2147483647)) throw new TypeError("depthBias is not valid");
      row.push(1, format, z.depthWriteEnabled ? 1 : 0, pick(COMPARE, z.depthCompare, "depthCompare", "always"), ...faceOf(z.stencilFront), ...faceOf(z.stencilBack));
      row.push(wholeOr(z.stencilReadMask, "stencilReadMask", U32), wholeOr(z.stencilWriteMask, "stencilWriteMask", U32), bias, real(z.depthBiasSlopeScale ?? 0, "depthBiasSlopeScale"), real(z.depthBiasClamp ?? 0, "depthBiasClamp"));
    }
    const m = o.multisample ?? {};
    row.push(wholeOr(m.count, "the sample count", 1), wholeOr(m.mask, "the sample mask", U32), m.alphaToCoverageEnabled ? 1 : 0);
    if (o.fragment === undefined || o.fragment === null) row.push(0);
    else {
      const targets = listOf(dictionary(o.fragment, "the fragment stage").targets, "the targets");
      row.push(1, ...stageOf(o.fragment, "the fragment stage", keep), targets.length);
      for (const each of targets) {
        if (each === null || each === undefined) {
          row.push(0, 0, 0);
          continue;
        }
        row.push(formatOf(d, each.format), wholeOr(each.writeMask, "writeMask", 15));
        if (each.blend === undefined || each.blend === null) row.push(0);
        else row.push(1, ...blendOf(each.blend.color), ...blendOf(each.blend.alpha));
      }
    }
    return { row, fault };
  };
  const computeRow = (d, o, keep) => {
    dictionary(o, "createComputePipeline()");
    return { row: [layoutIdOf(o.layout, keep), ...stageOf(o.compute, "the compute stage", keep)], fault: null };
  };
  const makePipeline = (d, o, rowOf, Type, kind, op) => {
    const keep = { keep: new Set(), d, recorder: {} };
    const { row, fault } = rowOf(d, o, keep);
    const pipeline = born(Type, kind, d, labelOf(o), {});
    if (fault ?? keep.recorder.fault) return spoil(pipeline, fault ?? keep.recorder.fault);
    mark(d, true);
    emit(d, [op, pipeline[S].id, pipeline.label, ...row]);
    return pipeline;
  };
  const popScope = (d) => {
    const token = nextToken++;
    let found = [0, ""];
    popping.set(token, (type, text) => { found = [type, text]; });
    emit(d, [OP.pop, token]);
    return { get: () => found, token };
  };
  const makeLater = (d, make) => {
    emit(d, [OP.push, FILTER.validation]);
    emit(d, [OP.push, FILTER.internal]);
    let pipeline;
    try { pipeline = make(); } finally {
      const internal = popScope(d), validation = popScope(d);
      sync();
      for (const [scope, reason] of [[internal, "internal"], [validation, "validation"]]) {
        const [type, text] = scope.get();
        popping.delete(scope.token);
        if (type) throw new GPUPipelineError(reasonOf(text), { reason });
      }
    }
    return pipeline;
  };
  const entryOf = (d, e) => {
    const visibility = whole(e.visibility, "visibility");
    const head = [whole(e.binding, "the binding"), visibility];
    if (visibility > 7) throw new TypeError("visibility is not valid");
    const kinds = ["buffer", "sampler", "texture", "storageTexture", "externalTexture"].filter((name) => e[name] !== undefined);
    if (kinds.length !== 1) return null;
    const v = e[kinds[0]];
    switch (kinds[0]) {
      case "buffer": return [...head, 0, pick(BUFFER_TYPE, v.type, "a buffer type", "uniform"), v.hasDynamicOffset ? 1 : 0, wholeOr(v.minBindingSize, "minBindingSize", 0, SAFE)];
      case "sampler": return [...head, 1, pick(SAMPLER_TYPE, v.type, "a sampler type", "filtering")];
      case "texture": return [...head, 2, pick(SAMPLE_TYPE, v.sampleType, "sampleType", "float"), pick(VIEW, v.viewDimension, "viewDimension", "2d"), v.multisampled ? 1 : 0];
      case "storageTexture": return [...head, 3, pick(ACCESS, v.access, "access", "write-only"), formatOf(d, v.format), pick(VIEW, v.viewDimension, "viewDimension", "2d")];
      default: throw bf.unsupported("GPUExternalTexture");
    }
  };

  const GPUDevice = shape(class GPUDevice extends EventTarget {
    constructor(key) { super(); if (key !== KEY) throw new TypeError("Illegal constructor"); }
    get lost() { return this[S].lost; }
    destroy() {
      const { d } = this[S];
      if (d.gone) return;
      emit(d, [OP.destroy, d.id]);
      flush();
      d.lose("destroyed", "Device was destroyed.");
    }
    createBuffer(descriptor) {
      const { d } = this[S];
      const o = dictionary(descriptor, "createBuffer()");
      const size = whole(o.size, "the size", SAFE), usage = whole(o.usage, "the usage"), mapped = Boolean(o.mappedAtCreation);
      if (mapped && size % 4 !== 0) throw new RangeError("createBuffer(): a buffer with mappedAtCreation needs a size that is a multiple of 4");
      if (mapped && size > d.limits.maxBufferSize) throw new RangeError("createBuffer(): the buffer is too large");
      reserve(size);
      const buffer = born(GPUBuffer, KIND.buffer, d, labelOf(o), { state: mapped ? "mapped" : "unmapped", mapped: mapped ? { from: 0, count: size, data: null, writes: true, ranges: [] } : null, turn: null, shadow: null, destroyed: false });
      buffer.size = size;
      buffer.usage = usage;
      if (usage === 0 || usage > 1023) return spoil(buffer, "createBuffer(): the usage is not valid");
      if ((usage & 1 && usage & ~9) || (usage & 2 && usage & ~6)) return spoil(buffer, "createBuffer(): MAP_READ goes only with COPY_DST, and MAP_WRITE only with COPY_SRC");
      mark(d);
      emit(d, [OP.buffer, buffer[S].id, buffer.label, usage & 2 ? 12 : mapped ? usage | 8 : usage, size]);
      return buffer;
    }
    createTexture(descriptor) {
      const { d } = this[S];
      const o = dictionary(descriptor, "createTexture()");
      const [width, height, depthOrArrayLayers] = extent(o.size);
      const dimension = pick(DIMENSION, o.dimension, "dimension", "2d");
      const format = formatOf(d, o.format);
      const formats = o.viewFormats === undefined ? [] : listOf(o.viewFormats, "viewFormats").map((each) => formatOf(d, each));
      const mips = wholeOr(o.mipLevelCount, "mipLevelCount", 1), samples = wholeOr(o.sampleCount, "sampleCount", 1), usage = whole(o.usage, "the usage");
      reserve(width * height * depthOrArrayLayers * samples * 4);
      const texture = born(GPUTexture, KIND.texture, d, labelOf(o), { destroyed: false });
      Object.assign(texture, { width, height, depthOrArrayLayers, mipLevelCount: mips, sampleCount: samples, dimension: String(o.dimension ?? "2d"), format: String(o.format), usage });
      if (usage === 0 || usage > 63) return spoil(texture, "createTexture(): the usage is not valid");
      mark(d);
      emit(d, [OP.texture, texture[S].id, texture.label, usage & 31, dimension, width, height, depthOrArrayLayers, format, mips, samples, formats.length, ...formats]);
      return texture;
    }
    createSampler(descriptor) {
      const { d } = this[S];
      const o = descriptor ?? {};
      const row = [pick(ADDRESS, o.addressModeU, "addressModeU", "clamp-to-edge"), pick(ADDRESS, o.addressModeV, "addressModeV", "clamp-to-edge"), pick(ADDRESS, o.addressModeW, "addressModeW", "clamp-to-edge"),
        pick(FILTERS, o.magFilter, "magFilter", "nearest"), pick(FILTERS, o.minFilter, "minFilter", "nearest"), pick(FILTERS, o.mipmapFilter, "mipmapFilter", "nearest"),
        real(o.lodMinClamp ?? 0, "lodMinClamp"), real(o.lodMaxClamp ?? 32, "lodMaxClamp"), o.compare === undefined ? 0 : pick(COMPARE, o.compare, "compare"), Math.min(Math.max(Math.round(Number(o.maxAnisotropy ?? 1)) || 0, 0), 16)];
      const sampler = born(GPUSampler, KIND.sampler, d, labelOf(o), {});
      if (row[9] < 1) return spoil(sampler, "createSampler(): maxAnisotropy must be 1 or more");
      mark(d);
      emit(d, [OP.sampler, sampler[S].id, sampler.label, ...row]);
      return sampler;
    }
    createShaderModule(descriptor) {
      const { d } = this[S];
      const code = String(dictionary(descriptor, "createShaderModule()").code);
      const module = born(GPUShaderModule, KIND.shader, d, labelOf(descriptor), { log: null });
      mark(d, true);
      shaders.set(module[S].id, readShaderLog(module[S], code));
      emit(d, [OP.shader, module[S].id, module.label, code]);
      return module;
    }
    createBindGroupLayout(descriptor) {
      const { d } = this[S];
      const rows = listOf(dictionary(descriptor, "createBindGroupLayout()").entries, "entries").map((each) => entryOf(d, each));
      const layout = born(GPUBindGroupLayout, KIND.groupLayout, d, labelOf(descriptor), {});
      if (rows.includes(null)) return spoil(layout, "createBindGroupLayout(): each entry needs one of buffer, sampler, texture and storageTexture");
      mark(d);
      emit(d, [OP.groupLayout, layout[S].id, layout.label, rows.length, ...rows.flat()]);
      return layout;
    }
    createPipelineLayout(descriptor) {
      const { d } = this[S];
      const keep = { keep: new Set(), d, recorder: {} };
      const all = listOf(dictionary(descriptor, "createPipelineLayout()").bindGroupLayouts, "bindGroupLayouts").map((each) => used(keep, each ?? this.createBindGroupLayout({ entries: [] }), KIND.groupLayout));
      const layout = born(GPUPipelineLayout, KIND.pipelineLayout, d, labelOf(descriptor), {});
      mark(d);
      emit(d, [OP.pipelineLayout, layout[S].id, layout.label, all.length, ...all]);
      return layout;
    }
    createBindGroup(descriptor) {
      const { d } = this[S];
      const o = dictionary(descriptor, "createBindGroup()");
      const keep = { keep: new Set(), d, recorder: {} };
      const from = used(keep, o.layout, KIND.groupLayout);
      const entries = listOf(o.entries, "entries").map((e) => {
        const binding = whole(e.binding, "the binding");
        const v = viewOf(e.resource);
        const kind = kindOf(v);
        if (kind === KIND.sampler || kind === KIND.view) return [binding, used(keep, v, kind), 0, -1];
        if (kind === KIND.buffer) return [binding, used(keep, v, kind), 0, -1];
        return [binding, used(keep, dictionary(v, "a binding").buffer, KIND.buffer), wholeOr(v.offset, "the offset", 0, SAFE), restOf(v.size, "the size")];
      });
      const group = born(GPUBindGroup, KIND.group, d, labelOf(o), {});
      mark(d);
      emit(d, [OP.group, group[S].id, group.label, from, entries.length, ...entries.flat()]);
      return group;
    }
    createComputePipeline(descriptor) { return makePipeline(this[S].d, descriptor, computeRow, GPUComputePipeline, KIND.computePipeline, OP.computePipeline); }
    createRenderPipeline(descriptor) { return makePipeline(this[S].d, descriptor, renderRow, GPURenderPipeline, KIND.renderPipeline, OP.renderPipeline); }
    async createComputePipelineAsync(descriptor) { return makeLater(this[S].d, () => this.createComputePipeline(descriptor)); }
    async createRenderPipelineAsync(descriptor) { return makeLater(this[S].d, () => this.createRenderPipeline(descriptor)); }
    createQuerySet(descriptor) {
      const { d } = this[S];
      const type = String(dictionary(descriptor, "createQuerySet()").type), count = whole(descriptor.count, "the count");
      if (type === "timestamp") throw new TypeError('createQuerySet(): the type "timestamp" needs the feature "timestamp-query"');
      if (type !== "occlusion") throw new TypeError(`"${type}" is not a value for a query type`);
      const queries = born(GPUQuerySet, KIND.queries, d, labelOf(descriptor), {});
      queries.type = type;
      queries.count = count;
      if (count > 4096) return spoil(queries, "createQuerySet(): the limit is 4096 queries");
      mark(d);
      emit(d, [OP.queries, queries[S].id, queries.label, count]);
      return queries;
    }
    createCommandEncoder(descriptor) {
      const { d } = this[S];
      const encoder = new GPUCommandEncoder(KEY);
      encoder.label = labelOf(descriptor);
      const r = { isEncoder: true, d, list: [], keep: new Set(), fault: null, busy: false, ended: false, groups: 0 };
      r.recorder = r;
      Object.defineProperty(encoder, S, { value: r });
      return encoder;
    }
    createRenderBundleEncoder(descriptor) {
      const { d } = this[S];
      const o = dictionary(descriptor, "createRenderBundleEncoder()");
      for (const each of listOf(o.colorFormats, "colorFormats")) if (each !== null && each !== undefined) formatOf(d, each);
      if (o.depthStencilFormat !== undefined) formatOf(d, o.depthStencilFormat);
      const encoder = new GPURenderBundleEncoder(KEY);
      encoder.label = labelOf(o);
      Object.defineProperty(encoder, S, { value: { kind: 0, d, list: [], keep: new Set(), recorder: {}, open: true, groups: 0 } });
      return encoder;
    }
    importExternalTexture() { throw bf.unsupported("GPUDevice.importExternalTexture"); }
    pushErrorScope(filter) {
      const { d } = this[S];
      if (!Object.hasOwn(FILTER, filter)) throw new TypeError(`"${filter}" is not a value for an error filter`);
      d.scopes++;
      emit(d, [OP.push, FILTER[filter]]);
    }
    popErrorScope() {
      const { d } = this[S];
      if (d.gone || crashed) return Promise.resolve(null);
      if (d.scopes === 0) return Promise.reject(failure("OperationError", "popErrorScope(): no error scope is open"));
      d.scopes--;
      const scope = popScope(d);
      sync();
      const [type, text] = scope.get();
      return Promise.resolve(type ? errorOf(type, text) : null);
    }
  });

  const openDevice = (adapter, o) => {
    const limits = { ...DEFAULT_LIMITS };
    const wanted = o.requiredFeatures === undefined ? [] : listOf(o.requiredFeatures, "requiredFeatures").map(String);
    for (const name of wanted) if (!adapter.features.has(name)) throw new TypeError(`requestDevice(): the feature "${name}" is not available`);
    for (const [name, value] of Object.entries(o.requiredLimits ?? {})) {
      if (value === undefined) continue;
      if (!Object.hasOwn(DEFAULT_LIMITS, name)) throw failure("OperationError", `requestDevice(): the limit "${name}" is not known`);
      const n = whole(value, `the limit ${name}`, SAFE);
      const smaller = name.startsWith("min");
      if (smaller ? n < adapter.limits[name] : n > adapter.limits[name]) throw failure("OperationError", `requestDevice(): the limit ${name} can be ${adapter.limits[name]} here, not ${n}`);
      limits[name] = smaller ? Math.min(limits[name], n) : Math.max(limits[name], n);
    }
    for (const name of Object.keys(limits)) if (!name.startsWith("min")) limits[name] = Math.min(limits[name], adapter.limits[name]);
    if (devices.size >= MOST_DEVICES) throw failure("OperationError", `requestDevice(): a film can have ${MOST_DEVICES} devices`);
    const token = native.token();
    const device = new GPUDevice(KEY);
    let tell;
    const d = {
      id: token.id, token, device, gone: false, scopes: 0, limits,
      features: new GPUSupportedFeatures(["core-features-and-limits", ...wanted]),
      lost: new Promise((done) => { tell = done; }),
      lose(reason, message) {
        if (d.gone) return;
        d.gone = true;
        tell(filled(GPUDeviceLostInfo, { reason, message }));
      },
    };
    Object.defineProperty(device, S, { value: { kind: KIND.device, d, get lost() { return d.lost; } } });
    const queue = new GPUQueue(KEY);
    queue.label = labelOf(o.defaultQueue);
    Object.defineProperty(queue, S, { value: { d } });
    Object.assign(device, { label: labelOf(o), features: d.features, limits: filled(GPUSupportedLimits, { ...limits, maxStorageBuffersInVertexStage: limits.maxStorageBuffersPerShaderStage, maxStorageBuffersInFragmentStage: limits.maxStorageBuffersPerShaderStage, maxStorageTexturesInVertexStage: limits.maxStorageTexturesPerShaderStage, maxStorageTexturesInFragmentStage: limits.maxStorageTexturesPerShaderStage }), queue, adapterInfo: adapter.info, onuncapturederror: null });
    devices.set(d.id, d);
    stream.push([OP.device, d.id, ...Object.keys(DEFAULT_LIMITS).map((name) => limits[name]), wanted.length, ...wanted]);
    answer = null;
    sync();
    current = null;
    if (crashed) return device;
    if (answer?.kind !== EVENT.device || !answer.good) {
      devices.delete(d.id);
      throw failure("OperationError", `requestDevice(): ${answer?.text || "the GPU gave no device"}`);
    }
    return device;
  };
  const GPUAdapter = shape(class GPUAdapter extends Made {
    async requestDevice(descriptor) {
      if (crashed) throw failure("OperationError", "requestDevice(): WebGPU stopped");
      return openDevice(this, descriptor ?? {});
    }
  });

  const adapters = new Map();
  const startAdapter = (forced) => {
    try { answer = null; take(native.start(forced)); } catch (error) {
      bf.report("error", /^WebGPU needs/.test(error.message) ? "webgpu-missing" : "webgpu-error", error.message);
      return null;
    }
    started = true;
    if (crashed) return null;
    if (!answer?.good) {
      bf.report("error", "webgpu-error", "WebGPU could not start: the computer has no graphics for it. It needs Direct3D 12 on Windows, Vulkan on Linux or Metal on macOS");
      return null;
    }
    const [, features, limits] = answer.text.split("\x1f");
    const isSlow = answer.flag !== 0;
    if (isSlow && !forced && !slowShown) {
      slowShown = true;
      bf.report("warning", "webgpu-slow", "No GPU is available for WebGPU, so the processor draws it. This is slower");
    }
    const words = limits.trim().split(" ");
    const known = Object.fromEntries(Object.keys(DEFAULT_LIMITS).map((name) => [name, Number(words[words.indexOf(name) + 1])]));
    return { features: features.split(" "), limits: known, isSlow };
  };
  const GPU = shape(class GPU extends Made {
    async requestAdapter(options = {}) {
      const forced = Boolean(options?.forceFallbackAdapter);
      const preference = options?.powerPreference;
      if (preference !== undefined && preference !== "low-power" && preference !== "high-performance") throw new TypeError(`"${preference}" is not a value for powerPreference`);
      if (options?.featureLevel !== undefined && options.featureLevel !== "core" && options.featureLevel !== "compatibility") return null;
      if (crashed) return null;
      if (!adapters.has(forced)) {
        adapters.clear();
        const found = startAdapter(forced);
        if (!found) return null;
        adapters.set(forced, found);
      }
      const { features, limits, isSlow } = adapters.get(forced);
      const info = filled(GPUAdapterInfo, { vendor: "", architecture: "", device: "", description: "", subgroupMinSize: 4, subgroupMaxSize: 128, isFallbackAdapter: isSlow });
      return filled(GPUAdapter, { features: new GPUSupportedFeatures(features), limits: filled(GPUSupportedLimits, { ...limits, maxStorageBuffersInVertexStage: limits.maxStorageBuffersPerShaderStage, maxStorageBuffersInFragmentStage: limits.maxStorageBuffersPerShaderStage, maxStorageTexturesInVertexStage: limits.maxStorageTexturesPerShaderStage, maxStorageTexturesInFragmentStage: limits.maxStorageTexturesPerShaderStage }), info, isFallbackAdapter: isSlow });
    }
    getPreferredCanvasFormat() { return "bgra8unorm"; }
  });

  const contexts = [];
  const GPUCanvasContext = shape(class GPUCanvasContext extends Made {
    configure(configuration) {
      const c = this[S];
      const o = dictionary(configuration, "configure()");
      const { d } = partOf(o.device, KIND.device);
      const format = String(o.format), usage = wholeOr(o.usage, "the usage", 16), alphaMode = String(o.alphaMode ?? "opaque");
      if (!CANVAS_FORMATS.has(format)) throw new TypeError(`a canvas cannot have the format "${o.format}"`);
      if (alphaMode !== "opaque" && alphaMode !== "premultiplied") throw new TypeError(`"${alphaMode}" is not a value for alphaMode`);
      const viewFormats = o.viewFormats === undefined ? [] : listOf(o.viewFormats, "viewFormats").map((each) => { formatOf(d, each); return String(each); });
      if (o.colorSpace !== undefined && o.colorSpace !== "srgb") bf.report("warning", "canvas-value", `A WebGPU canvas has only the colorSpace "srgb" here, not "${o.colorSpace}"`);
      c.drop();
      c.settings = { device: o.device, format, usage, alphaMode, viewFormats, colorSpace: "srgb", toneMapping: { mode: String(o.toneMapping?.mode ?? "standard") } };
      c.d = d;
    }
    unconfigure() {
      const c = this[S];
      c.drop();
      c.settings = null;
    }
    getConfiguration() {
      const { settings } = this[S];
      return settings && { ...settings, viewFormats: [...settings.viewFormats], toneMapping: { ...settings.toneMapping } };
    }
    getCurrentTexture() {
      const c = this[S];
      const s = c.settings;
      if (!s) throw failure("InvalidStateError", "getCurrentTexture(): call configure() first");
      if (c.texture && !c.isOld) return c.texture;
      const { width, height } = this.canvas;
      native.canvas(this.canvas._id, 0, width, height, s.alphaMode === "opaque");
      c.texture?.destroy();
      c.texture = s.device.createTexture({ label: "canvas", size: [width, height], format: s.format, usage: s.usage | 1, viewFormats: s.viewFormats });
      c.texture.usage = s.usage;
      c.isOld = false;
      native.canvas(this.canvas._id, c.texture[S].id, width, height, s.alphaMode === "opaque");
      return c.texture;
    }
    bfPixels() {
      const c = this[S];
      const { width, height } = this.canvas;
      flush();
      return native.pixels(c.texture && !crashed ? c.texture[S].id : 0, width, height, c.settings?.alphaMode === "opaque");
    }
    bfResize() { this[S].drop(); }
  });
  for (const name of ["bfPixels", "bfResize"]) Object.defineProperty(GPUCanvasContext.prototype, name, { enumerable: false });
  bf.contextGpu = (canvas) => {
    const context = new GPUCanvasContext(KEY);
    Object.defineProperty(context, "canvas", { value: canvas, enumerable: true });
    const c = {
      texture: null, settings: null, isOld: false, d: null,
      drop() {
        if (!c.texture) return;
        const { width, height } = canvas;
        c.texture.destroy();
        c.texture = null;
        if (width > 0 && height > 0 && width <= 8192 && height <= 8192) native.canvas(canvas._id, 0, width, height, false);
      },
    };
    Object.defineProperty(context, S, { value: c });
    contexts.push(c);
    return context;
  };
  bf.hasGpuCanvas = () => contexts.length > 0 || devices.size > 0;
  const present = bf.presentCanvases;
  bf.presentCanvases = () => {
    present();
    for (const c of contexts) c.isOld = true;
  };

  const tellErrors = () => {
    for (const { type, d, text, stack } of uncaptured.splice(0)) {
      const event = new GPUUncapturedErrorEvent("uncapturederror", { error: errorOf(type, text) });
      if (d && !d.device.dispatchEvent(event)) continue;
      if (/In wgpuDeviceCreateShaderModule/.test(text)) continue;
      bf.report(type === VALIDATION ? "warning" : "error", "webgpu-error", `WebGPU: ${reasonOf(text)}`, stack ?? "");
    }
  };
  const takeReports = bf.takeReports;
  bf.takeReports = () => {
    if (started) {
      sync();
      tellErrors();
    }
    return takeReports();
  };

  for (const [name, values] of Object.entries(FLAGS)) globalThis[name] = Object.freeze({ ...values });
  for (const [name, type] of Object.entries(names)) Object.defineProperty(globalThis, name, { value: type, writable: true, configurable: true });
  navigator.gpu = filled(GPU, { wgslLanguageFeatures: new WGSLLanguageFeatures(["readonly_and_readwrite_storage_textures", "packed_4x8_integer_dot_product", "pointer_composite_access"]) });
})();
