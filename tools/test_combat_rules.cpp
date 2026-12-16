#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGCombatRules.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){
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
