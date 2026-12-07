// Tilt Maze: randomized depth-first carving and continuous collision physics.
constexpr int MazeCols=7,MazeRows=9,MazeCell=15,MazeLeft=15,MazeTop=65;
constexpr float BallRadius=4.0f;
char mazeMap[MazeRows][MazeCols];
struct TiltVec { float x,y,z; };
TiltVec vsub(TiltVec a,TiltVec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
TiltVec vmul(TiltVec a,float s){return {a.x*s,a.y*s,a.z*s};}
float vdot(TiltVec a,TiltVec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
float vlen(TiltVec a){return sqrtf(vdot(a,a));}
TiltVec mazeSample{},mazeNeutral{},mazeRight{},mazeDown{};
bool mazeSampleReady=false,mazeCalibrated=false,mazeWon=false;
bool mazeCalError=false;
int mazeCalStep=0;
float ballX=22.5f,ballY=22.5f,velX=0,velY=0,tiltX=0,tiltY=0;
uint32_t mazeTick=0,mazeStart=0,mazeResult=0,mazeSampleAt=0,mazeFrame=0;

void generateMaze(){
  memset(mazeMap,'#',sizeof(mazeMap));
  struct Cell {int x,y;};
  Cell stack[12];int depth=1;
  stack[0]={1,1};mazeMap[1][1]=' ';
  const int dx[]={2,-2,0,0},dy[]={0,0,2,-2};
  while(depth){
    Cell p=stack[depth-1];int choices[4],count=0;
    for(int i=0;i<4;i++){
      int x=p.x+dx[i],y=p.y+dy[i];
      if(x>0&&x<MazeCols-1&&y>0&&y<MazeRows-1&&mazeMap[y][x]=='#')choices[count++]=i;
    }
    if(!count){--depth;continue;}
    int i=choices[esp_random()%count],x=p.x+dx[i],y=p.y+dy[i];
    mazeMap[p.y+dy[i]/2][p.x+dx[i]/2]=' ';
    mazeMap[y][x]=' ';stack[depth++]={x,y};
  }
  mazeMap[1][1]='S';mazeMap[MazeRows-2][MazeCols-2]='G';
}
void resetMaze(){
  generateMaze();ballX=ballY=1.5f*MazeCell;velX=velY=0;
  tiltX=tiltY=0;mazeWon=false;mazeStart=mazeTick=millis();dirty=true;
}
void beginMaze(){
  mazeSampleReady=false;mazeSampleAt=0;mazeFrame=0;
  if(!mazeCalibrated){mazeCalStep=0;mazeCalError=false;}
  resetMaze();
}
void recalibrateMaze(){
  mazeCalibrated=false;mazeCalStep=0;mazeCalError=false;
  mazeSampleReady=false;mazeSampleAt=0;velX=velY=0;dirty=true;
}
bool mazeFresh(){return mazeSampleReady&&millis()-mazeSampleAt<500;}
void captureTilt(){
  if(!mazeFresh()){mazeCalError=true;dirty=true;return;}
  if(mazeCalStep==0){
    if(vlen(mazeSample)<0.7f||vlen(mazeSample)>1.3f){mazeCalError=true;dirty=true;return;}
    mazeNeutral=mazeSample;mazeCalStep=1;mazeCalError=false;
  }else if(mazeCalStep==1){
    TiltVec r=vsub(mazeSample,mazeNeutral);
    float n=vlen(r);if(n<0.22f){mazeCalError=true;dirty=true;return;}
    mazeRight=vmul(r,1.0f/n);mazeCalStep=2;mazeCalError=false;
  }else{
    TiltVec d=vsub(mazeSample,mazeNeutral);
    float n=vlen(d);
    if(n<0.22f||fabsf(vdot(mazeRight,d)/n)>0.55f){mazeCalError=true;dirty=true;return;}
    d=vsub(d,vmul(mazeRight,vdot(mazeRight,d)));n=vlen(d);
    mazeDown=vmul(d,1.0f/n);mazeCalibrated=true;mazeCalError=false;resetMaze();
  }
  dirty=true;
}
bool hitsWall(float x,float y){
  // Circle against nearby wall rectangles; bounds count as solid.
  if(x-BallRadius<0||y-BallRadius<0||x+BallRadius>=MazeCols*MazeCell||y+BallRadius>=MazeRows*MazeCell)return true;
  int x0=(int)((x-BallRadius)/MazeCell),x1=(int)((x+BallRadius)/MazeCell);
  int y0=(int)((y-BallRadius)/MazeCell),y1=(int)((y+BallRadius)/MazeCell);
  for(int cy=y0;cy<=y1;cy++)for(int cx=x0;cx<=x1;cx++){
    if(mazeMap[cy][cx]!='#')continue;
    float px=fmaxf(cx*MazeCell,fminf(x,(cx+1)*MazeCell));
    float py=fmaxf(cy*MazeCell,fminf(y,(cy+1)*MazeCell));
    float dx=x-px,dy=y-py;
    if(dx*dx+dy*dy<BallRadius*BallRadius)return true;
  }
  return false;
}
float deadZone(float x){return fabsf(x)<0.055f?0:x-copysignf(0.055f,x);}
void tickMaze(){
  uint32_t now=millis();
  if(M5.Imu.update() & m5::IMU_Class::sensor_mask_accel){
    const auto& data=M5.Imu.getImuData();
    TiltVec a={data.accel.x,data.accel.y,data.accel.z};
    if(isfinite(a.x)&&isfinite(a.y)&&isfinite(a.z)){
      if(!mazeSampleReady)mazeSample=a;
      else{mazeSample.x+=0.35f*(a.x-mazeSample.x);mazeSample.y+=0.35f*(a.y-mazeSample.y);mazeSample.z+=0.35f*(a.z-mazeSample.z);}
      mazeSampleReady=true;mazeSampleAt=now;
    }
  }
  float dt=fminf((now-mazeTick)*0.001f,0.025f);mazeTick=now;
  if(mazeCalibrated&&!mazeWon&&mazeFresh()){
    TiltVec d=vsub(mazeSample,mazeNeutral);
    tiltX=deadZone(vdot(d,mazeRight));tiltY=deadZone(vdot(d,mazeDown));
    velX=fmaxf(-85,fminf(85,(velX+tiltX*620*dt)*expf(-3.4f*dt)));
    velY=fmaxf(-85,fminf(85,(velY+tiltY*620*dt)*expf(-3.4f*dt)));
    float nx=ballX+velX*dt,ny=ballY+velY*dt;
    if(!hitsWall(nx,ballY))ballX=nx;else velX=0;
    if(!hitsWall(ballX,ny))ballY=ny;else velY=0;
    int cx=(int)(ballX/MazeCell),cy=(int)(ballY/MazeCell);
    if(mazeMap[cy][cx]=='G'){mazeWon=true;mazeResult=now-mazeStart;velX=velY=0;}
    if(fabsf(tiltX)>0.025f||fabsf(tiltY)>0.025f)activity();
  }else{velX=velY=0;}
  if(now-mazeFrame>=33){mazeFrame=now;dirty=true;}
}
void drawMaze(){
  title("Tilt maze",34);
  if(!mazeCalibrated){
    char step[16];snprintf(step,sizeof(step),"CALIBRATE %d/3",mazeCalStep+1);text(step,10,61,GREEN);
    const char* lines[]={"Lay screen up","Right edge down","Bottom edge down"};
    text(lines[mazeCalStep],10,89,FG);text("Hold still",10,109,MUTED);
    ui.drawRoundRect(42,125,51,43,5,LINE);
    ui.drawFastHLine(46,146,43,LINE);ui.drawFastVLine(67,129,35,LINE);
    int px=67+(mazeCalStep==1?15:0),py=146+(mazeCalStep==2?13:0);
    ui.fillCircle(px,py,4,GREEN);
    text(!M5.Imu.isEnabled()?"IMU not found":!mazeFresh()?"No IMU data":mazeCalError?"Tilt more / retry":"Ready - press A",10,188,mazeFresh()&&!mazeCalError?GREEN:RED);
    footer("A: SAVE B: BACK");return;
  }
  for(int y=0;y<MazeRows;y++)for(int x=0;x<MazeCols;x++){
    int px=MazeLeft+x*MazeCell,py=MazeTop+y*MazeCell;char c=mazeMap[y][x];
    if(c=='#')ui.fillRoundRect(px,py,MazeCell,MazeCell,2,LINE);
    else if(c=='G')ui.fillRoundRect(px+2,py+2,11,11,2,GREEN);
    else if(c=='S')ui.drawRoundRect(px+3,py+3,9,9,2,MUTED);
  }
  ui.fillCircle(MazeLeft+(int)ballX,MazeTop+(int)ballY,4,FG);
  if(mazeWon){ui.fillRoundRect(12,112,111,37,4,BG);ui.drawRoundRect(12,112,111,37,4,GREEN);text("YOU WIN!",43,120,GREEN);char t[24];snprintf(t,sizeof(t),"%lu sec",(unsigned long)(mazeResult/1000));text(t,48,133,FG);}
  if(!mazeFresh())text("No IMU data",10,203,RED);
  else if(mazeWon)text("A: NEW MAZE",10,203,GREEN);
  else{char t[24];snprintf(t,sizeof(t),"X:%+.1f Y:%+.1f",tiltX,tiltY);text(t,10,203,MUTED);}
  footer("A: NEW B: BACK");
}
