/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH's pack file (.chpk, docs/PRD_PACKS.md §3.3): one file for import, export and the hub. Shared by the
 * pack builder (app/site/breaks.html) and the pack hub's Worker (vendored there, pinned to a commit of this repo).
 * No DOM, no Node: runs in a browser, a Worker and plain `node` (tests/chpk.test.mjs).
 *
 *   header (16 B): magic "CHPK", u16 version 1, u16 chunks, u32 body length, u32 CRC-32 of the body
 *   body: chunks, each tag[4] u32 len data, zero-padded to 4 bytes
 *     META  UTF-8 JSON (required, first): id, name, author, created, updated, description, tags, theme, slots; themes
 *           (optional, 2..8 of them, the first = theme: the FM-1 1.9 chooses between them on GLO > PACK)
 *     BANK  a CHB1 bank (app/dsp/brk_bank.h, version 1) of all the pack's breaks, 1..16 (required)
 *     (SCNE, CHAN, GRUV, EVNT, GROO  MATHCORE's scenes, chain and groove, removed 6 Dec 2026: a pack that still
 *           carries them is read, and sent on, without them)
 *     OVLY  the overlay: u32 rate, u32 samples, u32 bpm x100, u8 bars, 3 reserved, IMA ADPCM (optional)
 *     LOOP  the layer's loops (docs/PRD_LAYER.md 6, CHOPPAH 1.8): u32 n (<= 4), n x 32-byte records, their ADPCM;
 *           loop 1 is OVLY's when the pack has an overlay (its record's flag LPF_OVLY) (optional)
 *     SHOT  the one-shots: u32 n (<= 16), n x 32-byte records, their ADPCM (optional)
 *     (FILL  2.0's fills, removed 6 Dec 2026: a pack that still carries one is read, and sent on, without it)
 *     PADS  the ARP page's 11 effect pads, as the FM-1 keeps them: 616 bytes (optional; without: the FM-1's own)
 *     KMAP  what each of ARP's 11 black keys plays (CHOPPAH 1.9, PRD_LAYER 3.7): 4 bytes a key, kind (KEY_KINDS: its
 *           effect pad, a loop, a one-shot, (3: MATHCORE's fill until 6 Dec 2026: read as the pad), nothing) and index (the
 *           loop, the shot), 2
 *           reserved: 44 bytes (optional; without: the FM-1 plays each key's effect pad, the hub's install sends
 *           defaultKeys: the loops, then the shots, on the first keys)
 *     FXCH  the FX chain as the FM-1 keeps it (CHOPPAH 1.11): its six slots, 852 bytes (optional; set when the pack comes in)
 *     SLCE  the slices: each white key's loop, each slice's own effect, the pads' settings: 176 bytes (optional; the same)
 *     PATN  the patterns: the recorder's image (the PAT2 table, its events) (optional; the same)
 *     THMB  the thumbnail: WebP, PNG or JPEG, at most 64 KB (optional; never sent to the FM-1)
 * Unknown chunks are kept and passed on (forward compatible). Little-endian throughout. */

export const CHPK_MAGIC = 0x4B504843;       /* "CHPK" */
export const CHPK_VERSION = 1;
export const BANK_MAGIC = 0x31424843;       /* "CHB1" */
export const SLOT_BYTES = 168;
export const MAX_SLOTS = 16;
export const RATES = [11025, 16000, 22050];
/* a break's own rate: the builder plays a slow one at the rate that fits CH_PCM_MAX (e.g. 22013 Hz at 99 BPM), and the
   FM-1 plays a slot at any rate; the overlay keeps to RATES */
export const BREAK_RATE_MIN = 8000, BREAK_RATE_MAX = 22050, CH_PCM_MAX = 106496;
/* the FM-1's two pack banks (CLAUDE.md: bank 1 0x97000-0xD5FFF, bank 2 XDATA1 0xE5000-0xFBFFF) */
export const BANK_CAPS = [0xD6000 - 0x97000, 0xFC000 - 0xE5000];
export const THUMB_MAX = 64 * 1024;
export const FILE_MAX = 512 * 1024;
export const THEME_KEYS = ["bg", "panel", "text", "dim", "hi", "mid", "wave", "warn"];
/* the factory's colours as the FM-1 draws them (gfx.c AMBER and CHOPPAH's blocks): a pack in these looks as CHOPPAH does */
export const THEME_AMBER = { bg: "#000000", panel: "#18181e", text: "#96969e", dim: "#4a4a52", hi: "#ffb846",
  mid: "#e8881e", wave: "#ffb846", warn: "#ff6848" };
export const SLOT_DEFAULTS = { loop_steps: 32, loop_start: 0, bpm: null, gain_db: 0, pitch: 0, swing: null,
  pitch_mode: null, roles: null };

const CRC = new Uint32Array(256).map((_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; return c >>> 0; });
export function crc32(b) { let c = ~0; for (let i = 0; i < b.length; i++) c = CRC[(c ^ b[i]) & 255] ^ (c >>> 8); return (~c) >>> 0; }

const STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
  107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
  1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
  7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767];
const ADJ = [-1, -1, -1, -1, 2, 4, 6, 8];
const clamp = (v, a, b) => (v < a ? a : v > b ? b : v);

/* IMA ADPCM as the FM-1 decodes it (app/dsp/adpcm.c): low nibble first, from state 0 */
export function adpcmDecode(data, n) {
  let pred = 0, idx = 0;
  const out = new Float32Array(n);
  for (let i = 0; i < n; i++) {
    const code = (data[i >> 1] >> (4 * (i & 1))) & 15, step = STEP[idx];
    let diff = step >> 3;
    if (code & 4) diff += step;
    if (code & 2) diff += step >> 1;
    if (code & 1) diff += step >> 2;
    pred = clamp(code & 8 ? pred - diff : pred + diff, -32768, 32767);
    idx = clamp(idx + ADJ[code & 7], 0, 88);
    out[i] = pred / 32768;
  }
  return out;
}
export function adpcmEncode(x) {
  let pred = 0, idx = 0;
  const out = new Uint8Array((x.length + 1) >> 1);
  for (let i = 0; i < x.length; i++) {
    const s = clamp(Math.round(x[i] * 32767), -32768, 32767);
    let d = s - pred, step = STEP[idx], code = 0, diff = step >> 3;
    if (d < 0) { code = 8; d = -d; }
    if (d >= step) { code |= 4; d -= step; diff += step; }
    if (d >= step >> 1) { code |= 2; d -= step >> 1; diff += step >> 1; }
    if (d >= step >> 2) { code |= 1; diff += step >> 2; }
    pred = clamp(code & 8 ? pred - diff : pred + diff, -32768, 32767);
    idx = clamp(idx + ADJ[code & 7], 0, 88);
    out[i >> 1] |= code << (4 * (i & 1));
  }
  return out;
}

/* a bank's bytes for breaks of these sample counts (as breaks.html bankSize) */
export function bankSize(lens) {
  let size = 16 + SLOT_BYTES * lens.length;
  lens.forEach((l, i) => { const d = (l + 1) >> 1; size += d + (i < lens.length - 1 ? (-d & 3) : 0); });
  return size;
}
/* the overlay's bytes in flash (OVLY: its 16-byte header and its ADPCM), kept at the end of bank 2 (PRD_PACKS 7) */
export const overlayBytes = (ov) => ov ? 16 + ((ov.len + 1) >> 1) : 0;
/* the overlay's most samples: the FM-1 marks where decoding may start every 4096 (brk.c OV_NCK × OV_CK) */
export const OVLY_MAX_LEN = 160 * 4096;
export const OVLY_MAX_BARS = 32;              /* (the FM-1 takes any; the builder and the hub make 1 to 32) */
/* the pack over the FM-1's two banks: [breaks in bank 1, in bank 2], or null when it doesn't fit; reserve: bytes the
   overlay takes, all in one bank (deviceBanks): bank 2 when the breaks leave it room there, else bank 1. reserve may
   also be a list (the overlay, the loops, the shots: each whole in one bank, bank 2 first) */
export function packLayout(lens, caps = BANK_CAPS, reserve = 0) {
  if (Array.isArray(reserve)) {
    const r = reserve.filter((x) => x > 0), m = r.length;
    for (let mask = (1 << m) - 1; mask >= 0; mask--) {   /* (as many in bank 2 as fit) */
      let c0 = caps[0], c1 = caps.length > 1 ? caps[1] : 0;
      r.forEach((x, i) => { if (mask >> i & 1) c1 -= x; else c0 -= x; });
      if (c0 < 0 || c1 < 0 || (c1 < caps[1] && caps.length < 2)) continue;
      const L = packLayout(lens, caps.length > 1 ? [c0, c1] : [c0]);
      if (L) return L;
    }
    return null;
  }
  if (reserve) {
    const in2 = caps.length > 1 && reserve <= caps[1] ? packLayout(lens, [caps[0], caps[1] - reserve]) : null;
    return in2 || (reserve <= caps[0] ? packLayout(lens, [caps[0] - reserve, ...caps.slice(1)]) : null);
  }
  for (let k = Math.min(lens.length, MAX_SLOTS); k >= 0; k--) {
    const a = lens.slice(0, k), b = lens.slice(k);
    if (b.length > MAX_SLOTS || (b.length && caps.length < 2)) continue;
    if ((!a.length || bankSize(a) <= caps[0]) && (!b.length || bankSize(b) <= caps[1])) return [k, b.length];
  }
  return null;
}

/* a CHB1 bank -> {slots: [{name, bpm, rate, len, bars, slices, data}]} or throws */
export function readBank(img) {
  const fail = (m) => { throw new Error("bank: " + m); };
  if (img.length < 16) fail("too short");
  const dv = new DataView(img.buffer, img.byteOffset, img.byteLength);
  if (dv.getUint32(0, true) !== BANK_MAGIC) fail("not a CHB1 bank");
  if (dv.getUint16(4, true) !== 1) fail("bank version " + dv.getUint16(4, true));
  const n = dv.getUint16(6, true), size = dv.getUint32(8, true);
  if (n < 1 || n > MAX_SLOTS) fail(`${n} breaks (1..16)`);
  if (16 + size > img.length || size < SLOT_BYTES * n) fail("size");
  if (crc32(img.subarray(16, 16 + size)) !== dv.getUint32(12, true)) fail("CRC");
  const slots = [];
  for (let k = 0; k < n; k++) {
    const s = 16 + SLOT_BYTES * k, len = dv.getUint32(s + 20, true), off = dv.getUint32(s + 24, true), dl = dv.getUint32(s + 28, true);
    const ns = img[s + 33];
    let name = "";
    for (let i = 0; i < 12 && img[s + i]; i++) name += String.fromCharCode(img[s + i]);
    const rate = dv.getUint32(s + 16, true);
    if (rate < BREAK_RATE_MIN || rate > BREAK_RATE_MAX) fail(`break ${k + 1}: rate ${rate}`);
    if (len > CH_PCM_MAX) fail(`break ${k + 1}: ${len} samples (at most ${CH_PCM_MAX})`);
    if (off + dl > 16 + size || dl !== (len + 1) >> 1) fail(`break ${k + 1}: data`);
    if (![8, 16, 32].includes(ns)) fail(`break ${k + 1}: ${ns} slices`);
    const slices = [];
    for (let i = 0; i <= ns; i++) slices.push(dv.getUint32(s + 36 + 4 * i, true));
    for (let i = 1; i <= ns; i++) if (slices[i] < slices[i - 1] || slices[i] > len) fail(`break ${k + 1}: slice ${i}`);
    slots.push({ name, bpm: dv.getUint32(s + 12, true) / 100, rate, len, bars: img[s + 32], slices,
      data: img.subarray(off, off + dl) });
  }
  return { slots };
}

const enc = new TextEncoder(), dec = new TextDecoder();
const tagOf = (b, o) => String.fromCharCode(b[o], b[o + 1], b[o + 2], b[o + 3]);

