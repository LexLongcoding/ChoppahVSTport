// SPDX-License-Identifier: MPL-2.0
// app/site/snapshot.js (docs/PRD_PACKS.md §10.12): the file (the backup image and its CHSM / BNK1 / BNK2 sections, every
// part checked), the identity's firmware, and capture / restoreTo end to end against a stand-in FM-1: CHOPPAH's own
// SysEx (fm1link.js READ, BEGIN..COMMIT, DELETE: tests/page_send/fake_fm1.js's rules) and fm1-base's backup protocol
// (device/backup.c: the identity, the backup frames, the restore's reads, the question, the answer). With
// SNAPSHOT_IMAGE=FILE (tests/snapshot.sh: the host simulator's own backup) that real image reads too.
//   node tests/snapshot.test.mjs
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import * as S from "../app/site/snapshot.js";
import { FM1Link } from "../app/site/fm1link.js";
import * as P from "../app/site/chpk.js";

const le32 = (v) => [v & 255, (v >>> 8) & 255, (v >>> 16) & 255, (v >>> 24) & 255];
/* an image as device/backup.c makes it */
function image(objs, flags = 0) {
  const head = [...S.MAGIC, 1, 0, objs.length, 0, ...le32(flags)];
  const out = [...head, ...le32(S.crc32(Uint8Array.from(head)))];
  for (const { obj, data } of objs) out.push(obj & 255, obj >> 8, data.length & 255, data.length >> 8, ...le32(S.crc32(data)), ...data);
  out.push(...le32(S.crc32(Uint8Array.from(out))));
  return Uint8Array.from(out);
}
const sl = (len) => Array.from({ length: 17 }, (_, i) => Math.round(i * len / 16));
const bytes = (n, seed) => Uint8Array.from({ length: n }, (_, i) => (i * 31 + seed) & 255);

