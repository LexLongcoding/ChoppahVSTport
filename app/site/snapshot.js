// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Laurens (profikid), CHOPPAH; the backup protocol part: Copyright (C) 2026 Charles Vestal
//
// snapshot.js: a whole CHOPPAH saved to one file and put back (docs/PRD_PACKS.md §10.12), no DOM: the hub's snapshots
// (choppah.app/hub/snapshots) and tests/snapshot.test.mjs. What an FM-1 running CHOPPAH holds:
//   - its saved objects (app.h APP_BACKUP_OBJS: the settings, the 16 patterns, the pack's state: its LOOP settings,
//     keys and layer; MATHCORE's scenes too in a version 1 image, before 6 Dec 2026), over fm1-base's backup protocol (device/backup.c; fm1.toml backup = true, CHOPPAH 1.10 on, INFO version
//     8). Stopped, a backup saves what isn't saved yet first, so it is what the FM-1 has in RAM; playing, what is saved.
//     Never the panel's calibration (the unit's) nor the Bluetooth pairings (OBJ_BLE): a snapshot may be shared.
//   - the pack: its two banks byte for byte, read with fm1link.js READ and written back with its sendBank;
//   - the firmware it runs: its identity (the update's handshake: FM-1_86XXYYZZ a release X.Y.Z, FM-1_8600 a dev or
//     beta build) and name (HELLO). An FM-1 can't send its firmware back: the hub pins that build's package beside the
//     snapshot and flashes it first when the FM-1 runs another.
//
// The file (.chbk, the extension of CHOPPAH's backup page): the backup image as device/backup.c makes it (the magic
// "CHBK", u16 version, u16 count, u32 flags, u32 CRC-32 of those; each object: u16 id, u16 length, u32 CRC-32, the
// bytes; u32 CRC-32 of all before), then sections as fm1-base's backup page writes them (tag[4], u32 length, the bytes,
// u32 CRC-32 of the bytes):
//   CHSM  UTF-8 JSON: {format: 1, taken (ISO), flags, firmware: {identity, name, proto, version}, pack: {id, name,
//         author} or null, breaks: [{name, bpm, bank}]} (required, first)
//   BNK1  bank 1 as the FM-1 holds it (16 + its data); absent: the bank empty
//   BNK2  bank 2, the same
//   RECS  the recordings (CHOPPAH 1.10, INFO version 9: docs/PRD.md 8.4): the patterns' table and their events as
//         fm1link.js recordings() reads them; absent from an older FM-1's snapshot
// The backup page and the emulator's Load backup restore the image alone and leave the sections be.
// Restore: the banks first (each written, or emptied), then the recordings, then the image (the FM-1 checks it whole and asks RESTORE FROM
// USB?; SEL yes, HOME no), which reloads everything with the pack as it now is.

// --- the backup protocol (from fm1-base web/backup/index.html's "backup protocol" part, MPL-2.0) -------------------
export const HS_QUERY = [0xF0, 0x00, 0x32, 0x45, 0x00, 0x00, 0x00, 0x40, 0x7F, 0xF7];
export const HS_FULL = [0xF0, 0x00, 0x32, 0x45, 0x08, 0x00, 0x00, 0x40, 0x00, 0x7E, 0x01, 0xF7];
export const RS_REQ = 0x41, BU_REQ = 0x42, BU_END = 0x43;
export const OK_ADDR = 0xC0000000, ASK_ADDR = 0xC1000000, FAIL_ADDR = 0xCF000000;
export const MAGIC = [0x43, 0x48, 0x42, 0x4B];   /* "CHBK": app.h APP_BACKUP_MAGIC */
export const VERSION = 2;                        /* app.h APP_BACKUP_VERSION (2: MATHCORE's scenes out, 6 Dec 2026) */
export const VERSIONS = [1, 2];                  /* the images read (a 1 restores onto the firmware it was taken on) */
export const OBJS = { 0: "settings", 3: "patterns", 4: "MATHCORE scenes (until 6 Dec 2026)", 5: "the pack's state, keys and layer" };
export const ID_PREFIX = "FM-1_86";              /* fm1.toml id_prefix */
export const PLAYING = 10, DECLINED = 11;
const HEAD = 16, REC = 8, PAYLOAD_MAX = 3840, MAXDATA = 512;
export const DELAY = { poll: 500, idle: 10000, ask: 75000, first: 3000, hs: 1000, hsFull: 600 };
export const ERRORS = {
  1: "the file's size", 2: "the transfer (a piece of the file did not arrive)", 3: "the file's head",
  4: "a part's header", 5: "a part's check (a byte changed on the way)", 6: "the whole file's check",
  7: "erasing CHOPPAH's memory", 8: "writing CHOPPAH's memory", 9: "reading back what was written",
  10: "CHOPPAH is playing: stop it (PLAY) and try again", 11: "HOME was pressed on the FM-1",
  12: "writing the last step (CHOPPAH finishes it when it's switched on again)",
};