/* a .chpk -> {meta, bank, slots, overlay, thumb, chunks, ...} or throws (with a reason for people) */
export function parsePack(bytes) {
  const b = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
  const fail = (m) => { throw new Error(m); };
  if (b.length > FILE_MAX) fail(`the file is ${b.length} bytes; a pack is at most ${FILE_MAX}`);
  if (b.length < 16) fail("not a CHOPPAH pack (.chpk)");
  const dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
  if (dv.getUint32(0, true) !== CHPK_MAGIC) fail("not a CHOPPAH pack (.chpk)");
  if (dv.getUint16(4, true) !== CHPK_VERSION) fail(`pack version ${dv.getUint16(4, true)}: this page knows 1`);
  const nch = dv.getUint16(6, true), len = dv.getUint32(8, true);
  if (16 + len > b.length) fail("the file is cut short");
  if (crc32(b.subarray(16, 16 + len)) !== dv.getUint32(12, true)) fail("the file is damaged (CRC)");
  const chunks = [];
  let at = 16;
  for (let i = 0; i < nch; i++) {
    if (at + 8 > 16 + len) fail("chunk table");
    const tag = tagOf(b, at), cl = dv.getUint32(at + 4, true);
    if (at + 8 + cl > 16 + len) fail(`chunk ${tag} runs past the end`);
    chunks.push({ tag, data: b.subarray(at + 8, at + 8 + cl) });
    at += 8 + cl + (-cl & 3);
  }
  const one = (t) => { const c = chunks.filter((x) => x.tag === t); if (c.length > 1) fail(`two ${t} chunks`); return c[0] ? c[0].data : null; };
  const metaB = one("META"), bank = one("BANK");
  if (!metaB) fail("no META chunk");
  if (!bank) fail("no BANK chunk");
  let meta;
  try { meta = JSON.parse(dec.decode(metaB)); } catch (e) { fail("META isn't JSON"); }
  meta = checkMeta(meta);
  const { slots } = readBank(bank);
  const thumb = one("THMB");
  if (thumb) {
    if (thumb.length > THUMB_MAX) fail("the thumbnail is over 64 KB");
    if (!imageType(thumb)) fail("the thumbnail isn't WebP, PNG or JPEG");
  }
  let overlay = null;
  const ov = one("OVLY");
  if (ov) {
    if (ov.length < 16) fail("OVLY too short");
    const ovd = new DataView(ov.buffer, ov.byteOffset, ov.byteLength);
    overlay = { rate: ovd.getUint32(0, true), len: ovd.getUint32(4, true), bpm: ovd.getUint32(8, true) / 100, bars: ov[12],
      data: ov.subarray(16) };
    if (!RATES.includes(overlay.rate)) fail(`overlay rate ${overlay.rate}`);
    if (!(overlay.bars >= 1 && overlay.bars <= OVLY_MAX_BARS)) fail(`overlay of ${overlay.bars} bars (1 to ${OVLY_MAX_BARS})`);
    if (overlay.len > OVLY_MAX_LEN) fail(`overlay of ${overlay.len} samples (at most ${OVLY_MAX_LEN})`);
    if (overlay.data.length !== (overlay.len + 1) >> 1) fail("overlay data");
  }
  const loopB = one("LOOP"), shotB = one("SHOT"), shexB = one("SHEX"), padsB = one("PADS"), kmapB = one("KMAP");
  const fxchB = one("FXCH"), slceB = one("SLCE"), patnB = one("PATN"), midiB = one("MIDI");
  const midi = midiB ? readMidiChunk(midiB) : null;
  if (fxchB && fxchB.length !== FXCH_BYTES && fxchB.length !== FXCH_LEGACY_BYTES)
    fail(`FXCH: the FX chain, ${FXCH_LEGACY_BYTES} or ${FXCH_BYTES} bytes`);
  if (slceB && slceB.length !== SLCE_BYTES) fail(`SLCE: the slices, ${SLCE_BYTES} bytes`);
  if (patnB) readPatterns(patnB);
  const loops = loopB ? readLoops(loopB, overlay) : [], shots = shotB ? readShots(shotB) : [];
  const shotExtensions = shexB ? readShotExtChunk(shexB, shots.length) : shots.map(() => ({ ...SHEX_DEFAULTS }));
  shots.forEach((shot, i) => Object.assign(shot, shotExtensions[i]));
  if (padsB && padsB.length !== PADS_BYTES) fail(`PADS: the 11 effect pads, ${PADS_BYTES} bytes`);
  if (kmapB && kmapB.length !== KMAP_BYTES) fail(`KMAP: the 11 black keys, ${KMAP_BYTES} bytes`);
  if (!packLayout(slots.map((s) => s.len), BANK_CAPS, [overlayBytes(overlay), chunkBytes(loopB), chunkBytes(shotB),
      chunkBytes(patnB), chunkBytes(midiB), chunkBytes(shexB)]))
    fail("the breaks, the overlay, the loops and the shots don't fit the FM-1's two banks");
  if (meta.slots.length !== slots.length) meta.slots = slots.map((_, i) => ({ ...SLOT_DEFAULTS, ...(meta.slots[i] || {}) }));
  return { meta, bank, slots, overlay, thumb, thumbType: thumb ? imageType(thumb) : null, chunks,
    loops, shots, loopChunk: loopB, shotChunk: shotB, shotExtChunk: shexB, pads: padsB ? readPads(padsB) : null, padsChunk: padsB,
    keys: kmapB ? readKeys(kmapB) : null, keysChunk: kmapB,
    fxChain: fxchB ? readFxChain(fxchB) : null, fxchChunk: fxchB, slices: slceB ? readSlices(slceB) : null, slceChunk: slceB,
    patterns: patnB ? readPatterns(patnB) : null, patnChunk: patnB, midi, midiChunk: midiB };
}

/* MIDI arrangement chunk (PRD_MIDI_PACKS): flash-backed, absolute millisecond event stream. */
export const MIDI_CHUNK_VERSION = 1, MIDI_EVENT_BYTES = 8, MIDI_MAX_EVENTS = 16000;
export function readMidiChunk(bytes) {
  const b = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
  const fail = (m) => { throw new Error("MIDI: " + m); };
  if (b.length < 16) fail("header is too short");
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  const version = v.getUint16(0, true), flags = v.getUint16(2, true), count = v.getUint32(4, true);
  const durationMs = v.getUint32(8, true), tempoUs = v.getUint32(12, true);
  if (version !== MIDI_CHUNK_VERSION) fail("unsupported chunk version " + version);
  if (flags & ~1) fail("reserved flags are set");
  if (!count || count > MIDI_MAX_EVENTS) fail("event count must be 1–" + MIDI_MAX_EVENTS);
  if (b.length !== 16 + count * MIDI_EVENT_BYTES) fail("event data length");
  if (durationMs > 0x7FFFFFFF || !tempoUs || tempoUs > 0xFFFFFF) fail("duration or tempo");
  let previous = 0;
  const tracks = new Set();
  for (let i = 0; i < count; i++) {
    const o = 16 + i * MIDI_EVENT_BYTES, t = v.getUint32(o, true), st = b[o + 4], a = b[o + 5], z = b[o + 6];
    if (t < previous || t > durationMs) fail("events are not sorted or exceed duration");
    if (st < 0x80 || st >= 0xF0) fail("event " + i + " has a non-channel status");
    if (a > 127 || z > 127) fail("event " + i + " has a non-7-bit data byte");
    if (((st & 0xF0) === 0xC0 || (st & 0xF0) === 0xD0) && z !== 0) fail("event " + i + " has an invalid two-byte message");
    previous = t; tracks.add(b[o + 7]);
  }
  return { version, loop: !!(flags & 1), eventCount: count, durationMs, tempoUs, tracks: tracks.size };
}
export function makeMidiChunk(events, { loop = false, durationMs = 0, tempoUs = 500000 } = {}) {
  if (!Array.isArray(events) || events.length > MIDI_MAX_EVENTS) throw new Error("MIDI: too many events");
  const out = new Uint8Array(16 + events.length * MIDI_EVENT_BYTES), v = new DataView(out.buffer);
  v.setUint16(0, MIDI_CHUNK_VERSION, true); v.setUint16(2, loop ? 1 : 0, true);
  v.setUint32(4, events.length, true); v.setUint32(8, durationMs >>> 0, true); v.setUint32(12, tempoUs >>> 0, true);
  let prev = 0;
  events.forEach((e, i) => {
    const t = Math.round(e.timeMs);
    if (!Number.isInteger(t) || t < prev || t > durationMs || !Number.isInteger(e.status) || e.status < 0x80 || e.status >= 0xF0 ||
        !Number.isInteger(e.data1) || e.data1 < 0 || e.data1 > 127 || !Number.isInteger(e.data2 || 0) || (e.data2 || 0) < 0 ||
        (e.data2 || 0) > 127 || !Number.isInteger(e.track || 0) || (e.track || 0) < 0 || (e.track || 0) > 255)
      throw new Error("MIDI: invalid event " + i);
    const o = 16 + i * MIDI_EVENT_BYTES;
    v.setUint32(o, t, true); out[o + 4] = e.status; out[o + 5] = e.data1; out[o + 6] = e.data2 || 0; out[o + 7] = e.track || 0;
    prev = t;
  });
  readMidiChunk(out);
  return out;
}

export function imageType(b) {
  if (b.length > 12 && b[0] === 0x52 && b[1] === 0x49 && b[2] === 0x46 && b[3] === 0x46 && b[8] === 0x57 && b[9] === 0x45 && b[10] === 0x42 && b[11] === 0x50) return "image/webp";
  if (b.length > 8 && b[0] === 0x89 && b[1] === 0x50 && b[2] === 0x4E && b[3] === 0x47) return "image/png";
  if (b.length > 3 && b[0] === 0xFF && b[1] === 0xD8 && b[2] === 0xFF) return "image/jpeg";
  return null;
}

const HEX = /^#[0-9a-f]{6}$/i;
const UUID = /^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i;
const devName = (s) => String(s || "").toUpperCase().replace(/[^A-Z0-9 ._-]/g, " ").replace(/\s+/g, " ").trim().slice(0, 16);

/* META: checked, trimmed and given its defaults */
export function checkMeta(m) {
  const fail = (x) => { throw new Error("META: " + x); };
  if (!m || typeof m !== "object") fail("not an object");
  if (!UUID.test(m.id || "")) fail("id must be a UUID");
  const name = devName(m.name);
  if (!name) fail("the pack needs a name");
  const oneTheme = (t) => {
    const o = {};
    for (const k of THEME_KEYS) o[k] = HEX.test((t || {})[k] || "") ? t[k].toLowerCase() : THEME_AMBER[k];
    if (t && typeof t.name === "string" && t.name.trim()) o.name = devName(t.name).slice(0, 12);
    return o;
  };
  /* themes: a pack may bring up to 8; the first is its theme (a META with theme alone: that one) */
  const themes = Array.isArray(m.themes) && m.themes.length ? m.themes.slice(0, 8).map(oneTheme) : null;
  const theme = themes ? { ...themes[0] } : oneTheme(m.theme);
  delete theme.name;
  const tags = Array.isArray(m.tags) ? [...new Set(m.tags.map((t) => String(t).toLowerCase().replace(/[^a-z0-9-]/g, "").slice(0, 24)).filter(Boolean))].slice(0, 8) : [];
  const now = Math.floor(Date.now() / 1000);
  const slots = Array.isArray(m.slots) ? m.slots.slice(0, MAX_SLOTS).map(checkSlot) : [];
  return {
    format: "choppah-pack", v: 1, id: m.id.toLowerCase(), name,
    author: devName(m.author), author_full: String(m.author_full || m.author || "").slice(0, 80),
    created: Number.isFinite(m.created) ? Math.floor(m.created) : now,
    updated: Number.isFinite(m.updated) ? Math.floor(m.updated) : now,
    description: String(m.description || "").slice(0, 2000), tags, theme, slots,
    ...(Array.isArray(m.midi_tracks) ? { midi_tracks: m.midi_tracks.slice(0, 255).map((x) => String(x || "").replace(/[\0-\x1f]/g, "").slice(0, 64)) } : {}),
    ...(themes && themes.length > 1 ? { themes } : {}),
  };
}
export function checkSlot(s) {
  s = { ...SLOT_DEFAULTS, ...(s || {}) };
  const num = (v, a, b, d) => (Number.isFinite(+v) && v !== null ? clamp(+v, a, b) : d);
  return {
    loop_steps: [4, 8, 16, 32].includes(+s.loop_steps) ? +s.loop_steps : 32,
    loop_start: Math.round(num(s.loop_start, 0, 31, 0)),
    bpm: s.bpm === null ? null : num(s.bpm, 40, 300, null),
    gain_db: Math.round(num(s.gain_db, -24, 12, 0)),
    pitch: Math.round(num(s.pitch, -24, 24, 0)),
    swing: s.swing === null ? null : Math.round(num(s.swing, 50, 75, null)),
    pitch_mode: ["keep", "speed"].includes(s.pitch_mode) ? s.pitch_mode : null,
    roles: typeof s.roles === "string" && /^[KSHP-]{1,32}$/.test(s.roles) ? s.roles : null,
  };
}

