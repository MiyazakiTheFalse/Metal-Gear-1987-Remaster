// Portable fault injection for the callbacks used by the campaign.
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGAnnexRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGInventoryRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGRescueRankRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGUpperWingRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGWardrobeRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/MaintenanceGallery.h"
#include <cassert>
#include <climits>
#include <initializer_list>

namespace {
using InventoryRules::AwardResult;

void TestReserves(){
    for(unsigned rank=1;rank<=4;++rank){
        const int cap=RescueRank::AmmoCap(rank);
        for(int before=-1;before<=cap+1;++before)
        for(bool owned:{false,true})for(bool confiscated:{false,true}){
            int live=before,checkpoint=before,writes=0;
            const bool eligible=owned&&!confiscated&&before>=0&&cap-before>=4;
            auto tryRefill=[&](bool writable){
                return InventoryRules::RefillReserve(live,cap,owned,confiscated,[&]{
                    assert(live==cap);
                    ++writes;
                    if(writable)checkpoint=live;
                    return writable;
                });
            };
            assert(tryRefill(false)==(eligible?AwardResult::SaveFailed:AwardResult::Rejected));
            assert(live==before&&checkpoint==before);
            assert(tryRefill(true)==(eligible?AwardResult::Committed:AwardResult::Rejected));
            assert(checkpoint==(eligible?cap:before));
            live=checkpoint;
            assert(tryRefill(true)==AwardResult::Rejected);
            assert(writes==(eligible?2:0)&&live==checkpoint);
        }
    }
    int count=0;
    for(int cap:{INT_MIN,0,3})
        assert(InventoryRules::RefillReserve(count,cap,true,false,[]{assert(false);return true;})==AwardResult::Rejected);
}

void TestWardrobe(){
    using namespace Wardrobe;
    State state;
    int writes=0;
    auto reject=[&]{++writes;return false;};
    assert(!state.AcquireDurably(Field,reject)&&writes==0);
    assert(!state.AcquireDurably(Maintenance,reject)&&!state.Owned&&writes==1);
    assert(state.AcquireDurably(Maintenance,[&]{return state.Owned&&state.Worn==Field;}));
    assert(!state.AcquireDurably(Maintenance,reject)&&writes==1);
    assert(state.Start(Maintenance,true));
    assert(state.TickDurably(.5f,true,reject)==0&&writes==1);
    const float left=state.Remaining;
    unsigned flags=31;
    auto cache=[&](bool writable){
        return state.AcquireDurably(Enemy,[&]{
            return Keycards::Commit(flags,Annex3::Next(flags,Annex3::Uniform),[&]{
                assert(state.EnemyOwned&&state.Owned&&flags==63&&state.Worn==Field);
                ++writes;
                return writable;
            });
        });
    };
    assert(!cache(false)&&flags==31&&!state.EnemyOwned&&state.Owned);
    assert(state.Remaining==left&&state.Target==Maintenance&&state.Worn==Field);
    assert(cache(true)&&!cache(true)&&state.EnemyOwned&&flags==63&&writes==3);
    assert(state.TickDurably(left,false,reject)==-1&&state.Worn==Field&&writes==3);
    assert(state.Start(Maintenance,true));
    assert(state.TickDurably(ChangeSeconds,true,[]{return true;})==1);
    assert(state.Start(Enemy,true));
    assert(state.TickDurably(ChangeSeconds,true,[&]{assert(state.Worn==Enemy);return false;})==ChangeSaveFailed);
    assert(state.Worn==Maintenance&&state.Target==Maintenance&&state.Remaining==0.f);
    assert(state.TickDurably(ChangeSeconds,true,reject)==0&&writes==3);
    assert(state.Start(Enemy,true));
    Uniform saved=Field;
    assert(state.TickDurably(ChangeSeconds,true,[&]{saved=state.Worn;return true;})==1);
    State loaded;
    loaded.Restore(state.Owned,saved,Annex3::Has(flags,Annex3::Uniform));
    assert(loaded.Worn==Enemy&&loaded.Owned&&loaded.EnemyOwned);
}

void TestVictories(){
    for(bool upper:{false,true})for(int hz:{30,60,120}){
        InventoryRules::CheckpointRetry retry;
        const unsigned old=upper?unsigned(UpperWing::Blast|UpperWing::Infrared|UpperWing::Smg):unsigned(Annex3::Gear);
        const unsigned next=upper?UpperWing::Next(old,UpperWing::KidDefeated):Annex3::Next(old,Annex3::Defeated);
        unsigned flags=old,checkpoint=old,writes=0,warnings=0,recoveries=0;
        int last=-1;
        bool open=false;
        auto frame=[&](int i,float dt){
            if(flags==next)return;
            const bool pending=retry.Pending();
            retry.Tick(dt,[&]{
                assert(!retry.Pending()&&!open&&flags==old);
                if(last>=0)assert(i-last>=3*hz&&i-last<=3*hz+1);
                last=i;
                open=Keycards::Commit(flags,next,[&]{
                    assert(flags==next&&!open);
                    if(++writes<3)return false;
                    checkpoint=flags;
                    return true;
                });
                return open;
            });
            if(!pending&&retry.Pending())++warnings;
            if(pending&&!retry.Pending())++recoveries;
            assert(flags==checkpoint&&flags==(open?next:old));
        };
        frame(0,0.f);
        assert(retry.Pending()&&!open&&writes==1);
        frame(0,0.f);
        frame(0,-1.f);
        for(int i=1;i<=10*hz;++i)frame(i,1.f/hz);
        assert(open&&flags==next&&!retry.Pending()&&writes==3&&warnings==1&&recoveries==1);
    }
}

void TestAnnexStock(){
    using namespace Annex3;
    assert(Next(63,static_cast<Bit>(64))==63);
    for(unsigned flags=0;flags<256;++flags)assert(CarriesCharge(flags)==(flags==15));
    // A selected item disappears before serialisation. Failure must restore
    // both its selection and the owning mission bit. Retry spends it once.
    for(bool transmitter:{false,true})for(bool selected:{false,true}){
        bool carried=true,savedCarried=true,missionFlag=true;
        unsigned progress=15,savedProgress=15;
        int selection=selected?2:1,savedSelection=selection,writes=0;
        for(bool writable:{false,true}){
            const auto before=carried;
            const auto oldSelection=selection;
            auto write=[&]{
                ++writes;
                assert(!carried&&selection==(selected?0:1));
                if(writable){
                    savedCarried=carried;
                    savedProgress=progress;
                    savedSelection=selection;
                }
                return writable;
            };
            const auto result=InventoryRules::DurableMutation([&]{
                carried=false;
                selection=InventoryRules::SafeSelection(selection,3,[&](int i){return i!=2||carried;});
                return true;
            },[&]{
                if(transmitter)return Keycards::Commit(missionFlag,false,write);
                return Keycards::Commit(progress,Next(progress,Breach),write);
            },[&]{carried=before;selection=oldSelection;});
            assert(result==(writable?AwardResult::Committed:AwardResult::SaveFailed));
            assert(carried==!writable&&savedCarried==carried&&savedSelection==selection);
            assert(progress==savedProgress&&carried==(transmitter?missionFlag:CarriesCharge(savedProgress)));
            assert(Has(progress,Card));
        }
        assert(writes==2);
    }
}

void TestServiceProgress(){
    for(unsigned before=0;before<256;++before){
        if(!Tideworks::Valid(before))continue;
        auto test=[&](unsigned next,bool line){
            unsigned flags=before,writes=0;
            bool crew=false;
            for(bool writable:{false,true}){
                const bool ok=Gallery::CommitProgress(flags,crew,next,line,[&]{
                    ++writes;
                    assert(flags==next&&crew==line);
                    return writable;
                });
                assert(ok==writable&&flags==(ok?next:before)&&crew==(ok&&line));
            }
            assert(!Gallery::CommitProgress(flags,crew,next,line,[&]{++writes;return true;}));
            assert(writes==2);
        };
        for(const auto& station:Tideworks::Controls)
            if(station.Bit&&Tideworks::CanUse(before,station))test(before|station.Bit,false);
        for(double x:{1530.,4060.}){
            const auto next=Gallery::Enter(before,x,0);
            if(next!=before)test(next,false);
        }
        if(Gallery::West(before))test(Gallery::Connect(before),true);
        else{
            auto flags=before;
            bool crew=false;
            assert(!Gallery::CommitProgress(flags,crew,before,true,[]{assert(false);return true;}));
        }
    }
    unsigned flags=Tideworks::Tag;
    bool crew=false;
    assert(!Gallery::CommitProgress(flags,crew,0,false,[]{assert(false);return true;}));
    assert(!Gallery::CommitProgress(flags,crew,257,false,[]{assert(false);return true;}));
    assert(flags==Tideworks::Tag&&!crew);
}
}

int main(){
    TestReserves();
    TestWardrobe();
    TestVictories();
    TestAnnexStock();
    TestServiceProgress();
}
