#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGInventoryRules.h"
#include <cassert>
#include <climits>
int main(){
    using namespace InventoryRules;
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
