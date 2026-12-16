#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGInventoryRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <climits>
#include <initializer_list>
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
    // Recovery is a composite change: stock, confiscation, selections and a
    // mission-owned transmitter flag must remain consistent on failed saves.
    struct Kit{int Ammo,Rations,Selection;bool Confiscated,Transmitter;};
    for(bool campaign:{false,true})for(int ammo=0;ammo<=20;++ammo)for(int rations=0;rations<=5;++rations){
        Kit kit{0,0,0,true,false};unsigned progress=0,writes=0;bool transmitter=false,gate=false;
        for(bool diskOK:{false,true}){
            const auto before=kit;const bool oldTransmitter=transmitter;
            auto result=DurableMutation([&]{kit={ammo,rations,0,false,campaign};transmitter=campaign;return true;},
                [&]{return Keycards::Commit(progress,1u,[&]{
                    ++writes;assert(!kit.Confiscated&&kit.Ammo==ammo&&kit.Rations==rations);
                    assert(progress==1&&transmitter==campaign&&!gate);return diskOK;
                });},[&]{kit=before;});
            if(result==AwardResult::Committed)gate=true;else transmitter=oldTransmitter;
            assert(result==(diskOK?AwardResult::Committed:AwardResult::SaveFailed));
            assert(gate==diskOK&&progress==unsigned(diskOK));
            assert(kit.Confiscated==!diskOK&&kit.Transmitter==(diskOK&&campaign)&&transmitter==kit.Transmitter);
            assert(kit.Ammo==(diskOK?ammo:0)&&kit.Rations==(diskOK?rations:0)&&kit.Selection==0);
        }
        assert(writes==2);
    }
    int partial=0,writesRejected=0;
    assert(DurableMutation([&]{partial=2;return false;},[&]{++writesRejected;return true;},[&]{partial=0;})==AwardResult::Rejected);
    assert(partial==0&&writesRejected==0);
    // Ventilation: inventory and milestone commit together before cache/world
    // refresh. Failed mask/ration/vent writes leave the previous world intact.
    for(int action=0;action<3;++action){
        struct Vent{bool Mask;int Rations;};
        Vent v{false,1};unsigned flags=0,notices=0;
        for(bool disk:{false,true}){
            const auto before=v;const auto bit=1u<<action;
            const auto res=DurableMutation([&]{
                if(action==0)v.Mask=true;
                if(action==2)++v.Rations;
                return true;
            },[&]{return Keycards::Commit(flags,bit,[&]{return disk;});},[&]{v=before;});
            if(res==AwardResult::Committed)++notices;
            assert(flags==(disk?bit:0u)&&notices==unsigned(disk));
            assert(v.Mask==(disk&&action==0)&&v.Rations==1+int(disk&&action==2));
        }
    }
    // Unique item, failed write, retry, duplicate rejection.
    Stock unique{false,0};unsigned flags=0,writes=0;
    auto award=[&]{if(unique.Owned)return false;unique.Owned=true;return true;};
    auto save=[&]{return Keycards::Commit(flags,1u,[&]{return ++writes==2;});};
    assert(DurableAward(unique,award,save)==AwardResult::SaveFailed&&!unique.Owned&&flags==0);
    assert(DurableAward(unique,award,save)==AwardResult::Committed&&unique.Owned&&flags==1);
    assert(DurableAward(unique,award,save)==AwardResult::Rejected&&writes==2);
}
