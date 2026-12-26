(() => {
  const bf = globalThis.__bf;
  const { Map, Object, Set, String, WeakRef } = globalThis;
  const dom = (bf.dom = {});

  const all = [];
  const nodeAt = (id) => {
    const node = all[id];
    return node instanceof WeakRef ? node.deref() : node;
  };
  const loosen = (shown) => {
    for (let id = 0; id < all.length; id++) if (!(all[id] instanceof WeakRef) && !shown.has(all[id])) all[id] = new WeakRef(all[id]);
  };
  let ops = [];
  const dirty = new Set();
  const reflowed = new Set();
  const families = new Set();
  const cache = new Map();
  const safe = (text) => {
    text = String(text);
    return text.includes("\x1e") || text.includes("\x1f") ? text.replace(/[\x1e\x1f]/g, "") : text;
  };
  const touch = () => { cache.clear(); };
  const op = (...fields) => { ops.push(fields.join("\x1f")); touch(); bf.noticed?.(fields); };
  const keep = (node) => { families.add(node); touch(); bf.noticed?.(["c", node._id]); };
  bf.noticed = null;
  bf.mark = (t) => op("m", t);
  bf.flush = () => {
    for (const node of families) ops.push(`c\x1f${node._id}\x1f${node._kids.map((kid) => kid._id).join(",")}`);
    families.clear();
    for (const node of dirty) {
      const text = safe(node.style.cssText);
      ops.push(`${text === "" || reflowed.has(node) ? "s" : "p"}\x1f${node._id}\x1f${text}`);
    }
    dirty.clear();
    reflowed.clear();
    const text = ops.join("\x1e");
    ops = [];
    return text;
  };
  const ask = (kind, ...fields) => {
    const changes = bf.flush();
    if (changes) bf.ask("sync\x1f" + changes);
    return bf.ask([kind, ...fields].join("\x1f"));
  };
  const asked = (kind, ...fields) => {
    const key = kind + "\x1f" + fields.join("\x1f");
    let known = cache.get(key);
    if (known === undefined) cache.set(key, (known = ask(kind, ...fields)));
    return known;
  };
  const throwing = (name) => () => { throw bf.unsupported(name); };
  const dropChanges = () => { ops = []; families.clear(); touch(); };
  bf.askBlood = ask;

  Object.assign(dom, { all, nodeAt, loosen, dirty, reflowed, safe, touch, op, keep, ask, asked, throwing, dropChanges });
})();
