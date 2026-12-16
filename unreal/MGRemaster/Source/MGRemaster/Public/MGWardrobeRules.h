#pragma once
#include "MGInventoryRules.h"
#include <cmath>
namespace Wardrobe {
enum Uniform : unsigned char { Field=0, Maintenance=1, Enemy=2 };
constexpr float ChangeSeconds=2.f;
constexpr int ChangeSaveFailed=-2;
constexpr bool Valid(unsigned Id,bool Owned,bool EnemyOwned=false){return Id==Field || (Id==Maintenance && Owned) || (Id==Enemy && EnemyOwned);}
constexpr bool Industrial(double X,double Y){return X>1400 && X<5600 && Y>-1200 && Y<1200;}
constexpr float Recognition(float Base,bool Worn,bool Zone,bool Calm,bool Ordinary,double Distance){
    return Worn && Zone && Calm && Ordinary && Distance>240. ? Base*.32f : Base;
}
struct State {
    bool Owned=false, EnemyOwned=false;
    Uniform Worn=Field, Target=Field;
    float Remaining=0.f;
    void Cancel(){Remaining=0.f;Target=Worn;}
    void Restore(bool Has,unsigned Id,bool HasEnemy=false){Owned=Has;EnemyOwned=HasEnemy;Worn=Valid(Id,Has,HasEnemy)?static_cast<Uniform>(Id):Field;Cancel();}
    bool Acquire(){if(Owned)return false;Owned=true;return true;}
    bool AcquireEnemy(){if(EnemyOwned)return false;EnemyOwned=true;return true;}
    template<class Save> bool AcquireDurably(Uniform kind,Save save){
        return InventoryRules::DurableAward(*this,[&]{
            return kind==Maintenance?Acquire():kind==Enemy&&AcquireEnemy();
        },save)==InventoryRules::AwardResult::Committed;
    }
    bool Start(unsigned Id,bool Safe){
        if(!Safe || Remaining>0.f || !Valid(Id,Owned,EnemyOwned) || Id==Worn)return false;
        Target=static_cast<Uniform>(Id);Remaining=ChangeSeconds;return true;
    }
    int Tick(float Dt,bool Safe){
        if(Remaining<=0.f)return 0;
        if(!Safe){Cancel();return -1;}
        if(!(Dt>0.f)||!std::isfinite(Dt))return 0;
        Remaining-=Dt;
        if(Remaining>0.f)return 0;
        Worn=Target;Cancel();return 1;
    }
    template<class Save> int TickDurably(float dt,bool safe,Save save){
        const Uniform previous=Worn;
        const int result=Tick(dt,safe);
        if(result<=0||save())return result;
        // Do not resume a timer that could change clothes on its own later.
        Worn=previous;
        Cancel();
        return ChangeSaveFailed;
    }
};
}
