#pragma once
#include <cmath>
namespace Wardrobe {
enum Uniform : unsigned char { Field=0, Maintenance=1 };
constexpr float ChangeSeconds=2.f;
constexpr bool Valid(unsigned Id,bool Owned){return Id==Field || (Id==Maintenance && Owned);}
constexpr bool Industrial(double X,double Y){return X>1400 && X<5600 && Y>-1200 && Y<1200;}
constexpr float Recognition(float Base,bool Worn,bool Zone,bool Calm,bool Ordinary,double Distance){
    return Worn && Zone && Calm && Ordinary && Distance>240. ? Base*.32f : Base;
}
struct State {
    bool Owned=false;
    Uniform Worn=Field, Target=Field;
    float Remaining=0.f;
    void Cancel(){Remaining=0.f;Target=Worn;}
    void Restore(bool Has,unsigned Id){Owned=Has;Worn=Valid(Id,Has)?static_cast<Uniform>(Id):Field;Cancel();}
    bool Acquire(){if(Owned)return false;Owned=true;return true;}
    bool Start(unsigned Id,bool Safe){
        if(!Safe || Remaining>0.f || !Valid(Id,Owned) || Id==Worn)return false;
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
};
}