export function fail(code, msg) { const e = new Error(msg); e.code = code; return e; }

function pack7(data) {
  const out = []; let acc = 0, nb = 0;
  for (const b of data) { acc |= b << nb; nb += 8; while (nb >= 7) { out.push(acc & 0x7F); acc >>>= 7; nb -= 7; } }
  if (nb) out.push(acc & 0x7F);
  return out;
}
function unpack7(s) {
  const out = []; let acc = 0, nb = 0;
  for (const b of s) { acc |= (b & 0x7F) << nb; nb += 7; while (nb >= 8) { out.push(acc & 0xFF); acc >>>= 8; nb -= 8; } }
  return out;
}
const CRC_T = (() => {
  const t = new Uint32Array(256);
  for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; t[n] = c >>> 0; }
  return t;
})();
export function crc32(bytes, start = 0, end = bytes.length) {   /* zlib's */
  let c = 0xFFFFFFFF;
  for (let i = start; i < end; i++) c = CRC_T[(c ^ bytes[i]) & 0xFF] ^ (c >>> 8);
  return (c ^ 0xFFFFFFFF) >>> 0;
}
const u16 = (b, o) => b[o] | b[o + 1] << 8;
const u32 = (b, o) => (b[o] | b[o + 1] << 8 | b[o + 2] << 16 | b[o + 3] << 24) >>> 0;
const le32 = (v) => [v & 0xFF, (v >>> 8) & 0xFF, (v >>> 16) & 0xFF, (v >>> 24) & 0xFF];

/* a host message in the update's framing (felucca-bsp ota.c ota_take) */
export function frame(cmd, body) {
  const n = body.length; let s = 0;
  for (const b of body) s += b;
  return [0xF0, ...pack7([0x00, 0x59, cmd, n & 0xFF, (n >> 8) & 0xFF, 0, ...body, ~s & 0xFF]), 0xF7];
}
/* a device message -> {cmd, body} or null */
export function parseFrame(pkt) {
  if (pkt.length < 2 || pkt[0] !== 0xF0 || pkt[pkt.length - 1] !== 0xF7) return null;
  const u = unpack7(pkt.slice(1, -1));
  if (u.length < 7 || u[0] !== 0 || u[1] !== 0x59) return null;
  const n = u[3] | u[4] << 8 | u[5] << 16;
  if (n + 7 !== u.length) return null;
  let s = 0;
  for (let i = 6; i < 6 + n; i++) s += u[i];
  if ((~s & 0xFF) !== u[6 + n]) return null;
  return { cmd: u[2], body: u.slice(6, 6 + n) };
}
/* the answer to the device's read request (fm1_install.py response) */
export function response(addr, data, fl = 0) {
  const n = data.length;
  const body = [0x00, 0x59, 0x30, (n + 8) & 0xFF, ((n + 8) >> 8) & 0xFF, 0, fl, ...le32(addr), n & 0xFF, (n >> 8) & 0xFF, 0, ...data];
  let s = 0;
  for (let i = 6; i < body.length; i++) s += body[i];
  body.push(~s & 0xFF);
  return [0xF0, ...pack7(body), 0xF7];
}
export function parseRequest(pkt) {
  if (pkt.length < 2 || pkt[0] !== 0xF0 || pkt[pkt.length - 1] !== 0xF7) return null;
  const u = unpack7(pkt.slice(1, -1));
  if (u.length !== 15 || u[0] !== 0 || u[1] !== 0x59 || u[2] !== 0x30) return null;
  let s = 0;
  for (let i = 6; i < 14; i++) s += u[i];
  if ((~s & 0xFF) !== u[14]) return null;
  return { fl: u[6], addr: u32(u, 7), len: u[11] | u[12] << 8 | u[13] << 16 };
}
export function parseIdentity(pkt) {
  if (pkt.length < 2 || pkt[0] !== 0xF0 || pkt[pkt.length - 1] !== 0xF7) return null;
  const d = unpack7(pkt.slice(1, -1));
  if (d.length !== 34 || d[0] !== 0 || d[1] !== 0x59 || d[2] !== 0x11) return null;
  const z = d.indexOf(0, 6);
  const txt = String.fromCharCode(...d.slice(6, z < 0 || z > 33 ? 33 : z));
  return /^[^_]+_\d+$/.test(txt) ? txt : null;
}
/* the device's identity reply as the update loader / fm1-base sends it (for the stand-ins in the tests) */
export function identityReply(id) {
  const d = [0x00, 0x59, 0x11, 0, 0, 0, ...[...id].map((c) => c.charCodeAt(0))];
  while (d.length < 34) d.push(0);
  return [0xF0, ...pack7(d), 0xF7];
}

