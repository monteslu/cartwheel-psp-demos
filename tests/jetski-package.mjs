// Verify distribution files independently of the code that wrote them.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {execFileSync} from 'node:child_process';
import {join} from 'node:path';
const dir=process.argv[2]||'dist';
const pbp=readFileSync(join(dir,'Jetski.pbp'));
const elf=readFileSync(process.argv[2]?join(dir,'jetski.elf'):'games/jetski/jetski.elf');
const zip=join(dir,'jetski-psp-0.3.0.zip');
const eboot=execFileSync('unzip',['-p',zip,'PSP/GAME/Jetski/EBOOT.PBP'],{maxBuffer:16*1024*1024});
assert.ok(eboot.equals(pbp),'archive must contain the same PBP');
assert.equal(pbp.toString('ascii',0,4),'\0PBP');
assert.equal(pbp.readUInt32LE(4),0x10000);
const offsets=Array.from({length:8},(_,i)=>pbp.readUInt32LE(8+i*4));
assert.equal(offsets[0],40);
assert.equal(offsets[7],pbp.length);
for(let i=1;i<8;i++)assert.ok(offsets[i]>=offsets[i-1]);
const section=i=>pbp.subarray(offsets[i],offsets[i+1]);
assert.ok(section(6).equals(elf),'DATA.PSP must match the tested ELF');
assert.ok(section(4).equals(readFileSync('games/jetski/title.png')),'unexpected PIC1');
const sfo=section(0);
assert.equal(sfo.toString('ascii',0,4),'\0PSF');
const fields=new Map();
for(let i=0;i<sfo.readUInt32LE(16);i++){
  const pos=20+16*i;
  const key=sfo.readUInt32LE(8)+sfo.readUInt16LE(pos);
  const start=sfo.readUInt32LE(12)+sfo.readUInt32LE(pos+12);
  const len=sfo.readUInt32LE(pos+4);
  assert.equal(start%4,0);
  assert.ok(start+len<=sfo.length);
  const type=sfo.readUInt16LE(pos+2);
  assert.ok(type===0x404||type===0x204);
  fields.set(sfo.toString('ascii',key,sfo.indexOf(0,key)),
    type===0x404?sfo.readUInt32LE(start):sfo.toString('utf8',start,start+len-1));
}
assert.equal(fields.get('BOOTABLE'),1);
assert.equal(fields.get('CATEGORY'),'MG');
assert.equal(fields.get('TITLE'),'Jetski');
console.log('Verified Jetski PBP, embedded art, ELF, metadata and ZIP',dir);
