#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGWardrobeRules.h"
#include <cassert>
#include <initializer_list>
int main(){
 using namespace Wardrobe;
 for(int hz:{30,60,120}){
  State s; assert(!s.Start(Maintenance,true)); assert(s.Acquire()&&!s.Acquire());
  assert(!s.Start(Maintenance,false)); assert(s.Start(Maintenance,true));
  assert(!s.Start(Maintenance,true)); assert(s.Tick(.2f,false)==-1&&s.Worn==Field);
  assert(s.Start(Maintenance,true)); for(int i=0;i<hz;++i)assert(s.Tick(1.f/hz,true)==0);
  for(int i=0;i<hz+2;++i)s.Tick(1.f/hz,true);
  assert(s.Worn==Maintenance&&s.Remaining==0.f);
  assert(s.Start(Field,true)); assert(s.Tick(3.f,true)==1&&s.Worn==Field);
  s.Restore(false,Maintenance);assert(s.Worn==Field);s.Restore(true,255);assert(s.Worn==Field);
  s.Restore(true,Maintenance);assert(s.Worn==Maintenance);
 }
 assert(Industrial(3000,0)&&!Industrial(900,0)&&!Industrial(3800,-1500));
 assert(Recognition(1,true,true,true,true,300)<1);
 assert(Recognition(1,true,true,true,true,200)==1);
 assert(Recognition(1,true,true,false,true,300)==1);
 assert(Recognition(1,true,true,true,false,300)==1);
 assert(Recognition(1,true,false,true,true,300)==1);
}
