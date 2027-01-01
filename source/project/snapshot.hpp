#pragma once
#include "core.hpp"
#include "publish.hpp"
namespace kotoba {
// Stage an old or current snapshot off the live connection. No changes to the source.
inline void prepareCopy(const string&path,DB&stage){
 DB source(path,true);source.q("BEGIN");
 need(sqlite3_db_readonly(source.db,"main")==1,"备份必须只读");
 validateDB(source);copyDB(source,stage);stage.q("PRAGMA foreign_keys=ON");migrate(stage);
}
inline void restore(Engine&e,const string&path,const string&rescue){
 DB stage(":memory:");prepareCopy(path,stage);
 snapshot(e,rescue);
 copyDB(stage,e);
}
// Publish a fully validated copy once, never replace a file created by another launch.
inline void firstCopy(const string&legacy,const string&target){
 if(regularOrMissing(target))return;
 publishCopy(legacy,target);
}
inline void bootstrap(const string&target,const Row&sources){
 if(regularOrMissing(target))return;
 noJournal(target);
 for(auto&path:sources)if(regularOrMissing(path)){firstCopy(path,target);return;}
}
}
