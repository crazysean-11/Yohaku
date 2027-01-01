#pragma once
#include "db.hpp"
namespace kotoba {
inline void createLegacy(DB&db){
    db.q("CREATE TABLE word(id INTEGER PRIMARY KEY,mask INTEGER NOT NULL,jp TEXT,kana TEXT,pitch TEXT,pos TEXT,zh TEXT,ex TEXT,tr TEXT,note TEXT,sense TEXT,UNIQUE(jp,kana,sense))");
    db.q("CREATE TABLE deck(name TEXT PRIMARY KEY)");
    db.q("CREATE TABLE member(name TEXT REFERENCES deck,id INTEGER REFERENCES word,PRIMARY KEY(name,id))");
    db.q("CREATE TABLE s(id INTEGER PRIMARY KEY REFERENCES word,firstday INTEGER,stage INTEGER CHECK(stage BETWEEN 0 AND 7),due INTEGER,master INTEGER CHECK(master in(0,1)),wrong INTEGER,miss INTEGER)");
    db.q("CREATE TABLE k(key TEXT PRIMARY KEY,val TEXT NOT NULL)");
    db.q("CREATE TABLE event(id INTEGER REFERENCES word,d INTEGER,g INTEGER,fresh INTEGER)");
    db.q("CREATE INDEX recent ON event(d,g,id)");
    db.q("CREATE TABLE undo AS SELECT * FROM s WHERE 0");
    db.q("PRAGMA user_version=1");
    for(auto kv:Rows{{"mask","16"},{"custom",""},{"new","20"},{"group","10"},{"reverse","0"},{"gaps","1,2,4,7,15,30,60"},{"queue",""},{"u",""},{"last","0"},{"mode","0"},{"sleep","-1"},{"jump","31"},{"rev","1"}})db.q("INSERT INTO k VALUES(?,?)",kv);
}
inline void extendV2(DB&db){
 db.q("CREATE TABLE picked(name TEXT PRIMARY KEY REFERENCES deck(name))");
 db.q("INSERT INTO picked SELECT val FROM k WHERE key='custom' AND val<>''");
 db.q("CREATE TABLE example(id INTEGER NOT NULL REFERENCES word(id),jp TEXT NOT NULL,zh TEXT NOT NULL,PRIMARY KEY(id,jp,zh))");
 db.q("INSERT INTO example SELECT id,ex,tr FROM word WHERE ex<>''");
 db.q("PRAGMA user_version=2");
}
inline void validateDB(DB&d,bool allowEmpty=false){
 const auto v=d.one("PRAGMA user_version");
 need(v=="1"||v=="2","不支持该版本，保留原数据");
 DB ref(":memory:");createLegacy(ref);if(v=="2")extendV2(ref);
 string schema="SELECT type,name,sql FROM sqlite_master WHERE name NOT LIKE 'sqlite_%' ORDER BY name";
 need(d.q(schema)==ref.q(schema),"数据库结构不兼容");
 need(d.one("PRAGMA integrity_check")=="ok"&&d.q("PRAGMA foreign_key_check").empty(),"数据库完整性错误");
 need(allowEmpty||!d.one("SELECT 1 FROM word LIMIT 1").empty(),"空词库不能恢复");
 auto val=[&](string k){auto rows=d.q("SELECT val FROM k WHERE key=?",{k});need(rows.size()==1,"缺少配置 "+k);return rows[0][0];};
 for(auto&r:ref.q("SELECT key FROM k"))val(r[0]);
 auto range=[&](string k,int lo,int hi){int x=num(val(k));need(x>=lo&&x<=hi,"配置异常 "+k);};
 range("new",0,999);range("group",1,100);range("mask",0,127);range("reverse",0,1);range("mode",0,4);
 auto gaps=split(val("gaps"),',');need(gaps.size()==7,"间隔数量错误");
 for(auto&g:gaps)need(num(g)>0&&num(g)<=365,"间隔异常");
 for(auto k:{"last","rev","jump"}){
  auto str=val(k);size_t end=0;auto n=stoll(str,&end);need(end==str.size()&&n>=0,"存档数值错误");
 }
 auto name=val("custom");
 need(num(val("mask"))||!name.empty(),"缺少词库选择");
 if(!name.empty())need(d.one("SELECT name FROM deck WHERE name=?",{name})==name,"未找到所选词库");
 if(v=="2"){
  need(d.one("SELECT min(name) FROM picked")==name,"所选词库不一致");
  need(d.q("SELECT id FROM word WHERE ex<>'' AND NOT EXISTS(SELECT 1 FROM example x WHERE x.id=word.id AND x.jp=word.ex AND x.zh=word.tr) LIMIT 1").empty(),"缺少原例句");
 }
 need(d.q("SELECT id FROM s WHERE stage NOT BETWEEN 0 AND 7 OR miss NOT BETWEEN 0 AND 3 OR due<0 OR wrong NOT IN (0,1) LIMIT 1").empty(),"进度异常");
 need(d.q("SELECT id FROM event WHERE g NOT BETWEEN 0 AND 3 OR fresh NOT IN(0,1) LIMIT 1").empty(),"记录异常");
 if(!val("queue").empty()){
  num(val("qd"));
  set<string> ids;
  for(auto&id:split(val("queue"),',')){
   need(ids.insert(id).second,"本组存在重复词条");
   need(d.one("SELECT w.id FROM word w LEFT JOIN s ON s.id=w.id WHERE w.id=? AND coalesce(s.master,0)=0",{id})==id,"本组词条缺失或已经掌握");
  }
 }
}
inline void copyDB(DB&src,DB&dst){
 auto *b=sqlite3_backup_init(dst.db,"main",src.db,"main");
 need(b,"无法开始快照");int rc=sqlite3_backup_step(b,-1);int done=sqlite3_backup_finish(b);
 need(rc==SQLITE_DONE&&done==SQLITE_OK,"快照写入失败");
}
inline void configureStorage(DB&d){
 d.q("PRAGMA foreign_keys=ON");
#ifdef YB_TRIAL
 d.q("PRAGMA synchronous=EXTRA");
 need(d.one("PRAGMA synchronous")=="3","EXTRA required");
#else
 d.q("PRAGMA synchronous=FULL");
 need(d.one("PRAGMA synchronous")=="2","FULL required");
#endif
 d.q("PRAGMA fullfsync=ON");
 need(d.one("PRAGMA foreign_keys")=="1","安全设置未生效");
 auto journal=d.one("PRAGMA journal_mode");
 const char *name=sqlite3_db_filename(d.db,"main");
 need(journal=="delete"||(journal=="memory"&&(!name||!*name)),"不接受此日志模式");
#ifdef __APPLE__
 need(d.one("PRAGMA fullfsync")=="1","未启用完整同步");
#elif defined(YB_TRIAL)
 need(journal=="delete"||(!name||!*name),"rollback journal required");
#else
 need(journal=="memory","未核验此平台的存储保障");
#endif
}
inline void snapshot(DB&src,const string&path){
#ifndef __APPLE__
 throw runtime_error("本平台持久化未验证");
#endif
 int fd=open(path.c_str(),O_CREAT|O_EXCL|O_WRONLY,0600);need(fd>=0,"请使用新备份文件名");close(fd);
 DB out(path);configureStorage(out);copyDB(src,out);validateDB(out);
}
inline string spare(const string&path){
 DB r(":memory:");return path+"."+r.one("SELECT hex(randomblob(12))")+".sqlite";
}
inline void migrate(DB&d){
 validateDB(d);
 if(d.one("PRAGMA user_version")=="1"){
  d.tx([&]{extendV2(d);validateDB(d);});
 }
}
inline void initialize(DB&d,const string&path){
 configureStorage(d);
 auto v=d.one("PRAGMA user_version");
#ifdef YB_TRIAL
 if(path!=":memory:"){
  need(v=="2"&&d.one("PRAGMA application_id")=="1497514801","wrong catalog");
  validateDB(d);
  need(d.one("SELECT count(*) FROM word")=="6832"&&d.one("SELECT count(*) FROM word WHERE id BETWEEN 0 AND 6831")=="6832","unexpected deck");
  return;
 }
#endif
 if(v=="0"){
  need(d.one("SELECT count(*) FROM sqlite_master")=="0","不覆盖未知数据库");
  d.q("PRAGMA journal_mode=DELETE");
  d.tx([&]{createLegacy(d);extendV2(d);validateDB(d,true);});
 }else if(v=="1"){
  snapshot(d,spare(path+".pre-v2"));migrate(d);
 }else validateDB(d,true);
}
}
