#pragma once
#include <cmath>
#include <initializer_list>
#include <cstdint>

namespace Freight
{
// Presentation cannot commit a route. Held movement at the threshold must
// return to neutral before it can skip the shot.
struct ManifestShot
{
    static constexpr double Duration=10.;
    double Time=0;
    bool Active=false,Seen=false,Armed=false;
    bool Begin(){
        if(Seen)return false;
        Active=Seen=true;
        return true;
    }
    void Step(double Dt,bool Moving,bool Skip){
        if(!Active)return;
        if(!Moving)Armed=true;
        if(Dt>0&&std::isfinite(Dt))Time+=Dt;
        if(Skip||(Moving&&Armed)||Time>=Duration)Active=false;
    }
    int Cut()const{return Time<4?0:Time<6.5?1:2;}
    double Progress()const{
        return Cut()==0?Time/4:Cut()==1?(Time-4)/2.5:std::fmin(1.,(Time-6.5)/3.5);
    }
    const char* Caption()const{
        if(Time<1.)return "[Lift brake engages]";
        if(Time<4.)return "LEN    They told you this was a rescue operation?";
        if(Time<6.5)return "VALE    That's my name.";
        return "LEN    Then why did they send it to me yesterday?";
    }
};

enum class Foley { Brake, Paper, Radio, Bell, Cloth };
inline constexpr int Rate=24000;
inline int Frames(Foley Id){return Id==Foley::Brake||Id==Foley::Bell?Rate:Id==Foley::Radio?Rate/4:Rate/2;}
// Original non-musical effects. Fixed seed for identical playback in the edit.
inline void Render(Foley Id,std::int16_t* Out){
    std::uint32_t Seed=7767;
    double Low=0;
    for(int I=0;I<Frames(Id);++I){
        Seed=1664525u*Seed+1013904223u;
        const double N=double(Seed>>8)/8388608.-1.;
        Low+=.066*(N-Low);
        const double T=double(I)/Rate;
        double V;
        if(Id==Foley::Brake){
            V=Low*1.5*std::exp(-3*T)+.16*std::sin((620.-190.*T)*T)*std::exp(-4*T);
            for(double At:{.06,.29})if(T>=At)V+=(Low*2+N*.45)*std::exp(-40*(T-At));
        }else if(Id==Foley::Paper){
            V=(N-Low)*(.035+.09*std::abs(std::sin(45*T)))*std::sin(6.283185*T);
        }else if(Id==Foley::Bell){
            // One electromechanical striker and its inharmonic ring.
            V=.47*std::sin(6.283185*792*T)*std::exp(-5*T)
              +.18*std::sin(6.283185*1820*T)*std::exp(-9*T)+N*.8*std::exp(-130*T);
        }else if(Id==Foley::Cloth){
            const double Envelope=std::sin(6.283185*T);
            V=(Low*1.6+.065*N)*Envelope*Envelope*(.6+.4*std::sin(24*T));
        }else V=(N-Low)*(.045+.35*std::exp(-80*T));
        Out[I]=std::int16_t(27000*std::tanh(V)*std::fmin(1.,I/80.)*std::fmin(1.,(Frames(Id)-1-I)/240.));
    }
}
}