/* the backup image checked whole -> {version, flags, objs: [{obj, data}]}; throws (code "file") in plain words */
export function parseImage(image) {
  const bad = (m) => fail("file", m);
  if (image.length < HEAD + 4) throw bad("This file is too short to be a CHOPPAH snapshot.");
  if (MAGIC.some((b, i) => image[i] !== b)) throw bad("This file is not a CHOPPAH snapshot.");
  const ver = u16(image, 4), n = u16(image, 6), flags = u32(image, 8);
  if (u32(image, 12) !== crc32(image, 0, 12)) throw bad("This snapshot is damaged (its head).");
  if (!VERSIONS.includes(ver)) throw bad(`This snapshot is from another version of CHOPPAH's backup (version ${ver}).`);
  const objs = []; let pos = HEAD;
  for (let k = 0; k < n; k++) {
    if (pos + REC > image.length) throw bad("This snapshot is cut short.");
    const obj = u16(image, pos), ln = u16(image, pos + 2), crc = u32(image, pos + 4);
    pos += REC;
    if (ln > PAYLOAD_MAX || pos + ln + 4 > image.length) throw bad(`This snapshot is damaged (part ${k + 1}).`);
    if (crc32(image, pos, pos + ln) !== crc) throw bad(`This snapshot is damaged (part ${k + 1}: a byte changed).`);
    objs.push({ obj, data: image.subarray(pos, pos + ln) });
    pos += ln;
  }
  if (pos + 4 !== image.length || u32(image, pos) !== crc32(image, 0, pos)) throw bad("This snapshot is damaged (the whole file's check).");
  return { version: ver, flags, objs };
}
/* a file -> {image, sections: [{tag, data}]}; a damaged section throws */
export function split(file) {
  const bad = (m) => fail("file", m);
  let pos = HEAD;
  if (file.length >= HEAD) {
    const n = u16(file, 6);
    for (let k = 0; k < n && pos + REC <= file.length; k++) pos += REC + u16(file, pos + 2);
  }
  pos += 4;
  if (pos >= file.length) return { image: file.subarray(0, Math.min(pos, file.length)), sections: [] };
  const sections = []; let at = pos;
  while (at < file.length) {
    if (at + 8 > file.length) throw bad("This snapshot is damaged (a section is cut short).");
    const tag = String.fromCharCode(...file.subarray(at, at + 4)), ln = u32(file, at + 4);
    if (at + 8 + ln + 4 > file.length) throw bad(`This snapshot is damaged (its section ${tag} is cut short).`);
    const data = file.subarray(at + 8, at + 8 + ln);
    if (u32(file, at + 8 + ln) !== crc32(data)) throw bad(`This snapshot is damaged (its section ${tag}: a byte changed).`);
    sections.push({ tag, data });
    at += 8 + ln + 4;
  }
  return { image: file.subarray(0, pos), sections };
}
export function join(image, sections) {
  const parts = [image];
  for (const { tag, data } of sections) {
    const head = new Uint8Array(8);
    for (let i = 0; i < 4; i++) head[i] = tag.charCodeAt(i);
    head.set(le32(data.length), 4);
    parts.push(head, data, Uint8Array.from(le32(crc32(data))));
  }
  const out = new Uint8Array(parts.reduce((a, p) => a + p.length, 0));
  let o = 0;
  for (const p of parts) { out.set(p, o); o += p.length; }
  return out;
}

