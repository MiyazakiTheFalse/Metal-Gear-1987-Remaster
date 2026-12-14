#pragma once
#include "FreightLink.h"
#include <cmath>

namespace Freight
{
// Walk a reversible polyline, pausing to check the working faces of each bay.
struct Stop { double X,Y,Pause; };
inline constexpr Stop North[]={{2120,-710,1.6},{2260,-810,0},{2990,-810,.7},{3140,-810,0},{3140,-500,1.2}};
inline constexpr Stop Cross[]={{2980,1030,1.25},{2980,575,0},{3070,270,.6},{3070,65,0},{3500,65,1.75}};
inline constexpr Stop Quayside[]={{4180,800,1.7},{4180,180,.5},{4180,-960,0},{4930,-960,1.8}};
struct Beat {const Stop* Points; int Count; double Pace;};
inline constexpr Beat Beats[]={{North,5,108},{Cross,5,92},{Quayside,4,122}};
enum class Mood {Round, Checking, Challenge, Search, Caution, Clearing};
struct Watchman
{
    int Route=0,From=0,To=1;
    Beat Path=Beats[0];
    double X=0,Y=0,Yaw=0,Delay=0,Interest=0,Timer=0;
    double LastX=0,LastY=0;
    int Destination=0;
    bool Vouched=false;
    Mood State=Mood::Round;
    void Start(Beat B,bool Reverse=false,int First=0){
        *this=Watchman{};
        Path=B;
        From=Reverse?B.Count-1:First;
        To=From+(Reverse?-1:1);
        X=B.Points[From].X;Y=B.Points[From].Y;
        Yaw=std::atan2(B.Points[To].Y-Y,B.Points[To].X-X);
        Delay=B.Points[From].Pause;
    }
    void Start(int I){
        Start(Beats[I],I==1);
        Route=I;
    }
    void Face(double A,double Dt){
        Yaw+=std::fmax(-3.8*Dt,std::fmin(3.8*Dt,std::remainder(A-Yaw,6.28318530718)));
    }
    void Clear(double Time){
        State=Mood::Clearing;Timer=Time;Interest=0;
    }
    void Investigate(double A,double B){
        if(State==Mood::Clearing||State==Mood::Challenge)return;
        LastX=A;LastY=B;State=Mood::Search;Interest=.32;Timer=6.;Delay=0;
        double Best=1.e9;
        for(int I=0;I<Path.Count;++I){
            const auto P=Path.Points[I];
            const double D=std::hypot(A-P.X,B-P.Y);
            if(D<Best){Best=D;Destination=I;}
        }
        if((To-From)*(Destination-To)<0){const int Old=From;From=To;To=Old;}
    }
    // A challenge is local. Losing it costs a clean run, never a restart.
    bool Step(double Dt,double Px,double Py,double Speed,bool Visible){
        if(!(Dt>0.)||!std::isfinite(Dt))return false;
        const double DX=Px-X,DY=Py-Y,D=std::hypot(DX,DY);
        const double Aim=std::atan2(DY,DX);
        const bool Notice=Visible && D<760 &&
            (D<135 || std::cos(Aim-Yaw)>.58 || (Speed>395 && D<525));
        if(Notice && State!=Mood::Clearing){LastX=Px;LastY=Py;}
        if(State==Mood::Clearing){
            Timer-=Dt;
            if(Timer<=0)State=Mood::Round;
        }else if(State==Mood::Challenge){
            Timer-=Dt;
            if(!Visible||D>850){State=Mood::Checking;Investigate(LastX,LastY);return false;}
            Face(Aim,Dt);
            if(Timer<=0){Clear(11);return true;}
            return false;
        }else if(Notice){
            Face(Aim,Dt);
            if(State==Mood::Caution)Interest=.28;
            Interest=std::fmin(1.,Interest+Dt*(Speed>395?1.55:Speed<155?.40:.82));
            State=Mood::Checking;
            if(Interest>=1){State=Mood::Challenge;Timer=3.5;}
            return false;
        }else{
            if(State==Mood::Checking)Investigate(LastX,LastY);
            if(State==Mood::Search){
                Timer-=Dt;
                if(Timer<=0){State=Mood::Caution;Timer=5.;Interest=0;}
                else if(std::hypot(X-Path.Points[Destination].X,Y-Path.Points[Destination].Y)<1.){
                    Face(std::atan2(LastY-Y,LastX-X)+.95*std::sin(Timer*2),Dt);
                    return false;
                }
            }else if(State==Mood::Caution){
                Timer-=Dt;
                if(Timer<=0)State=Mood::Round;
            }
        }
        const auto& B=Path;
        const auto P=B.Points[To];
        const double R=std::hypot(P.X-X,P.Y-Y);
        const double Heading=std::atan2(P.Y-Y,P.X-X);
        if(Delay>0){Delay-=Dt;return false;}
        Face(Heading,Dt);
        if(std::cos(Heading-Yaw)<.94)return false;
        if(R<=Dt*B.Pace){
            X=P.X;Y=P.Y;Delay=State==Mood::Search?0:P.Pause;
            int Next=To+(To>From?1:-1);
            if(Next<0||Next>=B.Count)Next=From;
            From=To;To=Next;
        }else{
            X+=(P.X-X)*Dt*B.Pace/R;Y+=(P.Y-Y)*Dt*B.Pace/R;
        }
        return false;
    }
};
struct Watch
{
    Watchman Guards[3];
    int Reports=0;
    int LastPanel=-1;
    int Checks=0;
    bool CanVouch() const{
        for(const auto& G:Guards)if(G.State==Mood::Challenge&&!G.Vouched)return true;
        return false;
    }
    bool Ring(){
        if(LastPanel<0)return false;
        const auto P=Panel(LastPanel);
        double Best=1600;
        Watchman* Pick=nullptr;
        for(auto& G:Guards){
            if(G.State==Mood::Clearing || G.State==Mood::Challenge)continue;
            const double Range=std::hypot(P.X-G.X,P.Y-G.Y);
            if(Range<Best){Pick=&G;Best=Range;}
        }
        if(!Pick)return false;
        Pick->Investigate(P.X,P.Y);
        LastPanel=-1;
        return true;
    }
    Watch(){for(int I=0;I<3;++I)Guards[I].Start(I);}
    bool Challenged() const{
        for(const auto& G:Guards)if(G.State==Mood::Challenge)return true;
        return false;
    }
    void Report(int Source){
        ++Reports;
        const auto& G=Guards[Source];
        int Pick=-1;
        double Best=1700.;
        for(int I=0;I<3;++I){
            const auto& Other=Guards[I];
            if(I==Source||(Other.State!=Mood::Round && Other.State!=Mood::Caution))continue;
            const double Range=std::hypot(G.X-Other.X,G.Y-Other.Y);
            if(Range<Best){Best=Range;Pick=I;}
        }
        if(Pick>=0)Guards[Pick].Investigate(G.LastX,G.LastY);
    }
    bool Present(bool Tag){
        if(!Tag||!CanVouch())return false;
        for(auto& G:Guards)if(G.State==Mood::Challenge&&!G.Vouched){
            G.Vouched=true; G.Clear(14); ++Checks;
        }
        return true;
    }
};
}
