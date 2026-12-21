// View-space mesh in centimetres. The wave function is shared with the ride.
static int back,camH,camSide;
static U mix(U a,U b,int t){
  t=clamp(t,0,256);
  int r=((a&255)*(256-t)+(b&255)*t)>>8;
  int g=(((a>>8)&255)*(256-t)+((b>>8)&255)*t)>>8;
  int l=(((a>>16)&255)*(256-t)+((b>>16)&255)*t)>>8;
  return RGB(r,g,l);
}
static void quad(int x,int y,int w,int a,int b,int v,U c,U d){
  int X=x-240,A=a-240,Y=100-y,B=100-b;
  point(X-w,Y,240,0,0,c);point(X+w,Y,240,0,0,c);point(A+v,B,240,0,0,d);
  point(X-w,Y,240,0,0,c);point(A+v,B,240,0,0,d);point(A-v,B,240,0,0,d);
}
static const U palette[5][6]={
  {RGB(12,87,190),RGB(158,244,251),RGB(46,139,148),RGB(6,81,70),RGB(0,67,114),RGB(18,227,198)},
  {RGB(32,76,152),RGB(255,222,184),RGB(110,143,183),RGB(28,70,102),RGB(14,38,85),RGB(69,194,232)},
  {RGB(44,115,218),RGB(255,224,158),RGB(197,96,71),RGB(125,47,30),RGB(14,59,92),RGB(55,171,173)},
  {RGB(86,51,151),RGB(255,161,95),RGB(129,88,121),RGB(52,45,85),RGB(22,25,78),RGB(100,123,185)},
  {RGB(17,26,65),RGB(155,176,194),RGB(83,109,147),RGB(40,47,78),RGB(9,35,69),RGB(47,138,157)}
};
static const U *pal;
static void sky(void){
  gradient(0,0,480,107,pal[0],pal[1]);
  int sun=362+eye.dz/14;
  for(int j=-17;j<18;j++){
    int w=17-j*j/22;
    rect(sun-w,52+j,w*2,1,mix(pal[1],RGB(255,251,198),course==4?68:240));
  }
  for(int i=0;i<10;i++){
    U seed=hash(i+122*course+7);
    int x=((int)(seed%740)+tick/22+eye.dx/13+740)%740-145,y=15+(seed>>12)%61;
    for(int j=0;j<5;j++){
      int w=6+((seed>>(j*3))&15);
      int t=y-1-(int)((seed>>(j*4))&7);
      quad(x+j*8,t,w/4,x+j*9-3,y,w,mix(pal[1],WHITE,139),mix(pal[1],WHITE,40));
    }
  }
  for(int j=0;j<3;j++){
    int last=99;
    for(int x=-12;x<=492;x+=9){
      int k=x+eye.dx/8+eye.dz/5+course*74+j*83;
      int y=76+j*7+(sinQ(k/2)+sinQ(k*3/5+84)/2+sinQ(k*2)/5)/(49+j*8);
      if(course==1||course==2)y-=15;
      U c=mix(pal[2],pal[3],j*80);

      triangle(x-9,last,x,y,x,106,c);triangle(x-9,last,x-9,106,x,106,c);
      if(course==1&&y<53)triangle(x-9,last,x,y,x-4,y+12,RGB(224,236,255));
      last=y;
    }
  }
}
// One 128-metre patch of wind ripples, bilinearly filtered by the GE.
// Warp texture coordinates with both swell height and current. No grid of tiles
// fits inside the near field. The texture stays in world space on a turn.
static U ripple[512*512] ALIGNED;
static void initWater(void){
  for(int z=0;z<512;z++)for(int x=0;x<512;x++){
    int distortion=sinQ(x*2+z/2)/41+sinQ(x/2-z)/28;
    int a=sinQ(z*9+x+distortion),b=sinQ(z*15-x*3+a/30),c=sinQ(z*25+x*2+b/58);
    int v=clamp(129+(a+b+c)/76+(int)(hash(x+512*z)%25)-12,66,218);
    ripple[x+512*z]=RGB(v,v,v);
  }
}
typedef struct {int x,y,z; U color;int u,v;} Water;
static void wp(Water p){point(p.x,p.y,p.z,p.u,p.v,p.color);}
static void sea(void){
  gradient(0,100,480,172,pal[2],pal[4]);
  // One GE strip per row pair. Each sample feeds two strips.
  batch();
  cmd(0x1e,1);
  cmd(0xa0,(U)ripple);cmd(0xa8,(((U)ripple>>8)&0xf0000)|512);
  cmd(0xb8,0x909);cmd(0xc3,3);cmd(0xc6,0x101);cmd(0xc7,0);
  cmd(0xc9,0x10000);fcmd(0x48,4);fcmd(0x49,4);cmd(0xcb,0);
  // Centre UV16 around the camera, changing origin only by whole periods.
  int originX=((eye.x+646400)/12800-50)*12800;
  int originZ=((eye.z+tick+646400)/12800-50)*12800-tick;
  Water row[2][33];
  for(int j=0;j<=24;j++){
    int z=255+j*44+j*j*j*3/4;
    Water *r=row[j&1],*prev=row[!(j&1)];
    for(int i=0;i<=32;i++){
      int x=(i-16)*z/15;
      int wx=eye.x+((eye.dx*(z-back)-eye.dz*(x+camSide))>>10);
      int wz=eye.z+((eye.dz*(z-back)+eye.dx*(x+camSide))>>10);
      int h=swell(wx,wz),tilt=swell(wx+43,wz-28)-h;
      int caustic=sinQ((wx+wz)/4+tick)+sinQ((wx-2*wz)/7-tick*2);
      int light=97+h+tilt*10+caustic/35;
      U c=mix(pal[4],pal[5],light);
      int reflection=absI((i-16)*16-122-eye.dz/14+tilt*2);
      if(reflection<61)c=mix(c,RGB(255,245,199),clamp(38+tilt*20+caustic/18,0,250)*(61-reflection)/61);
      if(tilt>10)c=mix(c,WHITE,(tilt-10)*15);
      int u=16384+(wx-originX+h)*16/25;
      int v=16384+(wz-originZ+h*2)*16/25;
      r[i]=(Water){x,h-camH,z,mix(c,pal[1],z/87),u,v};
      if(j){wp(prev[i]);wp(r[i]);}
    }
    if(j)batchType(4);
    if(j==16){cmd(0x1e,0);cmd(0xc9,0);} // Subpixel ripples shimmer past 40 m.
  }
  // World-anchored, wind-driven silver crests. Shorten and soften with distance.
  for(int i=0;i<192;i++){
    U seed=hash(i+course*304);
    int dx=(int)((seed%4200)-2100),dz=(int)((seed>>16)%4200)-2100;
    int wx=((eye.x-dx+2100+210000)/4200-50)*4200+dx;
    int wz=((eye.z-dz+2100+210000)/4200-50)*4200+dz;
    int z=back+(((wx-eye.x)*eye.dx+(wz-eye.z)*eye.dz)>>10);
    int x=(((wz-eye.z)*eye.dx-(wx-eye.x)*eye.dz)>>10)-camSide;
    if(z<335||absI(x)>z)continue;
    int h=swell(wx,wz),highlight=sinQ((int)(seed&255)+tick*3);
    int y=h-camH,span=8+(int)(seed%36);
    U c=mix(pal[4],WHITE,clamp(90+highlight/11+h*2,20,225));
    point(x-span,y,z,0,0,c);point(x,y+5,z+9,0,0,c);point(x+span,y,z-6,0,0,c);
  }
}
typedef struct {int x,y,z;} Spot;
static Spot project(int s,int side,int h){
  Line a=path(s);
  int dx=a.x-eye.x-(side*a.dz>>10),dz=a.z-eye.z+(side*a.dx>>10);
  int z=back+((dx*eye.dx+dz*eye.dz)>>10);
  if(z<130)return (Spot){-9999,0,0};
  int x=((dz*eye.dx-dx*eye.dz)>>10)-camSide;
  return (Spot){240+240*x/z,100+240*(camH-h)/z,z};
}
static void island(Spot p,U seed,int side){
  if(!p.z||p.x < -400||p.x>880)return;
  int x=p.x,y=p.y,w=(1250+(seed&1023))*240/p.z,h=w*(45+(seed>>11)%54)/100;
  int top=x+((int)(seed%65)-32)*w/100;
  U dark=mix(pal[3],pal[2],p.z/80),light=mix(dark,pal[1],36+(seed&31));
  U edge=course==0?RGB(255,218,141):mix(light,pal[1],67);
  int ref=clamp(w/3,2,48);
  U base=mix(dark,pal[4],116);
  quad(x,y,w,x,y+ref,w/2,base,mix(pal[4],pal[5],80));
  for(int j=0;j<ref;j+=3){
    int offset=sinQ(j*9+tick*3+(seed&255))*w/2400;
    int width=(w-j)*(16+sinQ(j*21+tick*2)/85)/45;
    U gleam=mix(base,pal[5],18+j*71/ref);
    triangle(x+offset-width,y+j,x+offset+width,y+j+1,x+offset,y+j+3,gleam);
  }
  quad(x,y-5,w,x,y+1,w*9/10,edge,mix(edge,pal[5],91));
  // Low rocks and varying foliage break up the shoreline.
  for(int k=0;k<13;k++){
    U id=hash(seed+k*311);
    int bx=x+((int)(id%187)-93)*w/100;
    int radius=w*(3+((id>>19)%10))/100+1;
    U stone=mix(dark,pal[1],(id>>10)&127);
    quad(bx,y-3,radius,bx+radius/3,y-4-radius/2,radius/2,stone,light);
    triangle(bx-radius,y-3,bx,y-3,bx+radius/3,y-4-radius/2,dark);
  }
  int ridge=w*(8+(seed%31))/100;
  quad(top,y-h,ridge,x,y-4,w,dark,light);
  triangle(top-ridge,y-h,top+ridge/2,y-h,x-w/3,y-4,light);
  triangle(top+ridge,y-h,x+w,y-4,x+w/3,y-4,dark);
  if(course==1)quad(top,y-h,ridge,top,y-h*2/3,ridge+w/6,WHITE,RGB(174,211,240));
  if(course==0){
    for(int k=0;k<24;k++){
      U id=hash(seed+179*k);
      int dx=(int)(id%155)-77;
      int bx=x+dx*w/100,by=y-4-h*(100-absI(dx))/200;
      int radius=w*(7+(id%13))/100;
      U leaf=mix(dark,RGB(114,201,57),(id>>10)&127);
      quad(bx,by,radius,bx+radius/4,by-radius,radius/3,dark,leaf);
    }
    int count=1+(seed>>13)%6;
    for(int k=0;k<count;k++){
      U id=hash(seed+k*71);
      int tx=x+((int)(id%151)-75)*w/100,ty=y-(45+(int)((id>>7)%84))*w/100;
      int b=tx+((int)((id>>13)%43)-21)*w/100,span=w*(12+(id>>21)%22)/100;
      quad(tx,y-4,1+w/65,b,ty,1+w/105,RGB(73,44,35),RGB(178,115,52));
      for(int m=-3;m<4;m++){
        int tip=b+m*span/3,dy=ty+(m*m-4)*span/13;
        triangle(b,ty,tip,dy,(b+tip)/2,ty-span/3-(m&1)*span/3,m&1?RGB(87,185,62):RGB(7,95,62));
      }
    }
    if(seed%7<2){
      int bx=x-side*w*((seed%29)+32)/100,roof=y-w*(24+(seed>>8)%13)/100;
      int span=w*(15+(seed>>16)%13)/100;
      U straw=mix(RGB(177,63,28),GOLD,(seed>>11)&191);
      for(int m=-1;m<=1;m++)rect(bx+m*span*4/5,roof,1+w/42,y-roof,RGB(74,36,32));
      quad(bx,roof,span,bx,roof+w/6,span,RGB(109,55,32),GOLD);
      triangle(bx-span-w/16,roof,bx+span+w/16,roof,bx,roof-w/6,straw);
      triangle(bx+span+w/16,roof,bx+span/2,roof,bx,roof-w/6,mix(straw,NAVY,96));
      rect(bx-span/3,roof+1,1+span/2,1+w/9,NAVY);
      if(w>60){
        rect(bx+span/3,roof+w/32,span/3,1+w/15,pal[2]);
        rect(bx-span-2,roof+w/6,2*span+4,2,RGB(105,53,30));
      }
    }
  }else if(course==3){
    for(int j=-2;j<=2;j++){
      int xx=x+j*w/4,yy=y-h*(4+((seed>>(j+2))&7))/6;
      quad(xx,yy,w/8,xx,y-3,w/8,light,dark);
      rect(xx-w/8,yy,w/6,2,GOLD);
      if(w>21)for(int n=1;n<5;n++)rect(xx-w/9,yy+3+n*w/10,w/8,1,RGB(254,181,96));
    }
  }else if(course==4){
    triangle(x-w/15,y-3,x,y-2*h,x+w/15,y-3,WHITE);
    for(int i=0;i<3;i++){
      int a=tick/3+i*85;
      triangle(x,y-2*h,x+sinQ(a)*h/1024,y-2*h+sinQ(a+64)*h/1024,x+w/16,y-2*h+1,WHITE);
    }
  }
}
