static void label(int x,int y,const char *str,int scale,U color){
  text(x+1,y+2,str,scale,NAVY);text(x,y,str,scale,color);
}
static void clockText(int x,int y,int t){
  number(x,y,t/3600,2,2,WHITE);rect(x+24,y+4,2,2,MINT);rect(x+24,y+9,2,2,MINT);
  number(x+30,y,t/60%60,2,2,WHITE);
}
static void map(int x,int y){
  for(int j=0;j<256;j+=2){
    Line a=route->line[j];
    rect(x+a.x/1700-1,y+a.z/1700-1,4,4,NAVY);
  }
  for(int j=0;j<256;j+=2){
    Line a=route->line[j];
    rect(x+a.x/1700,y+a.z/1700,2,2,WHITE);
  }
  rect(x+eye.x/1700-2,y+eye.z/1700-2,6,6,NAVY);
  rect(x+eye.x/1700-1,y+eye.z/1700-1,4,4,GOLD);
}
static void hud(void){
  if(mode==MENU){
    quad(75,45,83,66,232,80,NAVY,RGB(10,49,84));
    quad(92,12,102,75,57,102,NAVY,NAVY);
    quad(175,12,4,158,57,4,MINT,MINT);
    // Sloped racing type, with the shadow cut on the same baseline.
    for(int pass=1;pass>=0;pass--)for(int i=0;i<6;i++)for(int j=0;j<7;j++){
      const char *title="JETSKI";
      U color=pass?RGB(5,11,26):mix(i<3?WHITE:RGB(255,253,160),i<3?RGB(105,190,255):RGB(255,108,9),j*39);
      for(int k=0;k<5;k++)if(font[title[i]-'A'+10][j]&(16>>k)){
        int x=10+23*i+4*k+7-j+pass,y=18+j*4+pass*3;
        quad(x,y,2,x-1,y+4,2,color,color);
      }
    }
    for(int j=0;j<4;j++)rect(12,61+j*45,130-j*2,1,RGB(45,99,136));
    label(14,67,"LEFT RIGHT  COURSE",1,MINT);
    label(14,81,route->name,2,WHITE);
    label(14,112,"UP DOWN    RIDER",1,MINT);
    label(14,126,names[rider],2,WHITE);
    label(14,157,"R    WATER",1,MINT);
    label(14,171,chop==0?"CALM":chop==1?"CHOPPY":"ROUGH",2,WHITE);
    label(14,202,"L    LAPS",1,MINT);number(14,215,laps,1,2,WHITE);
    map(411,68);
    quad(240,235,112,240,262,122,NAVY,NAVY);
    text(151,242,"CROSS TO LAUNCH",2,GOLD);
    return;
  }
  quad(60,6,65,54,35,64,RGB(19,49,78),NAVY);
  quad(123,6,2,111,35,2,WHITE,MINT);
  rect(6,10,3,20,MINT);
  text(17,12,"POS",1,MINT);number(16,21,rank,1,1,WHITE);text(28,21,"OF SIX",1,WHITE);
  text(74,12,"LAP",1,MINT);number(73,21,clamp(distance/route->length+1,1,laps),1,1,WHITE);
  text(83,21,"OF",1,WHITE);number(99,21,laps,1,1,WHITE);
  quad(439,6,42,445,33,42,RGB(19,49,78),NAVY);quad(397,6,2,403,33,2,WHITE,MINT);clockText(413,13,raceTime);
  quad(52,220,65,40,264,65,RGB(15,51,83),NAVY);
  quad(116,220,2,104,264,2,MINT,RGB(24,115,187));
  for(int j=0;j<19;j++){
    int h=3+j/3,x=11+j*5;
    U col=5*j<speed?(j<13?MINT:j<16?GOLD:RED):RGB(58,88,116);
    quad(x,230-h,2,x-2,230,2,col,col);
  }
  number(12,235,speed*216/100,3,2,WHITE);
  text(55,241,"KMH",1,MINT);text(12,253,"JET",1,GOLD);
  rect(34,254,60,5,RGB(65,79,110));rect(34,254,60*fuel/180,5,boost?GOLD:MINT);
  map(415,215);
  rect(0,269,480,3,NAVY);rect(0,269,480*distance/(route->length*laps),3,GOLD);
  if(mode==GRID){
    rect(219,49,42,42,NAVY);number(229,56,1+(countdown-1)/48,1,4,GOLD);
    label(114,242,"CROSS GAS   CIRCLE BOOST   DOWN BRAKE",1,WHITE);
  }else if(mode==RACE){
    if(raceTime<50)label(223,53,"GO",3,GOLD);
    else if(notice)label(195,47,event==1?"CLEAN":event==2?"AIR":event==3?"BANK":"MISSED",2,event<3?MINT:GOLD);
  }else{
    rect(104,67,272,129,NAVY);rect(104,67,272,4,MINT);
    if(mode==PAUSE)text(186,89,"PAUSED",3,WHITE);
    else{
      text(135,84,rank==1?"VICTORY":"FINISH",3,GOLD);
      number(310,84,rank,1,3,WHITE);
      text(140,124,"CLEAN",1,MINT);number(177,124,clean,3,1,WHITE);
      text(259,124,"MISSED",1,MINT);number(306,124,missed,3,1,WHITE);
    }
    text(155,154,mode==PAUSE?"CROSS RESUME":"CROSS RETRY",2,WHITE);
    text(198,179,"CIRCLE MENU",1,GOLD);
  }
}
