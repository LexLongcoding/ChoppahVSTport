// node tests/chpk.test.mjs: the pack file (.chpk) round trip, its checks, and the bank byte-for-byte with breaks.html
import * as P from "../app/site/chpk.js";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

const tone = (n, f) => Float32Array.from({ length: n }, (_, i) => 0.5 * Math.sin(2 * Math.PI * f * i / 22050));
const brk = (name, n) => ({ name, bpm: 136.9, rate: 22050, pcm: tone(n, 220), slices: Array.from({ length: 17 }, (_, i) => Math.floor(n * i / 16)) });
const bank = P.buildBank([brk("AMEN", 40000), brk("THINK", 30000)]);
assert.equal(P.readBank(bank).slots.length, 2);

const meta = { id: P.uuid(), name: "test pack!", author: "Laurens", tags: ["Jungle", "jungle", "amen"], theme: { hi: "#00FFAA" },
  slots: [{ loop_steps: 16 }, { pitch: 99 }] };
const thumb = new Uint8Array([0x89, 0x50, 0x4E, 0x47, 0, 0, 0, 0, 0]);
const f = P.buildPack({ meta, bank, thumb, extra: [{ tag: "XTRA", data: new Uint8Array([1, 2, 3]) }] });
const p = P.parsePack(f);
assert.equal(p.meta.name, "TEST PACK");
assert.deepEqual(p.meta.tags, ["jungle", "amen"]);
assert.equal(p.meta.theme.hi, "#00ffaa");
assert.equal(p.meta.theme.bg, P.THEME_AMBER.bg);
assert.equal(p.meta.slots[0].loop_steps, 16);
assert.equal(p.meta.slots[1].pitch, 24);
assert.equal(p.slots[1].name, "THINK");
assert.equal(p.thumbType, "image/png");
assert.ok(p.chunks.find((c) => c.tag === "XTRA"));
assert.deepEqual(P.parsePack(P.buildPack({ meta: p.meta, bank: p.bank, thumb: p.thumb })).meta, { ...p.meta, updated: p.meta.updated });

const bad = f.slice(); bad[40] ^= 1;
assert.throws(() => P.parsePack(bad), /CRC/);
assert.throws(() => P.parsePack(new Uint8Array(20)), /not a CHOPPAH pack/);
assert.throws(() => P.buildPack({ meta: { ...meta, id: "x" }, bank }), /UUID/);
const big = P.buildBank([brk("HUGE", 800000)]);
assert.throws(() => P.parsePack(P.buildPack({ meta, bank: big })), /at most|fit/);

