// Mini games for the portrait Emir OS interface.
// Included by main.cpp inside its anonymous namespace.
int game=0, mazeX=1, mazeY=1, diceValue=1;
bool mazeWon=false, mazeSensor=false, diceRolling=false;
float neutralX=0,neutralY=0;
uint32_t mazeTick=0,mazeStart=0,mazeResult=0,diceStart=0,diceTick=0;
enum class ReflexState { Idle, Wait, Go, Early, Result };
ReflexState reflex=ReflexState::Idle;
uint32_t reflexDue=0,reflexStart=0,reflexResult=0,reflexBest=0;
const char* mazeMap[]={
  "#######","#S#...#","#.#.#.#","#...#.#","###.#.#",
  "#...#.#","#.###.#","#....G#","#######"
};
void activity();
void resetMaze(){
  mazeX=1;mazeY=1;mazeWon=false;mazeStart=mazeTick=millis();
  float z=0;neutralX=neutralY=0;
  mazeSensor=M5.Imu.getAccel(&neutralX,&neutralY,&z);dirty=true;
}
void rollDice(){diceRolling=true;diceStart=diceTick=millis();diceValue=1+esp_random()%6;dirty=true;}
void reflexPress(){
  uint32_t now=millis();
  if(reflex==ReflexState::Wait)reflex=ReflexState::Early;
  else if(reflex==ReflexState::Go){
    reflexResult=now-reflexStart;reflex=ReflexState::Result;
    if(!reflexBest||reflexResult<reflexBest){reflexBest=reflexResult;prefs.putUInt("reflexBest",reflexBest);}
  }else{reflex=ReflexState::Wait;reflexDue=now+1500+esp_random()%3000;}
  dirty=true;
}
void drawMaze(){
  title("Tilt maze",34);
  for(int y=0;y<9;y++)for(int x=0;x<7;x++){
    int px=15+x*15,py=65+y*15;char c=mazeMap[y][x];
    if(c=='#')ui.fillRoundRect(px,py,14,14,2,LINE);
    else if(c=='G')ui.fillRoundRect(px+2,py+2,11,11,2,GREEN);
    else if(c=='S')ui.drawRoundRect(px+3,py+3,9,9,2,MUTED);
  }
  ui.fillCircle(22+mazeX*15,72+mazeY*15,5,FG);
  if(mazeWon){ui.fillRoundRect(12,112,111,37,4,BG);ui.drawRoundRect(12,112,111,37,4,GREEN);text("YOU WIN!",43,120,GREEN);char t[24];snprintf(t,sizeof(t),"%lu sec",(unsigned long)(mazeResult/1000));text(t,48,133,FG);}
  text(!mazeSensor?"IMU unavailable":mazeWon?"A: PLAY AGAIN":"Tilt from flat",17,203,MUTED);
  footer("A: RESET B: BACK");
}
void drawReflex(){
  title("Reflex",34);
  uint32_t color=reflex==ReflexState::Go?GREEN:reflex==ReflexState::Early?RED:LINE;
  ui.fillRoundRect(12,66,111,99,8,color);
  const char* msg=reflex==ReflexState::Wait?"WAIT...":reflex==ReflexState::Go?"PRESS A!":reflex==ReflexState::Early?"TOO EARLY":reflex==ReflexState::Result?"RESULT":"READY";
  text(msg,67-(int)strlen(msg)*3,85,reflex==ReflexState::Go||reflex==ReflexState::Early?BG:FG);
  char t[20];
  if(reflex==ReflexState::Result){snprintf(t,sizeof(t),"%lu ms",(unsigned long)reflexResult);text(t,67-(int)strlen(t)*6,117,FG,2);}
  else if(reflex==ReflexState::Wait)text("Not yet",45,122,MUTED);
  else if(reflex==ReflexState::Idle)text("Tap A to start",25,122,FG);
  else if(reflex==ReflexState::Early)text("Try again",40,122,BG);
  if(reflexBest){snprintf(t,sizeof(t),"Best: %lu ms",(unsigned long)reflexBest);text(t,13,183,GREEN);}
  else text("Best: --",13,183,MUTED);
  footer("A: TAP B: BACK");
}
void drawDice(){
  title("Dice",34);ui.fillRoundRect(22,75,91,91,13,FG);
  auto pip=[](int x,int y){ui.fillCircle(x,y,5,BG);};
  if(diceValue%2)pip(67,120);
  if(diceValue>=2){pip(44,97);pip(90,143);}
  if(diceValue>=4){pip(90,97);pip(44,143);}
  if(diceValue==6){pip(44,120);pip(90,120);}
  text(diceRolling?"Rolling...":"Roll the dice",diceRolling?38:29,184,MUTED);
  footer("A: ROLL B: BACK");
}
void updateGames(){
  uint32_t now=millis();
  if(page==Page::Maze&&!mazeWon&&now-mazeTick>=125){
    mazeTick=now;float x,y,z;
    if(M5.Imu.getAccel(&x,&y,&z)){
      if(!mazeSensor){neutralX=x;neutralY=y;mazeSensor=true;dirty=true;return;}
      x-=neutralX;y-=neutralY;
      int dx=0,dy=0;
      if(fabsf(x)>fabsf(y)&&fabsf(x)>0.16f)dx=x>0?1:-1;
      else if(fabsf(y)>0.16f)dy=y>0?-1:1;
      int nx=mazeX+dx,ny=mazeY+dy;
      if((dx||dy)&&nx>=0&&nx<7&&ny>=0&&ny<9&&mazeMap[ny][nx]!='#'){
        mazeX=nx;mazeY=ny;activity();
        if(mazeMap[ny][nx]=='G'){mazeWon=true;mazeResult=now-mazeStart;}
      }
    }
  }
  if(page==Page::Reflex&&reflex==ReflexState::Wait&&(int32_t)(now-reflexDue)>=0){reflex=ReflexState::Go;reflexStart=now;activity();}
  if(page==Page::Dice&&diceRolling&&now-diceTick>=70){diceTick=now;diceValue=1+esp_random()%6;if(now-diceStart>=650)diceRolling=false;dirty=true;}
}
