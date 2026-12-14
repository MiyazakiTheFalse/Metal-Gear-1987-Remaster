#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGOpeningRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGUpperWingRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBossRosterRules.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
int main(){
    using namespace Opening;
    assert(Acquire(0,Weapon)==0&&!CanCapture(0));
    unsigned s=Acquire(0,Brief);
    assert(s==1&&Acquire(s,Brief)==s);
    assert(Acquire(s,Card2)==s&&!Gate1(s));
    s=Acquire(s,Card1);assert(!Gate1(s));
    s=Acquire(s,Weapon);assert(Gate1(s)&&!Gate2(s));
    s=Acquire(s,Card2);assert(CanCapture(s)&&Gate2(s));
    assert(CanCapture(Acquire(s,Ration))&&CanCapture(Acquire(s,Intel)));
    unsigned legal=0;
    for(unsigned i=0;i<64;++i)if(Valid(i)){
        ++legal;
        for(auto bit:{Brief,Weapon,Card1,Card2,Ration,Intel}){
            auto n=Acquire(i,bit);assert(Valid(n));assert((n&i)==i);assert(Acquire(n,bit)==n);
        }
    }
    assert(legal==15);
    namespace U=UpperWing;
    assert(U::Next(0,U::KidDefeated)==0&&U::Next(0,U::Parachute)==0);
    auto u=U::Next(0,U::Infrared);u=U::Next(u,U::Blast);
    assert(U::Prepared(u));assert(U::Next(u,U::Parachute)==u);
    u=U::Next(u,U::KidDefeated);assert(U::Has(u,U::KidDefeated));
    u=U::Next(u,U::Parachute);assert(U::Valid(u)&&U::Has(u,U::Parachute));
    assert(U::Next(u,U::PowerOff)==31);
    assert(U::CrossesBeam(13800,0,13900,0));
    assert(U::CrossesBeam(14000,0,13700,0));
    assert(!U::CrossesBeam(13700,500,14000,500));
    assert(!U::CrossesBeam(13700,0,13800,0));
    assert(U::InHazard(13400,0)&&!U::InHazard(13400,600));
    assert(U::RoofReady(u)&&!U::RoofReady(0));
    assert(U::InRoofBlast(18400,0)&&!U::InRoofBlast(18400,500));
    assert(!U::InRoofBlast(17800,0)&&!U::InRoofBlast(19000,0));
    assert(U::RoofExposureDamage(true)==0.f&&U::RoofExposureDamage(false)==8.f);
    using namespace BossRoster;
    for(float hz:{30.f,60.f,120.f}){
        State fight(Id::MachinegunKid);
        Input in;in.Engaged=in.Observed=in.SafeRoute=in.ExposureClear=true;
        for(int hit=0;hit<4;++hit){
            while(fight.Current==Phase::Recover)fight.Step(1.f/hz,in);
            for(int j=0;j<2000&&fight.Current!=Phase::Recover;++j){
                assert(!fight.Credit(in,true));
                fight.Step(1.f/hz,in);
            }
            assert(fight.Current==Phase::Recover);
            auto blocked=in;blocked.ExposureClear=false;
            assert(!fight.Credit(blocked,true));
            assert(fight.Credit(in,true)&&!fight.Credit(in,true));
        }
        assert(fight.Done());
    }
    std::puts("Opening, upper-wing and Machinegun Kid state tests passed");
}
