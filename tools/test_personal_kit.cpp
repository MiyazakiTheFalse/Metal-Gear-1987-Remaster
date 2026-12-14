#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGPersonalKitRules.h"
#include <cassert>
int main(){
    using namespace PersonalKit;
    static_assert(OwnsPack(true)&&!OwnsPack(false));
    for(unsigned n=0;n<64;++n){
        assert(CanInspect(n&1,n&2,n&4,n&8,n&16,n&32)==(n==55));
    }
}
