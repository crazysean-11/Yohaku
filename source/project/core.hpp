#pragma once
#include "library.hpp"
#include "review.hpp"
namespace kotoba {
struct Engine:Library{
 function<long long()> now=[](){return time(nullptr);};
 static constexpr long long floorTime=1704067200, ceiling=4102444800LL;
 explicit Engine(const string&path):Library(path){}
 bool timeOK(long long t){
  auto last=stoll(get("last"));
  return t>=floorTime && t<ceiling && (!last || (t>=last && t-last<=num(get("jump"))*86400LL));
 }
 int today(){
   auto t=now();need(timeOK(t),"时间待核，已暂停调度");return day(t);}
 void acceptClock(long long shown){
  need(shown>=floorTime && shown<ceiling && llabs(now()-shown)<60,"请先校正系统日期");
  tx([&]{need(shown>=stoll(get("last")),"早于存档，请核对系统时钟");setv("last",N(shown));});
 }
 Row queue(){string s=get("queue");return s.empty()?Row{}:split(s,',');}
 string head(){auto a=queue();return a.empty()?"":a.front();}
 void configure(int mask,string custom,int daily,int group,bool reverse,string gaps){
  auto v=split(gaps,',');need(v.size()==7,"请填七个相对间隔");for(auto&x:v)need(num(x)>0&&num(x)<=365,"间隔范围 1–365 天");
  need(mask>=0&&mask<=127&&(mask||!custom.empty())&&daily>=0&&daily<=999&&group>=1&&group<=100,"至少选择一个词库，每日 0–999，每组 1–100");
  if(!custom.empty())need(!one("SELECT name FROM deck WHERE name=?",{custom}).empty(),"自定义词库不存在");
  tx([&]{if(daily!=num(get("new"))||mask!=num(get("mask"))||custom!=get("custom")||group!=num(get("group")))flushRound();
    if(custom!=get("custom")){
     q("DELETE FROM picked");if(!custom.empty())q("INSERT INTO picked VALUES(?)",{custom});
    }
    setv("mask",N(mask));setv("custom",custom);setv("group",N(group));setv("new",N(daily));setv("reverse",N(reverse));setv("gaps",gaps);
  });
 }
 int used(int d){return num(one("SELECT count(DISTINCT id) FROM event WHERE d=? AND fresh=1",{N(d)}));}
 int dueCount(){return num(one("SELECT count(*)"+base()+"AND master=0 AND due<=?",{N(today())}));}
 void start(Mode mode,bool resume=true){
  tx([&]{
   int d=today();auto a=queue();
   if(resume&&!a.empty()&&get("qd")==N(d)&&get("mode")==N(mode))return;
   
   int size=num(get("group"));Row out;
   auto take=[&](string clause,int n){if(n<=0)return;for(auto&r:q("SELECT w.id"+base()+clause+" LIMIT "+N(n)))out.push_back(r[0]);};
   if(mode==Tomorrow)take("AND master=0 AND due="+N(d+1)+" ORDER BY w.id",size);
   else{
    if(mode!=Extra&&mode!=NewOnly)take("AND master=0 AND due<="+N(d)+" ORDER BY (miss>0) DESC,due,w.id",size);
    int count=size-int(out.size());
    if(mode==Normal||mode==NewOnly)count=min(count,num(get("new"))-used(d));
    if(mode!=Review)take("AND s.id IS NULL ORDER BY w.id",count);
   }
   advance();setv("queue",joined(out));setv("mode",N(mode));setv("qd",N(d));setv("u","");
  });
 }
 Row preview(){
  Row out;for(auto &r:q("SELECT w.id"+base()+"AND master=0 AND due=? ORDER BY w.id",{N(today()+1)}))out.push_back(r[0]);return out;
 }
 void previewNext(){
  tx([&]{auto a=queue();need(get("mode")==N(Tomorrow)&&!a.empty(),"无预习词");a.erase(a.begin());setv("queue",joined(a));});
 }
 void grade(const string&id,Grade g,string token=""){
  tx([&]{
   if(!token.empty())need(token==get("rev"),"重复评价");
   auto t=now();need(timeOK(t),"时间待核");int d=day(t);
   auto a=queue();need(!a.empty()&&a.front()==id&&get("qd")==N(d)&&get("mode")!=N(Tomorrow),"本组已变化，请重新开始");
   need(g>=Forgot&&g<=Master,"评价无效");
   q("DELETE FROM undo");q("INSERT INTO undo SELECT * FROM s WHERE id=?",{id});
   setv("u",id);setv("uq",joined(a));a.erase(a.begin());
   auto r=q("SELECT firstday,stage,due,master,wrong,miss FROM s WHERE id=?",{id});
   int first=d,stage=0,due=d,mastered=0,wrong=0,miss=0;
   if(!r.empty()){auto x=r[0];first=num(x[0]);stage=num(x[1]);due=num(x[2]);mastered=num(x[3]);wrong=num(x[4]);miss=num(x[5]);}
   else if(get("mode")!=N(Extra))need(used(d)<num(get("new")),"已达今日新词上限，请重新分组");
   need(!mastered&&due<=d,"当前词状态异常");
   ReviewState next{first,stage,due,mastered,wrong,miss};
   next.apply(g,r.empty(),d,id,a,get("gaps"));
   q("INSERT INTO s VALUES(?,?,?,?,?,?,?) ON CONFLICT(id) DO UPDATE SET stage=excluded.stage,due=excluded.due,master=excluded.master,wrong=excluded.wrong,miss=excluded.miss",
     {id,N(next.first),N(next.stage),N(next.due),N(next.mastered),N(next.wrong),N(next.miss)});
   q("INSERT INTO event VALUES(?,?,?,?)",{id,N(d),N(g),N(r.empty()&&g!=Master)});
   setv("queue",joined(a));setv("last",N(t));advance();
  });
 }
 bool current(const string&id,const string&token){
  auto t=now();
  return timeOK(t)&&get("qd")==N(day(t))&&head()==id&&token==get("rev");
 }
 void undo(string token=""){tx([&]{
  need(token.empty()||get("rev")==token,"本组已变化，无法撤销");
  auto id=get("u");need(!id.empty()&&get("qd")==N(today()),"没有可撤销的同日评价");
  auto old=split(get("uq"),',');
  need(!old.empty()&&old[0]==id&&one("SELECT id FROM event ORDER BY rowid DESC LIMIT 1")==id,"无法核对上次评价");
  q("DELETE FROM s WHERE id=?",{id});q("INSERT INTO s SELECT * FROM undo");
  q("DELETE FROM event WHERE rowid=(SELECT max(rowid) FROM event)");
  setv("queue",get("uq"));setv("u","");advance();
 });}
 Rows mastered(){return q("SELECT w.id,jp,kana,zh FROM word w JOIN s ON w.id=s.id WHERE master=1 ORDER BY w.id");}
 void release(string id){tx([&]{
  today();q("DELETE FROM s WHERE master=1 AND id=?",{id});setv("u","");
 });}
 string sleepCard(){
  string id;
  tx([&]{
   int d=today();
   auto r=q("SELECT w.id"+base()+"AND master=0 AND EXISTS(SELECT 1 FROM event WHERE id=w.id AND g=0 AND d>=?) ORDER BY (w.id=CAST(? AS INTEGER)),(SELECT count(*) FROM event WHERE id=w.id AND g=0 AND d>=?) DESC,w.id LIMIT 1",{N(d-6),get("sleep"),N(d-6)});
   if(r.empty() || (r[0][0]==get("sleep") && r.size()==1)){
    auto fallback=q("SELECT w.id"+base()+"AND master=0 AND w.id!=? ORDER BY due,w.id LIMIT 1",{get("sleep")});
    if(!fallback.empty())r=fallback;
   }
   if(!r.empty()){id=r[0][0];setv("sleep",id);}
  });return id;
 }
};
}
