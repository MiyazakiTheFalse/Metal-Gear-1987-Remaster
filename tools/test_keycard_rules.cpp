#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
int main(){
    using namespace Keycards;
    static_assert(Bit(0)==0&&Bit(9)==0&&Bit(-1)==0&&Bit(8)==128);
    static_assert(Existing(true,true,true)==7);
    for(unsigned mask=0;mask<256;++mask)for(int card=-1;card<=9;++card){
        bool expected=card>=1&&card<=8&&(mask&(1u<<(card-1)));
        assert(Owns(mask,card)==expected);
        assert(Opens(mask,card,true)==expected&&!Opens(mask,card,false));
    }
    // All combinations: captures grant nothing; practice never inherits
    // opening cards; exact ownership survives recovery and cannot imply 7/8.
    for(unsigned bits=0;bits<256;++bits){
        const bool recovered=bits&1,campaign=bits&2;
        const auto mask=FieldMask(recovered,campaign,bits&4,bits&8,bits&16,bits&32,bits&64,bits&128);
        const auto expected=recovered?((campaign?(bits>>2)&3u:0u)|((bits>>2)&60u)):0u;
        assert(mask==expected);
        for(int card=1;card<=8;++card){
            assert(Opens(mask,card,true)==bool(expected&Bit(card)));
            assert(!Opens(mask,card,false));
        }
        assert(!Owns(mask,7)&&!Owns(mask,8));
    }
    for(unsigned raw=0;raw<256;++raw)for(unsigned context=0;context<16;++context){
        const bool campaign=context&1,six=context&2,pair=context&4,contacts=context&8;
        const auto valid=LateMask(raw,campaign,six,pair,contacts);
        assert(LateMask(valid,campaign,six,pair,contacts)==valid);
        assert(!Owns(valid,7)||(campaign&&six&&pair));
        assert(!Owns(valid,8)||(Owns(valid,7)&&contacts));
        assert(!Owns(FieldMask(false,campaign,true,true,true,true,true,six,valid),7));
        for(int card=7;card<=8;++card){
            unsigned state=valid;
            const auto next=CollectLate(state,card,campaign,six,pair,contacts);
            assert(!Commit(state,next,[]{return false;})&&state==valid);
            assert(Commit(state,next,[]{return true;})==(next!=valid));
            assert(state==next);
            assert(!Commit(state,next,[]{return true;}));
        }
    }
    static_assert(CollectLate(0,8,true,true,true,true)==0);
    static_assert(CollectLate(0,7,true,true,true,true)==Bit(7));
    static_assert(CollectLate(Bit(7),8,true,true,true,true)==(Bit(7)|Bit(8)));
    for(unsigned state=0;state<256;++state)for(int card=1;card<=8;++card){
        unsigned s=state,writes=0,next=state|Bit(card);
        assert(!Commit(s,next,[&]{++writes;return false;}));
        assert(s==state&&writes==unsigned(next!=state));
        writes=0;
        assert(Commit(s,next,[&]{++writes;return true;})==(next!=state));
        assert(s==next&&writes==unsigned(next!=state));
        assert(!Commit(s,next,[&]{++writes;return true;}));
        assert(writes==unsigned(next!=state));
    }
}
