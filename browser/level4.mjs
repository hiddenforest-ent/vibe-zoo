// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Hidden Forest
// Sets trim4.h: Sssven's soft candy (PATCH4), each a little under the loudness of Tusk's candy, so that it stays behind the beat.
import fs from 'fs';import {execSync} from 'child_process';import {make,kw} from './t.mjs';
const solo=(h,l)=>{h.x.hp_turn(6,-40,0);h.x.hp_turn(5,-60,0);h.x.hp_busy(0,0);for(let m=0;m<5;m++)if(m!==l)h.x.hp_level(m,-99);h.tap(10);h.run(.8);return kw(h.run(15),44100)**2};
const tusk=async()=>{let e=0;for(const g of[1,2,3,5]){const h=await make(5);for(let i=0;i<g;i++)h.x.hp_turn(1,1,0);e+=solo(h,4)}return Math.sqrt(e/4)};
const one=async k=>{let e=0;for(const g of[1,2,6]){const h=await make(5);for(let i=0;i<3;i++)h.x.hp_turn(2,1,0);for(let i=0;i<g;i++)h.x.hp_turn(1,1,0);h.x.hp_button(4,1);let i=0;for(;i<40&&h.d()[22]!==12+k;i++)h.x.hp_turn(1,1,0);if(i===40)throw Error('no '+k);h.x.hp_button(4,0);e+=solo(h,4)}return Math.sqrt(e/3)};
const w=T=>{fs.writeFileSync('trim4.h','static const float TRIM4[] = {'+T.map(v=>v.toFixed(3)+'f').join(', ')+'};      /* loudness of PATCH4, made by level4.mjs */\n');execSync('sh build.sh')};
let T=[1,1,1,1];const G=await tusk()*10**(-2/20);
for(let it=0;it<3;it++){w(T);const R=[];for(let i=0;i<4;i++)R.push(await one(i));console.log(R.map(r=>(20*Math.log10(r/G)).toFixed(1)).join(' '));if(it<2)T=T.map((t,i)=>Math.max(.15,Math.min(5,t*G/R[i])))}
console.log(T.map(v=>v.toFixed(2)).join(' '));
