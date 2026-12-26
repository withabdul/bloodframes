(() => {
  const bf = globalThis.__bf;
  const { Array, JSON, Map, Object, Proxy, Reflect, String } = globalThis;
  const { all, safe, ask, list } = bf.dom;
  const document = globalThis.document;

  const valuesOf = (node) => JSON.parse(node?.getAttribute("data-hf-variables") ?? "{}");
  const pageAddress = (path) => new URL(String(path), document.baseURI).href;
  globalThis.__hyperframes = {
    getVariables: () => valuesOf(document.documentElement),
    assetUrl: pageAddress,
  };

  const hostOf = (id) => document.querySelectorAll("[data-composition-id]").find((node) => node.getAttribute("data-composition-id") === id) ?? null;
  const bound = (target, name, own) => {
    if (Object.hasOwn(own, name)) return own[name];
    const value = Reflect.get(target, name, target);
    return typeof value === "function" && value.prototype === undefined ? value.bind(target) : value;
  };

  const scopeOf = (id) => {
    const host = hostOf(id);
    const innerId = host.getAttribute("data-hf-inner-id") ?? id;
    const rootId = host.getAttribute("data-hf-inner-root-id");
    const drawings = host.getAttribute("data-hf-drawings");
    const isPlain = innerId === id && rootId === null && drawings === null;
    const known = new Map();
    const renamed = (selector) => {
      if (typeof selector !== "string" || isPlain) return selector;
      if (!known.has(selector)) known.set(selector, ask("rename", host._id, safe(selector)));
      return known.get(selector);
    };
    const inside = (node) => host.contains(node);
    const find = (selector) => list(document.querySelectorAll(renamed(selector)).filter(inside));
    const byId = (name) => {
      name = String(name);
      const has = (node, attribute) => node.getAttribute(attribute) === name;
      const nodes = [host, ...host.getElementsByTagName("*")];
      return nodes.find((node) => has(node, "id") || has(node, "data-hf-authored-id") || has(node, "data-hf-drawing-id")) ?? null;
    };
    const page = new Proxy(document, {
      get: (target, name) => name === "querySelector" ? (selector) => find(selector)[0] ?? null
        : name === "querySelectorAll" ? find
        : name === "getElementById" ? byId
        : bound(target, name, {}),
      set: (target, name, value) => Reflect.set(target, name, value, target),
    });

    let registry = null;
    let registered = null;
    const timelines = () => {
      const given = (globalThis.__timelines ??= {});
      if (innerId === id) return given;
      if (registered === given) return registry;
      registered = given;
      registry = new Proxy(given, {
        get: (target, name) => Reflect.get(target, name === innerId && target[id] !== undefined ? id : name, target),
        set: (target, name, value) => Reflect.set(target, name === innerId ? id : name, value, target),
      });
      return registry;
    };

    const targets = (given) => {
      const isList = Array.isArray(given);
      if (typeof given !== "string" && !isList) return given;
      const out = [];
      for (const each of isList ? given : [given]) typeof each === "string" ? out.push(...find(each)) : out.push(each);
      if (out.length === 0) out.toString = () => String(given);
      return out;
    };
    const TWEENS = ["to", "from", "fromTo", "set"];
    const scoped = (timeline) => {
      for (const name of TWEENS) {
        const run = timeline?.[name];
        if (typeof run === "function") timeline[name] = (given, ...rest) => run.call(timeline, targets(given), ...rest);
      }
      return timeline;
    };
    const toolsOf = (utils) => new Proxy(utils, {
      get: (target, name) => bound(target, name, {
        toArray: (given, ...rest) => target.toArray(targets(given), ...rest),
        selector: (base) => {
          const top = (typeof base === "string" ? find(base)[0] : base?.current ?? base) ?? host;
          return (selector) => find(selector).filter((node) => top.contains(node));
        },
      }),
    });
    const gsapOf = (gsap) => {
      const own = { timeline: (...args) => scoped(gsap.timeline(...args)) };
      for (const name of TWEENS) own[name] = (given, ...rest) => gsap[name](targets(given), ...rest);
      if (gsap.utils) own.utils = toolsOf(gsap.utils);
      return new Proxy(gsap, { get: (target, name) => bound(target, name, own) });
    };

    const folder = pageAddress(host.getAttribute("data-composition-file") ?? "");
    const hyperframes = { ...globalThis.__hyperframes, getVariables: () => valuesOf(host), assetUrl: (path) => new URL(String(path), folder).href };
    const view = new Proxy(globalThis, {
      get: (target, name) => name === "__timelines" ? timelines() : bound(target, name, { __hyperframes: hyperframes }),
      set: (target, name, value) => name === "__timelines" && value === registry ? true : Reflect.set(target, name, value, target),
    });
    return {
      hyperframes,
      run: (program) => {
        const gsap = globalThis.gsap;
        program.call(view, page, gsap && gsapOf(gsap), view, hyperframes);
      },
    };
  };
  const scopes = new Map();
  Object.defineProperty(globalThis, "__bfMount", {
    value: (id) => {
      if (!scopes.has(id)) scopes.set(id, scopeOf(id));
      return scopes.get(id);
    },
  });
  bf.compositionNode = (id) => {
    const nodes = document.querySelectorAll("[data-composition-id]");
    return nodes.find((node) => node.getAttribute("data-composition-id") === id)
      ?? nodes.find((node) => node.getAttribute("data-hf-inner-id") === id && !globalThis.__timelines[node.getAttribute("data-composition-id")])
      ?? null;
  };
})();
