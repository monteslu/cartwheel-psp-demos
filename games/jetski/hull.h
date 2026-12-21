// A small forward-facing race hull and articulated pilot in centimetres.
// The camera sees both the top and the transom. Sort panels on view depth
// before giving the GE the 3D vertices, using the same projection as the sea.
typedef struct {short x,y,z;} Pt;
typedef struct {Pt a,b,c,d;U top,bottom;int next;} Panel;
static Panel panels[768];
static int layers[192],used,hx,hy,hz,roll,pitch,yaw;
static Pt vertex(int x,int y,int z){
  int a=(x*sinQ(64+roll)+y*sinQ(roll))>>10;
  int b=(y*sinQ(64+roll)-x*sinQ(roll))>>10;
  int f=(z*sinQ(64+pitch)-b*sinQ(pitch))>>10;
  int up=(b*sinQ(64+pitch)+z*sinQ(pitch))>>10;
  return (Pt){hx+((a*sinQ(64+yaw)+f*sinQ(yaw))>>10),hy+up,
              hz+((f*sinQ(64+yaw)-a*sinQ(yaw))>>10)};
}
static void face(Pt a,Pt b,Pt c,Pt d,U top,U bottom){
  int bucket=clamp(90+((a.z+b.z+c.z+d.z-4*hz)>>3),0,191);
  if(used>=767)return;
  int n=++used;
  panels[n]=(Panel){a,b,c,d,top,bottom,layers[bucket]};
  layers[bucket]=n;
}
static void emitPt(Pt a,U c){point(a.x,a.y,a.z,0,0,c);}
static void drawPanels(void){
  for(int k=191;k>=0;k--){
    for(int n=layers[k];n;n=panels[n].next){
      Panel *p=&panels[n];
      emitPt(p->a,p->top);emitPt(p->b,p->top);emitPt(p->c,p->bottom);
      emitPt(p->a,p->top);emitPt(p->c,p->bottom);emitPt(p->d,p->bottom);
    }
    layers[k]=0;
  }
  used=0;
}
// Elliptical cross sections connect the shoulders, hips, limbs and helmet.
typedef struct {int x,y,z,w,d;} Ring;
static Pt rim(Ring r,int a){
  return vertex(r.x+(r.w*sinQ(a)>>10),r.y,r.z-(r.d*sinQ(a+64)>>10));
}
static void suit(Ring lower,Ring upper,U color,int sides){
  Pt a=rim(lower,-16),b=rim(upper,-16);
  for(int j=1;j<=sides;j++){
    int angle=j*256/sides-16;
    Pt c=rim(upper,angle),d=rim(lower,angle);
    int light=sinQ(angle+19)/12;
    U lit=light>0?mix(color,WHITE,light):mix(color,NAVY,-light);
    face(b,c,d,a,lit,mix(lit,NAVY,54));
    a=d;b=c;
  }
}
static void model(Spot p,int color,int turn,int air,int player,int throttle){
  int s=player?distance:ai[(color-rider+6)%6];
  int offset=player?lateral:lane[(color-rider+6)%6];
  int water=surface(s,offset);
  Line local=path(s);
  int cross=(eye.dx*local.dz-eye.dz*local.dx)>>10;
  int slope=surface(s+120,offset)-surface(s-120,offset);
  int bank=surface(s,offset-55)-surface(s,offset+55);
  yaw=clamp(turn/3+cross/26,-23,23);
  pitch=air?clamp(lift/3,-9,11):clamp(slope/6+throttle/35,-5,7);
  roll=clamp(turn/3+bank/4,-15,15);
  hx=(p.x-240)*p.z/240;hy=water+air-camH;hz=p.z;
  U red=paints[color],ink=RGB(11,21,40),graphite=RGB(47,61,76);
  U trim=RGB(218,236,247),skin=RGB(219,137,78);
  // Keel, chine, rub rail, deck and fairing. Stations run stern to bow.
  static const short body[][4]={
    {-135,43,15,18},{-105,53,23,27},{-62,57,24,28},{-9,58,27,34},
    {32,58,32,58},{68,52,40,73},{106,39,42,61},{135,12,39,42},{141,0,37,37}};
  Pt prev[9];
  for(int j=0;j<9;j++){
    int z=body[j][0],w=body[j][1],h=body[j][2],t=body[j][3];
    Pt a[9]={vertex(-w*3/4,-8,z),vertex(-w,h-8,z),vertex(-w,h,z),
      vertex(-w*3/4,h+3,z),vertex(0,t,z),vertex(w*3/4,h+3,z),
      vertex(w,h,z),vertex(w,h-8,z),vertex(w*3/4,-8,z)};
    for(int k=0;k<8;k++){
      int band=k<4?k:7-k;
      U col=band==0?ink:band==1?trim:band==2?red:j<=3?graphite:red;
      if(band==2&&j==3)col=trim;
      if(band==3&&j==2)col=ink;
      if(k<4)col=mix(col,NAVY,63);
      else if(band==2)col=mix(col,WHITE,clamp(85+sinQ(j*31+roll*3)/11,0,171));
      if(j)face(a[k],a[k+1],prev[k+1],prev[k],col,mix(col,ink,24));
    }
    if(!j){
      face(a[2],a[6],a[8],a[0],graphite,ink);
      face(a[3],a[5],a[6],a[2],trim,red);
      face(vertex(-15,14,-137),vertex(15,14,-137),vertex(15,2,-137),vertex(-15,2,-137),trim,ink);
    }
    for(int k=0;k<9;k++)prev[k]=a[k];
  }
  // Traction ribs, polished rails, stern vents and a recessed jet nozzle.
  for(int d=-1;d<=1;d+=2){
    for(int j=0;j<5;j++){
      int z=-130+j*7;
      face(vertex(d*15,22,z),vertex(d*32,22,z),vertex(d*32,23,z+3),vertex(d*15,23,z+3),graphite,ink);
    }
    face(vertex(d*45,27,-98),vertex(d*55,32,0),vertex(d*55,28,0),vertex(d*45,24,-98),WHITE,graphite);
    for(int j=0;j<3;j++){
      int y=3+j*4;
      face(vertex(d*18,y,-138),vertex(d*32,y,-138),vertex(d*32,y+2,-138),vertex(d*18,y+2,-138),ink,trim);
    }
  }
  for(int j=0;j<12;j++){
    int a=j*256/12,b=(j+1)*256/12;
    face(vertex(sinQ(a)/94,6+sinQ(a+64)/128,-141),vertex(sinQ(b)/94,6+sinQ(b+64)/128,-141),
         vertex(sinQ(b)/138,6+sinQ(b+64)/188,-143),vertex(sinQ(a)/138,6+sinQ(a+64)/188,-143),trim,graphite);
  }
  // Steering pole and crossbar, behind the hands from the chase view.
  face(vertex(-41,99,4),vertex(41,99,4),vertex(41,94,4),vertex(-41,94,4),trim,ink);
  face(vertex(-5,96,5),vertex(5,96,5),vertex(9,41,51),vertex(-9,41,51),graphite,ink);
  int crouch=clamp(throttle/7+(air?8:0)+(player?splash/2:0),0,25);
  int lean=turn/2,shoulder=143-crouch;
  for(int d=-1;d<=1;d+=2){
    Ring boot={d*24,24,-73,13,23},ankle={d*24,39,-80,11,11};
    Ring knee={d*25,68,-49+crouch,12,13},hip={d*12,92-crouch,-65,14,15};
    suit(boot,ankle,red,6);suit(ankle,knee,ink,6);suit(knee,hip,graphite,6);
    Ring grip={d*34,95,3,8,8},elbow={d*40+lean/2,shoulder-27,-35,8,8};
    Ring sleeve={d*26+lean,shoulder,-42+crouch,11,13};
    suit(grip,elbow,skin,6);suit(elbow,sleeve,red,6);
    suit((Ring){d*42,89,-2,6,7},grip,ink,6);
  }
  Ring hips={0,88-crouch,-65,25,17},waist={lean/2,105-crouch,-60,22,16};
  Ring chest={lean,shoulder-5,-43+crouch,32,20},collar={lean,shoulder+5,-40+crouch,20,15};
  suit(hips,waist,ink,8);suit(waist,chest,red,8);suit(chest,collar,graphite,8);
  suit(collar,(Ring){lean,shoulder+11,-38+crouch,10,10},skin,8);
  face(vertex(lean-13,shoulder-9,-66+crouch),vertex(lean+13,shoulder-9,-66+crouch),
       vertex(lean/2+10,112-crouch,-78),vertex(lean/2-10,112-crouch,-78),WHITE,trim);
  for(int d=-1;d<=1;d+=2){
    face(vertex(lean+d*19,shoulder-6,-62+crouch),vertex(lean+d*24,shoulder-6,-56+crouch),
         vertex(lean/2+d*18,109-crouch,-73),vertex(lean/2+d*14,109-crouch,-75),graphite,ink);
  }
  // Printed racing bib. Interpolate each row across the sloped back panel.
  if(player||p.z<1200)for(int j=0;j<7;j++){
    int x=lean+(lean/2-lean)*(j+1)/9;
    int y=shoulder-10-j*3,z=-70+crouch-(12+crouch)*(j+1)/9;
    for(int i=0;i<5;i++)if(font[color+1][j]&(16>>i)){
      int a=x+i*3-7;
      face(vertex(a,y,z),vertex(a+3,y,z),vertex(a+3,y-3,z-2),vertex(a,y-3,z-2),ink,ink);
    }
  }
  int z=-35+crouch;
  Ring chin={lean,shoulder+6,z,13,14},visor={lean,shoulder+16,z,17,20};
  Ring brow={lean,shoulder+23,z,17,20},cap={lean,shoulder+32,z,12,14};
  suit(chin,visor,ink,8);suit(visor,brow,red,8);suit(brow,cap,trim,8);
  suit(cap,(Ring){lean,shoulder+35,z,0,0},red,8);
  face(vertex(lean-4,shoulder+34,z-9),vertex(lean+4,shoulder+34,z-9),
       vertex(lean+4,shoulder+17,z-22),vertex(lean-4,shoulder+17,z-22),red,ink);
  drawPanels();
}
