#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGCombatRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFailureRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGRestraintRules.h"
#include <cassert>
#include <limits>
#include <cstdio>
#include <initializer_list>
int main(){
 for(int rate:{30,60,120}){
  using namespace Restraint;
  State s;float dt=1.f/rate;
  assert(s.Hit(35)==Event::None&&s.Meter==35);
  for(int i=0;i<rate*2;++i)s.Step(dt,true);
  assert(s.Meter==0.f&&!s.Incapacitated());
  assert(s.Hit(35)==Event::None);s.Step(.35f,true);
  assert(s.Hit(35)==Event::None);s.Step(.35f,true);
  assert(s.Hit(40)==Event::Knockout&&s.Incapacitated());
  assert(s.Hit(100)==Event::None&&s.Left==DownSeconds);
  assert(s.Step(std::numeric_limits<float>::quiet_NaN(),true)==Event::None&&s.Left==DownSeconds);
  for(int i=0;i<rate*23;++i)assert(s.Step(dt,true)==Event::None);
  assert(s.At==Phase::Down&&s.Left>0.f);
  for(int i=0;i<rate*3;++i)assert(s.Step(dt,false)==Event::None);
  assert(s.At==Phase::Down&&s.Left==0.f);
  assert(s.Step(dt,true)==Event::BeginRise&&s.At==Phase::Rising);
  assert(s.Hit(100)==Event::None&&s.Left==RiseSeconds);
  int recovered=0;for(int i=0;i<rate*2;++i)recovered+=s.Step(dt,true)==Event::Recovered;
  assert(recovered==1&&!s.Incapacitated()&&s.Meter==0.f);
 }

 for(unsigned mask=0;mask<8;++mask){
  auto cause=Failure::Classify(mask&1,mask&2,mask&4);
  assert((cause==Failure::Reason::None)==(mask==0));
  Failure::Flow f;assert(!f.Confirm());assert(f.Start(cause)==(mask!=0));
  if(mask){assert(!f.Start(Failure::Reason::Life));assert(f.Selected==Failure::Choice::Continue);
   f.Navigate();assert(f.Selected==Failure::Choice::Exit);f.Navigate();
   assert(f.Confirm()&&!f.Confirm());f.Navigate();assert(f.Selected==Failure::Choice::Continue);}
 }

 for(float hz:{30.f,60.f,120.f}){
  Combat::Evade e;float dt=1/hz,t=0,travel=0,v=0;
  assert(!e.Start(false));assert(e.Start(true));assert(!e.Start(true));
  while(e.Running()){
   t+=dt;if(e.Step(dt))break;
   v=std::min(Combat::EvadeSpeed,v+Combat::EvadeAcceleration*dt);travel+=v*dt;
  }
  // Conservative timing approximation, not actual CharacterMovement physics.
  travel-=Combat::EvadeSpeed*dt;
  assert(t>=Combat::EvadeSeconds-.0001f&&t<=Combat::EvadeSeconds+dt+.0001f);
  assert(travel>160.f&&t+.3f<1.15f);
  assert(!e.Start(true));while(e.Cooldown>0)e.Step(dt);
  assert(e.Start(true));e.Cancel();assert(!e.Running()&&!e.Start(true));
  std::printf("%.0f Hz: active %.3fs; conservative idealised travel %.1f cm\n",hz,t,travel);
 }
 static_assert(Combat::ShotDamage(false,true)==100.f&&Combat::ShotDamage(true,true)==60.f);
 static_assert(Combat::ShotDamage(false,false)==100.f&&Combat::ShotDamage(true,false)==100.f);
 static_assert(Combat::MeleeContact(100,0,.8));
 static_assert(!Combat::MeleeContact(100,110,.8)&&!Combat::MeleeContact(100,-110,.8));
 static_assert(!Combat::MeleeContact(19,0,1)&&!Combat::MeleeContact(165,0,1)&&!Combat::MeleeContact(100,0,.57));
 for(unsigned i=0;i<64;++i)assert(Combat::CanMelee(i&1,i&2,i&4,i&8,i&16,i&32)==(i==3));
 assert(!Combat::Engaged(false,6800,0));assert(Combat::Engaged(true,6800,0));
 assert(!Combat::Engaged(true,6740,0));assert(!Combat::Engaged(true,8000,960));
 assert(Combat::MuzzleBlocked(true,true,false));assert(!Combat::MuzzleBlocked(true,true,true));
 assert(Combat::MuzzleBlocked(false,true,false));assert(!Combat::MuzzleBlocked(false,false,false));
}