/* {meta, bank, overlay?, thumb?, extra?: [{tag, data}]} -> a .chpk */
export function buildPack(p) {
  const meta = checkMeta({ ...p.meta, updated: p.meta.updated || Math.floor(Date.now() / 1000) });
  readBank(p.bank);
  const chunks = [{ tag: "META", data: enc.encode(JSON.stringify(meta)) }, { tag: "BANK", data: p.bank }];
  if (p.overlay) {
    const h = new Uint8Array(16), hv = new DataView(h.buffer);
    hv.setUint32(0, p.overlay.rate, true); hv.setUint32(4, p.overlay.len, true);
    hv.setUint32(8, Math.round(p.overlay.bpm * 100), true); h[12] = p.overlay.bars;
    const d = new Uint8Array(16 + p.overlay.data.length); d.set(h); d.set(p.overlay.data, 16);
    chunks.push({ tag: "OVLY", data: d });
  }
  if (p.loopChunk) chunks.push({ tag: "LOOP", data: p.loopChunk });
  if (p.shotChunk) chunks.push({ tag: "SHOT", data: p.shotChunk });
  if (p.shotExtChunk) chunks.push({ tag: "SHEX", data: p.shotExtChunk });
  if (p.padsChunk) { if (p.padsChunk.length !== PADS_BYTES) throw new Error(`PADS: ${PADS_BYTES} bytes`); chunks.push({ tag: "PADS", data: p.padsChunk }); }
  if (p.keysChunk) { if (p.keysChunk.length !== KMAP_BYTES) throw new Error(`KMAP: ${KMAP_BYTES} bytes`); chunks.push({ tag: "KMAP", data: p.keysChunk }); }
  if (p.fxchChunk) { if (p.fxchChunk.length !== FXCH_BYTES && p.fxchChunk.length !== FXCH_LEGACY_BYTES)
    throw new Error(`FXCH: ${FXCH_LEGACY_BYTES} or ${FXCH_BYTES} bytes`); chunks.push({ tag: "FXCH", data: p.fxchChunk }); }
  if (p.slceChunk) { if (p.slceChunk.length !== SLCE_BYTES) throw new Error(`SLCE: ${SLCE_BYTES} bytes`); chunks.push({ tag: "SLCE", data: p.slceChunk }); }
  if (p.patnChunk) chunks.push({ tag: "PATN", data: patternsChunk(p.patnChunk) });
  if (p.midiChunk) { readMidiChunk(p.midiChunk); chunks.push({ tag: "MIDI", data: p.midiChunk }); }
  if (p.thumb) chunks.push({ tag: "THMB", data: p.thumb });
  for (const c of p.extra || []) if (!["META", "BANK", "SCNE", "CHAN", "OVLY", "LOOP", "SHOT", "SHEX", "FILL", "PADS", "KMAP", "THMB", "GRUV", "EVNT", "GROO", "FXCH", "SLCE", "PATN", "MIDI"].includes(c.tag)) chunks.push(c);
  let len = 0;
  for (const c of chunks) len += 8 + c.data.length + (-c.data.length & 3);
  const out = new Uint8Array(16 + len), dv = new DataView(out.buffer);
  let at = 16;
  for (const c of chunks) {
    for (let i = 0; i < 4; i++) out[at + i] = c.tag.charCodeAt(i);
    dv.setUint32(at + 4, c.data.length, true);
    out.set(c.data, at + 8);
    at += 8 + c.data.length + (-c.data.length & 3);
  }
  dv.setUint32(0, CHPK_MAGIC, true); dv.setUint16(4, CHPK_VERSION, true); dv.setUint16(6, chunks.length, true);
  dv.setUint32(8, len, true); dv.setUint32(12, crc32(out.subarray(16)), true);
  return out;
}

/* a v1 .chb (the 1.6 page's export) -> a pack's parts with a fresh id */
export function packFromChb(chb, meta = {}) {
  readBank(chb);
  return { meta: { name: "MY PACK", ...meta, id: meta.id || uuid() }, bank: chb };
}
export function uuid() {
  if (globalThis.crypto && crypto.randomUUID) return crypto.randomUUID();
  const r = new Uint8Array(16); crypto.getRandomValues(r); r[6] = (r[6] & 15) | 64; r[8] = (r[8] & 63) | 128;
  const h = [...r].map((x) => x.toString(16).padStart(2, "0")).join("");
  return `${h.slice(0, 8)}-${h.slice(8, 12)}-${h.slice(12, 16)}-${h.slice(16, 20)}-${h.slice(20)}`;
}

/* breaks [{name, bpm, rate, len?, slices, data? | pcm}] -> a CHB1 bank (as breaks.html buildBank, byte for byte) */
export function buildBank(list) {
  const n = list.length;
  const datas = list.map((b) => b.data || adpcmEncode(b.pcm));
  let size = SLOT_BYTES * n;
  datas.forEach((d, i) => { size += d.length + (i < n - 1 ? (-d.length & 3) : 0); });
  const body = new Uint8Array(size), dv = new DataView(body.buffer);
  let at = SLOT_BYTES * n;
  list.forEach((b, k) => {
    const s = SLOT_BYTES * k, d = datas[k], len = b.len || b.pcm.length;
    for (let i = 0; i < 12; i++) body[s + i] = i < b.name.length ? b.name.charCodeAt(i) & 0x7F : 0;
    dv.setUint32(s + 12, Math.round(b.bpm * 100), true);
    dv.setUint32(s + 16, b.rate, true);
    dv.setUint32(s + 20, len, true);
    dv.setUint32(s + 24, 16 + at, true);
    dv.setUint32(s + 28, d.length, true);
    body[s + 32] = 2; body[s + 33] = b.slices.length - 1;
    for (let i = 0; i < 33; i++) dv.setUint32(s + 36 + 4 * i, i < b.slices.length ? b.slices[i] : len, true);
    body.set(d, at);
    at += d.length + (-d.length & 3);
  });
  const img = new Uint8Array(16 + body.length), hv = new DataView(img.buffer);
  hv.setUint32(0, BANK_MAGIC, true); hv.setUint16(4, 1, true); hv.setUint16(6, n, true);
  hv.setUint32(8, body.length, true); hv.setUint32(12, crc32(body), true);
  img.set(body, 16);
  return img;
}

/* ------------------------------------------------------------------ the FM-1's banks (PRD_PACKS 3.2, CHOPPAH 1.7+) */
const TAG = (t) => t.charCodeAt(0) | t.charCodeAt(1) << 8 | t.charCodeAt(2) << 16 | t.charCodeAt(3) << 24;
const ROLE_BIT = { K: 1, S: 2, H: 4, P: 8, "-": 0 };
const rgb565 = (hex) => { const v = parseInt(hex.slice(1), 16); return ((v >> 19 & 31) << 11) | ((v >> 10 & 63) << 5) | (v >> 3 & 31); };
/* a theme as the FM-1 reads it: 8 x RGB565, little endian (THEM's record; the builder's preview sends it, PT-004) */
export function themeBytes(t) {
  const b = new Uint8Array(16), v = new DataView(b.buffer);
  THEME_KEYS.forEach((k, i) => v.setUint16(2 * i, rgb565(HEX.test((t || {})[k] || "") ? t[k] : THEME_AMBER[k]), true));
  return b;
}
const pad16 = (s) => { const b = new Uint8Array(16); for (let i = 0; i < 16 && i < s.length; i++) b[i] = s.charCodeAt(i) & 0x7F; return b; };
function uuidBytes(id) { const h = id.replace(/-/g, ""); return Uint8Array.from({ length: 16 }, (_, i) => parseInt(h.slice(2 * i, 2 * i + 2), 16)); }

/* the device chunks of a pack: PACK, SSET, THEM (bank 1) and OVLY (bank 2 when it fits there, else bank 1) */
export function deviceChunks(meta, nbreaks, overlay) {
  const m = checkMeta(meta);
  const pk = new Uint8Array(56), pv = new DataView(pk.buffer);
  pk.set(uuidBytes(m.id), 0); pk.set(pad16(m.name), 16); pk.set(pad16(m.author), 32);
  pv.setUint32(48, m.created >>> 0, true); pv.setUint32(52, m.updated >>> 0, true);
  const ss = new Uint8Array(40 * nbreaks), sv = new DataView(ss.buffer);
  for (let i = 0; i < nbreaks; i++) {
    const s = checkSlot(m.slots[i]), o = 40 * i;
    ss[o] = s.loop_steps; ss[o + 1] = s.loop_start; sv.setInt8(o + 2, s.pitch); sv.setInt8(o + 3, s.gain_db);
    sv.setUint16(o + 4, s.bpm ? Math.round(s.bpm * 100) : 0, true); ss[o + 6] = s.swing || 0;
    for (let k = 0; k < 32; k++) ss[o + 8 + k] = s.roles && k < s.roles.length ? ROLE_BIT[s.roles[k]] : 0xFF;
  }
  /* THEM: each theme 8 x RGB565 (16 B), then 16 zero bytes (one theme: the 32 bytes 1.7 and 1.8 read the first of) */
  const ths = m.themes || [m.theme];
  const th = new Uint8Array(16 * ths.length + 16), tv = new DataView(th.buffer);
  ths.forEach((t, j) => {
    THEME_KEYS.forEach((k, i) => tv.setUint16(16 * j + 2 * i, rgb565(t[k]), true));
    if (j && th.subarray(16 * j, 16 * j + 16).every((b) => !b)) tv.setUint16(16 * j + 4, 1, true);   /* (all black: not the end) */
  });
  const c1 = [{ tag: "PACK", data: pk }, { tag: "SSET", data: ss }, { tag: "THEM", data: th }];
  let ov = null;
  if (overlay) {
    ov = new Uint8Array(16 + overlay.data.length);
    const ovv = new DataView(ov.buffer);
    ovv.setUint32(0, overlay.rate, true); ovv.setUint32(4, overlay.len, true); ovv.setUint32(8, Math.round(overlay.bpm * 100), true);
    ov[12] = overlay.bars; ov.set(overlay.data, 16);
  }
  return { bank1: c1, overlay: ov ? { tag: "OVLY", data: ov } : null };
}

