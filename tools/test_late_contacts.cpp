#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGLateContactRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace LateContact;
    for(unsigned raw=0;raw<32;++raw)for(unsigned works=0;works<128;++works)for(bool admitted:{false,true}){
        const auto s=Restore(raw,admitted,works);
        assert(Restore(s,admitted,works)==s);
        if(!admitted||!B2Drain::Has(works,B2Drain::Card)||raw>=16)assert(s==0);
        if(Has(s,Request))assert(B2Drain::Has(works,B2Drain::Six));
        if(Has(s,Reported))assert(Has(s,Released)&&Has(s,Request));
        if(Has(s,Released))assert(Has(s,Request));
        for(auto a:{Action::None,Action::Inspect,Action::Speak,Action::Release}){
            assert(Next(s,a,admitted,works,false,true)==s);
            assert(Next(s,a,admitted,works,true,false)==s);
        }
    }
    constexpr unsigned cards=B2Drain::Card|B2Drain::Six;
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
    assert(Restore(disk,true,cards)==disk&&Restore(disk,true,B2Drain::Card)==Note);
    static_assert(B1Contact(17000,-540,-11)&&!B1Contact(17000,-540,289));
    static_assert(LabContact(45400,540,289)&&!LabContact(45400,540,-11));
    static_assert(!LabContact(46000,540,289)&&!B1Contact(16600,-540,-11));
}
