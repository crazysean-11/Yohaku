#include "paper.hpp"
#include <cstdint>
using namespace kotoba;
namespace {
struct Reader {
 Engine& engine;
 Paper paper;
 bool blocked=false;
 explicit Reader(Engine& e):engine(e),paper(e){}
 void begin(){
  auto d=engine.today();
  bool resume=engine.get("qd")==N(d)&&!engine.head().empty();
  need(!resume||engine.get("mode")==N(Normal)||engine.get("mode")==N(Extra),"incompatible queue");
  paper.go(resume?"resume":"study");
 }
 bool isValid(){return paper.page==Finished||engine.current(paper.id,paper.token);}
 string view(){
  if(paper.page==Finished)return "D\t本组结束";
  need(isValid()&&(paper.page==Front||paper.page==Answer),"no current card");
  auto w=engine.card(paper.id);
  bool reverse=engine.get("reverse")=="1";
  if(paper.page==Front)return "F\t"+w[reverse?6:2];
  string answer=w[2]+"    "+w[3]+"\n"+pitchText(w[4])+"  ·  "+posText(w[0],w[5])+"\n"+w[6];
  return "A\t"+answer+"\n\n"+(w[7].empty()?string("暂无例句"):w[7]+"\n"+w[8]);
 }
 bool command(int code){
  if(code==1&&paper.page==Front)paper.go("flip");
  else if(code>=2&&code<=5&&paper.page==Answer)paper.go("g"+N(code-2));
  else return false;
  need(sqlite3_get_autocommit(engine.db)&&paper.page!=Home,"unconfirmed change");
  return true;
 }
};
struct Client {
 unique_ptr<Engine> db;
 unique_ptr<Reader> active;

#ifdef YB_TRIAL
 int lockfd=-1;
 void release(){if(lockfd>=0){close(lockfd);lockfd=-1;}}
 void openTrial(){
  struct stat st{};
  need(lstat(TRIAL_DIR,&st)==0&&S_ISDIR(st.st_mode),"missing trial folder");
  lockfd=open(TRIAL_DIR "/study.id",O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
  char id[16]={};
  need(lockfd>=0&&fstat(lockfd,&st)==0&&S_ISREG(st.st_mode)&&st.st_nlink==1&&
       flock(lockfd,LOCK_EX|LOCK_NB)==0&&read(lockfd,id,sizeof(id))==14&&
       !memcmp(id,"YohakuStudy01\n",14),"locked or wrong marker");
  for(const char *suffix:{"-wal","-shm","-journal"}){
   string path=string(TRIAL_DB)+suffix;
   if(lstat(path.c_str(),&st)==0)need(!strcmp(suffix,"-journal")&&S_ISREG(st.st_mode)&&st.st_nlink==1,"unsafe sidecar");
   else need(errno==ENOENT,"sidecar error");
  }
  int fd=open(TRIAL_DB,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
  unsigned char h[72]={};
  bool ok=fd>=0&&fstat(fd,&st)==0&&S_ISREG(st.st_mode)&&st.st_nlink==1&&st.st_size>=4096&&
       read(fd,h,sizeof(h))==sizeof(h)&&!memcmp(h,"SQLite format 3",16)&&!memcmp(h+68,"YBC1",4);
  if(fd>=0)close(fd);
  need(ok,"not a trial database");
  db=make_unique<Engine>(TRIAL_DB);
 }
#else
 void release(){}
 void openTrial(){throw runtime_error("no approved backend");}
#endif
 bool finish(){
  if(db&&!db->closeForExit())return false;
  active.reset();db.reset();release();return true;
 }
};
}
#include <cstdio>
#include <signal.h>
static bool digits(const string& s){
 return !s.empty() && s.size()<=18 && s.find_first_not_of("0123456789")==string::npos;
}
int main(int argc,char **argv){
 signal(SIGALRM,SIG_DFL);alarm(12);
 const string op=argc>=2?argv[1]:"";
 const bool start=argc==2&&op=="open";
 const bool choose=argc==4&&op=="select"&&digits(argv[2])&&strlen(argv[2])<=3&&digits(argv[3]);
 const bool counts=argc==5&&op=="counts"&&digits(argv[2])&&strlen(argv[2])<=3&&
                      digits(argv[3])&&strlen(argv[3])<=3&&digits(argv[4]);
 const bool next=argc==3&&op=="next"&&digits(argv[2]);
 const bool extra=argc==3&&op=="extra"&&digits(argv[2]);
 const bool grade=argc==5&&op=="grade"&&digits(argv[2])&&digits(argv[3])&&
                  strlen(argv[4])==1&&argv[4][0]>='0'&&argv[4][0]<='3';
 if(!start&&!choose&&!counts&&!next&&!extra&&!grade)return 2;
 Client c;
 try{
  c.openTrial();
  Engine &e=*c.db;
  if(!start)need(e.get("rev")==argv[grade?3:argc-1],"stale");
  int d=e.today();
  if(choose){
   e.choose(num(argv[2]),{});
  }else if(counts){
   e.configure(num(e.get("mask")),e.get("custom"),num(argv[2]),num(argv[3]),
               e.get("reverse")=="1",e.get("gaps"));
  }else if(next||extra){
   need(e.head().empty(),"unfinished group");
   if(extra){
    int limit=num(e.get("new"));
    need(e.get("qd")==N(d)&&limit>0&&e.used(d)>=limit,"extra not available");
   }
  }else if(grade){
   need((e.get("mode")==N(Normal)||e.get("mode")==N(Extra))&&e.current(argv[2],argv[3]),"stale");
   e.grade(argv[2],Grade(argv[4][0]-'0'),argv[3]);
  }
  c.active=make_unique<Reader>(e);
  Reader &r=*c.active;
  if(grade)r.paper.next();
  else if(extra)r.paper.go("extra");
  else r.begin();
  const string daily=e.get("new"), group=e.get("group");
  string prefix="YB4\t"+e.get("mask")+"\t"+e.get("rev")+"\t"+daily+"\t"+group+"\t";
  string out;
  if(r.paper.page==Finished){
   bool fresh=!e.one("SELECT w.id"+e.base()+"AND s.id IS NULL LIMIT 1").empty();
   bool quota=e.used(d)<num(daily);
   bool more=e.dueCount()>0||(quota&&fresh);
   bool add=fresh&&!quota&&num(daily)>0;
   out=prefix+"DONE\t"+N(more)+"\t"+N(add);
  }else{
   string front=r.view().substr(2);
   need(r.command(1),"flip");
   string answer=r.view().substr(2);
   need(front.find_first_of("\t\n\r")==string::npos&&answer.find_first_of("\t\r")==string::npos,"format");
   out=prefix+r.paper.id+"\t"+front+"\t"+answer;
  }
  need(out.size()<=2048&&out.find('\0')==string::npos&&c.finish(),"close");
  out+="\nYB4-END\n";
  return fwrite(out.data(),1,out.size(),stdout)==out.size()&&fflush(stdout)==0 ? 0:4;
 }catch(...){c.finish();return 3;}
}
