#include <Arduino.h>
#include <M5Unified.h>
#include <M5GFX.h>
#include <Preferences.h>
#include <WiFi.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <esp_system.h>

// EMIR OS v0.2 -- portrait UI and offline games for M5StickC Plus2.
namespace {
constexpr int W=135,H=240;
constexpr uint32_t BG=0x080808, FG=0xEEEEEE, MUTED=0x999999,
  LINE=0x303030, CARD=0x191919, GREEN=0xB5EF8C, RED=0xFF625C;
M5Canvas ui(&M5.Display);
Preferences prefs;
enum class Page { Home, Menu, Settings, Games, Maze, Reflex, Dice, Tools, Timer, Info };
Page page=Page::Home;
int menu=0, setting=0, tool=0, brightness=70, timeoutIndex=1;
const int timeouts[]={15,30,60,0};
bool off=false, dimmed=false, dirty=true, timerRunning=false;
uint32_t lastInput=0,lastFrame=0,timerStart=0,timerElapsed=0;

void text(const char* s,int x,int y,uint32_t color=FG,int size=1){
  ui.setFont(&fonts::Font0); ui.setTextSize(size); ui.setTextColor(color);
  ui.drawString(s,x,y);
}
void title(const char* s,int y){text(s,10,y,FG,2);}
void footer(const char* s){ui.drawFastHLine(10,213,115,LINE);text(s,10,223,MUTED);}
void chevron(int x,int y,uint32_t c){ui.drawLine(x,y-3,x+3,y,c);ui.drawLine(x+3,y,x,y+3,c);}
void status(){
  text("EMIR OS",10,10,MUTED);
  // Wi-Fi status is real, not a simulated connection.
  bool online=WiFi.status()==WL_CONNECTED;
  uint32_t c=online?GREEN:MUTED;
  ui.drawLine(76,12,81,8,c);ui.drawLine(81,8,86,12,c);
  ui.drawLine(79,14,81,12,c);ui.drawLine(81,12,83,14,c);ui.fillCircle(81,16,1,c);
  if(!online)ui.drawLine(75,8,87,18,MUTED);
  int bat=M5.Power.getBatteryLevel();
  ui.drawRoundRect(94,9,17,9,2,MUTED);ui.fillRect(112,12,2,3,MUTED);
  if(bat>=0){ui.fillRect(96,11,constrain(bat,0,100)*13/100,5,GREEN);}
  char b[5]; if(bat>=0)snprintf(b,sizeof(b),"%d",constrain(bat,0,100));else snprintf(b,sizeof(b),"--");
  text(b,116,10,MUTED);
}
void item(const char* label,int y,bool active,const char* value=nullptr){
  ui.fillRoundRect(8,y,119,34,4,active?FG:CARD);
  uint32_t c=active?BG:FG; text(label,16,y+13,c);
  if(value){ui.setFont(&fonts::Font0);ui.setTextSize(1);text(value,119-ui.textWidth(value),y+13,c);}
  else chevron(116,y+17,c);
}
void home(){
  auto dt=M5.Rtc.getDateTime();
  const char* months[]={"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"};
  const char* days[]={"SUN","MON","TUE","WED","THU","FRI","SAT"};
  char date[24]="SET CLOCK", clock[8]="--:--";
  if(dt.date.year>=2020&&dt.date.month>=1&&dt.date.month<=12&&dt.date.weekDay>=0&&dt.date.weekDay<=6&&dt.date.date>=1&&dt.date.date<=31&&dt.time.hours>=0&&dt.time.hours<24&&dt.time.minutes>=0&&dt.time.minutes<60){
    snprintf(date,sizeof(date),"%s, %s %02d",days[dt.date.weekDay],months[dt.date.month-1],dt.date.date);
    snprintf(clock,sizeof(clock),"%02d:%02d",dt.time.hours,dt.time.minutes);
  }
  text(date,10,76,FG);
  ui.setFont(&fonts::FreeSansBold24pt7b);ui.setTextSize(1);ui.setTextColor(FG);
  if(ui.textWidth(clock)>115)ui.setTextSize(0.85f);
  ui.drawString(clock,8,90);
  bool online=WiFi.status()==WL_CONNECTED;
  ui.fillCircle(13,146,3,online?GREEN:MUTED);text(online?"Connected":"Offline",22,142,MUTED);
  footer("SYSTEM READY   >");
}
#include "games.hpp"
void render(){
  ui.fillSprite(BG);status();
  switch(page){
    case Page::Home:home();break;
    case Page::Menu:{title("Menu",34);const char* names[]={"Games","Tools","Settings","Sleep"};for(int i=0;i<4;i++)item(names[i],61+i*37,menu==i);footer("B: NEXT A: OPEN");break;}
    case Page::Settings:{
      title("Settings",34);char val[8];snprintf(val,sizeof(val),"%d%%",brightness);item("Brightness",62,setting==0,val);
      ui.fillRoundRect(15,101,105,5,2,LINE);ui.fillRoundRect(15,101,105*brightness/100,5,2,GREEN);
      item("Wi-Fi",116,setting==1,"OFF");char t[8];if(timeouts[timeoutIndex])snprintf(t,sizeof(t),"%ds",timeouts[timeoutIndex]);else snprintf(t,sizeof(t),"OFF");
      item("Auto sleep",153,setting==2,t);footer("B: NEXT A: EDIT");break;}
    case Page::Games:title("Games",34);item("Tilt maze",61,game==0);item("Reflex",98,game==1);item("Dice",135,game==2);footer("B: NEXT A: OPEN");break;
    case Page::Maze:drawMaze();break;
    case Page::Reflex:drawReflex();break;
    case Page::Dice:drawDice();break;
    case Page::Tools:title("Tools",34);item("Timer",65,tool==0);item("Device info",105,tool==1);footer("B: NEXT A: OPEN");break;
    case Page::Timer:{title("Timer",34);uint32_t sec=(timerElapsed+(timerRunning?millis()-timerStart:0))/1000;char t[16];snprintf(t,sizeof(t),"%02lu:%02lu",(unsigned long)(sec/60),(unsigned long)(sec%60));ui.setFont(&fonts::FreeSansBold18pt7b);ui.setTextSize(1);ui.setTextColor(FG);ui.drawString(t,10,85);text(timerRunning?"RUNNING":"PAUSED",10,135,timerRunning?GREEN:MUTED);item(timerRunning?"Pause":"Start",166,true);footer("B: RESET A: RUN");break;}
    case Page::Info:{title("Device",34);text("M5StickC Plus2",10,72);text("135 x 240 TFT",10,94,MUTED);text("EMIR OS v0.2",10,116);text("Wi-Fi: disabled",10,138,MUTED);footer("A / B: BACK");break;}
  }
  ui.pushSprite(0,0);dirty=false;lastFrame=millis();
}
void applyBrightness(){M5.Display.setBrightness((uint8_t)(brightness*255/100));}
void wake(){M5.Display.wakeup();applyBrightness();off=false;dimmed=false;lastInput=millis();dirty=true;}
void screenOff(){if(page==Page::Reflex)reflex=ReflexState::Idle;diceRolling=false;M5.Display.setBrightness(0);M5.Display.sleep();off=true;dimmed=false;}
void activity(){lastInput=millis();if(dimmed){applyBrightness();dimmed=false;}dirty=true;}
void goBack(){switch(page){case Page::Home:screenOff();return;case Page::Menu:page=Page::Home;break;case Page::Timer:case Page::Info:page=Page::Tools;break;case Page::Maze:case Page::Reflex:case Page::Dice:page=Page::Games;reflex=ReflexState::Idle;diceRolling=false;break;default:page=Page::Menu;break;}}
void a(){switch(page){
  case Page::Home:page=Page::Menu;break;
  case Page::Menu:if(menu==3){screenOff();return;}page=(menu==0?Page::Games:menu==1?Page::Tools:Page::Settings);break;
  case Page::Settings:if(setting==0){brightness=brightness>=100?10:brightness+10;prefs.putInt("bright",brightness);applyBrightness();}else if(setting==2){timeoutIndex=(timeoutIndex+1)%4;prefs.putInt("timeout",timeoutIndex);}break;
  case Page::Games:
    if(game==0){page=Page::Maze;beginMaze();}
    else if(game==1){page=Page::Reflex;reflex=ReflexState::Idle;}
    else{page=Page::Dice;diceValue=1;diceRolling=false;}break;
  case Page::Maze:if(mazeCalibrated)resetMaze();else captureTilt();break;
  case Page::Reflex:break;
  case Page::Dice:rollDice();break;
  case Page::Tools:page=tool==0?Page::Timer:Page::Info;break;
  case Page::Timer:if(timerRunning){timerElapsed+=millis()-timerStart;timerRunning=false;}else{timerStart=millis();timerRunning=true;}break;
  case Page::Info:page=Page::Tools;break;
}}
void b(){switch(page){case Page::Home:screenOff();break;case Page::Menu:menu=(menu+1)%4;break;case Page::Settings:setting=(setting+1)%3;break;case Page::Games:game=(game+1)%3;break;case Page::Tools:tool=(tool+1)%2;break;case Page::Timer:timerRunning=false;timerElapsed=0;break;default:goBack();break;}}
// Use release events for short actions; hold B ~0.8s for Back.
bool bHeld=false,ignoreA=false,ignoreB=false;uint32_t bDown=0,aDown=0;
void keys(){
  if(off){if(M5.BtnA.wasPressed()||M5.BtnB.wasPressed()){ignoreA=M5.BtnA.isPressed();ignoreB=M5.BtnB.isPressed();wake();}return;}
  if(M5.BtnA.wasPressed()||M5.BtnB.wasPressed())activity();
  if(M5.BtnA.wasPressed())aDown=millis();
  if(M5.BtnA.wasPressed()&&!ignoreA&&page==Page::Reflex){reflexPress();ignoreA=true;}
  if(M5.BtnB.wasPressed()){bDown=millis();bHeld=false;}
  if(!ignoreB&&M5.BtnB.isPressed()&&!bHeld&&millis()-bDown>=800){bHeld=true;activity();goBack();}
  if(M5.BtnA.wasReleased()){if(!ignoreA){activity();if(page==Page::Maze&&millis()-aDown>=800)recalibrateMaze();else a();}ignoreA=false;}
  if(M5.BtnB.wasReleased()){if(!ignoreB&&!bHeld){activity();b();}ignoreB=false;bHeld=false;}
}
// Set local RTC from serial: TIME 2026-12-07 17:04:00
void serialClock(){
  static String line;
  while(Serial.available()){
    char c=Serial.read();if(c=='\r')continue;
    if(c=='\n'){
      int y,mo,d,h,m,s; if(sscanf(line.c_str(),"TIME %d-%d-%d %d:%d:%d",&y,&mo,&d,&h,&m,&s)==6&&y>=2020&&y<=2099&&mo>=1&&mo<=12&&d>=1&&d<=31&&h>=0&&h<24&&m>=0&&m<60&&s>=0&&s<60){
        struct tm t={};t.tm_year=y-1900;t.tm_mon=mo-1;t.tm_mday=d;t.tm_hour=h;t.tm_min=m;t.tm_sec=s;mktime(&t);
        m5::rtc_datetime_t dt(t);M5.Rtc.setDateTime(dt);dirty=true;Serial.println("RTC updated (local time)");
      }else Serial.println("Use TIME YYYY-MM-DD HH:MM:SS");line="";
    }else if(line.length()<80)line+=c;
  }
}
}
void setup(){
  auto cfg=M5.config();cfg.internal_imu=true;M5.begin(cfg);Serial.begin(115200);WiFi.mode(WIFI_OFF);
  M5.Display.setRotation(0);if(M5.Display.width()!=W)M5.Display.setRotation(1);
  prefs.begin("emir-os",false);brightness=constrain(prefs.getInt("bright",70),10,100);timeoutIndex=constrain(prefs.getInt("timeout",1),0,3);
  reflexBest=prefs.getUInt("reflexBest",0);
  ui.setColorDepth(16);ui.createSprite(W,H);applyBrightness();lastInput=millis();render();
}
void loop(){
  M5.update();keys();serialClock();
  if(!off){updateGames();uint32_t idle=millis()-lastInput;int timeout=timeouts[timeoutIndex];
    if(timeout&&idle>=(uint32_t)timeout*1000)screenOff();
    else if(timeout&&idle>=10000&&!dimmed){M5.Display.setBrightness((uint8_t)(brightness*255/300));dimmed=true;}
    if(!off&&(dirty||millis()-lastFrame>=1000))render();
  }
  delay(off?25:10);
}
