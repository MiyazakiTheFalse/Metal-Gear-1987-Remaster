#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGSnakePerformance.h"
#include <cassert>
#include <cstring>
#include <iostream>
using namespace SnakePerformance;
int main(){
 Input in; assert(Resolve(in).State==Beat::Observe);
 in.ViewYaw=90;assert(Resolve(in).HeadYaw==28);
 in.ViewYaw=-90;assert(Resolve(in).HeadYaw==-28);
 in.Speed=200;assert(Resolve(in).State==Beat::Walk);
 in.Sprint=true;assert(Resolve(in).State==Beat::Run);
 in.Aim=true;assert(Resolve(in).State==Beat::Aim&&Resolve(in).HeadYaw==0);
 in.Crouch=true;assert(Resolve(in).State==Beat::Crouch);
 in.Cover=true;assert(Resolve(in).State==Beat::Cover);
 in.Peek=true;assert(Resolve(in).State==Beat::Peek);
 in.Prone=true;assert(Resolve(in).State==Beat::Prone&&Resolve(in).Lean==0&&Resolve(in).HeadYaw==0);
 in.Recoil=1;assert(Resolve(in).State==Beat::Fire&&Resolve(in).Lean==0);
 in.Prone=false;in.Evading=true;assert(Resolve(in).State==Beat::Evade);
 in.Hurt=1;assert(Resolve(in).State==Beat::Hurt);
 in.Down=true;assert(Resolve(in).State==Beat::Down&&Resolve(in).Lean==0);
 in={};in.Radio=true;assert(Resolve(in).State==Beat::Radio);
 in.Speed=100;assert(Resolve(in).State==Beat::Walk);
 in.Change=true;assert(Resolve(in).State==Beat::Change);
 in.Knock=true;assert(Resolve(in).State==Beat::Knock);
 in.Melee=true;assert(Resolve(in).State==Beat::Melee);
 for(int i=0;i<16;i++)assert(std::strlen(Name(static_cast<Beat>(i)))>0);
 std::cout<<"Snake performance state, precedence and gaze tests passed\n";
}
