#pragma once
#include "MGB2DrainageRules.h"
#include "MGUpperWingRules.h"
#include "MGRoofJourneyRules.h"

// Authored, optional narrative route. Deliberately separate from canonical
// rescue rank, sabotage intelligence and the unverified original event flags.
namespace LateContact {
inline constexpr B2Drain::Point Scientist{45400,680}, Ellen{17000,-680};
inline constexpr B2Drain::Point WestLink{17400,-680}, EastLink{42800,680}, WestArrival{17400,-400}, EastArrival{42800,400};
enum Bit : unsigned { Note=1, Request=2, Released=4, Reported=8, LinkOpen=16 };
enum class Action { None, Inspect, Speak, Release, UnlockLink, LinkToB2, LinkToB1 };
constexpr bool Has(unsigned f,Bit b){return (f&b)!=0;}
constexpr unsigned Restore(unsigned raw,bool admitted,unsigned works){
    if(!admitted||!B2Drain::Has(works,B2Drain::Card)||(raw&~31u))return 0;
    if(!B2Drain::Has(works,B2Drain::Six))raw&=unsigned(Note);
    if(!Has(raw,Request))raw&=~unsigned(Released|Reported|LinkOpen);
    if(!Has(raw,Released))raw&=~unsigned(Reported|LinkOpen);
    return raw;
}
constexpr unsigned Next(unsigned flags,Action a,bool admitted,unsigned works,bool local,bool calm){
    if(!local||!calm||Restore(flags,admitted,works)!=flags||!admitted||
        !B2Drain::Has(works,B2Drain::Card))return flags;
    if(a==Action::Inspect)return flags|Note;
    if(!B2Drain::Has(works,B2Drain::Six))return flags;
    if(a==Action::Speak){
        if(!Has(flags,Request))return flags|Request;
        if(Has(flags,Released))return flags|Reported;
    }
    if(a==Action::Release&&Has(flags,Request))return flags|Released;
    if(a==Action::UnlockLink&&Has(flags,Released))return flags|LinkOpen;
    return flags;
}
// Authored observation permission, not a historical sabotage sequence.
enum class Briefing { Ready, FindScientist, ReleaseEllen, ReturnReport, CardEight };
constexpr Briefing SurveyBriefing(bool campaign,unsigned contacts,bool admitted,unsigned works,bool cardEight){
    if(!campaign)return Briefing::Ready;
    const unsigned earned=Restore(contacts,admitted,works);
    if(!Has(earned,Request))return Briefing::FindScientist;
    if(!Has(earned,Released))return Briefing::ReleaseEllen;
    if(!Has(earned,Reported))return Briefing::ReturnReport;
    return cardEight?Briefing::Ready:Briefing::CardEight;
}
constexpr bool B1Contact(double x,double y,double z){
    return B2Entry::Level(z)&&x>=16780&&x<17400&&y<-400&&y>-1000;
}
constexpr bool WestLinkLocal(double x,double y,double z){return B2Entry::Level(z)&&x>17150&&x<17700&&y<-300&&y>-1000;}
constexpr bool EastLinkLocal(double x,double y,double z){return B2Drain::Second(x,y,z)&&x<43150&&y>300;}
constexpr bool AtAnchor(double x,double y,double z,bool east){
    const auto p=east?EastArrival:WestArrival;
    const int pz=east?B2Drain::SecondZ-11:-11;
    return x>=p.X-2&&x<=p.X+2&&y>=p.Y-2&&y<=p.Y+2&&z>=pz-2&&z<=pz+2;
}
struct RouteState {unsigned Roof,Works;};
constexpr bool LinkAllowed(unsigned notes,bool admitted,unsigned roof,unsigned works,bool east,bool local,bool calm,bool card){
    return local&&calm&&card&&admitted&&Has(notes,LinkOpen)&&Restore(notes,admitted,works)==notes&&
        RoofJourney::Has(roof,RoofJourney::Landed)&&RoofJourney::Has(roof,RoofJourney::Card4)&&
        B2Drain::Restore(works,admitted,RoofJourney::Has(roof,RoofJourney::AtCourt))==works&&
        (east?(!RoofJourney::Has(roof,RoofJourney::AtCourt)&&!B2Drain::Has(works,B2Drain::OnSecond)):
        (RoofJourney::Has(roof,RoofJourney::AtCourt)&&B2Drain::Has(works,B2Drain::OnSecond)));
}
constexpr RouteState Destination(RouteState s,bool east){
    s.Roof=east?s.Roof|RoofJourney::AtCourt:s.Roof&~unsigned(RoofJourney::AtCourt);
    s.Works=east?s.Works|B2Drain::OnSecond:s.Works&~unsigned(B2Drain::OnSecond);
    return s;
}
template<class Move,class Save,class Undo> bool Transfer(unsigned& roof,unsigned& works,bool east,Move move,Save save,Undo undo){
    if(!move())return false;
    const RouteState old{roof,works},next=Destination(old,east);
    roof=next.Roof;works=next.Works;
    if(save())return true;
    roof=old.Roof;works=old.Works;undo();return false;
}
constexpr bool LabContact(double x,double y,double z){
    return B2Drain::Second(x,y,z)&&x>44900&&x<45800&&y>350;
}
}
