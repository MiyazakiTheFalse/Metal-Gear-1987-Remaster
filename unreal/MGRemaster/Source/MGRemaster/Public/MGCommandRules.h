#pragma once
namespace Command {
enum class Order { None, LocateFox, RegainFreedom, FindScientist, Halt, Abort, Disconnected, Investigate };
// Local objectives, actual inventory and environmental facts are never inputs
// to an order-driven gate. The late adapter supplies verified story events,
// never elapsed play time, real-world information or a dialogue-open flag.
struct Evidence {
    bool ready=false, opening=false, escapedPrison=false, foxRescued=false;
    bool lateSourceVerified=false, conflictingOrderIssued=false, finalOrderIssued=false;
    bool crossedRefusalThreshold=false, betrayalConfirmed=false, escapeActive=false;
    bool authoredFinal=false, scientistMet=false;
};
constexpr Order Read(Evidence e){
    if(!e.ready)return Order::None;
    if((e.lateSourceVerified||e.authoredFinal)&&!e.opening&&e.escapedPrison&&e.foxRescued){
        if(e.betrayalConfirmed||e.escapeActive||(e.finalOrderIssued&&e.crossedRefusalThreshold))return Order::Disconnected;
        if(e.finalOrderIssued)return Order::Abort;
        if(e.conflictingOrderIssued)return Order::Halt;
    }
    if(e.opening)return Order::LocateFox;
    if(e.foxRescued&&e.escapedPrison&&e.scientistMet)return Order::Investigate;
    if(e.foxRescued||e.escapedPrison)return Order::FindScientist;
    return Order::RegainFreedom;
}
constexpr bool MayAdvance(bool actualRouteAvailable,bool actualPrerequisites){
    return actualRouteAvailable&&actualPrerequisites;
}
// Only an observed in-world report can support a location claim. A transmitter
// in inventory alone is not proof of a functioning or received signal.
constexpr bool CanMentionLocation(bool transmitter,bool actualReport,bool sourceVerified){
    return transmitter&&actualReport&&sourceVerified;
}
}
