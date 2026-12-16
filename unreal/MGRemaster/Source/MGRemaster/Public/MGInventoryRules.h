#pragma once
namespace InventoryRules {
enum class AwardResult { Rejected, SaveFailed, Committed };
// The checkpoint sees the proposed stock. Presentation occurs only after success.
template<class Stock,class Award,class Save>
AwardResult DurableAward(Stock& stock,Award award,Save save){
    const Stock before=stock;
    if(!award()){stock=before;return AwardResult::Rejected;}
    if(!save()){stock=before;return AwardResult::SaveFailed;}
    return AwardResult::Committed;
}
// Multi-field mutation: the caller owns a complete snapshot and rollback.
template<class Mutate,class Save,class Rollback>
AwardResult DurableMutation(Mutate mutate,Save save,Rollback rollback){
    if(!mutate()){rollback();return AwardResult::Rejected;}
    if(!save()){rollback();return AwardResult::SaveFailed;}
    return AwardResult::Committed;
}
constexpr bool ValidCard(int n){return n>=1&&n<=8;}
// Avoid integer overflow on corrupt or oversized pickup quantities.
constexpr int AddClamped(int current,int amount,int cap){
    if(cap<=0)return 0;
    const int base=current<0?0:current>cap?cap:current;
    if(amount<=0)return base;
    return amount>=cap-base?cap:base+amount;
}
template<class Predicate>
int SafeSelection(int index,int count,Predicate available){
    return index>=0&&index<count&&available(index)?index:0;
}
template<class Predicate>
int ResolveSelection(int count,Predicate matchesAvailable){
    for(int i=0;i<count;++i)if(matchesAvailable(i))return i;
    return 0;
}
template<class Predicate>
int NextAvailable(int current,int count,int delta,Predicate available){
    if(count<=0)return 0;
    if(current<0||current>=count)current=0;
    if(delta==0)return available(current)?current:0;
    const int step=delta<0?-1:1;
    for(int i=0;i<count;++i){
        current=(current+step+count)%count;
        if(available(current))return current;
    }
    return 0;
}
}
