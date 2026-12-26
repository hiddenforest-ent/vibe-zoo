// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Hidden Forest
// Vibe Zoo in the browser. The engine (hp.c, in data.js as WebAssembly) decides everything; this page draws it and passes touches on.
{
const $ = s => document.querySelector(s), calm = matchMedia('(prefers-reduced-motion:reduce)');
const LC = ['#ff6b5e', '#ffb02e', '#4fd18b', '#54b8ff', '#d58bff'], INK = '#14101c';
const LAYERS = ['DRUMS', 'BASS', 'CHORDS', 'LEAD', 'CANDY'];
const BUTTONS = [...LAYERS, 'SETUP', 'HOME', 'CLIPS', 'TRACK', 'STEPS', 'PLAY', 'KEEP', 'OCTAVE -', 'OCTAVE +'];      // the last two change with what is held, see lights()
const MOVES = ['STUTTER', 'ROLL', 'TAPE STOP', 'BUILD', 'DROP', 'LOW SWEEP', 'HIGH SWEEP', 'ECHO', 'FILL', 'NO KICK', 'PIANO SOLO'];
// the cast, in the order CHARACTER goes round. hz: how fast the backdrop may go (the ones with hard black stripes go slower)
const CAST = [
  { name: 'TUSK', style: 'HOUSE', who: 'Tusk the elephant at the piano', sig: 'PIANO SOLO', acc: '#ffe52e', halo: ['#2fe0b0', '#2b7bff', '#6a1fd0', '#ff4fa0'], hz: 9, grooves: ['FRONT PORCH', 'LOFT PARTY', 'SUNDAY ORGAN', 'DEEP END', 'PORCH LIGHT', 'PIANO STAIRS', 'ATTIC DUB', 'RAISE THE ROOF'] },
  { name: 'STRETCH', style: 'INDIE DANCE', who: 'Stretch the giraffe with a bass guitar', sig: 'HALF SPEED', acc: '#ffe52e', halo: ['#ff3fa4', '#ff9a2e', '#ffe52e', '#07353f'], hz: .6, grooves: ['BACK ROOM', 'LEATHER TEE', 'SIDE B', 'FUZZ PEDAL', 'BUS TOUR', 'NEON DINER', 'CHEWED TAPE', 'ENCORE'] },
  { name: 'HUMPHREY', style: 'TECH HOUSE', who: 'Humphrey the camel with a drink', sig: 'CAMEL RIDE', acc: '#ff9a2e', halo: ['#fff27a', '#ff4fa0', '#a02bff', '#0f3fd6'], hz: 9, grooves: ['POOL RULES', 'BUCKET HAT', 'LOW RIDER', 'SNACK BAR', 'TERRACE 4PM', 'RUBBER DUCK', 'BAD DOG', 'LOST SANDAL'] },
  { name: 'SSSVEN', style: 'TECHNO', who: 'Sssven the snake with a glow stick', sig: 'HISS', acc: '#ff4a5c', halo: ['#08080b', '#b7ff1f', '#08080b', '#ff2038'], hz: .42, grooves: ['CONCRETE', 'RED LIGHT', 'FREIGHT LIFT', 'NIGHT SHIFT', 'SHEET METAL', 'TUNNEL', 'BLACK ICE', 'POWER CUT'] },
  { name: 'SQUELCH', style: 'ACID', who: 'Squelch the frog', sig: 'FROG HOP', acc: '#39f06a', halo: ['#ffe52e', '#ff7a1f', '#ff2fd0', '#7a1fff'], hz: 9, grooves: ['WET PAINT', 'LIME CORDIAL', 'SLIP ROAD', 'GOO LAGOON', 'SUNRISE FIELD', 'RUBBER ROOM', 'OOZE CONTROL', 'MELT'] },
  { name: 'LEROY', style: 'FUNK / DISCO', who: 'Leroy the lion in a white suit', sig: 'SLAP SOLO', acc: '#ffe52e', halo: ['#fff27a', '#ff8a1f', '#ff2fa0', '#5a0fb8'], hz: 9, grooves: ['MIRROR LAKE', 'ROLLER RINK', 'VELVET ROPE', 'GOLD LAMÉ', 'TAXI HOME', 'SEQUIN STORM', 'MOON BOOTS', 'BROKEN HEEL'] },
  { name: 'TOCO', style: 'LATIN TECH HOUSE', who: 'Toco the toucan on the congas', sig: 'CONGA SOLO', acc: '#ff9a2e', halo: ['#ffe52e', '#ff2f6d', '#00c2a8', '#1b1464'], hz: 9, grooves: ['MANGO STAND', 'LOUD SHIRT', 'ROOFTOP', 'HOT PAVEMENT', 'STREET PARADE', 'LAST FERRY', 'BEACH BUS', 'CONGA LINE'] }];
const grooveName = (f, g) => g ? CAST[f].grooves[g - 1] : 'BLANK';
const SCALES = ['minor', 'major', 'dorian', 'phrygian', 'mixolydian', 'harmonic minor'], SEMI = [[0, 2, 3, 5, 7, 8, 10], [0, 2, 4, 5, 7, 9, 11], [0, 2, 3, 5, 7, 9, 10], [0, 1, 3, 5, 7, 8, 10], [0, 2, 4, 5, 7, 9, 10], [0, 2, 3, 5, 7, 8, 11]];
const FXN = ['ZAP', 'RISE', '', 'SWELL', 'BLIP', 'BOOM', 'TICK', 'CHIRP'];
const DRUMS = ['kick', 'soft kick', 'clap', 'snare', 'hat', 'open hat', 'ride', 'shaker', 'tambourine', 'rim', 'conga', 'low conga', 'bell', 'tom', 'crash', 'snap'];
const drumName = i => (d[18] >> 2 === 6 && { 8: 'guiro', 9: 'clave', 13: 'timbale', 15: 'bongo' }[i]) || (d[18] >> 2 === 3 && d[126] & 32 && { 10: 'block', 11: 'low block', 12: 'tick', 13: 'ghost' }[i]) || (d[18] >> 2 === 3 && (d[126] & 48) === 16 && { 7: 'static', 10: 'tank', 11: 'pipe', 12: 'anvil', 13: 'clang' }[i]) || DRUMS[i];      // Toco's kits have their own, and techno has wood blocks and a soft snare
const MIN = ['C', 'C♯', 'D', 'E♭', 'E', 'F', 'F♯', 'G', 'G♯', 'A', 'B♭', 'B'], MAJ = ['C', 'D♭', 'D', 'E♭', 'E', 'F', 'F♯', 'G', 'A♭', 'A', 'B♭', 'B'];
const NEW = 0, GROOVE = 1, CHAR = 2, K1 = 3;
const camelot = (k, maj) => ((maj ? k : k + 3) * 7 % 12 + 7) % 12 + 1;

/* ---------- saved things, in this browser only ---------- */
const b64 = { to: u => { let s = ''; for (let i = 0; i < u.length; i += 4096) s += String.fromCharCode(...u.subarray(i, i + 4096)); return btoa(s); },
  from: s => Uint8Array.from(atob(s), c => c.charCodeAt(0)) };
const load = k => { try { const s = localStorage.getItem('tusk1:' + k); return s ? b64.from(s) : null; } catch { return null; } };
const save = (k, u) => { try { localStorage.setItem('tusk1:' + k, b64.to(u)); } catch { } };
// s and c0 to c47 are what is saved now; loop and clip0 to clip15 came from the version with only Tusk, are read once and left alone
const moved = load('s') || load('moved'), saved = { state: load('s') || load('loop'), clips: Array.from({ length: 48 }, (_, i) => load('c' + i) || (moved || i > 15 ? null : load('clip' + i))), own: load('own') };
const wasm = b64.from(HP_WASM);

/* ---------- sound ---------- */
let ctx, port, d = new Int32Array(143), peek, waiting = [];
const send = (...m) => port ? port.postMessage(m) : waiting.push(m);
const seed = () => (Math.random() * 4294967295 >>> 0) || 1;
function restore(x) {
  const put = (i, b) => { if (b) { new Uint8Array(x.memory.buffer).set(b, x.hp_io()); x.hp_unpack(i, b.length); } };
  put(-1, saved.state); put(-2, saved.own); saved.clips.forEach((c, i) => put(i, c));
  x.hp_loaded();
}
const heard = e => {
  if (e.data.d) d = e.data.d;
  if (e.data.state) save('s', e.data.state);
  if (e.data.own) save('own', e.data.own);
  if (e.data.bytes) save('c' + e.data.clip, e.data.bytes);
};
// Everything starts inside the first touch, in the order iPhones need: say this is music (so the silent switch
// doesn't mute it), open the sound output, wake it. The engine then joins as soon as it has loaded.
let node, began = 0, lastBeat = 0, trouble = '', swapped = false;
async function boot() {
  const opts = { numberOfInputs: 0, outputChannelCount: [2], processorOptions: { wasm, state: saved.state, clips: saved.clips, own: saved.own, seed: seed() } };
  if (ctx.audioWorklet) {
    for (const url of ['data:text/javascript,' + encodeURIComponent(HP_WORKLET), URL.createObjectURL(new Blob([HP_WORKLET], { type: 'text/javascript' }))])   // Safari allows only the first inside an app's frame
      try { await ctx.audioWorklet.addModule(url); node = new AudioWorkletNode(ctx, 'house-party', opts); break; } catch (e) { trouble = String(e.message || e); }
  }
  if (!node) return backup();
  const me = node; me.onprocessorerror = () => backup();
  me.port.onmessage = e => { if (node !== me) return; if (e.data.err) { trouble = e.data.err; backup(); } else { lastBeat = performance.now(); heard(e); } };
  me.connect(ctx.destination); usePort(me.port);
}
function usePort(p) { port = p; waiting.forEach(m => p.postMessage(m)); waiting = []; }
async function backup() {                            // the engine on the page itself, if the audio thread won't take it
  if (swapped) return; swapped = true;
  try { const was = node, playing = d[0]; node = null; port = null; try { was?.disconnect(); } catch { }
    node = await mainThread(); node.connect(ctx.destination); if (playing && was) waiting.unshift(['hp_button', 10, 1], ['hp_button', 10, 0]); usePort(port); trouble = '';
  } catch (e) { trouble = String(e.message || e); }
}
async function mainThread() {                        // for browsers with no AudioWorklet
  const x = (await WebAssembly.instantiate(wasm)).instance.exports; x.hp_init(ctx.sampleRate, seed()); restore(x);
  const n = ctx.createScriptProcessor(2048, 0, 2), disp = () => new Int32Array(x.memory.buffer, x.hp_disp(), 143).slice(); let k = 0, clips = disp()[40], own = disp()[86];
  n.onaudioprocess = e => {
    for (let i = 0; i < 2048; i += 128) { x.hp_render(128);
      e.outputBuffer.getChannelData(0).set(new Float32Array(x.memory.buffer, x.hp_left(), 128), i);
      e.outputBuffer.getChannelData(1).set(new Float32Array(x.memory.buffer, x.hp_right(), 128), i); }
    lastBeat = performance.now(); const dd = disp(), pack = i => { const l = x.hp_pack(i), p = x.hp_io(); return new Uint8Array(x.memory.buffer).slice(p, p + l); }; heard({ data: { d: dd } });
    if (dd[40] !== clips) { clips = dd[40]; heard({ data: { clip: dd[41], bytes: pack(dd[41]) } }); }
    if (dd[86] !== own) { own = dd[86]; heard({ data: { own: pack(-2) } }); }
    if (++k % 20 === 0) heard({ data: { state: pack(-1) } });
  };
  port = { postMessage: ([f, ...a]) => x[f](...a) };
  return n;
}
const names = [];
WebAssembly.instantiate(wasm).then(({ instance }) => {    // a silent copy, to show the saved loop before the first touch
  peek = instance.exports; peek.hp_init(44100, 1); restore(peek);
  if (!port) d = new Int32Array(peek.memory.buffer, peek.hp_disp(), 143).slice();
  if (!moved) { const old = saved.clips.map((c, i) => c && !load('c' + i)); old.forEach((o, i) => { const n = o && peek.hp_pack(i), p = peek.hp_io(); if (n) save('c' + i, new Uint8Array(peek.memory.buffer).slice(p, p + n)); }); save('moved', new Uint8Array(1)); }
  for (let l = 0; l < 5; l++) { names[l] = []; for (const from of l === 4 ? [0, 100, 200, 300, 400] : l ? [0, 100, 200, 300] : [0, 100, 200]) for (let p = 0; p < CAST.length * 4; p++) {      // 100: the first set of sounds, 200: what came between, for loops from then; 300: Squelch's third set
    const m = new Uint8Array(peek.memory.buffer); let a = peek.hp_patch_name(l, from + p), s = ''; while (m[a]) s += String.fromCharCode(m[a++]); names[l][from + p] = s; } }
}).catch(() => { });
const apple = /iP(hone|ad|od)/.test(navigator.userAgent) || (/Mac/.test(navigator.userAgent) && navigator.maxTouchPoints > 1);
let quiet;
function hush() {                                    // a silent track playing as media also gets past the silent switch, on older iPhones and inside apps
  if (!apple) return;
  if (!quiet) {
    const n = 8000, b = new Uint8Array(44 + n * 2), v = new DataView(b.buffer), t = (o, s) => [...s].forEach((c, i) => b[o + i] = c.charCodeAt(0));
    t(0, 'RIFF'); v.setUint32(4, 36 + n * 2, true); t(8, 'WAVEfmt '); v.setUint32(16, 16, true); v.setUint16(20, 1, true); v.setUint16(22, 1, true);
    v.setUint32(24, 8000, true); v.setUint32(28, 16000, true); v.setUint16(32, 2, true); v.setUint16(34, 16, true); t(36, 'data'); v.setUint32(40, n * 2, true);
    quiet = document.createElement('audio'); quiet.setAttribute('playsinline', ''); quiet.setAttribute('x-webkit-airplay', 'deny'); quiet.loop = true; quiet.preload = 'auto'; quiet.src = 'data:audio/wav;base64,' + b64.to(b);
  }
  if (quiet.paused) quiet.play().catch(() => { });
}
function wake() {                                    // phones only allow sound from inside a touch
  try { if (navigator.audioSession && navigator.audioSession.type !== 'playback') navigator.audioSession.type = 'playback'; } catch { }
  hush();
  if (!ctx) {
    try { ctx = new (window.AudioContext || window.webkitAudioContext)({ latencyHint: 'interactive' }); } catch (e) { trouble = String(e.message || e); return; }
    const one = ctx.createBufferSource(); one.buffer = ctx.createBuffer(1, 1, ctx.sampleRate); one.connect(ctx.destination); one.start();
    began = performance.now(); boot().catch(e => { trouble = String(e.message || e); });
  }
  if (ctx.state !== 'running') ctx.resume().catch(() => { });
}
for (const e of ['pointerup', 'touchend', 'click', 'keydown']) addEventListener(e, wake, true);
document.addEventListener('visibilitychange', () => { if (ctx) { if (document.hidden) quiet?.pause(); else if (ctx.state !== 'running') ctx.resume().catch(() => { }); } });
setInterval(() => {                                  // output open but the engine silent: try the backup
  const now = performance.now(); if (ctx?.state === 'running' && !document.hidden && now - Math.max(began, lastBeat) > 2500) backup();
}, 500);
const soundSign = now => !ctx || now - began < 1200 ? '' : ctx.state !== 'running' ? 'TAP FOR SOUND' : trouble && !port ? 'NO SOUND' : '';

/* ---------- knobs ---------- */
let volume = 80;
const turnKnob = (el, a) => el.style.setProperty('--a', a + 'deg');
function knob(home, id, label, opt) {
  const el = document.createElement('div'); el.className = 'knob'; el.id = id; el.tabIndex = 0;
  el.setAttribute('role', 'slider'); el.setAttribute('aria-label', label.toLowerCase()); el.setAttribute('aria-valuemin', 0); el.setAttribute('aria-valuemax', opt.max || 127); el.setAttribute('aria-valuenow', 0);
  el.dataset.p = opt.print; el.innerHTML = `<i></i><span>${label}</span>`; $(home).append(el);
  let drag = null, spin = 0;
  const step = n => { spin += n * 26; if (!opt.shown) turnKnob(el, spin); opt.turn(n); };
  el.addEventListener('pointerdown', e => { e.preventDefault(); el.setPointerCapture(e.pointerId); drag = { x: e.clientX, y: e.clientY, moved: 0 }; });
  el.addEventListener('pointermove', e => {
    if (!drag) return;
    const px = opt.px * Math.max(.8, innerWidth / 600), v = (e.clientX - drag.x) - (e.clientY - drag.y), n = Math.trunc(v / px);
    if (n) { drag.x = e.clientX; drag.y = e.clientY; drag.moved = 1; step(n); }
  });
  const up = e => { if (drag && !drag.moved && e.type === 'pointerup' && opt.tap) step(1); drag = null; };
  el.addEventListener('pointerup', up); el.addEventListener('pointercancel', up);
  let wheel = 0; el.addEventListener('wheel', e => { e.preventDefault(); wheel -= e.deltaY; const n = Math.trunc(wheel / 40); if (n) { wheel = 0; step(Math.sign(n)); } }, { passive: false });
  el.addEventListener('keydown', e => { const n = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1 }[e.key]; if (n) { e.preventDefault(); step(n); } });
  return el;
}
// ALGORITHM, new riffs: wait a moment to tell a slow click (a small variation) from a spin (a fresh idea)
let clicks = 0, clickTimer;
function newLoop(n) {
  if (d[3] === 4 && !btn.some((b, i) => i < 5 && b.classList.contains('down'))) return send('hp_turn', NEW, Math.sign(n), 0);   // in Edit: busier or simpler, click by click
  clicks += n; clearTimeout(clickTimer);
  clickTimer = setTimeout(sendClicks, 130);
}
function sendClicks() { const n = clicks; clicks = 0; clearTimeout(clickTimer); if (n >= 3) send('hp_turn', NEW, 1, 1); else if (n > 0) for (let i = 0; i < n; i++) send('hp_turn', NEW, 1, 0); else if (n < 0) send('hp_turn', NEW, -1, 0); }
// KNOB2 with an instrument held is its delay: a click or two moves the time, a spin the amount. A spin that began slowly puts the time back
const dly = { n: 0, count: 0, t: 0, spin: false, moved: false, was: 0, early: 0, timer: 0 };
const delayKnob = () => btn.some((b, i) => i > 0 && i < 5 && b.classList.contains('down')) && !(d[3] === 4 && d[80] === 5);
function delayTime() { clearTimeout(dly.timer); if (dly.count && !dly.spin) { if (!dly.moved) { dly.was = d[141]; dly.early = 0; } send('hp_turn', K1 + 1, dly.n, 2); dly.moved = true; dly.early += dly.n; } dly.n = dly.count = 0; }
function delayTurn(n) {
  const now = performance.now(); if (now - dly.t >= 500) dly.spin = dly.moved = false; dly.t = now;
  if (!dly.spin) { dly.n += n; dly.count += Math.abs(n); clearTimeout(dly.timer); if (dly.count < 3) { dly.timer = setTimeout(delayTime, 250); return; } dly.spin = true; if (dly.moved && dly.was !== d[141]) send('hp_turn', K1 + 1, dly.was - d[141], 2); n = dly.n + (dly.moved ? dly.early : 0); dly.n = dly.count = 0; }
  if (n) send('hp_turn', K1 + 1, n, 0);
}
const delayDone = () => { delayTime(); dly.spin = dly.moved = false; };
// in the FM-1's own order: MASTER, SELECT, PRESETS, ALGORITHM
const volEl = knob('#kl', 'vol', 'VOLUME', { print: 'MASTER', px: 3, max: 100, shown: 1, turn: n => { volume = Math.max(0, Math.min(100, volume + n * 2)); send('hp_volume', volume / 100); } });
const charEl = knob('#kl', 'char', 'ANIMAL', { print: 'SELECT', px: 30, tap: 1, turn: n => send('hp_turn', CHAR, Math.sign(n), 0) });
const grooveEl = knob('#kl', 'groove', 'SONG', { print: 'PRESETS', px: 30, tap: 1, turn: n => send('hp_turn', GROOVE, Math.sign(n), 0) });
const newEl = knob('#kl', 'new', 'NEW RIFFS', { print: 'ALGORITHM', px: 18, tap: 1, turn: newLoop });
const live = ['ENERGY', 'TONE', 'BOUNCE', 'REVERB'].map((t, i) => knob('#live', t.toLowerCase(), t, { print: 'KNOB' + (i + 1), px: 5, shown: 1, turn: n => i === 1 && delayKnob() ? delayTurn(n) : send('hp_turn', K1 + i, d[3] === 1 ? Math.sign(n) : n, 0) }));

