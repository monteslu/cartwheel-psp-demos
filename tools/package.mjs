// Package romdev's unmodified executable as Memory Stick homebrew.
import {mkdirSync,readFileSync,writeFileSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import assert from 'node:assert/strict';

const meta={BOOTABLE:1,CATEGORY:'MG',DISC_ID:'CWJS00001',DISC_VERSION:'01.00',
  PARENTAL_LEVEL:1,PSP_SYSTEM_VER:'1.00',REGION:0x8000,TITLE:'Jetski'};
const align=n=>(n+3)&~3;
const entries=Object.entries(meta);
const keys=Buffer.from(Object.keys(meta).join('\0')+'\0');
const keyStart=20+entries.length*16,dataStart=align(keyStart+keys.length);
const header=Buffer.alloc(dataStart);
[0x46535000,0x101,keyStart,dataStart,entries.length].forEach((v,i)=>header.writeUInt32LE(v,4*i));
keys.copy(header,keyStart);
let keyOffset=0,offset=0;
const data=entries.map(([key,v],i)=>{
  const num=typeof v==='number',len=num?4:Buffer.byteLength(v)+1;
  const buf=Buffer.alloc(align(len)),p=20+16*i;
  if(num)buf.writeUInt32LE(v);else buf.write(v);
  header.writeUInt16LE(keyOffset,p);
  header.writeUInt16LE(num?0x404:0x204,p+2);
  header.writeUInt32LE(len,p+4);
  header.writeUInt32LE(buf.length,p+8);
  header.writeUInt32LE(offset,p+12);
  keyOffset+=key.length+1;offset+=buf.length;
  return buf;
});
const elf=readFileSync('games/jetski/jetski.elf');
assert.equal(elf.readUInt32LE(),0x464c457f);
const pic=readFileSync('games/jetski/title.png');
assert.equal(pic.readUInt32BE(16),480);
assert.equal(pic.readUInt32BE(20),272);
const empty=Buffer.alloc(0);
const parts=[Buffer.concat([header,...data]),empty,empty,empty,pic,empty,elf,empty];
const pbp=Buffer.alloc(40);
pbp.writeUInt32LE(0x50425000);
pbp.writeUInt32LE(0x10000,4);
offset=40;
parts.forEach((part,i)=>{pbp.writeUInt32LE(offset,8+4*i);offset+=part.length;});
const game=Buffer.concat([pbp,...parts]);
assert.deepEqual(game.subarray(game.readUInt32LE(32),game.readUInt32LE(36)),elf);
mkdirSync('dist/PSP/GAME/Jetski',{recursive:true});
writeFileSync('dist/Jetski.pbp',game);
writeFileSync('dist/PSP/GAME/Jetski/EBOOT.PBP',game);
execFileSync('zip',['-X','-9','-q','jetski-psp-0.2.0.zip','PSP/GAME/Jetski/EBOOT.PBP'],{cwd:'dist'});
