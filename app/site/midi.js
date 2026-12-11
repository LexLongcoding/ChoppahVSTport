/* SPDX-License-Identifier: MPL-2.0 */
/* Standard MIDI File import/export for CHOPPAH MIDI pack arrangements (PRD_MIDI_PACKS).
 * No DOM or Node APIs: browser, Worker and node-test compatible. The device chunk codec lives in chpk.js. */
import { makeMidiChunk, readMidiChunk } from "./chpk.js";

const ascii = (b, o, s) => [...s].every((c, i) => b[o + i] === c.charCodeAt(0));
const u32 = (v, o) => (v[o] * 0x1000000 + (v[o + 1] << 16) + (v[o + 2] << 8) + v[o + 3]) >>> 0;
const be16 = (v, o) => (v[o] << 8) | v[o + 1];
function vlq(b, state, end) {
  let n = 0, c, k = 0;
  do {
    if (state.i >= end || k++ >= 4) throw new Error("MIDI file: invalid variable-length quantity");
    c = b[state.i++]; n = (n << 7) | (c & 127);
  } while (c & 128);
  return n;
}
function tempoMs(tick, map, ppqn) {
  let ms = 0, at = 0, us = 500000;
  for (const t of map) {
    if (t.tick > tick) break;
    if (t.tick > at) ms += (t.tick - at) * us / ppqn / 1000;
    at = t.tick; us = t.us;
  }
  return ms + (tick - at) * us / ppqn / 1000;
}
function readTrack(b, start, end, track) {
  const state = { i: start }, events = [], tempos = [], names = [];
  let tick = 0, running = 0;
  while (state.i < end) {
    tick += vlq(b, state, end);
    if (state.i >= end) throw new Error("MIDI file: truncated event");
    let status = b[state.i];
    if (status & 128) { state.i++; if (status < 0xF0) running = status; }
    else {
      if (running < 0x80) throw new Error("MIDI file: running status without a status byte");
      status = running;
    }
    if (status === 0xFF) {
      if (state.i >= end) throw new Error("MIDI file: truncated meta event");
      const type = b[state.i++], n = vlq(b, state, end);
      if (state.i + n > end) throw new Error("MIDI file: meta event runs past track");
      if (type === 0x51 && n === 3) tempos.push({ tick, us: (b[state.i] << 16) | (b[state.i + 1] << 8) | b[state.i + 2], track });
      if (type === 0x03) names.push(String.fromCharCode(...b.subarray(state.i, state.i + Math.min(n, 64))).replace(/[\0-\x1f]/g, ""));
      state.i += n; running = 0;
      if (type === 0x2F) break;
      continue;
    }
    if (status === 0xF0 || status === 0xF7) {
      const n = vlq(b, state, end);
      if (state.i + n > end) throw new Error("MIDI file: SysEx runs past track");
      state.i += n; running = 0; continue;
    }
    if (status >= 0xF0) throw new Error("MIDI file: unsupported system message");
    const kind = status & 0xF0, n = kind === 0xC0 || kind === 0xD0 ? 1 : 2;
    if (state.i + n > end) throw new Error("MIDI file: truncated channel message");
    const a = b[state.i++], z = n === 2 ? b[state.i++] : 0;
    if (a > 127 || z > 127) throw new Error("MIDI file: channel data byte exceeds 127");
    events.push({ tick, status, data1: a, data2: z, track, order: events.length });
  }
  return { events, tempos, names, endTick: tick };
}
export function importMidiFile(input, { loop = false } = {}) {
  const b = input instanceof Uint8Array ? input : new Uint8Array(input);
  if (b.length < 14 || !ascii(b, 0, "MThd")) throw new Error("Not a Standard MIDI File");
  const hlen = u32(b, 4);
  if (hlen < 6 || 8 + hlen > b.length) throw new Error("MIDI file: invalid header length");
  const format = be16(b, 8), ntracks = be16(b, 10), division = be16(b, 12);
  if (format > 1) throw new Error("MIDI format 2 is not supported; use format 0 or 1");
  if (!ntracks || ntracks > 255) throw new Error("MIDI file: track count must be 1–255");
  if (division & 0x8000) throw new Error("SMPTE-timed MIDI files are not supported; convert to PPQN timing");
  if (!division) throw new Error("MIDI file: PPQN division cannot be zero");
  let at = 8 + hlen, events = [], tempos = [{ tick: 0, us: 500000, track: 0 }], names = [], endTick = 0;
  for (let t = 0; t < ntracks; t++) {
    if (at + 8 > b.length || !ascii(b, at, "MTrk")) throw new Error("MIDI file: missing track " + (t + 1));
    const len = u32(b, at + 4), start = at + 8, end = start + len;
    if (end > b.length) throw new Error("MIDI file: track " + (t + 1) + " is truncated");
    const tr = readTrack(b, start, end, t);
    events.push(...tr.events); tempos.push(...tr.tempos); names[t] = tr.names[0] || ("Track " + (t + 1));
    endTick = Math.max(endTick, tr.endTick); at = end;
  }
  if (at !== b.length) throw new Error("MIDI file: trailing data after declared tracks");
  tempos.sort((a, z) => a.tick - z.tick || a.track - z.track);
  const compact = [];
  for (const t of tempos) {
    if (compact.length && compact[compact.length - 1].tick === t.tick) compact[compact.length - 1] = t;
    else compact.push(t);
  }
  const firstTempo = compact[0]?.us || 500000;
  const cooked = events.map((e) => ({ timeMs: Math.max(0, Math.round(tempoMs(e.tick, compact, division))),
    status: e.status, data1: e.data1, data2: e.data2, track: e.track, order: e.order }));
  cooked.sort((a, z) => a.timeMs - z.timeMs || a.track - z.track || a.order - z.order);
  const durationMs = Math.max(1, Math.ceil(tempoMs(endTick, compact, division)));
  const chunk = makeMidiChunk(cooked, { loop, durationMs, tempoUs: firstTempo });
  const info = readMidiChunk(chunk);
  return { chunk, ...info, format, ppqn: division, trackNames: names, warnings: [
    "SysEx and non-channel system messages are not included in the device arrangement.",
    ...(compact.length > 1 ? ["Tempo changes are preserved in note timing; outgoing MIDI Clock still follows CHOPPAH's master tempo in v1."] : [])
  ] };
}
function putVlq(n, out) {
  let v = n & 127, a = [];
  while ((n >>= 7)) { v <<= 8; v |= (n & 127) | 128; }
  for (;;) { a.push(v & 255); if (v & 128) v >>= 8; else break; }
  out.push(...a);
}
function chunk(tag, data) {
  const out = [tag.charCodeAt(0), tag.charCodeAt(1), tag.charCodeAt(2), tag.charCodeAt(3),
    (data.length >>> 24) & 255, (data.length >>> 16) & 255, (data.length >>> 8) & 255, data.length & 255];
  out.push(...data); return out;
}
export function exportMidiFile(chunkBytes, trackNames = []) {
  const b = chunkBytes instanceof Uint8Array ? chunkBytes : new Uint8Array(chunkBytes);
  const info = readMidiChunk(b), v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  const nTracks = Math.max(1, ...Array.from({ length: info.eventCount }, (_, i) => b[16 + i * 8 + 7] + 1));
  const tracks = Array.from({ length: nTracks }, () => []);
  const byTrack = Array.from({ length: nTracks }, () => []);
  for (let i = 0; i < info.eventCount; i++) {
    const o = 16 + i * 8, track = b[o + 7], time = v.getUint32(o, true);
    byTrack[track].push({ time, status: b[o + 4], a: b[o + 5], z: b[o + 6] });
  }
  for (let t = 0; t < nTracks; t++) {
    const out = tracks[t], list = byTrack[t].sort((a, z) => a.time - z.time);
    if (trackNames[t]) { const name = [...String(trackNames[t]).slice(0, 64)].map((c) => c.charCodeAt(0) & 127); putVlq(0, out); out.push(0xFF, 0x03); putVlq(name.length, out); out.push(...name); }
    if (t === 0) { putVlq(0, out); out.push(0xFF, 0x51, 3, 0x0F, 0x42, 0x40); } // 1,000,000 us/qn; 1 tick = 1 ms at PPQN 1000
    let prev = 0;
    for (const e of list) {
      putVlq(Math.max(0, e.time - prev), out); out.push(e.status, e.a);
      if ((e.status & 0xF0) !== 0xC0 && (e.status & 0xF0) !== 0xD0) out.push(e.z);
      prev = e.time;
    }
    putVlq(0, out); out.push(0xFF, 0x2F, 0);
  }
  const body = [];
  for (const t of tracks) body.push(...chunk("MTrk", t));
  const head = [0x4D,0x54,0x68,0x64,0,0,0,6,0,nTracks > 1 ? 1 : 0,(nTracks >>> 8)&255,nTracks&255,3,0xE8];
  return Uint8Array.from([...head, ...body]);
}