/* ---------- buttons and keys ---------- */
function press(el, down, up, slide) {                // slide: dragging on the button, in steps: up and down, or (true) sideways
  const who = new Set(); let x0 = 0, y0 = 0, far = 0;
  el.addEventListener('pointerdown', e => { e.preventDefault(); el.setPointerCapture(e.pointerId); if (!who.size) { el.classList.add('down'); down(); } who.add(e.pointerId); x0 = e.clientX; y0 = e.clientY; far = 0; });
  if (slide) el.addEventListener('pointermove', e => {
    if (!who.has(e.pointerId)) return;
    const dx = e.clientX - x0, dy = y0 - e.clientY;
    if (!far) { if (Math.max(Math.abs(dx), Math.abs(dy)) < 12) return; far = Math.abs(dx) > Math.abs(dy) ? 2 : 1; if (far === 1) { y0 = e.clientY; return; } x0 -= Math.sign(dx) * 30; }
    if (far === 1) { const n = Math.trunc(dy / 2.4); if (n) { y0 -= n * 2.4; slide(n); } }
    else { const n = Math.trunc((e.clientX - x0) / 60); if (n) { x0 += n * 60; slide(Math.sign(n), true); } }
  });
  if (slide) el.addEventListener('keydown', e => { const n = { ArrowUp: 3, ArrowDown: -3 }[e.key], m = { ArrowRight: 1, ArrowLeft: -1 }[e.key]; if (n || m) { e.preventDefault(); down(); slide(n || m, !!m); up(); } });
  const off = e => { if (who.delete(e.pointerId) && !who.size) { el.classList.remove('down'); up(); } };
  el.addEventListener('pointerup', off); el.addEventListener('pointercancel', off); el.addEventListener('lostpointercapture', off);
  el.addEventListener('keydown', e => { if ((e.key === 'Enter' || e.key === ' ') && !e.repeat) { e.preventDefault(); e.stopPropagation(); wake(); down(); } });
  el.addEventListener('keyup', e => { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); e.stopPropagation(); up(); } });
}
const PRINT = ['FX', 'SEL', 'ENV', 'LFO', 'EDIT', 'GLO', 'HOME', 'SAVE', 'ARP', 'SEQ', 'PLAY', 'REC', 'OCT-', 'OCT+'];      // what the FM-1 has on each button
const SLOT = [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14];      // the upper keys: each sits between this lower key and the next
const make = (home, label, name) => { const b = document.createElement('button'); b.type = 'button'; b.textContent = label; b.setAttribute('aria-label', name || label.toLowerCase()); $(home).append(b); return b; };
const place = (b, i, half) => { b.style.setProperty('--i', i); b.style.setProperty('--j', i - half * 8); b.style.setProperty('--half', half); };
const btn = BUTTONS.map((t, i) => { const b = make(i > 11 ? '#oct' : '#btns', t); if (PRINT[i] !== t) b.dataset.p = PRINT[i]; b.style.setProperty('--c', LC[i] || '#ffe52e'); /* t0: TRACK held as the very first thing, before there is any sound to count the time; it counts from when the finger lifts */ let t0 = 0; press(b, () => { t0 = i === 8 && !port ? performance.now() : 0; sendClicks(); send('hp_button', i, 1); }, () => { sendClicks(); if (i < 5) delayDone(); const up = () => send('hp_button', i, 0); if (t0 && performance.now() - t0 > 2000) setTimeout(up, 2150); else up(); }, i < 5 && ((n, side) => side ? send('hp_turn', NEW, n, 0) : send('hp_level', i, n))); return b; });
const timed = i => i < 8 && i !== 4;
const fxDrag = (i, slow) => (n, side) => { if (d[136]) return; if (!side) { const k = slow(n); if (k) send('hp_turn', K1, k, 0); } else if (timed(i)) { const o = n > 0 ? 13 : 12; send('hp_button', o, 1); send('hp_button', o, 0); } };
const mov = MOVES.map((t, i) => { const b = make('#moves', t), s = SLOT[i]; place(b, s + .5, s > 7 ? 1 : 0); let part = 0; press(b, () => { part = 0; send('hp_move', i, 1); }, () => send('hp_move', i, 0), fxDrag(i, n => { part += n / 2; const k = Math.trunc(part); part -= k; return k; })); return b; });      // nothing is heard until you let go: until then it is only set up. A tap on, a tap off; BUILD and DROP end by themselves. While a key is held the knobs set its strength and OCT its speed. A mouse cannot hold one thing and turn another, so dragging the key does both: up and down strength, sideways speed
const moveName = m => m === 10 ? CAST[d[59]].sig : m === 3 ? 'BUILD UP' : MOVES[m];
const timing = (m, v) => (m === 1 ? ['¼ NOTES', '⅛ NOTES', '1/16 NOTES', '1/32 NOTES'][v + 1] : m === 7 ? ['1 BEAT', '¾ BEAT', '½ BEAT', '¼ BEAT'][v + 1] : m < 1 ? ['1 BEAT', '½ BEAT', '¼ BEAT', '⅛ BEAT', '1/16 BEAT'][v + 1] : ['8 BARS', '4 BARS', '2 BARS', '1 BAR', '½ BAR', '1 BEAT', '½ BEAT'][v + (m === 2 ? 4 : m === 3 ? 1 : 2)]) || '';      // how an effect's timing is said, from what the engine calls it
const key = Array.from({ length: 16 }, (_, i) => { const b = make('#keys', '', 'key ' + (i + 1)); b.dataset.k = i; place(b, i, i >> 3); return b; });
const keysDown = new Map();
{ // white keys: slide a finger along them to run up and down
  const at = keysDown, box = $('#keys'), find = e => { const k = document.elementFromPoint(e.clientX, e.clientY)?.dataset?.k; return k === undefined ? -1 : +k; };
  const set = (id, k) => { const was = at.has(id) ? at.get(id) : -1; if (was === k) return; if (was >= 0) send('hp_key', was, 0); if (k >= 0) send('hp_key', k, 1); at.set(id, k); };
  box.addEventListener('pointerdown', e => { e.preventDefault(); const k = find(e); try { e.target.releasePointerCapture(e.pointerId); } catch { } set(e.pointerId, k); });
  addEventListener('pointermove', e => { if (at.has(e.pointerId) && d[3] !== 2 && !(d[3] === 4 && (d[80] === 0 || d[80] === 3))) set(e.pointerId, find(e)); });
  for (const t of ['pointerup', 'pointercancel']) addEventListener(t, e => { if (at.has(e.pointerId)) { set(e.pointerId, -1); at.delete(e.pointerId); } });
  key.forEach((b, i) => { b.addEventListener('keydown', e => { if ((e.key === 'Enter' || e.key === ' ') && !e.repeat) { e.preventDefault(); e.stopPropagation(); send('hp_key', i, 1); } }); b.addEventListener('keyup', e => { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); e.stopPropagation(); send('hp_key', i, 0); } }); });
}
// on a computer: letters play the keys, 1 to 5 are the layers, space is PLAY, L is new riffs (with shift: a fresh idea)
const typed = {}, LET = 'asdfghjkzxcvbnm,';
const mapKey = e => e.code === 'Space' ? ['hp_button', 10] : /^Digit[1-5]$/.test(e.code) ? ['hp_button', +e.code[5] - 1] : null;
addEventListener('keydown', e => {
  if (e.repeat || e.metaKey || e.ctrlKey || e.altKey) return;
  const m = mapKey(e), k = LET.indexOf(e.key.toLowerCase());
  if (m) { e.preventDefault(); typed[e.code] = m; send(...m, 1); }
  else if (e.code === 'KeyL') newLoop(e.shiftKey ? 3 : 1);
  else if (k >= 0) { typed[e.code] = ['hp_key', k]; send('hp_key', k, 1); }
});
addEventListener('keyup', e => { const m = typed[e.code]; if (m) { delete typed[e.code]; send(...m, 0); } });
for (const t of ['contextmenu', 'gesturestart', 'dblclick', 'selectstart']) document.addEventListener(t, e => e.preventDefault());
document.addEventListener('touchmove', e => e.preventDefault(), { passive: false });