/* the identity (fm1ota.js handshake): HS_QUERY, then HS_FULL when the answer is NAME_ and three digits */
async function askId(link, query, ms) {
  if (!link.send(query)) return false;
  const end = Date.now() + ms;
  while (Date.now() < end) {
    const p = await link.read(end - Date.now());
    if (!p) break;
    const id = parseIdentity(p);
    if (id) return id;
  }
  return null;
}
export async function handshake(link, tries = 2) {
  link.drain();
  for (let t = 0; t < tries; t++) {
    const id = await askId(link, HS_QUERY, DELAY.hs);
    if (id === false) return null;
    if (id === null) continue;
    if (/^ota-/i.test(id) || !/^[^_]+_\d{3}$/.test(id)) return id;
    const full = await askId(link, HS_FULL, DELAY.hsFull);
    return full && full.split("_")[0] === id.split("_")[0] && full.startsWith(id) ? full : id;
  }
  return null;
}

/* the device's backup frames until its end frame -> {image, flags} (checked) */
export async function backup(link, onProgress = () => {}) {
  link.drain();
  link.send(frame(BU_REQ, MAGIC));
  const got = []; let last = Date.now(), first = true;
  for (;;) {
    const pkt = await link.read(DELAY.poll);
    if (!pkt) {
      if (link.lost) throw fail("lost", "The FM-1 was disconnected. Plug it in and try again.");
      if (Date.now() - last > (first ? DELAY.first : DELAY.idle))
        throw fail("stopped", first ? "CHOPPAH didn't answer the backup: update it to CHOPPAH 1.10 or later (Install, or the beta)."
          : "CHOPPAH stopped sending. Try again.");
      continue;
    }
    const f = parseFrame(pkt);
    if (!f) continue;
    last = Date.now();
    if (f.cmd === BU_REQ && f.body.length >= 4) {
      first = false;
      if (u32(f.body, 0) !== got.length) throw fail("lost", "A piece of the backup went missing on the way. Try again.");
      for (let i = 4; i < f.body.length; i++) got.push(f.body[i]);
      onProgress(got.length);
    } else if (f.cmd === BU_END && f.body.length >= 10) {
      const n = u32(f.body, 0), crc = u32(f.body, 4), status = f.body[8], flags = f.body[9];
      if (status) throw fail("flash", `CHOPPAH could not read its memory (status ${status}). Try again.`);
      const image = Uint8Array.from(got);
      if (n !== image.length || crc !== crc32(image)) throw fail("lost", "The backup arrived damaged. Try again.");
      parseImage(image);
      return { image, flags };
    }
  }
}

