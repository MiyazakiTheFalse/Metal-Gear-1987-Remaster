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
    unsigned s=Ready;assert(Rescue(s,0)==s);
    assert(!Keycards::Commit(s,s|Victory,[]{return false;})&&s==Ready);
    assert(Keycards::Commit(s,s|Victory,[]{return true;}));
    assert(!Keycards::Commit(s,Rescue(s,0),[]{return false;}));
    assert(Keycards::Commit(s,Rescue(s,1),[]{return true;}));
    assert(Keycards::Commit(s,Rescue(s,0),[]{return true;})&&s==15);
    assert(Rescue(s,0)==s);static_assert(Local(65200,0,289)&&!Local(65200,0,-11));
}
