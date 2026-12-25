// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Hidden Forest
import fs from 'fs';
export async function make(seed=7,sr=44100){const {instance}=await WebAssembly.instantiate(fs.readFileSync('hp.wasm'));const x=instance.exports;x.hp_init(sr,seed);x.hp_little?.(0);if(x.hp_fx_at)for(let i=0;i<11;i++)x.hp_fx_at(i,0);x.hp_all?.(1);
 const o={x,sr,L:[],run(sec){let n=Math.round(sec*sr);const out=[];while(n>0){const k=Math.min(n,128);x.hp_render(k);const l=new Float32Array(x.memory.buffer,x.hp_left(),k),r=new Float32Array(x.memory.buffer,x.hp_right(),k);for(let i=0;i<k;i++)out.push(l[i],r[i]);n-=k}o.L.push(out);return out},
 d(){return new Int32Array(x.memory.buffer,x.hp_disp(),136).slice()},tap(b){x.hp_button(b,1);o.run(.05);x.hp_button(b,0)}};return o}
export const rms=a=>Math.sqrt(a.reduce((s,v)=>s+v*v,0)/a.length), peak=a=>a.reduce((s,v)=>Math.max(s,Math.abs(v)),0);
export function wav(f,a,sr){const b=Buffer.alloc(44+a.length*2);b.write('RIFF',0);b.writeUInt32LE(36+a.length*2,4);b.write('WAVEfmt ',8);b.writeUInt32LE(16,16);b.writeUInt16LE(1,20);b.writeUInt16LE(2,22);b.writeUInt32LE(sr,24);b.writeUInt32LE(sr*4,28);b.writeUInt16LE(4,32);b.writeUInt16LE(16,34);b.write('data',36);b.writeUInt32LE(a.length*2,40);a.forEach((v,i)=>b.writeInt16LE(Math.max(-32767,Math.min(32767,Math.round(v*32767))),44+i*2));fs.writeFileSync(f,b)}

export const kw=(a,sr)=>{let s=0,n=a.length/2;for(let c=0;c<2;c++){let h=0,p=0,l=0;const k=1-Math.exp(-2*Math.PI*60/sr),k2=1-Math.exp(-2*Math.PI*1500/sr);for(let i=0;i<n;i++){const x=a[i*2+c];h+=(x-h)*k;const y=x-h;l+=(y-l)*k2;const z=y+(y-l)*.6;s+=z*z}}return Math.sqrt(s/n/2)};
export const put=(x,i,u)=>{new Uint8Array(x.memory.buffer).set(u,x.hp_io());return x.hp_unpack(i,u.length)};
export const get=(x,i)=>{const n=x.hp_pack(i);return new Uint8Array(x.memory.buffer).slice(x.hp_io(),x.hp_io()+n)};