// labels: whatever lettering the page ends up with, the longest word has to fit its button
const ruler = document.createElement('canvas').getContext('2d');
function fit(el) {
  const t = el.matches('.knob span') ? el : el.closest('button'); if (!t) return; t.style.fontSize = ''; const s = getComputedStyle(t), z = parseFloat(s.fontSize), home = t.tagName === 'SPAN' ? t.parentElement : t; ruler.font = `${s.fontWeight} ${z}px ${s.fontFamily}`;
  const w = Math.max(0, ...(t.tagName === 'SPAN' ? [t.textContent] : t.textContent.split(' ')).map(x => ruler.measureText(x).width + x.length * (parseFloat(s.letterSpacing) || 0))), room = home.clientWidth - (t.tagName === 'SPAN' ? 6 : 1.5); if (w > room && room > 0) t.style.fontSize = (z * room / w).toFixed(2) + 'px';
}
const fitAll = () => document.querySelectorAll('main button, .knob span').forEach(fit);
new MutationObserver(m => new Set(m.map(x => x.target)).forEach(fit)).observe($('main'), { childList: true, subtree: true });
addEventListener('resize', fitAll); document.fonts?.ready.then(fitAll); document.fonts?.addEventListener?.('loadingdone', fitAll); fitAll();

/* ---------- lights ---------- */
const lamp = (el, c, on) => { if (el['_' + c] !== on) { el['_' + c] = on; el.classList.toggle(c, on); } };
function lights() {
  const page = d[3], sel = d[2];
  btn.forEach((b, i) => { lamp(b, 'on', !!(d[4] >> i & 1)); lamp(b, 'glow', !!(d[5] >> i & 1)); if (i < 5) { lamp(b, 'sel', (page === 0 || page === 4) && i === sel && (page === 4 || !!d[46])); lamp(b, 'off', d[13 + i] === 3); const v = d[53 + i]; if (b._l !== v) { b._l = v; b.style.setProperty('--l', (100 * v / 63).toFixed(0) + '%'); } } });
  const held = btn.findIndex((b, i) => i < 5 && b.classList.contains('down')), hue = held < 0 ? sel : held, lack = [0, 1, 2, 3, 4].findIndex(i => !(d[13 + i] & 5)), ring = held >= 0 ? LC[held] : page === 4 ? LC[sel] : lack >= 0 ? LC[lack] : '#ffe52e'; if (newEl._hue !== ring) { newEl._hue = ring; newEl.style.setProperty('--c', ring); }
  // the knobs say what they do: while an instrument is held four of them belong to it, and Edit has its own
  const riffs = d[121] ? held * 32 + d[121] : 0; if (key._r !== riffs) { key._r = riffs; key.forEach((k, i) => { k.textContent = i >= d[121] ? '' : held === 0 ? 'SNARE' : held === 1 && i < 2 ? ['OFF BEAT', 'PUMP'][i] : i + 1; }); $('#keys').classList.toggle('riffs', !!riffs); if (riffs) $('#keys').style.setProperty('--c', LC[held]); else key._sel = -1; }
  const keepIt = page === 4 && (d[80] === 1 || d[80] === 2 || d[80] === 5) ? 'SAVE' : 'CLIPS'; if (btn[7].textContent !== keepIt) { btn[7].textContent = keepIt; btn[7].setAttribute('aria-label', keepIt === 'SAVE' ? 'save as your own sound' : 'clips'); }
  const ed = page === 4, ep = d[80], touching = keysDown.size > 0, ADD = ['ADD DRUMS', 'ADD BASS', 'ADD CHORDS', 'ADD LEAD', 'ADD CANDY'], L = ['ANIMAL', 'SONG', ADD[lack] || 'NEW RIFFS', 'ENERGY', 'TONE', 'BOUNCE', 'REVERB'];
  if (held >= 0) { L[0] = 'WHO PLAYS'; L[1] = held ? 'SOUND' : 'DRUM KIT'; L[2] = d[13 + held] & 5 ? 'NEW RIFF' : ADD[held]; L[3] = 'LEVEL'; if (ed && ep === 5 && held) [L[3], L[4], L[5], L[6]] = editKnobs(5, held, 0, 1); else if (held) { L[4] = 'DELAY'; L[5] = 'REVERB'; L[6] = 'RELEASE'; } }
  else if (ed) { L[0] = 'PAGE'; L[1] = sel ? 'SOUND' : 'DRUM KIT'; L[2] = 'BUSY'; [L[3], L[4], L[5], L[6]] = editKnobs(ep, sel, touching); }
  else if (page === 1) { L[3] = 'KEY'; L[4] = 'A OR B'; L[5] = d[85] ? 'FOLLOW' : 'SPEED'; if (d[85]) L[6] = ''; }
  else if (d[139] & 1) { L[4] = 'HIGH'; L[5] = 'MID'; L[6] = 'LOW'; }
  const fxh = held < 0 && d[135] >> 16 & 1; if (fxh) L[3] = L[4] = L[5] = L[6] = 'STRENGTH';      // an effect's key is held
  [charEl, grooveEl, newEl, ...live].forEach((k, i) => { const t = L[i], own = fxh && i > 2 || (held >= 0 ? held > 0 || i < 4 : ed ? true : page === 1 ? i > 2 : page === 0 && d[139] & 1 && i > 3), c = own ? fxh && i > 2 ? '#ffe52e' : held >= 0 ? LC[held] : ed ? LC[sel] : '#ffe52e' : ''; if (k._t !== t + c) { k._t = t + c; k.lastChild.textContent = t; k.setAttribute('aria-label', t.toLowerCase()); k.classList.toggle('mine', own && !!t); k.style.setProperty('--h1', c); } });
  const oc = d[123] || (ed && !fxh && sel ? 6 : 0) || (d[134] ? (d[134] & 255) === 2 ? 4 : 5 : 0); if (btn[12]._m !== oc) { btn[12]._m = oc; [['OCTAVE -', 'OCTAVE +'], ['SHORTER', 'LONGER'], ['REVERB -', 'REVERB +'], ['UNDO', 'REDO'], ['SLOWER', 'FASTER'], ['SHORTER', 'LONGER'], ['RIFF DOWN', 'RIFF UP']][oc].forEach((t, i) => { const b = btn[12 + i]; b.textContent = t; b.setAttribute('aria-label', ['keys an octave down', 'keys an octave up', 'shorter loop', 'longer loop', 'smaller reverb', 'bigger reverb', 'undo', 'redo', 'effect slower', 'effect faster', 'effect shorter', 'effect longer', 'the whole riff an octave down', 'the whole riff an octave up'][oc * 2 + i]); }); }
  for (const e of [btn[12], btn[13]]) if (e._c !== (oc > 1 && oc < 6 ? 9 : hue)) { e._c = oc > 1 && oc < 6 ? 9 : hue; e.style.setProperty('--c', LC[e._c] || '#fff3e2'); }
  if (mov._f !== d[59]) { mov._f = d[59]; mov[10].textContent = CAST[d[59]].sig; mov[10].setAttribute('aria-label', CAST[d[59]].sig.toLowerCase()); }
  if (mov._l !== d[136]) { mov._l = d[136]; $('#board').classList.toggle('little', !!d[136]); mov.forEach((b, i) => b.setAttribute('aria-label', d[136] ? 'black key ' + (i + 1) : moveName(i).toLowerCase())); }
  mov.forEach((b, i) => { const on = !!(d[42] >> i & 1), wait = !!(d[137] >> i & 1); if (b._ap !== on) { b._ap = on; b.setAttribute('aria-pressed', on); } lamp(b, 'on', on || (wait && !calm.matches && performance.now() % 300 < 150)); lamp(b, 'wait', wait); });      // one that waits for its turn winks
  if (key._sel !== sel + page * 8) { key._sel = sel + page * 8; $('#keys').style.setProperty('--c', page === 2 || page === 3 ? '#ffe52e' : LC[sel]); key.forEach((k, i) => k.setAttribute('aria-label', page === 2 ? 'clip ' + (i + 1) : page === 4 ? 'step or key ' + (i + 1) : sel ? 'key ' + (i + 1) : drumName(i))); }
  key.forEach((b, i) => { lamp(b, 'on', !!(d[6] >> i & 1)); lamp(b, 'gl', !!(d[7] >> i & 1)); lamp(b, 'no', page === 0 && sel === 0 && !!(d[44] >> i & 1)); });
  live.forEach((k, i) => { let v = ed ? ep === 1 || ep === 2 || (ep === 4 && i < 3) ? d[116 + i] + 64 : 64 : d[23 + i]; if (held > 0 && (i === 1 || i === 2)) v = (d[140] >> (i - 1) * 16 & 127) * 1.27; else if (page === 0 && held < 0 && d[139] & 1 && i) v = d[139] >> i * 8 & 255; if (fxh) v = (d[135] >> 8 & 255) * 1.27; if (k._v !== v) { k._v = v; turnKnob(k, (v / 127 - .5) * 270); k.setAttribute('aria-valuenow', v); } });
  if (volEl._v !== volume) { volEl._v = volume; turnKnob(volEl, (volume / 100 - .5) * 270); volEl.setAttribute('aria-valuenow', volume); }
}

