#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGTX55SurveyRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGLateContactRules.h"
#include <cassert>
#include <algorithm>
#include <initializer_list>
#include <limits>
int main(){
    using namespace TX55;
    constexpr unsigned cards=B2Drain::Card|B2Drain::Six;
    for(unsigned s=0;s<32;++s){
        auto r=Restore(s,true,cards);assert(Restore(r,true,cards)==r);
        assert(!Restore(s,false,cards)&&!Restore(s,true,B2Drain::Card));
        if(!Has(r,Brief))assert(!r);
        for(unsigned i=0;i<4;++i)for(unsigned p=0;p<4;++p){
            assert(Record(r,i,p,false,true,true)==r);
            assert(Record(r,i,p,true,false,true)==r);
            assert(Record(r,i,p,true,true,false)==r);
            const auto n=Record(r,i,p,true,true,true);
            if(i>=3||p>=3||!Has(r,Brief)||Display(p,i)!=Required[i])assert(n==r);
        }
    }
    // Legacy observations remain durable, but new campaign actions need the earned report.
    unsigned contacts=0,oldSurvey=Brief|North;
    auto mayRead=[&]{return LateContact::SurveyBriefing(true,contacts,true,cards,true)==LateContact::Briefing::Ready;};
    assert(!mayRead()&&Restore(oldSurvey,true,cards)==oldSurvey);
    for(auto action:{LateContact::Action::Speak,LateContact::Action::Release,LateContact::Action::Speak}){
        const auto next=LateContact::Next(contacts,action,true,cards,true,true);
        assert(!Keycards::Commit(contacts,next,[]{return false;})&&!mayRead());
        assert(Keycards::Commit(contacts,next,[]{return true;}));
    }
    assert(mayRead()&&Restore(oldSurvey,true,cards)==oldSurvey);
    for(unsigned survey=0;survey<32;++survey)for(unsigned flags=0;flags<128;++flags){
        const bool disabled=flags&1,campaign=flags&2,brief=flags&4,local=flags&8,calm=flags&16,visible=flags&32;
        assert(RestoreDisabled(disabled,campaign,brief,survey)==(disabled&&campaign&&brief&&survey==15));
        assert(CanDisable(disabled,campaign,brief,survey,local,calm,visible)==(!disabled&&campaign&&brief&&survey==15&&local&&calm&&visible));
    }
    bool disabled=false;
    assert(CanDisable(disabled,true,true,15,true,true,true));
    assert(!Keycards::Commit(disabled,true,[]{return false;})&&!disabled);
    assert(Keycards::Commit(disabled,true,[]{return true;})&&disabled);
    assert(!CanDisable(disabled,true,true,15,true,true,true));
    assert(!RestoreDisabled(true,false,true,15)&&!RestoreDisabled(true,true,false,15));
    unsigned order[]={0,1,2};
    do{
        unsigned s=ReadChart(0,true,true);assert(s==Brief);
        for(auto i:order){
            unsigned p=0;while(Display(p,i)!=Required[i])++p;
            auto n=Record(s,i,p,true,true,true);auto before=s;
            assert(!Keycards::Commit(s,n,[]{return false;})&&s==before);
            assert(Keycards::Commit(s,n,[]{return true;}));
            assert(Record(s,i,p,true,true,true)==s);
        }
        assert(Complete(s)&&Restore(s,true,cards)==s);
    }while(std::next_permutation(order,order+3));
    for(int hz:{30,60,120}){
        Cycle c;for(int i=0;i<hz*3;++i)c.Step(1./hz,true);assert(c.Phase==1);
        c.Step(std::numeric_limits<double>::quiet_NaN(),true);assert(c.Phase==1);
        c.Step(1.,false);assert(c.Phase==0&&c.Left==3.);
    }
    // Sculpture is constrained to the existing blocked island, not the walkways,
    // chart, approach or east observation station.
    bool islandExists=false;
    for(auto r:B2Drain::SecondWalls)
        if(r.X==Island.X&&r.Y==Island.Y&&r.W==Island.W&&r.D==Island.D)islandExists=true;
    assert(islandExists&&ValidReveal());
    int top=0;
    for(auto p:RevealParts){
        assert(InsideIsland(p));
        top=std::max(top,p.Z+p.H/2);
        for(auto s:Stations){
            const int x=Island.X+p.X,y=Island.Y+p.Y;
            assert(s.X+35<x-p.W/2||s.X-35>x+p.W/2||
                   s.Y+35<y-p.D/2||s.Y-35>y+p.D/2);
        }
    }
    assert(top>=800&&top<=850);
    static_assert(!InsideIsland({0,380,300,100,100,100,Finish::Dark}));
    static_assert(Local(69000,0,289)&&!Local(69000,0,-11)&&!Local(68599,0,289));
}
