#pragma once
// Pure platform policy only. No OS interception, no launch or restart commands.
// A future adapter must durably save the decision before it may run the UI.
namespace kotoba {
struct LaunchPolicy {
 bool enabled=false,unfinished=false,stayStock=false;
 bool request(bool newBoot,bool manual,bool stockReady,bool storageSafe){
  if(newBoot)stayStock=false;
  if(unfinished){enabled=false;stayStock=true;unfinished=false;return false;}
  if(!stockReady||!storageSafe||(!manual&&(!enabled||stayStock)))return false;
  unfinished=true;return true;
 }
 void returned(){unfinished=false;stayStock=true;}
 void crashed(){enabled=false;unfinished=false;stayStock=true;}
};
}
