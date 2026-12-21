// Cutout art for the near shoreline. Bake offline so trees and lit windows
// cost the same number of vertices as a bare rock at runtime.
import {writeFileSync} from 'node:fs';
const out=Buffer.alloc(5*8*256*128*2);
let seed=23089;
const rand=()=> (seed=Math.imul(1664525,seed)+1013904223>>>0)/4294967296;
const clamp=x=>Math.max(0,Math.min(255,x));
const shade=(color,t)=>color.map(c=>clamp(c*t));
for(let c=0;c<5;c++)for(let n=0;n<8;n++){
 function dot(x,y,col){
   x=Math.floor(x);y=Math.floor(y);
   if(x<0||y<0||x>=256||y>=128)return;
   const [r,g,b]=col;
   out.writeUInt16LE(32768+(r>>3)+((g>>3)<<5)+((b>>3)<<10),((c*8+n)*32768+y*256+x)*2);
 }
 function line(x,y,a,b,col){
   const steps=Math.ceil(Math.hypot(x-a,y-b))||1;
   for(let i=0;i<=steps;i++)dot(x+(a-x)*i/steps,y+(b-y)*i/steps,col);
 }
 const stone=[[44,83,59],[67,85,116],[179,77,40],[59,48,83],[48,63,94]][c];
 const ground=[[247,206,135],[193,205,222],[252,156,75],[95,76,100],[97,109,130]][c];
 const hill=rand()*90+78;
 for(let x=2;x<254;x++){
   const t=Math.sin(Math.PI*(x-2)/252);
   for(let y=127-Math.floor(t*10);y<=127;y++)dot(x,y,shade(ground,(.7+rand()*.33)*(y>125?.78:1)));
 }
 if(c===3){
   for(let j=0;j<13;j++){
     let x=19+rand()*184,w=9+rand()*29,h=14+rand()*94;
     for(let u=0;u<w;u++)for(let v=0;v<h;v++){
       let lit=u%4>0&&v%5<2&&rand()>.45;
       dot(x+u,119-v,lit?shade([255,172,83],.55+rand()*.6):shade(stone,u>w*.71?1.75:.7+rand()*.27));
     }
     line(x,119-h,x+w,119-h,[229,130,94]);
   }
 }else{
   for(let j=0;j<16;j++){
     const a=38+rand()*178,r=13+rand()*24,h=(1-Math.abs(a-hill)/220)*(22+rand()*(c===0?27:88));
     let ridge=0;
     for(let x=-r;x<r;x++){
       ridge=ridge*.8+rand()-.5;
       const top=120-h*Math.pow(1-Math.abs(x/r),c===2?.17:.73)-ridge*5;
       for(let y=top;y<122;y++){
         let ink=c===1&&y<top+Math.max(0,64-top)*.53+rand()*6?[218,229,251]:stone;
         const strata=c===2?.19*Math.sin(.47*y+x*.056):0;
         dot(a+x,y,shade(ink,.77+.32*x/r+ridge*.2+rand()*.39+strata));
       }
     }
   }
 }
 for(let j=0;j<96;j++){
   let a=17+rand()*219,b=118+rand()*7,r=1+rand()*9;
   for(let i=0;i<r*r*4;i++){
     const x=rand()*2-1,y=rand();
     if(x*x+y*y<1)dot(a+x*r,b-y*r,shade(stone,.53+y*.62+x*.29+rand()*.49));
   }
 }
 if(c===0){
   for(let i=0;i<8100;i++){
     const x=24+rand()*203,y=119-rand()*(1-Math.abs(x-129)/116)*42;
     const v=.53+.4*Math.cos(x*.25+y*.3)+rand()*.74;
     line(x,y,x+rand()*4,y-rand()*3,shade([52,119,42],v));
   }
   for(let j=0;j<3+n%5;j++){
     let a=47+rand()*154,h=42+rand()*51,b=a+rand()*40-20,y=118-h;
     for(let k=-2;k<=2;k++)line(a+k,120,b+k*.53,y,shade([125,76,38],1+k*.31));
     for(let m=0;m<15;m++){
       let w=(rand()-.5)*56,lift=6+rand()*17;
       for(let i=0;i<38;i++){
         const f=i/38,x=b+f*w,v=y-f*lift*(2-2.2*f);
         line(x,v,x+w*.11,v+rand()*6,shade([67,148,39],.38+m*.042+rand()*.53));
       }
     }
   }
 }
}
writeFileSync(new URL('../games/jetski/src/banks.bin',import.meta.url),out);

// Seamless 32 m wind field. Store prefiltered colour and opacity in ABGR4444.
const sheen=Buffer.alloc(512*512*2);
function wind(x,y,size,key){
  const mask=512/size-1,i=x/size|0,j=y/size|0;
  const u=(x%size)/size,v=(y%size)/size;
  function at(x,y){
    let k=(x&mask)+((y&mask)<<10)+key;
    k=Math.imul(k^(k>>>16),0x7feb352d);
    k=Math.imul(k^(k>>>15),0x846ca68b);
    return ((k^(k>>>16))&255)-128;
  }
  return (at(i,j)*(1-u)+at(i+1,j)*u)*(1-v)+(at(i,j+1)*(1-u)+at(i+1,j+1)*u)*v;
}
for(let z=0;z<512;z++)for(let x=0;x<512;x++){
  const y=(z*2+512+wind(x,z,32,23)/5+wind(x,z,8,51)/13)&511;
  const slope=wind(x,y,8,206)+wind(x,y,4,117)*.75+wind(x,y,2,319)*.5;
  const opacity=clamp((Math.abs(slope)-20)*2)>>4;
  const tint=slope<0?0x210:slope>130?0xfff:0xfeb;
  sheen.writeUInt16LE(tint|(opacity<<12),2*(x+z*512));
}
writeFileSync(new URL('../games/jetski/src/sheen.bin',import.meta.url),sheen);
