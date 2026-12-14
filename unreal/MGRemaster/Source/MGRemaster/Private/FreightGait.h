#pragma once
#include <cmath>

namespace Freight
{
// Analytic two-link legs. X is forward, Z up. Local pivots are measured
// from the capsule centre. The shoe remains level during planted contact.
struct Leg {double Hip,Knee,Shin,Ankle,ThighAngle,ShinAngle,ArmAngle;};
struct Gait
{
    double Cycle=0,Blend=0,RunBlend=0,Low=0;
    double Span() const {return 46+16*RunBlend-12*Low;}
    double Stance() const {return .52-.20*RunBlend;}
    void Advance(double Distance,double Dt,bool Crouched=false)
    {
        if(Dt<=0||Distance<0||!std::isfinite(Distance)||!std::isfinite(Dt))return;
        Low+=((Crouched?1.:0.)-Low)*(1-std::exp(-15.*Dt));
        const double Speed=Distance/Dt;
        const double Target=std::fmin(1.,Speed/110.);
        Blend+=(Target-Blend)*(1-std::exp(-16.*Dt));
        RunBlend+=(std::fmax(0.,std::fmin(1.,(Speed-225.)/280.))-RunBlend)*(1-std::exp(-9.*Dt));
        // Short steps still travel at ground speed during stance.
        const double EffectiveSpan=Span()*std::fmax(.25,Blend);
        Cycle=std::fmod(Cycle+Distance*Stance()/EffectiveSpan,1.);
    }
    double Dip() const
    {
        return 32.*Low+Blend*(5.0+4.5*RunBlend+1.15*std::cos(12.566370614359*Cycle));
    }
    Leg Sample(int Side) const
    {
        const double Phase=std::fmod(Cycle+(Side>0?.5:0.),1.);
        const double U=std::fmax(0.,(Phase-Stance())/(1.-Stance()));
        const double Step=U>0 ? U*U*(3-2*U)-.5 : .5-Phase/Stance();
        const double X=Span()*Step*Blend;
        const double Z=-79.+Blend*(13.+14.*RunBlend-6.*Low)*std::pow(std::sin(3.14159265359*U),2);
        const double Hip=-9.-Dip();
        const double Reach=std::hypot(X,Hip-Z);
        const double Bend=std::acos(std::fmin(1.,Reach/70.));
        const double Forward=std::atan2(X,Hip-Z);
        const double T=Forward+Bend,S=Forward-Bend;
        constexpr double Degrees=57.295779513;
        return {Hip,35*std::sin(T),Hip-35*std::cos(T),Z,T*Degrees,S*Degrees,-Step*Blend*(35+19*RunBlend)};
    }
};
}
