#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBasementRules.h"
#include <cassert>
int main(){
    using namespace BasementReturn;
    for(unsigned s=0;s<128;++s)assert(Open(s)==(s==63));
    static_assert(Inside(9250,-1240,-11));
    static_assert(!Inside(9250,-900,-11));
    static_assert(!Inside(9250,-1240,440));
    static_assert(AtPortal(West)&&AtPortal(East)&&!AtPortal(9250));
    static_assert(Width-40>=130);
    static_assert(East-West>Width);
}
