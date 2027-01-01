#pragma once
#include "snapshot.hpp"
#include "counts.hpp"
#include "platform.hpp"
#include "detail.hpp"
namespace kotoba {
enum Page{Home,Front,Answer,Finished,Options,Decks,Known,Standby,Stats,Clock,Counts,Topics,Details};
struct Item{int x,y,w,h,size;string text,cmd;bool ink=false,jp=false,left=false;};
struct Paper{
 Engine&e;
 CountPad pad;
 Detail detail;
 Page page=Home,prior=Home;
 vector<Item> items;
 string id,token,nap,info;
 set<string> chosen;
 size_t topicPage=0;
 Row preview;
 size_t offset=0,index=0;
 int mask=0;long long lastTap=-10000,shownTime=0;
 Platform platform;
 explicit Paper(Engine&engine):e(engine){}
 Paper(Engine&engine,Platform host):e(engine),platform(std::move(host)){e.now=platform.clock;}
 void add(int x,int y,int w,int h,int pt,string text,string cmd="",bool black=false,bool jp=false,bool left=false){
  items.push_back({x,y,w,h,pt,text,cmd,black,jp,left});
 }
 void label(int y,string s,int pt=22,bool jp=false){add(28,y,544,58,pt,s,"",false,jp);}
 void line(int y){add(30,y,540,2,0,"");}
 void button(int y,string title,string cmd,bool ink=false){add(32,y,536,70,24,title,cmd,ink);}
 void pair(int y,string a,string ac,string b,string bc){add(32,y,260,70,22,a,ac);add(308,y,260,70,22,b,bc);}
 void bar(string title,string action=""){
  add(28,20,110,56,19,"首页","home");add(146,20,308,56,22,title);
  if(!action.empty())add(462,20,110,56,20,action,action=="撤销"?"undo":"nap");
  line(96);
 }
 void open(Mode m){
  preview.clear();info.clear();index=0;e.start(m);next();
 }
 void next(){
  id=e.head();token=e.get("rev");page=id.empty()?Finished:Front;
 }
 void go(string c){
  if(page==Counts){if(pad.press(c,e))page=Options;return;}
  if(c=="counts"){pad.open(e);page=Counts;return;}
  if((page==Answer||page==Front||page==Details)&&preview.empty()&&c!="home"&&!e.current(id,token)){
   page=Home;info="本组或日期已变，请重新进入";return;
  }
  if(c=="home"){preview.clear();page=Home;info.clear();}
  else if(c=="study")open(Normal);
  else if(c=="new")open(NewOnly);
  else if(c=="extra")open(Extra);
  else if(c=="review")open(Review);
  else if(c=="resume"){
   if(e.get("qd")!=N(day(e.now()))||!e.timeOK(e.now())||e.head().empty()){
    page=Home;info="本组或日期已变，请重新进入";
   }else open(static_cast<Mode>(num(e.get("mode"))));
  }
  else if(c=="undo"){e.undo(token);next();info.clear();}
  else if(c=="details"&&page==Answer){detail.open(e,id);page=Details;}
  else if(c=="returnCard"&&page==Details)page=Answer;
  else if(c=="sense"&&page==Details)detail.select(e,(detail.sense+1)%detail.words.size());
  else if(c=="example"&&page==Details)detail.show((detail.example+1)%detail.pairs.size());
  else if(c=="part"&&page==Details)detail.part=(detail.part+1)%detail.pages;
  else if(c=="flip"&&page==Front)page=Answer;
  else if(c.size()==2&&c[0]=='g'&&page==Answer&&preview.empty()){e.grade(id,Grade(c[1]-'0'),token);next();}
  else if(c=="nap"){prior=page;nap=e.sleepCard();page=Standby;}
  else if(c=="wake"){
   page=prior;
   if(!e.timeOK(e.now())||((page==Answer||page==Front||page==Details)&&preview.empty()&&!e.current(id,token))){
    page=Home;preview.clear();info="时间或学习进度已变化";
   }
  }
  else if(c=="tomorrow"||c=="browse"){
   preview.clear();index=0;
   if(c=="tomorrow")preview=e.preview();
   else preview=e.browse();
   need(!preview.empty(),"没有可预览的词条");id=preview.at(0);page=Front;
  }else if(c=="skip"){
   if(++index>=preview.size()){page=Home;preview.clear();}else{id=preview.at(index);page=Front;}
  }else if(c=="settings")page=Options;
  else if(c=="stats")page=Stats;
  else if(c=="clock"){page=Clock;shownTime=e.now();}
  else if(c=="trust"){e.acceptClock(shownTime);page=Home;}
  else if(c=="reverse")e.setv("reverse",N(e.get("reverse")!="1"));
  else if(c=="decks"){mask=num(e.get("mask"));chosen=e.selected();topicPage=0;page=Decks;}
  else if(c.size()==2&&c[0]=='b')mask^=1<<(c[1]-'0');
  else if(c=="topics"){topicPage=0;page=Topics;}
  else if(c=="topicBack")page=Decks;
  else if(c=="topicPrev"&&topicPage)topicPage--;
  else if(c=="topicNext"&&(topicPage+1)*6<e.topics().size())topicPage++;
  else if(c.substr(0,5)=="pick:"){
   auto name=c.substr(5);if(!chosen.erase(name))chosen.insert(name);
  }else if(c=="apply"){
   e.choose(mask,chosen);page=Home;
  }else if(c=="known"){offset=0;page=Known;}
  else if(c=="prev"){if(offset>=6)offset-=6;}
  else if(c=="more"){if(offset+6<e.mastered().size())offset+=6;}
  else if(c.substr(0,4)=="rel:"){e.release(c.substr(4));if(offset&&offset>=e.mastered().size())offset-=6;}
  else if(platform.action)platform.action(c);
 }
 void tap(int x,int y,long long ms){
  if(ms-lastTap<(page==Counts?65:360))return;
  for(auto &v:items)if(!v.cmd.empty() && x>=v.x&&y>=v.y&&x<v.x+v.w&&y<v.y+v.h){
   string c=v.cmd;lastTap=ms;go(c);return;
  }
 }
 void answer(const Row&w,bool idle){
  int y=idle?166:98;
  if(idle){
   add(32,44,536,54,23,"余白    /    待机预览");line(126);
  }
  add(24,y+12,552,82,idle?70:58,w[2],"",false,true);
  add(28,y+100,544,44,30,w[3],"",false,true);
  add(28,y+145,544,38,23,pitchText(w[4])+"    ·    "+posText(w[0],w[5]));
  add(28,y+185,544,69,31,w[6]);
  line(y+265);
  if(!w[7].empty()){
   add(30,y+275,540,55,26,w[7],"",false,true);
   add(30,y+332,540,50,24,w[8]);
  }else add(28,y+290,544,58,20,"暂无例句");
  if(idle){
   line(670);label(694,"轻触返回    ·    不计入学习记录",20);
   add(0,0,600,800,-1,"","wake");
  }
 }
 void details(){
  auto&d=detail;
  add(28,18,170,64,21,"返回答案","returnCard");
  add(210,18,362,64,21,d.sense==0?"当前义项":"同词形、同读音的其他义项");
  line(97);
  add(28,110,544,78,46,d.text(d.jp),"",false,true);
  add(28,192,544,40,25,d.text(d.kana),"",false,true);
  add(28,234,544,38,23,d.text(d.meta));
  add(28,276,544,90,28,d.text(d.meaning));
  line(374);
  add(30,392,540,90,24,d.text(d.sentence),"",false,true,true);
  add(30,492,540,90,22,d.text(d.translation),"",false,false,true);
  if(d.pages>1)add(32,594,536,64,20,"续页    "+N(d.part+1)+" / "+N(d.pages),"part");
  else add(32,596,536,58,18,"仅查看，返回后评价原词");
  bool absent=d.pairs[0][1].empty();
  add(32,686,260,82,21,(d.words.size()>1?"切换义项  ":"义项  ")+N(d.sense+1)+" / "+N(d.words.size()),d.words.size()>1?"sense":"");
  add(308,686,260,82,21,absent?"暂无例句":(d.pairs.size()>1?"切换例句  ":"例句  ")+N(d.example+1)+" / "+N(d.pairs.size()),d.pairs.size()>1?"example":"");
 }
 void render(){
  items.clear();
  long long t=e.now();bool valid=e.timeOK(t);
  int d=day(t);
  switch(page){
  case Home:{
   add(32,26,330,56,23,"余白    /    日本語","",false,true,true);
   add(364,26,204,56,20,valid?"JST   "+jst(t).substr(12):"时间待核","clock");
   line(102);
   if(!valid){
    label(152,"日期调度已暂停",32);label(240,"请核对系统时间，学习进度已保留");
    button(404,"核对时间","clock",true);button(493,"自由浏览","browse");button(582,"设置","settings");break;
   }
   add(32,141,536,66,40,"今日の学習","",false,true,true);
   add(34,213,536,32,19,info.empty()?jst(t).substr(0,10)+"     ·     日本时间 04:00 切日":info,"",false,false,true);
   auto a=e.queue();bool cont=!a.empty()&&e.get("qd")==N(d);
   int used=e.used(d),left=max(0,num(e.get("new"))-used);
   button(287,cont?"继续本组    "+N(a.size())+" 词":"开始学习",cont?"resume":"study",true);
   pair(376,"今日复习   "+N(e.dueCount()),"review","新词额度   "+N(left),"new");
   pair(465,"额外新学","extra","预习明日","tomorrow");
   pair(554,"已掌握","known","待机预览","nap");
   if(!cont&&!e.get("u").empty()&&e.get("qd")==N(d)){
    token=e.get("rev");add(32,630,536,56,19,"撤销上次评价","undo");
   }else line(668);
   for(int i=0;i<3;i++)add(32+i*182,695,172,68,22,Row{"词库","记录","设置"}[i],Row{"decks","stats","settings"}[i]);
   break;}
  case Details:details();break;
  case Front:case Answer:{
   bool view=!preview.empty();
   bar(view?"浏览 · 不记进度":"本组剩余   "+N(e.queue().size()),view?"":!e.get("u").empty()?"撤销":"待机");
   auto w=e.card(id);
   if(page==Front){
    bool rev=e.get("reverse")=="1";
    add(32,149,536,40,19,rev?"回想日语":"回想词义");
    add(30,220,540,202,86,rev?w[6]:w[2],"",false,!rev);
    add(0,104,600,380,-1,"","flip");
    add(114,490,372,72,25,"轻触查看答案","flip");
    add(32,674,536,48,18,view?"浏览不记录评价":"先回想，再翻面");
   }else{
    answer(w,false);
    add(32,488,536,66,22,"查看义项与例句","details");
    if(view)button(647,"下一个","skip",true);
    else for(int i=0;i<4;i++)add(30+276*(i%2),570+108*(i/2),264,94,32,Row{"忘记","记得","模糊","掌握"}[i],"g"+N(i),i==1);
   }
   break;}
  case Finished:
   bar("本组结束",e.get("u").empty()?"":"撤销");label(219,"おつかれさま",37,true);label(305,"本组已结束或暂无任务");
   button(470,"继续学习","study",true);button(565,"返回首页","home");break;
  case Topics:{
   auto list=e.topics();
   button(24,"返回词库选择","topicBack");
   label(100,list.empty()?"可在设置中导入 TSV":"自定义词库   "+N(topicPage+1)+" / "+N((list.size()+5)/6),22);
   for(size_t i=topicPage*6;i<list.size()&&i<topicPage*6+6;i++){
    auto&r=list[i];button(170+82*(i%6),r[0]+"   "+r[1],"pick:"+r[0],chosen.count(r[0]));
   }
   if(topicPage)add(32,683,260,70,22,"上一页","topicPrev");
   if((topicPage+1)*6<list.size())add(308,683,260,70,22,"下一页","topicNext");
   break;}
  case Decks:{
   bar("选择词库");label(104,"多选 · 同一词义共享进度",19);
   for(int i=0;i<7;i++){
    int b=1<<i;string title=Row{"N1","N2","N3","N4","N5","商务","物流"}[i];
    add(32+276*(i%2),181+87*(i/2),260,72,22,title+"    "+e.tagCount(b),"b"+N(i),mask&b);
   }
   button(546,"自定义库 · 已选 "+N(chosen.size())+" 个","topics",!chosen.empty());
   button(669,"保存选择","apply",true);break;}
  case Counts:{
   add(32,16,536,52,28,"学习数量");
   for(int i=0;i<2;i++){
    int x=32+276*i;
    add(x,78,260,36,21,i?"每组词数":"每日新词数");
    add(x,120,260,80,36,pad.value[i].empty()?"—":pad.value[i],i?"group":"daily",pad.active==i);
    add(x,206,260,32,18,i?"1–100":"0–999   ·   0 只复习");
   }
   add(32,244,536,48,21,pad.hint());
   for(int i=0;i<12;i++){
    string k=i==9?"clear":i==10?"0":i==11?"back":N(i+1);
    add(32+182*(i%3),304+95*(i/3),172,83,k.size()==1?36:25,
        k=="clear"?"清空":k=="back"?"退格":k,k);
   }
   line(691);
   add(32,712,260,68,24,"取消","cancel");
   add(308,712,260,68,24,"保存","save",pad.invalid()<0);
   break;}
  case Options:
   bar("设置");
   button(121,"每日 "+e.get("new")+" 新词    /    每组 "+e.get("group")+" 词","counts");
   button(208,"复习间隔    "+e.get("gaps"),"gaps");
   button(295,e.get("reverse")=="1"?"方向    中文 → 日语":"方向    日语 → 中文","reverse");
   pair(382,"词库","decks","导入 TSV","import");pair(469,"导出备份","backup","恢复备份","restore");
   pair(556,"核对时间","clock","自由浏览","browse");pair(671,"更新内置词库","update","退出到 Mac","quit");break;
  case Clock:
   bar("时间检查");label(144,"日本时间  UTC+9");label(218,jst(shownTime),32);
   label(330,"使用本机时钟，无网络请求",20);label(392,"回拨请先在系统中校正时间",20);
   button(536,"确认当前时间","trust",true);button(630,"自由浏览","browse");break;
  case Standby:
   if(nap.empty()){label(330,"暂无候选词");button(600,"返回","wake");}else answer(e.card(nap),true);break;
  case Known:{
   bar("已掌握");auto a=e.mastered();
   label(104,a.empty()?"暂无已掌握词":"点击词条恢复为未学习",19);
   for(size_t i=offset;i<min(a.size(),offset+6);i++){auto r=a[i];button(175+79*(i-offset),r[1]+"  "+r[2]+"    "+r[3],"rel:"+r[0]);}
   pair(688,"上一页","prev","下一页","more");break;}
  case Stats:
   bar("本地学习记录");
   label(145,"全部词库 · 按唯一词条计",21);
   label(238,"学习中    "+e.activeCount(),31);
   label(321,"已掌握    "+N(e.mastered().size()),31);
   if(valid){label(404,"今日新学    "+N(e.used(d)),31);label(487,"今日作答    "+e.responses(d),31);}
   button(651,"已掌握词条","known");break;
  }
 }
};
}
