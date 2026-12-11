// node tests/fm1link.test.mjs: the hub's install (fm1link.js + chpk.js installImages) against the stand-in FM-1
// (tests/page_send/fake_fm1.js): a pack over both banks arrives byte for byte on a 1.7 and on a 1.6, over a link that
// loses frames and answers and restarts once; what is on the FM-1 reads back (the firmware, the pack, its theme);
// a playing FM-1 is refused, a 1.5 can't take a pack, a smaller pack empties bank 2.
import * as P from "../app/site/chpk.js";
import { FM1Link, packOf } from "../app/site/fm1link.js";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

const FAKE = readFileSync(new URL("./page_send/fake_fm1.js", import.meta.url), "utf8");
function fm1(faults) {                    /* a fresh stand-in: window.FM1 and navigator.requestMIDIAccess */
  globalThis.window = globalThis;
  globalThis.FAULTS = faults;
  new Function(FAKE)();
  return globalThis.FM1;
}

let seed = 7;
const rnd = () => ((seed = (seed * 1664525 + 1013904223) >>> 0) / 4294967296);
const noise = (n) => Float32Array.from({ length: n }, (_, i) => 0.6 * Math.sin(i / (3 + (i >> 12) % 5)) * (0.3 + rnd()));
const brk = (name, n) => ({ name, bpm: 136.9, rate: 22050, pcm: noise(n), slices: Array.from({ length: 17 }, (_, i) => Math.floor(n * i / 16)) });
function pack(names, n, { overlay = true, name = "BIG PACK" } = {}) {
  const bank = P.buildBank(names.map((x) => brk(x, n)));
  const scenes = new Uint8Array(1604); new DataView(scenes.buffer).setUint32(0, 0x3553434D, true); scenes[4] = 2;
  const ov = overlay ? { rate: 22050, len: 80000, bpm: 136.9, bars: 4, data: P.adpcmEncode(noise(80000)) } : null;
  const meta = { id: P.uuid(), name, author: "Laurens", theme: { hi: "#00ffaa", bg: "#101820" },
    slots: names.map((_, i) => ({ loop_steps: i ? 32 : 16 })) };
  return P.parsePack(P.buildPack({ meta, bank, scenes, overlay: ov }));
}
const same = (flash, img) => !img || img.every((v, i) => flash[i] === v);
const t0 = Date.now();

/* the install file: the banks through the hub and back */
{
  const a = new Uint8Array([1, 2, 3]), b = new Uint8Array([9]);
  const u = P.unpackImages(P.packImages([a, null]));
  assert.deepEqual([...u[0]], [1, 2, 3]); assert.equal(u[1], null);
  assert.deepEqual([...P.unpackImages(P.packImages([a, b]))[1]], [9]);
  assert.throws(() => P.unpackImages(new Uint8Array(8)), /not an install file/);
}
/* "AT" at a sector's 0xF06 nudged, the CRC made again */
{
  const img = P.buildBank([brk("AT", 30000)]);
  img[0xF06] = 0x41; img[0xF07] = 0x54;
  const dv = new DataView(img.buffer);
  dv.setUint32(12, P.crc32(img.subarray(16, 16 + dv.getUint32(8, true))), true);
  P.noAt(img);
  assert.notEqual(img[0xF06] === 0x41 && img[0xF07] === 0x54, true);
  assert.equal(P.readBank(img).slots.length, 1, "the nudged bank still checks");
}

const big = pack(["AMEN", "THINK", "APACHE", "WORM", "SPORT", "COLD"], 100000);
const L = P.packLayout(big.slots.map((s) => s.len), P.BANK_CAPS, P.overlayBytes(big.overlay));
assert.ok(L[1] >= 1, "the test pack spans both banks");

