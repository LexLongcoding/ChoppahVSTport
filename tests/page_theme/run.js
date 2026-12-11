/* SPDX-License-Identifier: MPL-2.0
   The builder's theme preview (PT-004, tests/page_theme.sh): breaks.html in Chrome with the stand-in FM-1 (fake_fm1.js at
   INFO 6) and a stub emulator port. node run.js URL -> one JSON line of what each got at each step */
const puppeteer = require("puppeteer-core");
const fs = require("fs");
(async () => {
  const [url, proto, chb] = process.argv.slice(2);
  const chrome = process.env.CHROME || ["/usr/bin/google-chrome", "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"].find((p) => fs.existsSync(p));
  const b = await puppeteer.launch({ executablePath: chrome, args: ["--no-sandbox"] });
  const pg = await b.newPage();
  await pg.evaluateOnNewDocument(`window.FAULTS = {proto: ${proto}, name: "CHOPPAH"};\n` + fs.readFileSync(__dirname + "/fake_fm1.js", "utf8"));
  await pg.goto(url, { waitUntil: "load" });
  await pg.waitForFunction(() => window.CHPK && typeof meta !== "undefined" && meta && (window.EMU_SENT || []).length, { timeout: 20000 });
  await (await pg.$("#importFile")).uploadFile(chb);
  await pg.waitForFunction(() => pack.length === 1, { timeout: 60000 });
  const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
  const snap = (what) => pg.evaluate((what) => {
    const last = (window.EMU_SENT || []).slice(-1)[0] || null, unpack = (p) => { const o = []; for (let i = 0; i < p.length; i += 8) for (let j = 1; j < 8 && i + j < p.length; j++) o.push(p[i + j] | ((p[i] >> (j - 1)) & 1) << 7); return o; };
    return { what, want: Array.from(CHPK.themeBytes(meta.theme)), fm1: window.FM1.theme === undefined ? "none" : window.FM1.theme,
      emu: last ? (last[4] === 11 ? unpack(last.slice(5, -1)) : "not THEME") : null, state: document.getElementById("pkPrevState").textContent };
  }, what);
  const out = [];
  await sleep(200);
  out.push(await snap("loaded"));
  await pg.click("#connect");
  await pg.waitForFunction(() => /connected/.test(document.getElementById("devStatus").textContent), { timeout: 20000 });
  await sleep(300);
  out.push(await snap("connected"));
  const before = await pg.evaluate(async () => Array.from(await packFile()));
  await pg.select("#pkTheme", "ACID");
  await sleep(300);
  out.push(await snap("ACID"));
  await pg.evaluate(() => { const i = document.querySelector('#pkColours input[data-c="hi"]'); i.value = "#ff00aa"; i.dispatchEvent(new Event("input")); });
  await sleep(300);
  out.push(await snap("hi picked"));
  const mid = await pg.evaluate(async () => Array.from(await packFile()));
  await pg.click("#pkPreview");
  await sleep(300);
  out.push(await snap("unticked"));
  const after = await pg.evaluate(async () => Array.from(await packFile()));
  const same = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
  console.log(JSON.stringify({ steps: out, export_moved: !same(before, mid), export_same_untick: same(mid, after) }));
  await b.close();
})().catch((e) => { console.log(JSON.stringify({ error: String(e) })); process.exit(1); });