/* ---------- Tusk's screen, 240 by 240 ---------- */
const cv = $('#scr'), g = cv.getContext('2d', { willReadFrequently: true }), W = 240, img = g.createImageData(W, W), px = new Uint32Array(img.data.buffer);
const hex = c => 0xff000000 | parseInt(c.slice(5, 7), 16) << 16 | parseInt(c.slice(3, 5), 16) << 8 | parseInt(c.slice(1, 3), 16);
const WIN = hex('#2fe0b0'), WIN2 = hex('#ffe52e'), TOWN = hex('#3a0f78');
const pal = a => { const c = a.map(hex), n = c.map(v => { const m = (s, t) => Math.round((v >>> s & 255) * .32 + t * .5) << s; return 0xff000000 | m(16, 0x74) | m(8, 0x1a) | m(0, 0x34); }); return [n, c]; };   // [asleep, playing]
const map = f => { const a = new Float32Array(W * W); for (let y = 0, i = 0; y < W; y++) for (let x = 0; x < W; x++, i++) a[i] = f(x, y); return a; };
const cyc = (v, n) => { v %= n; return (v < 0 ? v + n : v) | 0; };
// each backdrop: worked out once, then only its colours move. at(i, t): the colour of dot i when the drift has reached t
const SCENES = [() => {
  const hh = new Uint8Array(W), town = new Uint8Array(W * W), sun = new Float32Array(W * W).fill(-1), P = pal(['#ff5a1f', '#ff9a2e', '#ffd42e', '#ff4fa0', '#c42bd6', '#6a1fd0']), S = ['#fff27a', '#ff5a1f'].map(hex);
  for (const [a, b, h] of [[0, 30, 84], [30, 58, 112], [58, 84, 70], [150, 176, 82], [176, 208, 118], [208, 240, 92]]) hh.fill(h, a, b);
  const sky = map((x, y) => { const i = y * W + x, r = Math.hypot(x - 186, y - 66), t = Math.atan2(y - 66, x - 186); if (r < 42 + 3 * Math.sin(t * 9)) sun[i] = r / 7;
    const xs = Math.max(0, Math.min(239, Math.trunc(x + 7 * Math.sin(y / 12)))); if (y > 206 - hh[xs]) town[i] = xs % 14 < 6 && y % 16 < 8 ? 2 : 1; return (y + 10 * Math.sin(x / 23) + 6 * Math.sin(x / 11 + y / 30)) / 13 + 6; });
  return (i, t, on, beat) => town[i] ? town[i] === 2 ? on && beat ? WIN2 : WIN : TOWN : sun[i] >= 0 ? S[cyc(sun[i] - t * 2, 2)] : P[on][cyc(sky[i] - t * 6, 6)];
}, () => {
  const P = pal(['#19c9d4', '#ff9a2e', '#ff3fa4', '#19c9d4']), D = hex('#07353f'), v = new Uint8Array(W * W);
  const u = map((x, y) => { const r = Math.hypot(x - 121, y - 96), t = Math.atan2(y - 96, x - 121), l = Math.log(r + 2); v[y * W + x] = Math.floor(t / (2 * Math.PI) * 20 + .7 * Math.sin(l * 4) + 40) & 1; return l * 5 + t / Math.PI * 2 + 40; });
  return (i, t, on) => { const q = Math.floor(u[i] - t * 4); return (q + v[i]) & 1 ? P[on][cyc(u[i], 4)] : D; };
}, () => {
  const P = pal(['#0f3fd6', '#00a7ff', '#2ff0d0', '#ffe52e', '#ff9a2e', '#ff4fa0', '#a02bff']), B = [[36, 60, 26], [205, 46, 30], [214, 140, 26], [24, 158, 24], [120, 10, 28], [120, 190, 40]];
  const f = map((x, y) => 9 * B.reduce((s, [a, b, z]) => s + Math.exp(-((x - a + 8 * Math.sin(y / 17)) ** 2 + (y - b) ** 2) / (2 * z * z)), 0) + y / 60); return (i, t, on) => P[on][cyc(f[i] - t * 7, 7)];
}, () => {
  const K = hex('#08080b'), P = pal(['#e9e9ee', '#ff2038']), q = map((x, y) => { const r = Math.hypot(x - 120, y - 96), t = Math.atan2(y - 96, x - 120); return r / 15 + t / Math.PI * 3 + .35 * Math.sin(6 * t) + 60; });
  return (i, t, on) => { const v = Math.floor(q[i] - t * 6); return v & 1 ? P[on][((v >> 1) % 3 + 3) % 3 === 1 ? 1 : 0] : K; };
}, () => {
  const P = pal(['#ff2fd0', '#7a1fff', '#2b4bff', '#00d5ff', '#39f06a', '#ffe52e', '#ff7a1f']), f = map((x, y) => (3 * Math.sin(x / 26 + Math.sin(y / 19)) + 3 * Math.sin(y / 21 + 1.4 * Math.sin(x / 33)) + 2 * Math.sin((x + y) / 29)) * 1.35 + 20);
  return (i, t, on) => P[on][cyc(f[i] - t * 7, 7)];
}, () => {
  const P = pal(['#5a0fb8', '#ff2fa0', '#ff8a1f', '#2a0a6e', '#00b8d9', '#ffe52e']), F = pal(['#ff2fa0', '#ffe52e', '#00c9ff', '#5a0fb8']);
  const f = map((x, y) => { if (y > 164) { const z = y - 155; return Math.floor((x - 120) / z * 1.7 + .5 * Math.sin(z / 7) + 80) + Math.floor(132 / z); } const r = Math.hypot(x - 120, y - 80); return Math.atan2(y - 80, x - 120) / (2 * Math.PI) * 18 + r / 34 + .5 * Math.sin(r / 13) + 12; });
  return (i, t, on) => i >= 165 * W ? F[on][cyc(f[i] - t * 4, 4)] : P[on][cyc(f[i] - t * 6, 6)];
}, () => {                                           // fans, each row tucked behind the one below
  const P = pal(['#ff2f6d', '#ff9a2e', '#ffe52e', '#00c2a8', '#1b1464', '#ff4fd8']), f = map((x, y) => {
    for (let r = Math.floor(y / 24) + 3; r > -3; r--) { const cy = r * 24 + 14, o = r & 1 ? 0 : 40, cx = Math.round((x - o) / 80) * 80 + o, q = Math.hypot(x - cx, (y - cy) * 1.08); if (q < 45) return q / 7.5 + (((r % 3) + 3) % 3) * 2 + 6; } return 6; });
  return (i, t, on) => P[on][cyc(f[i] - t * 6, 6)];
}], scenes = [], HALO = CAST.map(c => c.halo.map(hex));
const poses = CAST.map(() => []), faces = [];       // for each animal and pose: the pixels, and how far every other pixel is from them
function meet(f) {                                   // an animal's pictures, got ready the first time they are needed
  if (poses[f].loading) return; poses[f].loading = 1; const im = new Image();
  im.onload = () => { const c = document.createElement('canvas'); c.width = 1440; c.height = 240; const q = c.getContext('2d', { willReadFrequently: true }); q.drawImage(im, 0, 0);
    for (let p = 0; p < 6; p++) { const s = new Uint32Array(q.getImageData(p * 240, 0, 240, 240).data.buffer), f_ = new Float32Array(W * W), f1 = f_; for (let i = 0; i < f1.length; i++) f1[i] = s[i] >>> 24 > 127 ? 0 : 999;
      const pass = (a, b, st, o) => { for (let y = a; y !== b; y += st) for (let x = a; x !== b; x += st) { const i = y * W + x; let m = f1[i]; for (const [dx, dy, w] of o) { const u = x + dx * st, v = y + dy * st; if (u >= 0 && u < W && v >= 0 && v < W && f1[v * W + u] + w < m) m = f1[v * W + u] + w; } f1[i] = m; } };
      const O = [[-1, 0, 1], [0, -1, 1], [-1, -1, 1.414], [1, -1, 1.414], [-1, -2, 2.236], [1, -2, 2.236], [-2, -1, 2.236], [2, -1, 2.236]]; pass(0, W, 1, O); pass(W - 1, -1, -1, O);
      for (let i = 0; i < f1.length; i++) f1[i] += f1[i] ? 1.8 * Math.sin((i % W) / 9) + 1.8 * Math.sin((i / W | 0) / 8) : 0; poses[f].push({ s, f: f1 }); }
    const h = document.createElement('canvas'); h.width = h.height = 26; const k = h.getContext('2d'); k.imageSmoothingQuality = 'high'; k.drawImage(c, [70, 71, 70, 75, 70, 62, 70][f], [10, 2, 12, 28, 22, 12, 14][f], 100, 100, 0, 0, 26, 26); faces[f] = h; };
  im.src = CAST_PNG[f]; scenes[f] = SCENES[f]();
}
{ let n = 0; const next = () => { if (n < CAST.length) { meet(n++); setTimeout(next, 120); } }; setTimeout(next, 400); }     // the others, once the page is up
const face = (f, x, y, z = 26) => { reach(x, y, z, z); if (faces[f]) g.drawImage(faces[f], x, y, z, z); };

