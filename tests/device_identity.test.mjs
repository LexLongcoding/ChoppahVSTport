import test from "node:test";
import assert from "node:assert/strict";
import { FM1Link, pack7 } from "../app/site/fm1link.js";

test("USB MIDI identity returns the conventional BLE address", async () => {
  const input = { onmidimessage: null };
  const output = {
    id: "fm1-out", state: "connected",
    send(packet) {
      assert.equal(packet[4], 10);
      const data = Uint8Array.from([1, 6, 0x66, 0x55, 0x44, 0x33, 0x22, 0xC1]);
      queueMicrotask(() => input.onmidimessage({
        data: Uint8Array.from([0xF0, 0x7D, 0x43, 0x48, 0x4A, 0, ...pack7(data), 0xF7])
      }));
    }
  };
  const midi = { inputs: new Map([["in", input]]), outputs: new Map([["out", output]]) };
  const link = new FM1Link(midi);
  link.out = output;
  link.listen();
  assert.equal(await link.identity(), "C1:22:33:44:55:66");
  link.close();
});

test("USB MIDI identity rejects unsupported hardware identity", async () => {
  const input = { onmidimessage: null };
  const output = {
    id: "fm1-out", state: "connected",
    send() { queueMicrotask(() => input.onmidimessage({
      data: Uint8Array.from([0xF0, 0x7D, 0x43, 0x48, 0x4A, 5, 0xF7])
    })); }
  };
  const midi = { inputs: new Map([["in", input]]), outputs: new Map([["out", output]]) };
  const link = new FM1Link(midi);
  link.out = output;
  link.listen();
  await assert.rejects(link.identity(), /no stable hardware identity/);
  link.close();
});