/* the file */
const objs = [{ obj: 0, data: bytes(900, 1) }, { obj: 3, data: bytes(2180, 2) }, { obj: 4, data: bytes(1604, 3) }, { obj: 5, data: bytes(1520, 4) }];
const img = image(objs);
assert.equal(S.parseImage(img).objs.length, 4);
const bank = P.buildBank([{ name: "AMEN", bpm: 136, rate: 22050, len: 4000, slices: sl(4000), data: new Uint8Array(2000).fill(0x11) }]);
const file = S.makeSnapshot({ image: img, meta: { firmware: { identity: "FM-1_86011000", name: "CHOPPAH 1.10" }, pack: null, breaks: [] }, banks: [bank, null] });
const back = S.readSnapshot(file);
assert.deepEqual(back.image, img);
assert.deepEqual(back.banks[0], bank);
assert.equal(back.banks[1], null);
assert.equal(back.meta.firmware.identity, "FM-1_86011000");
assert.match(S.summary(back), /settings, patterns, MATHCORE scenes \(until 6 Dec 2026\), the pack's state, keys and layer/);
{ /* version 2 (MATHCORE gone, 6 Dec 2026): the settings, the patterns and the pack's state; version 1 still reads */
  const v2 = image(objs.filter((o) => o.obj !== 4)); v2[4] = 2;
  const head = v2.subarray(0, 12), dv = new DataView(v2.buffer, v2.byteOffset);
  dv.setUint32(12, S.crc32(head), true);
  const all = v2.subarray(0, v2.length - 4); dv.setUint32(v2.length - 4, S.crc32(all), true);
  const p2 = S.parseImage(v2);
  assert.deepEqual([p2.version, p2.objs.map((o) => o.obj)], [2, [0, 3, 5]]);
  assert.equal(S.parseImage(img).version, 1);
}
for (const at of [5, 100, img.length + 20, file.length - 3]) {            /* a byte changed anywhere: refused */
  const bad = file.slice(); bad[at] ^= 1;
  assert.throws(() => S.readSnapshot(bad), (e) => e.code === "file", `byte ${at}`);
}
assert.throws(() => S.readSnapshot(img), /without a snapshot's notes/);   /* a plain backup: the Backup page's */

/* the identity */
assert.deepEqual(S.firmwareOf("FM-1_86010902"), { release: "1.9.2" });
assert.deepEqual(S.firmwareOf("FM-1_86011000"), { release: "1.10" });
assert.deepEqual(S.firmwareOf("FM-1_8600"), { dev: true });
assert.equal(S.firmwareOf("FM-1_0000100"), null);
assert.ok(S.sameFirmware({ identity: "FM-1_86011000", name: "x" }, { identity: "FM-1_86011000", name: "y" }));
assert.ok(!S.sameFirmware({ identity: "FM-1_8600", name: "CHOPPAH DEV a" }, { identity: "FM-1_8600", name: "CHOPPAH DEV b" }));
assert.ok(!S.sameFirmware({ identity: "FM-1_86010902" }, { identity: "FM-1_86011000" }));

/* --- a stand-in FM-1: CHOPPAH's SysEx and the backup protocol, behind a fake Web MIDI --- */
function unpack7cs(p) { const o = []; for (let i = 0; i < p.length; i += 8) for (let j = 1; j < 8 && i + j < p.length; j++) o.push(p[i + j] | ((p[i] >> (j - 1)) & 1) << 7); return Uint8Array.from(o); }
function pack7cs(b) { const o = []; for (let i = 0; i < b.length; i += 7) { const g = b.subarray(i, i + 7); let hi = 0; g.forEach((v, j) => { hi |= (v >> 7) << j; }); o.push(hi, ...Array.from(g, (v) => v & 0x7F)); } return o; }
function fm1({ identity = "FM-1_86011000", name = "CHOPPAH 1.10", saved = objs, answer = "yes", playing = false } = {}) {
  const st = { banks: [new Uint8Array(0), new Uint8Array(0)], saved, restored: null, asked: 0, playing, staging: null, beginN: 0 };
  const listeners = new Set();
  const input = { name: "CHOPPAH FM-1", state: "connected", onmidimessage: null,
    addEventListener: (_, f) => listeners.add(f), removeEventListener: (_, f) => listeners.delete(f) };
  const emit = (d) => setTimeout(() => { const e = { data: Uint8Array.from(d) }; if (input.onmidimessage) input.onmidimessage(e); listeners.forEach((f) => f(e)); }, 1);
  const reply = (cmd, code, data = []) => emit([0xF0, 0x7D, 0x43, 0x48, 0x40 | cmd, code, ...pack7cs(Uint8Array.from(data)), 0xF7]);
  const rd32 = (d, i) => (d[i] | d[i + 1] << 8 | d[i + 2] << 16 | d[i + 3] << 24) >>> 0;
  let rs = null;                                     /* a restore: {len, crc, got, at} */
  const output = { name: "CHOPPAH FM-1", state: "connected", id: "o", send(m) {
    const d = Uint8Array.from(m);
    if (d[1] === 0x7D && d[2] === 0x53) { if (d[4] === 1) emit([0xF0, 0x7D, 0x53, 0x52, 1, 1, ...[...name].map((c) => c.charCodeAt(0)), 0xF7]); return; }
    if ([...S.HS_QUERY].every((x, i) => x === d[i]) || [...S.HS_FULL].every((x, i) => x === d[i])) { emit(S.identityReply(identity)); return; }
    if (d[1] === 0x7D) {                               /* CHOPPAH's: INFO, READ, BEGIN, DATA, COMMIT, DELETE */
      const cmd = d[4] & 15, k = d[4] >> 4 & 3, u = unpack7cs(d.subarray(5, d.length - 1)), b = st.banks;
      if (cmd === 1) {
        const n = (x) => (x.length ? 1 : 0);
        const v = [8 | (st.playing ? 1 : 0) << 8 | (n(b[0]) + n(b[1])) << 16 | 63 << 24, P.BANK_CAPS[0], b[0].length, 2 | n(b[0]) << 8 | n(b[1]) << 16, P.BANK_CAPS[1], b[1].length];
        return reply(d[4], 0, v.flatMap(le32));
      }
      if (cmd === 5) { const off = rd32(u, 0), cnt = rd32(u, 4); return reply(d[4], 0, [...u.subarray(0, 4), ...b[k].subarray(off, off + cnt)]); }
      if (cmd === 6) { b[k] = new Uint8Array(0); return reply(d[4], 0); }
      if (cmd === 2) { st.beginN++; st.staging = new Uint8Array(rd32(u, 0)); return reply(d[4], 0); }
      if (cmd === 3) { st.staging.set(u.subarray(4), rd32(u, 0)); return reply(d[4], 0, [...u.subarray(0, 4)]); }
      if (cmd === 4) { st.staging.set(u.subarray(0, 16)); b[k] = st.staging; return reply(d[4], 0); }
      return;
    }
    const f = S.parseFrame(d);                          /* the backup protocol (the update's framing) */
    if (f && f.cmd === S.BU_REQ) {
      const im = image(st.saved);
      for (let at = 0; at < im.length; at += 128) emit(devFrame(S.BU_REQ, [...le32(at), ...im.subarray(at, at + 128)]));
      emit(devFrame(S.BU_END, [...le32(im.length), ...le32(S.crc32(im)), 0, 0]));
      return;
    }
    if (f && f.cmd === S.RS_REQ) {
      if (st.playing) { emit(request(S.FAIL_ADDR | 10, 8)); return; }
      rs = { len: rd32(f.body, 0), crc: rd32(f.body, 4), got: new Uint8Array(rd32(f.body, 0)), at: 0 };
      emit(request(0, Math.min(256, rs.len)));
      return;
    }
    const r = respParse(d);                             /* the host's answer to a read */
    if (r && rs) {
      if (r.addr === S.ASK_ADDR) { st.asked++; emit(answer === "yes" ? (st.restored = S.parseImage(rs.got).objs, request(S.OK_ADDR, 8)) : request(S.FAIL_ADDR | 11, 8)); return; }
      if ((r.addr & 0xFF000000) >>> 0 >= S.OK_ADDR) { rs = null; return; }
      rs.got.set(r.data, r.addr); rs.at = r.addr + r.data.length;
      if (rs.at < rs.len) emit(request(rs.at, Math.min(256, rs.len - rs.at)));
      else if (S.crc32(rs.got) !== rs.crc) emit(request(S.FAIL_ADDR | 6, 8));
      else emit(request(S.ASK_ADDR, 8));
    }
  } };
  /* device -> host: a frame (pack7 of 00 59 cmd len24 body ~sum) and a read request (00 59 30 08 00 00 fl addr len24 ~sum) */
  function p7(data) { const out = []; let acc = 0, nb = 0; for (const x of data) { acc |= x << nb; nb += 8; while (nb >= 7) { out.push(acc & 0x7F); acc >>>= 7; nb -= 7; } } if (nb) out.push(acc & 0x7F); return out; }
  function u7(s) { const out = []; let acc = 0, nb = 0; for (const x of s) { acc |= (x & 0x7F) << nb; nb += 7; while (nb >= 8) { out.push(acc & 0xFF); acc >>>= 8; nb -= 8; } } return out; }
  function devFrame(cmd, body) { let s = 0; for (const x of body) s += x; const n = body.length; return [0xF0, ...p7([0, 0x59, cmd, n & 255, n >> 8 & 255, n >> 16 & 255, ...body, ~s & 255]), 0xF7]; }
  function request(addr, len) { const b = [0, ...le32(addr), len & 255, len >> 8 & 255, len >> 16 & 255]; let s = 0; for (const x of b) s += x; return [0xF0, ...p7([0, 0x59, 0x30, 8, 0, 0, ...b, ~s & 255]), 0xF7]; }
  function respParse(m) {
    const u = u7(m.subarray(1, m.length - 1));
    if (u.length < 15 || u[0] !== 0 || u[1] !== 0x59 || u[2] !== 0x30) return null;
    const addr = (u[7] | u[8] << 8 | u[9] << 16 | u[10] << 24) >>> 0, n = u[11] | u[12] << 8;
    return { addr, data: Uint8Array.from(u.slice(14, 14 + n)) };
  }
  const midi = { inputs: new Map([["i", input]]), outputs: new Map([["o", output]]) };
  return { st, midi };
}

/* capture: the identity, the objects, the banks byte for byte */
{
  const D = fm1();
  const pk = [P.buildBank([{ name: "THINK", bpm: 114, rate: 22050, len: 9000, slices: sl(9000), data: bytes(4500, 9) }]),
    P.buildBank([{ name: "AMEN", bpm: 136, rate: 16000, len: 6000, slices: sl(6000), data: bytes(3000, 7) }])];
  D.st.banks = pk.map((b) => b.slice());
  const link = await FM1Link.open(D.midi);
  const { bytes: snap, meta } = await S.capture(link, D.midi, () => {});
  assert.equal(meta.firmware.identity, "FM-1_86011000");
  assert.equal(meta.firmware.release, "1.10");
  assert.equal(meta.breaks.length, 2);
  const r = S.readSnapshot(snap);
  assert.deepEqual(r.banks[0], pk[0]); assert.deepEqual(r.banks[1], pk[1]);
  assert.deepEqual(r.objs.map((o) => o.obj), [0, 3, 4, 5]);

  /* restore onto another FM-1 of the same firmware with a different pack and settings: banks, then the objects */
  const E = fm1({ saved: [{ obj: 0, data: bytes(900, 50) }] });
  E.st.banks = [P.buildBank([{ name: "OTHER", bpm: 170, rate: 22050, len: 3000, slices: sl(3000), data: bytes(1500, 3) }]), new Uint8Array(0)];
  const l2 = await FM1Link.open(E.midi), seen = [];
  assert.equal(await S.restoreTo(l2, E.midi, snap, (k) => seen.push(k)), 0);
  assert.deepEqual(E.st.banks[0], pk[0]); assert.deepEqual(E.st.banks[1], pk[1]);
  assert.deepEqual(E.st.restored.map((o) => [o.obj, o.data.length]), objs.map((o) => [o.obj, o.data.length]));
  assert.ok(seen.includes("ask") && seen.includes("done"));

  /* HOME on the FM-1: DECLINED, the objects unchanged */
  const F = fm1({ answer: "no" });
  assert.equal(await S.restoreTo(await FM1Link.open(F.midi), F.midi, snap), S.DECLINED);
  assert.equal(F.st.restored, null);

  /* another firmware: refused before anything is written */
  const G = fm1({ identity: "FM-1_86010902", name: "CHOPPAH 1.9.2" });
  await assert.rejects(S.restoreTo(await FM1Link.open(G.midi), G.midi, snap), (e) => e.code === "firmware");
  assert.equal(G.st.beginN, 0);

  /* playing: refused before anything is written */
  const H = fm1({ playing: true });
  await assert.rejects(S.restoreTo(await FM1Link.open(H.midi), H.midi, snap), (e) => e.code === "playing");
  assert.equal(H.st.beginN, 0);
}

/* tests/page_send/fake_fm1.js at proto 8 (the stand-in the hub's pages are tested with): capture, then restore */
{
  const FAKE = readFileSync(new URL("./page_send/fake_fm1.js", import.meta.url), "utf8");
  globalThis.window = globalThis;
  globalThis.FAULTS = { proto: 9, name: "CHOPPAH 1.10", askMs: 20 };
  new Function(FAKE)();
  const midi = await navigator.requestMIDIAccess({ sysex: true }), link = await FM1Link.open(midi);
  {                                      /* a recording on it: pattern 1, two bars, a key hit, its take's first */
    const r = new Uint8Array(272 + 8); r.set(globalThis.FM1.recs);
    r.set([2, 0, 0, 0], 4); r.set([0, 0, 2, 0, 2, 0xFF, 1, 0], 16);
    r.set([0, 0, 1, 3, 100, 0, 2, 3], 272);
    globalThis.FM1.recs = r;
  }
  const pk = P.buildBank([{ name: "THINK", bpm: 114, rate: 22050, len: 9000, slices: sl(9000), data: bytes(4500, 9) }]);
  await link.sendBank(0, pk);
  const { bytes: snap } = await S.capture(link, midi);
  const r = S.readSnapshot(snap);
  assert.deepEqual(r.banks[0], pk);
  assert.deepEqual(r.objs.map((o) => o.obj), [0, 3, 4, 5]);
  assert.equal(S.readRecs(r.recs).pats[0].bars, 2, "the recordings in the snapshot (RECS)");
  assert.match(S.summary(r), /1 recorded pattern/);
  const recsWere = globalThis.FM1.recs;
  globalThis.FM1.recs = new Uint8Array(272);
  await link.sendBank(0, null);
  assert.equal(await S.restoreTo(link, midi, snap), 0);
  assert.deepEqual(Array.from(globalThis.FM1.flash[0].subarray(0, pk.length)), Array.from(pk));
  assert.deepEqual(globalThis.FM1.restored, Array.from(r.image));
  assert.deepEqual(globalThis.FM1.recs, recsWere, "the recordings put back");
  delete globalThis.FAULTS;
}

/* the host simulator's own backup (tests/snapshot.sh) */
if (process.env.SNAPSHOT_IMAGE) {
  const real = new Uint8Array(readFileSync(process.env.SNAPSHOT_IMAGE));
  const p = S.parseImage(real);
  assert.deepEqual([p.version, p.objs.map((o) => o.obj)], [2, [0, 3, 5]], "APP_BACKUP_OBJS: settings, patterns, the pack's state (version 2)");
  assert.ok(p.objs[0].data.length > 0 && p.objs[1].data.length > 0, "the settings and patterns saved first (the tempo turned, not SAVEd)");
  const f = S.makeSnapshot({ image: real, meta: { firmware: { identity: "FM-1_8600", name: "CHOPPAH DEV" } } });
  assert.equal(S.readSnapshot(f).objs.length, 3);
  console.log(`snapshot: the host's image reads (${real.length} B)`);
}
console.log("snapshot: ok");