/* a checked image sent: the FM-1's reads answered until it reports -> 0 restored, else its code (PLAYING, DECLINED..) */
export async function restore(link, image, onEvent = () => {}) {
  parseImage(image);
  link.drain();
  link.send(frame(RS_REQ, [...le32(image.length), ...le32(crc32(image))]));
  let last = Date.now(), idle = DELAY.first, asked = 0;
  for (;;) {
    const pkt = await link.read(DELAY.poll);
    if (!pkt) {
      if (link.lost) throw fail("lost", "The FM-1 was disconnected. Nothing changed, unless CHOPPAH said RESTORED.");
      if (Date.now() - last > idle)
        throw fail("stopped", asked ? "CHOPPAH stopped asking for the snapshot. Nothing changed."
          : "CHOPPAH didn't answer the restore: update it to CHOPPAH 1.10 or later.");
      continue;
    }
    const r = parseRequest(pkt);
    if (!r) continue;
    last = Date.now(); idle = DELAY.idle; asked++;
    const top = (r.addr & 0xFF000000) >>> 0;
    if (top === OK_ADDR || top === FAIL_ADDR || top === ASK_ADDR) {
      link.send(response(r.addr, [0x73, 0x75, 0x63, 0x63, 0x65, 0x73, 0x73, 0], r.fl));   /* "success\0" */
      if (r.addr === ASK_ADDR) { idle = DELAY.ask; onEvent("ask"); continue; }
      return r.addr === OK_ADDR ? 0 : (r.addr & 0xFFFF) || 99;
    }
    if (r.len > MAXDATA || r.addr >= image.length) throw fail("badreq", `CHOPPAH asked for a part outside the snapshot (${r.addr.toString(16)}+${r.len}). Nothing changed.`);
    const data = Array.from(image.subarray(r.addr, r.addr + r.len));
    while (data.length < r.len) data.push(0);
    if (!link.send(response(r.addr, data, r.fl))) throw fail("lost", "The FM-1 was disconnected. Nothing changed.");
    onEvent("progress", Math.min(r.addr + r.len, image.length) / image.length);
  }
}

// --- CHOPPAH's snapshot -------------------------------------------------------------------------------------------
/* the firmware a package identity names: {release: "1.9.2"} (FM-1_86XXYYZZ), {dev: true} (FM-1_8600), or null */
export function firmwareOf(identity) {
  const s = String(identity || "");
  if (!s.startsWith(ID_PREFIX)) return null;
  const d = s.slice(ID_PREFIX.length);
  if (d === "00") return { dev: true };
  const m = /^(\d\d)(\d\d)(\d\d)$/.exec(d);
  if (!m) return null;
  const [a, b, c] = [+m[1], +m[2], +m[3]];
  return { release: c ? `${a}.${b}.${c}` : `${a}.${b}` };
}
/* the same build? (a dev build: the names must match too, they carry its version) */
export function sameFirmware(a, b) {
  if (!a || !b || a.identity !== b.identity) return false;
  return !firmwareOf(a.identity)?.dev || a.name === b.name;
}

