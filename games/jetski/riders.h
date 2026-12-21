#include "harbor.h"
static void buoy(Spot p,int side){
  if(!p.z||p.x<-60||p.x>540)return;
  int x=p.x,y=p.y,h=64000/p.z,w=1+h/6;
  U c=side>0?RED:GOLD;
  U shadow=mix(c,NAVY,124);
  quad(x,y,w,x,y+2,w*2,WHITE,pal[5]);
  quad(x,y,w,x,y-h/3,w/2,shadow,c);
  quad(x-w/3,y,w/4,x-w/6,y-h/3,w/6,c,WHITE);
  quad(x,y-h/8,w*4/5,x,y-h/6,w*3/4,WHITE,WHITE);
  quad(x,y-1,w,x,y-1-h/18,w,NAVY,shadow);
  rect(x-w/5,y-h,1+w/3,h*3/4,NAVY);
  rect(x-w*2,y-h,w*4,h/3+1,NAVY);
  rect(x-w*2+1,y-h+1,w*4-2,h/3-1,c);
  triangle(x+side*w,y-h+1,x+side*w,y-h+h/3,x-side*w,y-h+h/6,NAVY);
}
static void ramp(int s,Mark m){
  int d=wrap(s-distance+300)-300,run=clamp(d+back-205,0,800);
  if(d<0||(!distance&&d<3000))return;
  int tip=m.type==3?200:135;
  Spot a=project(s-run,m.x,tip*(800-run)/800),b=project(s,m.x,tip);
  if(!b.z||!a.z)return;
  int w=84000/a.z,v=84000/b.z;
  // Rigid edge pontoons and a ribbed launch surface.
  quad(a.x,a.y,w,b.x,b.y+tip*240/b.z,v,NAVY,RGB(17,54,71));
  for(int d=-1;d<=1;d+=2){
    int x=a.x+d*w,xx=b.x+d*v;
    triangle(x,a.y,xx,b.y,xx,b.y+tip*240/b.z,RGB(116,47,34));
  }
  quad(a.x,a.y,w,b.x,b.y,v,RED,GOLD);
  quad(a.x,a.y,w*4/5,b.x,b.y,v*4/5,NAVY,RGB(48,89,127));
  for(int j=0;j<16;j++){
    int x=(a.x*j+b.x*(16-j))/16,y=(a.y*j+b.y*(16-j))/16;
    int half=(w*j+v*(16-j))/16;
    if(a.y-b.y>25)rect(x-half*4/5,y,half*8/5,1,RGB(52,83,103));
    if(j%4<2)for(int d=-1;d<=1;d+=2){
      int xx=x+d*half*9/10;
      quad(xx,y,half/14,xx+(a.x-b.x)/16,y+(a.y-b.y)/16,half/14,WHITE,RGB(190,209,231));
    }
  }
  for(int j=1;j<4;j++){
    int x=(a.x*j+b.x*(4-j))/4,y=(a.y*j+b.y*(4-j))/4,k=(w*j+v*(4-j))/7;
    triangle(x-k,y,x+k,y,x,y-k/3,GOLD);
    triangle(x-k,y+2,x+k,y+2,x,y-k/3+3,NAVY);
  }
}
#include "hull.h"
// Project wake history in course space. Leave gaps during jumps.
static void wake(int seat){
  Spot last={0,0,0};
  int width=0;
  for(int j=0;j<raceTime&&j<12;j++){
    Trail t=trail[seat][(raceTime-j)&31];
    if(!t.wet){last.z=0;continue;}
    int s=t.s-118;
    Spot p=project(s,t.side,surface(s,t.side));
    if(!p.z||p.y>370)break;
    int w=(14+j*3)*240/p.z;
    if(last.z){
      int foam=clamp(j*18,0,220);
      quad(last.x,last.y,width,p.x,p.y,w,mix(WHITE,mix(pal[4],pal[5],96),foam),mix(WHITE,mix(pal[4],pal[5],96),foam+21));
      for(int i=0;i<16;i++){
        U rnd=hash(i+seat*179+(raceTime-j)*31);
        int cx=p.x+((int)(rnd%119)-59)*w/40;
        int cy=p.y+((int)(rnd>>9)%13-6)*w/12;
        int r=1+(rnd>>17)%4*w/22;
        triangle(cx-r,cy,cx+r,cy+1,cx,cy-r,mix(pal[5],WHITE,65+(rnd%192)));
      }
      for(int d=-1;d<=1;d+=2){
        int r=sinQ(t.s/4+seat*35+d*26)*w/4400;
        int a=last.x+d*width*2,b=p.x+d*w*2+r;
        int lip=1+w/10;
        quad(a,last.y,lip,b,p.y,lip,mix(WHITE,mix(pal[4],pal[5],96),foam),mix(WHITE,mix(pal[4],pal[5],96),foam+12));
      }
    }
    width=w;last=p;
  }
}
static void craft(Spot p,int color,int turn,int high,int player,int throttle){
  if(!p.z||p.x<-90||p.x>570)return;
  int x=p.x,y=p.y,u=clamp(16500/p.z,3,62);
  int seat=(color-rider+6)%6;
  // Soft hull contact and a broken reflection in the surface below the stern.
  if(!high&&u>5){
    batch();cmd(0x21,1);cmd(0xdf,0x32);
    for(int j=-9;j<=9;j++){
      int w=u*(100-j*j)/100;
      int v=y+j*u/9;
      quad(x,v,w,x,v+1+u/9,w,0x4b261907,0x35261907);
    }
    for(int j=0;j<u;j+=2){
      int v=y+u*2/3+j,shift=sinQ(tick*4+j*15+seat*7)*u/8300;
      int w=(u-j/2)*2/3;
      U shade=(paints[color]&0xffffff)|((U)((u-j)*131/u)<<24);
      quad(x+shift,v,w,x-shift,v+2,w,shade,shade);
    }
    batch();cmd(0x21,0);
  }
  if(throttle>6)wake(seat);
  if(p.z<2700){
    // The spray originates at the stern, displaced by yaw in a turn.
    int shift=turn*345/p.z;
    x-=shift;y+=u*3/4;
  }
  int deck=y-u/2;
  U paint=paints[color],black=RGB(13,22,40);
  if(throttle>6&&!high){
    for(int i=0;i<(player?111:29);i++){
      U k=hash(i+color*111);
      int age=(tick+(k&63))%38,d=(i&1)?1:-1;
      int len=age*throttle*u/1200;
      int px=x+d*(u/2+len/2+(int)(k%17)*u/37)-turn*len/75;
      int py=y+len-((age*(38-age)*(int)((k>>5)&7)*u)>>12);
      int size=(u*(39-age)>>9)+1;
      U foam=mix(pal[5],WHITE,100+(k%156));
      triangle(px-size,py,px+size,py-size,px+d*size*2,py+size*2,foam);
    }
  }
  if(player||p.z<2700)model(p,color,turn,high,player,throttle);
  else{
    // At distance the entire rider covers fewer than thirty pixels.
    quad(x,deck,u,x,y,u*3/4,paint,black);
    quad(x,deck-u,u/2,x,deck,u/3,paint,black);
    quad(x,deck-u*3/2,u/3,x,deck-u,u/4,WHITE,black);
  }
  if(!high){

    if(throttle>10)for(int i=0;i<48;i++){
      U k=hash(i+27*color);
      int t=(tick+(k&127))%32;
      int r=u*(t+9)/58;
      int px=x+((int)(k%101)-50)*r/50-turn*t*u/1000,py=y+u/5+t*u/9;
      triangle(px-u/8,py,px,py-u/10,px+u/9,py+3,mix(WHITE,pal[5],t*5));
    }
  }
}
static void scene(void){
  eye=path(distance);
  pal=palette[course];
  back=wide?890:585;
  camSide=lateral*4/5;
  camH=(wide?365:245)+surface(distance-240,lateral)/3+height*3/4;
  sky();sea();
  // Seed each bank by absolute track section, so scenery stays put on turns.
  int idx=wrap(distance)*256/route->length;
  for(int n=16;n>=-1;n--){
    int k=(idx+n)&255;
    U seed=hash(k+713*course);
    if(seed%7<3)continue;
    int side=(seed&16)?1:-1;
    island(project(k*route->length/256,side*(3700+(int)(seed%3200)),0),seed,side,k);
  }
  static const int stations[]={10500,11900,15700,13000,11600};
  int bridge=stations[course];
  int ahead=wrap(bridge-distance+1200)-1200;
  if(ahead<19900)crossing(bridge);
  // Bin visible boats once per frame alongside the markers and riders.
  struct {int s;U id;} moored[13];
  for(int j=0;j<13;j++)moored[j].s=0;
  if(course!=4)for(int k=0;k<12;k++){
    U id=hash(k+course*73+521);
    static const int mooring[]={4970,15400,29300,8700};
    int s=k?((k*route->length/12)+(int)(id%6300)):mooring[course];
    int bin=wrap(s-distance+300)/1000;
    if(bin<=12){moored[bin].s=s;moored[bin].id=id;}
  }
  for(int j=12;j>=0;j--){
    if(moored[j].s){
      U id=moored[j].id;
      int s=moored[j].s;
      sloop(s,(id&4?1:-1)*(2410+(int)(id%1160)),id);
    }
    for(int i=0;i<route->count;i++){
      Mark m=route->marks[i];int ahead=wrap(m.s-distance+300)-300;
      if(ahead<j*1000-300||ahead>=(j+1)*1000-300)continue;
      int s=distance+ahead;
      if(m.type>=2)ramp(s,m);
      else buoy(project(s,m.x,surface(s,m.x)),m.type);
    }
    for(int i=1;i<6;i++){
      int ahead=wrap(ai[i]-distance+300)-300;
      if(ahead<j*1000-300||ahead>=(j+1)*1000-300)continue;
      craft(project(ai[i],lane[i],surface(ai[i],lane[i])),(rider+i)%6,sinQ(tick+i*46)/90,0,0,mode==RACE?60:0);
    }
  }
  if(height){
    Spot under=project(distance,lateral,surface(distance,lateral));
    quad(under.x,under.y-4,21,under.x,under.y+3,18,pal[4],pal[4]);
  }
  craft(project(distance,lateral,surface(distance,lateral)+height),rider,lean,height,1,speed);
  if(splash){
    Spot origin=project(distance,lateral,surface(distance,lateral));
    int age=24-splash;
    for(int i=0;i<56;i++){
      U seed=hash(i+71+((tick-age)&255)*59);
      int d=(i&1)?1:-1;
      int dx=17+(seed&15)+age*(22+((seed>>5)&63))/10;
      int dy=age*(27-age)*(12+((seed>>12)&127))/224;
      int x=origin.x+d*dx,y=origin.y-dy+(int)((seed>>20)&31)-9;
      int size=1+(seed>>26)%2;
      U foam=mix(pal[5],WHITE,90+(int)(seed%166));
      triangle(x-size,y,x+size,y+2,x+d*size,y-size*2,foam);
    }
  }
}
