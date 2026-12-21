// Bake five wraparound skylines for the GE. Coordinates are in panorama
// pixels. Four consecutive RGB565 pages span one revolution.
import {writeFileSync} from 'node:fs';
const W=2048,H=128,buffer=Buffer.alloc(5*W*H*2);
function hash(i){i=Math.imul(i^(i>>>16),0x7feb352d);i=Math.imul(i^(i>>>15),0x846ca68b);return ((i^(i>>>16))>>>0)/4294967296}
const sat=x=>Math.min(1,Math.max(0,x)),smooth=x=>x*x*(3-2*x);
const lerp=(a,b,f)=>a+(b-a)*f;
const mix=(a,b,t)=>a.map((v,i)=>lerp(v,b[i],sat(t)));
const color=n=>[n>>16,n>>8&255,n&255];
const sets=[
 [0x0752af,0x65cafa,0xfff4ce,0x104f54,0x76ac53,0xfaffff,259],
 [0x253471,0xffc180,0xffefc9,0x212f51,0x959abc,0xffded7,372],
 [0x1a4fac,0x80c4f0,0xffecb6,0x6a2b31,0xf28539,0xfff2db,628],
 [0x3b2163,0xff583c,0xffc746,0x16163c,0x895086,0xff978c,397],
 [0x161e43,0x7e94b9,0xffcc84,0x202c47,0x638898,0x8598ac,-188]
];
for(let c=0;c<5;c++){
 const [zen,sky,gold,deep,lit,white]=sets[c].map(color);
 const sun=sets[c][6],sunY=[36,38,32,69,55][c];
 function noise(x,y,size,key=0){
   const u=x/size,v=y/size,i=Math.floor(u),j=Math.floor(v);
   const at=(a,b)=>hash((a&(W/size-1))+b*3049+key*7823+3191*c);
   return lerp(lerp(at(i,j),at(i+1,j),smooth(u-i)),lerp(at(i,j+1),at(i+1,j+1),smooth(u-i)),smooth(v-j));
 }
 const fb=(x,y,s,k)=>.49*noise(x,y,s,k)+.26*noise(x,y,s/2,k)+.15*noise(x,y,s/4,k)+.07*noise(x,y,s/8,k)+.03*noise(x,y,s/16,k);
 const pixel=(x,y,[r,g,b])=>{
   x&=2047;if(y<0||y>=H)return;
   const off=c*W*H+Math.floor(x/512)*512*H+y*512+x%512;
   buffer.writeUInt16LE((r>>3)|((g>>2)<<5)|((b>>3)<<11),off*2);
 };
 for(let x=0;x<W;x++){
   const dx=((x-sun+3072)&2047)-1024;
   for(let y=0;y<H;y++){
     const dist=Math.hypot(dx,(y-sunY)*.91);
     let rgb=mix(zen,sky,(y/103)**.85);
     rgb=mix(rgb,gold,Math.pow(y/128,3)*.9);
     rgb=mix(rgb,gold,.75*Math.exp(-dist/56));
     const cloud=(v)=>fb(x,v*2+37,64,5)+.19*fb(x,v*4,32,28)+.09*noise(x,100,256);
     const a=cloud(y),density=sat((a-(c===4?.465:.606))*8)*sat((y+10)/35);
     const shade=sat(.62+4*(a-cloud(y-4))+.14*Math.sin(y*.35));
     rgb=mix(rgb,mix(mix(zen,white,.46),white,shade),density);
     rgb=mix(rgb,gold,Math.exp(-dist/20)*.64);
     if(dist<12)rgb=mix(white,[255,255,231],.94);
     pixel(x,y,rgb);
   }
 }
 for(let layer=0;layer<4;layer++){
   const y0=137+layer*61,amp=[98,124,113,55,87][c]*(1-layer*.175);
   const ridge=x=>{
     const n=fb(x,y0,128,19);
     const cut=c===2?Math.round(n*5)/5*.68+n*.32:n;
     return 127-amp*sat(1.5*cut-.3)+noise(x,112,4,layer)*2;
   };
   for(let x=0;x<W;x++){
     let edge=Math.floor(ridge(x));
     for(let y=edge;y<128;y++){
       const t=y-edge,u=x+t*.38+noise(x,y,16)*5;
       const slope=ridge(u-2)-ridge(u+2);
       const grain=fb(u*1,y*.35,16,18);
       let value=sat(.35+.055*slope+.74*(grain-.5)+.16*noise(x,y,4));
       if(c===2)value*=.85+.14*Math.sin(y*.93+grain);
       let rgb=mix(deep,lit,value);
       if(c===1&&y<55+grain*31-t*.27)rgb=mix(rgb,[255,247,245],.45+value*.55);
       if(c===0&&y>75&&layer>1)rgb=mix(rgb,[37,110,48],grain*.72);
       pixel(x,y,mix(rgb,sky,(3-layer)*.166+.15+t/221));
     }
   }
 }
 if(c===3)for(let i=0;i<268;i++){
   const x=Math.floor(hash(3021+i)*W),w=3+Math.floor(19*hash(127+i));
   const base=124,top=base-8-Math.floor(59*hash(i+111)*noise(x,23,128));
   const wall=mix(deep,lit,hash(991+i)*.53);
   for(let u=0;u<w;u++)for(let y=top;y<base;y++){
     let glass=u%3!==0&&y%4<2&&hash(i+y*17+Math.floor(u/3))>.51;
     pixel(x+u,y,glass?mix(gold,sky,hash(y+i)):u<w*.3?mix(wall,sky,.24):wall);
   }
 }
}
writeFileSync(new URL('../games/jetski/src/horizons.bin',import.meta.url),buffer);
