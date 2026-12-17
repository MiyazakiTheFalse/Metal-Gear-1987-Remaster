#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGCowardDuckRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace Duck;
    constexpr unsigned cards=B2Drain::Card|B2Drain::Six;
    for(unsigned s=0;s<32;++s){auto r=Restore(s,true,cards);assert(Restore(r,true,cards)==r);
        assert(!Restore(s,false,cards));if(!Has(r,Victory))assert(!Has(r,RescueA)&&!Has(r,RescueB));}
    for(int hz:{30,60,120}){
        Trial t;assert(!t.Begin(0,true)&&t.Begin(Ready,true));
        assert(t.Hit(Contact::Opponent,true,true)==Outcome::Protected);
        for(int i=0;i<hz*3&&t.At==Phase::Covered;++i)t.Step(1./hz,true);
        assert(t.At==Phase::North);
        assert(t.Hit(Contact::Opponent,false,true)==Outcome::Ignore&&t.Hit(Contact::Opponent,true,false)==Outcome::Ignore);
        t.Apply(t.Hit(Contact::Hostage,true,true));assert(t.Failed&&!t.Active&&!t.Credits);
        assert(t.Begin(Ready,true));
        for(int j=0;j<3;++j){
            for(int i=0;i<hz*3&&t.At==Phase::Covered;++i)t.Step(1./hz,true);
            auto hit=t.Hit(Contact::Opponent,true,true);assert(hit==(j==2?Outcome::Finish:Outcome::Credit));t.Apply(hit);
        }
        assert(!t.Active);
    }
    for(int hz:{30,60,120})for(bool visible:{false,true}){
        Trial t;assert(t.Begin(Ready,true));
        assert(!t.ConsumePressure(true,true));
        for(int cycle=0;cycle<4;++cycle){
            while(t.At==Phase::Covered)t.Step(1./hz,true);
            double elapsed=0.;
            while(!t.PressureDue()){assert(t.At!=Phase::Covered&&!t.ConsumePressure(true,true));t.Step(1./hz,true);elapsed+=1./hz;}
            assert(elapsed>=WarningSeconds-1.e-6&&elapsed<=WarningSeconds+1./hz+1.e-6);
            assert(!t.ConsumePressure(false,true)&&t.PressureDue());
            assert(t.ConsumePressure(true,visible)==visible);
            assert(t.PressureUsed&&!t.ConsumePressure(true,true));
            assert(t.Credits==0&&!t.Failed);
            while(t.At!=Phase::Covered){t.Step(1./hz,true);assert(!t.ConsumePressure(true,true));}
        }
        t.Step(.1,false);assert(!t.Active&&!t.PressureDue()&&!t.ConsumePressure(true,true));
        assert(t.Begin(Ready,true)&&!t.PressureUsed);
        while(t.At==Phase::Covered)t.Step(1./hz,true);
        t.Apply(t.Hit(Contact::Opponent,true,true));
        assert(t.Credits==1&&!t.PressureDue()&&!t.ConsumePressure(true,true));
        while(t.At==Phase::Covered)t.Step(1./hz,true);
        t.Apply(t.Hit(Contact::Hostage,true,true));
        assert(t.Failed&&!t.PressureDue()&&!t.ConsumePressure(true,true));
    }
    unsigned s=Ready;assert(Rescue(s,0)==s);
    assert(!Keycards::Commit(s,s|Victory,[]{return false;})&&s==Ready);
    assert(Keycards::Commit(s,s|Victory,[]{return true;}));
    assert(!Keycards::Commit(s,Rescue(s,0),[]{return false;}));
    assert(Keycards::Commit(s,Rescue(s,1),[]{return true;}));
    assert(Keycards::Commit(s,Rescue(s,0),[]{return true;})&&s==15);
    assert(Rescue(s,0)==s);static_assert(Local(65200,0,289)&&!Local(65200,0,-11));
}
