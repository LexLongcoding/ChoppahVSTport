/* SPDX-License-Identifier: MPL-2.0 */
/* A stand-in FM-1 behind Web MIDI for breaks.html, as ui/main.c's app_sysex answers: INFO, BEGIN, DATA (offset
   echoed, 1.6), COMMIT (the bank's CRC-32 checked), READ, DELETE, and the screen reader's HELLO. NOR flash: erase sets
   0xFF, a write ANDs. Faults from window.FAULTS: drop a frame coming in (pIn), drop an answer (pOut), answer late
   (pSlow: 2.1-3 s, past DATA's 2 s), and restart once (rebootAt: the nth DATA, the port gone 1.5 s, BEGIN forgotten).
   proto: INFO's version (2: CHOPPAH 1.6, 3: 1.7, 4: 1.7 with MATHCORE live: GETSET, PUTSET, STATUS, MCCTL into
   window.FM1.gs and .mc; 5: 1.8's layer in GETSET; 6: THEME, the theme previewed in window.FM1.theme; 8: CHOPPAH 1.10's
   backup over USB, fm1-base's protocol: the identity (F.identity), a backup of window.FM1.saved, a restore that asks
   and answers F.answer after F.askMs, into window.FM1.restored; 9: the recordings, GETREC / PUTREC / RECDONE on
   window.FM1.recs, the patterns' table then the events; proto 10: GETSND of window.FM1.snd, a pack's FXCH, SLCE
   and PATN set as its bank 1 commits), name: HELLO's, playing: writes answered 1. In node too
   (tests/fm1link.test.mjs: window and navigator made first). */
