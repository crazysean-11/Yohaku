#pragma once
#include "paper.hpp"
namespace kotoba {
enum class Face {Japanese, JapaneseTitle, Chinese, ChineseBold};
inline Face face(const Item&i,int pt){
 if(i.jp)return pt>=40?Face::JapaneseTitle:Face::Japanese;
 return (!i.cmd.empty()||pt>=28)?Face::ChineseBold:Face::Chinese;
}
struct Region{
 int x=0,y=0,w=0,h=0;
 int area()const{return w*h;}
};
struct GrayPanel {
 static constexpr int W=600,H=800;
 using Pixels=vector<unsigned char>;
 Pixels last;
 unsigned partial=0;
 // Single changed bounding box. Promote large updates and every ninth change to full.
 Region submit(Pixels pixels,bool force=false){
  need(pixels.size()==W*H,"帧尺寸错误");
  int l=W,t=H,r=-1,b=-1;
  for(int i=0;i<W*H;i++){
   pixels[i]=((pixels[i]+8)/17)*17;
   if(!last.empty()&&last[i]==pixels[i])continue;
   l=min(l,i%W);r=max(r,i%W);t=min(t,i/W);b=max(b,i/W);
  }
  Region box{};
  if(r>=0)box={l,t,r-l+1,b-t+1};
  if(force||last.empty()||(box.area()&&(partial>=8||box.area()>W*H*3/4))){
   box={0,0,W,H};partial=0;
  }else if(box.area())partial++;
  last=std::move(pixels);
  return box;
 }
};
enum class PowerEvent {Sleep,Wake};
struct TouchPort {
 int x=0,y=0;bool held=false;Page origin=Home;
 void down(const Paper&p,int px,int py){
  held=px>=0&&py>=0&&px<600&&py<800;x=px;y=py;origin=p.page;
 }
 void cancel(){held=false;}
 void up(Paper&p,int px,int py,long long ms){
  if(!held)return;
  cancel();
  if(origin!=p.page||px<0||py<0||px>=600||py>=800||abs(px-x)>20||abs(py-y)>20)return;
  for(auto&v:p.items)if(!v.cmd.empty()&&x>=v.x&&y>=v.y&&x<v.x+v.w&&y<v.y+v.h){
   if(px>=v.x&&py>=v.y&&px<v.x+v.w&&py<v.y+v.h)p.tap(px,py,ms);
   return;
  }
 }
 void power(Paper&p,PowerEvent event){
  cancel();
  if(event==PowerEvent::Sleep&&p.page!=Standby){
   p.prior=p.page;p.nap.clear();
   if(p.e.timeOK(p.e.now()))p.nap=p.e.sleepCard();
   p.page=Standby;
  }else if(event==PowerEvent::Wake&&p.page==Standby)p.go("wake");
  p.render();
 }
};
}