/* breaks + chunks -> a CHB1 bank of version 2: header, slot table, the chunks, the slots' ADPCM */
export function buildBankV2(list, chunks) {
  const n = list.length, datas = list.map((b) => b.data || adpcmEncode(b.pcm));
  let cl = 4;
  for (const c of chunks) cl += 8 + c.data.length + (-c.data.length & 3);
  let size = SLOT_BYTES * n + cl;
  datas.forEach((d, i) => { size += d.length + (i < n - 1 ? (-d.length & 3) : 0); });
  const body = new Uint8Array(size), dv = new DataView(body.buffer);
  let at = SLOT_BYTES * n;
  dv.setUint32(at, chunks.length, true); at += 4;
  for (const c of chunks) {
    dv.setUint32(at, TAG(c.tag), true); dv.setUint32(at + 4, c.data.length, true); body.set(c.data, at + 8);
    at += 8 + c.data.length + (-c.data.length & 3);
  }
  list.forEach((b, k) => {
    const s = SLOT_BYTES * k, d = datas[k], len = b.len || b.pcm.length;
    for (let i = 0; i < 12; i++) body[s + i] = i < b.name.length ? b.name.charCodeAt(i) & 0x7F : 0;
    dv.setUint32(s + 12, Math.round(b.bpm * 100), true); dv.setUint32(s + 16, b.rate, true); dv.setUint32(s + 20, len, true);
    dv.setUint32(s + 24, 16 + at, true); dv.setUint32(s + 28, d.length, true);
    body[s + 32] = 2; body[s + 33] = b.slices.length - 1;
    for (let i = 0; i < 33; i++) dv.setUint32(s + 36 + 4 * i, i < b.slices.length ? b.slices[i] : len, true);
    body.set(d, at); at += d.length + (-d.length & 3);
  });
  const img = new Uint8Array(16 + size), hv = new DataView(img.buffer);
  hv.setUint32(0, BANK_MAGIC, true); hv.setUint16(4, 2, true); hv.setUint16(6, n, true);
  hv.setUint32(8, size, true); hv.setUint32(12, crc32(body), true);
  img.set(body, 16);
  return img;
}

/* the two images the builder sends to a CHOPPAH of 1.7 and up (INFO version 3): bank 1 with the pack's chunks, the
 * overlay in bank 2 when it fits there. k: the breaks in bank 1 (packLayout's first). -> [bank 1, bank 2 or null] */
export function deviceBanks(breaks, k, meta, { overlay = null, caps = BANK_CAPS, loopChunk = null, shotChunk = null, shotExtChunk = null, padsChunk = null, keysChunk = null,
  fxchChunk = null, slceChunk = null, patnChunk = null, midiChunk = null } = {}) {
  const ch = deviceChunks(meta, breaks.length, overlay);
  const b1 = breaks.slice(0, k), b2 = breaks.slice(k);
  const base = [...ch.bank1, padsChunk && { tag: "PADS", data: padsChunk }, keysChunk && { tag: "KMAP", data: keysChunk },
    fxchChunk && { tag: "FXCH", data: fxchChunk }, slceChunk && { tag: "SLCE", data: slceChunk },
    patnChunk && { tag: "PATN", data: patnChunk }, midiChunk && { tag: "MIDI", data: midiChunk }].filter(Boolean);   /* (the sound and patterns: with PACK, in bank 1) */
  const big = [ch.overlay, loopChunk && { tag: "LOOP", data: loopChunk }, shotChunk && { tag: "SHOT", data: shotChunk },
    shotExtChunk && { tag: "SHEX", data: shotExtChunk }].filter(Boolean);
  for (let mask = (1 << big.length) - 1; mask >= 0; mask--) {   /* each big chunk whole in a bank: bank 2 first */
    const in2 = big.filter((_, i) => mask >> i & 1), in1 = big.filter((_, i) => !(mask >> i & 1));
    if (in2.length && caps.length < 2) continue;
    const img1 = buildBankV2(b1, [...base, ...in1]);
    const img2 = b2.length || in2.length ? buildBankV2(b2, in2) : null;
    if (img1.length <= caps[0] && (!img2 || img2.length <= caps[1])) return [img1, img2];
  }
  throw new Error("the pack doesn't fit the FM-1's banks");
}

/* ------------------------------------------------------------- the layer (docs/PRD_LAYER.md 6, CHOPPAH 1.8) */
export const LOOP_REC = 32, SHOT_REC = 32, SHEX_REC = 8, MAX_LOOPS = 4, MAX_SHOTS = 16,
  PADS_BYTES = 616, NPADS = 11;
export const LPF_AUTO = 1, LPF_OVLY = 2, SHF_CUT = 1, SHEX_CHROMATIC = 1;
export const LOOP_QUANT = ["now", "beat", "bar", "loop"], SHOT_QUANT = ["off", "1/16", "beat"], SHOT_MODES = ["one", "gate", "loop"];
export const SHOT_MAX_LEN = 8 * 22050;        /* (8 s at 22.05 kHz: the FM-1 plays any length, the hub cuts to 4 s) */
export const SHOT_RATE_MIN = 8000, SHOT_RATE_MAX = 22050;
export const chunkBytes = (b) => b ? 8 + b.length + (-b.length & 3) : 0;
const name8 = (s) => { const b = new Uint8Array(8); const n = devName(s).replace(/\s+/g, " ").slice(0, 8); for (let i = 0; i < n.length; i++) b[i] = n.charCodeAt(i) & 0x7F; return b; };
const name12 = (s) => { const b = new Uint8Array(12); const n = devName(s).replace(/\s+/g, " ").slice(0, 12); for (let i = 0; i < n.length; i++) b[i] = n.charCodeAt(i) & 0x7F; return b; };
const str8 = (b, o) => { let n = ""; for (let i = 0; i < 8 && b[o + i]; i++) n += String.fromCharCode(b[o + i]); return n; };
const strN = (b, o, k) => { let n = ""; for (let i = 0; i < k && b[o + i]; i++) n += String.fromCharCode(b[o + i]); return n; };
const num = (v, a, b, d) => (Number.isFinite(+v) && v !== null && v !== undefined ? clamp(Math.round(+v), a, b) : d);
/* loops [{name, rate, len, bpm, bars, data (ADPCM), level, filter, quant, wstart, wbars, auto, group}] -> a LOOP chunk
   (group: 0..3, A..D, a clip-launcher column: a loop of the group stops another at its point; none: each its own). With
   overlay true the first loop is the pack's OVLY (its record points there: give it no data) */
export function loopChunk(loops, overlay = false) {
  if (loops.length > MAX_LOOPS) throw new Error(`at most ${MAX_LOOPS} loops`);
  const datas = loops.map((l, i) => (overlay && !i ? new Uint8Array(0) : l.data));
  let size = 4 + LOOP_REC * loops.length;
  const offs = datas.map((d) => { const o = size; size += d.length + (-d.length & 3); return o; });
  const out = new Uint8Array(size), dv = new DataView(out.buffer);
  dv.setUint32(0, loops.length, true);
  loops.forEach((l, i) => {
    const o = 4 + LOOP_REC * i, q = typeof l.quant === "string" ? LOOP_QUANT.indexOf(l.quant) : l.quant;
    out.set(name8(l.name || `LOOP ${i + 1}`), o);
    dv.setUint32(o + 8, l.rate, true); dv.setUint32(o + 12, l.len, true); dv.setUint32(o + 16, Math.round((l.bpm || 0) * 100), true);
    dv.setUint32(o + 20, overlay && !i ? 0 : offs[i], true);
    out[o + 24] = num(l.bars, 1, 32, 1);
    out[o + 25] = (l.auto ? LPF_AUTO : 0) | (overlay && !i ? LPF_OVLY : 0);
    out[o + 26] = num(l.level, 0, 100, 100); dv.setInt8(o + 27, num(l.filter, -50, 50, 0));
    out[o + 28] = num(q, 0, 3, 2); out[o + 29] = num(l.wstart, 0, 31, 0); out[o + 30] = num(l.wbars, 0, 32, 0);
    out[o + 31] = l.group === null || l.group === undefined ? 0 : num(l.group, 0, 3, 0) + 1;
    out.set(datas[i], offs[i]);
  });
  return out;
}
export function readLoops(b, overlay = null) {
  const fail = (m) => { throw new Error("LOOP: " + m); };
  if (b.length < 4) fail("too short");
  const dv = new DataView(b.buffer, b.byteOffset, b.byteLength), n = dv.getUint32(0, true), out = [];
  if (n > MAX_LOOPS || b.length < 4 + LOOP_REC * n) fail(`${n} loops`);
  for (let i = 0; i < n; i++) {
    const o = 4 + LOOP_REC * i, len = dv.getUint32(o + 12, true), off = dv.getUint32(o + 20, true), fl = b[o + 25];
    const l = { name: str8(b, o), rate: dv.getUint32(o + 8, true), len, bpm: dv.getUint32(o + 16, true) / 100, bars: b[o + 24],
      auto: !!(fl & LPF_AUTO), fromOverlay: !!(fl & LPF_OVLY), level: b[o + 26], filter: dv.getInt8(o + 27),
      quant: LOOP_QUANT[b[o + 28] & 3], wstart: b[o + 29], wbars: b[o + 30], group: b[o + 31] ? (b[o + 31] - 1) & 3 : null };
    if (!(l.bars >= 1 && l.bars <= OVLY_MAX_BARS)) fail(`loop ${i + 1}: ${l.bars} bars`);
    if (len > OVLY_MAX_LEN || len < 64) fail(`loop ${i + 1}: ${len} samples`);
    if (l.fromOverlay) {
      if (!overlay || overlay.len !== len) fail(`loop ${i + 1} is the overlay's, and there is none of its length`);
      l.data = overlay.data;
    } else {
      if (!RATES.includes(l.rate)) fail(`loop ${i + 1}: rate ${l.rate}`);
      if (off + ((len + 1) >> 1) > b.length) fail(`loop ${i + 1}: data`);
      l.data = b.subarray(off, off + ((len + 1) >> 1));
    }
    out.push(l);
  }
  return out;
}
/* shots [{name, rate, len, bpm?, data (ADPCM), level, mode, choke, quant, pitch, decay, cut}] -> a SHOT chunk */
export function shotChunk(shots) {
  if (shots.length > MAX_SHOTS) throw new Error(`at most ${MAX_SHOTS} one-shots`);
  let size = 4 + SHOT_REC * shots.length;
  const offs = shots.map((h) => { const o = size; size += h.data.length + (-h.data.length & 3); return o; });
  const out = new Uint8Array(size), dv = new DataView(out.buffer);
  dv.setUint32(0, shots.length, true);
  shots.forEach((h, i) => {
    const o = 4 + SHOT_REC * i;
    const md = typeof h.mode === "string" ? SHOT_MODES.indexOf(h.mode) : h.mode, q = typeof h.quant === "string" ? SHOT_QUANT.indexOf(h.quant) : h.quant;
    out.set(name8(h.name || `SHOT ${i + 1}`), o);
    dv.setUint32(o + 8, h.rate, true); dv.setUint32(o + 12, h.len, true); dv.setUint32(o + 16, Math.round((h.bpm || 0) * 100), true);
    dv.setUint32(o + 20, offs[i], true);
    out[o + 24] = num(h.level, 0, 100, 100); out[o + 25] = num(md, 0, 2, 0); out[o + 26] = num(h.choke, 0, 4, 0);
    out[o + 27] = num(q, 0, 2, 0); dv.setInt8(o + 28, num(h.pitch, -24, 24, 0)); out[o + 29] = num(h.decay, 0, 31, 0);
    out[o + 30] = h.cut ? SHF_CUT : 0;
    out.set(h.data, offs[i]);
  });
  return out;
}
export function readShots(b) {
  const fail = (m) => { throw new Error("SHOT: " + m); };
  if (b.length < 4) fail("too short");
  const dv = new DataView(b.buffer, b.byteOffset, b.byteLength), n = dv.getUint32(0, true), out = [];
  if (n > MAX_SHOTS || b.length < 4 + SHOT_REC * n) fail(`${n} one-shots`);
  for (let i = 0; i < n; i++) {
    const o = 4 + SHOT_REC * i, len = dv.getUint32(o + 12, true), off = dv.getUint32(o + 20, true);
    const h = { name: str8(b, o), rate: dv.getUint32(o + 8, true), len, bpm: dv.getUint32(o + 16, true) / 100 || null,
      level: b[o + 24], mode: SHOT_MODES[b[o + 25] % 3], choke: b[o + 26], quant: SHOT_QUANT[b[o + 27] % 3],
      pitch: dv.getInt8(o + 28), decay: b[o + 29], cut: !!(b[o + 30] & SHF_CUT) };
    if (h.rate < SHOT_RATE_MIN || h.rate > SHOT_RATE_MAX) fail(`shot ${i + 1}: rate ${h.rate}`);
    if (len < 2 || len > SHOT_MAX_LEN) fail(`shot ${i + 1}: ${len} samples`);
    if (off + ((len + 1) >> 1) > b.length) fail(`shot ${i + 1}: data`);
    h.data = b.subarray(off, off + ((len + 1) >> 1));
    out.push(h);
  }
  return out;
}
/* SHEX: optional per-shot instrument settings. 8 bytes per shot: flags, MIDI root, A, D, S, R, 2 reserved.
   Time controls are 0..127 mapped by firmware to its documented envelope curve; sustain is 0..127. */