/* the file: the image, CHSM, BNK1, BNK2 */
export function makeSnapshot({ image, meta, banks = [], recs = null }) {
  parseImage(image);
  const m = { format: 1, taken: new Date().toISOString(), ...meta };
  const sections = [{ tag: "CHSM", data: new TextEncoder().encode(JSON.stringify(m)) }];
  banks.forEach((b, k) => { if (b && b.length) sections.push({ tag: `BNK${k + 1}`, data: b }); });
  if (recs && recs.length) sections.push({ tag: "RECS", data: recs });
  return join(image, sections);
}
/* a recordings image (RECS) read: its patterns (bars, next, events) and the events in use; throws on a bad one */
export function readRecs(b) {
  if (!b || b.length < 272 || u32(b, 0) !== 0x32544150) throw fail("file", "This snapshot's recordings don't read.");
  const nev = u32(b, 4);
  if (b.length !== 272 + 4 * nev || nev > 1916) throw fail("file", "This snapshot's recordings are cut short.");
  const pats = Array.from({ length: 16 }, (_, i) => { const o = 16 + 16 * i;
    return { first: u16(b, o), n: u16(b, o + 2), bars: b[o + 4], next: b[o + 5] < 16 ? b[o + 5] : null, take: !!(b[o + 6] & 1), quant: b[o + 7] }; });
  if (pats.some((p) => p.first + p.n > nev || p.bars > 8)) throw fail("file", "This snapshot's recordings don't check.");
  return { nev, pats };
}
/* a file read and checked whole -> {image, objs, flags, meta, banks: [bank 1 or null, bank 2 or null], size} */
export function readSnapshot(bytes) {
  const file = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
  const { image, sections } = split(file);
  const { objs, flags } = parseImage(image);
  const chsm = sections.find((s) => s.tag === "CHSM");
  if (!chsm) throw fail("file", "This is a CHOPPAH backup without a snapshot's notes (the firmware, the pack): restore it on the Backup page.");
  let meta;
  try { meta = JSON.parse(new TextDecoder().decode(chsm.data)); } catch { throw fail("file", "This snapshot's notes don't read."); }
  if (!meta || meta.format !== 1 || !meta.firmware || typeof meta.firmware.identity !== "string") throw fail("file", "This snapshot's notes are not a CHOPPAH snapshot's.");
  const bank = (k) => { const s = sections.find((x) => x.tag === `BNK${k}`); return s ? s.data : null; };
  const banks = [bank(1), bank(2)];
  for (const b of banks) if (b && (b.length < 16 || u32(b, 0) !== 0x31424843)) throw fail("file", "This snapshot's pack is not a CHOPPAH bank.");
  const recs = sections.find((x) => x.tag === "RECS")?.data || null;
  if (recs) readRecs(recs);
  return { image, objs, flags, meta, banks, recs, size: file.length };
}
/* what a snapshot holds, in words */
export function summary(s) {
  const parts = s.objs.filter((o) => o.data.length).map((o) => OBJS[o.obj] || `object ${o.obj}`);
  const n = (s.meta.breaks || []).length;
  if (s.recs) { const r = readRecs(s.recs), k = r.pats.filter((p) => p.bars && p.n).length; if (k) parts.push(`${k} recorded pattern${k === 1 ? "" : "s"}`); }
  return `${s.meta.pack ? `the pack ${s.meta.pack.name}` : n ? `${n} breaks of its own` : "no pack"}; ${parts.join(", ") || "nothing saved"}`;
}

/* a backup link over Web MIDI (send, read, drain, lost, close) on the input and output named as out is: beside
   FM1Link's handler (addEventListener), never in its place */
export function midiLink(midi, out) {
  const input = [...midi.inputs.values()].find((i) => i.name === out.name && i.state !== "disconnected")
    || [...midi.inputs.values()].find((i) => i.state !== "disconnected" && /choppah|fm-?1/i.test(i.name || ""));
  if (!input) throw fail("notfound", "CHOPPAH's MIDI input isn't there: plug the FM-1 in again.");
  const q = []; let wake = null;
  const on = (e) => { const d = e.data; if (d[0] === 0xF0) { q.push(Uint8Array.from(d)); if (wake) { const w = wake; wake = null; w(); } } };
  input.addEventListener("midimessage", on);
  const link = {
    lost: false,
    send(bytes) { try { if (out.state === "disconnected") { link.lost = true; return false; } out.send(bytes); return true; } catch { link.lost = true; return false; } },
    async read(ms) {
      if (q.length) return q.shift();
      await new Promise((r) => { const t = setTimeout(() => { wake = null; r(); }, Math.max(0, ms)); wake = () => { clearTimeout(t); r(); }; });
      if (out.state === "disconnected") link.lost = true;
      return q.shift() || null;
    },
    drain() { q.length = 0; },
    close() { input.removeEventListener("midimessage", on); },
  };
  return link;
}

/* the whole FM-1 into a snapshot. fm1: a connected FM1Link (fm1link.js), midi its MIDIAccess. progress(fraction,
   words). -> {bytes, meta} */