for (const faults of [{ proto: 3, name: "CHOPPAH 1.7.0" },
  { proto: 3, name: "CHOPPAH 1.7.0", seed: 21, pIn: 0.03, pOut: 0.03, pSlow: 0.005, rebootAt: 150 }]) {
  const F = fm1(faults);
  const link = await FM1Link.open();
  assert.ok(link, "the FM-1 found");
  let st = await link.status();
  assert.equal(st.name, "CHOPPAH 1.7.0"); assert.equal(st.proto, 3); assert.equal(st.pack, null); assert.equal(st.breaks.length, 0);
  const imgs = P.installImages(big, st.proto, st.caps);
  let last = 0;
  await link.install(imgs, (p) => { if (!faults.rebootAt) assert.ok(p >= last - 1e-9, "progress only goes up on a good link"); last = p; });
  assert.ok(same(F.flash[0], imgs[0]) && same(F.flash[1], imgs[1]), "both banks byte for byte " + JSON.stringify(faults));
  {                                       /* BEGIN tells the upload screen the pack's name and where each bank is in it */
    const bg = F.st.begins, tot = imgs[0].length + imgs[1].length;
    assert.ok(bg && bg.length >= 2, "BEGIN seen");
    assert.deepEqual(bg[0], { k: 0, size: imgs[0].length, total: tot, before: 0, name: "BIG PACK" });
    assert.deepEqual(bg[bg.length - 1], { k: 1, size: imgs[1].length, total: tot, before: imgs[0].length, name: "BIG PACK" });
  }
  st = await link.status();
  assert.equal(st.pack.id, big.meta.id); assert.equal(st.pack.name, "BIG PACK"); assert.equal(st.pack.author, big.meta.author.slice(0, 16));
  assert.equal(st.pack.theme.hi, "#00ffad", "the theme as the FM-1 keeps it (RGB565)");
  assert.deepEqual(st.breaks.map((b) => b.name), ["AMEN", "THINK", "APACHE", "WORM", "SPORT", "COLD"]);
  if (faults.rebootAt) assert.equal(F.st.reboots, 1, "it restarted on the way");
  /* a smaller pack in its place: bank 2 emptied */
  const small = pack(["ONE"], 20000, { overlay: false, name: "SMALL" });
  const si = P.installImages(small, 3);
  assert.equal(si[1], null);
  const after = await link.install(si);
  assert.deepEqual([after.counts[0], after.counts[1]], [1, 0]);
  assert.equal((await link.status()).pack.name, "SMALL");
  link.close();
}

/* a 1.6: the breaks alone, v1 banks; no pack to read back */
{
  const F = fm1({ proto: 2, name: "CHOPPAH 1.6.0" });
  const link = await FM1Link.open();
  const imgs = P.installImages(big, 2);
  assert.equal(new DataView(imgs[0].buffer).getUint16(4, true), 1, "a v1 bank for 1.6");
  await link.install(imgs);
  assert.ok(same(F.flash[0], imgs[0]) && same(F.flash[1], imgs[1]));
  const st = await link.status();
  assert.equal(st.pack, null); assert.equal(st.breaks.length, 6);
  link.close();
}

/* playing: refused, nothing written */
{
  const F = fm1({ proto: 3, playing: true });
  const link = await FM1Link.open();
  const st = await link.status();
  assert.equal(st.playing, true);
  await assert.rejects(link.install(P.installImages(big, 3)), /playing/);
  assert.ok(F.flash[0].every((v) => v === 0xFF), "nothing written");
}