export const SHEX_DEFAULTS = { chromatic: false, root: 60, attack: 0, decayEnv: 24, sustain: 96, release: 24 };
export function shotExtChunk(shots) {
  if (!shots.length || !shots.some((h) => h.chromatic || (h.root ?? 60) !== 60 || (h.attack ?? 0) !== 0 || (h.decayEnv ?? 24) !== 24 || (h.sustain ?? 96) !== 96 || (h.release ?? 24) !== 24)) return null;
  if (shots.length > MAX_SHOTS) throw new Error(`SHEX: at most ${MAX_SHOTS} shots`);
  const out = new Uint8Array(4 + shots.length * SHEX_REC), dv = new DataView(out.buffer);
  dv.setUint32(0, shots.length, true);
  shots.forEach((h, i) => {
    const o = 4 + i * SHEX_REC, e = { ...SHEX_DEFAULTS, ...h };
    out[o] = e.chromatic ? SHEX_CHROMATIC : 0;
    out[o + 1] = num(e.root, 0, 127, 60);
    out[o + 2] = num(e.attack, 0, 127, 0);
    out[o + 3] = num(e.decayEnv, 0, 127, 24);
    out[o + 4] = num(e.sustain, 0, 127, 96);
    out[o + 5] = num(e.release, 0, 127, 24);
  });
  return out;
}
export function readShotExtChunk(bytes, shotCount) {
  const b = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
  if (b.length < 4) throw new Error("SHEX: too short");
  const n = new DataView(b.buffer, b.byteOffset, b.byteLength).getUint32(0, true);
  if (n !== shotCount || b.length !== 4 + n * SHEX_REC) throw new Error("SHEX: shot count or length");
  return Array.from({ length: n }, (_, i) => {
    const o = 4 + i * SHEX_REC, flags = b[o];
    if (flags & ~SHEX_CHROMATIC) throw new Error("SHEX: reserved flags");
    return { chromatic: !!(flags & SHEX_CHROMATIC), root: b[o + 1], attack: b[o + 2], decayEnv: b[o + 3],
      sustain: b[o + 4], release: b[o + 5] };
  });
}
/* the effect pads (PRD_LAYER 3.6): each {type, on, target, p: [3], mix, x: [8]} as the FM-1's brk_fxslot_t and
   brk_fxx_t (app/dsp/brk_fx.h), floats little-endian. FX_TYPES: the FM-1's effect library (MB COMP: not a pad) */
export const FX_TYPES = ["EMPTY", "FILTER", "CRUNCH", "DRIVE", "PUNCH", "FLANGER", "RING MOD", "TREMOLO", "REVERB", "DELAY", "EQ", "TAPE", "MB COMP", "CLIP", "BAND GATE"];
export const PAD_TARGETS = ["mix", "layer", "break"];
const FX_D = [[0, 0, 0, 1], [0.55, 0.3, 0, 1], [0.57, 0.4, 0.2, 1], [0.35, 0.6, 0.7, 1], [0.5, 0.3, 0.3, 1], [0.4, 0.6, 0.75, 0.5],
  [0.35, 0, 0, 0.5], [0.6, 0.7, 0, 1], [0.6, 0.4, 0.25, 0.3], [2 / 7, 0.5, 0.5, 0.35], [0.5, 0.5, 0.5, 0.5], [0.4, 0.5, 0.15, 1],
  [0.5, 0.35, 0.45, 1], [0.4, 0.5, 0.06, 1], [0.6, 0.2508, 2 / 3, 1]];   /* brk_fx_slot_defaults */
const FXX_D = [[0, 0, 0, 0], [0, 0, 0, 0], [1, 0, 0, 0], [0, 0, 0, 0], [3 / 7, 0, 0, 0], [0, 0.5, 0, 0], [0, 0, 0, 0], [0, 0, 0, 0],
  [1, 0, 1, 1], [1, 0, 0, 0], [0.47712, 0.42413, 2 / 3, 0.5], [0.1, 0.50117, 0, 0], [0, 0, 0, 0], [0, 1, 0, 0],
  [0.2822, 0.6, 0, 1 / 3]];   /* brk_fxx_defaults */
export function padDefaults(type) {
  const t = type >= 0 && type < FX_TYPES.length ? type : 0;
  return { type: t, on: 1, target: "mix", p: FX_D[t].slice(0, 3), mix: FX_D[t][3], x: [...FXX_D[t], 2 / 8, 0.5, 0, 0] };
}
/* the FM-1's own pads as they come (app.c settings_defaults): LP BP HP filters, crunch, drive, ring mod, flanger, a
   gate, tape, a delay, a reverb */
export function factoryPads() {
  const T = [1, 1, 1, 2, 3, 6, 5, 7, 11, 9, 8];
  const P = [[0.40, 0.55, 0.0, 1.0], [0.62, 0.40, 1.0, 1.0], [0.60, 0.70, 0.5, 1.0], [0.75, 0.60, 0.3, 1.0], [0.60, 0.50, 0.6, 1.0],
    [0.45, 0.30, 0.0, 1.0], [0.45, 0.80, 0.85, 1.0], [0.60, 1.00, 0.0, 1.0], [0.50, 0.50, 0.70, 1.0], [2 / 7, 0.60, 0.5, 0.8], [0.75, 0.40, 0.25, 0.6]];
  return T.map((t, k) => ({ ...padDefaults(t), p: P[k].slice(0, 3), mix: P[k][3] }));
}
export function padsChunk(pads) {
  if (pads.length !== NPADS) throw new Error(`${NPADS} effect pads`);
  const out = new Uint8Array(PADS_BYTES), dv = new DataView(out.buffer);
  pads.forEach((pd, i) => {
    const o = 56 * i, t = pd.type >= 0 && pd.type < FX_TYPES.length && pd.type !== 12 ? pd.type : 0;
    const d = padDefaults(t), f = (v, k) => (Number.isFinite(+v) ? clamp(+v, 0, 1) : k);
    out[o] = t; out[o + 1] = pd.on === 0 || pd.on === false ? 0 : 1;
    out[o + 2] = Math.max(0, PAD_TARGETS.indexOf(pd.target || "mix")); out[o + 3] = 0;
    for (let k = 0; k < 3; k++) dv.setFloat32(o + 4 + 4 * k, f((pd.p || [])[k], d.p[k]), true);
    dv.setFloat32(o + 16, f(pd.mix, d.mix), true);
    for (let k = 0; k < 8; k++) dv.setFloat32(o + 20 + 4 * k, f((pd.x || [])[k], d.x[k]), true);
    out[o + 52] = t;
  });
  return out;
}
export function readPads(b) {
  if (b.length !== PADS_BYTES) throw new Error(`PADS: ${PADS_BYTES} bytes`);
  const dv = new DataView(b.buffer, b.byteOffset, b.byteLength), out = [];
  for (let i = 0; i < NPADS; i++) {
    const o = 56 * i;
    out.push({ type: b[o] < FX_TYPES.length ? b[o] : 0, on: b[o + 1] ? 1 : 0, target: PAD_TARGETS[b[o + 2]] || "mix",
      p: [0, 1, 2].map((k) => dv.getFloat32(o + 4 + 4 * k, true)), mix: dv.getFloat32(o + 16, true),
      x: [0, 1, 2, 3, 4, 5, 6, 7].map((k) => dv.getFloat32(o + 20 + 4 * k, true)) });
  }
  return out;
}

/* The FM-1's own edits to the layer, as GETSET reads them and PUTSET writes them (CHOPPAH 1.9, PRD_LAYER LY-039,
   LY-063): its loops' and shots' settings, its effect pads and which loop or shot each black key plays, where app.c's
   mq_t keeps them (its _Static_assert holds these places). {padsOn, loops [4] {level, filter, quant, wstart, wbars,
   auto, group}, shots [16] {level, mode, choke, quant, pitch, decay, cut}, pads [11] (readPads'), keys [11] (the
   loop's or shot's index PRESETS gave the key, or null: the pack's map)} */
export const LAYER_AT = 1604 + 728, LAYER_BYTES = 1520 - 728;
const LY_L = 4, LY_S = 36, LY_P = 164, LY_X = 384, LY_K = 780;
export function layerFromSet(b) {
  if (b.length < LAYER_BYTES) throw new Error(`the layer: ${LAYER_BYTES} bytes`);
  const dv = new DataView(b.buffer, b.byteOffset, b.byteLength), pads = new Uint8Array(PADS_BYTES);
  for (let i = 0; i < NPADS; i++) {
    pads.set(b.subarray(LY_P + 20 * i, LY_P + 20 * i + 20), 56 * i);
    pads.set(b.subarray(LY_X + 36 * i, LY_X + 36 * i + 36), 56 * i + 20);
  }
  return {
    padsOn: !!b[0],
    loops: Array.from({ length: MAX_LOOPS }, (_, i) => { const o = LY_L + 8 * i;
      return { level: b[o], filter: dv.getInt8(o + 1), quant: LOOP_QUANT[b[o + 2] & 3], wstart: b[o + 3], wbars: b[o + 4],
        auto: !!b[o + 5], group: b[o + 6] & 3 }; }),
    shots: Array.from({ length: MAX_SHOTS }, (_, i) => { const o = LY_S + 8 * i;
      return { level: b[o], mode: SHOT_MODES[b[o + 1] % 3], choke: b[o + 2], quant: SHOT_QUANT[b[o + 3] % 3],
        pitch: dv.getInt8(o + 4), decay: b[o + 5], cut: !!b[o + 6] }; }),
    pads: readPads(pads),
    keys: Array.from({ length: NKEYS }, (_, i) => (b[LY_K + i] ? b[LY_K + i] - 1 : null)),
  };
}
/* the layer's bytes for PUTSET at LAYER_AT (the FM-1 checks each and keeps its own signature, theme and ON) */
export function layerToSet(l) {
  const out = new Uint8Array(LAYER_BYTES), dv = new DataView(out.buffer), pb = padsChunk(l.pads);
  out[0] = l.padsOn ? 1 : 0;
  l.loops.slice(0, MAX_LOOPS).forEach((x, i) => { const o = LY_L + 8 * i;
    out[o] = num(x.level, 0, 100, 100); dv.setInt8(o + 1, num(x.filter, -50, 50, 0));
    out[o + 2] = num(typeof x.quant === "string" ? LOOP_QUANT.indexOf(x.quant) : x.quant, 0, 3, 2);
    out[o + 3] = num(x.wstart, 0, 15, 0); out[o + 4] = num(x.wbars, 0, 16, 0); out[o + 5] = x.auto ? 1 : 0;
    out[o + 6] = num(x.group, 0, 3, i); });
  l.shots.slice(0, MAX_SHOTS).forEach((h, i) => { const o = LY_S + 8 * i;
    out[o] = num(h.level, 0, 100, 100); out[o + 1] = num(typeof h.mode === "string" ? SHOT_MODES.indexOf(h.mode) : h.mode, 0, 2, 0);
    out[o + 2] = num(h.choke, 0, 4, 0); out[o + 3] = num(typeof h.quant === "string" ? SHOT_QUANT.indexOf(h.quant) : h.quant, 0, 2, 0);
    dv.setInt8(o + 4, num(h.pitch, -24, 24, 0)); out[o + 5] = num(h.decay, 0, 31, 0); out[o + 6] = h.cut ? 1 : 0; });
  for (let i = 0; i < NPADS; i++) {
    out.set(pb.subarray(56 * i, 56 * i + 20), LY_P + 20 * i);
    out.set(pb.subarray(56 * i + 20, 56 * i + 56), LY_X + 36 * i);
  }
  (l.keys || []).slice(0, NKEYS).forEach((k, i) => { out[LY_K + i] = k === null || k === undefined ? 0 : num(k, 0, MAX_SHOTS - 1, 0) + 1; });
  return out;
}
/* the FM-1's layer edits into a pack (parsePack's): its loops' and shots' settings, its pads (when the pack has its
   own: padsOn) and its keys' loops and shots. Returns {loops, shots, pads, keys, changed: [what]} for the chunks */
