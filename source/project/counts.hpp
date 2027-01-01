#pragma once
#include "core.hpp"
namespace kotoba {
struct CountPad {
 string value[2];
 int active=0;
 bool replace[2]={true,true};
 void open(Engine&e){
  value[0]=e.get("new");value[1]=e.get("group");
  active=0;replace[0]=replace[1]=true;
 }
 int invalid()const{
  if(value[0].empty()||num(value[0])>999)return 0;
  if(value[1].empty()||num(value[1])<1||num(value[1])>100)return 1;
  return -1;
 }
 string hint()const{
  if(invalid()==0)return "每日新词数请输入 0–999";
  if(invalid()==1)return "每组词数请输入 1–100";
  return replace[active]?"输入数字替换原值，退格逐位删除":"每日设为 0 时只安排复习";
 }
 bool press(const string&key,Engine&e){
  if(key=="save"){
   int bad=invalid();
   if(bad>=0){active=bad;return false;}
   e.configure(num(e.get("mask")),e.get("custom"),num(value[0]),num(value[1]),e.get("reverse")=="1",e.get("gaps"));
   return true;
  }
  if(key=="cancel")return true;
  if(key=="daily"||key=="group"){active=key=="group";return false;}
  auto &s=value[active];
  if(key=="clear")s.clear();
  else if(key=="back"){if(!s.empty())s.pop_back();}
  else if(key.size()==1&&key[0]>='0'&&key[0]<='9'){
   if(replace[active]||s=="0")s.clear();
   // Show an out-of-range fourth digit instead of accepting a truncated value.
   if(s.size()<4)s+=key;
  }else return false;
  replace[active]=false;
  return false;
 }
};
}
