#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace Freight
{
// Five workers and an empty sixth hook. The same phrase drives the physical
// board, the accessible captions and the audio. No rhythm or pitch test.
enum class Sound { Silent, Low, Middle, High, Lesson, Reply, Five, Six };
struct Strike { double At,Hz,Gain; };
inline constexpr Strike Phrase[]={
    {0.,440.,.82},{.47,220.,.91},{1.19,329.6276,.86},
    {2.31,293.6648,.72},{2.86,246.9417,.76},{4.51,164.8138,1.0}
};
inline constexpr int Rate=24000;
inline int Count(Sound S){
    switch(S){
    case Sound::Silent:return 0;
    case Sound::Lesson:return 3;
    case Sound::Reply:return 2;
    case Sound::Five:return 5;
    case Sound::Six:return 6;
    default:return 1;
    }
}
inline Strike Note(Sound S,int I){
    if(S==Sound::Reply){
        auto N=Phrase[I+3];N.At-=1.19;return N;
    }
    if(S==Sound::Low||S==Sound::Middle||S==Sound::High){
        auto N=Phrase[S==Sound::Low?1:S==Sound::Middle?2:0];N.At=0;return N;
    }
    return Phrase[I];
}
inline double Length(Sound S){
    return Count(S)?Note(S,Count(S)-1).At+2.45:0.;
}
inline int Lights(Sound S,double Elapsed){
    int N=0;
    while(N<Count(S)&&Elapsed>=Note(S,N).At)++N;
    return N;
}
// Struck metal, an imperfect pair of close partials, a felt impact and
// a short return off the opposite wall of the hall.
inline double Metal(double T,double Hz){
    if(T<0||T>=2.15)return 0;
    const double P=6.283185307179586*Hz*T;
    return std::min(1.,T*320.)*std::min(1.,(2.15-T)*8.)*(
        .50*std::sin(P)*std::exp(-2.55*T)+.23*std::sin(P*1.006)*std::exp(-3.2*T)
        +.26*std::sin(P*2.711)*std::exp(-6.1*T)+.14*std::sin(P*4.184)*std::exp(-10*T)
        +.15*std::sin(P*7.31)*std::exp(-68*T));
}
inline void Render(Sound S,std::int16_t* Out,int Frames){
    for(int I=0;I<Frames;++I){
        double Mix=0;
        for(int J=0;J<Count(S);++J){
            const auto N=Note(S,J);
            const double T=double(I)/Rate-N.At;
            Mix+=N.Gain*(Metal(T,N.Hz)+.19*Metal(T-.092,N.Hz)+.11*Metal(T-.198,N.Hz));
        }
        Out[I]=std::int16_t(25000.*std::tanh(Mix));
    }
}
}

namespace Freight
{
// World simulation continues during the optional insert. Inputs that leave
// the shot are consumed as camera intent, never as a second console choice.
struct ReplyShot
{
    double Time=0;
    bool Active=false,Seen=false;
    bool Begin(){
        if(Seen)return false;
        Active=Seen=true;Time=0;return true;
    }
    void Step(double Dt,bool Interrupted){
        if(!Active)return;
        Time+=std::fmax(0.,Dt);
        if(Interrupted||Time>=5.8)Active=false;
    }
    double Push() const{
        const double T=std::fmin(1.,Time/5.8);
        return T*T*(3.-2.*T);
    }
    double StrikeAt(int Index) const{
        const double U=Time-Phrase[3+Index].At+Phrase[2].At;
        return U<0?0:std::exp(-8.*U);
    }
    const char* Caption() const{
        if(Time<1.12)return "The rail falls quiet.";
        if(Time<2.25)return "Two bells answer from the cab.";
        return "Len   /   My girl used to play the last two from the kitchen window.";
    }
};
}
