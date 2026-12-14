#pragma once
#include "Tideworks.h"
#include <cmath>

namespace Freight
{
// The lift aligns the two floors. Nothing moves the player or changes possession.
constexpr int HallX=-6300, HallY=-800, Dock=5600+HallX;
constexpr int Width=320;
constexpr bool Omit(const Tideworks::Rect& B)
{
    return B.X<1400 || B.X==5600 || (B.X==5460 && B.Y==800);
}
constexpr Tideworks::Station Panel(int I)
{
    auto P=Tideworks::Controls[I];
    if(I==0){P.X=1610;P.Y=-520;P.Label="Take tag and shift caller";P.Result="Press F / Y to call the centre return. The foreman answers a shift call.";}
    if(!P.Bit){P.X=5360;P.Y=569;}
    return P;
}
constexpr int PanelCount=sizeof(Tideworks::Controls)/sizeof(Tideworks::Station);
struct Link
{
    unsigned Flags=Tideworks::Intake;
    bool Called=false, Entered=false;
    double Seconds=0;
    const char* Line="Late shift   /   The car is below us. Bring one return line back online.";
    double Height() const {return -370.*(1.-std::fmin(Seconds/2.,1.));}
    double Gate() const {return 360.*std::fmax(0.,std::fmin(Seconds-2.,1.));}
    const char* Goal() const
    {
        if(Called)return Seconds<3. ? "Lift arriving. Stand clear of the dock." : "Walk across to the freight exchange.";
        if(Flags&Tideworks::Quay)return "Call the lift or look for the last shift's log.";
        if(Flags&Tideworks::Open)return "Cross an open shutter. Explore the quay before leaving.";
        if(Flags&Tideworks::Vent)return "Turn the twin wheel beyond the south baffles.";
        if(Flags&Tideworks::Tag)return "Use the three-bar override or restore a side line.";
        return "Find the relay, vent or service tag. Follow the matching bars.";
    }
    bool Signal()
    {
        if(Entered||Called||!(Flags&Tideworks::Tag))return false;
        if(!(Flags&Tideworks::Override))Use(4);
        Line="Foreman   /   Three bars open. I always come back for the late shift.";
        return true;
    }
    bool Use(int I)
    {
        if(I<0||I>=PanelCount||Entered)return false;
        const auto P=Panel(I);
        if((P.Bit & Flags)||(!P.Bit && Called))return false;
        if(!Tideworks::CanUse(Flags,P)){Line=P.Denied;return false;}
        Flags|=P.Bit;Line=P.Result;
        if(!P.Bit){Called=true;Line="Foreman   /   That car is reserved for the late shift.";}
        return true;
    }
    bool Step(double Dt,double X)
    {
        if(Entered)return false;
        Flags=Tideworks::Enter(Flags,X-HallX);
        if(Called && Dt>0)Seconds=std::fmin(3.,Seconds+Dt);
        if(Seconds<3 || X<70)return false;
        Entered=true;return true;
    }
};
}
