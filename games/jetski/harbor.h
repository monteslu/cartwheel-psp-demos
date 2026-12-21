// Trackside construction in the tangent frame of a single course station.
// The deck spans the water. Both cable planes share the same tower footings.
static int bx,bz,bc,bs;
static void station(int s){
  Line a=path(s);
  int x=a.x-eye.x,z=a.z-eye.z;
  bx=((z*eye.dx-x*eye.dz)>>10)-camSide;
  bz=back+((x*eye.dx+z*eye.dz)>>10);
  bc=(a.dx*eye.dx+a.dz*eye.dz)>>10;
  bs=(a.dz*eye.dx-a.dx*eye.dz)>>10;
}
static void pierPt(int x,int y,int z,U color){
  point(bx+((x*bc+z*bs)>>10),y-camH,bz+((z*bc-x*bs)>>10),0,0,color);
}
static void beam(int x,int y,int a,int b,int z,int w,U light,U dark){
  int dx=absI(a-x)>absI(b-y)?0:w,dy=dx?0:w;
  pierPt(x-dx,y+dy,z,light);pierPt(a-dx,b+dy,z,light);pierPt(a+dx,b-dy,z,dark);
  pierPt(x-dx,y+dy,z,light);pierPt(a+dx,b-dy,z,dark);pierPt(x+dx,y-dy,z,dark);
}
static void crossing(int s){
  station(s);
  if(bz<0||bz>19500)return;
  static const U paint[]={RGB(242,65,25),RGB(63,128,181),RGB(247,182,56),RGB(192,61,88),RGB(239,136,17)};
  U red=paint[course],metal=mix(red,NAVY,124),steel=RGB(52,65,87);
  U sunlit=mix(red,WHITE,97);
  // Rippled shadow below the span and its two piers.
  Spot near=project(s-315,0,0),far=project(s+315,0,0);
  if(near.z&&far.z){
    batch();cmd(0x21,1);cmd(0xdf,0x32);
    quad(near.x,near.y,1260000/near.z,far.x,far.y,1260000/far.z,0x491b1107,0x641b1107);
    batch();cmd(0x21,0);
  }
  for(int d=-1;d<=1;d+=2){
    Spot f=project(s,d*2840,0);
    if(!f.z||f.x< -80||f.x>560)continue;
    int h=clamp(277000/f.z,1,91);
    batch();cmd(0x21,1);cmd(0xdf,0x32);
    for(int i=0;i<h;i+=2){
      int u=sinQ(tick*3+i*17)*h/7600;
      int w=1+h/12+sinQ(tick+i*41)*h/18000;
      U col=(metal&0xffffff)|((U)(171-158*i/h)<<24);
      quad(f.x+u,f.y+i,w,f.x-u/2,f.y+i+2,w,col,col);
    }
    batch();cmd(0x21,0);
  }
  // Each shoreline has a different span and tower profile.
  static const int heights[]={2750,1130,1130,3210,1910};
  int top=heights[course];
  for(int side=1;side>=-1;side-=2){
    int z=side*288;
    for(int d=-1;d<=1;d+=2){
      if(course==0){
        int last=1390;
        for(int k=1;k<=16;k++){
          int x=d*k*178,y=1390+k*k*5;
          beam(x-d*178,last,x,y,z,17,sunlit,metal);
          beam(x,1200,x,y,z,8,steel,red);
          last=y;
        }
        beam(d*2848,2670,d*6130,1170,z,19,sunlit,red);
      }else if(course==2){
        // Steel through arch in Red Reach.
        int last=2540;
        for(int k=1;k<=16;k++){
          int x=d*k*178,y=2540-k*k*6;
          beam(x-d*178,last,x,y,z,47,sunlit,metal);
          if(k%2==0)beam(x,1200,x,y,z,12,steel,red);
          last=y;
        }
      }else if(course==3){
        for(int k=-6;k<=6;k++)if(k){
          beam(d*2848,3150-absI(k)*63,d*(2848+k*440),1190,z,14,WHITE,red);
        }
      }else if(course==4){
        beam(0,1870,d*2848,1870,z,42,sunlit,metal);
        for(int k=0;k<8;k++){
          int y=k%2?1870:1180;
          beam(d*k*356,y,d*(k+1)*356,3050-y,z,27,red,steel);
        }
      }
      for(int j=1;j<=3;j++){
        int foot=d*(2848+3570*j);
        beam(foot,0,foot,1130,z,146,steel,metal);
        beam(foot,1000,foot,1110,z,293,steel,NAVY);
        beam(foot,0,foot,147,z,215,steel,NAVY);
      }
      int x=d*2848;
      beam(x,0,x,top,z,112,metal,red);
      beam(x+68,0,x+68,top,z-3,26,red,sunlit);
      beam(x,0,x,210,z-5,172,steel,NAVY);
      beam(x,211,x,252,z-6,183,WHITE,steel);
      beam(x,top-40,x,top+10,z-8,111,WHITE,GOLD);
    }
    // Subdivide the road so the GE never rejects a whole span when an
    // approach leaves its coordinate range as the camera passes below.
    for(int i=-55;i<55;i++){
      int l=i*464,r=l+464;
      int mid=l+232;
      if(absI(bx+((mid*bc)>>10))>bz-((mid*bs)>>10)+1100)continue;
      if(side>0){
        pierPt(l,1040,288,steel);pierPt(r,1040,288,steel);pierPt(r,1040,-288,NAVY);
        pierPt(l,1040,288,steel);pierPt(l,1040,-288,NAVY);pierPt(r,1040,-288,NAVY);
      }
      beam(l,1120,r,1120,z-10,82,red,steel);
      beam(l,1205,r,1205,z-12,12,WHITE,sunlit);
      if(i>=-14&&i<14)beam(l,1290,r,1290,z,8,steel,steel);
    }
    for(int i=-14;i<=14;i++){
      beam(i*464,1200,i*464,1290,z,10,steel,steel);
      if(course==3)beam(i*464-19,1290,i*464+19,1290,z,15,GOLD,WHITE);
    }

  }
  for(int d=-1;d<=1;d+=2){
    int x=d*2848;
    for(int y=1520;y<top-60;y+=380){
      pierPt(x,y,-288,red);pierPt(x,y+87,-288,red);pierPt(x,y+87,288,metal);
      pierPt(x,y,-288,red);pierPt(x,y,288,metal);pierPt(x,y+87,288,metal);
    }
  }
}
// Spectator sloops moored beyond the race boundary. Cut each curved sail
// into horizontal panels so it can fill and spill with the wind.
static void sloop(int s,int offset,U seed){
  int bob=surface(s,offset)/2;
  Spot p=project(s,offset,bob);
  if(p.z<800||p.x< -100||p.x>580)return;
  int x=p.x,y=p.y,h=(990+(int)(seed%610))*240/p.z;
  int d=(seed&256)?1:-1,w=h*(29+(int)((seed>>13)%15))/100;
  int heel=sinQ(tick+seed%256)*h/14336;
  U stripe=paints[(seed>>10)%6],cloth=mix(WHITE,pal[1],63);
  batch();cmd(0x21,1);cmd(0xdf,0x32);
  for(int j=0;j<h/2;j+=2){
    int dx=sinQ(j*16+tick*2+(seed&127))*w/6144;
    U c=((j<h/9?NAVY:cloth)&0xffffff)|((U)(130-226*j/h)<<24);
    quad(x+dx,y+j,w-j*w/h,x-dx,y+j+2,w-j*w/h,c,c);
  }
  batch();cmd(0x21,0);
  quad(x,y-h/9,w,x,y,w*3/4,cloth,RGB(65,97,130));
  quad(x,y-h/16,w*9/10,x,y,w*3/4,stripe,NAVY);
  quad(x,y-h/6,w/3,x,y-h/9,w/2,WHITE,NAVY);
  quad(x,y-h/7,1,x+heel,y-h,1,RGB(48,75,90),WHITE);
  for(int i=0;i<10;i++){
    int a=x+heel*(10-i)/10,b=x+heel*(9-i)/10;
    int top=y-h+i*h*4/50,bot=y-h+(i+1)*h*4/50;
    int edge=w*i/10+sinQ(i*12)*w/6500;
    int next=w*(i+1)/10+sinQ((i+1)*12)*w/6500;
    U col=i==3||i==4||i==9?stripe:cloth;
    triangle(a,top,a+d*edge,top,b+d*next,bot,col);
    triangle(a,top,b,bot,b+d*next,bot,mix(col,pal[2],41));
    if(i>1)triangle(a-d,top,b-d,bot,b-d*(i-1)*w/10,bot,cloth);
    if(i>2)triangle(a-d,top,a-d*(i-2)*w/10,top,b-d*(i-1)*w/10,bot,mix(cloth,pal[2],30));
  }
}
