#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBinocularRules.h"
#include <cassert>
int main(){
    using namespace Binoculars;
    for(unsigned n=0;n<32;++n){
        bool e=n&1,a=n&2,g=n&4,b=n&8,s=n&16;
        assert(Eligible(e,a,g,b,s)==(n==23));
    }
    for(unsigned n=0;n<16;++n)
        assert(Continue(n&1,n&2,n&4,n&8)==(n==3));
    static_assert(FieldOfView(10)==25&&FieldOfView(35)==35&&FieldOfView(80)==55);
}
