#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGCodecExpansion.h"
#include <cassert>
#include <cstring>
int main(){
    using namespace CodecExpansion;
    for(unsigned n=0;n<4096;++n){
        Evidence e{bool(n&1),bool(n&2),bool(n&4),bool(n&8),bool(n&16),bool(n&32),bool(n&64),bool(n&128),bool(n&256),bool(n&512),bool(n&1024),bool(n&2048)};
        auto c=Select(e);
        if(e.opening)assert(c==Context::None);
        else if(e.atCourt)assert(c==(e.tank?(e.tankWon?Context::TankSecure:Context::TankObserve):e.desert?Context::DesertSurvey:e.card4?Context::CourtSecure:Context::CourtSearch));
        else if(!e.roofReady)assert(c==Context::None);
        if(c!=Context::None){
            const auto& r=Read(c);assert(*r.Id);
            assert(std::strncmp(r.Resistance,"SCHNEIDER:",10)==0);
            assert(std::strncmp(r.Command,"BIG BOSS:",9)==0);
        }
    }
}
