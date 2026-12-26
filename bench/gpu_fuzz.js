let state = SEED >>> 0;
const next = () => { state = (state + 0x6d2b79f5) >>> 0; let t = state; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
const below = (n) => Math.floor(next() * n);
const one = (list) => list[below(list.length)];
const maybe = (value, chance = 0.5) => (next() < chance ? value : undefined);
const ODD = [0, 1, 2, 3, 4, 7, 8, 15, 16, 255, 256, 257, 1024, 4096, 65535, 65536, 2 ** 31, 2 ** 32 - 1, 2 ** 32, 2 ** 53 - 1, 2 ** 53, -1, 0.5, NaN, Infinity, null, undefined, "5", "x", {}, [], true];
const size = () => (next() < 0.7 ? one([4, 8, 16, 64, 256, 512, 1024, 4096]) : one(ODD));
const small = () => (next() < 0.8 ? below(5) : one(ODD));
const side = () => (next() < 0.8 ? one([1, 2, 4, 16, 64]) : one(ODD));
const FORMATS = "r8unorm r8uint r16float rg8unorm r32float r32uint rgba8unorm rgba8unorm-srgb bgra8unorm rgba8uint rgba16float rgba32float rgba32uint rgb10a2unorm rg11b10ufloat rgb9e5ufloat depth16unorm depth24plus depth24plus-stencil8 depth32float depth32float-stencil8 stencil8 bc1-rgba-unorm bc7-rgba-unorm astc-4x4-unorm etc2-rgb8unorm r16unorm nope".split(" ");
const format = () => one(FORMATS);
const plain = () => (next() < 0.7 ? one(["rgba8unorm", "bgra8unorm", "rgba16float"]) : format());
const CODES = [
  "@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return vec4f(f32(i), 0, 0, 1); } @fragment fn fs() -> @location(0) vec4f { return vec4f(1); } @compute @workgroup_size(1) fn cs() {}",
  "@group(0) @binding(0) var<storage, read_write> a: array<u32>; @group(0) @binding(1) var<uniform> u: vec4f; override k: u32 = 4; @compute @workgroup_size(k) fn cs(@builtin(global_invocation_id) g: vec3u) { a[g.x * 9999u] = u32(u.x) + a[g.y]; }",
  "@group(0) @binding(0) var t: texture_2d<f32>; @group(0) @binding(1) var s: sampler; struct V { @builtin(position) p: vec4f, @location(0) u: vec2f } @vertex fn vs(@location(0) p: vec2f) -> V { return V(vec4f(p, 0.5, 1), p); } @fragment fn fs(v: V) -> @location(0) vec4f { return textureSample(t, s, v.u); }",
  "var<workgroup> w: array<u32, 64>; @group(1) @binding(3) var o: texture_storage_2d<rgba8unorm, write>; @compute @workgroup_size(8, 8) fn cs(@builtin(global_invocation_id) g: vec3u) { w[g.x] = g.y; textureStore(o, g.xy * 77u, vec4f(f32(w[g.y]))); }",
  "fn broken( {", "", "\ud800", "@compute @workgroup_size(0) fn cs() {}", "@compute @workgroup_size(4294967295, 9, 9) fn cs() {}", "@fragment fn fs() -> @location(99) vec4f { return vec4f(1.0/0.0); }",
  "struct A { a: A } var<private> x: A;", "const x = 1 / 0; @compute @workgroup_size(1) fn cs() { var y = x; }", "enable f16; fn a() {}", "requires nope;", "fn f() -> u32 { return f(); } @compute @workgroup_size(1) fn cs() { _ = f(); }",
  "fn a(x: i32) -> i32 { return " + "(".repeat(below(3000)) + "x" + ")".repeat(3000) + "; }", "alias T = array<array<f32, 65536>, 65536>; var<private> t: T; @compute @workgroup_size(1) fn cs() { t[0][0] = 1; }",
  "@vertex fn vs() -> @builtin(position) vec4f { return vec4f(0); } @fragment fn fs(@builtin(position) p: vec4f) -> @builtin(frag_depth) f32 { return p.x; }",
];
const adapter = await navigator.gpu.requestAdapter();
const made = { buffer: [], texture: [], view: [], sampler: [], shader: [], groupLayout: [], pipelineLayout: [], group: [], compute: [], render: [], queries: [], commands: [], bundle: [] };
const all = () => Object.values(made).flat();
const some = (kind) => (next() < 0.93 && made[kind].length ? one(made[kind]) : one([undefined, null, {}, ...all().slice(0, 3)]));
const keep = (kind, value) => { if (made[kind].length > 12) made[kind].splice(below(12), 1); made[kind].push(value); return value; };
const devices = [await adapter.requestDevice(), await adapter.requestDevice({ requiredFeatures: [...adapter.features], requiredLimits: { maxBufferSize: adapter.limits.maxBufferSize } })];
for (const d of devices) d.onuncapturederror = (e) => e.preventDefault();
const dev = () => (next() < 0.95 ? devices[0] : devices[1]);
const list = (make, most = 4) => (next() < 0.95 ? Array.from({ length: below(most + 1) }, make) : one([undefined, null, 5]));
const place = () => ({ texture: some("texture"), mipLevel: maybe(small(), 0.3), origin: maybe([small(), small(), small()], 0.3), aspect: maybe(one(["all", "depth-only", "stencil-only"]), 0.2) });
const rows = () => ({ buffer: some("buffer"), offset: maybe(size(), 0.3), bytesPerRow: maybe(one([256, 512, 0, 4]), 0.9), rowsPerImage: maybe(small(), 0.3) });
const area = () => [side(), side(), one([1, 1, 1, 2, 0])];
const stage = (extra) => ({ module: some("shader"), entryPoint: maybe(one(["vs", "fs", "cs", "", "no"]), 0.3), constants: maybe({ k: small() }, 0.2), ...extra });
const color = () => maybe([next(), 0, 9, 1], 0.7);
const pipelineLayout = () => (next() < 0.7 ? "auto" : some("pipelineLayout"));
const draws = (p) => [
  () => p.setBindGroup(small(), some("group"), maybe([size()], 0.2)), () => p.setPipeline(some(p.draw ? "render" : "compute")), () => p.pushDebugGroup("a"), () => p.popDebugGroup(),
  ...(p.draw ? [
    () => p.setVertexBuffer(small(), some("buffer"), maybe(size(), 0.3), maybe(size(), 0.3)), () => p.setIndexBuffer(some("buffer"), one(["uint16", "uint32"]), maybe(size(), 0.3), maybe(size(), 0.3)),
    () => p.draw(small(), maybe(small()), maybe(small()), maybe(small())), () => p.drawIndexed(small(), small(), small(), small(), small()), () => p.drawIndirect(some("buffer"), size()), () => p.drawIndexedIndirect(some("buffer"), size()),
    () => p.setViewport?.(small(), 0, side(), side(), 0, 1), () => p.setScissorRect?.(small(), 0, side(), side()), () => p.setBlendConstant?.(color()), () => p.setStencilReference?.(small()),
    () => p.beginOcclusionQuery?.(small()), () => p.endOcclusionQuery?.(), () => p.executeBundles?.(list(() => some("bundle"))),
  ] : [() => p.dispatchWorkgroups(small(), maybe(small()), maybe(small())), () => p.dispatchWorkgroupsIndirect(some("buffer"), size())]),
];
const attempt = (run) => { try { return run(); } catch { return undefined; } };
const fill = (p) => { for (let i = below(9); i > 0; i--) attempt(one(draws(p))); };
const encode = (d) => {
  const e = d.createCommandEncoder();
  for (let i = below(5) + 1; i > 0; i--) attempt(one([
    () => {
      const p = e.beginRenderPass({
        colorAttachments: list(() => maybe({ view: some("view"), depthSlice: maybe(small(), 0.1), resolveTarget: maybe(some("view"), 0.1), loadOp: one(["load", "clear"]), storeOp: one(["store", "discard"]), clearValue: color() }, 0.9), 2),
        depthStencilAttachment: maybe({ view: some("view"), depthLoadOp: maybe(one(["load", "clear"])), depthStoreOp: maybe("store"), depthClearValue: maybe(next()), depthReadOnly: maybe(true, 0.2), stencilLoadOp: maybe("clear", 0.3), stencilStoreOp: maybe("store", 0.3), stencilClearValue: maybe(small(), 0.3) }, 0.3),
        occlusionQuerySet: maybe(some("queries"), 0.2),
      });
      fill(p);
      if (next() < 0.95) p.end();
    },
    () => { const p = e.beginComputePass(); fill(p); if (next() < 0.95) p.end(); },
    () => e.copyBufferToBuffer(some("buffer"), size(), some("buffer"), size(), size()), () => e.copyBufferToBuffer(some("buffer"), some("buffer"), maybe(size())),
    () => e.copyBufferToTexture(rows(), place(), area()), () => e.copyTextureToBuffer(place(), rows(), area()), () => e.copyTextureToTexture(place(), place(), area()),
    () => e.clearBuffer(some("buffer"), maybe(size()), maybe(size())), () => e.resolveQuerySet(some("queries"), small(), small(), some("buffer"), size()),
  ]));
  return keep("commands", e.finish());
};
const blend = () => maybe({ color: { operation: maybe(one(["add", "min", "max"])), srcFactor: maybe(one(["one", "src1", "constant", "dst-alpha"])), dstFactor: maybe("zero") }, alpha: {} }, 0.4);
const steps = [
  (d) => keep("buffer", d.createBuffer({ size: size(), usage: next() < 0.8 ? one([8 | 128 | 4, 8 | 64, 8 | 32 | 16 | 256, 1 | 8, 2 | 4, 512 | 4]) : below(1100), mappedAtCreation: next() < 0.2 })),
  (d) => keep("texture", d.createTexture({ size: [side(), side(), one([1, 1, 6, 0])], format: plain(), usage: next() < 0.8 ? one([31, 23, 20, 16]) : below(70), mipLevelCount: maybe(small(), 0.3), sampleCount: maybe(one([1, 4, 3, 0]), 0.3), dimension: maybe(one(["1d", "2d", "3d"]), 0.2), viewFormats: maybe([format()], 0.1) })),
  () => keep("view", some("texture").createView(maybe({ format: maybe(format(), 0.2), dimension: maybe(one(["1d", "2d", "2d-array", "cube", "cube-array", "3d"]), 0.3), baseMipLevel: maybe(small(), 0.2), mipLevelCount: maybe(small(), 0.2), baseArrayLayer: maybe(small(), 0.2), arrayLayerCount: maybe(small(), 0.2), aspect: maybe(one(["all", "depth-only", "stencil-only"]), 0.2), usage: maybe(below(32), 0.1) }))),
  (d) => keep("sampler", d.createSampler(maybe({ magFilter: maybe("linear"), minFilter: maybe("linear"), mipmapFilter: maybe("linear"), maxAnisotropy: maybe(small()), compare: maybe("less", 0.2), lodMinClamp: maybe(small()), lodMaxClamp: maybe(small()) }))),
  (d) => keep("shader", d.createShaderModule({ code: one(CODES), label: maybe("a\0b") })),
  (d) => keep("groupLayout", d.createBindGroupLayout({ entries: list(() => ({ binding: small(), visibility: one([1, 2, 3, 4, 7, 0, 8]), ...one([{ buffer: { type: maybe(one(["uniform", "storage", "read-only-storage"])), hasDynamicOffset: maybe(true, 0.2), minBindingSize: maybe(size(), 0.2) } }, { sampler: { type: maybe(one(["filtering", "comparison"])) } }, { texture: { sampleType: maybe(one(["float", "depth", "uint"])), viewDimension: maybe(one(["2d", "3d", "cube"])), multisampled: maybe(true, 0.2) } }, { storageTexture: { format: format(), access: maybe(one(["write-only", "read-write"])), viewDimension: maybe(one(["2d", "cube"]), 0.3) } }, {}]) })) })),
  (d) => keep("pipelineLayout", d.createPipelineLayout({ bindGroupLayouts: list(() => some("groupLayout")) })),
  (d) => keep("group", d.createBindGroup({ layout: some("groupLayout"), entries: list(() => ({ binding: small(), resource: one([() => some("sampler"), () => some("view"), () => some("texture"), () => ({ buffer: some("buffer"), offset: maybe(size(), 0.3), size: maybe(size(), 0.4) }), () => some("buffer")])() })) })),
  (d) => keep("compute", d.createComputePipeline({ layout: pipelineLayout(), compute: stage() })),
  (d) => keep("render", d.createRenderPipeline({
    layout: pipelineLayout(), vertex: stage({ buffers: maybe(list(() => maybe({ arrayStride: size(), stepMode: maybe(one(["vertex", "instance"])), attributes: list(() => ({ format: one(["float32", "float32x2", "unorm8x4", "uint32"]), offset: small(), shaderLocation: small() }), 2) }, 0.9), 2)) }),
    fragment: maybe(stage({ targets: list(() => maybe({ format: plain(), writeMask: maybe(below(18)), blend: blend() }, 0.9), 2) }), 0.8),
    primitive: maybe({ topology: one(["triangle-list", "triangle-strip", "point-list", "line-strip"]), stripIndexFormat: maybe("uint16", 0.3), cullMode: maybe("back"), unclippedDepth: maybe(true, 0.2) }),
    depthStencil: maybe({ format: one(["depth24plus", "depth24plus-stencil8", "stencil8", "depth32float", "rgba8unorm"]), depthWriteEnabled: maybe(next() < 0.5, 0.9), depthCompare: maybe("less", 0.9), stencilFront: maybe({ compare: "equal", passOp: "invert" }, 0.3), depthBias: maybe(small(), 0.2) }, 0.4),
    multisample: maybe({ count: one([1, 4, 0, 3]), mask: maybe(small()), alphaToCoverageEnabled: maybe(true, 0.3) }, 0.3),
  })),
  () => keep("groupLayout", some(one(["render", "compute"])).getBindGroupLayout(small())),
  (d) => keep("queries", d.createQuerySet({ type: one(["occlusion", "timestamp"]), count: small() })),
  (d) => encode(d), (d) => encode(d), (d) => encode(d),
  (d) => d.queue.submit(list(() => some("commands"), 2)), (d) => d.queue.submit([encode(d)]), (d) => d.queue.submit([encode(d)]),
  (d) => d.queue.writeBuffer(some("buffer"), size(), new Uint8Array(1024), maybe(size(), 0.2), maybe(size(), 0.4)),
  (d) => d.queue.writeTexture(place(), new Uint8Array(65536), { offset: maybe(size(), 0.2), bytesPerRow: maybe(size()), rowsPerImage: maybe(small()) }, area()),
  (d) => d.queue.copyExternalImageToTexture({ source: new ImageData(8, 8), origin: maybe([small(), small()]), flipY: maybe(true) }, { ...place(), premultipliedAlpha: maybe(true) }, area()),
  () => some("buffer").mapAsync(one([1, 2, 3, 0]), maybe(size(), 0.3), maybe(size(), 0.3)).catch(() => {}),
  () => some("buffer").getMappedRange(maybe(size(), 0.3), maybe(size(), 0.3)), () => some("buffer").unmap(),
  () => { if (next() < 0.3) one([some("buffer"), some("texture"), some("queries")]).destroy(); },
  (d) => d.pushErrorScope(one(["validation", "out-of-memory", "internal"])), (d) => d.popErrorScope().catch(() => {}),
  (d) => {
    const b = d.createRenderBundleEncoder({ colorFormats: list(plain, 2), depthStencilFormat: maybe("depth24plus", 0.2), sampleCount: maybe(4, 0.2) });
    fill(b);
    keep("bundle", b.finish());
  },
  (d) => d.createRenderPipelineAsync({ layout: "auto", vertex: stage(), fragment: stage({ targets: [{ format: "rgba8unorm" }] }) }).catch(() => {}),
];
const context = document.getElementById("c").getContext("webgpu");
context.configure({ device: devices[0], format: "bgra8unorm" });
for (let i = 0; i < 400; i++) {
  attempt(() => { keep("view", keep("texture", context.getCurrentTexture()).createView()); });
  attempt(() => one(steps)(dev()));
  if (i % 20 === 0) await null;
}
const answer = await devices[0].createBuffer({ size: 4, usage: 1, mappedAtCreation: true });
answer.unmap();
await answer.mapAsync(1);
if (next() < 0.1) devices[0].destroy();
console.warn("done " + answer.getMappedRange().byteLength);
