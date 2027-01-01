#pragma once
#include "playback.hpp"
#include "raster.hpp"
namespace kotoba::port {
struct Axes {int xmin,xmax,ymin,ymax,slots;};
struct Screen {unsigned width,height,stride,bytes,bits,xoff,yoff,rotation;bool grayPacked;};
struct Event {int type,code,value;};
enum class Read {Record,Idle,Disconnected};
enum class Notice {IntoSS,ReadyToSuspend,WakeupFromSuspend,OutOfSS,ExitingSS,USB,Terminate};
enum class State {Off,Drawing,Foreground,Asleep,Closing,ReturnPending,Returned,Failed};
struct Input {
 virtual bool axes(Axes&)=0;
 virtual Read next(Event&)=0;
 virtual bool allReleased(int slots)=0;
 virtual ~Input()=default;
};
// Contract: foreground owner provides a verified panel, bounded completion wait,
// and single-writer durable commits. No Kindle implementation is registered.
struct Owner {
 virtual bool foreground()=0;
 virtual bool persist(Engine&)=0;
 virtual bool submit(const unsigned char*,unsigned,Region,unsigned)=0;
 virtual unsigned completed(unsigned marker,unsigned timeoutMs)=0; // 0 = unknown
 virtual bool releaseInput()=0;
 virtual bool releasePanel()=0;
 virtual bool stockVisible()=0;
 virtual ~Owner()=default;
};
class Candidate {
 Paper& p;Input& in;Owner& host;Raster& font;
 GrayPanel panel;TouchPort touch;Contact finger;Axes a{};Screen fb{};
 vector<unsigned char> surface;
 unsigned serial=0,pending=0;
 bool quit=false,attached=false;
 bool lost=false,needResync=true,closedSS=false,failed=false;
 bool dbClosed=false,inputClosed=false,panelClosed=false;
 State state=State::Off;
 void block(){finger.cancel(touch);needResync=true;}
 bool fail(){block();state=State::Failed;failed=true;return false;}
 bool present(bool full){
  if(pending||!host.foreground())return fail();
  block();state=State::Drawing;
  p.render();
  for(auto&i:p.items)if(i.cmd=="quit")i.text="退出余白";
  auto r=panel.submit(font.paint(p),full);
  if(r.area()){
   if(!yb::copyGray(panel.last.data(),panel.last.size(),surface.data(),surface.size(),fb.stride,
      {unsigned(r.x),unsigned(r.y),unsigned(r.w),unsigned(r.h)})||serial==UINT32_MAX)return fail();
   pending=++serial;
   if(!host.submit(surface.data(),fb.stride,r,pending))return fail();
   if(host.completed(pending,1500)!=pending)return fail();
   pending=0;
  }
  if(!host.foreground())return fail();
  state=State::Foreground;
  return true;
 }
 // Discard events already queued across presentation or power transitions.
 // After SYN_DROPPED consume through the next SYN_REPORT before any ioctl.
 bool neutral(){
  for(int i=0;i<256;i++){
   Event ev{};auto rc=in.next(ev);
   if(rc==Read::Disconnected)return fail();
   if(rc==Read::Idle){
    if(!lost&&in.allReleased(a.slots)){
     finger.neutral(touch);needResync=false;
    }
    return true;
   }
   if(!ev.type&&ev.code==3)lost=true;
   if(!ev.type&&ev.code==0)lost=false;
  }
  return true;
 }
public:
 Candidate(Paper&ui,Input&source,Owner&owner,Raster&f):p(ui),in(source),host(owner),font(f){}
 Candidate(const Candidate&)=delete;
 ~Candidate(){if(attached)p.platform.action={};}
 State status()const{return state;}
 bool start(Screen s,int confirmedOrientation=-1,bool verified=false)try{
  if(state!=State::Off||!verified||confirmedOrientation<0||confirmedOrientation>7)return false;
  if(!s.grayPacked||s.width!=600||s.height!=800||s.bits!=8||s.xoff||s.yoff||s.rotation||
     s.stride<600||s.stride>4096||s.bytes/800<s.stride)return false;
  if(!host.foreground()||!in.axes(a)||a.slots<1||a.slots>16)return false;
  finger.configure(a.xmin,a.xmax,a.ymin,a.ymax,confirmedOrientation);
  if(p.platform.action)return false;
  p.platform.action=[this](string c){if(c=="quit")quit=true;else throw runtime_error("host action unavailable");};
  attached=true;fb=s;surface.assign(fb.stride*800,0xa5);
  return present(true);
 }catch(...){return fail();}
 bool pump(long long ms)try{
  if(state!=State::Foreground)return false;
  if(!host.foreground()||ms<0||ms>=10000000000000LL)return fail();
  if(needResync)return neutral();
  for(int i=0;i<128;i++){
   Event ev{};auto rc=in.next(ev);
   if(rc==Read::Idle)return true;
   if(rc==Read::Disconnected)return fail();
   if(ev.type==0&&ev.code==3){lost=true;block();return true;}
   if(ev.type==1||ev.type==4)continue; // no key or MSC actions
   if(ev.type==3&&ev.code!=47&&ev.code!=53&&ev.code!=54&&ev.code!=57)continue;
   auto before=sqlite3_total_changes64(p.e.db);
   if(finger.event(touch,p,ev.type,ev.code,ev.value,ms)){
    if(sqlite3_total_changes64(p.e.db)!=before&&!host.persist(p.e))return fail();
    if(quit)return close();
    return present(false);
   }
   if(finger.blocked){block();return true;}
  }
  return true;
 }catch(...){return fail();}
 bool power(Notice n)try{
  if(n==Notice::USB||n==Notice::Terminate)return close();
  if(state!=State::Foreground&&state!=State::Asleep)return false;
  block();
  if(n==Notice::IntoSS||n==Notice::ReadyToSuspend){
   closedSS=false;
   if(state==State::Asleep)return true;
   state=State::Asleep; // stock owns sleep screen; never draw over it
   return true;
  }
  if(n==Notice::ExitingSS&&state==State::Asleep)closedSS=true;
  return true;
 }catch(...){return fail();}
 bool regain()try{
  if(state!=State::Asleep||!closedSS||!host.foreground())return false;
  closedSS=false;
  if(!p.e.timeOK(p.e.now())||((p.page==Front||p.page==Answer||p.page==Details)&&p.preview.empty()&&!p.e.current(p.id,p.token)))
   p.go("home");
  return present(true);
 }catch(...){return fail();}
 bool close()try{
  if(state==State::Off||state==State::Returned)return false;
  if(state==State::ReturnPending)return true;
  block();state=State::Closing;
  if(!dbClosed){dbClosed=p.e.closeForExit();if(!dbClosed)return false;}
  if(!inputClosed){inputClosed=host.releaseInput();if(!inputClosed)return false;}
  if(pending){if(host.completed(pending,1500)!=pending)return false;pending=0;}
  if(!panelClosed){panelClosed=host.releasePanel();if(!panelClosed)return false;}
  state=failed?State::Failed:State::ReturnPending;
  return !failed;
 }catch(...){return fail();}
 bool confirm(){
  if(state!=State::ReturnPending||!host.stockVisible())return false;
  state=State::Returned;return true;
 }
};
}
