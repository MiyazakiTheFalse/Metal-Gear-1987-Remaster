#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGSpecialistRules.h"
#include <cassert>
#include <climits>
int main(){
    using namespace Specialist;
    using InventoryRules::AwardResult;
    static_assert(Capacity(0)==4&&Capacity(1)==4&&Capacity(4)==7&&Capacity(100)==7);
    static_assert(InStore(Cache.X,Cache.Y,-11)&&InStore(Reserve.X,Reserve.Y,-11)&&InStore(Practice.X,Practice.Y,-11));
    static_assert(!InStore(Practice.X,Practice.Y,440)&&!InStore(18400,0,-11));
    for(unsigned rank=0;rank<=5;++rank)for(int n=-2;n<=12;++n)for(unsigned mask=0;mask<4;++mask){
        auto s=Restore(mask&1,mask&2,n,rank);
        assert(s.Owned==(mask==3));assert(s.Rounds==(mask==3?std::clamp(n,0,Capacity(rank)):0));
    }
    for(unsigned mask=0;mask<64;++mask)for(int n=-1;n<=7;++n)for(bool write:{false,true}){
        int stock=n,writes=0;
        const bool allowed=Eligible(mask&1,mask&2,mask&4,mask&8,mask&16,mask&32,n);
        assert(allowed==(mask==63&&n>0));
        const auto result=Spend(stock,allowed,[&]{++writes;assert(stock==n-1);return write;});
        assert(result==(!allowed?AwardResult::Rejected:write?AwardResult::Committed:AwardResult::SaveFailed));
        assert(stock==n-(allowed&&write?1:0));assert(writes==int(allowed));
    }
    for(unsigned rank=1;rank<=4;++rank){
        int stock=Capacity(rank);
        while(stock>0)assert(Spend(stock,true,[]{return true;})==AwardResult::Committed);
        assert(Spend(stock,true,[]{assert(false);return true;})==AwardResult::Rejected);
        assert(InventoryRules::AddClamped(stock,INT_MAX,Capacity(rank))==Capacity(rank));
    }
}
