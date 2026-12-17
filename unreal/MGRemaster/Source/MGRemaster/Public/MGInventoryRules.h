#pragma once
namespace InventoryRules {
enum class AwardResult { Rejected, SaveFailed, Committed };
// Selection and equipped state are deliberately separate. Only a release
// belonging to the currently open panel may confirm, never an interruption.
enum class WindowResult { Ignored, Cancelled, Confirmed, Unavailable };
constexpr WindowResult CloseSelection(bool open,bool release,bool available){
    return !open?WindowResult::Ignored:!release?WindowResult::Cancelled:
        available?WindowResult::Confirmed:WindowResult::Unavailable;
}
// The checkpoint sees the proposed stock. Presentation occurs only after success.
template<class Stock,class Award,class Save>
AwardResult DurableAward(Stock& stock,Award award,Save save){
    const Stock before=stock;
    if(!award()){stock=before;return AwardResult::Rejected;}
    if(!save()){stock=before;return AwardResult::SaveFailed;}
    return AwardResult::Committed;
}
// Renewable reserves top up existing stock only. Keep the established
// minimum shortfall of four and never consume a write on a refused refill.
template<class Save>
AwardResult RefillReserve(int& quantity,int cap,bool owned,bool confiscated,Save save){
    if(!owned||confiscated||quantity<0||cap<4||quantity>cap-4)return AwardResult::Rejected;
    return DurableAward(quantity,[&]{quantity=cap;return true;},save);
}

// Automatic arrivals and victories have no interaction button to retry.
// Limit synchronous writes without replaying arrival or defeat effects.
struct CheckpointRetry {
    static constexpr float RetrySeconds=3.f;
    float Remaining=0.f;
    bool Pending() const {return Remaining>0.f;}
    template<class Save> void Tick(float dt,Save save){
        if(Pending()){
            if(!(dt>0.f))return;
            if(dt<Remaining){Remaining-=dt;return;}
        }
        // The caller can distinguish a pending cooldown from a new attempt.
        Remaining=0.f;
        if(!save())Remaining=RetrySeconds;
    }
};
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
// Shared stock policy: ownership-only equipment never stacks; weapons can be
// owned empty, while consumable pickups require a positive bounded quantity.
enum class StockKind { Ownership, Consumable, Weapon };
constexpr bool AwardStock(bool& owned,int& quantity,int amount,int cap,StockKind kind){
    if(amount<0)return false;
    if(kind==StockKind::Ownership){
        if(amount==0||owned)return false;
        owned=true;quantity=0;return true;
    }
    if(cap<=0||(kind==StockKind::Consumable&&amount==0))return false;
    const int base=owned?quantity:0;
    const int next=AddClamped(base,amount,cap);
    if(kind==StockKind::Consumable&&next<=0)return false;
    if(owned&&next<=quantity)return false;
    owned=true;quantity=next;return true;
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