export function applyLayer(pk, ed) {
  const changed = [], same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
  const loops = (pk.loops || []).map((l, i) => { const e = ed.loops[i], n = { ...l, level: e.level, filter: e.filter, quant: e.quant,
    wstart: e.wstart, wbars: e.wbars, auto: e.auto, group: e.group === i && (l.group === null || l.group === undefined) ? l.group : e.group };
    if (!same([l.level, l.filter, l.quant, l.wstart, l.wbars, !!l.auto, l.group ?? i], [n.level, n.filter, n.quant, n.wstart, n.wbars, n.auto, n.group ?? i])) changed.push(`L${i + 1}`);
    return n; });
  const shots = (pk.shots || []).map((h, i) => { const e = ed.shots[i], n = { ...h, level: e.level, mode: e.mode, choke: e.choke,
    quant: e.quant, pitch: e.pitch, decay: e.decay, cut: e.cut };
    if (!same([h.level, h.mode, h.choke, h.quant, h.pitch, h.decay, !!h.cut], [n.level, n.mode, n.choke, n.quant, n.pitch, n.decay, n.cut])) changed.push(`S${i + 1}`);
    return n; });
  let pads = pk.pads;
  if (pk.pads && ed.padsOn) {
    const back = readPads(padsChunk(ed.pads));
    if (!same(readPads(padsChunk(pk.pads)), back)) changed.push("pads");
    pads = back;
  }
  let keys = pk.keys;
  if (pk.keys && ed.keys.some((k) => k !== null)) {
    keys = pk.keys.map((k, i) => (ed.keys[i] !== null && (k.kind === "loop" || k.kind === "shot") ? { ...k, index: ed.keys[i] } : k));
    if (!same(keys, pk.keys)) changed.push("keys");
  }
  return { loops, shots, pads, keys, changed };
}

/* ARP's black keys (PRD_LAYER 3.7, CHOPPAH 1.9): what each of the 11 plays, [{kind, index}]. kind: "fx" (the key's
   own effect pad: key n, pad n), "loop" (index 0..3: L1..L4), "shot" (0..15: S1..S16) or "off" (nothing). The white
   keys are always the slices. (Kind 3 was "fill", a MATHCORE scene, until 6 Dec 2026: read and written as "fx") */
export const KMAP_BYTES = 44, KEY_KINDS = ["fx", "loop", "shot", "fill", "off"], NKEYS = 11;
const KEY_MAX = { fx: 0, loop: MAX_LOOPS - 1, shot: MAX_SHOTS - 1, off: 0 };
export function keysChunk(keys) {
  if (keys.length !== NKEYS) throw new Error(`${NKEYS} black keys`);
  const out = new Uint8Array(KMAP_BYTES);
  keys.forEach((k, i) => {
    const kind = KEY_KINDS.includes(k && k.kind) && k.kind !== "fill" ? k.kind : "fx";
    out[4 * i] = KEY_KINDS.indexOf(kind);
    out[4 * i + 1] = kind === "fx" ? i : clamp(Math.round(+k.index || 0), 0, KEY_MAX[kind]);
  });
  return out;
}
export function readKeys(b) {
  if (b.length !== KMAP_BYTES) throw new Error(`KMAP: ${KMAP_BYTES} bytes`);
  return Array.from({ length: NKEYS }, (_, i) => {
    const kind = KEY_KINDS[b[4 * i]] && KEY_KINDS[b[4 * i]] !== "fill" ? KEY_KINDS[b[4 * i]] : "fx";
    return kind === "fx" || kind === "off" ? { kind } : { kind, index: Math.min(b[4 * i + 1], KEY_MAX[kind]) };
  });
}
/* every key its effect pad */
export const fxKeys = () => Array.from({ length: NKEYS }, () => ({ kind: "fx" }));
/* the keys for a pack that has no map of its own: its loops on the first keys (as CHOPPAH 1.8 had them), then its
   one-shots on the keys after (the white keys are the slices since 1.9), the rest their effect pads */
export function defaultKeys(nloops, nshots) {
  const k = fxKeys();
  let at = 0;
  for (let i = 0; i < nloops && at < NKEYS; i++) k[at++] = { kind: "loop", index: i };
  for (let i = 0; i < nshots && at < NKEYS; i++) k[at++] = { kind: "shot", index: i };
  return k;
}
/* the map a pack's install sends: its own, else defaultKeys when it has a layer, else none (each key its pad) */
export function installKeys(pk) {
  if (pk.keysChunk) return pk.keysChunk;
  const nl = pk.loops && pk.loops.length ? pk.loops.length : pk.overlay ? 1 : 0, ns = pk.shots ? pk.shots.length : 0;
  return nl || ns ? keysChunk(defaultKeys(nl, ns)) : null;
}
/* the map after loop or shot i left the layer (kind "loop" or "shot"): its keys their pads again, the later ones
   one down */
export function keysWithout(keys, kind, i) {
  return keys ? keys.map((k) => (k.kind !== kind ? k : k.index === i ? { kind: "fx" } : k.index > i ? { kind, index: k.index - 1 } : k)) : keys;
}
/* the map after the layer's loops or shots were put in a new order (order[j]: the old index now at j) */
export function keysReordered(keys, kind, order) {
  return keys ? keys.map((k) => (k.kind !== kind ? k : order.includes(k.index) ? { kind, index: order.indexOf(k.index) } : { kind: "fx" })) : keys;
}

/* The pack's sound and patterns (CHOPPAH INFO version 10+, docs/PRD_PACKS.md §3.5). The FM-1 sets them when the
   pack comes in; from then on they are the player's. The bytes are the FM-1's own (app.c settings_t, pats, rc_ev):
     FXCH  the FX chain: brk_fx_t (116: 4 slots of 20, wet, dj, the FILTER pad's throw, legacy DUB values), brk_mbc_t
           x 4 (80 each: MB COMP's detail), brk_fxx_t x 4 (36 each: every slot's MORE and MOD pages), then slots 5 and 6
           (settings_t fx_ext, mbc_ext, fxx_ext: 2 x 20, 2 x 80, 2 x 36): 852 bytes. New images append the DUB schema,
           seven preset IDs, and seven independent 52-byte parameter snapshots (division 0..7: note values; 8..25:
           stepped 1..80 ms values; 1,224 bytes total).
     SLCE  the slices: brk_keyset_t x 16 (each white key's loop: len, pitch, start, mode), brk_slicefx_t x 16 (each
           slice's own effect: type, amount, tone, level), brk_padset_t (48: the pads' own settings): 176 bytes
     PATN  the patterns: the recorder's image as GETREC reads it (fm1link.js recordings()): the PAT2 table (272) and
           its events (4 bytes each, up to 1,916)
   GETSND (15) reads FXCH then SLCE as the FM-1 has them (fm1link.js sound()). */
export const FXCH_LEGACY_BYTES = 852, FX_SLOTS = 6, DUB_INSTANCES = 7, DUB_PARAM_BYTES = 52;
export const FXCH_BYTES = FXCH_LEGACY_BYTES + 8 + DUB_INSTANCES * DUB_PARAM_BYTES;
export const SLCE_BYTES = 176, SOUND_BYTES = FXCH_BYTES + SLCE_BYTES;
export const SOUND_LEGACY_BYTES = FXCH_LEGACY_BYTES + SLCE_BYTES;
const DUB_DEFAULT = { division: 2, filterMode: 1, freeze: 0, safe: 1, feedback: 0.88, tone: 0.78, mix: 0.85,
  drive: 0.25, width: 1, input: 0.5, output: 0.5, modRate: 0.18, modDepth: 0.05, feedbackPan: 0.6, cutoff: 0.52, duck: 0 };
const DUB_LEGACY = { ...DUB_DEFAULT, drive: 0, width: 1, input: 0.5, output: 0.5, modRate: 0, modDepth: 0, feedbackPan: 0.5,
  filterMode: 0, duck: 0 };   /* (1.11's delay: no colour it didn't have; app.c dub_slot_from_legacy) */
const DUB_STEP = Math.fround(1 / 255), F95 = Math.fround(0.95);
const DUB_NOTE_DIVS = 8, DUB_MS_COUNT = 18, DUB_DIV_CHOICES = DUB_NOTE_DIVS + DUB_MS_COUNT;
/* 1.11's feedback was once a left / right pair, the DUB's every echo: 1.11's f is the DUB's root of f on its 1/255
   grid (app.c dub_root), the DUB's fb 1.11's fb^2 */
const dubRoot = (f) => { const t = Math.fround(clamp(f, 0, 1) * 65025); let v = 0; while (v < 255 && v * v + v < t) v++; return Math.fround(v * DUB_STEP); };
const DUB_FLOATS = ["feedback", "tone", "mix", "drive", "width", "input", "output", "modRate", "modDepth", "feedbackPan", "cutoff", "duck"];
export const PATN_TABLE = 272, PATN_MAGIC = 0x32544150, PATN_EVENTS = 1916, NPATTERNS = 16;
export const SLICE_FX = ["OFF", "LO-PASS", "HI-PASS", "CRUNCH", "DRIVE", "RING MOD", "ECHO", "VERB"];
export const KEY_MODES = ["LOOP", "PING-PONG", "REVERSE", "ONE SHOT"];
export const KEY_SLICES = [0.125, 0.25, 0.5, 1, 2, 4, 8, 16, 1.5, 3];   /* (brk.c BRK_KEY_SLICES: a key's loop, in slices) */
const f32 = (dv, o) => dv.getFloat32(o, true);
const MB_KEYS = ["thr", "ratio", "att", "rel", "gain"];
/* chain slot i's places in FXCH: its slot (20 B), its MB COMP detail (80), its extras (36); 1-4 first, 5 and 6 after */
const fxAt = (i) => (i < 4 ? { o: 20 * i, m: 116 + 80 * i, x: 436 + 36 * i } : { o: 580 + 20 * (i - 4), m: 620 + 80 * (i - 4), x: 780 + 36 * (i - 4) });
/* GETSND's image -> {fxch, slce} (the chunks' bytes) */
/* GETSND's image -> {fxch, slce}: FXCH's 852 bytes, SLCE, then (INFO 13) FXCH's DUB extension, which goes back after
   FXCH's 852 (so a client of INFO 10-12, reading 1,028 bytes, still finds SLCE at 852) */
export function soundChunks(img) {
  if (!img || (img.length !== SOUND_BYTES && img.length !== SOUND_LEGACY_BYTES))
    throw new Error(`the sound: ${SOUND_LEGACY_BYTES} or ${SOUND_BYTES} bytes`);
  const fxch = new Uint8Array(FXCH_LEGACY_BYTES + img.length - SOUND_LEGACY_BYTES);
  fxch.set(img.subarray(0, FXCH_LEGACY_BYTES));
  fxch.set(img.subarray(SOUND_LEGACY_BYTES), FXCH_LEGACY_BYTES);
  return { fxch, slce: Uint8Array.from(img.subarray(FXCH_LEGACY_BYTES, SOUND_LEGACY_BYTES)) };
}
/* FXCH -> {slots: [{type, name, on, p [3], mix, x [8], mb (MB COMP's: thr, ratio, att, rel, gain [3], xlo, xhi, knee,
   out, solo)}], wet, dj, filter {target, res, speed}, dub {div, fb, tone, mix}} (everything 0..1 as the FM-1 keeps it) */
