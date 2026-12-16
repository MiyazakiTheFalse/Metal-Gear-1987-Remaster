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