export async function capture(fm1, midi, progress = () => {}) {
  const st = await fm1.status();
  if (st.proto < 8) throw fail("old", `This FM-1 runs ${st.name}: snapshots need CHOPPAH 1.10 or later (Install, or the beta).`);
  const link = midiLink(midi, fm1.out);
  try {
    progress(0, "Asking the FM-1 who it is…");
    const identity = await handshake(link);
    if (!identity || !identity.startsWith(ID_PREFIX)) throw fail("model", `The FM-1 didn't say it runs CHOPPAH (${identity || "no answer"}).`);
    progress(0.02, "Saving its settings, patterns and pack state…");
    const { image, flags } = await backup(link, (n) => progress(0.02 + Math.min(0.08, n / 120000), "Saving its settings, patterns and pack state…"));
    const sizes = st.counts.map((c, k) => (c ? st.sizes[k] : 0)), total = sizes.reduce((a, b) => a + b, 0) || 1;
    const banks = [];
    let done = 0;
    for (let k = 0; k < 2; k++) {
      if (!sizes[k]) { banks.push(null); continue; }
      banks.push(await readBank(fm1, k, sizes[k], (n) => progress(0.1 + 0.9 * (done + n) / total, `Reading the pack: bank ${k + 1}… ${Math.round(100 * (done + n) / total)}%`)));
      done += sizes[k];
    }
    const recs = st.proto >= 9 ? await fm1.recordings() : null;   /* (the recorder's patterns: CHOPPAH 1.10's INFO 9) */
    const meta = { flags, firmware: { identity, name: st.name, proto: st.proto, ...firmwareOf(identity) },
      pack: st.pack ? { id: st.pack.id, name: st.pack.name, author: st.pack.author } : null, breaks: st.breaks };
    progress(1, "Done");
    return { bytes: makeSnapshot({ image, meta, banks, recs }), meta };
  } finally { link.close(); }
}
async function readBank(fm1, k, size, shown) {   /* fm1link's read, 4 KB at a time so the progress moves */
  const out = new Uint8Array(size);
  for (let at = 0; at < size; at += 4096) {
    const n = Math.min(4096, size - at);
    out.set(await fm1.read(k, at, n), at);
    shown(at + n);
  }
  return out;
}

/* a snapshot onto the FM-1: the firmware must be the snapshot's (the hub flashes it first); the banks written (or
   emptied), then the image, which CHOPPAH checks and asks about. onEvent(kind, fraction, words): "progress", "ask"
   (SEL on the FM-1 now), "done". -> 0, or the FM-1's code (PLAYING, DECLINED, ...) */
export async function restoreTo(fm1, midi, bytes, onEvent = () => {}, { anyFirmware = false } = {}) {
  const s = readSnapshot(bytes);
  const st = await fm1.status();
  if (st.proto < 8) throw fail("old", `This FM-1 runs ${st.name}: snapshots need CHOPPAH 1.10 or later.`);
  if (st.playing) throw fail("playing", ERRORS[PLAYING]);
  const link = midiLink(midi, fm1.out);
  try {
    const identity = await handshake(link);
    if (!anyFirmware && !sameFirmware({ identity, name: st.name }, s.meta.firmware))
      throw fail("firmware", `This FM-1 runs ${st.name} (${identity}); the snapshot was taken on ${s.meta.firmware.name} (${s.meta.firmware.identity}). Install that firmware first.`);
    const total = s.banks.reduce((a, b) => a + (b ? b.length : 0), 0) || 1;
    let sent = 0;
    for (let k = 0; k < 2; k++) {
      const img = s.banks[k];
      if (!img) { if (st.counts[k]) await fm1.sendBank(k, null); continue; }
      await fm1.sendBank(k, img, (off) => onEvent("progress", 0.9 * (sent + off) / total, `Writing the pack: bank ${k + 1}… ${Math.round(100 * (sent + off) / total)}%`),
        { total, before: sent, name: (s.meta.pack && s.meta.pack.name) || "SNAPSHOT" });
      sent += img.length;
    }
    if (s.recs && st.proto >= 9) {      /* the recordings, before the objects (whose table they go with) */
      onEvent("progress", 0.9, "Sending the recordings…");
      await fm1.putRecordings(s.recs);
    }
    onEvent("progress", 0.9, "Sending the settings, patterns and pack state…");
    const rc = await restore(link, s.image, (kind, f) => {
      if (kind === "ask") onEvent("ask", 0.95, "Press SEL on the FM-1 to restore (HOME keeps what it has).");
      else onEvent("progress", 0.9 + 0.05 * f, "Sending the settings, patterns and pack state…");
    });
    if (!rc) onEvent("done", 1, "Restored");
    return rc;
  } finally { link.close(); }
}