const FONT = z => `900 ${z}px "Arial Black","Avenir Next Condensed","Barlow Condensed",Arial,sans-serif`;
const cache = new Map();
document.fonts?.addEventListener?.('loadingdone', () => cache.clear());   // letters drawn before the lettering arrived
let area = null;                                     // while a pop-up is measured: how far it reaches
const reach = (x, y, w, h) => { if (area) { area[0] = Math.min(area[0], x); area[1] = Math.min(area[1], y); area[2] = Math.max(area[2], x + w); area[3] = Math.max(area[3], y + h); } };
let roomy = 228;
function wavy(t, x, y, z, col, wob = 2.6, ph = 0, fit = roomy) {  // big rubbery letters
  const id = t + z + col + fit; let c = cache.get(id);
  if (!c) { c = document.createElement('canvas'); const q = c.getContext('2d'); q.font = FONT(z); let w = q.measureText(t).width; if (w > fit - 8) { z = z * (fit - 8) / w; q.font = FONT(z); w = q.measureText(t).width; }
    c.width = Math.ceil(w) + 10; c.height = Math.ceil(z * 1.3) + 8; const k = c.getContext('2d'); k.font = FONT(z); k.lineJoin = 'round'; k.lineWidth = z > 14 ? 7 : 5; k.strokeStyle = INK; k.fillStyle = col; k.strokeText(t, 5, z + 2); k.fillText(t, 5, z + 2);
    if (cache.size > 60) cache.clear(); cache.set(id, c); }
  const x0 = x === null ? (W - c.width) / 2 : x;
  reach(x0 + 4, y + z * .28 - 2 - wob, c.width - 8, z * .72 + 6 + wob * 2);
  if (!wob) return void g.drawImage(c, Math.round(x0), y);
  for (let i = 0; i < c.width; i += 2) g.drawImage(c, i, 0, 2, c.height, Math.round(x0) + i, y + Math.round(wob * Math.sin(i / 9 + ph)), 2, c.height);
}
const text = (t, x, y, z, col, al = 'center') => { g.font = `800 ${z}px "Barlow Condensed","Avenir Next Condensed","Arial Narrow",Arial,sans-serif`; g.textAlign = al; g.fillStyle = col; if (area) { const w = g.measureText(t).width; reach(al === 'center' ? x - w / 2 : x, y - z * .8, w, z); } g.fillText(t, x, y); };
const box = (x, y, w, h, r, c) => { reach(x, y, w, h); g.fillStyle = c; g.beginPath(); g.roundRect ? g.roundRect(x, y, w, h, r) : g.rect(x, y, w, h); g.fill(); };
const code = v => { const k = (v - 1) % 12, m = (v - 1) / 12 | 0; return camelot(k, m) + (m ? 'B' : 'A'); };
const keyName = () => `${camelot(d[28], d[29])}${d[29] ? 'B' : 'A'} / ${(d[29] ? MAJ : MIN)[d[28]]} ${SCALES[d[110]]}${d[58] ? '*' : ''}`;
function keySign() {                                 // the key, on every page; * means there is more than one
  const t = keyName(); g.font = '800 14px "Barlow Condensed","Avenir Next Condensed","Arial Narrow",Arial,sans-serif'; const w = Math.ceil(g.measureText(t).width) + 12;
  box(235 - w, 24, w, 17, 8, '#0e0b14'); text(t, 235 - w / 2, 37, 14, '#fff'); cv.setAttribute('aria-label', CAST[d[59]].who + ', ' + CAST[d[59]].style.toLowerCase() + '. ' + d[27] + ' BPM. Key ' + t);
}
let phase = 0, faceWas = -1, pop = 0, last = 0, flash = 0, wasDrop = 0, hands = 0, kickWas = 0;
function picture(now, dt) {
  const playing = d[0], build = (d[38] & 0xffff) / 1000, building = d[38] >> 16 & 1, dropping = d[38] >> 17 & 1, kick = d[37] / 1000, mv = d[42], en = d[23] / 127, still = calm.matches;
  const beat = d[1] >> 2, tape = mv >> 2 & 1;
  const F = d[59]; if (F !== faceWas) { if (faceWas >= 0) pop = 1; faceWas = F; meet(F); } pop = Math.max(0, pop - dt * 2.2);
  phase += still ? 0 : dt * Math.min(CAST[F].hz, playing ? tape ? .06 : .22 + en * .35 + build * 1.6 : .05);
  if (wasDrop && !dropping && playing) { flash = 1; hands = 1; } wasDrop = dropping; flash = Math.max(0, flash - dt * 5); hands = Math.max(0, hands - dt / 3.6);
  let p = 5; if (playing) p = hands > 0 ? 3 : building ? 4 : (d[13 + 2] & 3) === 1 || (d[13 + 3] & 3) === 1 ? 1 + (d[1] >> (F === 3 ? 2 : 1) & 1) : F && beat & 1 ? 1 + (beat >> 1 & 1) : 0;
  if (d[6] && d[2] && d[3] === 0) p = 1 + (Math.clz32(d[6] & 0xffff) & 1);
  const pose = poses[F][p]; if (!pose) return;
  const bob = still ? 0 : playing ? Math.round(3 - 6 * kick) : Math.round(1.5 * Math.sin(now / 900)), shake = !still && mv & 3 ? (now / 40 & 1 ? 4 : -4) : 0;
  const w = 5.5 + build * 9 + (still ? 0 : kick * 1.4 + pop * pop * 46), hp = phase * 4, scene = scenes[F], halo = HALO[F], on = playing ? 1 : 0, odd = beat & 1, { s, f } = pose, inv = flash > .35 && !still ? 0x00ffffff : 0;
  for (let y = 0, i = 0; y < W; y++) for (let x = 0; x < W; x++, i++) {
    let yy = y - bob, xx = x + shake, c; if (xx < 0) xx = 0; if (xx > 239) xx = 239; if (yy < 0) yy = 0; if (yy > 239) yy = 239;
    const j = yy * W + xx, m = f[j];
    if (m === 0) c = s[j];
    else if (m < 4 * w) { let q = (Math.max(0, m) / w - hp) % 4; if (q < 0) q += 4; c = halo[q | 0]; }
    else c = scene(i, phase, on, odd);
    px[i] = c ^ inv;
  }
  g.putImageData(img, 0, 0);
}
const soundName = (l, code) => { const p = code % 100, set = l === 4 && p >> 2 === 3 && d[126] & 512 ? 400 : l && p >> 2 === 4 && d[125] >> (3 + l) & 1 ? 300 : !l || d[126] >> (l - 1) & 1 ? 0 : p === 12 && (l === 2 || l === 3) && d[125] >> l & 1 ? 200 : 100; return (names[l]?.[set + p] || '') + (code > 99 ? ' ' + (code / 100 | 0) : ''); };
const BARS = n => ({ 4: '¼ BAR', 8: '½ BAR', 16: '1 BAR', 32: '2 BARS', 64: '4 BARS' })[n] || '';
// Everything that comes up over the picture sits on one solid panel with a white edge: it is drawn unseen first, to know how big the panel has to be
function message(now) {
  g.save(); roomy = 208; if (d[3] === 4) g.translate(0, -14);      // on the edit pages, clear of what the knobs say
  area = [999, 999, -999, -999]; g.globalAlpha = 0; words(now); const [x0, y0, x1, y1] = area; area = null; g.globalAlpha = 1;
  if (x1 > x0) { const low = d[3] === 4 ? 200 : 199; if (y1 + 7 > low) g.translate(0, low - y1 - 7);      // never over the instruments
    const x = Math.max(3, x0 - 9), y = y0 - 7, w = Math.min(237, x1 + 9) - x, h = y1 + 7 - y; box(x, y, w, h, 11, '#fff'); box(x + 2, y + 2, w - 4, h - 4, 9, '#0e0b14'); words(now); }
  roomy = 228; g.restore();
}
function words(now) {                              // words only answer something you did. The instruments start at 202: nothing here may reach them
  const [m, a, b, age] = d.slice(31, 35), t = now / 160, sign = soundSign(now);
  if (sign) { wavy(sign, null, 134, 30, '#fff', 3, t); if (trouble) box(0, 180, 240, 18, 0, '#3a3348'), text(trouble.slice(0, 48), 120, 192, 11, '#fff'); return; }
  if (d[35]) { if (now % 700 < 520) wavy('ADD IT?', null, 148, 38, LC[d[35] - 1], 3, t); return; }
  if (!m || age > (m === 5 ? 1500 : 1100)) {          // what the effect that is on is set to, and the one whose key is held
    const f = d[135], q = (f & 255) - 1, h = f >> 16 & 1, on = (d[134] & 255) - 1, L = [];
    if (h) { if (f >> 17 & 1 && d[0]) L.push(q === 4 ? 'LET GO TO DROP' : 'LET GO TO START'); if (d[138]) L.push('TAP PARTS TO LEAVE THEM OUT'); if (q !== on && q !== 4) L.push(moveName(q)); }
    let beats = 0; if (!h && d[137]) { const n = d[137] >> 16, who = moveName((d[137] >> 12 & 15) - 1); if (n > 16) L.push(`${who} IN ${Math.ceil(n / 16)} BARS`); else { beats = Math.max(1, Math.ceil(n / 4)); L.push(who, 0); } }      // it waits for its turn: whole bars, then the beats of the last one
    if (on >= 0) L.push(`${moveName(on)} ${timing(on, (d[134] >> 8 & 255) - 8)}`);
    if (h) L.push(`STRENGTH ${f >> 8 & 255}%`, timed(q) ? 'DRAG KEY: UP/DOWN %, SIDEWAYS SPEED' : 'DRAG KEY UP OR DOWN');
    L.reverse().forEach((s, i) => { const y = 188 - i * 19; if (s) text(s, 120, y, i || !h ? 15 : 13, i || !h ? '#ffe52e' : '#fff'); else for (let k = 0; k < 4; k++) { const now = 4 - k === beats, x = 87 + k * 22; if (now) box(x - 9, y - 14, 18, 18, 9, '#ffe52e'); text(4 - k, x, y, 16, now ? INK : '#8d86a0'); } });
    return; }
  const big = (x, c = "#ffe52e", z = 32) => wavy(x, null, 156, z, c, 3, t);
  if (m === 32) { const v = d[133]; box(24, 62, 192, 92, 10, '#0e0b14e0'); envCurve(36, 76, 168, 66, LC[a]); big(b === 0 ? 'ATTACK ' + ms(d[128]) : b === 4 ? 'RELEASE ' + ms(d[132]) : 'LENGTH ' + (v > 0 ? '+' : v < 0 ? '−' : '') + Math.abs(v), LC[a], 28); }
  const all = LC[a] || '#fff';                         // 5: every part at once
  if (m === 34 || m === 35) { wavy(moveName(a), null, 122, 24, '#fff', 2, t); if (m === 34) big(b & 48 && age < 500 ? b & 16 ? (a === 1 ? 'FASTEST' : 'SHORTEST') : a === 1 ? 'SLOWEST' : 'LONGEST' : timing(a, (b & 15) - 8), '#ffe52e', 34); else { big(b + '%', '#ffe52e', 28); box(30, 187, 180, 12, 6, '#3a3348'); box(33, 190, 174 * b / 100, 6, 3, '#ffe52e'); } }
  if (m === 36) { wavy('LITTLE HANDS', null, 118, 28, '#ffe52e', 2, t); if (a === 2) { box(30, 160, 180, 14, 7, '#3a3348'); box(33, 163, 174 * Math.min(100, b) / 100, 8, 4, '#ffe52e'); wavy(d[136] ? 'KEEP HOLDING: EFFECTS' : 'KEEP HOLDING: ON', null, 180, 18, '#fff', 0, t); } else { wavy(a ? 'ON' : 'OFF', null, 148, 36, '#fff', 2, t); if (!a) wavy('EFFECTS ARE BACK', null, 186, 16, '#fff', 0, t); } }
  if (m === 37) big(LAYERS[a] + (b ? ' COMES BACK' : ' STAYS OUT'), b ? LC[a] : '#fff', 26); else if (m === 38) big('CANCELLED'); else if (m === 39) { big(a ? 'HIGH MID LOW' : 'TONE BOUNCE', '#ffe52e', 28); wavy(a ? 'TAP TRACK TO GO BACK' : 'AND REVERB', null, 130, 16, '#fff', 0, t); } else if (m === 43) big('RIFF ' + (a > 0 ? '+' : a < 0 ? '−' : '') + Math.abs(a) + (a ? ' OCTAVE' + (Math.abs(a) > 1 ? 'S' : '') : ' AS WRITTEN'), LC[b], 26);
  if (m === 40 || m === 41) { const l = d[140] >> 8 & 7, on = LC[l] || '#ffe52e'; box(24, 118, 192, 62, 10, '#0e0b14e0'); text('DELAY', 120, 134, 14, '#fff'); [[['¼', '½', '¾', '1'][d[141] - 1] + ' BEAT', m === 41], [(d[140] & 127) + '%', m === 40]].forEach(([s, now], i) => { box(30 + i * 92, 140, 88, 32, 8, now ? on : '#2b2636'); text(s, 74 + i * 92, 163, 21, now ? INK : '#cfc6dd'); }); }      // both values, the one that moved in colour
  if (m === 42) { big('REVERB ' + b + '%', LC[a], 28); box(30, 187, 180, 12, 6, '#3a3348'); box(33, 190, 174 * b / 100, 6, 3, LC[a]); }
  if (m === 33) big(LAYERS[a] + (b ? ' ON' : ' OFF'), b ? LC[a] : '#fff');
  if (m === 1) big(a + ' BPM'); else if (m === 2) big('SAVED'); else if (m === 4) big(BARS(b), LC[a]); else if (m === 5) big(soundName(a, b), LC[a], 28);
  else if (m === 6) big('ADDED', LC[a]); else if (m === 7) big(a === 8 ? d[136] ? 'HOLD FOR EFFECTS' : 'HOLD: LITTLE HANDS' : 'HOLD TO EDIT', '#fff', 26);
  else if (m === 8) { box(40, 176, 160, 20, 10, '#3a3348'); const v = b === 64 && a > 3 ? .5 : b / 127; wavy(['ENERGY', 'TONE', 'BOUNCE', 'REVERB', 'HIGH', 'MID', 'LOW'][a] || '', null, 140, 26, '#fff', 2, t); if (a === 1 || a > 3) { box(118, 180, 4, 12, 0, '#8d86a0'); box(v < .5 ? 44 + 152 * v : 120, 180, Math.max(3, Math.abs(v - .5) * 152), 12, 5, '#ffe52e'); } else box(44, 180, 152 * v + 2, 12, 6, '#ffe52e'); }
  else if (m === 9) big(grooveName(d[59], a)); else if (m === 10) big('FRESH!', all); else if (m === 11) big('TWIST', all); else if (m === 12) big('BACK', all); else if (m === 13) big('SWAPPED'); else if (m === 16) big(LAYERS[a], LC[a]); else if (m === 17) big(b & 1 ? b & 2 ? 'BUSIEST' : 'BUSIER' : b & 2 ? 'SIMPLEST' : 'SIMPLER', LC[a]);
  else if (m === 20) big(['UNDONE', 'REDONE', 'NOTHING TO UNDO', 'NOTHING TO REDO'][a], '#fff', 26); else if (m === 21) big(a ? ['', 'ALL 64 ARE FULL', 'REMOVED', 'TURN A KNOB FIRST'][a] : 'KEPT AS YOURS', LC[d[2]], 26);
  else if (m === 22) big(SCALES[a].toUpperCase(), '#ffe52e', 26); else if (m === 23) big(CAST[a].name + '’S CHORDS', CAST[a].acc, 26); else if (m === 24) big(a ? names[0][(a - 1 >> 1) * 4 + (a - 1 & 1)] : 'OWN KIT', LC[0], 26); else if (m === 26) big(b ? 'OWN KEY' : 'FOLLOWS THE SONG', LC[a], 26); else if (m === 28) big(a === 1 && b < 2 ? ['OFF-BEAT', 'PUMPING'][b] : 'RIFF ' + (b + 1), LC[a]); else if (m === 31) big(a ? `OCTAVE ${a > 0 ? '+' : '-'}${Math.abs(a)}` : 'OCTAVE 0', LC[b]); else if (m === 30) big(`REVERB ${a}%`); else if (m === 29) big(['NO SNARE', 'SNARE'][a], LC[0]); else if (m === 27) big('NO ROOM FOR MORE', '#fff', 24);
  else if (m === 18) { wavy(CAST[a].name, null, 108, 44, CAST[a].acc, 4, t); wavy(CAST[a].style, null, 162, 20, '#fff', 0); } else if (m === 19) { face(b, 100, 82, 40); wavy(CAST[b].name, null, 124, 28, LC[a], 3, t); wavy(CAST[b].style, null, 163, 18, '#fff', 0); }
  else if (m === 15) { wavy(LAYERS[a], null, 146, 24, LC[a], 3, t); box(30, 184, 180, 15, 7, '#3a3348'); box(33, 187, 174 * b / 63 + 1, 9, 4, LC[a]); g.fillStyle = '#fff'; g.fillRect(33 + 174 * 40 / 63, 185, 2, 13); }
}
function mainPage(now) {
  const F = d[59]; wavy(CAST[F].name, 4, 2, 21, CAST[F].acc, calm.matches ? 0 : 2.4, calm.matches ? 0 : now / 400);
  wavy(CAST[F].style, 4, 26, 13, '#fff', 0);
  wavy(`${d[30] ? grooveName(F, d[30]) + ' ' : ''}${d[27]} BPM`, 4, 43, 11, '#fff', 0);
  box(188, 6, 47, 16, 8, '#0e0b14'); for (let i = 0; i < 4; i++) { const on = d[0] && i === (d[1] >> 2 & 3); g.fillStyle = on ? '#ffe52e' : '#8d86a0'; g.beginPath(); g.arc(196 + i * 10.5, 14, on ? 4.2 : 3, 0, 7); g.fill(); }
  const m10 = d[31] >= 10 && d[31] <= 12 && d[34] < 1100 && now % 240 < 120;
  g.fillStyle = '#0e0b14'; g.fillRect(0, 202, 240, 38);
  for (let i = 0; i < 5; i++) { const h = d[13 + i], on = h & 1 && !(h & 2), x = 2 + i * 48; box(x, 204, 44, 34, 3, on ? LC[i] : '#2b2636'); if (i === d[2] && m10 && d[0]) { g.fillStyle = '#ffffff70'; g.fillRect(x, 204, 44, 34); } if (h === 3) { g.strokeStyle = LC[i]; g.lineWidth = 1.5; g.strokeRect(x + 1, 205, 42, 32); }
    if (i === d[2] && d[46]) { g.fillStyle = '#fff'; g.fillRect(x, 200, 44, 3); }
    if (h & 1 && (d[18 + i] >> 2) !== F) face(d[18 + i] >> 2, x + 10, 177, 24);
    text(['DRUM', 'BASS', 'CHRD', 'LEAD', 'CNDY'][i].replace(/^.*$/, t => d[104 + i] ? code(d[104 + i]) : t), x + 22, 214, 11, on ? INK : h & 1 ? LC[i] : '#a49bb5');
    box(x + 7, 217, 30, 12, 3, on ? INK : '#14101c'); text(PRINT[i], x + 22, 227, 11, on ? '#fff' : '#cfc6dd');      // the name printed on its button, so it can be found on the real thing
    const n = { 4: 1, 8: 1, 16: 2, 32: 4, 64: 8 }[d[8 + i]], sz = n > 4 ? 3 : 5, cell = d[8 + i] / n, nowAt = d[1] % d[8 + i]; if (h & 1) for (let k = 0; k < n; k++) { g.fillStyle = on ? (d[0] && nowAt >= k * cell && nowAt < (k + 1) * cell ? '#fff' : INK) : '#6d6480'; g.fillRect(x + 22 - n * (sz + 2) / 2 + k * (sz + 2) + 1, 232, sz, 4); } }
  message(now);
}
function setupPage() {
  g.fillStyle = '#14101cec'; g.fillRect(0, 0, 240, 240); const own = d[85], v = own && d[104 + own], k = v ? (v - 1) % 12 : d[28], maj = v ? (v - 1) / 12 | 0 : d[29], n = camelot(k, maj), hue = i => `hsl(${i * 30} 95% ${62}%)`;
  for (let ring = 0; ring < 2; ring++) for (let i = 1; i <= 12; i++) { const a0 = (i - .5) * Math.PI / 6 - Math.PI / 2, on = i === n && ring === maj, r1 = ring ? 94 : 70, r0 = ring ? 71 : 47; g.beginPath(); g.arc(120, 100, r1 + (on ? 5 : 0), a0 + .02, a0 + Math.PI / 6 - .02); g.arc(120, 100, r0, a0 + Math.PI / 6 - .02, a0 + .02, true); g.closePath(); g.fillStyle = on ? '#fff' : hue(i); g.globalAlpha = on ? 1 : ring === maj ? .95 : .4; g.fill(); g.globalAlpha = 1;
    const am = a0 + Math.PI / 12, rm = (r0 + r1) / 2; text(i + (ring ? 'B' : 'A'), 120 + rm * Math.cos(am), 104 + rm * Math.sin(am), 12, INK); }
  text(n + (maj ? 'B' : 'A'), 120, 103, 30, '#fff'); text((maj ? MAJ : MIN)[k] + (own ? '' : ' ' + SCALES[d[110]]), 120, 121, own || d[110] > 1 ? 12 : 14, '#ffe52e'); if (own) text(v ? LAYERS[own] : 'FOLLOWS', 120, 78, 13, LC[own]); if (d[58]) text('*', 148, 103, 26, '#ffe52e');
  ['KEY', maj ? 'MAJOR' : 'MINOR', own ? v ? 'OWN KEY' : 'FOLLOWS' : d[27] + ' BPM'].forEach((t, i) => { box(2 + i * 60, 214, 56, 22, 4, '#ffe52e'); text(t, 30 + i * 60, 230, 13, INK); });
}
function shelfPage(now) {
  g.fillStyle = '#14101cec'; g.fillRect(0, 0, 240, 240); const used = d[51], perf = d[52], play = (d[39] << 24 >> 24), t = now / 200;
  const F = d[61]; wavy(d[47] ? 'SWAP WHICH?' : CAST[F].name + '’S CLIPS', null, 40, 27, CAST[F].acc, 3, t); face(F, 6, 2, 38); wavy(CAST[F].style, 46, 10, 13, '#fff', 0);
  for (let i = 0; i < CAST.length; i++) { g.fillStyle = d[63] >> i & 1 ? CAST[i].acc : '#6d6480'; g.beginPath(); g.arc(87 + i * 11, 184, i === F ? 5 : 3, 0, 7); g.fill(); }
  for (let i = 0; i < 16; i++) { const x = 4 + (i % 8) * 29.2, y = 82 + (i >> 3) * 46, on = used >> i & 1, c = LC[(i * 2 + (i >> 3)) % 5], up = i === play ? 4 * Math.sin(t * 2) : 0; box(x, y + up, 26, 40, 6, on ? c : '#2b2636'); if (on) { g.fillStyle = INK; if (perf >> i & 1) { g.beginPath(); for (let k = 0; k < 10; k++) { const r = k & 1 ? 4 : 10, a = k * Math.PI / 5 - Math.PI / 2; g.lineTo(x + 13 + r * Math.cos(a), y + up + 20 + r * Math.sin(a)); } g.fill(); } else { g.beginPath(); g.arc(x + 13, y + up + 20, 8, 0, 7); g.fill(); g.fillStyle = c; g.beginPath(); g.arc(x + 13, y + up + 20, 3.5, 0, 7); g.fill(); } const w = d[64 + i]; let n = 0; for (let l = 0; l < 5; l++) { const f = w >> l * 3 & 7; if (f !== F && !n) { n = 1; face(f, x + 6, y + up + 24, 16); } } } }
  if (!used) { text('Hold CLIPS to keep the loop', 120, 208, 15, '#fff'); text('that is playing', 120, 225, 15, '#fff'); }
}
// ---- Edit: what each knob does on each page, and the pages themselves
const editKnobs = (p, sel, touching, sus) => p === 5 ? ['ATTACK', 'HOLD', sus ? 'SUSTAIN' : 'DECAY', 'RELEASE'] : p === 0 ? sel ? [touching ? 'BRIGHT' : 'NOTE', 'HARD', 'LONG', 'OFTEN'] : ['DRUM', 'HARD', 'PITCH', 'OFTEN'] : p === 1 ? ['BRIGHT', 'BITE', 'SNAP', 'WOBBLE'] : p === 2 ? ['ATTACK', 'LENGTH', 'SHAPE', 'DIRT'] : p === 3 ? ['1ST', '2ND', '3RD', '4TH'] : [touching ? 'BRIGHT' : 'PITCH', 'LENGTH', 'LEVEL', 'FROM'];
const ms = v => v < 1000 ? v + ' ms' : (v / 1000).toFixed(v < 9950 ? 2 : 1) + ' s';
// the envelope as a curve. Times are squeezed, so a click and a two second swell both show; the flat part stands for as long as the note lasts
function envCurve(x, y, w, h, c) {
  const [a, hd, dc, su, re] = d.slice(128, 133), part = (v, max, share) => w * share * Math.log1p(v / 8) / Math.log1p(max / 8), s = su / 100, b = y + h;
  const x1 = x + part(a, 1200, .24), x2 = x1 + part(hd, 1300, .2), x3 = x2 + Math.max(2, part(dc, 5000, .26)), x4 = x3 + w * .08, x5 = x4 + Math.max(2, part(re, 4000, .22));
  g.beginPath(); g.moveTo(x, b); g.lineTo(x1, y); g.lineTo(x2, y);
  for (let i = 1; i <= 16; i++) { const f = i / 16; g.lineTo(x2 + (x3 - x2) * f, b - h * (s + (1 - s) * (Math.exp(-4 * f) - .0183) / .9817)); }
  g.lineTo(x4, b - h * s); for (let i = 1; i <= 16; i++) { const f = i / 16; g.lineTo(x4 + (x5 - x4) * f, b - h * s * (Math.exp(-4 * f) - .0183) / .9817); }
  g.save(); g.lineWidth = 4; g.lineJoin = 'round'; g.strokeStyle = c; g.stroke(); g.globalAlpha = .35; g.fillStyle = c; g.closePath(); g.fill(); g.restore();
  for (const [px, py] of [[x1, y], [x2, y], [x3, b - h * s], [x5, b]]) { g.fillStyle = '#fff'; g.beginPath(); g.arc(px, py, h > 60 ? 4.5 : 3, 0, 7); g.fill(); }
  return x3;
}
const noteName = m => (d[29] ? MAJ : MIN)[m % 12];
const chordName = deg => { const s = SEMI[d[110]], at = k => s[k % 7] + 12 * (k / 7 | 0), t = at(deg + 2) - at(deg), f = at(deg + 4) - at(deg); return noteName(d[28] + s[deg]) + (f === 6 ? '°' : f === 8 ? '+' : t === 3 ? 'm' : ''); };
function editPage(now) {
  g.fillStyle = '#14101cec'; g.fillRect(0, 0, 240, 240); const p = d[80], sel = d[2], c = LC[sel], touching = keysDown.size > 0, sus = p === 5 && btn[sel]?.classList.contains('down'), lab = editKnobs(p, sel, touching, sus), t = now / 300;
  wavy(['STEPS', 'SOUND', 'SHAPE', 'CHORDS', 'KIT', 'ENVELOPE'][p] + (!p && sel && d[142] ? ' ' + (d[142] > 0 ? '+' : '−') + Math.abs(d[142]) : ''), 5, 3, 25, c, calm.matches ? 0 : 2, t);
  const cell = i => [4 + (i % 8) * 29.2, 62 + (i >> 3) * 54], sign = v => (v > 0 ? '+' : v < 0 ? '−' : '') + Math.abs(v), val = ['', '', '', ''];
  if (p === 0) {
    const len = d[8 + sel], bars = Math.max(1, len / 16), now16 = d[1] % len, s = d[88 + (d[82] & 15)], has = d[82] >= 0 && s > 0;
    for (let i = 0; i < 16; i++) { const [x, y] = cell(i), v = d[88 + i], on = v > 0, here = d[0] && now16 === d[81] * 16 + i, note = v & 127, h = !on ? 0 : sel === 0 ? 6 + (v >> 7 & 127) / 127 * 38 : (v >> 27) === 3 ? 10 + note * 5.5 : (v >> 27) === 2 ? 20 : 8 + Math.max(0, Math.min(1, (note - (sel === 1 ? 28 : 58)) / (sel === 1 ? 32 : 30))) * 36;
      box(x, y, 26, 48, 5, v === -1 ? '#1c1826' : i % 4 ? '#352e44' : '#4a4060'); if (on) { g.globalAlpha = .45 + .55 * (v >> 7 & 127) / 127; box(x + 2, y + 46 - h, 22, h, 4, c); g.globalAlpha = 1; if (v >> 20 & 127) text('?', x + 13, y + 14, 14, '#fff'); }
      if (here) { g.fillStyle = '#ffffff50'; g.fillRect(x, y, 26, 48); } if (d[82] === d[81] * 16 + i) { g.strokeStyle = '#fff'; g.lineWidth = 3; g.strokeRect(x, y, 26, 48); } }
    for (let i = 0; i < bars; i++) box(120 - bars * 13 + i * 26, 176, 22, 7, 3, i === d[81] ? '#fff' : i === (now16 >> 4) && d[0] ? c : '#5a5070');
    const of = s >> 20 & 127, len16 = s >> 14 & 63; if (!sel) val[0] = drumName(d[83]).toUpperCase();
    if (has) { if (sel) val[0] = touching ? sign(d[120]) : (s >> 27) === 2 ? FXN[s & 127] : (s >> 27) === 3 ? chordName(s & 127) : noteName(s & 127); val[1] = Math.round((s >> 7 & 127) / 1.27) + '%'; val[2] = sel ? len16 + (len16 === 1 ? ' STEP' : ' STEPS') : sign((s & 127) - 64); val[3] = of ? of + '%' : 'ALWAYS'; }
  } else if (p === 5) {
    text(soundName(sel, d[18 + sel] + 100 * d[111]), 120, 50, 15, '#fff'); box(4, 60, 232, 122, 8, '#0e0b14c0'); envCurve(12, 72, 216, 100, c);
    text(`SUSTAIN ${d[131]}%`, 178, 80, 15, sus ? '#ffe52e' : '#cfc6dd');
    val[0] = ms(d[128]); val[1] = d[129] ? ms(d[129]) : 'OFF'; val[2] = sus ? d[131] + '%' : ms(d[130]); val[3] = ms(d[132]);
  } else if (p === 3) {
    const bar = d[0] ? (d[1] >> 4) % Math.max(1, d[10] / 16) : -1;
    for (let i = 0; i < 16; i++) { const [x, y] = cell(i); if (i < 6) { box(x, y, 26, 48, 5, i === d[110] ? '#fff' : '#4a4060'); text(['MIN', 'MAJ', 'DOR', 'PHR', 'MIX', 'HAR'][i], x + 13, y + 29, 13, i === d[110] ? INK : '#fff'); } else if (i > 7 && i < 8 + CAST.length) { box(x, y, 26, 48, 5, '#352e44'); face(i - 8, x, y + 11); } }
    for (let i = 0; i < 4; i++) { val[i] = chordName(d[112 + i]); if (i === bar) box(5 + i * 59, 179, 52, 5, 2, c); }
  } else {
    if (p === 4) { for (let i = 0; i < 16; i++) { const [x, y] = cell(i), on = d[6] >> i & 1; box(x, y, 26, 48, 5, on ? '#fff' : i === d[83] ? c : '#4a4060'); text(['KICK', 'SOFT', 'CLAP', 'SNARE', 'HAT', 'OPEN', 'RIDE', 'SHAK', 'TAMB', 'RIM', 'CONG', 'LOW', 'BELL', 'TOM', 'CRSH', 'SNAP'].map((t, j) => drumName(j) === DRUMS[j] ? t : drumName(j).slice(0, 4).toUpperCase())[i], x + 13, y + 29, 11, on || i === d[83] ? INK : '#fff'); } }
    else { const w = soundName(sel, d[18 + sel] + 100 * d[111]); wavy(w, null, 62, 27, '#fff', 0); face(d[18 + sel] >> 2, 100, 104, 40); text(d[87] >= 0 ? 'yours' : `${d[109]} of 64 kept`, 120, 166, 15, d[87] >= 0 ? c : '#cfc6dd'); }
    for (let i = 0; i < 4; i++) val[i] = p === 4 && i === 3 ? d[119] ? CAST[d[119] - 1 >> 1].name : 'OWN' : sign(p === 4 && !i && touching ? d[120] : d[116 + i]);
  }
  for (let i = 0; i < 4; i++) { const x = 2 + i * 59.5; box(x, 190, 57, 47, 6, val[i] ? c : '#3a3348'); text(lab[i], x + 28.5, 206, 13, val[i] ? INK : '#a49bb5'); if (val[i]) { let z = 17; g.font = `800 ${z}px "Barlow Condensed","Avenir Next Condensed","Arial Narrow",Arial,sans-serif`; const w = g.measureText(val[i]).width; if (w > 53) z = Math.max(11, z * 53 / w); text(val[i], x + 28.5, 228, z, INK); } }
  message(now);
}
function keepPage(now) {
  g.fillStyle = '#14101cec'; g.fillRect(0, 0, 240, 240); const n = d[36] & 255, have = d[36] >> 8; wavy('KEEP', null, 38, 36, '#ffe52e', 3, now / 200);
  for (let i = 0; i < 4; i++) { box(12 + i * 55, 92, 50, 66, 8, i < n ? '#ffe52e' : i < have ? '#6a5a8a' : '#2b2636'); text(i + 1, 37 + i * 55, 136, 32, i < n ? INK : '#fff8'); }
  text(n === 1 ? 'the last bar' : `the last ${n} bars`, 120, 190, 18, '#fff');
}
function frame(now) {
  requestAnimationFrame(frame); const dt = Math.min(.1, (now - last) / 1000); if (dt < .024) return; last = now;
  if (!port && peek) d = new Int32Array(peek.memory.buffer, peek.hp_disp(), 143).slice();
  lights(); picture(now, dt); [mainPage, setupPage, shelfPage, keepPage, editPage][d[3]](now); if (d[3] !== 1) keySign();   // SETUP already shows it large
}
requestAnimationFrame(frame);

/* the wavy sky behind the toy */
$('#sky').innerHTML = ['#ff5a1f', '#ff9a2e', '#ffd42e', '#ff4fa0', '#c42bd6', '#6a1fd0'].map((c, i) => { let p = ''; for (let x = 0; x <= 800; x += 20) p += `L${x} ${(i * 100 - 40 + 26 * Math.sin(x / 90 + i * .4) + 14 * Math.sin(x / 41)).toFixed(0)}`; return `<path fill="${c}" d="M0 640${p}L800 640Z"/>`; }).join('');
window.HP = { get node() { return node; }, get d() { return d; }, get ctx() { return ctx; }, get worklet() { return port instanceof MessagePort; }, get info() { return { trouble, swapped, quiet: quiet && !quiet.paused }; } };
}
