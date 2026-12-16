#pragma once
#include "MGB2DrainageRules.h"
#include "MGUpperWingRules.h"

// Authored, optional narrative route. Deliberately separate from canonical
// rescue rank, sabotage intelligence and the unverified original event flags.
namespace LateContact {
inline constexpr B2Drain::Point Scientist{45400,680}, Ellen{17000,-680};
enum Bit : unsigned { Note=1, Request=2, Released=4, Reported=8 };
enum class Action { None, Inspect, Speak, Release };
constexpr bool Has(unsigned f,Bit b){return (f&b)!=0;}
constexpr unsigned Restore(unsigned raw,bool admitted,unsigned works){
    if(!admitted||!B2Drain::Has(works,B2Drain::Card)||(raw&~15u))return 0;
    if(!B2Drain::Has(works,B2Drain::Six))raw&=unsigned(Note);
    if(!Has(raw,Request))raw&=~unsigned(Released|Reported);
    if(!Has(raw,Released))raw&=~unsigned(Reported);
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
    return flags;
}
constexpr bool B1Contact(double x,double y,double z){
    return B2Entry::Level(z)&&x>=16780&&x<17400&&y<-400&&y>-1000;
}
constexpr bool LabContact(double x,double y,double z){
    return B2Drain::Second(x,y,z)&&x>44900&&x<45800&&y>350;
}
}