/* the pack's state live (INFO 4 on; 12: MATHCORE gone): the layer read and written over a link that loses frames, the
   first 1604 bytes (MATHCORE's scenes until 6 Dec 2026) zeros and not written, STATUS's load (the hardware check) */
{
  const F = fm1({ proto: 12, name: "CHOPPAH 2.1", seed: 33, pIn: 0.05, pOut: 0.05 });
  const link = await FM1Link.open();
  await link.info();
  assert.equal(link.live, true);
  assert.ok((await link.getSet(0, 1604)).every((v) => v === 0), "no scenes: zeros");
  await link.putSet(4, new Uint8Array(8).fill(9));
  assert.ok(F.gs.subarray(0, 1604).every((v) => v === 0), "nothing written where the scenes were");
  const ly = await link.layer();
  ly[4] = 77;
  await link.putLayer(ly);
  assert.equal(F.gs[1604 + 728 + 4], 77, "the layer written");
  assert.equal((await link.layer())[4], 77, "and read back");
  const st = await link.load();
  assert.deepEqual([st.playing, st.load.cpu, st.load.cpu_peak, st.load.xruns], [false, 41, 57, 2]);
  link.close();
}
/* the layer's edits (CHOPPAH 1.9, LY-039 / LY-063): an older FM-1's GETSET ends before them (null); a 1.9's reads and
   takes them, its signature, theme and ON kept its own; chpk.js reads, writes and applies them to a pack */
{
  let F = fm1({ proto: 4, name: "CHOPPAH 1.7.0" });
  let link = await FM1Link.open(); await link.info();
  assert.equal(await link.layer(), null, "a 1.7's GETSET has no layer");
  link.close();
  F = fm1({ proto: 5, name: "CHOPPAH 1.9", seed: 41, pIn: 0.05, pOut: 0.05 });
  link = await FM1Link.open(); await link.info();
  F.gs[1604 + 729] = 0x5A; F.gs[1604 + 731] = 1;   /* (the signature and OFF: the FM-1's own) */
  const ed = P.layerFromSet(await link.layer());
  assert.equal(ed.loops.length, 4); assert.equal(ed.shots.length, 16); assert.equal(ed.pads.length, 11);
  ed.padsOn = true;
  ed.loops[1] = { ...ed.loops[1], level: 37, filter: -12, quant: "beat", group: 2, auto: true };
  ed.shots[0] = { ...ed.shots[0], level: 80, pitch: -5, mode: "gate", choke: 2, decay: 9, cut: true };
  ed.pads[6] = { ...P.padDefaults(1), target: "layer", mix: 0.5 };
  ed.keys[0] = 1;
  const bytes = P.layerToSet(ed);
  await link.putLayer(bytes);
  assert.equal(F.gs[1604 + 729], 0x5A, "the FM-1 keeps its signature"); assert.equal(F.gs[1604 + 731], 1, "and its ON");
  const back = P.layerFromSet(await link.layer());
  assert.deepEqual([back.loops[1].level, back.loops[1].filter, back.loops[1].quant, back.loops[1].group, back.loops[1].auto],
    [37, -12, "beat", 2, true], "a loop's settings and group round-trip");
  assert.deepEqual([back.shots[0].level, back.shots[0].pitch, back.shots[0].mode, back.shots[0].choke, back.shots[0].decay, back.shots[0].cut],
    [80, -5, "gate", 2, 9, true], "a shot's");
  assert.equal(back.pads[6].target, "layer"); assert.equal(back.pads[6].type, 1); assert.equal(back.keys[0], 1);
  assert.deepEqual(P.layerToSet(back), P.layerToSet(ed), "the bytes again, byte for byte (but the FM-1's own)");
  /* into a pack: two loops, a shot, its pads and keys */
  const pk = { loops: [{ name: "BASS", level: 100, filter: 0, quant: "bar", wstart: 0, wbars: 0, auto: true, group: null },
    { name: "PAD", level: 100, filter: 0, quant: "bar", wstart: 0, wbars: 0, auto: false, group: null }],
    shots: [{ name: "BOMBA", level: 100, mode: "one", choke: 0, quant: "off", pitch: 0, decay: 0, cut: false }],
    pads: P.factoryPads(), keys: [{ kind: "loop", index: 0 }, ...Array.from({ length: 10 }, () => ({ kind: "fx" }))] };
  back.loops[0] = { ...back.loops[0], level: 100, filter: 0, quant: "bar", wstart: 0, wbars: 0, auto: true, group: 0 };
  const got = P.applyLayer(pk, back);
  assert.deepEqual(got.changed, ["L2", "S1", "pads", "keys"], "what changed: " + got.changed);
  assert.equal(got.loops[0].group, null, "a loop in its own group stays the pack's 'its own'");
  assert.deepEqual([got.loops[1].level, got.loops[1].group, got.shots[0].pitch, got.pads[6].target, got.keys[0].index], [37, 2, -5, "layer", 1]);
  const lc = P.readLoops(P.loopChunk(got.loops.map((l) => ({ ...l, rate: 11025, len: 64, bpm: 120, bars: 1, data: new Uint8Array(32) }))));
  assert.deepEqual(lc.map((l) => l.group), [null, 2], "LOOP carries the group (none: its own)");
  link.close();
}
/* a theme previewed (PT-004, CHOPPAH 1.10: INFO 6): the THEM record as the pack writes it, sent live; null the pack's
   own again; an older FM-1 can't (false), and the pack's bytes never change */
{
  const t = { bg: "#101820", panel: "#203040", text: "#c0c8d0", dim: "#506070", hi: "#00ffaa", mid: "#8090a0", wave: "#ff00ff", warn: "#ff3030" };
  const meta = { id: P.uuid(), name: "THEMED", author: "CI", theme: t, slots: [{}] };
  const them = P.deviceChunks(meta, 1, null, null).bank1.find((c) => c.tag === "THEM").data;
  assert.deepEqual([...P.themeBytes(t)], [...them.subarray(0, 16)], "themeBytes = the THEM record the FM-1 reads");
  const b1 = P.buildPack({ meta, bank: P.buildBank([brk("A", 4000)]) });
  const before = b1.slice();
  let F = fm1({ proto: 6, name: "CHOPPAH 1.10", seed: 5, pIn: 0.1, pOut: 0.1 });
  let link = await FM1Link.open(); await link.info();
  assert.equal(link.themes, true);
  assert.equal(await link.previewTheme(P.themeBytes(t)), true);
  assert.deepEqual(F.theme, [...P.themeBytes(t)], "the theme previewed, over a link that loses frames");
  assert.equal(await link.previewTheme(null), true);
  assert.equal(F.theme, null, "the pack's own again");
  assert.deepEqual([...b1], [...before], "the pack's bytes untouched");
  link.close();
  F = fm1({ proto: 5, name: "CHOPPAH 1.9" });
  link = await FM1Link.open(); await link.info();
  assert.equal(await link.previewTheme(P.themeBytes(t)), false, "a 1.9 can't: nothing sent");
  link.close();
}
{
  fm1({ proto: 3 });
  const link = await FM1Link.open(); await link.info();
  assert.equal(link.live, false);
  await assert.rejects(link.putLayer(new Uint8Array(4)), /update/);
  link.close();
}

