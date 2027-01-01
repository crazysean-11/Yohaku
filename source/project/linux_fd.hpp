#pragma once
#if defined(__linux__) || defined(YB_FAKE_UAPI)
#include "candidate.hpp"
#ifndef YB_FAKE_UAPI
#include <sys/signalfd.h>
#include <linux/input.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <sys/stat.h>
#include <csignal>
#endif
namespace kotoba::port {
// Borrowed descriptors only. No discovery, grab, writable mapping or ownership changes.
#ifndef YB_FAKE_UAPI
struct LinuxCalls {
 int control(int fd,unsigned long op,void* p){return ::ioctl(fd,op,p);}
 int wait(int fd){
  pollfd p{fd,POLLIN,0};int n=::poll(&p,1,0);
  if(n<=0)return n;
  if(p.revents==POLLIN)return 1;
  errno=EIO;return -1;
 }
 ssize_t readOne(int fd,void*b,size_t n){return ::read(fd,b,n);}
 bool safe(int fd,bool nonblock){
  struct stat s{};int flags=fcntl(fd,F_GETFL);
  return flags>=0&&(flags&O_ACCMODE)==O_RDONLY&&(!nonblock||(flags&O_NONBLOCK))&&
    fstat(fd,&s)==0&&S_ISCHR(s.st_mode);
 }
};
// No signal handlers installed. A future launcher owns and configures this fd.
inline bool dispatchTermination(int fd,Candidate& client){
 if(fd<0)return false;
 int flags=fcntl(fd,F_GETFL);
 if(flags<0||!(flags&O_NONBLOCK))return false;
 signalfd_siginfo info{};
 if(::read(fd,&info,sizeof(info))!=ssize_t(sizeof(info)))return false;
 if(info.ssi_signo!=SIGTERM&&info.ssi_signo!=SIGHUP&&info.ssi_signo!=SIGINT)return false;
 return client.power(Notice::Terminate);
}
#endif
template<class Sys> struct Evdev final:Input{
 Sys& os;int fd;bool valid=false;
 Evdev(Sys& s,int f):os(s),fd(f){}
 bool axes(Axes&a) override{
  valid=false;
  if(!os.safe(fd,true))return false;
  input_absinfo x{},y{},slots{},id{};
  if(os.control(fd,EVIOCGABS(ABS_MT_POSITION_X),&x)<0||
     os.control(fd,EVIOCGABS(ABS_MT_POSITION_Y),&y)<0||
     os.control(fd,EVIOCGABS(ABS_MT_SLOT),&slots)<0||
     os.control(fd,EVIOCGABS(ABS_MT_TRACKING_ID),&id)<0||
     slots.minimum!=0||slots.maximum<0||slots.maximum>=16||
     x.minimum>=x.maximum||y.minimum>=y.maximum||id.minimum>=id.maximum)return false;
  a={x.minimum,x.maximum,y.minimum,y.maximum,slots.maximum+1};
  valid=true;return true;
 }
 Read next(Event&out) override{
  if(!valid)return Read::Disconnected;
  int n=os.wait(fd);
  if(n<0)return errno==EINTR?Read::Idle:Read::Disconnected;
  if(!n)return Read::Idle;
  input_event ev{};
  auto r=os.readOne(fd,&ev,sizeof(ev));
  if(r<0&&(errno==EINTR||errno==EAGAIN))return Read::Idle;
  if(r!=ssize_t(sizeof(ev)))return Read::Disconnected;
  out={ev.type,ev.code,ev.type==0?0:ev.value};return Read::Record;
 }
 bool allReleased(int n) override{
  if(!valid||n<1||n>16)return false;
  // Linux UAPI EVIOCGMTSLOTS query. Older sysroot lacks the symbolic constant.
  int32_t values[17]={ABS_MT_TRACKING_ID};
  unsigned length=(n+1)*sizeof(values[0]);
#ifdef EVIOCGMTSLOTS
  unsigned long op=EVIOCGMTSLOTS(length);
#else
  unsigned long op=_IOC(_IOC_READ,'E',0x0a,length);
#endif
  if(os.control(fd,op,values)<0)return false;
  for(int i=1;i<=n;i++)if(values[i]!=-1)return false;
  input_absinfo which{};
  return os.control(fd,EVIOCGABS(ABS_MT_SLOT),&which)>=0&&which.value==0&&
         which.minimum==0&&which.maximum==n-1&&os.wait(fd)==0;
 }
};
template<class Sys> bool probeScreen(Sys&os,int fd,Screen&out){
 out={};if(!os.safe(fd,false))return false;
 fb_fix_screeninfo fix{};fb_var_screeninfo v{};
 if(os.control(fd,FBIOGET_FSCREENINFO,&fix)<0||os.control(fd,FBIOGET_VSCREENINFO,&v)<0)return false;
 if(fix.type!=FB_TYPE_PACKED_PIXELS||v.grayscale!=1||v.nonstd||v.bits_per_pixel!=8||
    v.xres!=600||v.yres!=800||v.xres_virtual<v.xres||v.yres_virtual<v.yres||
    v.rotate||v.xoffset||v.yoffset||fix.line_length<v.xres_virtual||
    fix.line_length>4096||fix.smem_len/fix.line_length<v.yres_virtual)return false;
 // Caller must separately verify visual interpretation, gray polarity and panel identity.
 out={v.xres,v.yres,fix.line_length,fix.smem_len,8,0,0,0,true};return true;
}
}
#endif

