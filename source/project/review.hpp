#pragma once
#include "types.hpp"
namespace kotoba {
enum Grade{Forgot,Remember,Fuzzy,Master};
enum Mode{Normal,Review,Extra,Tomorrow,NewOnly};
// One card transition. No database, platform time or UI calls.
struct ReviewState {
 int first,stage,due,mastered,wrong,miss;
 void apply(Grade g,bool fresh,int d,const string&id,Row&a,const string&intervals){
   if(g==Master && fresh)first=-1;
   if(g==Forgot||g==Fuzzy){
    wrong=1;miss++;due=d;
    if(miss<=3)a.insert(a.begin()+(miss==3?a.size():min<size_t>(a.size(),g==Forgot?3:6)),id);
    else {miss=0;wrong=0;stage=max(1,stage);due=d+1;}
   }else if(g==Master){mastered=1;wrong=miss=0;}
   else if(wrong){stage=max(1,stage);due=d+1;wrong=miss=0;}
   else{
    auto gaps=split(intervals,',');need(stage>=0&&stage<=7,"阶段异常");
    if(stage==7)mastered=1;else{due=d+num(gaps.at(stage));stage++;}
    miss=0;
   }
 }
};
}
