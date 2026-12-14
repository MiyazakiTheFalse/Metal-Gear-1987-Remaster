#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGOpeningRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGVentilationRules.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>
int main(){
 using namespace Opening;
 unsigned n=0,old=0;
 for(unsigned s=0;s<512;++s){if(!Valid(s))continue;++n;if(s<64)++old;
  for(auto bit:{Brief,Weapon,Card1,Card2,Ration,Intel,GasMask,VentOff,GasRation}){
   const auto t=Acquire(s,bit);assert(Valid(t));assert((s&t)==s);assert(Acquire(t,bit)==t);
   if(bit==GasMask||bit==VentOff||bit==GasRation){assert(Gate1(s)==Gate1(t));assert(Gate2(s)==Gate2(t));assert(CanCapture(s)==CanCapture(t));if(!Gate1(s))assert(t==s);}
  }
 }
 assert(old==15&&n==71);
 assert(Ventilation::InGas(-6200,-1750));assert(!Ventilation::InGas(-6700,-1200));assert(!Ventilation::InGas(-6980,-650));
 for(float hz:{30.f,60.f,120.f}){
  float e=0,total=0;int first=0;const float dt=1.f/hz;
  for(int i=1;i<=int(hz*5);++i){auto d=Ventilation::Step(e,dt,true);if(d&&!first)first=i;total+=d;}
  assert(first*dt>=1.249f&&first*dt<=1.25f+dt+.001f);assert(total==32.f);
  assert(Ventilation::Step(e,dt,false)==0&&e==0); // mask, isolation or exit
  for(int i=0;i<int(hz*.5f);++i)assert(Ventilation::Step(e,dt,true)==0);
  assert(Ventilation::Step(e,std::numeric_limits<float>::infinity(),true)==0);
  assert(Ventilation::Step(e,dt,false)==0&&e==0);
  std::printf("%.0f Hz: first pulse %.3fs; damage %.0f over 5s\n",hz,first*dt,total);
 }
 std::printf("%u legal opening states, %u legacy states; passed\n",n,old);
}
