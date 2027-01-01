#pragma once
#include "schema.hpp"
namespace kotoba {
struct Library:DB{
 explicit Library(const string&path):DB(path){initialize(*this,path);}
 string get(const string&key){return one("SELECT val FROM k WHERE key=?",{key});}
 void setv(const string&k,const string&v){q("INSERT OR REPLACE INTO k VALUES(?,?)",{k,v});}
 void advance(){setv("rev",N(stoll(get("rev"))+1));}
 void flushRound(){advance();setv("queue","");setv("u","");}
 void importFile(const string&path,string deck=""){
  ifstream in(path);need(in.good(),"无法读取词库");
  bool custom=!deck.empty();
  need(deck.size()<=96&&deck.find_first_of("\n\r\t")==string::npos,"词库名过长");
  tx([&]{
   if(custom){q("INSERT OR IGNORE INTO deck VALUES(?)",{deck});q("DELETE FROM member WHERE name=?",{deck});}
   else q("UPDATE word SET mask=0 WHERE id<1000000");
   std::set<string> ids,seen;
   string line;
   while(getline(in,line)){
    if(!line.empty()&&line.back()=='\r')line.pop_back();
    if(line.empty())continue;
    need(line.size()<8192 && line.find(char(0))==string::npos,"词条过长或含空字符");
    Row a=split(line,'\t');
    if(custom){
     need(a.size()>=5,"自定义词库至少 5 列");
     if(a.size()<9)a.resize(9);
     a.insert(a.begin(),{"","0"});
    }else if(a.size()==10)a.push_back("");
    need(a.size()>=11&&(a.size()-11)%2==0,"附加例句需日中成对");
    Rows extra;
    for(size_t j=11;j<a.size();j+=2){
     need(!a[j].empty()&&!a[j+1].empty(),"附加例句不能为空");
     extra.push_back({a[j],a[j+1]});
    }
    a.resize(11);
    need(a.size()==11 && !a[2].empty()&&!a[3].empty()&&!a[5].empty()&&!a[6].empty() && a[7].empty()==a[8].empty(),"词条缺少必要字段或双语例句不成对");
    if(a[4].empty())a[4]="待核";
    need(seen.insert(a[2]+"\t"+a[3]+"\t"+a[10]).second,"重复词形与读音");
    if(custom){
     string id=one("SELECT id FROM word WHERE jp=? AND kana=? AND sense=?",{a[2],a[3],a[10]});
     if(!id.empty() && num(id)<1000000)need(one("SELECT zh FROM word WHERE id=?",{id})==a[6],"与内置词释义不同，请填独立义项编号或使用内置释义");
     if(id.empty())id=one("SELECT max(999999,coalesce(max(id),0))+1 FROM word");
     a[0]=id;
     if(num(id)>=1000000){
      auto existing=q("SELECT zh FROM word WHERE id=?",{id});
      need(existing.empty()||existing[0][0]==a[6],"同音同形的不同义项需要独立义项编号");
     }
     if(num(id)>=1000000)q("INSERT INTO word VALUES(?,?,?,?,?,?,?,?,?,?,?) ON CONFLICT(id) DO UPDATE SET pitch=CASE WHEN excluded.pitch='待核' THEN word.pitch ELSE excluded.pitch END,pos=excluded.pos,ex=coalesce(nullif(word.ex,''),excluded.ex),tr=coalesce(nullif(word.tr,''),excluded.tr),note=coalesce(nullif(excluded.note,''),word.note)",a);
     q("INSERT INTO member VALUES(?,?)",{deck,id});
    }else{
     int id=num(a[0]);need(id>=0&&id<1000000&&ids.insert(N(id)).second&&num(a[1])>0&&num(a[1])<=127,"ID 或标签错误");
     auto r=q("SELECT jp,kana,sense FROM word WHERE id=?",{a[0]});
     need(r.empty() || (r[0][0]==a[2]&&r[0][1]==a[3]&&r[0][2]==a[10]),"禁止改用旧 ID");
     q("INSERT INTO word VALUES(?,?,?,?,?,?,?,?,?,?,?) ON CONFLICT(id) DO UPDATE SET mask=excluded.mask,pitch=excluded.pitch,pos=excluded.pos,zh=excluded.zh,ex=excluded.ex,tr=excluded.tr,note=excluded.note",a);
    }
    if(!a[7].empty())extra.push_back({a[7],a[8]});
    for(auto &pair:extra)q("INSERT OR IGNORE INTO example VALUES(?,?,?)",{a[0],pair[0],pair[1]});
   }
   need(in.eof()&&!seen.empty(),"词库为空或读取失败");flushRound();
  });
 }
 Row card(const string&id){return q("SELECT * FROM word WHERE id=?",{id}).at(0);}
 Rows senses(const string&id){
  return q("SELECT w.id,w.jp,w.kana,w.pitch,w.pos,w.zh,w.sense FROM word w JOIN word src ON w.jp=src.jp AND w.kana=src.kana WHERE src.id=? AND (w.id=src.id OR w.mask<>0 OR EXISTS(SELECT 1 FROM member m WHERE m.id=w.id)) ORDER BY (w.id=src.id) DESC,w.id",{id});
 }
 Rows examples(const string&id){
  return q("SELECT x.jp,x.zh FROM example x JOIN word w ON x.id=w.id WHERE x.id=? ORDER BY (x.jp=w.ex AND x.zh=w.tr) DESC,x.rowid",{id});
 }
 set<string> selected(){
  set<string> names;for(auto&r:q("SELECT name FROM picked"))names.insert(r[0]);return names;
 }
 Rows topics(){return q("SELECT d.name,count(m.id) FROM deck d LEFT JOIN member m ON d.name=m.name GROUP BY d.name ORDER BY d.name");}
 void choose(int mask,const set<string>&names){
  need(mask>=0&&mask<=127&&(mask||!names.empty()),"至少选择一个词库");
  tx([&]{
   if(mask!=num(get("mask"))||names!=selected())flushRound();
   q("DELETE FROM picked");
   for(auto&name:names)q("INSERT INTO picked VALUES(?)",{name});
   setv("mask",N(mask));setv("custom",names.empty()?"":*names.begin());
  });
 }
 Row browse(){Row ids;for(auto&r:q("SELECT w.id"+base()+" ORDER BY w.id"))ids.push_back(r[0]);return ids;}
 string tagCount(int b){return one("SELECT count(*) FROM word WHERE mask&?",{N(b)});}
 string activeCount(){return one("SELECT count(*) FROM s WHERE master=0");}
 string responses(int d){return one("SELECT count(*) FROM event WHERE d=?",{N(d)});}
 string base(){
  return " FROM word w LEFT JOIN s ON s.id=w.id WHERE ((mask & "+N(num(get("mask")))+")!=0 OR EXISTS(SELECT 1 FROM member m WHERE m.id=w.id AND m.name IN (SELECT name FROM picked))) ";
 }
};
}
