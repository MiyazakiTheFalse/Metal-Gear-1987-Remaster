#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGCodecExpansion.h"
#include <cassert>
#include <cstring>
#include <initializer_list>
int main(){
    using namespace CodecExpansion;
    for(int hz:{30,60,120}){
        IncomingCall call;const float dt=1.f/hz;
        for(int i=0;i<hz*3;++i)assert(!call.Step(dt,true,false)&&!call.Visible());
        assert(call.Step(dt,true,true)&&call.Visible());
        for(int i=0;i<hz*6;++i)assert(!call.Step(dt,true,true));
        assert(!call.Visible()&&call.Offered);
        assert(!call.Step(dt,false,true)&&!call.Step(dt,true,true));
        IncomingCall answered;answered.Answer(true);assert(!answered.Step(dt,true,true));
        IncomingCall interrupted;assert(interrupted.Step(dt,true,true));assert(!interrupted.Step(dt,true,false)&&!interrupted.Visible());
        assert(!interrupted.Step(dt,true,true));
        IncomingCall manual;manual.Answer(false);assert(manual.Step(dt,true,true));
    }
    for(unsigned m=0;m<64;++m)
        assert(PackingAside(m&1,m&2,m&4,m&8,m&16,m&32)==(m==63));
    static_assert(PackingLocal(-7890,2660,489));
    static_assert(!PackingLocal(-7890,2660,-11)&&!PackingLocal(8700,500,-11));
    static_assert(!PackingLocal(-8010,2660,489)&&!PackingLocal(-7510,2660,489));
    assert(std::strstr(PackingDialogue,"SNAKE: This box is marked empty."));
    Evidence late;late.lateLocal=true;late.lateRequest=true;
    assert(Select(late)==Context::LateRequest);
    late.lateReleased=true;assert(Select(late)==Context::LateReleased);
    late.lateLink=true;assert(Select(late)==Context::LateLink);
    late.lateReported=true;assert(Select(late)==Context::LateReported);
    late.lateLocal=false;assert(Select(late)==Context::None);
    Evidence brief;brief.atCourt=true;brief.tx=true;brief.briefingNeeded=true;
    assert(Select(brief)==Context::LateMeet);
    brief.lateRequest=true;assert(Select(brief)==Context::LateRequest);
    brief.lateReleased=true;assert(Select(brief)==Context::LateReleased);
    brief.lateLink=true;assert(Select(brief)==Context::LateLink);
    brief.briefingNeeded=false;brief.lateReported=true;assert(Select(brief)==Context::TxChart);
    brief.txCampaign=true;brief.txChart=true;brief.txComplete=true;assert(Select(brief)==Context::TxConfirm);
    brief.txDisabled=true;assert(Select(brief)==Context::TxOffline);
    brief.txCampaign=false;assert(Select(brief)==Context::TxComplete);
    for(unsigned n=1;n<unsigned(Context::Count);++n){
        const auto c=Context(n);
        const auto& r=Read(c);
        assert(Reply(c,true,true)==r.Resistance&&Reply(c,true,false)==r.Resistance);
        assert(Reply(c,false,false)==r.Command);
        const bool stale=c==Context::TankSecure||c==Context::CourtSearch||c==Context::B2Receiving||c==Context::Held||c==Context::Six;
        assert(Reply(c,false,true)==(stale?Read(Context::LateRequest).Command:r.Command));
        assert(!std::strstr(Reply(c,false,true),"Find the scientist"));
        assert(!std::strstr(Reply(c,false,true),"looking for the scientist"));
    }
    // A fresh call after a committed refusal must stay silent, even when
    // crossing a local advice boundary or returning from a failed escape.
    for(unsigned mask=0;mask<256;++mask){
        Evidence e;
        e.atCourt=true;e.finalDirective=true;e.finalRefused=true;
        e.flooded=mask&1;e.duck=mask&2;e.tx=mask&4;e.escape=mask&8;
        e.lateLocal=mask&16;e.briefingNeeded=mask&32;e.works=mask&64;e.finalEscape=mask&128;
        assert(Select(e)==(e.finalEscape?Context::FinalEscape:Context::FinalSilent));
        assert(std::strcmp(Read(Select(e)).Command,"[No response from HQ.]")==0);
        e.finalRefused=false;
        assert(Select(e)==Context::FinalDirective);
    }
    Evidence finale;finale.finalDirective=true;assert(Select(finale)==Context::FinalDirective);finale.finalRefused=true;assert(Select(finale)==Context::FinalSilent);finale.finalEscape=true;assert(Select(finale)==Context::FinalEscape);finale.opening=true;assert(Select(finale)==Context::None);
    Evidence survey;survey.atCourt=true;survey.survey=true;
    assert(Select(survey)==Context::SurveyApproach);
    survey.surveySeen=true;assert(Select(survey)==Context::SurveyRead);
    survey.surveyArrival=true;assert(Select(survey)==Context::SurveyArrival);
    survey.opening=true;assert(Select(survey)==Context::None);
    for(unsigned n=0;n<2048;++n){
        Evidence e;
        e.atCourt=true;e.works=true;
        e.flooded=bool(n&1);e.floodGear=bool(n&2);e.floodExit=bool(n&4);
        e.duck=bool(n&8);e.duckWon=bool(n&16);e.duckReleased=bool(n&32);
        e.tx=bool(n&64);e.txChart=bool(n&128);e.txComplete=bool(n&256);
        e.escape=bool(n&512);e.escapeComplete=bool(n&1024);
        const auto c=Select(e);
        if(e.flooded)assert(c==(e.floodExit?Context::FloodedExit:e.floodGear?Context::FloodedGear:Context::FloodedSearch));
        else if(e.duck)assert(c==(!e.duckWon?Context::DuckObserve:e.duckReleased?Context::DuckClear:Context::DuckRelease));
        else if(e.tx)assert(c==(!e.txChart?Context::TxChart:e.txComplete?Context::TxComplete:Context::TxRecord));
        else if(e.escape)assert(c==(e.escapeComplete?Context::EscapeComplete:Context::EscapeObserve));
        else assert(c==Context::Works);
        e.atCourt=false;assert(Select(e)==Context::None);
        e.atCourt=true;e.opening=true;assert(Select(e)==Context::None);
    }
    for(unsigned n=unsigned(Context::FloodedSearch);n<unsigned(Context::Count);++n){
        const auto& r=Read(Context(n));
        assert(*r.Id&&std::strncmp(r.Resistance,"SCHNEIDER:",10)==0);
        if(Context(n)==Context::FinalSilent||Context(n)==Context::FinalEscape)
            assert(std::strcmp(r.Command,"[No response from HQ.]")==0);
        else assert(std::strncmp(r.Command,"BIG BOSS:",9)==0);
    }
    for(unsigned n=0;n<16384;++n){
        Evidence e{bool(n&1),bool(n&2),bool(n&4),bool(n&8),bool(n&16),bool(n&32),bool(n&64),bool(n&128),bool(n&256),bool(n&512),bool(n&1024),bool(n&2048),bool(n&4096),bool(n&8192)};
        auto c=Select(e);
        if(e.opening)assert(c==Context::None);
        else if(e.atCourt)assert(c==(e.b2?(e.b2Inside?Context::B2Receiving:Context::B2Approach):e.tank?(e.tankWon?Context::TankSecure:Context::TankObserve):e.desert?Context::DesertSurvey:e.card4?Context::CourtSecure:Context::CourtSearch));
        else if(!e.roofReady)assert(c==Context::None);
        if(c!=Context::None){
            const auto& r=Read(c);assert(*r.Id);
            assert(std::strncmp(r.Resistance,"SCHNEIDER:",10)==0);
            assert(std::strncmp(r.Command,"BIG BOSS:",9)==0);
        }
    }
}
