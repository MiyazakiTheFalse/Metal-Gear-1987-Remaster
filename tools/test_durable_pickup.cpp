#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGInventoryRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <climits>
int main(){
    using namespace InventoryRules;
    struct Stock{bool Owned;int Qty;};
    for(int cap=1;cap<=40;++cap)for(int qty=0;qty<=cap;++qty)for(int mode=0;mode<4;++mode){
        Stock s{qty>0,qty};const Stock old=s;
        unsigned flags=0,writes=0;bool hidden=false;
        const bool reject=(mode&1)!=0||qty==cap;
        const bool writeOK=(mode&2)!=0;
        const auto result=DurableAward(s,[&]{
            if(reject)return false;
            s={true,AddClamped(s.Qty,INT_MAX,cap)};return true;
        },[&]{
            return Keycards::Commit(flags,1u,[&]{
                ++writes;assert(s.Owned&&s.Qty==cap&&flags==1&&!hidden);return writeOK;
            });
        });
        if(result==AwardResult::Committed)hidden=true;
        assert(result==(reject?AwardResult::Rejected:writeOK?AwardResult::Committed:AwardResult::SaveFailed));
        assert(writes==unsigned(!reject));
        assert(hidden==(!reject&&writeOK));
        assert(flags==unsigned(hidden));
        assert(s.Qty==(hidden?cap:old.Qty)&&s.Owned==(hidden||old.Owned));
    }
    // Unique item, failed write, retry, duplicate rejection.
    Stock unique{false,0};unsigned flags=0,writes=0;
    auto award=[&]{if(unique.Owned)return false;unique.Owned=true;return true;};
    auto save=[&]{return Keycards::Commit(flags,1u,[&]{return ++writes==2;});};
    assert(DurableAward(unique,award,save)==AwardResult::SaveFailed&&!unique.Owned&&flags==0);
    assert(DurableAward(unique,award,save)==AwardResult::Committed&&unique.Owned&&flags==1);
    assert(DurableAward(unique,award,save)==AwardResult::Rejected&&writes==2);
}
