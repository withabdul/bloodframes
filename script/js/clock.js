(() => {
  const bf = globalThis.__bf;
  const { Array, Math, Number, Object, Reflect, TypeError, Uint8Array } = globalThis;
  const OriginalDate = Date;
  let seed = 0;
  const next = () => {
    seed = (seed + 0x6d2b79f5) | 0;
    let t = Math.imul(seed ^ (seed >>> 15), seed | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
  const reseed = (ms) => { seed = (Math.imul(Math.floor(ms) | 0, -1640531527) + 0x9e3779b9) | 0; };
  let seededAt = -1;
  const reseedTimer = (due) => {
    if (due !== seededAt) seed = (Math.imul(Math.floor(due * 1000) | 0, 0x5bd1e995) + 0x2545f491) | 0;
    seededAt = due;
  };
  reseed(0);
  Math.random = () => next();
  function VirtualDate(...args) {
    if (!new.target) return new OriginalDate(bf.now()).toString();
    return Reflect.construct(OriginalDate, args.length ? args : [bf.now()], new.target);
  }
  VirtualDate.prototype = OriginalDate.prototype;
  OriginalDate.prototype.constructor = VirtualDate;
  VirtualDate.now = () => bf.now();
  VirtualDate.parse = OriginalDate.parse;
  VirtualDate.UTC = OriginalDate.UTC;
  globalThis.Date = VirtualDate;
  Object.defineProperty(globalThis, "performance", {
    value: { now: () => bf.now(), timeOrigin: 0, mark() {}, measure() {} }, configurable: true, writable: true,
  });
  globalThis.crypto = {
    getRandomValues(array) {
      const bytes = new Uint8Array(array.buffer, array.byteOffset, array.byteLength);
      for (let i = 0; i < bytes.length; i++) bytes[i] = (next() * 256) | 0;
      return array;
    },
    randomUUID() {
      const b = crypto.getRandomValues(new Uint8Array(16));
      b[6] = (b[6] & 15) | 64;
      b[8] = (b[8] & 63) | 128;
      const hex = Array.from(b, (v) => v.toString(16).padStart(2, "0")).join("");
      return `${hex.slice(0, 8)}-${hex.slice(8, 12)}-${hex.slice(12, 16)}-${hex.slice(16, 20)}-${hex.slice(20)}`;
    },
  };

  let timers = [];
  let frames = [];
  let nextId = 1;
  let firing = 0;
  const add = (run, delay, args, repeats) => {
    if (typeof run !== "function") throw new TypeError("a timer needs a function. Code in a string is not supported");
    const ms = Math.max(firing ? 1 : 0, Number(delay) || 0);
    timers.push({ id: nextId, run, args, due: bf.now() + ms, every: repeats ? Math.max(1, ms) : 0 });
    return nextId++;
  };
  const drop = (id) => { timers = timers.filter((t) => t.id !== id); };
  globalThis.setTimeout = (run, delay, ...args) => add(run, delay, args, false);
  globalThis.setInterval = (run, delay, ...args) => add(run, delay, args, true);
  globalThis.clearTimeout = drop;
  globalThis.clearInterval = drop;
  globalThis.requestAnimationFrame = (run) => {
    if (typeof run !== "function") throw new TypeError("requestAnimationFrame needs a function");
    frames.push({ id: nextId, run });
    return nextId++;
  };
  globalThis.cancelAnimationFrame = (id) => { frames = frames.filter((f) => f.id !== id); };

  const guarded = (run, args) => { try { run(...args); } catch (e) { bf.fault(e); } };
  const earliest = () => timers.reduce((best, t) => (!best || t.due < best.due ? t : best), null);
  const fire = (timer) => {
    if (timer.every) timer.due += timer.every; else drop(timer.id);
    firing++;
    guarded(timer.run, timer.args);
    firing--;
  };
  const flushFrames = (ms) => {
    const batch = frames;
    frames = [];
    for (const f of batch) guarded(f.run, [ms]);
  };
  bf.setupTurn = (limitMs) => {
    const timer = earliest();
    if (timer && timer.due <= limitMs) {
      fire(timer);
      return true;
    }
    return false;
  };
  bf.flushFrames = flushFrames;
  bf.pendingFrames = () => frames.length > 0;
  bf.startTimers = () => { timers = timers.map((t) => ({ ...t, due: t.every || t.due })); };
  bf.moveClock = (ms) => {
    for (let timer = earliest(); timer && timer.due <= ms + 0.000001; timer = earliest()) {
      bf.setNow(timer.due);
      reseedTimer(timer.due);
      fire(timer);
    }
    bf.setNow(ms);
    reseed(ms);
    flushFrames(ms);
  };
  bf.saveClock = () => ({ timers: timers.map((t) => ({ ...t })), frames: frames.slice() });
  bf.withNewLoops = (known) => {
    const extra = frames.length - known.length;
    if (extra <= 0) return known;
    return known.concat(frames.filter((f) => !known.some((k) => k.run === f.run)).slice(-extra));
  };
  bf.loadClock = (saved) => {
    timers = saved.timers.map((t) => ({ ...t }));
    frames = saved.frames.slice();
    bf.setNow(0);
    seededAt = -1;
  };
})();