/* the pack's sound and patterns (INFO 10+): both legacy and extended DUB images move through GETSND and pack install */
{
  let F = fm1({ proto: 10, name: "CHOPPAH 1.11", seed: 9, pIn: 0.05, pOut: 0.05 });
  const rec = new Uint8Array(272 + 8), rv = new DataView(rec.buffer);
  rv.setUint32(0, 0x32544150, true); rv.setUint32(4, 2, true);
  for (let i = 0; i < 16; i++) rec[16 + 16 * i + 5] = 0xFF;
  rv.setUint16(16 + 2, 2, true); rec[16 + 4] = 1; rec.set([0, 0, 1, 3, 30, 0, 2, 3], 272);
  F.recs = rec;
  let link = await FM1Link.open(); await link.info();
  assert.equal(link.sound, true);
  const s = await link.packSound();
  assert.deepEqual([...s.fxch, ...s.slce], [...F.snd], "GETSND: the FX chain then the slices, over a link that loses frames");
  assert.deepEqual([...s.patn], [...rec], "the recordings");
  link.close();
  const pk = pack(["AMEN", "THINK"], 60000, { overlay: false, name: "SOUND PACK" });
  const withSound = P.parsePack(P.buildPack({ meta: pk.meta, bank: pk.bank, fxchChunk: s.fxch, slceChunk: s.slce, patnChunk: s.patn }));
  F = fm1({ proto: 10, name: "CHOPPAH 1.11" });
  const was = F.snd.slice();
  F.snd = new Uint8Array(1028); F.recs = new Uint8Array(272);
  link = await FM1Link.open(); await link.info();
  await link.install(P.installImages(withSound, 10));
  assert.deepEqual([...F.snd], [...was], "the pack's sound on the other FM-1");
  assert.deepEqual([...F.recs], [...rec], "and its patterns");
  link.close();
  F = fm1({ proto: 9, name: "CHOPPAH 1.10" });
  link = await FM1Link.open(); await link.info();
  assert.equal(link.sound, false);
  await assert.rejects(link.getSound(), /update/);
  link.close();
}

/* INFO 13 carries the independent DUB snapshots; installation downgrades to the legacy chain for INFO 12 */
{
  let F = fm1({ proto: 13, name: "CHOPPAH 2.2", seed: 17 });
  let link = await FM1Link.open(); await link.info();
  const s = await link.packSound();
  assert.equal(s.fxch.length, P.FXCH_BYTES);
  assert.equal(s.slce.length, P.SLCE_BYTES);
  assert.deepEqual([...F.snd.subarray(0, 852)], [...s.fxch.subarray(0, 852)], "GETSND's first 852 bytes: the 1.11 FXCH");
  assert.deepEqual([...F.snd.subarray(852, 1028)], [...s.slce], "SLCE where an INFO 10-12 client reads it (852)");
  assert.deepEqual([...F.snd.subarray(1028)], [...s.fxch.subarray(852)], "the DUB extension after them, back into FXCH");
  link.close();
  const pk = pack(["AMEN"], 20000, { overlay: false, name: "DUB EXTENSION" });
  const withSound = P.parsePack(P.buildPack({ meta: pk.meta, bank: pk.bank, fxchChunk: s.fxch, slceChunk: s.slce }));
  F = fm1({ proto: 12, name: "CHOPPAH 2.1" });
  link = await FM1Link.open(); await link.info();
  await link.install(P.installImages(withSound, 12));
  const downgraded = new Uint8Array(P.SOUND_LEGACY_BYTES);
  downgraded.set(s.fxch.subarray(0, P.FXCH_LEGACY_BYTES), 0);
  downgraded.set(s.slce, P.FXCH_LEGACY_BYTES);
  assert.deepEqual([...F.snd], [...downgraded], "INFO 12 gets the legacy 852-byte FXCH layout");
  link.close();
}

/* a 1.5 can't take a pack */
assert.throws(() => P.installImages(big, 1), /one break/);
/* the PACK chunk of a head too short to hold it: none */
assert.equal(packOf(new Uint8Array(16 + 168), 1), null);

console.log(`fm1link: the hub's install arrives byte for byte (1.7, 1.6, a bad link), refuses a playing FM-1; the pack's state live; a pack's sound and patterns (${((Date.now() - t0) / 1000).toFixed(1)} s)`);
process.exit(0);
