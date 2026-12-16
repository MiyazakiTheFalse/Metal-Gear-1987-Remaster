#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGDesertRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace Desert;
    static_assert(InSector(27000,0,-11)&&!InSector(27000,0,440));
    static_assert(SafeVerge(-740)&&SafeVerge(740)&&!SafeVerge(0));
    for(unsigned i=0;i<4;++i)for(unsigned s=0;s<=All;++s){
        auto p=Tiles[i];
        assert(Visible(i,s,true,p.X,p.Y,-11)==!(s&(1u<<i)));
        assert(!Visible(i,s,false,p.X,p.Y,-11));
        assert(!Visible(i,s,true,p.X,p.Y,440));
        assert(!Visible(i,s,true,p.X,p.Y+800,-11));
        auto hit=ContactMask(s,p.X-150,p.Y,-11,p.X+150,p.Y,-11);
        assert(bool(hit&(1u<<i))==!(s&(1u<<i)));
        assert(!(ContactMask(s|hit,p.X+150,p.Y,-11,p.X-150,p.Y,-11)&(1u<<i)));
    }
    for(int y:{-740,740})for(int x=25850;x<29550;x+=5)
        assert(ContactMask(0,x,y,-11,x+5,y,-11)==0);
    assert(ContactMask(0,25850,0,-11,29550,0,-11)!=0);
    // An observed local sidestep gives a non-damaging central alternative.
    assert(!ContactMask(0,27750,-300,-11,28050,-300,-11));
    assert(!ContactMask(0,26750,-180,440,27050,-180,440));
}
