#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGCodecExpansion.h"
#include <cassert>
#include <cstring>
int main(){
    using namespace CodecExpansion;
    Evidence late;late.lateLocal=true;late.lateRequest=true;
    assert(Select(late)==Context::LateRequest);
    late.lateReleased=true;assert(Select(late)==Context::LateReleased);
    late.lateLink=true;assert(Select(late)==Context::LateLink);
    late.lateReported=true;assert(Select(late)==Context::LateReported);
    late.lateLocal=false;assert(Select(late)==Context::None);
    Evidence survey;survey.atCourt=true;survey.survey=true;
    assert(Select(survey)==Context::SurveyApproach);
    survey.surveySeen=true;assert(Select(survey)==Context::SurveyRead);
    survey.surveyArrival=true;assert(Select(survey)==Context::SurveyArrival);
    survey.opening=true;assert(Select(survey)==Context::None);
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
