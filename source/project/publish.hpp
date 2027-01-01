#pragma once
#include "schema.hpp"
#include <sys/stat.h>
#include <sys/file.h>
#include <cstdio>
namespace kotoba {
struct File {
 int fd;
 explicit File(int f):fd(f){need(fd>=0,"无法独占创建文件或打开目录");}
 File(const File&)=delete;
 ~File(){close(fd);}
};
inline bool regularOrMissing(const string&name){
 struct stat s{};
 if(lstat(name.c_str(),&s)==0){
  need(S_ISREG(s.st_mode)&&s.st_nlink==1,"文件类型或链接数异常");
  return true;
 }
 need(errno==ENOENT,"无法判断目标是否存在");return false;
}
inline void noJournal(const string&name){
 for(auto suffix:{"-journal","-wal","-shm"})
  need(!regularOrMissing(name+suffix),"发现关联日志，停止复制");
}
enum class Step {Reserved,CopyPage,Validated,FileSync,BeforePublish,Published,DirectorySync};
using Probe=std::function<void(Step)>;
inline void publishCopy(const string&legacy,const string&target,const Probe&probe=[](Step){}){
#if defined(__APPLE__)
 // Private local directory. Cross-process coordination + atomic no-replace at publication.
 auto pos=target.rfind('/');
 string parent=pos==string::npos?".":target.substr(0,pos);
 auto leaf=target.substr(pos==string::npos?0:pos+1);
 File dir(open(parent.c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW));
 File lock(openat(dir.fd,(leaf+".publish.lock").c_str(),O_RDWR|O_CREAT|O_NOFOLLOW,0600));
 need(flock(lock.fd,LOCK_EX|LOCK_NB)==0,"另一任务正在迁移");
 need(!regularOrMissing(target),"目标已存在，不覆盖");
 noJournal(target);
 need(regularOrMissing(legacy),"源文件不存在");
 string tmp=spare(leaf+".stage"),full=parent+"/"+tmp;
 File staged(openat(dir.fd,tmp.c_str(),O_RDWR|O_CREAT|O_EXCL|O_NOFOLLOW,0600));
 probe(Step::Reserved);
 {
  DB source(legacy,true);source.q("BEGIN");validateDB(source);
  DB stage(full);configureStorage(stage);
  auto*b=sqlite3_backup_init(stage.db,"main",source.db,"main");
  need(b!=nullptr,"无法开始复制");
  unique_ptr<sqlite3_backup,decltype(&sqlite3_backup_finish)> guard(b,sqlite3_backup_finish);
  int rc;
  do{rc=sqlite3_backup_step(b,16);if(rc==SQLITE_OK)probe(Step::CopyPage);}while(rc==SQLITE_OK);
  need(rc==SQLITE_DONE&&sqlite3_backup_finish(guard.release())==SQLITE_OK,"复制失败");
  migrate(stage);
 }
 noJournal(full);
 {DB check(full,true);validateDB(check);need(check.one("PRAGMA user_version")=="2","未完成迁移");}
 probe(Step::Validated);
 struct stat a{},b{};
 need(fstat(staged.fd,&a)==0&&fstatat(dir.fd,tmp.c_str(),&b,AT_SYMLINK_NOFOLLOW)==0&&a.st_dev==b.st_dev&&a.st_ino==b.st_ino&&a.st_nlink==1,"暂存文件已变动");
 probe(Step::FileSync);
 need(fsync(staged.fd)==0&&fcntl(staged.fd,F_FULLFSYNC)==0&&fsync(dir.fd)==0,"发布前同步失败");
 noJournal(target);
 probe(Step::BeforePublish);
 need(renameatx_np(dir.fd,tmp.c_str(),dir.fd,leaf.c_str(),RENAME_EXCL)==0,"目标冲突或不支持安全发布");
 try{
  probe(Step::Published);
  probe(Step::DirectorySync);
  need(fsync(dir.fd)==0&&fcntl(staged.fd,F_FULLFSYNC)==0,"同步失败");
 }catch(...){throw runtime_error("目标已出现，但目录同步未确认；停止并复核，禁止盲目重试");}
#else
 (void)legacy;(void)target;(void)probe;
 throw runtime_error("该平台的持久化与排他发布能力未验证，禁止迁移");
#endif
}
}