// the decoder is the page's: the same samples back as breaks.html's adpcmDecode
const page = readFileSync(new URL("../app/site/breaks.html", import.meta.url), "utf8");
assert.ok(page.includes("out[i >> 1] |= code << (4 * (i & 1));"), "breaks.html's encoder layout unchanged");
const x = tone(1000, 440), y = P.adpcmDecode(P.adpcmEncode(x), 1000);
assert.ok(Math.max(...x.slice(200).map((v, i) => Math.abs(v - y[i + 200]))) < 0.05, "ADPCM tracks the tone once it has adapted");
// the overlay counts: it takes bank 2 first
{
  const ov = { rate: 22050, bpm: 136.9, bars: 4, len: 140000 };
  ov.data = P.adpcmEncode(tone(ov.len, 110));
  const withOv = P.parsePack(P.buildPack({ meta, bank, overlay: ov }));
  assert.equal(withOv.overlay.bars, 4); assert.equal(withOv.overlay.len, 140000);
  assert.ok(P.packLayout(Array(6).fill(100000), P.BANK_CAPS, 0)[1] > 0, "past bank 1: bank 2");
  assert.equal(P.packLayout(Array(6).fill(100000), P.BANK_CAPS, P.BANK_CAPS[1]), null, "with bank 2 full of overlay it doesn't fit");
  assert.equal(P.packLayout([60000], P.BANK_CAPS, P.BANK_CAPS[1])[0], 1, "bank 2 full of overlay: breaks in bank 1");
  /* one long overlay (PH-049): 16 bars at 170 BPM in 22.05 kHz, alone, in bank 1 (bank 2 is too small); not split over both */
  const long = { rate: 22050, bpm: 170, bars: 16, len: Math.round(16 * 240 / 170 * 22050) };
  long.data = P.adpcmEncode(tone(long.len, 55));
  assert.equal(P.parsePack(P.buildPack({ meta, bank, overlay: long })).overlay.bars, 16);
  assert.equal(P.packLayout([], P.BANK_CAPS, P.overlayBytes(long))[0], 0, "a long overlay alone fits bank 1");
  assert.equal(P.packLayout([], P.BANK_CAPS, P.BANK_CAPS[0] + 1), null, "an overlay never takes part of each bank");
  const twelve = { ...ov, bars: 12 }, bad = { ...ov, bars: 33 };
  assert.equal(P.parsePack(P.buildPack({ meta, bank, overlay: twelve })).overlay.bars, 12, "any whole bars, 1 to 32");
  assert.throws(() => P.parsePack(P.buildPack({ meta, bank, overlay: bad })), /1 to 32/);
  const bigOv = { ...ov, len: 800000, data: new Uint8Array(400000) };
  assert.throws(() => P.parsePack(P.buildPack({ meta, bank, overlay: bigOv })), /don't fit|at most/);
}
console.log("chpk: all good");

// byte for byte with the page's own buildBank (the code the 1.6 break manager sends to the FM-1)
{
  const cut = (a, b) => page.slice(page.indexOf(a), page.indexOf(b));
  const src = [page.match(/const STEP = \[[^\]]*\];/)[0], page.match(/const ADJ = [^;]*;/)[0],
    page.match(/const clamp = [^;]*;/)[0], cut("function adpcmEncode", "function adpcmDecode"),
    page.match(/const CRC = [^\n]*\n/)[0], page.match(/function crc32\(b\)[^\n]*\n/)[0],
    cut("function buildBank", "function bankSize"), "return buildBank;"].join("\n");
  const pageBuild = new Function(src)();
  const bs = [brk("AMEN", 40001), brk("THINK", 30000)];
  assert.deepEqual(P.buildBank(bs), pageBuild(bs));
  console.log("chpk: bank = breaks.html's");
}
// the FM-1's v2 banks: the chunks after the slot table, the slots' offsets past them, the CRC
{
  const bs = [brk("AMEN", 40000), brk("THINK", 30000)];
  const m = { id: P.uuid(), name: "v2 pack", author: "me", slots: [{ loop_steps: 16, gain_db: -3, roles: "KSH-" }] };
  const [b1, b2] = P.deviceBanks(bs, 2, m, { overlay: { rate: 22050, len: 5000, bpm: 136.9, bars: 4, data: new Uint8Array(2500) } });
  const dv = new DataView(b1.buffer);
  assert.equal(dv.getUint16(4, true), 2);
  assert.equal(P.crc32(b1.subarray(16, 16 + dv.getUint32(8, true))), dv.getUint32(12, true));
  const at = 16 + 168 * 2;
  assert.equal(dv.getUint32(at, true), 3, "PACK SSET THEM in bank 1");
  assert.equal(String.fromCharCode(...b1.subarray(at + 4, at + 8)), "PACK");
  const off0 = dv.getUint32(16 + 24, true);
  assert.ok(off0 > at + 4 + 56 + 80 + 32, "the ADPCM after the chunks");
  assert.deepEqual(b1.subarray(off0, off0 + 20), bs[0].data ? bs[0].data.subarray(0, 20) : P.adpcmEncode(bs[0].pcm).subarray(0, 20));
  const ssAt = at + 4 + 8 + 56 + 8;
  assert.deepEqual([b1[ssAt], b1[ssAt + 3] << 24 >> 24, b1[ssAt + 8], b1[ssAt + 9], b1[ssAt + 10], b1[ssAt + 11], b1[ssAt + 12]], [16, -3, 1, 2, 4, 0, 0xFF]);
  assert.ok(b2, "the overlay in bank 2"); const d2 = new DataView(b2.buffer);
  assert.equal(d2.getUint16(6, true), 0, "bank 2: no breaks, the overlay alone");
  assert.equal(String.fromCharCode(...b2.subarray(16 + 4, 16 + 8)), "OVLY");
  console.log("chpk: v2 banks");
}
// the layer (docs/PRD_LAYER.md 6): loops (the first the overlay's), one-shots and the pads: through the .chpk and back,
// into the FM-1's banks for INFO 5, and left out for a 1.7 (INFO 3, 4)
{
  const bs = [brk("AMEN", 40000), brk("THINK", 30000)];
  const meta = { id: P.uuid(), name: "layer", author: "me" };
  const bank = P.buildBank(bs);
  const ov = { rate: 16000, len: 30000, bpm: 170, bars: 4, data: new Uint8Array(15000).fill(0x11) };
  const loops = [{ name: "bass", rate: 16000, len: 30000, bpm: 170, bars: 4, auto: true, quant: "bar" },
    { name: "vox bed", rate: 11025, len: 20000, bpm: 170, bars: 8, level: 80, filter: -20, quant: "loop", data: new Uint8Array(10000).fill(0x22) }];
  const shots = [{ name: "bombaclot", rate: 16000, len: 9000, data: new Uint8Array(4500).fill(0x33), choke: 1, chromatic: true, root: 48, attack: 12, decayEnv: 40, sustain: 88, release: 64 },
    { name: "fill", rate: 22050, len: 30000, bpm: 170, data: new Uint8Array(15000).fill(0x44), cut: true, quant: "beat", mode: "gate", pitch: -3, decay: 4 }];
  const pads = P.factoryPads(); pads[5] = { ...P.padDefaults(8), mix: 0.7 };
  const pk = P.parsePack(P.buildPack({ meta, bank, overlay: ov, loopChunk: P.loopChunk(loops, true), shotChunk: P.shotChunk(shots), shotExtChunk: P.shotExtChunk(shots),
    padsChunk: P.padsChunk(pads) }));
  assert.equal(pk.loops.length, 2); assert.ok(pk.loops[0].fromOverlay && pk.loops[0].auto); assert.equal(pk.loops[0].data.length, 15000);
  assert.deepEqual([pk.loops[1].name, pk.loops[1].bars, pk.loops[1].level, pk.loops[1].filter, pk.loops[1].quant], ["VOX BED", 8, 80, -20, "loop"]);
  assert.deepEqual([pk.shots[0].name, pk.shots[0].choke, pk.shots[1].cut, pk.shots[1].mode, pk.shots[1].quant, pk.shots[1].pitch, pk.shots[1].decay, pk.shots[1].bpm],
    ["BOMBACLO", 1, true, "gate", "beat", -3, 4, 170]);
  assert.equal(pk.shots[1].data[0], 0x44);
  assert.deepEqual([pk.shots[0].chromatic, pk.shots[0].root, pk.shots[0].attack, pk.shots[0].decayEnv, pk.shots[0].sustain, pk.shots[0].release], [true, 48, 12, 40, 88, 64]);
  assert.equal(pk.pads[5].type, 8); assert.ok(Math.abs(pk.pads[5].mix - 0.7) < 1e-6); assert.equal(pk.pads[0].type, 1);
  assert.throws(() => P.parsePack(P.buildPack({ meta, bank, loopChunk: P.loopChunk(loops, true) })), /overlay/);
  const i5 = P.installImages(pk, 5), tags = (img) => {
    const d = new DataView(img.buffer, img.byteOffset), n = d.getUint16(6, true); let at = 16 + 168 * n; const c = d.getUint32(at, true), t = [];
    at += 4; for (let i = 0; i < c; i++) { const len = d.getUint32(at + 4, true); t.push(String.fromCharCode(...img.subarray(at, at + 4))); at += 8 + len + (-len & 3); } return t; };
  const all5 = [...tags(i5[0]), ...(i5[1] ? tags(i5[1]) : [])];
  for (const t of ["OVLY", "LOOP", "SHOT", "SHEX", "PADS"]) assert.ok(all5.includes(t), `INFO 5 gets ${t}`);
  assert.ok(tags(i5[0]).includes("PADS"), "PADS in bank 1");
  const all3 = [...tags(P.installImages(pk, 3)[0]), ...(P.installImages(pk, 3)[1] ? tags(P.installImages(pk, 3)[1]) : [])];
  assert.ok(all3.includes("OVLY") && !all3.includes("SHOT") && !all3.includes("SHEX") && !all3.includes("LOOP"), "a 1.7 gets the overlay alone");
  /* bank 1 also carries the pack's own chunks (PADS, 616 B, and more): when the layout's bank 1 is too full for them,
     a break moves to bank 2 (a pack that only failed once its own chunks were added, 26 Nov 2026) */
  { const three = [brk("A", 30000), brk("B", 30000), brk("C", 30000)], lens = three.map((b) => b.pcm.length);
    const caps = [P.bankSize(lens) + 200, 200000], pk3 = P.parsePack(P.buildPack({ meta, bank: P.buildBank(three), padsChunk: new Uint8Array(P.PADS_BYTES) }));
    assert.equal(P.packLayout(lens, caps)[0], 3, "the layout alone: all three in bank 1");
    const [b1, b2] = P.installImages(pk3, 5, caps);
    assert.ok(b1.length <= caps[0] && b2 && new DataView(b2.buffer, b2.byteOffset).getUint16(6, true) === 1, "one break moved to bank 2, the pads fit"); }
  /* too much: the room for the breaks taken */
  const big = Array.from({ length: 16 }, (_, i) => ({ name: "s" + i, rate: 22050, len: 44100, data: new Uint8Array(22050) }));
  assert.throws(() => P.parsePack(P.buildPack({ meta, bank, shotChunk: P.shotChunk(big) })), /don't fit/);
  console.log("chpk: the layer");
}

/* 2.0's fills went on 6 Dec 2026: a pack made while they were there (with a FILL chunk) still reads, and neither its
   file nor the FM-1 gets the chunk again */
{
  const meta = { id: P.uuid(), name: "old fills", author: "me" };
  const bank = P.buildBank([brk("AMEN", 40000)]);
  const file = P.buildPack({ meta, bank, extra: [{ tag: "FILX", data: new Uint8Array([1, 0, 0, 0, 9, 9, 9, 9]) }] });
  const at = Buffer.from(file).indexOf("FILX");
  assert.ok(at > 0);
  file.set([0x46, 0x49, 0x4C, 0x4C], at);                       /* "FILL" */
  new DataView(file.buffer, file.byteOffset).setUint32(12, P.crc32(file.subarray(16)), true);
  const pk = P.parsePack(file);
  assert.equal(pk.fills, undefined, "no fills any more");
  const tags = (img) => { const d = new DataView(img.buffer, img.byteOffset), n = d.getUint16(6, true); let at = 16 + 168 * n;
    const c = d.getUint32(at, true), t = []; at += 4;
    for (let i = 0; i < c; i++) { const len = d.getUint32(at + 4, true); t.push(String.fromCharCode(...img.subarray(at, at + 4))); at += 8 + len + (-len & 3); } return t; };
  const imgs = P.installImages(pk, 11), all = [...tags(imgs[0]), ...(imgs[1] ? tags(imgs[1]) : [])];
  assert.ok(!all.includes("FILL"), "the FM-1 gets no fills");
  const again = P.parsePack(P.buildPack({ ...pk, extra: pk.chunks }));
  assert.ok(!again.chunks.some((c) => c.tag === "FILL"), "a rebuilt pack drops the FILL chunk");
  console.log("chpk: an old pack's fills are dropped");
}

/* MATHCORE went on 6 Dec 2026: a pack made while it was there (SCNE, CHAN, GRUV, EVNT, GROO) still reads, and neither its
   file nor the FM-1 gets those chunks again; a key that played a fill (KMAP kind 3) is its effect pad */
{
  const meta = { id: P.uuid(), name: "old mathcore", author: "me" };
  const bank = P.buildBank([brk("AMEN", 40000)]);
  const olds = ["SCNE", "CHAN", "GRUV", "EVNT", "GROO"];
  const file = P.buildPack({ meta, bank, extra: olds.map((t, i) => ({ tag: "X" + t.slice(1), data: new Uint8Array(8).fill(i + 1) })) });
  olds.forEach((t) => { const at = Buffer.from(file).indexOf("X" + t.slice(1)); assert.ok(at > 0); file.set([...t].map((c) => c.charCodeAt(0)), at); });
  new DataView(file.buffer, file.byteOffset).setUint32(12, P.crc32(file.subarray(16)), true);
  const pk = P.parsePack(file);
  assert.equal(pk.scenes, undefined, "no scenes any more");
  assert.equal(pk.chain, undefined, "no chain any more");
  const tags = (img) => { const d = new DataView(img.buffer, img.byteOffset), n = d.getUint16(6, true); let at = 16 + 168 * n;
    const c = d.getUint32(at, true), t = []; at += 4;
    for (let i = 0; i < c; i++) { const len = d.getUint32(at + 4, true); t.push(String.fromCharCode(...img.subarray(at, at + 4))); at += 8 + len + (-len & 3); } return t; };
  const imgs = P.installImages(pk, 12), all = [...tags(imgs[0]), ...(imgs[1] ? tags(imgs[1]) : [])];
  for (const t of olds) assert.ok(!all.includes(t), `the FM-1 gets no ${t}`);
  const again = P.parsePack(P.buildPack({ ...pk, extra: pk.chunks }));
  for (const t of olds) assert.ok(!again.chunks.some((c) => c.tag === t), `a rebuilt pack drops ${t}`);
  const km = new Uint8Array(P.KMAP_BYTES); km[0] = 3; km[1] = 5;
  assert.deepEqual(P.readKeys(km)[0], { kind: "fx" }, "a fill key reads as its pad");
  console.log("chpk: an old pack's MATHCORE is dropped");
}

/* themes (CHOPPAH 1.9: GLO > PACK, K2): a pack may bring up to 8, the first its theme; THEM holds them 16 bytes
   each and then 16 zero bytes, so a pack of one theme is the 32 bytes 1.7 and 1.8 read, unchanged */
{
  const id = P.uuid();
  const them = (meta) => P.deviceChunks(P.checkMeta(meta), 1, null, null).bank1.find((c) => c.tag === "THEM").data;
  const count = (d) => { let n = 1; for (; n < 8 && 16 * (n + 1) <= d.length; n++) if (d.subarray(16 * n, 16 * n + 16).every((b) => !b)) break; return n; };
  const one = them({ id, name: "ONE", theme: { hi: "#00ffaa" } });
  assert.equal(one.length, 32, "one theme: 32 bytes, as before");
  assert.equal(count(one), 1, "the FM-1 counts one");
  const black = { bg: "#000000", panel: "#000000", text: "#000000", dim: "#000000", hi: "#000000", mid: "#000000", wave: "#000000", warn: "#000000" };
  const m = P.checkMeta({ id, name: "THREE", themes: [{ name: "ragga", hi: "#ffd21e" }, black, { hi: "#7ad0ff" }] });
  assert.equal(m.themes.length, 3);
  assert.equal(m.theme.hi, "#ffd21e", "the first is the pack's theme");
  assert.equal(m.themes[0].name, "RAGGA");
  assert.equal(m.theme.name, undefined, "theme keeps its colours only");
  const three = them(m);
  assert.equal(three.length, 64);
  assert.equal(count(three), 3, "an all-black theme isn't taken for the end");
  assert.deepEqual(three.subarray(0, 16), them({ id, name: "X", theme: { hi: "#ffd21e" } }).subarray(0, 16), "theme 1 as a 1.8 FM-1 reads it");
  assert.equal(P.checkMeta({ id, name: "X", themes: [{ hi: "#ffd21e" }] }).themes, undefined, "one theme: no themes list");
  console.log("chpk: themes");
}
// ARP's black keys (PRD_LAYER 3.7, CHOPPAH 1.9): the KMAP chunk through the .chpk and to the FM-1; without a map the
// install sends the loops, then the shots, on the first keys; a loop or shot taken out moves the keys after it
{
  const bs = [brk("AMEN", 40000)], bank = P.buildBank(bs), meta = { id: P.uuid(), name: "keys", author: "me" };
  const loops = [{ name: "bass", rate: 11025, len: 20000, bpm: 170, bars: 4, data: new Uint8Array(10000).fill(1) }];
  const shots = [0, 1, 2].map((i) => ({ name: `s${i}`, rate: 16000, len: 4000, data: new Uint8Array(2000).fill(2 + i) }));
  const keys = P.fxKeys(); keys[0] = { kind: "loop", index: 0 }; keys[4] = { kind: "shot", index: 2 }; keys[10] = { kind: "off" };
  const kc = P.keysChunk(keys);
  assert.equal(kc.length, P.KMAP_BYTES);
  assert.deepEqual([kc[0], kc[1], kc[16], kc[17], kc[28], kc[29], kc[40], kc[8], kc[9]], [1, 0, 2, 2, 0, 7, 4, 0, 2], "kind, index; a pad its key's own");
  const parts = { meta, bank, loopChunk: P.loopChunk(loops), shotChunk: P.shotChunk(shots) };
  const pk = P.parsePack(P.buildPack({ ...parts, keysChunk: kc }));
  assert.deepEqual(pk.keys, keys, "KMAP back as written");
  const tag1 = (img) => { const d = new DataView(img.buffer, img.byteOffset), n = d.getUint16(6, true); let at = 16 + 168 * n; const c = d.getUint32(at, true), t = {};
    at += 4; for (let i = 0; i < c; i++) { const len = d.getUint32(at + 4, true); t[String.fromCharCode(...img.subarray(at, at + 4))] = img.subarray(at + 8, at + 8 + len); at += 8 + len + (-len & 3); } return t; };
  assert.deepEqual(tag1(P.installImages(pk, 5)[0]).KMAP, kc, "INFO 5: the map in bank 1");
  assert.ok(!tag1(P.installImages(pk, 3)[0]).KMAP, "a 1.7: no map");
  const none = P.parsePack(P.buildPack(parts));
  assert.equal(none.keys, null);
  assert.deepEqual(P.readKeys(tag1(P.installImages(none, 5)[0]).KMAP), P.defaultKeys(1, 3), "no map: the loops, then the shots, on the first keys");
  assert.deepEqual(P.defaultKeys(1, 3).slice(0, 5).map((k) => k.kind + (k.index ?? "")), ["loop0", "shot0", "shot1", "shot2", "fx"]);
  assert.ok(!tag1(P.installImages(P.parsePack(P.buildPack({ meta, bank })), 5)[0]).KMAP, "no layer, no map: each key its pad");
  assert.deepEqual(P.keysWithout(keys, "shot", 1)[4], { kind: "shot", index: 1 }, "S3 is S2 once S2 is out");
  assert.deepEqual(P.keysWithout(keys, "shot", 2)[4], { kind: "fx" }, "its own shot out: the key's pad");
  assert.deepEqual(P.keysReordered(keys, "shot", [2, 0, 1])[4], { kind: "shot", index: 0 }, "reordered: it follows its shot");
  assert.throws(() => P.parsePack(P.buildPack({ ...parts, keysChunk: new Uint8Array(40) })), /KMAP/);
  console.log("chpk: the black keys");
}

// The pack's sound and patterns (CHOPPAH 1.11, PRD_PACKS §3.5): FXCH, SLCE, PATN through the .chpk and into bank 1 for an
// FM-1 of INFO 10 (none for older ones); read as objects, written back over the bytes they came from
{
  const bs = [brk("AMEN", 40000)], bank = P.buildBank(bs), meta = { id: P.uuid(), name: "sound", author: "me" };
  const snd = new Uint8Array(P.SOUND_BYTES), dv = new DataView(snd.buffer);
  snd[0] = 9; snd[1] = 1; dv.setFloat32(4, 0.25, true); dv.setFloat32(16, 0.5, true);   /* slot 1: DELAY, on */
  snd[20] = 12; snd[21] = 1; dv.setFloat32(116 + 80 + 76 - 76, 0.3, true); snd[116 + 80 + 76] = 2;   /* slot 2: MB COMP, MID solo */
  dv.setFloat32(80, 0.8, true); dv.setFloat32(84, -0.2, true); snd[100] = 2;
  snd[580] = 14; snd[581] = 1; dv.setFloat32(596, 0.6, true);                         /* slot 5: BAND GATE, on */
  const F = P.FXCH_LEGACY_BYTES, X = F + P.SLCE_BYTES;                                 /* SLCE at 852, the DUB extension after it */
  snd[X] = 1; snd[X + 1] = 2;
  dv.setFloat32(X + 8 + 4, 0.72, true);                                            /* DUB slot 1: independent snapshot */
  snd[F] = 4; dv.setInt8(F + 1, -5); snd[F + 2] = 3; snd[F + 3] = 2;                   /* key 1: 2 slices, -5, REVERSE */
  snd[F + 64 + 4] = 6; snd[F + 64 + 5] = 40; snd[F + 64 + 7] = 90;                    /* slice 2: ECHO 40 %, level 90 */
  snd[F + 128] = 2; dv.setFloat32(F + 136, -0.5, true);                               /* the pads: roll 1 at 1/16, decay */
  const { fxch, slce } = P.soundChunks(snd);
  const img = new Uint8Array(P.PATN_TABLE + 4 * 3), iv = new DataView(img.buffer);
  iv.setUint32(0, P.PATN_MAGIC, true); iv.setUint32(4, 3, true);
  for (let i = 0; i < 16; i++) img[16 + 16 * i + 5] = 0xFF;
  iv.setUint16(16 + 16 + 2, 3, true); img[16 + 16 + 4] = 2; img[16 + 16 + 5] = 2; img[16 + 16 + 6] = 1; iv.setUint16(16 + 16 + 8, 0x1111, true);
  img.set([0, 0, 1, 4, 60, 0, 2, 4, 120, 0, 1, 9], P.PATN_TABLE);
  const pk = P.parsePack(P.buildPack({ meta, bank, fxchChunk: fxch, slceChunk: slce, patnChunk: new Uint8Array([...img, 9, 9, 9, 9]) }));
  assert.deepEqual(pk.fxChain.slots.map((s) => s.name), ["DELAY", "MB COMP", "EMPTY", "EMPTY", "BAND GATE", "EMPTY"], "six slots");
  assert.ok(Math.abs(pk.fxChain.slots[4].mix - 0.6) < 1e-6);
  assert.equal(P.readFxChain(P.fxChainChunk({ slots: [{}, {}, {}, {}, {}, { type: 9, on: 1 }] }, fxch)).slots[5].name, "DELAY", "slot 6 written");
  assert.equal(pk.fxChain.slots[0].p[0], 0.25); assert.equal(pk.fxChain.slots[1].mb.solo, 2);
  assert.ok(Math.abs(pk.fxChain.wet - 0.8) < 1e-6); assert.equal(pk.fxChain.dub.div, 2);
  assert.equal(pk.fxChain.dubInstances[0].preset, 2); assert.ok(Math.abs(pk.fxChain.dubInstances[0].feedback - 0.72) < 1e-6);
  assert.deepEqual(pk.slices.keys[0], { len: 4, slices: 2, pitch: -5, start: 3, mode: 2, modeName: "REVERSE" });
  assert.deepEqual(pk.slices.slicefx[1], { type: 6, name: "ECHO", amount: 40, tone: 0, level: 90 });
  assert.equal(pk.slices.pads.roll_div[0], 2); assert.equal(pk.slices.pads.roll_decay, -0.5);
  assert.equal(pk.patterns.events, 3); assert.equal(pk.patterns.patterns[1].bars, 2);
  assert.equal(pk.patterns.patterns[1].next, 2); assert.equal(pk.patterns.patterns[1].take, true);
  assert.equal(pk.patterns.patterns[0].next, null); assert.equal(pk.patnChunk.length, img.length, "PATN cut to its events");
  assert.ok(P.hasPatterns(pk.patnChunk));
  const fxRound = P.fxChainChunk(pk.fxChain, fxch), fxRead = P.readFxChain(fxRound);
  assert.deepEqual([...fxch.subarray(P.FXCH_LEGACY_BYTES)], [...snd.subarray(X)], "the DUB extension read from after SLCE");
  assert.deepEqual([...slce], [...snd.subarray(F, X)], "SLCE read from a legacy client's place");
  assert.ok(Math.abs(fxRead.dubInstances[0].feedback - 0.72) <= 1 / 255, "DUB extension back as read, on the device's 1/255 grid");
  assert.deepEqual([...P.fxChainChunk(fxRead, fxRound)], [...fxRound], "a second round trip changes nothing");
  assert.ok(Math.abs(fxRead.slots[0].p[0] - fxRead.dubInstances[0].division / 7) < 1e-6,
    "legacy DUB time is canonical with its extended instance snapshot");
  {   /* short DUB times round-trip in the extension; the legacy prefix falls back to 1/16 */
    const short = P.readFxChain(fxRound);
    short.dubInstances[0].division = 8;                    /* 1 ms */
    short.dubInstances[6].division = 25;                   /* 80 ms */
    const shortBytes = P.fxChainChunk(short, fxRound), shortRead = P.readFxChain(shortBytes), sdv = new DataView(shortBytes.buffer);
    assert.deepEqual([shortRead.dubInstances[0].division, shortRead.dubInstances[6].division], [8, 25],
      "DUB's 1 ms and 80 ms choices are preserved in the extension");
    assert.equal(sdv.getFloat32(4, true), 0, "a chain DUB's legacy time maps a custom ms choice to 1/16");
    assert.equal(shortBytes[100], 0, "the DUB pad's legacy time maps a custom ms choice to 1/16");
  }
  assert.equal(P.readFxChain(fxch.slice(0, P.FXCH_LEGACY_BYTES)).dubInstances, undefined, "legacy FXCH remains readable");
  assert.deepEqual([...P.slicesChunk(pk.slices, slce)], [...slce], "SLCE back as read");
  const ed = P.readSlices(P.slicesChunk({ keys: [{ pitch: 40, mode: "ONE SHOT" }], slicefx: [{ type: "VERB", level: 300 }] }, slce));
  assert.deepEqual([ed.keys[0].pitch, ed.keys[0].mode, ed.slicefx[0].name, ed.slicefx[0].level], [12, 3, "VERB", 100], "edits held in range");
  {   /* a DELAY slot's p / mix, or the DUB pad's dub, edited over an extended FXCH: the edit is the DUB's, the rest kept */
    const ed1 = P.readFxChain(P.fxChainChunk({ slots: [{ p: [3 / 7, 0.5, 0.3], mix: 0.2 }] }, fxch)).dubInstances[0];
    assert.deepEqual([ed1.division, ed1.preset], [3, 2], "slot 1's DUB takes its edited time, keeps its preset");
    assert.ok(Math.abs(ed1.feedback ** 2 - 0.5 * 0.95) <= 2 / 255 && Math.abs(ed1.tone - 0.3) <= 1 / 255 && Math.abs(ed1.mix - 0.2) <= 1 / 255,
      "slot 1's DUB takes its edited feedback (1.11's DELAY: p[1] x 95 % a left / right pair, the DUB's two echoes), tone and mix");
    const top = P.readFxChain(P.fxChainChunk({ slots: [{ p: [3 / 7, 1, 0.3] }] }, fxch));
    assert.ok(Math.abs(top.dubInstances[0].feedback ** 2 - 0.95) <= 2 / 255 && Math.abs(top.slots[0].p[1] - 1) <= 1 / 255,
      "a 1.11 DELAY's full FEEDBACK (95 % a pair) is the DUB's root of it, and back");
    assert.equal(top.dubInstances[0].safe, 0, "SAFE off for it (1.11 had none: 95 % a pair, not SAFE's 95 % an echo)");
    const fc = P.readFxChain(fxch);
    fc.dub = { ...fc.dub, div: 3, fb: 0.4 };
    const ed2 = P.readFxChain(P.fxChainChunk(fc, fxch));
    assert.equal(ed2.dubInstances[6].division, 4, "the DUB pad's edited div (its fourth, 3/8) reaches its snapshot");
    assert.ok(Math.abs(ed2.dubInstances[6].feedback ** 2 - 0.4) <= 2 / 255 && ed2.dub.div === 3, "and its feedback");
  }
  {   /* a 1.11 FXCH (852 B) made a v2 one: its DELAY and DUB pad as 1.11 played them (no drive, no loop filter, no
       feedback pan or modulation: 1.11's delay had none), not CLASSIC DUB's colour */
    const old = fxch.slice(0, P.FXCH_LEGACY_BYTES), od = new DataView(old.buffer);
    od.setFloat32(4, 3 / 7, true); od.setFloat32(8, 1, true); od.setFloat32(12, 0.3, true); od.setFloat32(16, 0.35, true);
    od.setFloat32(436 + 4, 0.5, true);   /* LOW CUT 0.5: 1.11's one-pole at 20 x 2^(0.5 x 5.644) = 141 Hz */
    old[100] = 1; od.setFloat32(104, 0.6, true); od.setFloat32(108, 0.5, true); od.setFloat32(112, 0.4, true);
    const v2 = P.readFxChain(P.fxChainChunk(P.readFxChain(old))), s1 = v2.dubInstances[0], pd = v2.dubInstances[6];
    assert.deepEqual([s1.division, s1.drive, s1.filterMode, s1.modDepth, pd.division, pd.drive, pd.filterMode, pd.modDepth],
      [3, 0, 2, 0, 2, 0, 0, 0], "no colour 1.11 didn't have (the slot's LOW CUT a high-pass)");
    const hz = 40 * 2 ** (s1.cutoff * 7.6439);   /* (the DUB's cutoff: 40 x 2^(c x 7.6439) Hz) */
    assert.ok(Math.abs(hz / 141.4 - 1) < 0.03, `LOW CUT at 1.11's frequency (${hz.toFixed(1)} Hz, want 141)`);
    assert.ok(Math.abs(s1.feedbackPan - 0.5) <= 1 / 255 && Math.abs(s1.feedback ** 2 - 0.95) <= 2 / 255 && Math.abs(s1.mix - 0.35) <= 1 / 255 &&
      Math.abs(pd.feedback ** 2 - 0.6) <= 2 / 255 && Math.abs(pd.mix - 0.4) <= 1 / 255, "its CORE kept (1.11's pair decay over two DUB echoes, SEND as MIX)");
    assert.deepEqual([s1.safe, pd.safe], [0, 1], "SAFE off only where its 95 % would cut 1.11's tail (the slot's 95 % a pair)");
  }
  {   /* a new FXCH (no base, not a 1.11 read): a DELAY put in is CLASSIC DUB, with its colour */
    const nu = P.readFxChain(P.fxChainChunk({ slots: [{ type: 9 }] })).dubInstances;
    assert.deepEqual([nu[0].division, nu[0].filterMode, nu[6].filterMode], [2, 1, 1], "CLASSIC DUB's 3/16 and low-pass");
    assert.ok([[nu[0].feedback, 0.88], [nu[0].tone, 0.78], [nu[0].mix, 0.85], [nu[0].drive, 0.25], [nu[6].drive, 0.25]]
      .every(([v, w]) => Math.abs(v - w) <= 1 / 255), "88 % feedback, 78 % tone, 85 % mix, its drive");
  }
  const fx2 = P.readFxChain(P.fxChainChunk({ slots: [{ type: 8, mix: 7 }] }, fxch));
  assert.deepEqual([fx2.slots[0].name, fx2.slots[0].mix, fx2.slots[1].name], ["REVERB", 1, "MB COMP"]);
  const tags = (b) => { const d = new DataView(b.buffer, b.byteOffset), n = d.getUint16(6, true); let at = 16 + 168 * n; const c = d.getUint32(at, true), t = {};
    at += 4; for (let i = 0; i < c; i++) { const len = d.getUint32(at + 4, true); t[String.fromCharCode(...b.subarray(at, at + 4))] = b.subarray(at + 8, at + 8 + len); at += 8 + len + (-len & 3); } return t; };
  const t10 = tags(P.installImages(pk, 10)[0]);
  assert.deepEqual([...t10.FXCH], [...fxch.subarray(0, P.FXCH_LEGACY_BYTES)], "INFO 10 gets the legacy FXCH prefix");
  assert.deepEqual([...t10.SLCE], [...slce]); assert.deepEqual([...t10.PATN], [...img]);
  const t13 = tags(P.installImages(pk, 13)[0]);
  assert.deepEqual([...t13.FXCH], [...fxch], "INFO 13 keeps the DUB instance extension");
  const t9 = tags(P.installImages(pk, 9)[0]);
  assert.ok(!t9.FXCH && !t9.SLCE && !t9.PATN, "an FM-1 before 1.11: none of them");
  const bad = img.slice(); bad[16 + 16 + 5] = 40;
  assert.throws(() => P.parsePack(P.buildPack({ meta, bank, patnChunk: bad })), /next pattern/);
  assert.throws(() => P.parsePack(P.buildPack({ meta, bank, fxchChunk: new Uint8Array(580) })), /FXCH/);
  assert.equal(P.hasPatterns(P.patternsChunk(img.map((v, i) => (i >= 16 && i < 272 && (i - 16) % 16 !== 5 ? 0 : v)).subarray(0, 272).map((v, i) => i === 4 ? 0 : v))), false);
  console.log("chpk: the pack's sound and patterns");
}
