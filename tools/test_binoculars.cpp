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
    static_assert(Zoom(35,true)==25&&Zoom(25,true)==25);
    static_assert(Zoom(35,false)==45&&Zoom(45,false)==55&&Zoom(55,false)==55);
    static_assert(LookScale(false,25)==1.f&&LookScale(true,55)==1.f);
    static_assert(LookScale(true,25)<LookScale(true,35));
    for(float f=0;f<100;f+=1){
        assert(Zoom(f,true)>=25&&Zoom(f,true)<=55);
        assert(Zoom(f,false)>=25&&Zoom(f,false)<=55);
    }
}
