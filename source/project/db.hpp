#include "trial.hpp"
#pragma once
#include "types.hpp"
#include <sqlite3.h>
namespace kotoba {
static_assert(SQLITE_VERSION_NUMBER>=3031000,"SQLite headers >= 3.31.0 required");
inline void requireSQLite(int version){
 need(version>=3031000,"需要 SQLite 3.31.0 或更高版本");
}
struct DB {
 sqlite3 *db=nullptr;
 DB(const DB&)=delete;DB&operator=(const DB&)=delete;
 explicit DB(const string&path,bool ro=false){
  requireSQLite(sqlite3_libversion_number());
#if defined(YB_TRIAL)
  need(path==":memory:"||path==TRIAL_DB,"trial path only");
#elif !defined(__APPLE__)
  need(path==":memory:","目标存储未验证，禁止访问文件数据库");
#endif
  int flags=ro?SQLITE_OPEN_READONLY:SQLITE_OPEN_READWRITE|SQLITE_OPEN_CREATE;
#ifdef YB_TRIAL
  if(path!=":memory:") flags=(ro?SQLITE_OPEN_READONLY:SQLITE_OPEN_READWRITE)|SQLITE_OPEN_NOFOLLOW;
#endif
  int rc=sqlite3_open_v2(path.c_str(),&db,flags,nullptr);
  if(rc){if(db)sqlite3_close(db);throw runtime_error("无法打开学习库");}
  int trusted=1;
  if(sqlite3_busy_timeout(db,1500)!=SQLITE_OK||
     sqlite3_db_config(db,SQLITE_DBCONFIG_TRUSTED_SCHEMA,0,&trusted)!=SQLITE_OK||trusted!=0){
    sqlite3_close(db);db=nullptr;throw runtime_error("SQLite 缺少必要保护");
  }
 }
 ~DB(){if(db)sqlite3_close(db);}
 // Single-owner event loop. Never commit or roll back an in-flight grade on behalf of the UI.
 bool closeForExit(){
  if(!db)return true;
  if(!sqlite3_get_autocommit(db)||sqlite3_close(db)!=SQLITE_OK)return false;
  db=nullptr;
  return true;
 }
 Rows q(const string&sql,const Row&args={}){
  need(db!=nullptr,"学习会话已关闭");
  sqlite3_stmt*p=nullptr;
  need(sqlite3_prepare_v2(db,sql.c_str(),-1,&p,nullptr)==SQLITE_OK,sqlite3_errmsg(db));
  unique_ptr<sqlite3_stmt,decltype(&sqlite3_finalize)> hold(p,sqlite3_finalize);
  need(sqlite3_bind_parameter_count(p)==int(args.size()),"SQL 参数错误");
  int i=0;for(auto&x:args)need(sqlite3_bind_text(p,++i,x.c_str(),-1,SQLITE_TRANSIENT)==SQLITE_OK,"内存不足");
  Rows r;int rc;
  while((rc=sqlite3_step(p))==SQLITE_ROW){
   Row row;for(int j=0;j<sqlite3_column_count(p);j++){auto v=sqlite3_column_text(p,j);row.emplace_back(v?(const char*)v:"");}
   r.push_back(std::move(row));
  }
  need(rc==SQLITE_DONE,sqlite3_errmsg(db));return r;
 }
 string one(const string&sql,const Row&a={}){auto r=q(sql,a);return r.empty()?"":r.at(0).at(0);}
 void tx(function<void()> f){
  q("BEGIN IMMEDIATE");
  try{f();q("COMMIT");}catch(...){sqlite3_exec(db,"ROLLBACK",nullptr,nullptr,nullptr);throw;}
 }
};
}
