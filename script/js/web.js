(() => {
  const bf = globalThis.__bf;
  const { Array, ArrayBuffer, Date, Error, JSON, Map, Math, Number, Object, Promise, RegExp, Set, String, Symbol, TypeError, Uint8Array, WeakMap, decodeURIComponent, encodeURIComponent } = globalThis;
  globalThis.window = globalThis.self = globalThis.top = globalThis.parent = globalThis;
  Error.stackTraceLimit = 200;
  const reports = [];
  bf.filmFile = "";
  const PAGE = /^film-page(?:~(\d+))?$/;
  const FRAME = /\(?((?:https?:\/\/)?[^\s()]+?):(\d+)(?::\d+)?\)?$/;
  bf.where = (stack) => {
    let first = null;
    for (const row of String(stack ?? "").split("\n")) {
      const m = FRAME.exec(row.trim());
      if (!m || m[1].startsWith("bf:") || m[1] === "native") continue;
      const spot = { file: m[1], line: Number(m[2]) };
      const page = PAGE.exec(spot.file);
      if (page) return { file: bf.filmFile, line: spot.line + Number(page[1] ?? 0) };
      if (!first || (/^https?:/.test(first.file) && !/^https?:/.test(spot.file))) first = spot;
    }
    return first ?? { file: bf.filmFile, line: bf.scriptLine ?? 1 };
  };
  const shown = (v) => {
    if (typeof v === "string") return v;
    if (v instanceof Error) return `${v.name}: ${v.message}`;
    if (typeof v === "object" && v !== null && !v.nodeType) { try { return JSON.stringify(v) ?? String(v); } catch { return String(v); } }
    return String(v);
  };
  const seen = new Set();
  bf.report = (severity, code, message, stack) => {
    const { file, line } = bf.where(stack ?? new Error().stack);
    const clean = message.replace(/[\x1e\x1f]/g, " ").slice(0, 600);
    const key = `${code}|${file}|${line}|${clean.replace(/-?\d+(\.\d+)?/g, "#")}`;
    if (seen.has(key)) return;
    seen.add(key);
    reports.push([severity, code, clean, file, line].join("\x1f"));
  };
  bf.fault = (error) => {
    if (error?.bfReported) return;
    const text = error instanceof Error ? `${error.name}: ${error.message}` : `Uncaught ${shown(error)}`;
    bf.report("error", error?.bfCode ?? "script-error", text, error instanceof Error ? error.stack : "");
  };
  bf.takeReports = () => reports.splice(0).join("\x1e");
  bf.unsupported = (name) => {
    const error = new TypeError(`${name} is not supported`);
    error.name = "NotSupportedError";
    return error;
  };
  const print = (...parts) => bf.report("warning", "console", parts.map(shown).join(" "));
  const quiet = () => {};
  globalThis.console = { log: quiet, info: quiet, debug: quiet, trace: quiet, table: quiet, group: quiet, groupCollapsed: quiet, groupEnd: quiet, time: quiet, timeEnd: quiet, warn: print, error: print, assert(ok, ...parts) { if (!ok) print("Assertion failed:", ...parts); } };

  const listeners = new WeakMap();
  class EventTarget {
    addEventListener(type, run, options) {
      if (!run) return;
      let all = listeners.get(this);
      if (!all) listeners.set(this, (all = new Map()));
      const own = all.get(type) ?? [];
      if (options?.signal?.aborted || own.some((l) => l.run === run)) return;
      all.set(type, [...own, { run, once: options?.once === true }]);
      options?.signal?.addEventListener("abort", () => this.removeEventListener(type, run));
    }
    removeEventListener(type, run) {
      const all = listeners.get(this);
      if (all?.has(type)) all.set(type, all.get(type).filter((l) => l.run !== run));
    }
    dispatchEvent(event) {
      event.target ??= this;
      for (let at = this; at; at = event.bubbles && !event.stopped ? at.parentNode ?? (at === globalThis ? null : at.nodeType === 9 ? globalThis : null) : null) {
        event.currentTarget = at;
        for (const l of listeners.get(at)?.get(event.type) ?? []) {
          if (l.once) EventTarget.prototype.removeEventListener.call(at, event.type, l.run);
          try { typeof l.run === "function" ? l.run.call(at, event) : l.run.handleEvent(event); } catch (e) { bf.fault(e); }
        }
        const handler = at["on" + event.type];
        if (typeof handler === "function") { try { handler.call(at, event); } catch (e) { bf.fault(e); } }
      }
      return !event.defaultPrevented;
    }
  }
  class Event {
    constructor(type, init = {}) { this.type = String(type); this.bubbles = init.bubbles === true; this.cancelable = init.cancelable === true; this.defaultPrevented = false; this.timeStamp = bf.now(); }
    preventDefault() { if (this.cancelable) this.defaultPrevented = true; }
    stopPropagation() { this.stopped = true; }
    stopImmediatePropagation() { this.stopped = true; }
  }
  class CustomEvent extends Event { constructor(type, init = {}) { super(type, init); this.detail = init.detail ?? null; } }
  class ProgressEvent extends Event { constructor(type, init = {}) { super(type, init); this.lengthComputable = init.lengthComputable === true; this.loaded = init.loaded ?? 0; this.total = init.total ?? 0; } }
  Object.assign(globalThis, { EventTarget, Event, CustomEvent, ProgressEvent });
  for (const name of ["addEventListener", "removeEventListener", "dispatchEvent"]) {
    globalThis[name] = (...args) => EventTarget.prototype[name].apply(globalThis, args);
  }
  class MessageEvent extends Event {
    constructor(type, init = {}) { super(type, init); this.data = init.data ?? null; this.origin = init.origin ?? ""; this.source = init.source ?? null; }
  }
  globalThis.MessageEvent = MessageEvent;
  globalThis.postMessage = (message) => {
    const data = structuredClone(message);
    setTimeout(() => globalThis.dispatchEvent(new MessageEvent("message", { data, source: globalThis })), 0);
  };

  const isAbsolute = (url) => /^[a-z][a-z0-9+.-]*:/i.test(url);
  const dots = (path) => {
    const out = [];
    for (const part of path.split("/")) {
      if (part === ".") continue;
      if (part === ".." && out.length && out[out.length - 1] !== ".." && out[out.length - 1] !== "") out.pop(); else out.push(part);
    }
    return out.join("/");
  };
  bf.join = (base, url) => {
    url = String(url);
    if (isAbsolute(url)) return url;
    const remote = /^(https?:)(\/\/[^/]*)(.*)$/i.exec(base);
    if (!remote) return dots(url.startsWith("/") ? url : base.replace(/[^/]*$/, "") + url);
    if (url.startsWith("//")) return remote[1] + url;
    const folder = url.startsWith("/") ? "" : remote[3].replace(/[?#].*$/, "").replace(/[^/]*$/, "") || "/";
    return remote[1] + remote[2] + dots(folder + url);
  };
  const maps = [];
  bf.importMap = (text) => {
    try {
      const map = JSON.parse(text);
      for (const [from, to] of Object.entries(map.imports ?? {})) maps.push([from, String(to)]);
      if (map.scopes) bf.report("error", "unsupported-import-map", "`scopes` in an import map is not supported");
    } catch (e) { bf.report("error", "invalid-import-map", `The import map is not valid JSON: ${e.message}`); }
  };
  const addresses = new Map();
  const moved = (base) => {
    if (!/^(https?:)?\/\//i.test(base)) return base;
    if (!addresses.has(base)) addresses.set(base, bf.ask("address\x1f" + base));
    return addresses.get(base);
  };
  bf.resolve = (base, name) => {
    let best = null;
    for (const [from, to] of maps) {
      if ((from === name || (from.endsWith("/") && name.startsWith(from))) && (!best || from.length > best[0].length)) best = [from, to];
    }
    if (best) return bf.join("", best[1] + name.slice(best[0].length));
    if (!/^(\.{0,2}\/|[a-z][a-z0-9+.-]*:)/i.test(name)) throw new TypeError(`module "${name}" is not in the import map`);
    return bf.join(PAGE.test(base) ? "" : moved(base), name);
  };

  const bytesOf = (part) => part instanceof ArrayBuffer ? new Uint8Array(part) : ArrayBuffer.isView(part) ? new Uint8Array(part.buffer, part.byteOffset, part.byteLength) : part instanceof Blob ? part.bytes : new TextEncoder().encode(String(part));
  class TextDecoder {
    constructor(label = "utf-8") { if (!/^utf-?8$/i.test(label)) throw bf.unsupported(`TextDecoder("${label}")`); }
    decode(input) {
      if (input === undefined) return "";
      const b = bytesOf(input);
      return bf.utf8(b.buffer, b.byteOffset, b.byteLength);
    }
  }
  class TextEncoder {
    encode(text = "") {
      const out = [];
      for (const ch of String(text)) {
        const c = ch.codePointAt(0);
        if (c < 0x80) out.push(c);
        else if (c < 0x800) out.push(0xc0 | (c >> 6), 0x80 | (c & 63));
        else if (c < 0x10000) out.push(0xe0 | (c >> 12), 0x80 | ((c >> 6) & 63), 0x80 | (c & 63));
        else out.push(0xf0 | (c >> 18), 0x80 | ((c >> 12) & 63), 0x80 | ((c >> 6) & 63), 0x80 | (c & 63));
      }
      return Uint8Array.from(out);
    }
  }
  class Blob {
    constructor(parts = [], options = {}) {
      const all = parts.map(bytesOf);
      this.type = options.type ?? "";
      this.bytes = new Uint8Array(all.reduce((n, b) => n + b.length, 0));
      let at = 0;
      for (const b of all) { this.bytes.set(b, at); at += b.length; }
      this.size = this.bytes.length;
    }
    async arrayBuffer() { return this.bytes.buffer.slice(0); }
    async text() { return new TextDecoder().decode(this.bytes); }
  }
  const blobs = new Map();
  let nextBlob = 1;
  class URLSearchParams {
    constructor(text = "") {
      this.pairs = String(text).replace(/^\?/, "").split("&").filter(Boolean).map((part) => {
        const [name, ...rest] = part.split("=");
        return [name, rest.join("=")].map((v) => decodeURIComponent(v.replace(/\+/g, " ")));
      });
    }
    get(name) { return this.pairs.find((p) => p[0] === name)?.[1] ?? null; }
    getAll(name) { return this.pairs.filter((p) => p[0] === name).map((p) => p[1]); }
    has(name) { return this.pairs.some((p) => p[0] === name); }
    set(name, value) { this.pairs = [...this.pairs.filter((p) => p[0] !== name), [name, String(value)]]; }
    append(name, value) { this.pairs.push([name, String(value)]); }
    toString() { return this.pairs.map((p) => p.map(encodeURIComponent).join("=")).join("&"); }
    [Symbol.iterator]() { return this.pairs[Symbol.iterator](); }
  }
  class URL {
    constructor(url, base) {
      this.href = bf.join(base === undefined ? "" : String(base), String(url));
      const m = /^([a-z][a-z0-9+.-]*:)(?:\/\/([^/?#]*))?([^?#]*)(\?[^#]*)?(#.*)?$/i.exec(this.href);
      if (!m) throw new TypeError(`Invalid URL: ${url}`);
      Object.assign(this, { protocol: m[1], host: m[2] ?? "", hostname: (m[2] ?? "").replace(/:\d+$/, ""), pathname: m[3] || "/", search: m[4] ?? "", hash: m[5] ?? "", origin: m[2] ? `${m[1]}//${m[2]}` : "null" });
    }
    get searchParams() { return new URLSearchParams(this.search); }
    toString() { return this.href; }
    static createObjectURL(blob) { const url = "blob:bf/" + nextBlob++; blobs.set(url, blob); return url; }
    static revokeObjectURL(url) { blobs.delete(url); }
  }
  bf.assetUrl = (url) => {
    if (!url.startsWith("blob:")) return url;
    const blob = blobs.get(url);
    if (!blob) throw new TypeError(`unknown blob URL ${url}`);
    return bf.dataUrl(blob);
  };
  bf.dataUrl = (blob) => blob.address ??= `data:${blob.type || "application/octet-stream"};base64,${bf.base64(blob.bytes.buffer)}`;
  bf.load = (url) => {
    url = bf.join("", String(url));
    if (url.startsWith("blob:")) {
      if (!blobs.has(url)) throw new TypeError(`unknown blob URL ${url}`);
      return blobs.get(url).bytes.buffer;
    }
    return bf.ask("bytes\x1f" + url);
  };
  class Headers { constructor(init = {}) { this.map = new Map(Object.entries(init).map(([k, v]) => [k.toLowerCase(), String(v)])); } get(k) { return this.map.get(k.toLowerCase()) ?? null; } has(k) { return this.map.has(k.toLowerCase()); } }
  class Request { constructor(input, init = {}) { this.url = String(input?.url ?? input); this.method = String(init.method ?? "GET"); this.headers = init.headers instanceof Headers ? init.headers : new Headers(init.headers ?? {}); this.signal = init.signal ?? null; } }
  class Response {
    constructor(buffer, url) { this.buffer = buffer; this.url = url; this.status = 200; this.ok = true; this.statusText = "OK"; this.headers = new Headers(); }
    async arrayBuffer() { return this.buffer; }
    async blob() { return new Blob([this.buffer]); }
    async text() { return new TextDecoder().decode(this.buffer); }
    async json() { return JSON.parse(await this.text()); }
  }
  globalThis.fetch = async (input, init) => {
    const method = String(init?.method ?? input?.method ?? "GET").toUpperCase();
    if (method !== "GET") throw bf.unsupported(`fetch with method ${method}`);
    const url = String(input?.url ?? input);
    return new Response(bf.load(url), url);
  };
  class AbortSignal extends EventTarget {
    constructor() { super(); this.aborted = false; this.reason = undefined; }
    static any(signals) {
      const out = new AbortSignal();
      const stop = (from) => { if (out.aborted) return; out.aborted = true; out.reason = from.reason; out.dispatchEvent(new Event("abort")); };
      for (const each of signals) each.aborted ? stop(each) : each.addEventListener("abort", () => stop(each));
      return out;
    }
    throwIfAborted() { if (this.aborted) throw this.reason; }
  }
  class AbortController {
    constructor() { this.signal = new AbortSignal(); }
    abort(reason = new Error("The operation was aborted")) {
      if (this.signal.aborted) return;
      this.signal.aborted = true;
      this.signal.reason = reason;
      this.signal.dispatchEvent(new Event("abort"));
    }
  }
  Object.assign(globalThis, { AbortSignal, AbortController, TextDecoder, TextEncoder, Blob, URL, URLSearchParams, Headers, Request, Response });

  const SIGNS = { USD: "$", EUR: "€", GBP: "£", JPY: "¥", INR: "₹", KRW: "₩", CNY: "CN¥", AUD: "A$", CAD: "CA$" };
  const COMPACT = [[1e12, "T"], [1e9, "B"], [1e6, "M"], [1e3, "K"]];
  class NumberFormat {
    constructor(locale, options = {}) {
      if (locale !== undefined && !/^en(-US)?$/.test(String(locale))) throw bf.unsupported(`Number formatting for locale "${locale}"`);
      for (const name of Object.keys(options)) {
        if (!["style", "currency", "minimumFractionDigits", "maximumFractionDigits", "useGrouping", "notation", "minimumIntegerDigits"].includes(name)) throw bf.unsupported(`Number format option "${name}"`);
      }
      if (!["decimal", "percent", "currency", undefined].includes(options.style)) throw bf.unsupported(`Number format style "${options.style}"`);
      if (!["standard", "compact", undefined].includes(options.notation)) throw bf.unsupported(`Number format notation "${options.notation}"`);
      this.options = options;
      const money = options.style === "currency" ? (["JPY", "KRW"].includes(options.currency) ? 0 : 2) : 0;
      this.least = options.minimumFractionDigits ?? Math.min(money, options.maximumFractionDigits ?? money);
      this.most = options.maximumFractionDigits ?? Math.max(this.least, options.style === "currency" ? money : options.style === "percent" ? 0 : 3);
    }
    format(value) {
      let v = Number(value);
      const { style, currency, notation, useGrouping, minimumIntegerDigits } = this.options;
      if (!Number.isFinite(v)) return Number.isNaN(v) ? "NaN" : v < 0 ? "-∞" : "∞";
      if (style === "percent") v *= 100;
      let tail = style === "percent" ? "%" : "";
      let most = this.most;
      if (notation === "compact") {
        const unit = COMPACT.find(([size]) => Math.abs(v) >= size);
        if (unit) { v /= unit[0]; tail = unit[1] + tail; }
        if (this.options.maximumFractionDigits === undefined) most = Math.abs(v) < 100 ? (Math.abs(v) < 10 ? 1 : 0) : 0;
      }
      let [whole, part = ""] = Math.abs(v).toFixed(most).split(".");
      while (part.length > this.least && part.endsWith("0")) part = part.slice(0, -1);
      whole = whole.padStart(minimumIntegerDigits ?? 1, "0");
      if (useGrouping !== false) whole = whole.replace(/\B(?=(\d{3})+$)/g, ",");
      const text = whole + (part ? "." + part : "");
      const sign = v < 0 && /[1-9]/.test(text) ? "-" : "";
      return sign + (style === "currency" ? SIGNS[currency] ?? currency + "\u00a0" : "") + text + tail;
    }
  }
  const unsupportedFormat = (name) => class { constructor() { throw bf.unsupported(`Intl.${name}`); } };
  globalThis.Intl = { NumberFormat, DateTimeFormat: unsupportedFormat("DateTimeFormat"), PluralRules: unsupportedFormat("PluralRules"), RelativeTimeFormat: unsupportedFormat("RelativeTimeFormat") };
  Number.prototype.toLocaleString = function (locale, options) { return new NumberFormat(locale, options).format(this); };
  for (const name of ["toLocaleString", "toLocaleDateString", "toLocaleTimeString"]) Date.prototype[name] = () => { throw bf.unsupported(`Date.${name}`); };
})();