(() => {
  const F = Object.assign({ pIn: 0, pOut: 0, pSlow: 0, rebootAt: 0, seed: 1, echo: true, proto: 2, name: "CHOPPAH 1.6.0", playing: false,
    identity: "FM-1_86011000", answer: "yes", askMs: 300 }, window.FAULTS || {});
  let s = F.seed >>> 0;
  const rnd = () => { s = (s + 0x6D2B79F5) >>> 0; let t = s; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
  const CAP = [63 * 4096, 23 * 4096], flash = CAP.map((c) => new Uint8Array(c).fill(0xFF));
  const st = { cuSize: 0, cuBank: -1, pkN: [0, 0], frames: 0, dropIn: 0, dropOut: 0, slow: 0, reboots: 0, data: 0, dup: 0 };
  const seen = new Set();
  /* MATHCORE (proto 4): GETSET's memory (the scenes, the chain, the LOOP settings), PUTSET into it, STATUS, MCCTL */
  /* (proto 5, CHOPPAH 1.8 on: the layer after them, mq_t to its end: 1.9's loop and shot settings, pads and keys) */
  /* (proto 12, MATHCORE gone 6 Dec 2026: GETSET's first 1604 bytes zeros, PUTSET there and MCCTL do nothing, STATUS
     its load alone) */
  const gs = new Uint8Array(1604 + (F.proto >= 5 ? 1520 : 728)); gs.set([0x4D, 0x43, 0x51, 0x31], 1604);
  if (F.proto < 12) { gs.set([0x4D, 0x43, 0x53, 0x35]); for (let k = 0; k < 11; k++) gs[1604 + 72 + k] = k; }
  const mc = { playing: 0, on: 0, scene: 0xFF, edit: 0, lane: 0, macros: [50, 0, 50, 0], state: [0, 0, 0, 0], ops: [], t0: 0 };
  /* (proto 8) the saved objects a backup sends: the settings, the patterns, MATHCORE's two (as a 1.10's
     app.h APP_BACKUP_OBJS had them: version 1) */
  const saved = [[0, 900], [3, 2180], [4, 1604], [5, 1520]].map(([obj, n]) => ({ obj, data: Uint8Array.from({ length: n }, (_, i) => (i * 7 + obj) & 255) }));
  /* (proto 9) the recordings: the table (PAT2, the events in use, their CRC, 4 reserved, 16 patterns) then the events */
  const RT = 272, RMAX = RT + 4 * 1916;
  let recs = new Uint8Array(RT); recs.set([0x50, 0x41, 0x54, 0x32]);
  for (let i = 0; i < 16; i++) recs[16 + 16 * i + 5] = 0xFF;
  const recBuf = new Uint8Array(RMAX);
  /* (proto 10) the sound GETSND reads (FXCH's 852 bytes, SLCE, then proto 13's DUB extension); a pack's FXCH, SLCE and
     PATN set as its bank 1 commits */
  let snd = Uint8Array.from({ length: F.proto >= 13 ? 1400 : 1028 }, (_, i) => (i * 11 + 3) & 255);
  if (F.proto >= 13) {
    const dv = new DataView(snd.buffer), floats = [0.88, 0.78, 0.85, 0.25, 1, 0.5, 0.5, 0.18, 0.05, 0.6, 0.52, 0];
    snd[1028] = 1;
    for (let i = 0; i < 7; i++) {
      snd[1029 + i] = 0;
      const o = 1036 + 52 * i;
      snd[o] = 2; snd[o + 1] = 1; snd[o + 3] = 1;
      floats.forEach((v, j) => dv.setFloat32(o + 4 + 4 * j, v, true));
    }
  }
  window.FM1 = { flash, st, F, gs, mc, saved, restored: null, asked: 0, get recs() { return recs; }, set recs(v) { recs = v; },
    get snd() { return snd; }, set snd(v) { snd = v; } };
  function packSound() {                        /* bank 1's chunks (v2): FXCH, SLCE, PATN into the sound and recordings */
    const f = flash[0];
    if (rd32(f, 0) !== 0x31424843 || (f[4] | f[5] << 8) !== 2) return;
    let at = 16 + 168 * (f[6] | f[7] << 8);
    const n = rd32(f, at); at += 4;
    for (let i = 0; i < n && at + 8 <= f.length; i++) {
      const tag = String.fromCharCode(f[at], f[at + 1], f[at + 2], f[at + 3]), len = rd32(f, at + 4), d = f.slice(at + 8, at + 8 + len);
      if (tag === "FXCH" && (len === 852 || len === 1224)) { snd.set(d.subarray(0, 852), 0); if (len === 1224) snd.set(d.subarray(852), 1028); }
      else if (tag === "SLCE" && len === 176) snd.set(d, 852);
      else if (tag === "PATN" && len >= RT) recs = d;
      at += 8 + len + (-len & 3);
    }
  }
  const CRC = new Uint32Array(256).map((_, n) => { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; return c >>> 0; });
  const crc32 = (b) => { let c = 0xFFFFFFFF; for (const v of b) c = CRC[(c ^ v) & 255] ^ (c >>> 8); return (c ^ 0xFFFFFFFF) >>> 0; };
  const pack7 = (b) => { const o = []; for (let i = 0; i < b.length; i += 7) { const g = b.subarray(i, i + 7); let hi = 0; g.forEach((v, j) => { hi |= (v >> 7) << j; }); o.push(hi, ...Array.from(g, (v) => v & 0x7F)); } return o; };
  const unpack7 = (p) => { const o = []; for (let i = 0; i < p.length; i += 8) for (let j = 1; j < 8 && i + j < p.length; j++) o.push(p[i + j] | ((p[i] >> (j - 1)) & 1) << 7); return new Uint8Array(o); };
  const rd32 = (u, i) => (u[i] | u[i + 1] << 8 | u[i + 2] << 16 | u[i + 3] << 24) >>> 0;
  const w32 = (v) => [v & 255, (v >> 8) & 255, (v >> 16) & 255, (v >>> 24) & 255];
  const listeners = new Set();
  const input = { id: "fm1-in", name: "CHOPPAH", state: "connected", type: "input", onmidimessage: null,
    addEventListener: (t, f) => { if (t === "midimessage") listeners.add(f); }, removeEventListener: (t, f) => listeners.delete(f) };
  const output = { id: "fm1-out", name: "CHOPPAH", state: "connected", type: "output", send };
  const inputs = new Map([[input.id, input]]), outputs = new Map([[output.id, output]]);
  let down = false;
  function answer(bytes, mayLose = true) {
    if (mayLose && rnd() < F.pOut) { st.dropOut++; return; }
    let ms = 1 + rnd() * 4;
    if (mayLose && rnd() < F.pSlow) { st.slow++; ms = 2100 + rnd() * 900; }
    const gen = st.reboots;
    setTimeout(() => {
      if (down || gen !== st.reboots) return;
      const e = { data: Uint8Array.from(bytes), target: input };
      if (input.onmidimessage) input.onmidimessage(e);
      listeners.forEach((f) => f(e));
    }, ms);
  }
  const reply = (cmd, code, d = []) => answer([0xF0, 0x7D, 0x43, 0x48, 0x40 | cmd, code, ...pack7(Uint8Array.from(d)), 0xF7], cmd !== 1);
  function reboot() {
    st.reboots++; down = true; output.state = input.state = "disconnected"; outputs.delete(output.id); inputs.delete(input.id);
    st.cuSize = 0; st.cuBank = -1;
    setTimeout(() => { down = false; output.state = input.state = "connected"; outputs.set(output.id, output); inputs.set(input.id, input); }, 1500);
  }
  function check(k) {
    const f = flash[k], n = f[6] | f[7] << 8, size = rd32(f, 8);
    st.pkN[k] = rd32(f, 0) === 0x31424843 && n && n <= 16 && size <= CAP[k] - 16 && crc32(f.subarray(16, 16 + size)) === rd32(f, 12) ? n : 0;
  }
  function send(data) {
    if (down) throw new DOMException("disconnected", "InvalidStateError");
    const p = Uint8Array.from(data);
    if (p[1] === 0x7D && p[2] === 0x53 && p[3] === 0x52) {   /* the screen reader's HELLO */
      if (p[4] === 1) answer([0xF0, 0x7D, 0x53, 0x52, 0x01, 0x01, ...Array.from(F.name, (c) => c.charCodeAt(0)), 0, 0xF7], false);
      return;
    }
    if (p[1] === 0x00 && F.proto >= 8) return backupProto(p);
    if (p[1] !== 0x7D || p[2] !== 0x43 || p[3] !== 0x48) return;
    st.frames++;
    const c = p[4], cmd = c & 15, k = c >> 4 & 3, u = unpack7(p.subarray(5, p.length - 1));
    if (cmd === 3) {
      st.data++;
      if (F.rebootAt && st.data === F.rebootAt && !st.reboots) { reboot(); return; }
    }
    if (cmd !== 1 && rnd() < F.pIn) { st.dropIn++; return; }   /* (INFO is the port search: kept, so Connect is quick) */
    if (cmd === 1) {
      const v = [F.proto | (F.playing ? 1 : 0) << 8 | (st.pkN[0] + st.pkN[1]) << 16 | 63 << 24, CAP[0], st.pkN[0] ? 16 + rd32(flash[0], 8) : 0,
        2 | st.pkN[0] << 8 | st.pkN[1] << 16, CAP[1], st.pkN[1] ? 16 + rd32(flash[1], 8) : 0];
      return reply(c, 0, v.flatMap(w32));
    }
    if (cmd === 7) {
      const off = rd32(u, 0), n = rd32(u, 4);
      if (off + n > gs.length || n > 256) return reply(c, 2);
      return reply(c, 0, [...u.subarray(0, 4), ...gs.subarray(off, off + n)]);
    }
    if (cmd === 12 || cmd === 13 || cmd === 14) { /* the recordings (proto 9) */
      if (F.proto < 9) return;
      if (cmd === 12) {
        const off = rd32(u, 0), n = rd32(u, 4);
        if (n > 256 || off + n > RMAX) return reply(c, 2);
        const img = new Uint8Array(RMAX); img.set(recs);
        return reply(c, 0, [...u.subarray(0, 4), ...img.subarray(off, off + n)]);
      }
      if (F.playing) return reply(c, 1);
      if (cmd === 13) { const off = rd32(u, 0); if (off === 0) recBuf.fill(0); recBuf.set(u.subarray(4), off); return reply(c, 0, [...u.subarray(0, 4)]); }
      const nev = rd32(recBuf, 4);
      if (rd32(recBuf, 0) !== 0x32544150 || nev > 1916) return reply(c, 4);
      recs = recBuf.slice(0, RT + 4 * nev);
      return reply(c, 0);
    }
    if (cmd === 15) {                             /* GETSND (proto 10): the sound a pack takes */
      if (F.proto < 10) return;
      const off = rd32(u, 0), n = rd32(u, 4);
      if (n > 256 || off + n > snd.length) return reply(c, 2);
      return reply(c, 0, [...u.subarray(0, 4), ...snd.subarray(off, off + n)]);
    }
    if (cmd === 11) {                             /* THEME (proto 6, PT-004): a theme previewed, in RAM */
      if (F.proto < 6) return;
      window.FM1.theme = u.length >= 16 ? Array.from(u.subarray(0, 16)) : null;
      return reply(c, 0);
    }
    if (cmd === 8 || cmd === 9 || cmd === 10) {
      if (F.proto < 4) return;                    /* (before INFO 4: no answer, as the firmware ignores them) */
      if (cmd === 8) {
        const off = rd32(u, 0), b = u.subarray(4);
        if (off < 4 || off + b.length > (F.proto >= 5 ? gs.length : 1604 + 84)) return reply(c, 2);
        b.forEach((v, i) => { const at = off + i, m = at - 1604;
          if (F.proto >= 12 && m < 88) return;
          if (at < 1604) gs[at] = v; else if (m === 4) gs[at] = Math.min(64, v); else if (m >= 8 && m < 72) gs[at] = v < 16 ? v : 0; else if (m >= 72 && m < 83) gs[at] = v < 16 ? v : 0xFF;
          else if (m >= 728 && !(m >= 729 && m <= 731)) gs[at] = v; });   /* (1.9: the layer; its signature, theme and ON the FM-1's) */
        return reply(c, 0, [...u.subarray(0, 4)]);
      }
      if (cmd === 10 && F.proto < 12) {
        const [op, d0, d1, d2, d3] = [u[0], u[1] | 0, u[2] | 0, u[3] | 0, u[4] | 0];
        mc.ops.push([op, d0, d1, d2, d3]);
        if (op === 0) { mc.playing = 0; mc.on = 0; mc.scene = 0xFF; }
        else if (op === 1) { mc.playing = 1; mc.on = 2; mc.scene = d0 % 16; mc.edit = d0 % 16; mc.t0 = Date.now(); }
        else if (op === 2) { mc.playing = 1; mc.on = 1; mc.scene = gs[1608] ? gs[1612] : 0; mc.t0 = Date.now(); }
        else if (op === 3) { mc.playing = 1; mc.on = 1; mc.scene = d0 % 16; mc.t0 = Date.now(); }
        else if (op === 4) mc.macros = [d0, d1, d2, d3].map((x) => Math.min(100, x));
        else if (op === 5) { mc.edit = d0 % 16; mc.lane = d1 % 4; }
        else if (op === 6) mc.state[d0 % 4] = d1 === 0xFF ? -1 : d1 ? 1 : 0;
      }
      const v = new Uint8Array(44), step = mc.playing ? Math.floor((Date.now() - mc.t0) / 111) : 0;
      v[0] = 1; v[1] = mc.playing; v[2] = mc.on; v[3] = mc.scene; v[4] = mc.scene; v[5] = mc.edit; v[6] = mc.lane; v[7] = 0xFF;
      v[8] = step & 255; v[9] = step >> 8; for (let l = 0; l < 4; l++) { v[10 + l] = step % 16; v[21 + l] = mc.macros[l]; v[26 + l] = mc.state[l] & 255; }
      v[20] = gs[1608]; v[25] = step % 16;
      v[32] = v[33] = v[34] = v[35] = 0xFF; v[36] = 63; v[37] = 23; v[38] = 41; v[39] = 57; v[40] = 2;   /* (1.9's tail) */
      if (F.proto >= 12) { const keep = [0, 1, 25, 31, 37, 38, 39, 40, 41, 42, 43]; v.forEach((_, i) => { if (!keep.includes(i)) v[i] = 0; }); }
      return reply(c, 0, [...v]);
    }
    if (cmd === 5) {
      const off = rd32(u, 0), n = rd32(u, 4);
      return reply(c, 0, [...u.subarray(0, 4), ...flash[k].subarray(off, off + n)]);
    }
    if (F.playing && (cmd === 2 || cmd === 3 || cmd === 4 || cmd === 6)) return reply(c, 1);   /* writes only while stopped */
    if (cmd === 2 || cmd === 6) {
      st.cuSize = cmd === 2 ? rd32(u, 0) : 1; st.cuBank = k;
      if (cmd === 2) (st.begins = st.begins || []).push({ k, size: rd32(u, 0), total: u.length >= 12 ? rd32(u, 4) : 0,   /* (1.7.1: */
        before: u.length >= 12 ? rd32(u, 8) : 0, name: u.length >= 28 ? String.fromCharCode(...u.subarray(12, 28)).replace(/\0+$/, "") : null });   /* the upload screen's) */
      for (let i = 0; i < Math.ceil(st.cuSize / 4096); i++) flash[k].fill(0xFF, i * 4096, (i + 1) * 4096);
      if (cmd === 6) st.cuSize = 0;
      check(k);
      return reply(c, 0);
    }
    if (cmd === 3) {
      const off = rd32(u, 0), b = u.subarray(4);
      const key = k + ":" + off; if (seen.has(key)) st.dup++; seen.add(key);
      let code = 0;
      if (k !== st.cuBank || off < 16 || off > st.cuSize || b.length > st.cuSize - off) code = 2;
      else for (let i = 0; i < b.length; i++) flash[k][off + i] &= b[i];
      return reply(c, code, F.echo ? u.subarray(0, 4) : []);
    }
    if (cmd === 4) {
      let code = 0;
      if (k !== st.cuBank || u.length < 16) code = 3;
      else { for (let i = 0; i < 16; i++) flash[k][i] &= u[i]; check(k); if (!st.pkN[k]) code = 4; else if (k === 0 && F.proto >= 10) packSound(); }
      return reply(c, code);
    }
  }
  /* --- (proto 8) fm1-base's backup protocol (device/backup.c), in the update's framing --- */
  const p7 = (d) => { const o = []; let a = 0, n = 0; for (const x of d) { a |= x << n; n += 8; while (n >= 7) { o.push(a & 0x7F); a >>>= 7; n -= 7; } } if (n) o.push(a & 0x7F); return o; };
  const u7 = (d) => { const o = []; let a = 0, n = 0; for (const x of d) { a |= (x & 0x7F) << n; n += 7; while (n >= 8) { o.push(a & 0xFF); a >>>= 8; n -= 8; } } return o; };
  const sum = (b) => { let t = 0; for (const x of b) t += x; return ~t & 255; };
  const dframe = (cmd, body) => [0xF0, ...p7([0, 0x59, cmd, body.length & 255, body.length >> 8 & 255, 0, ...body, sum(body)]), 0xF7];
  const dreq = (addr, len) => { const b = [0, ...w32(addr), len & 255, len >> 8 & 255, 0]; return [0xF0, ...p7([0, 0x59, 0x30, 8, 0, 0, ...b, sum(b)]), 0xF7]; };
  function image(objs) {
    const head = [0x43, 0x48, 0x42, 0x4B, 1, 0, objs.length, 0, 0, 0, 0, 0];
    const o = [...head, ...w32(crc32(head))];
    for (const { obj, data } of objs) o.push(obj, 0, data.length & 255, data.length >> 8, ...w32(crc32(data)), ...data);
    return Uint8Array.from([...o, ...w32(crc32(o))]);
  }
  let rs = null;
  function backupProto(p) {
    const ident = (id) => { const d = [0, 0x59, 0x11, 0, 0, 0, ...Array.from(id, (c) => c.charCodeAt(0))]; while (d.length < 34) d.push(0); return [0xF0, ...p7(d), 0xF7]; };
    if (p[2] === 0x32 && p[3] === 0x45) return answer(ident(F.identity), false);   /* the identity (fm1ota.js handshake) */
    const u = u7(p.subarray(1, p.length - 1));
    if (u[1] !== 0x59) return;
    if (u[2] === 0x42) {                          /* backup: the image in frames, then its end */
      const im = image(saved), out = [];   /* (in order, as the device's TX ring sends them) */
      for (let at = 0; at < im.length; at += 128) out.push(dframe(0x42, [...w32(at), ...im.subarray(at, at + 128)]));
      out.push(dframe(0x43, [...w32(im.length), ...w32(crc32(im)), 0, 0]));
      out.forEach((f, i) => setTimeout(() => { if (down) return; const e = { data: Uint8Array.from(f), target: input };
        if (input.onmidimessage) input.onmidimessage(e); listeners.forEach((g) => g(e)); }, 2 + i));
      return;
    }
    if (u[2] === 0x41) {                          /* restore: {length, CRC}: the FM-1 reads it, checks it, asks */
      if (F.playing) return answer(dreq(0xCF00000A, 8), false);
      const n = rd32(u, 6);
      rs = { n, crc: rd32(u, 10), got: new Uint8Array(n) };
      return answer(dreq(0, Math.min(256, n)), false);
    }
    if (u[2] === 0x30 && rs) {                    /* the host's answer to a read */
      const addr = rd32(u, 7), len = u[11] | u[12] << 8, data = u.slice(14, 14 + len);
      if (addr === 0xC1000000) {
        window.FM1.asked++;
        setTimeout(() => { if (F.answer === "yes") window.FM1.restored = Array.from(rs.got); answer(dreq(F.answer === "yes" ? 0xC0000000 : 0xCF00000B, 8), false); rs = null; }, F.askMs);
        return;
      }
      if (addr >= 0xC0000000) { rs = null; return; }
      rs.got.set(data, addr);
      const at = addr + data.length;
      if (at < rs.n) return answer(dreq(at, Math.min(256, rs.n - at)), false);
      return answer(dreq(crc32(rs.got) === rs.crc ? 0xC1000000 : 0xCF000006, 8), false);
    }
  }
  const access = { inputs, outputs, sysexEnabled: true, onstatechange: null };
  navigator.requestMIDIAccess = async () => access;
})();
