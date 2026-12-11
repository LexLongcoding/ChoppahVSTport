// SPDX-License-Identifier: MPL-2.0
// Capture the same EDIT session screen from two emulator builds for PR review.
// Usage: node run.mjs <emulator-directory> <output.png>
import { spawn } from "node:child_process";
import { setTimeout as sleep } from "node:timers/promises";
import { createRequire } from "node:module";
const require = createRequire(import.meta.url);
const puppeteer = require(process.env.PUPPETEER_CORE_PATH || "puppeteer-core");
const [emuDir, output] = process.argv.slice(2);
if (!emuDir || !output) throw new Error("usage: run.mjs <emulator-directory> <output.png>");
const port = 8765;
const server = spawn("python3", ["-m", "http.server", String(port), "--bind", "127.0.0.1", "--directory", emuDir],
  { stdio: "ignore" });
let browser;
try {
  await sleep(900);
  browser = await puppeteer.launch({ executablePath: process.env.CHROME || "/usr/bin/google-chrome",
    headless: "new", args: ["--no-sandbox", "--autoplay-policy=no-user-gesture-required"] });
  const page = await browser.newPage();
  await page.setViewport({ width: 1440, height: 1100, deviceScaleFactor: 2 });
  page.on("pageerror", e => console.error("emulator page error:", e.message));
  await page.goto(`http://127.0.0.1:${port}/`, { waitUntil: "load" });
  await page.click("#go");
  await page.waitForFunction(() => document.getElementById("start").hidden, { timeout: 30000 });
  await sleep(1800);
  const edit = await page.waitForSelector('#controls .hit[aria-label="EDIT"]', { timeout: 20000 });
  await edit.focus();
  await page.keyboard.press("Enter");
  await sleep(1500);
  const device = await page.$("#device");
  await device.screenshot({ path: output });
  const status = await page.$eval("#status", el => el.textContent);
  console.log(JSON.stringify({ output, status, screen: "EDIT session overview" }));
} finally {
  if (browser) await browser.close();
  server.kill("SIGTERM");
}
