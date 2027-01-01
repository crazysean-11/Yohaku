#pragma once
#include "ink.hpp"
#include "entry_gate.hpp"
#include <sstream>
namespace kotoba {
// Decoded Linux Type B triples only. No input_event struct ABI or device paths.
// Filter to SLOT/TRACKING_ID/POSITION_X/Y/SYN_REPORT/SYN_DROPPED upstream.
struct Contact {
 int loX=0,hiX=0,loY=0,hiY=0,orientation=0;
 int x=-1,y=-1,tracking=-1;
 bool blocked=true,lift=false;
 void configure(int a,int b,int c,int d,int flags){
  need(a<b&&c<d&&flags>=0&&flags<8,"axis profile");
  loX=a;hiX=b;loY=c;hiY=d;orientation=flags;
 }
 static int norm(int v,int lo,int hi,int extent){
  if(v<lo||v>hi||hi<=lo)return -1;
  long long span=(long long)hi-lo;
  return int((((long long)v-lo)*(extent-1)+span/2)/span);
 }
 void cancel(TouchPort&t){
  t.cancel();blocked=true;lift=false;tracking=x=y=-1;
 }
 // Caller certifies ALL slots up after a full input resync. Never infer it from a release.
 void neutral(TouchPort&t){cancel(t);blocked=false;}
 bool event(TouchPort&t,Paper&p,int type,int code,int value,long long ms){
  if(blocked)return false;
  auto drop=[&](){cancel(t);return false;};
  if(type==3){
   if(code==47){if(value!=0)return drop();return false;}
   if(lift)return drop();
   if(code==57){
    if(value==-1&&tracking>=0)lift=true;
    else if(value>=0&&tracking<0){tracking=value;x=y=-1;}
    else return drop();
   }else if(tracking>=0&&(code==53||code==54)){
    bool rawX=code==53,horizontal=rawX!=bool(orientation&1);
    int extent=horizontal?600:800;
    int v=norm(value,rawX?loX:loY,rawX?hiX:hiY,extent);
    if(v<0)return drop();
    if(orientation&(horizontal?2:4))v=extent-1-v;
    (horizontal?x:y)=v;
   }else return drop();
   return false;
  }
  if(type!=0||code!=0||value!=0)return drop(); // includes SYN_DROPPED
  if(tracking<0)return false;
  if(x<0||y<0)return drop();
  if(t.held&&(abs(t.x-x)>20||abs(t.y-y)>20))return drop();
  if(!lift){if(!t.held)t.down(p,x,y);return false;}
  if(!t.held)return drop();
  tracking=-1;lift=false;t.up(p,x,y,ms);x=y=-1;return true;
 }
};
// Synthetic gray8 staging. No mmap, ioctl or assumption about a real panel.
struct Playback {
 Contact finger;
 bool suspended=false,force=true,closedSS=false;
 int stride=0;
 vector<unsigned char> pixels;
 void profile(const string&line){
  istringstream in(line);string key,extra;int a,b,c,d,flags;
  need(bool(in>>key>>a>>b>>c>>d>>flags>>stride)&&key=="B8"&&!(in>>extra)&&stride>=600&&stride<=4096,"unverified format");
  finger.configure(a,b,c,d,flags);
  pixels.assign(stride*800,0xa5);
 }
 void stage(const GrayPanel&g,Region r){
  force=false;
  if(!r.area())return;
  need(yb::copyGray(g.last.data(),g.last.size(),pixels.data(),pixels.size(),stride,
       {unsigned(r.x),unsigned(r.y),unsigned(r.w),unsigned(r.h)}),"unsafe frame");
 }
 enum Next{Wait,Render,Close};
 Next process(const string&line,Paper&p,TouchPort&t,unsigned seq,long long&prev){
  istringstream in(line);string key,extra;unsigned ticket;long long ms;
  need(bool(in>>ticket>>ms>>key)&&ticket==seq&&ms>=0&&ms>prev&&ms<10000000000000LL,"stale input");
  prev=ms;
  if(key=="ev"){
   int type,code,value;
   need(bool(in>>type>>code>>value)&&!(in>>extra),"bad triple");
   if(!suspended&&finger.event(t,p,type,code,value,ms))return Render;
   return Wait;
  }
  need(!(in>>extra),"bad control");
  if(key=="exit"||key=="usb"){finger.cancel(t);return Close;}
  if(key=="neutral"){if(!suspended)finger.neutral(t);return Wait;}
  finger.cancel(t);
  if(key=="IntoSS"||key=="ReadyToSuspend"){
   closedSS=false;if(suspended)return Wait;
   suspended=true;t.power(p,PowerEvent::Sleep);force=true;return Render;
  }
  if(key=="WakeupFromSuspend")return Wait; // not proof of foreground ownership
  if(key=="OutOfSS")return Wait;
  if(key=="ExitingSS"){closedSS=suspended;return Wait;}
  if(key=="foreground"){
   if(!closedSS)return Wait;
   closedSS=false;
   if(!suspended)return Wait;
   suspended=false;t.power(p,PowerEvent::Wake);force=true;return Render;
  }
  throw runtime_error("unsupported event");
 }
};
}
