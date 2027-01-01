#pragma once
// Application-owned protocol. No OS event numbers, disk paths, GPIOs or launcher calls.
// Only synthetic hosts have an implementation. The device backend is deliberately absent.
namespace yb {
enum class Volume : unsigned { Unknown, SharedFat32, PrivateUnverified, MacFixture };
enum class Host : unsigned { Unknown, Kindle, MacTest };
enum class Phase : unsigned { Closed, Reading, Quiescing, Released, Returned, Blocked };
enum class Decision : unsigned { Refuse, EnterFixture, Continue, Drain, ReturnPending, Returned };
struct Gate {
 Phase phase=Phase::Closed;
 Host owner=Host::Unknown;
 bool input()const{return phase==Phase::Reading&&owner==Host::MacTest;}
 Decision request(Host,Volume,bool manual,bool launcher,bool stockReady,bool rescue,bool usb);
 Decision stop();
 Decision closed(bool dbClosed,bool inputReleased,bool frameReleased);
 Decision acknowledge(bool stockVisible);
};
struct Rect {unsigned x,y,w,h;};
// Copy only to a synthetic buffer with explicit stride. No framebuffer mapping.
bool copyGray(const unsigned char*src,unsigned sourceBytes,unsigned char*dst,
              unsigned capacity,unsigned stride,Rect r);
}
