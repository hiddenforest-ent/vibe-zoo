// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Hidden Forest
// Runs the engine on the audio thread. The page sends button, key and knob events; this sends back what to light.
class HouseParty extends AudioWorkletProcessor {
  constructor(o) {
    super();
    this.n = 0; this.sig = 0; this.sum = 0; this.clips = 0;
    const { wasm, state, clips, own, seed } = o.processorOptions;
    this.port.onmessage = e => this.call(e.data);
    try {
      const x = this.x = new WebAssembly.Instance(new WebAssembly.Module(wasm)).exports;
      x.hp_init(sampleRate, seed);
      const put = (i, b) => { if (b) { new Uint8Array(x.memory.buffer).set(b, x.hp_io()); x.hp_unpack(i, b.length); } };
      put(-1, state); put(-2, own); clips.forEach((c, i) => put(i, c));
      x.hp_loaded();
      this.clips = this.disp()[40]; this.own = this.disp()[86];
    } catch (e) { this.x = null; this.port.postMessage({ err: String(e && e.message || e) }); }
  }
  call([name, ...args]) { if (this.x) this.x[name](...args); }
  disp() { return new Int32Array(this.x.memory.buffer, this.x.hp_disp(), 137); }
  pack(i) { const x = this.x, n = x.hp_pack(i), p = x.hp_io(); return new Uint8Array(x.memory.buffer).slice(p, p + n); }
  process(_, out) {
    const x = this.x, [L, R] = out[0];
    if (!x) return true;
    x.hp_render(L.length);
    L.set(new Float32Array(x.memory.buffer, x.hp_left(), L.length));
    (R || L).set(new Float32Array(x.memory.buffer, x.hp_right(), L.length));
    if (++this.n % 6 === 0) {
      const d = this.disp().slice();
      this.port.postMessage({ d });
      if (d[40] !== this.clips) {                    // a clip was stored: send it to be saved
        this.clips = d[40]; const i = d[41];
        this.port.postMessage({ clip: i, bytes: this.pack(i) });
      }
    }
    if (this.n % 60 === 0 && this.own !== this.disp()[86]) { this.own = this.disp()[86]; this.port.postMessage({ own: this.pack(-2) }); }      // your own patches changed
    if (this.n % 300 === 0) {                        // the loop as it stands, about once a second, when it changed
      const b = this.pack(-1);
      let s = 0; for (let i = 0; i < b.length; i++) s = (s * 31 + b[i]) | 0;
      if (s !== this.sum) { this.sum = s; this.port.postMessage({ state: b }); }
    }
    return true;
  }
}
registerProcessor('house-party', HouseParty);
