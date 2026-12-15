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
