// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Hidden Forest
// node level.mjs [animal]: only that one, leaving the rest as they are
// Sets trim.h: plays every sound with the same Tusk riff and turns each to the loudness of Tusk's four.
import fs from 'fs';import {execSync} from 'child_process';import {make,kw} from './t.mjs';
const ONLY=process.argv[2]===undefined?-1:+process.argv[2],old=JSON.parse(fs.readFileSync('trim.h','utf8').split('=')[1].replace(/;/,'').replace(/f\b/g,'').replace(/(\d)\.(?=\D)/g,'$1.0').replace(/{/g,'[').replace(/}/g,']'));
const run=async()=>{const R=[...Array(7)].map(()=>[[],[],[],[]]);
 for(let l=1;l<5;l++)for(let k=0;k<28;k++){if(ONLY>=0&&k>3&&k>>2!==ONLY){R[k>>2][l-1][k&3]=1;continue}let e=0;for(const g of[2,4]){const h=await make(5);for(let i=0;i<g;i++)h.x.hp_turn(1,1,0);h.x.hp_button(l,1);for(let i=0;i<30;i++){const p=h.d()[18+l];if(p===k)break;h.x.hp_turn(1,1,0)}h.x.hp_button(l,0);
  h.x.hp_turn(6,-40,0);h.x.hp_turn(5,-60,0);h.x.hp_busy(0,0);for(let m=0;m<5;m++)if(m!==l)h.x.hp_level(m,-99);h.tap(10);h.run(.8);e+=kw(h.run(7.8),44100)**2}R[k>>2][l-1][k&3]=Math.sqrt(e/2)}return R};
const w=T=>fs.writeFileSync('trim.h','static const float TRIM[7][4][4] = {'+T.map(a=>'{'+a.map(l=>'{'+l.map(v=>v.toFixed(3)+'f').join(', ')+'}').join(', ')+'}').join(',\n ')+'};\n');
let T=[...Array(7)].map(()=>[...Array(4)].map(()=>[1,1,1,1]));if(ONLY>=0)T=old;
for(let it=0;it<3;it++){w(T);execSync('sh build.sh');const R=await run();if(it===2){R.forEach((a,f)=>console.log(f,a.map(l=>l.map(v=>v.toFixed(3)).join(' ')).join(' | ')));break}
 for(let l=0;l<4;l++){const t=Math.sqrt(R[0][l].reduce((s,v)=>s+v*v,0)/4);for(let f=1;f<7;f++)if(ONLY<0||f===ONLY)for(let p=0;p<4;p++)T[f][l][p]=Math.max(.2,Math.min(4,T[f][l][p]*t/R[f][l][p]))}}
console.log(fs.readFileSync('trim.h','utf8'));
