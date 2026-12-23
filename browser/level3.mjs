// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Hidden Forest
// Sets trim3.h: Squelch's third set (PATCH3), each turned to the loudness of Tusk's presets in the same part, playing Squelch's own riffs.
import fs from 'fs';import {execSync} from 'child_process';import {make,kw} from './t.mjs';
const solo=(h,l)=>{h.x.hp_turn(6,-40,0);h.x.hp_turn(5,-60,0);h.x.hp_busy(0,0);for(let m=0;m<5;m++)if(m!==l)h.x.hp_level(m,-99);h.tap(10);h.run(.8);return kw(h.run(15),44100)**2};
const tusk=async l=>{let e=0;for(const g of[1,2,3,5]){const h=await make(5);for(let i=0;i<g;i++)h.x.hp_turn(1,1,0);e+=solo(h,l)}return Math.sqrt(e/4)};
const one=async(l,k)=>{let e=0;for(const g of[1,2,6]){const h=await make(5);for(let i=0;i<4;i++)h.x.hp_turn(2,1,0);for(let i=0;i<g;i++)h.x.hp_turn(1,1,0);h.x.hp_button(l,1);let i=0;for(;i<40&&h.d()[18+l]!==16+k;i++)h.x.hp_turn(1,1,0);if(i===40)throw Error('no '+l+' '+k);h.x.hp_button(l,0);e+=solo(h,l)}return Math.sqrt(e/3)};
const w=T=>{fs.writeFileSync('trim3.h','static const float TRIM3[] = {'+T.map(v=>v.toFixed(3)+'f').join(', ')+'};      /* loudness of PATCH3, made by level3.mjs */\n');execSync('sh build.sh')};
let T=Array(16).fill(1);const G=[];for(let l=1;l<5;l++)G[l]=await tusk(l);
for(let it=0;it<3;it++){w(T);const R=[];for(let i=0;i<16;i++)R.push(await one(1+(i>>2),i&3));console.log(R.map((r,i)=>(20*Math.log10(r/G[1+(i>>2)])).toFixed(1)).join(' '));if(it<2)T=T.map((t,i)=>Math.max(.15,Math.min(5,t*G[1+(i>>2)]/R[i])))}
console.log(T.map(v=>v.toFixed(2)).join(' '));
