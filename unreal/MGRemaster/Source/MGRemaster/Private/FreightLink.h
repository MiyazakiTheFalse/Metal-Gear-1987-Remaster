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
    return B.Y==1200 || B.X<1400 || B.X==5600 || (B.X==5460 && B.Y==800);
}
// Two doors connect the crew clock room to opposite sides of the baffles.
inline constexpr Tideworks::Rect Addition[]={
    {1830,1200,900,40,380},{2930,1200,900,40,380},{4580,1200,2080,40,380},
    {2120,1530,40,640,380},{3710,1530,40,640,380},{2915,1850,1630,40,380},
    {2890,1450,340,90,190}
};
inline constexpr int ClockIndex=7;
constexpr Tideworks::Station Panel(int I)
{
    if(I==ClockIndex)return {2420,1740,2,0,Tideworks::Vent,"Sign out the late shift",
        "Crew   /   047 left empty. We can hold it for three seconds on your first crossing.","Vent the south line to power the clock."};
    auto P=Tideworks::Controls[I];
    if(I==5){P.Label="Read quay log 047";P.Result="Quay log   /   13 Nov 22:50. Car 047 sealed EMPTY. Signed by Len.";}
    if(I==0){P.X=1610;P.Y=-520;P.Label="Take tag and shift caller";P.Result="Press F / Y to call the centre return. The foreman answers a shift call.";}
    if(!P.Bit){P.X=5360;P.Y=569;}
    return P;
}
constexpr int PanelCount=ClockIndex+1;
struct Link
{
    unsigned Flags=Tideworks::Intake;
    bool Crew=false;
    bool Called=false, Entered=false;
    double Seconds=0;
    const char* Line="Control   /   Vale, rescue briefing 03:10. Bring the freight lift online.";
    double Height() const {return -370.*(1.-std::fmin(Seconds/2.,1.));}
    double Gate() const {return 360.*std::fmax(0.,std::fmin(Seconds-2.,1.));}
    const char* Goal() const
    {
        if(Called)return Seconds<3. ? "Lift arriving. Stand clear of the dock." : "Walk across to the freight exchange.";
        if(Flags&Tideworks::Quay)return "Call the lift or look for the last shift's log.";
        if(Flags&Tideworks::Open)return "Cross an open shutter. Explore the quay before leaving.";
        if(Flags&Tideworks::Vent)return "Turn the twin wheel or visit the crew room through the south doors.";
        if(Flags&Tideworks::Tag)return "I north archive    II south lift    III centre shortcut";
        return "I north for records or II south for the lift. III needs a tag.";
    }
    bool Signal()
    {
        if(Entered||Called||!(Flags&Tideworks::Tag))return false;
        if(!(Flags&Tideworks::Override))Use(4);
        Line="Foreman   /   Three bars open. I always come back for the late shift.";
        return true;
    }
    bool Used(int I) const{
        return I==ClockIndex ? Crew : Panel(I).Bit ? (Flags&Panel(I).Bit)!=0 : Called;
    }
    bool Use(int I)
    {
        if(I<0||I>=PanelCount||Entered)return false;
        const auto P=Panel(I);
        if(Used(I))return false;
        if(!Tideworks::CanUse(Flags,P)){Line=P.Denied;return false;}
        Flags|=P.Bit;Line=P.Result;
        if(I==ClockIndex)Crew=true;
        else if(!P.Bit){Called=true;Line="Foreman   /   That car is already booked. Who gave you this channel?";}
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