export function readFxChain(b) {
  if (!b || (b.length !== FXCH_BYTES && b.length !== FXCH_LEGACY_BYTES))
    throw new Error(`FXCH: the FX chain, ${FXCH_LEGACY_BYTES} or ${FXCH_BYTES} bytes`);
  const dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
  const slots = Array.from({ length: FX_SLOTS }, (_, i) => {
    const { o, m, x } = fxAt(i), t = b[o] < FX_TYPES.length ? b[o] : 0, mb = {};
    MB_KEYS.forEach((k, j) => { mb[k] = [0, 1, 2].map((n) => f32(dv, m + 12 * j + 4 * n)); });
    Object.assign(mb, { xlo: f32(dv, m + 60), xhi: f32(dv, m + 64), knee: f32(dv, m + 68), out: f32(dv, m + 72), solo: b[m + 76] });
    return { type: t, name: FX_TYPES[t], on: b[o + 1] ? 1 : 0, p: [0, 1, 2].map((k) => f32(dv, o + 4 + 4 * k)),
      mix: f32(dv, o + 16), x: [0, 1, 2, 3, 4, 5, 6, 7].map((k) => f32(dv, x + 4 * k)), mb };
  });
  const result = { slots, wet: f32(dv, 80), dj: f32(dv, 84), filter: { target: f32(dv, 88), res: f32(dv, 92), speed: f32(dv, 96) },
    dub: { div: b[100], fb: f32(dv, 104), tone: f32(dv, 108), mix: f32(dv, 112) } };
  if (b.length === FXCH_BYTES && b[FXCH_LEGACY_BYTES] === 1) {
    result.dubInstances = Array.from({ length: DUB_INSTANCES }, (_, i) => {
      const o = FXCH_LEGACY_BYTES + 8 + i * DUB_PARAM_BYTES, p = { preset: b[FXCH_LEGACY_BYTES + 1 + i],
        division: b[o], filterMode: b[o + 1], freeze: b[o + 2], safe: b[o + 3] };
      DUB_FLOATS.forEach((k, j) => { p[k] = f32(dv, o + 4 + 4 * j); });
      return p;
    });
  } else
    result.legacy = true;                /* (no DUB extension: 1.11's chain, migrated as the FM-1 does) */
  return result;
}
/* readFxChain's shape back to FXCH, over base (the FXCH it came from: what it doesn't say stays as there) */
export function fxChainChunk(c, base = null) {
  const out = base ? Uint8Array.from(base) : new Uint8Array(FXCH_BYTES), dv = new DataView(out.buffer);
  if (out.length !== FXCH_BYTES && out.length !== FXCH_LEGACY_BYTES)
    throw new Error(`FXCH: ${FXCH_LEGACY_BYTES} or ${FXCH_BYTES} bytes`);
  const u = (v, d, lo = 0, hi = 1) => (Number.isFinite(+v) && v !== null ? clamp(+v, lo, hi) : d);
  const dq = (v, d, hi = 1) => Math.fround(Math.round(u(v, d, 0, hi) * 255) * DUB_STEP);   /* (the FM-1 keeps 255ths) */
  const sq = (v) => { const q = dq(v, DUB_DEFAULT.feedback, 0.98); return Math.fround(q * q); };
  const legacyDiv = (v) => { const d = num(v, 0, DUB_DIV_CHOICES - 1, DUB_DEFAULT.division); return d < DUB_NOTE_DIVS ? d : 0; };
  const slotFb = (v) => Math.min(Math.fround(sq(v) / F95), 1);   /* a DELAY slot's p[1]: 95 % at the top */
  /* each DUB's legacy CORE (a DELAY slot's p and mix; the DUB pad's div, fb, tone, mix) as written */
  const legacyCore = (i) => (i < FX_SLOTS ? [4, 8, 12, 16].map((k) => f32(dv, fxAt(i).o + k))
    : [out[100], f32(dv, 104), f32(dv, 108), f32(dv, 112)]).join();
  const before = Array.from({ length: DUB_INSTANCES }, (_, i) => legacyCore(i));
  const noSafe = (p) => (p.feedback > 0.95 ? { ...p, safe: 0 } : p);   /* (1.11 had no SAFE: its tail as long) */
  const legacyDub = (i) => noSafe(legacyDub1(i));
  const legacyDub1 = (i) => {   /* a 1.11 DELAY slot or DUB pad as the FM-1 migrates it (dub_slot_from_legacy) */
    if (i < FX_SLOTS) {
      const { o, x } = fxAt(i), xs = [0, 1, 2, 4, 5].map((k) => clamp(f32(dv, x + 4 * k), 0, 1));
      return { ...DUB_LEGACY, division: Math.round(clamp(f32(dv, o + 4), 0, 1) * 7), feedback: dubRoot(Math.fround(clamp(f32(dv, o + 8), 0, 1) * F95)),
        tone: f32(dv, o + 12), mix: f32(dv, o + 16), width: xs[0], cutoff: clamp(Math.fround(Math.fround(Math.fround(xs[1] * Math.fround(5.644)) - 1) / Math.fround(7.6439)), 0, 1), filterMode: xs[1] > 0.005 ? 2 : 0, duck: xs[2],
        modRate: xs[3], modDepth: xs[4] > 0.5 ? 2 * (xs[4] - 0.5) : 0 };
    }
    return { ...DUB_LEGACY, division: out[100] < 4 ? out[100] + 1 : 1, feedback: dubRoot(f32(dv, 104)), tone: f32(dv, 108), mix: f32(dv, 112) };
  };
  const baseInst = out.length === FXCH_BYTES && base ? readFxChain(out).dubInstances || null : null;
  (c.slots || []).slice(0, FX_SLOTS).forEach((s, i) => {
    const { o, m, x } = fxAt(i);
    if (s.type !== undefined) { const t = num(s.type, 0, FX_TYPES.length - 1, 0); if (t !== out[o]) { out[o] = t; out[x + 32] = t; padDefaults(t).x.forEach((v, k) => dv.setFloat32(x + 4 * k, v, true));   /* (another effect: its own extras) */
      if (t === 9) { const p = (c.dubInstances && c.dubInstances[i]) || (baseInst && baseInst[i]) || DUB_DEFAULT;   /* (a DUB: its own snapshot, as the FM-1's) */
        dv.setFloat32(o + 4, legacyDiv(p.division) / 7, true); dv.setFloat32(o + 8, slotFb(p.feedback), true);
        dv.setFloat32(o + 12, dq(p.tone, DUB_DEFAULT.tone), true); dv.setFloat32(o + 16, dq(p.mix, DUB_DEFAULT.mix), true); } } }
    if (s.on !== undefined) out[o + 1] = s.on ? 1 : 0;
    (s.p || []).slice(0, 3).forEach((v, k) => dv.setFloat32(o + 4 + 4 * k, u(v, f32(dv, o + 4 + 4 * k)), true));
    if (s.mix !== undefined) dv.setFloat32(o + 16, u(s.mix, f32(dv, o + 16)), true);
    (s.x || []).slice(0, 8).forEach((v, k) => dv.setFloat32(x + 4 * k, u(v, f32(dv, x + 4 * k)), true));
    if (s.mb) {
      MB_KEYS.forEach((k, j) => (s.mb[k] || []).slice(0, 3).forEach((v, n) =>
        dv.setFloat32(m + 12 * j + 4 * n, u(v, f32(dv, m + 12 * j + 4 * n)), true)));
      ["xlo", "xhi", "knee", "out"].forEach((k, j) => { if (s.mb[k] !== undefined) dv.setFloat32(m + 60 + 4 * j, u(s.mb[k], f32(dv, m + 60 + 4 * j)), true); });
      if (s.mb.solo !== undefined) out[m + 76] = num(s.mb.solo, 0, 3, 0);
    }
  });
  if (c.wet !== undefined) dv.setFloat32(80, u(c.wet, 1), true);
  if (c.dj !== undefined) dv.setFloat32(84, u(c.dj, 0, -1, 1), true);
  if (c.filter) { dv.setFloat32(88, u(c.filter.target, f32(dv, 88), -1, 1), true); dv.setFloat32(92, u(c.filter.res, f32(dv, 92), 0, 0.95), true);
    dv.setFloat32(96, u(c.filter.speed, f32(dv, 96)), true); }
  if (c.dub) { out[100] = num(c.dub.div, 0, 3, out[100]); dv.setFloat32(104, u(c.dub.fb, f32(dv, 104), 0, 0.95), true);
    dv.setFloat32(108, u(c.dub.tone, f32(dv, 108)), true); dv.setFloat32(112, u(c.dub.mix, f32(dv, 112)), true); }
  const legacy = !!c.legacy && !c.dubInstances && !baseInst;   /* (a 1.11 chain read: the FM-1's migration) */
  let dubInstances = legacy ? Array.from({ length: DUB_INSTANCES }, (_, i) =>
    (i < FX_SLOTS ? out[fxAt(i).o] === 9 : !!c.dub) ? legacyDub(i) : { ...DUB_DEFAULT })
    : (c.dubInstances || baseInst || Array.from({ length: DUB_INSTANCES }, () => DUB_DEFAULT)).map((p) => ({ ...p }));
  /* a legacy CORE edited here (and not its DUB's own) is the DUB's: the FM-1's dub_adopt_legacy */
  const coreKeys = ["division", "feedback", "tone", "mix"];
  for (let i = 0; i < DUB_INSTANCES && !legacy; i++) {
    const own = c.dubInstances && c.dubInstances[i], was = baseInst ? baseInst[i] : DUB_DEFAULT;
    if (legacyCore(i) === before[i] || (own && coreKeys.some((k) => own[k] !== was[k]))) continue;
    const fb = dubInstances[i].feedback;
    if (i < FX_SLOTS) {
      const { o } = fxAt(i);
      if (out[o] !== 9) continue;
      Object.assign(dubInstances[i], { division: Math.round(clamp(f32(dv, o + 4), 0, 1) * 7), feedback: dubRoot(Math.fround(clamp(f32(dv, o + 8), 0, 1) * F95)),
        tone: f32(dv, o + 12), mix: f32(dv, o + 16) });
    } else
      Object.assign(dubInstances[i], { division: out[100] < 4 ? out[100] + 1 : 1, feedback: dubRoot(f32(dv, 104)), tone: f32(dv, 108),
        mix: f32(dv, 112) });
    if (dubInstances[i].feedback !== fb) dubInstances[i] = noSafe(dubInstances[i]);
  }
  if (out.length === FXCH_BYTES && (c.dubInstances || baseInst || !base)) {
    out[FXCH_LEGACY_BYTES] = 1;
    for (let i = 0; i < DUB_INSTANCES; i++) {
      const p = dubInstances[i] || DUB_DEFAULT, o = FXCH_LEGACY_BYTES + 8 + i * DUB_PARAM_BYTES;
      out[FXCH_LEGACY_BYTES + 1 + i] = num(p.preset, 0, 11, 0);
      out[o] = num(p.division, 0, DUB_DIV_CHOICES - 1, DUB_DEFAULT.division);
      out[o + 1] = num(p.filterMode, 0, 2, DUB_DEFAULT.filterMode);
      out[o + 2] = num(p.freeze, 0, 1, 0);
      out[o + 3] = num(p.safe, 0, 1, 1);
      DUB_FLOATS.forEach((k, j) => dv.setFloat32(o + 4 + 4 * j, dq(p[k], DUB_DEFAULT[k], j ? 1 : 0.98), true));
    }
    /* Keep the 1.11 prefix readable by older firmware, and canonical with the extended instance snapshot. */
    for (let i = 0; i < FX_SLOTS; i++) {
      const { o } = fxAt(i), p = dubInstances[i] || DUB_DEFAULT;
      if (out[o] !== 9) continue;
      dv.setFloat32(o + 4, legacyDiv(p.division) / 7, true);
      dv.setFloat32(o + 8, slotFb(p.feedback), true);
      dv.setFloat32(o + 12, dq(p.tone, DUB_DEFAULT.tone), true);
      dv.setFloat32(o + 16, dq(p.mix, DUB_DEFAULT.mix), true);
    }
    {
      const p = dubInstances[FX_SLOTS] || DUB_DEFAULT, d = legacyDiv(p.division);
      out[100] = d <= 1 ? 0 : d >= 4 ? 3 : d - 1;
      dv.setFloat32(104, sq(p.feedback), true);
      dv.setFloat32(108, dq(p.tone, DUB_DEFAULT.tone), true);
      dv.setFloat32(112, dq(p.mix, DUB_DEFAULT.mix), true);
    }
  }
  return out;
}
const PADSET_F = ["roll_decay", "roll_pitch", "rev_speed", "dbl_pitch", "half_speed", "stop_beats", "spin_steps", "gate_len",
  "rnd_amount", "rnd_pitch"];
