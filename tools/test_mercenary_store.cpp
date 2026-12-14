#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGMercenaryRules.h"
#include <cassert>
int main(){
    using namespace MercenaryStore;
    for(unsigned p=0;p<16;++p)for(unsigned d=0;d<16;++d)
        assert(Cleared(p,d)==(p==15&&d==15));
    assert(RewardAvailable(true,false)&&!RewardAvailable(true,true)&&!RewardAvailable(false,false));
    for(auto p:Posts){assert(Contains(p.X,p.Y));assert(X(p.X)==p.X&&Y(p.Y)==p.Y);}
    assert(Contains(Reward.X,Reward.Y));assert(Y(-900)==North-210);
    assert(X(-6000)==MinX+60&&X(-3000)==MaxX-60);
}
