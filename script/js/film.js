(() => {
  const bf = globalThis.__bf;
  const { Array, Event, Map, Math, Number, Object, Set, String, document } = globalThis;
  let compositions = [];
  let baseline = null;
  let filmTime = -1;
  let rootId = "";
  let filmEnd = 0;
  let rootNode = null;
  let erases = false;
  let visits = 0;

  bf.begin = (text) => {
    const cut = text.indexOf("\x1d");
    const [file, address, width, height, root, end] = text.slice(0, cut).split("\x1f");
    bf.filmFile = file;
    rootId = root;
    filmEnd = Number(end);
    Object.assign(globalThis, { innerWidth: Number(width), innerHeight: Number(height), outerWidth: Number(width), outerHeight: Number(height) });
    globalThis.screen = { width: Number(width), height: Number(height) };
    globalThis.location = { href: address, pathname: address.slice(7), search: "", hash: "", protocol: "file:", host: "", hostname: "", origin: "null", toString() { return this.href; } };
    document.URL = document.baseURI = address;
    globalThis.__timelines ??= {};
    bf.load_document(text.slice(cut + 1));
  };
  bf.enter = (id) => {
    document.currentScript = id === "" ? null : bf.nodeOf(Number(id));
    bf.scriptLine = document.currentScript?._line ?? 1;
  };
  bf.loaded = () => {
    document.currentScript = null;
    bf.scriptLine = 1;
    document.readyState = "interactive";
    document.dispatchEvent(new Event("DOMContentLoaded", { bubbles: true }));
    document.readyState = "complete";
    globalThis.dispatchEvent(new Event("load"));
  };

  const registry = () => {
    const given = globalThis.__timelines;
    if (!Array.isArray(given)) return given ?? {};
    const out = {};
    given.forEach((tl, i) => { out[tl?.vars?.id ?? tl?.data ?? (i === 0 ? rootId : String(i))] = tl; });
    return out;
  };
  const isTimeline = (tl) => tl && (typeof tl.totalTime === "function" || typeof tl.seek === "function") && typeof tl.pause === "function";
  const missing = () => {
    const known = registry();
    return [...document.querySelectorAll("[data-composition-id]")].filter((node) => !node.hasAttribute("data-no-timeline") && !isTimeline(known[node.getAttribute("data-composition-id")]));
  };
  const mayRegister = () => Object.keys(registry()).length > 0 || document.getElementsByTagName("script").some((s) => s.hasAttribute("src") || /timeline|gsap/.test(s.textContent));
  bf.settled = () => {
    const script = bf.nextScript();
    if (script !== undefined) return `run ${script}`;
    if (!bf.isBuilding() && (missing().length === 0 || !mayRegister())) return "ready";
    if (bf.pendingFrames()) {
      bf.flushFrames(0);
      return "more";
    }
    return bf.setupTurn(45000) ? "more" : "idle";
  };

  const spanOf = (node) => {
    const [start, length, lead, rate] = bf.askBlood("clip", node._id).split(" ");
    return { start: Number(start), length: length === "" ? Infinity : Number(length), lead: Number(lead), rate: Number(rate) };
  };
  const childrenOf = (tl) => typeof tl.getChildren === "function" ? tl.getChildren(true, true, true) : [];

  const lengthOf = (tl) => { const v = Number(tl?.duration?.()); return Number.isFinite(v) && v < 1e6 ? v : 0; };
  bf.lengths = () => {
    const known = registry();
    const out = [];
    for (const node of document.querySelectorAll("[data-composition-id]")) {
      const id = node.getAttribute("data-composition-id");
      const length = lengthOf(known[id]);
      if (id === rootId) { filmEnd ||= length; continue; }
      if (length > 0 && node.hasAttribute("data-start") && !node.hasAttribute("data-duration")) out.push(`${node._id}\x1f${length}`);
    }
    return [String(filmEnd), ...out].join("\x1e");
  };

  const FIRST_STEP = 0.0001;
  const TOUCH = 0.0001;
  const SETTINGS = new Set("duration delay ease stagger repeat repeatDelay yoyo yoyoEase repeatRefresh id data paused overwrite immediateRender lazy defaults parent startAt runBackwards callbackScope inherit easeEach keyframes transformOrigin svgOrigin smoothOrigin force3D onStart onUpdate onComplete onRepeat onReverseComplete onInterrupt onStartParams onUpdateParams onCompleteParams onRepeatParams".split(" "));
  const SAME = { translateX: "x", translateY: "y", autoAlpha: "opacity", alpha: "opacity", scaleX: "scale", scaleY: "scale", rotate: "rotation", rotationZ: "rotation" };
  const moved = (vars) => {
    const steps = Array.isArray(vars.keyframes) ? vars.keyframes : vars.keyframes ? [vars.keyframes] : [];
    return new Set([vars, ...steps].flatMap((step) => Object.keys(step)).filter((name) => !SETTINGS.has(name)).map((name) => SAME[name] ?? name));
  };
  const windowOf = (tween, top) => {
    let start = tween.startTime();
    let rate = tween.timeScale() || 1;
    for (let above = tween.parent; above && above !== top; above = above.parent) {
      const scale = above.timeScale() || 1;
      start = above.startTime() + start / scale;
      rate *= scale;
    }
    return { start, end: start + tween.totalDuration() / rate, given: Boolean(tween.vars.startAt || tween.vars.runBackwards), erases: tween.vars.overwrite === "auto" };
  };
  const insiders = (spans) => {
    spans.sort((a, b) => a.start - b.start);
    let end = -1;
    return spans.filter((span) => {
      const inside = !span.given && span.start < end - TOUCH;
      end = Math.max(end, span.end);
      return inside;
    });
  };
  const lateStarts = (timeline) => {
    if (typeof timeline.getChildren !== "function") return [];
    const uses = new Map();
    for (const tween of timeline.getChildren(true, true, false)) {
      const span = windowOf(tween, timeline);
      if (span.end - span.start <= TOUCH) continue;
      for (const target of tween.targets()) {
        if (!uses.has(target)) uses.set(target, new Map());
        const own = uses.get(target);
        for (const name of moved(tween.vars)) own.has(name) ? own.get(name).push(span) : own.set(name, [span]);
      }
    }
    return [...uses.values()].flatMap((own) => [...own.values()].flatMap(insiders));
  };

  const start = (timeline, span, fps) => {
    if (typeof timeline.progress !== "function") return;
    const late = lateStarts(timeline);
    if (late.some((each) => each.erases)) {
      erases = true;
      timeline.progress(FIRST_STEP, true).progress(0, true);
      return;
    }
    const frameAfter = (time) => span.lead + (Math.ceil((span.start + (time - span.lead) / span.rate) * fps - TOUCH) / fps - span.start) * span.rate;
    for (const time of [...new Set(late.map((each) => frameAfter(each.start)))].sort((a, b) => a - b)) moveTo(timeline, time, true);
    timeline.progress(1, true).progress(0, true);
  };

  bf.prime = (fps) => {
    const known = registry();
    for (const node of missing()) {
      const id = node.getAttribute("data-composition-id");
      if (!known[id] && Object.keys(known).length === 0 && document.getElementsByTagName("script").every((s) => !/timeline|gsap/.test(s.textContent))) continue;
      bf.scriptLine = node._line;
      bf.report("warning", "missing-timeline", `The composition \`${id}\` has no paused timeline on \`window.__timelines["${id}"]\`. Add it, or put \`data-no-timeline\` on the element`, "");
    }
    rootNode = document.querySelectorAll("[data-composition-id]").find((n) => n.getAttribute("data-composition-id") === rootId) ?? null;
    compositions = [];
    for (const [id, timeline] of Object.entries(known)) {
      if (!isTimeline(timeline)) continue;
      const node = bf.compositionNode(id);
      const root = id === rootId || (node === rootNode && node !== null);
      if (!node && !root) {
        bf.report("warning", "unknown-timeline", `\`window.__timelines["${id}"]\` has no element with \`data-composition-id="${id}"\``, "");
        continue;
      }
      const span = root ? { start: 0, length: filmEnd, lead: 0, rate: 1 } : spanOf(node);
      compositions.push({ timeline, root, span });
    }
    compositions.sort((a, b) => Number(a.root) - Number(b.root));
    globalThis.gsap?.ticker?.lagSmoothing?.(0);
    const owned = new Set(compositions.map((c) => c.timeline));
    for (const c of compositions) {
      try {
        c.timeline.pause();
        start(c.timeline, c.span, Number(fps));
        for (const child of childrenOf(c.timeline)) owned.add(child);
      } catch (e) { bf.fault(e); }
    }
    const loose = globalThis.gsap?.globalTimeline?.getChildren?.(true, true, true) ?? [];
    const lost = loose.filter((a) => !owned.has(a) && !(a.parent && owned.has(a.parent)) && a.duration() > 0 && a.targets?.().some?.((n) => n?.nodeType === 1));
    if (lost.length > 0) {
      const first = lost[0].targets()[0];
      bf.scriptLine = first._line || 1;
      bf.report("warning", "unregistered-animation", `${lost.length} GSAP animation(s) are not in a timeline on \`window.__timelines\`, so seeking does not control them`, "");
    }
    bf.setNow(0);
    bf.startTimers();
    bf.rewindPlayers();
    for (const node of document.querySelectorAll("[data-start]")) if (node.style.visibility === "hidden" && !node.style.getPropertyPriority("visibility")) node.style.visibility = "visible";
    baseline = { nodes: bf.saveDocument(), clock: bf.saveClock(), extras: bf.saveExtras() };
    bf.primed = true;
    filmTime = -1;
    bf.flushPens();
    return bf.flush();
  };

  const localTime = (c, t) => {
    const local = c.span.lead + Math.max(0, Math.min(t, c.span.start + c.span.length) - c.span.start) * c.span.rate;
    const total = Number(c.timeline.totalDuration?.() ?? c.timeline.duration());
    return Math.max(0, Math.min(local, total));
  };
  const moveTo = (timeline, t, quiet) => { typeof timeline.totalTime === "function" ? timeline.totalTime(t, quiet) : timeline.seek(t, quiet); };
  const show = (t) => {
    bf.presentCanvases();
    bf.mark(t);
    bf.moveClock(t * 1000);
    for (const c of compositions) {
      try {
        c.timeline.pause();
        moveTo(c.timeline, c.root ? t : localTime(c, t), false);
      } catch (e) { bf.fault(e); }
    }
    globalThis.__hfThreeTime = t;
    bf.showExtras(t);
    bf.announce(t);
    filmTime = t;
  };
  bf.seek = (text) => {
    const t = Number(text);
    if (t < filmTime || filmTime < 0) {
      if (filmTime >= 0) {
        for (const c of compositions) { try { moveTo(c.timeline, 0, true); } catch (e) { bf.fault(e); } }
        bf.rewindPlayers();
        bf.loadDocument(baseline.nodes);
        bf.loadClock(baseline.clock);
        bf.loadExtras(baseline.extras);
      }
      const isFirst = filmTime < 0;
      show(0);
      if (isFirst) baseline.clock.frames = bf.withNewLoops(baseline.clock.frames);
    }
    if (t > filmTime) show(t);
    bf.flushPens();
    const changes = bf.flush();
    return bf.isDrawing() ? `${changes}${changes ? "\x1e" : ""}w\x1f` : changes;
  };
  bf.fingerprint = () => erases ? `${bf.printOf(document)}${visits++}` : bf.printOf(document);
})();