/* SLCE -> {keys [16] {len (KEY_SLICES' index), slices, pitch, start, mode, modeName}, slicefx [16] {type, name, amount,
   tone, level}, pads {roll_div [3], dbl_mode, gate_div, roll_level, dbl_rate, stop_mode, and PADSET_F's floats}} */
export function readSlices(b) {
  if (!b || b.length !== SLCE_BYTES) throw new Error(`SLCE: the slices, ${SLCE_BYTES} bytes`);
  const dv = new DataView(b.buffer, b.byteOffset, b.byteLength), pads = {
    roll_div: [b[128], b[129], b[130]], dbl_mode: b[131], gate_div: b[132], roll_level: b[133], dbl_rate: b[134], stop_mode: b[135] };
  PADSET_F.forEach((k, i) => { pads[k] = f32(dv, 136 + 4 * i); });
  return {
    keys: Array.from({ length: 16 }, (_, i) => { const o = 4 * i, l = b[o] < KEY_SLICES.length ? b[o] : 3;
      return { len: l, slices: KEY_SLICES[l], pitch: dv.getInt8(o + 1), start: b[o + 2] & 15, mode: b[o + 3] & 3, modeName: KEY_MODES[b[o + 3] & 3] }; }),
    slicefx: Array.from({ length: 16 }, (_, i) => { const o = 64 + 4 * i, t = b[o] < SLICE_FX.length ? b[o] : 0;
      return { type: t, name: SLICE_FX[t], amount: b[o + 1], tone: b[o + 2], level: b[o + 3] }; }),
    pads,
  };
}
/* readSlices' shape back to SLCE, over base */
export function slicesChunk(s, base = null) {
  const out = base ? Uint8Array.from(base) : new Uint8Array(SLCE_BYTES), dv = new DataView(out.buffer);
  if (out.length !== SLCE_BYTES) throw new Error(`SLCE: ${SLCE_BYTES} bytes`);
  (s.keys || []).slice(0, 16).forEach((k, i) => { const o = 4 * i;
    if (k.len !== undefined) out[o] = num(k.len, 0, KEY_SLICES.length - 1, 3);
    if (k.pitch !== undefined) dv.setInt8(o + 1, num(k.pitch, -12, 12, 0));
    if (k.start !== undefined) out[o + 2] = num(k.start, 0, 15, 0);
    if (k.mode !== undefined) out[o + 3] = num(typeof k.mode === "string" ? KEY_MODES.indexOf(k.mode) : k.mode, 0, 3, 0); });
  (s.slicefx || []).slice(0, 16).forEach((x, i) => { const o = 64 + 4 * i;
    if (x.type !== undefined) out[o] = num(typeof x.type === "string" ? SLICE_FX.indexOf(x.type) : x.type, 0, SLICE_FX.length - 1, 0);
    ["amount", "tone", "level"].forEach((k, j) => { if (x[k] !== undefined) out[o + 1 + j] = num(x[k], 0, 100, out[o + 1 + j]); }); });
  const p = s.pads;
  if (p) {
    (p.roll_div || []).slice(0, 3).forEach((v, k) => { out[128 + k] = num(v, 0, 7, out[128 + k]); });
    [["dbl_mode", 1], ["gate_div", 2], ["roll_level", 100], ["dbl_rate", 2], ["stop_mode", 1]].forEach(([k, hi], j) => {
      if (p[k] !== undefined) out[131 + j] = num(p[k], 0, hi, out[131 + j]); });
    PADSET_F.forEach((k, i) => { if (p[k] !== undefined && Number.isFinite(+p[k])) dv.setFloat32(136 + 4 * i, +p[k], true); });
  }
  return out;
}
/* PATN (the recorder's image) -> {patterns [16] {events, bars, next (a pattern, or null: itself), quant, take (a take's
   state comes with it), kick, snare, hat (the drum lanes' 16 steps as bits)}, events} or throws (as RECDONE checks) */
export function readPatterns(b) {
  const fail = (m) => { throw new Error("PATN: " + m); };
  if (!b || b.length < PATN_TABLE) fail("too short");
  const dv = new DataView(b.buffer, b.byteOffset, b.byteLength), nev = dv.getUint32(4, true);
  if (dv.getUint32(0, true) !== PATN_MAGIC) fail("not the recorder's table (PAT2)");
  if (nev > PATN_EVENTS) fail(`${nev} events (at most ${PATN_EVENTS})`);
  if (b.length < PATN_TABLE + 4 * nev) fail("its events are cut short");
  const patterns = Array.from({ length: NPATTERNS }, (_, i) => {
    const o = 16 + 16 * i, first = dv.getUint16(o, true), n = dv.getUint16(o + 2, true), next = b[o + 5];
    if (first + n > nev) fail(`pattern ${i + 1}: its events are past the end`);
    if (b[o + 4] > 8) fail(`pattern ${i + 1}: ${b[o + 4]} bars`);
    if (next >= NPATTERNS && next !== 0xFF) fail(`pattern ${i + 1}: the next pattern`);
    return { events: n, bars: b[o + 4], next: next === 0xFF ? null : next, quant: b[o + 7], take: !!(b[o + 6] & 1),
      kick: dv.getUint16(o + 8, true), snare: dv.getUint16(o + 10, true), hat: dv.getUint16(o + 12, true) };
  });
  return { patterns, events: nev };
}
/* the recorder's image (fm1link.js recordings()) -> PATN, checked and cut to its events */
export function patternsChunk(img) {
  const { events } = readPatterns(img);
  return Uint8Array.from(img.subarray(0, PATN_TABLE + 4 * events));
}
/* is there anything in it (a pattern with events or drum steps)? */
export function hasPatterns(b) {
  return !!b && readPatterns(b).patterns.some((p) => p.events || p.kick || p.snare || p.hat);
}

/* bank 2 (XDATA1): "AT" never at a sector's 0xF06 (the update loader's record): the byte there nudged (one ADPCM step,
 * inaudible), the CRC made again (breaks.html's noAt, tools/cu_frames.py) */
export function noAt(img) {
  let hit = 0;
  for (let q = 0xF06; q + 1 < img.length; q += 4096) if (img[q] === 0x41 && img[q + 1] === 0x54) { img[q] ^= 1; hit++; }
  if (hit) {
    const dv = new DataView(img.buffer, img.byteOffset, img.byteLength);
    dv.setUint32(12, crc32(img.subarray(16, 16 + dv.getUint32(8, true))), true);
  }
  return img;
}

/* what an FM-1 is sent for a pack (parsePack's), by the break manager's version INFO tells (proto): 10 (CHOPPAH 1.11)
 * also its sound and patterns (FXCH, SLCE, PATN), with the DUB extension at 13; 7 (CHOPPAH 2.0) the
 * v2 banks, with the theme, the LOOP settings and the overlay (2.0's fills and MATHCORE went on 6 Dec 2026); 5 (1.8) the
 * layer; 3 (CHOPPAH 1.7 on) the v2 banks, with the theme, the LOOP settings and the overlay; 2 (1.6) the breaks
 * alone, in v1 banks; 1 (1.4-1.5) can't take a pack. -> [bank 1, bank 2 or null], bank 2 nudged off "AT" (the hub's
 * install, PH-032) */
export function installImages(pk, proto, caps = BANK_CAPS) {
  if (proto < 2) throw new Error("this CHOPPAH takes one break of its own, not a pack: update it to CHOPPAH 1.6 or later");
  const lens = pk.slots.map((s) => s.len), v2 = proto >= 3, ly = proto >= 5,   /* (5: CHOPPAH 1.8, the layer) */
    sn = proto >= 10, md = proto >= 11;                                         /* (11: MIDI arrangements) */
  const L = packLayout(lens, caps, v2 ? [overlayBytes(pk.overlay), ly ? chunkBytes(pk.loopChunk) : 0,
    ly ? chunkBytes(pk.shotChunk) : 0, ly ? chunkBytes(pk.shotExtChunk) : 0, sn ? chunkBytes(pk.patnChunk) : 0, md ? chunkBytes(pk.midiChunk) : 0] : 0);
  if (!L) throw new Error("the pack doesn't fit this FM-1's banks");
  const [k0] = L;
  const fxchChunk = sn && proto < 13 && pk.fxchChunk && pk.fxchChunk.length === FXCH_BYTES
    ? pk.fxchChunk.subarray(0, FXCH_LEGACY_BYTES) : pk.fxchChunk;
  /* the layout counts the breaks and the big chunks; bank 1 also carries the pack's own (PACK, THEM, SSET, PADS: a few
     KB). When they tip it over, a break moves to bank 2, and another, until it fits */
  let imgs = null, why = null;
  for (let k = k0; k >= 0 && !imgs; k--) {
    if (pk.slots.length - k > MAX_SLOTS || (k < pk.slots.length && caps.length < 2)) break;
    try {
      imgs = v2
        ? deviceBanks(pk.slots, k, pk.meta, { overlay: pk.overlay, caps,
          loopChunk: ly ? pk.loopChunk : null, shotChunk: ly ? pk.shotChunk : null, shotExtChunk: ly ? pk.shotExtChunk : null, padsChunk: ly ? pk.padsChunk : null,
          keysChunk: ly ? installKeys(pk) : null,
          fxchChunk: sn ? fxchChunk : null, slceChunk: sn ? pk.slceChunk : null, patnChunk: sn ? pk.patnChunk : null,
          midiChunk: md ? pk.midiChunk : null })
        : [buildBank(pk.slots.slice(0, k)), k < pk.slots.length ? buildBank(pk.slots.slice(k)) : null];
    } catch (e) { why = e; }
    if (!v2) break;
  }
  if (!imgs) throw why || new Error("the pack doesn't fit the FM-1's banks");
  if (imgs[1]) noAt(imgs[1]);
  return imgs;
}

/* the install file the hub serves (GET /api/packs/:id/install): "CHIM", version 1, the bank count, then each bank's
 * length u32 (0: the bank emptied) and the banks */
export const CHIM_MAGIC = 0x4D494843;          /* "CHIM" */
export function packImages(imgs) {
  const n = imgs.length, size = 8 + 4 * n + imgs.reduce((a, m) => a + (m ? m.length : 0), 0);
  const out = new Uint8Array(size), dv = new DataView(out.buffer);
  dv.setUint32(0, CHIM_MAGIC, true); dv.setUint16(4, 1, true); dv.setUint16(6, n, true);
  let at = 8 + 4 * n;
  imgs.forEach((m, i) => { dv.setUint32(8 + 4 * i, m ? m.length : 0, true); if (m) { out.set(m, at); at += m.length; } });
  return out;
}
export function unpackImages(bytes) {
  const b = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
  const dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
  if (b.length < 8 || dv.getUint32(0, true) !== CHIM_MAGIC || dv.getUint16(4, true) !== 1) throw new Error("not an install file");
  const n = dv.getUint16(6, true), out = [];
  let at = 8 + 4 * n;
  for (let i = 0; i < n; i++) {
    const len = dv.getUint32(8 + 4 * i, true);
    if (at + len > b.length) throw new Error("the install file is cut short");
    out.push(len ? b.subarray(at, at + len) : null); at += len;
  }
  return out;
}
