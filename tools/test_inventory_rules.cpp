#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGInventoryRules.h"
#include <cassert>
#include <climits>
#include <initializer_list>
int main(){
    using namespace InventoryRules;
    // All eight combinations distinguish a real release from an interruption.
    for(unsigned mask=0;mask<8;++mask){
        const auto result=CloseSelection(mask&1,mask&2,mask&4);
        assert(result==(!(mask&1)?WindowResult::Ignored:!(mask&2)?WindowResult::Cancelled:
            mask&4?WindowResult::Confirmed:WindowResult::Unavailable));
    }
    // Opposite-window press cancels pending selection, stale release ignored,
    // matching release confirms only the still-available item.
    int equipped=1,selected=2;bool weaponOpen=true;
    auto close=[&](bool release,bool available){
        const auto result=CloseSelection(weaponOpen,release,available);
        if(result==WindowResult::Confirmed)equipped=selected;
        if(result!=WindowResult::Ignored){weaponOpen=false;selected=equipped;}
        return result;
    };
    assert(close(false,true)==WindowResult::Cancelled&&equipped==1&&selected==1);
    assert(close(true,true)==WindowResult::Ignored&&equipped==1);
    weaponOpen=true;selected=2;
    assert(close(true,false)==WindowResult::Unavailable&&equipped==1);
    weaponOpen=true;selected=3;
    assert(close(true,true)==WindowResult::Confirmed&&equipped==3);
    // Ownership, quantity and class limits share one policy across stable IDs.
    for(int cap : {1,2,8,16,32,64}){
        bool owned=false;int stock=99;
        assert(!AwardStock(owned,stock,0,cap,StockKind::Consumable));
        assert(!owned&&stock==99);
        assert(AwardStock(owned,stock,INT_MAX,cap,StockKind::Consumable));
        assert(owned&&stock==cap);
        assert(!AwardStock(owned,stock,1,cap,StockKind::Consumable));
        owned=false;stock=99;
        assert(AwardStock(owned,stock,0,cap,StockKind::Weapon));
        assert(owned&&stock==0);
        assert(!AwardStock(owned,stock,0,cap,StockKind::Weapon));
        assert(AwardStock(owned,stock,1,cap,StockKind::Weapon)&&stock==1);
    }
    bool owned=false;int stock=9;
    assert(!AwardStock(owned,stock,1,0,StockKind::Consumable));
    assert(!AwardStock(owned,stock,0,0,StockKind::Weapon));
    assert(!AwardStock(owned,stock,-1,8,StockKind::Weapon));
    assert(!owned&&stock==9);
    assert(AwardStock(owned,stock,1,0,StockKind::Ownership)&&owned&&stock==0);
    assert(!AwardStock(owned,stock,1,0,StockKind::Ownership));
    struct Entry{bool owned=false;int stock=0;};
    Entry item;
    assert(DurableAward(item,[&]{return AwardStock(item.owned,item.stock,2,8,StockKind::Consumable);},
        []{return false;})==AwardResult::SaveFailed);
    assert(!item.owned&&item.stock==0);
    assert(AddClamped(7,INT_MAX,8)==8);
    assert(AddClamped(8,1,8)==8);
    assert(AddClamped(-5,2,8)==2);
    assert(AddClamped(2,-5,8)==2);
    assert(AddClamped(9,1,8)==8);
    for(int mask=0;mask<32;++mask){
        auto available=[mask](int n){return (mask&(1<<n))!=0;};
        for(int i=-1;i<=5;++i)assert(SafeSelection(i,5,available)==(i>=0&&i<5&&available(i)?i:0));
        for(int requested=-1;requested<=5;++requested)
            assert(ResolveSelection(5,[&](int i){return i==requested&&available(i);})==(requested>=0&&requested<5&&available(requested)?requested:0));
    }
    for(int i=-1;i<=10;++i)assert(ValidCard(i)==(i>=1&&i<=8));
    for(int mask=1;mask<32;mask+=2){
        auto available=[mask](int n){return (mask&(1<<n))!=0;};
        for(int i=0;i<5;++i)for(int delta=-1;delta<=1;delta+=2){
            int expected=i;
            do{expected=(expected+delta+5)%5;}while(!available(expected));
            assert(NextAvailable(i,5,delta,available)==expected);
        }
    }
}
