#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGCommandRules.h"
#include <cassert>
int main(){
    using namespace Command;
    // Every combination, including fabricated late flags in an early save.
    for(unsigned n=0;n<1024;++n){
        Evidence e;
        e.ready=n&1;e.opening=n&2;e.escapedPrison=n&4;e.foxRescued=n&8;
        e.lateSourceVerified=n&16;e.conflictingOrderIssued=n&32;e.finalOrderIssued=n&64;
        e.crossedRefusalThreshold=n&128;e.betrayalConfirmed=n&256;e.escapeActive=n&512;
        const auto order=Read(e);
        if(!e.ready){assert(order==Order::None);continue;}
        if(!e.lateSourceVerified||e.opening||!e.escapedPrison||!e.foxRescued){
            assert(order==(e.opening?Order::LocateFox:e.foxRescued||e.escapedPrison?Order::FindScientist:Order::RegainFreedom));
        }else if((e.finalOrderIssued&&e.crossedRefusalThreshold)||e.betrayalConfirmed||e.escapeActive)assert(order==Order::Disconnected);
        else if(e.finalOrderIssued)assert(order==Order::Abort);
        else if(e.conflictingOrderIssued)assert(order==Order::Halt);
        // The order is never consulted when resolving real access.
        for(unsigned k=0;k<4;++k)assert(MayAdvance(k&1,k&2)==(k==3));
    }
    Evidence authored;authored.ready=true;authored.escapedPrison=true;authored.foxRescued=true;authored.authoredFinal=true;authored.finalOrderIssued=true;
    assert(Read(authored)==Order::Abort);authored.crossedRefusalThreshold=true;assert(Read(authored)==Order::Disconnected);authored.foxRescued=false;assert(Read(authored)==Order::FindScientist);
    for(unsigned m=0;m<128;++m){
        Evidence e;
        e.ready=m&1;e.opening=m&2;e.escapedPrison=m&4;e.foxRescued=m&8;
        e.authoredFinal=m&16;e.finalOrderIssued=m&32;e.crossedRefusalThreshold=m&64;
        const auto previous=Read(e);
        e.scientistMet=true;
        const bool advance=e.escapedPrison&&e.foxRescued&&previous==Order::FindScientist;
        assert(Read(e)==(advance?Order::Investigate:previous));
    }
    for(unsigned k=0;k<8;++k)assert(CanMentionLocation(k&1,k&2,k&4)==(k==7));
}
