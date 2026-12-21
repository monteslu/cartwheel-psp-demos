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
extern const unsigned short horizons[5][4][128][512];
static int heading;
static void sky(void){
  int best=-2000000,angle=0;
  for(int i=0;i<256;i++){
    int dot=eye.dx*sinQ(i+64)+eye.dz*sinQ(i);
    if(dot>best){best=dot;angle=i;}
  }
  heading=angle*8+(eye.dz*sinQ(angle+64)-eye.dx*sinQ(angle))/3217;
  batch();cmd(0x1e,1);
  cmd(0xb8,0x709);cmd(0xc3,0);cmd(0xc6,0x101);cmd(0xc7,0x101);
  cmd(0xc9,0);fcmd(0x48,1);fcmd(0x49,1);
  for(int x=-240;x<240;){
    int column=(heading+x)&2047,u=column&511,end=clamp(x+512-u,x,240);
    U addr=(U)horizons[course][column>>9];
    cmd(0xa0,addr);cmd(0xa8,((addr>>8)&0xf0000)|512);cmd(0xcb,0);
    int a=u*64,b=clamp((u+end-x)*64,0,32767);
    point(x,100,240,a,0,WHITE);point(end,100,240,b,0,WHITE);
    point(x,-1,240,a,32767,WHITE);point(end,-1,240,b,32767,WHITE);
    batchType(4);x=end;
  }
  cmd(0x1e,0);
}
// One 128-metre patch of wind ripples, bilinearly filtered by the GE.
// Warp texture coordinates with both swell height and current. No grid of tiles
// fits inside the near field. The texture stays in world space on a turn.
static U ripple[512*512] ALIGNED;
extern const unsigned short glitter[512*512];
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
static Water sheen[17][37];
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
  int sx=((eye.x+321600)/3200-100)*3200;
  int sz=((eye.z-tick+321600)/3200-100)*3200+tick;
  Water row[2][37];
  for(int j=0;j<=26;j++){
    int z=255+j*40+j*j*j*3/5;
    Water *r=row[j&1],*prev=row[!(j&1)];
    for(int i=0;i<=36;i++){
      int x=(i-18)*z/17;
      int wx=eye.x+((eye.dx*(z-back)-eye.dz*(x+camSide))>>10);
      int wz=eye.z+((eye.dz*(z-back)+eye.dx*(x+camSide))>>10);
      int h=swell(wx,wz),tilt=swell(wx+43,wz-28)-h;
      int caustic=sinQ((wx+wz)/4+tick)+sinQ((wx-2*wz)/7-tick*2);
      int light=78+h+tilt*12+caustic/39;
      U c=mix(pal[4],pal[5],light);
      static const int sun[]={259,372,628,397,-188};
      int az=heading+(i-18)*240/17;
      int column=(az+tilt*2+caustic/190)&2047;
      int rowY=clamp(127-300*camH/z+tilt*3+caustic/120,0,127);
      int tex=horizons[course][column>>9][rowY][column&511];
      U env=RGB((tex&31)*8,((tex>>5)&63)*4,(tex>>11)*8);
      c=mix(c,env,clamp(155-76000/z-tilt*5,12,193));
      int reflection=absI(((az-sun[course]+tilt*2+1024)&2047)-1024);
      if(reflection<65)c=mix(c,RGB(255,237,184),clamp(69+tilt*20+caustic/14,0,250)*(65-reflection)/65);
      if(tilt>10)c=mix(c,WHITE,(tilt-10)*15);
      int u=16384+(wx-originX+h)*16/25;
      int v=16384+(wz-originZ+h*2)*16/25;
      r[i]=(Water){x,h-camH,z,mix(c,pal[1],z/87),u,v};
      if(j<=16){
        // A second, finer wind field travels against the broad swell. Fade it
        // before the ripples get smaller than a pixel in the distance.
        int shine=clamp(56+tilt*3+clamp(65-reflection,0,65)*2,20,199);
        shine=shine*clamp(16-j,0,8)/8;
        int su=16384+(wx-sx+h+tilt)*32/25;
        int sv=16384+(wz-sz+h+caustic/96)*32/25;
        sheen[j][i]=(Water){x,h-camH,z,0xffffff|((U)shine<<24),su,sv};
      }
      if(j){wp(prev[i]);wp(r[i]);}
    }
    if(j)batchType(4);
    if(j==17){cmd(0x1e,0);cmd(0xc9,0);} // Subpixel ripples shimmer past 40 m.
  }
  cmd(0x1e,1);cmd(0x21,1);cmd(0xdf,0x32);
  cmd(0xa0,(U)glitter);cmd(0xa8,(((U)glitter>>8)&0xf0000)|512);
  cmd(0xc3,2);cmd(0xc9,0x100);fcmd(0x48,8);fcmd(0x49,8);cmd(0xcb,0);
  for(int j=1;j<=16;j++){
    for(int i=0;i<=36;i++){wp(sheen[j-1][i]);wp(sheen[j][i]);}
    batchType(4);
  }
  cmd(0x1e,0);cmd(0x21,0);
  // World-anchored, wind-driven silver crests. Shorten and soften with distance.
  for(int i=0;i<530;i++){
    U seed=hash(i+course*304);
    int dx=(int)((seed%4200)-2100),dz=(int)((seed>>16)%4200)-2100;
    int wx=((eye.x-dx+2100+210000)/4200-50)*4200+dx;
    int wz=((eye.z-dz+2100+210000)/4200-50)*4200+dz;
    int z=back+(((wx-eye.x)*eye.dx+(wz-eye.z)*eye.dz)>>10);
    int x=(((wz-eye.z)*eye.dx-(wx-eye.x)*eye.dz)>>10)-camSide;
    if(z<335||absI(x)>z)continue;
    int h=swell(wx,wz),highlight=sinQ((int)(seed&255)+tick*3);
    if(highlight<300)continue;
    int y=h-camH,span=3+(int)(seed%12);
    U c=mix(pal[4],WHITE,clamp(139+highlight/9+h*2,135,255));
    point(x-span,y,z,0,0,c);point(x,y+3,z+7,0,0,c);point(x+span,y,z-6,0,0,c);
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
extern const unsigned short banks[5][8][128][256];
static void island(Spot p,U seed,int side,int section){
  if(!p.z||p.x < -400||p.x>880)return;
  int x=p.x-240,y=100-p.y,w=(1370+(seed&1023))*240/p.z;
  int h=w*(62+(seed>>11)%62)/100;
  int a=side<0?32767:0,b=32767-a;
  U addr=(U)banks[course][section&7];
  batch();cmd(0x1e,1);cmd(0x21,1);cmd(0xdf,0x32);
  cmd(0xa0,addr);cmd(0xa8,((addr>>8)&0xf0000)|256);
  cmd(0xb8,0x708);cmd(0xc3,1);cmd(0xc6,0x101);cmd(0xc7,0x101);
  cmd(0xc9,0x100);fcmd(0x48,1);fcmd(0x49,1);cmd(0xcb,0);
  // Mirror the silhouette in short, independently displaced strips.
  int depth=clamp(h*2/3,4,75);
  for(int j=0;j<=depth;j+=2){
    int shift=sinQ(j*17+tick*2+(seed&255))*w/9000;
    U shade=(WHITE&0xffffff)|((U)(174-172*j/depth)<<24);
    int v=32767-32767*j/depth;
    point(x-w+shift,y-j,240,a,v,shade);point(x+w+shift,y-j,240,b,v,shade);
  }
  batchType(4);
  U tint=(WHITE&0xffffff)|((U)clamp(290-p.z/116,155,255)<<24);
  point(x-w,y+h,240,a,0,tint);point(x+w,y+h,240,b,0,tint);
  point(x-w,y,240,a,32767,tint);point(x+w,y,240,b,32767,tint);
  batchType(4);cmd(0x21,0);cmd(0x1e,0);
  if(course==4){
    int tower=w*3/4;
    triangle(p.x-w/28,p.y-2,p.x,p.y-tower,p.x+w/28,p.y-2,WHITE);
    for(int i=0;i<3;i++){
      int phase=tick/3+i*85;
      triangle(p.x,p.y-tower,p.x+sinQ(phase)*tower/2048,p.y-tower+sinQ(phase+64)*tower/2048,p.x+w/22,p.y-tower+1,WHITE);
    }
  }
}
