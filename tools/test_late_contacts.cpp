#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGLateContactRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <initializer_list>
#include <queue>
#include <vector>
#include <cmath>
int main(){
    using namespace LateContact;
    for(unsigned raw=0;raw<64;++raw)for(unsigned works=0;works<128;++works)for(bool admitted:{false,true}){
        const auto s=Restore(raw,admitted,works);
        assert(Restore(s,admitted,works)==s);
        if(!admitted||!B2Drain::Has(works,B2Drain::Card)||raw>=32)assert(s==0);
        if(Has(s,Request))assert(B2Drain::Has(works,B2Drain::Six));
        if(Has(s,Reported))assert(Has(s,Released)&&Has(s,Request));
        if(Has(s,Released))assert(Has(s,Request));
        if(Has(s,LinkOpen))assert(Has(s,Released));
        for(auto a:{Action::None,Action::Inspect,Action::Speak,Action::Release,Action::UnlockLink}){
            assert(Next(s,a,admitted,works,false,true)==s);
            assert(Next(s,a,admitted,works,true,false)==s);
        }
    }
    constexpr unsigned cards=B2Drain::Card|B2Drain::Six;
    for(unsigned raw=0;raw<64;++raw)for(unsigned works=0;works<128;++works)for(unsigned bits=0;bits<8;++bits){
        const bool campaign=bits&1,admitted=bits&2,eight=bits&4;
        const unsigned valid=Restore(raw,admitted,works);
        const auto expected=!campaign?Briefing::Ready:!Has(valid,Request)?Briefing::FindScientist:!Has(valid,Released)?Briefing::ReleaseEllen:!Has(valid,Reported)?Briefing::ReturnReport:eight?Briefing::Ready:Briefing::CardEight;
        assert(SurveyBriefing(campaign,raw,admitted,works,eight)==expected);
    }
    static_assert(SurveyBriefing(true,Request|Released|Reported,true,cards,true)==Briefing::Ready);
    static_assert(SurveyBriefing(true,Request|Released,true,cards,true)==Briefing::ReturnReport);
    static_assert(SurveyBriefing(true,Reported,true,cards,true)==Briefing::FindScientist);
    unsigned state=0,disk=0;
    auto use=[&](Action a,unsigned works,bool success){
        const unsigned next=Next(state,a,true,works,true,true);
        return Keycards::Commit(state,next,[&]{if(success)disk=state;return success;});
    };
    assert(!use(Action::Release,cards,true)&&!use(Action::Speak,B2Drain::Card,true));
    assert(!use(Action::Inspect,B2Drain::Card,false)&&!state);
    assert(use(Action::Inspect,B2Drain::Card,true)&&state==Note);
    assert(!use(Action::Speak,cards,false)&&state==Note);
    assert(use(Action::Speak,cards,true)&&state==(Note|Request));
    assert(!use(Action::Speak,cards,true)&&!use(Action::Release,cards,false));
    assert(use(Action::Release,cards,true)&&state==(Note|Request|Released));
    assert(!use(Action::Release,cards,true)&&!use(Action::Speak,cards,false));
    assert(use(Action::Speak,cards,true)&&state==15&&disk==state);
    assert(!use(Action::Speak,cards,true)&&!use(Action::Release,cards,true));
    assert(!use(Action::UnlockLink,cards,false)&&state==15);
    assert(use(Action::UnlockLink,cards,true)&&state==31&&disk==31);
    assert(!use(Action::UnlockLink,cards,true));
    assert(Restore(disk,true,cards)==disk&&Restore(disk,true,B2Drain::Card)==Note);
    static_assert(B1Contact(17000,-540,-11)&&!B1Contact(17000,-540,289));
    static_assert(LabContact(45400,540,289)&&!LabContact(45400,540,-11));
    static_assert(!LabContact(46000,540,289)&&!B1Contact(16600,-540,-11));
    unsigned roof=RoofJourney::Landed|RoofJourney::Card4,works=cards;
    const auto before=roof;bool moved=false;
    assert(LinkAllowed(state,true,roof,works,true,true,true,true));
    assert(!LinkAllowed(state&~unsigned(LinkOpen),true,roof,works,true,true,true,true));
    assert(!LinkAllowed(state,true,roof,works,false,true,true,true));
    assert(!Transfer(roof,works,true,[&]{return false;},[&]{assert(false);return true;},[&]{assert(false);}));
    assert(!Transfer(roof,works,true,[&]{moved=true;return true;},[&]{assert(B2Drain::Has(works,B2Drain::OnSecond));return false;},[&]{moved=false;}));
    assert(!moved&&roof==before&&works==cards);
    assert(Transfer(roof,works,true,[]{return true;},[]{return true;},[]{assert(false);}));
    assert(LinkAllowed(state,true,roof,works,false,true,true,true));
    assert(Transfer(roof,works,false,[]{return true;},[]{return true;},[]{assert(false);}));
    assert(roof==before&&works==cards);
    static_assert(AtAnchor(17400,-400,-11,false)&&AtAnchor(42800,400,289,true));
    static_assert(!AtAnchor(42800,400,-11,true));
    // Conservative local path from the cleared barracks threshold to the optional contact.
    using B2Drain::Point;
    auto valid=[](Point p){
        if(p.X<16780||p.X>17680||std::abs(p.Y)>900)return false;
        for(const auto& B:UpperWing::Blocks)if(std::abs(p.X-B.X)<=B.W/2+35&&std::abs(p.Y-B.Y)<=B.D/2+35)return false;
        return !(std::abs(p.X-Ellen.X)<=70&&std::abs(p.Y-Ellen.Y)<=70)&&!(std::abs(p.X-WestLink.X)<=70&&std::abs(p.Y-WestLink.Y)<=70);
    };
    auto reach=[&](Point a,Point b){
        std::queue<Point> q;q.push(a);std::vector<bool> seen(46*91);
        while(!q.empty()){const auto p=q.front();q.pop();if(!valid(p))continue;
            if(p.X==b.X&&p.Y==b.Y)return true;
            const auto i=(p.X-16780)/20*91+(p.Y+900)/20;
            if(seen.at(i))continue;
            seen[i]=true;q.push({p.X+20,p.Y});q.push({p.X-20,p.Y});q.push({p.X,p.Y+20});q.push({p.X,p.Y-20});
        }return false;
    };
    assert(reach({16800,0},{17000,-540})&&reach({17000,-540},{16800,0}));
    assert(reach({17000,-540},{17400,-540})&&reach({17400,-400},{16800,0}));
}
