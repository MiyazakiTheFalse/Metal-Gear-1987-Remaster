#pragma once
#include "SortingFloor.h"
#include <cstring>

// Optional, private advice for the original transfer episode. A call never
// grants an item, advances the crossing or changes what the inspector knows.
namespace Freight
{
struct Exchange {
    const char* Question;
    const char* Answer;
    const char* Detail;
};
inline Exchange Advice(const Run& R,const Sorting::Passage& P,bool OnFloor,bool Inside){
    if(OnFloor && (P.Focus==Sorting::Peg || (Inside&&R.Vest)))
        return {"Vale   /   My name's on a locker. Who put it there?",
            R.Crew?"Crew   /   We hung that yesterday. You hadn't even called in.":"Control   /   You weren't assigned a locker. Keep moving.",
            !R.Vest?"Take the striped vest. Walk normally. Don't linger in front of the inspector.":
                !R.HeardDispatch?"The south telephone carries the shift call. Listen for the phrase.":
                R.NeedsNumber()?"Get your shift number from the register before offering relief at Return.":
                "Offer to relieve Len at Return in the yard."};
    if(R.Vest && R.HeardDispatch){
        if(R.NeedsNumber())return {"Vale   /   What if Len checks the roster?",
            "Control   /   Then you'd better know the number beside your name.",
            "Read the yard register first. Then offer relief at Return."};
        return {"Vale   /   What does 'Night ferry' get me?",
            R.Crew?"Crew   /   A long shift. Len gets to go home.":"Control   /   Len's place. He'll be expecting a change of shift.",
            R.Proof()?"Offer relief at Return or show the records at Intercom to expose the forgery.":
                "At Return press R / D-left to relieve Len. Then decide who leaves."};
    }
    if(R.Vest)return {"Vale   /   I have the vest. Who am I filling in for?",
        R.Crew?"Crew   /   Ask the south desk. They call the change of shift.":"Control   /   Listen to the shift call. Let them do the talking.",
        "Use the south phone in sorting. Take the phrase to Return in the yard."};
    if(R.HeardDispatch)return {"Vale   /   They asked for stripes. What does that mean?",
        R.Crew?"Crew   /   Same bands on the grille and the vest. You need a claim stub.":"Control   /   The night shift collects its kit against a weigh ticket.",
        P.Weighed?"Pick up the vest in Night Issue, then offer relief at Return.":
            "Print a ticket at the north scales. The striped grille opens onto the vest."};
    if(!OnFloor){
        if(R.Proof())return {"Vale   /   The car was sealed before my name went on the list.",
            R.Crew?"Crew   /   Ask Len who had his stamp.":"Control   /   You have a destination to find. Leave the signatures to us.",
            "Show the records at Intercom. Choose Return to take Len with you."};
        if(R.Register)return {"Vale   /   Is there a second copy?",
            "Control   /   Every sealed car carries its own copy at Return.",
            "Inspect Return for the seal. Alternatively start the race at Dispatch."};
        return {"Vale   /   Why is Len sitting up there?",
            "Control   /   He can send the cab back before the next man gets across.",
            "Read the register on the left, or start at Dispatch and reach Return before the cab."};
    }
    if(P.Focus==Sorting::Phone)return {"Vale   /   Is this line private?",
        "Control   /   No. Listen before you speak.",
        "Use the phone for the shift call. Repeat it at Intercom to bluff."};
    if(P.Weighed)return {"Vale   /   What did that ticket release?",
        "Control   /   The rails and both issue grilles. Leave the uniform where it is.",
        "Enter either striped grille on the north wall. Check locker 047."};
    if(P.Focus==Sorting::Scales)return {"Vale   /   Which end of the floor hears this bell?",
        R.Crew?"Crew   /   East. Watch the inspector when you print.":"Control   /   East collection. The printer calls the watch over there.",
        "Print the ticket to draw a free inspector east and open the striped grilles."};
    return {"Vale   /   How does an empty car get a passenger?",
        R.Crew?"Crew   /   Start where they weigh it. Nobody ever asks for the carbon.":"Control   /   Follow the rails. Let the weigh clerk worry about that.",
        "Both aisles reach the yard. Check the north scales and south phone for other options."};
}
struct Channel {
    Exchange Call{nullptr,nullptr,nullptr};
    double Remaining=0;
    bool Direct=false;
    bool Active()const{return Remaining>0;}
    void Close(){Remaining=0;Direct=false;}
    static bool Available(const Run& R,const Sorting::Passage& P,bool OnFloor){
        if(R.Stage!=Phase::Waiting)return false;
        if(!OnFloor)return true;
        const Mood M=P.Inspector.State;
        return !P.BadgeWarning() && M!=Mood::Checking && M!=Mood::Challenge && M!=Mood::Search;
    }
    void Tick(double Dt,bool Allowed){
        if(!Allowed || Dt>=Remaining)Close();
        else if(Dt>0.)Remaining-=Dt;
    }
    void Ask(Exchange Next){
        // Moving to a new subject starts a fresh exchange.
        Direct=Active() && std::strcmp(Call.Question,Next.Question)==0;
        Call=Next;
        Remaining=7.;
    }
};
}
