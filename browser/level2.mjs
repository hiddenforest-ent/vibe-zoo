// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Hidden Forest
// Sets trim2.h: the second set of sounds (PATCH2), each turned to the loudness of Tusk's four, with the same riff.
import fs from 'fs';import {execSync} from 'child_process';import {make,kw} from './t.mjs';
const N=JSON.parse(fs.readFileSync('patches.h','utf8').match(/NEW2\[NC\]\[4\]\[4\] = (.*?);/)[1].replace(/{/g,'[').replace(/}/g,']')),A=[];
N.forEach((a,f)=>a.forEach((l,i)=>l.forEach((n,p)=>{if(n)A[n-1]=[i+1,f*4+p]})));
const one=async(l,k)=>{let e=0;for(const g of[2,4]){const h=await make(5);for(let i=0;i<g;i++)h.x.hp_turn(1,1,0);h.x.hp_button(l,1);let i=0;for(;i<30&&h.d()[18+l]!==k;i++)h.x.hp_turn(1,1,0);if(i===30)throw Error('no '+l+' '+k);h.x.hp_button(l,0);
  h.x.hp_turn(6,-40,0);h.x.hp_turn(5,-60,0);h.x.hp_busy(0,0);for(let m=0;m<5;m++)if(m!==l)h.x.hp_level(m,-99);h.tap(10);h.run(.8);e+=kw(h.run(7.8),44100)**2}return Math.sqrt(e/2)};
const w=T=>{fs.writeFileSync('trim2.h','static const float TRIM2[] = {'+T.map(v=>v.toFixed(3)+'f').join(', ')+'};      /* loudness of PATCH2, made by level2.mjs */\n');execSync('sh build.sh')};
let T=A.map(()=>1);const G=[];for(let l=1;l<5;l++){let s=0;for(let k=0;k<4;k++)s+=(await one(l,k))**2;G[l]=Math.sqrt(s/4)}
for(let it=0;it<3;it++){w(T);const R=[];for(const[l,k]of A)R.push(await one(l,k));console.log(R.map((r,i)=>(20*Math.log10(r/G[A[i][0]])).toFixed(1)).join(' '));if(it<2)T=T.map((t,i)=>Math.max(.15,Math.min(5,t*G[A[i][0]]/R[i])))}
console.log(T.map(v=>v.toFixed(2)).join(' '));
