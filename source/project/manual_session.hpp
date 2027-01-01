#pragma once
#include "entry_gate.hpp"
#include "ink.hpp"
namespace kotoba {
// One foreground owner on one thread. The caller must drain queued callbacks before release.
// No real Kindle backend. Only the test host supplies an Engine factory and a display surface.
class ManualSession {
 yb::Gate gate;
 unique_ptr<Engine> engine;
 unique_ptr<Paper> ui;
 TouchPort touches;
public:
 bool start(yb::Host h,yb::Volume v,bool manual,bool launcher,bool stock,bool rescue,bool usb,
            function<unique_ptr<Engine>()> factory){
  if(gate.request(h,v,manual,launcher,stock,rescue,usb)!=yb::Decision::EnterFixture)return false;
  try{
   engine=factory();need(bool(engine),"无法建立会话");
   ui=make_unique<Paper>(*engine);ui->render();
  }catch(...){gate.stop();throw;}
  return true;
 }
 bool event(int x,int y,bool down,long long ms){
  if(!gate.input()||!ui)return false;
  if(down)touches.down(*ui,x,y);
  else{touches.up(*ui,x,y,ms);ui->render();}
  return true;
 }
 bool copyRegion(const GrayPanel&panel,Region r,unsigned char*output,unsigned capacity,unsigned pitch){
  if(!gate.input()||panel.last.size()!=480000||r.x<0||r.y<0||r.w<=0||r.h<=0)return false;
  return yb::copyGray(panel.last.data(),480000,output,capacity,pitch,
     {unsigned(r.x),unsigned(r.y),unsigned(r.w),unsigned(r.h)});
 }
 // Explicit user exit or a simulated pre-export notice. Never claims USB ownership.
 yb::Decision drain(bool inputReleased,bool displayReleased){
  if(gate.stop()!=yb::Decision::Drain)return yb::Decision::Refuse;
  touches.cancel();ui.reset();
  bool closed=!engine||engine->closeForExit();
  if(closed)engine.reset();
  return gate.closed(closed,inputReleased,displayReleased);
 }
 yb::Decision confirmReturn(bool visible){return gate.acknowledge(visible);}
};
}
