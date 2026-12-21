#pragma once
#include "MGLateContactRules.h"
#include "MGFireSectorRules.h"
#include "MGBloodyBradRules.h"
#include "MGDesertTwoRules.h"
#include "MGFloodedRules.h"
#include "MGCowardDuckRules.h"
#include "MGTX55SurveyRules.h"
#include "MGEscapeRehearsalRules.h"
#include "MGKeycardRules.h"
#include <algorithm>
#include <cmath>

namespace LateCampaign {
using B2Drain::Point;
inline constexpr Point BradPad{48600,0},SurveyPad{52400,0},AirKitPad{59200,0},
    RefugePad{60400,160},ExitPad{63400,160};
enum class Sector {Outside,Lobby,Thermal,Pair,Survey,Water,Detention,Machine,Escape};
constexpr Sector At(double x,double y,double z){
    if(!B2Drain::Second(x,y,z))return Sector::Outside;
    if(EscapeRehearsal::Local(x,y,z))return Sector::Escape;
    if(TX55::Local(x,y,z))return Sector::Machine;
    if(Duck::Local(x,y,z))return Sector::Detention;
    if(Flooded::Local(x,y,z))return Sector::Water;
    if(DesertTwo::Local(x,y,z))return Sector::Survey;
    if(Brad::Local(x,y,z))return Sector::Pair;
    if(FireSector::InApproach(x,y,z))return Sector::Thermal;
    return Sector::Lobby;
}
// Read the existing issue conditions. A clear encounter permits collection,
// while only a separately committed card reports access to the player.
enum class GateCue { Off, Pair, Protect, Both, First, Second, Collect, Open };
constexpr GateCue Guidance(int card,bool campaign,bool six,unsigned cards,unsigned pair,unsigned detention){
    if(!campaign||!six||(card!=7&&card!=8))return GateCue::Off;
    const bool won=Duck::Has(detention,Duck::Victory);
    const bool a=Duck::Has(detention,Duck::RescueA), b=Duck::Has(detention,Duck::RescueB);
    const auto valid=Keycards::LateMask(cards,campaign,six,Brad::Done(pair),won&&a&&b);
    if(valid!=cards||(card==8&&!Keycards::Owns(valid,7)))return GateCue::Off;
    if(Keycards::Owns(valid,card))return GateCue::Open;
    if(Keycards::CollectLate(valid,card,campaign,six,Brad::Done(pair),won&&a&&b)!=valid)
        return GateCue::Collect;
    if(card==7)return GateCue::Pair;
    if(!won)return GateCue::Protect;
    return a?GateCue::Second:b?GateCue::First:GateCue::Both;
}
struct Notes {unsigned Contact=0,Pair=0,Survey=0,Water=0,Detention=0,Machine=0,Escape=0;};
// The earlier B2 floor restoration owns access. Optional milestones only select
// a fixed, local recovery pad, never a raw saved transform or a later sector.
constexpr Point Resume(Notes n,bool admitted,bool atCourt,unsigned works,bool launcher,double x,double y,double z){
    const auto fallback=B2Drain::SecondArrival;
    if(!admitted||!atCourt||!B2Drain::Has(works,B2Drain::OnSecond)||
       !B2Drain::Has(works,B2Drain::Card)||!B2Drain::Has(works,B2Drain::Six)||
       B2Drain::Restore(works,admitted,atCourt)!=works)return fallback;
    switch(At(x,y,z)){
    case Sector::Lobby:
        if(LateContact::Has(LateContact::Restore(n.Contact,admitted,works),LateContact::Request)&&LateContact::LabContact(x,y,z))
            return B2Drain::SecondLookout;
        break;
    case Sector::Pair:
        if(Brad::Restore(n.Pair,launcher)>0)return BradPad;
        break;
    case Sector::Survey:
        if(DesertTwo::Restore(n.Survey,admitted,works))return SurveyPad;
        break;
    case Sector::Water:{
        const unsigned safe=Flooded::Restore(n.Water,admitted,works);
        if(Flooded::Wet(x,y,z))break;
        if(Flooded::SafeRestore(safe,x,y,z))return x<61000?RefugePad:ExitPad;
        if(Flooded::Has(safe,Flooded::Gear)&&x<59400)return AirKitPad;
        break;
    }
    case Sector::Detention:
        if(Duck::Has(Duck::Restore(n.Detention,admitted,works),Duck::Ready))return Duck::Anchor;
        break;
    case Sector::Machine:
        if(TX55::Has(TX55::Restore(n.Machine,admitted,works),TX55::Brief))return TX55::Anchor;
        break;
    case Sector::Escape:
        if(EscapeRehearsal::Has(EscapeRehearsal::Restore(n.Escape,admitted,works),EscapeRehearsal::Ready))return EscapeRehearsal::Anchor;
        break;
    default:break;
    }
    return fallback;
}
// The caller supplies validated card ownership, not the raw saved bitmask.
constexpr Point ResumeAuthored(Notes n,bool admitted,bool atCourt,unsigned works,bool launcher,unsigned cards,double x,double y,double z){
    const auto fallback=B2Drain::SecondArrival;
    if(!admitted||!atCourt||!B2Drain::Has(works,B2Drain::OnSecond)||
       !B2Drain::Has(works,B2Drain::Card)||!B2Drain::Has(works,B2Drain::Six)||
       B2Drain::Restore(works,admitted,atCourt)!=works||At(x,y,z)==Sector::Outside)return fallback;
    if(x>=B2Drain::DoorSevenX&&!Keycards::Owns(cards,7))return BradPad;
    if(x>=B2Drain::DoorEightX&&!Keycards::Owns(cards,8))return Duck::Anchor;
    const auto existing=Resume(n,admitted,atCourt,works,launcher,x,y,z);
    if(existing.X!=fallback.X||existing.Y!=fallback.Y)return existing;
    // A checkpoint earned from other owners (e.g. prisoner or card pickup)
    // need not have a local observation record. Stay in an accessible dry sector.
    switch(At(x,y,z)){
        case Sector::Thermal:return B2Drain::SecondLookout;
        case Sector::Pair:return BradPad;
        case Sector::Survey:return SurveyPad;
        case Sector::Water:return AirKitPad;
        case Sector::Detention:return Duck::Anchor;
        case Sector::Machine:return TX55::Anchor;
        case Sector::Escape:return EscapeRehearsal::Anchor;
        default:return fallback;
    }
}
inline constexpr double RadarSpan=4800.;
constexpr double RadarLeft(double x){
    return std::clamp(x-RadarSpan/2.,double(B2Drain::SecondStart),B2Drain::SecondEnd-RadarSpan);
}
struct Bounds {double Left,Right,Bottom,Top;};
constexpr Bounds Clip(Bounds r,Bounds view){
    return {std::max(r.Left,view.Left),std::min(r.Right,view.Right),std::max(r.Bottom,view.Bottom),std::min(r.Top,view.Top)};
}
constexpr bool Visible(Bounds b){return b.Left<b.Right&&b.Bottom<b.Top;}
}
