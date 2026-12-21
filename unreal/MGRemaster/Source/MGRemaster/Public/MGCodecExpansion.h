#pragma once
#include <cstddef>
#include <algorithm>
#include <cmath>
namespace CodecExpansion {
// Optional presentation only: no story flag or automatic connection.
struct IncomingCall{
    bool Offered=false;
    float Remaining=0.f;
    bool Visible()const{return Remaining>0.f;}
    bool Step(float dt,bool eligible,bool quiet){
        if(!eligible||!quiet){Remaining=0.f;return false;}
        if(!std::isfinite(dt)||dt<=0.f)return false;
        if(!Offered){Offered=true;Remaining=5.f;return true;}
        Remaining=std::max(0.f,Remaining-std::min(dt,.1f));return false;
    }
    void Answer(bool eligible){if(eligible)Offered=true;Remaining=0.f;}
};
// Read-only optional character beat, tied to the actual existing packing
// area and available selected item. The regular advice always comes first.
constexpr bool PackingLocal(double x,double y,double z){
    return x>-8010&&x<-7510&&y>2500&&y<3100&&z>350&&z<550;
}
constexpr bool PackingAside(bool manualSchneider,bool opening,bool local,bool owned,bool selected,bool quiet){
    return manualSchneider&&opening&&local&&owned&&selected&&quiet;
}
inline constexpr char PackingDialogue[]="SNAKE: This box is marked empty.\nSCHNEIDER: That's the inventory description.\nSNAKE: Not if I get in it.";
enum class Context { None, TankObserve,TankSecure,DesertSurvey,CourtSearch,CourtSecure,RoofLookout,RoofSecure,RoofDetector,RoofDetectorOwned,RoofDeck,B2Approach,B2Receiving,Works,Held,Store,Carry,Lobby,Static,RecordsRoom,ReturnLift,Six,LateRequest,LateReleased,LateLink,LateReported,SurveyApproach,SurveyRead,SurveyArrival,FloodedSearch,FloodedGear,FloodedExit,DuckObserve,DuckRelease,DuckClear,TxChart,TxRecord,TxComplete,EscapeObserve,EscapeComplete,LateMeet, TxConfirm, TxOffline, FinalDirective, FinalSilent, FinalEscape, Count };
struct Evidence {bool opening=false,atCourt=false,tank=false,tankWon=false,desert=false,card4=false,roofReady=false,detectorRoom=false,detector=false,lookout=false,hindWon=false,deck=false,b2=false,b2Inside=false,works=false,worksRoof=false,hold=false,card5=false,basement=false,antenna=false,card6=false,lateLocal=false,lateRequest=false,lateReleased=false,lateReported=false,lateLink=false,survey=false,surveySeen=false,surveyArrival=false;
    bool flooded=false,floodGear=false,floodExit=false,duck=false,duckWon=false,duckReleased=false,tx=false,txChart=false,txComplete=false,escape=false,escapeComplete=false,briefingNeeded=false,txCampaign=false,txDisabled=false,finalDirective=false,finalRefused=false,finalEscape=false;
};
constexpr Context Select(Evidence e){
    if(e.opening)return Context::None;
    if(e.finalDirective)return e.finalRefused?(e.finalEscape?Context::FinalEscape:Context::FinalSilent):Context::FinalDirective;
    // Existing local rehearsal evidence takes priority over generic courtyard/works advice.
    // Outcomes must be earned; optional trial completion cannot imply canonical victory.
    if(e.atCourt){
        if(e.briefingNeeded)return !e.lateRequest?Context::LateMeet:!e.lateReleased?Context::LateRequest:e.lateLink?Context::LateLink:Context::LateReleased;
        if(e.flooded)return e.floodExit?Context::FloodedExit:e.floodGear?Context::FloodedGear:Context::FloodedSearch;
        if(e.duck)return e.duckWon?(e.duckReleased?Context::DuckClear:Context::DuckRelease):Context::DuckObserve;
        if(e.tx)return e.txCampaign&&e.txDisabled?Context::TxOffline:e.txChart?(e.txComplete?(e.txCampaign?Context::TxConfirm:Context::TxComplete):Context::TxRecord):Context::TxChart;
        if(e.escape)return e.escapeComplete?Context::EscapeComplete:Context::EscapeObserve;
    }
    if(e.survey&&e.atCourt)return e.surveyArrival?Context::SurveyArrival:e.surveySeen?Context::SurveyRead:Context::SurveyApproach;
    if(e.lateLocal&&e.lateRequest)return e.lateReported?Context::LateReported:e.lateReleased?(e.lateLink?Context::LateLink:Context::LateReleased):Context::LateRequest;
    if(e.atCourt){
        if(e.works){
            if(e.basement)return !e.antenna?Context::Static:e.card6?Context::ReturnLift:Context::RecordsRoom;
            if(e.worksRoof)return e.card5?Context::Carry:Context::Store;
            if(e.card6)return Context::Six;
            if(e.card5)return Context::Lobby;
            return e.hold?Context::Held:Context::Works;
        }
        if(e.b2)return e.b2Inside?Context::B2Receiving:Context::B2Approach;
        if(e.tank)return e.tankWon?Context::TankSecure:Context::TankObserve;
        if(e.desert)return Context::DesertSurvey;
        return e.card4?Context::CourtSecure:Context::CourtSearch;
    }
    if(!e.roofReady)return Context::None;
    if(e.detectorRoom)return e.detector?Context::RoofDetectorOwned:Context::RoofDetector;
    if(e.lookout)return e.hindWon?Context::RoofSecure:Context::RoofLookout;
    if(e.deck)return Context::RoofDeck;
    return Context::None;
}
struct Record{const char* Id;const char* Resistance;const char* Command;};
inline constexpr Record Records[]={
    {"", "", ""},
    {"tank.observe","SCHNEIDER: The road widens into a vehicle yard.\nSCHNEIDER: There are sheltered edges. Watch first.","BIG BOSS: The supply lorry carries mines.\nBIG BOSS: Don't waste your resources, Snake."},
    {"tank.secure","SCHNEIDER: The eastern checkpoint leads towards\nSCHNEIDER: Building Two. I don't know its current guard.","BIG BOSS: Continue the mission. Find the scientist."},
    {"desert.survey","SCHNEIDER: The wheel tracks follow the supply road.\nSCHNEIDER: Your detector can survey unfamiliar ground.","BIG BOSS: Head towards the next building."},
    {"court.search","SCHNEIDER: The east rooms were used for stores.\nSCHNEIDER: Check the access-card locker.","BIG BOSS: Find the scientist. Stay alert."},
    {"court.secure","SCHNEIDER: Keep that card. The eastern service road\nSCHNEIDER: connects to the outer perimeter.","BIG BOSS: Continue towards Building Two."},
    {"roof.lookout","SCHNEIDER: The service catwalk has a windbreak.\nSCHNEIDER: You can return to the stores from here.","BIG BOSS: Watch the aircraft's movements.\nBIG BOSS: The roof armoury may have useful equipment."},
    {"roof.secure","SCHNEIDER: There's an emergency departure point\nSCHNEIDER: on the eastern edge.","BIG BOSS: Select the parachute before departure."},
    {"roof.detector","SCHNEIDER: That was a survey equipment store.\nSCHNEIDER: Look for something to check the ground.","BIG BOSS: Take useful equipment. Keep moving."},
    {"roof.detector_owned","SCHNEIDER: Keep the detector for the ground below.\nSCHNEIDER: The service deck is south of you.","BIG BOSS: Recover the parachute if you haven't."},
    {"roof.deck","SCHNEIDER: The service catwalk skirts the vents.\nSCHNEIDER: The other crossing is more exposed.","BIG BOSS: The blast suit can help in the wind.\nBIG BOSS: Keep the parachute for departure."},
    {"b2.approach","SCHNEIDER: The personnel entrance has a duty booth.\nSCHNEIDER: There's a screen on the south side.","BIG BOSS: Look like you belong, Snake.\nBIG BOSS: Keep your weapon out of sight."},
    {"b2.receiving","SCHNEIDER: You're in the receiving hall.\nSCHNEIDER: I don't know the revised interior plans.","BIG BOSS: Find the scientist. Keep your cover."},
    {"b2.works","SCHNEIDER: They weigh every load at the west end.\nSCHNEIDER: Bay One has the hold desk.","BIG BOSS: The lift is beyond the works.\nBIG BOSS: Use the drain walk if you need to."},
    {"b2.held","SCHNEIDER: The first bay runs round the scale.\nSCHNEIDER: You can pass it on foot.","BIG BOSS: Keep moving. Find the scientist."},
    {"b2.store","SCHNEIDER: They issue cards across the roof.\nSCHNEIDER: The south lift takes you back down.","BIG BOSS: Check the stores. Then take the south lift."},
    {"b2.carry","SCHNEIDER: Take the south lift beside the store.","BIG BOSS: Keep the card with you, Snake."},
    {"b2.lobby","SCHNEIDER: Door Five is east of the lift.","BIG BOSS: Check the lower lobby. Keep your cover."},
    {"b2.static","[Static. No reply from Schneider.]","BIG BOSS: I can hear you, Snake. Keep looking."},
    {"b2.records","SCHNEIDER: Records is west of the pumps.\nSCHNEIDER: Look for the white stripe.","BIG BOSS: Find out who signed for the transfer."},
    {"b2.return","SCHNEIDER: North lift. East of the pumps.","BIG BOSS: Keep the card. Check the other floors."},
    {"b2.six","SCHNEIDER: You can still get back through receiving.","BIG BOSS: Keep looking for the scientist."},
    {"late.contact.request","SCHNEIDER: Madnar asks for Ellen.\nSCHNEIDER: Return via the courtyard stair to the B1 upper store.","BIG BOSS: Continue the investigation, Snake."},
    {"late.contact.released","SCHNEIDER: Ellen is safe. Check the service link beside her station.\nSCHNEIDER: The original return route stays open.","BIG BOSS: Continue the investigation, Snake."},
    {"late.contact.link","SCHNEIDER: Both service link stations are open.\nSCHNEIDER: Return to the scientist on Building Two's second floor.","BIG BOSS: Continue the investigation, Snake."},
    {"late.contact.reported","SCHNEIDER: Madnar acknowledged the release. Check the west observation chart in the development gallery.","BIG BOSS: Continue the investigation, Snake."},
    {"desert2.approach","SCHNEIDER: The ridge is north; service posts run south.\nSCHNEIDER: Both lead east. Check the signs.","BIG BOSS: Proceed east. The old mast should mark the approach."},
    {"desert2.read","SCHNEIDER: The survey marker records two passable routes.\nSCHNEIDER: The old mast is out of service.","BIG BOSS: Continue east towards Building Three."},
    {"desert2.arrival","SCHNEIDER: This is the Building Three threshold.\nSCHNEIDER: The western return remains open.","BIG BOSS: Continue your investigation, Snake."},
    {"water.search", "SCHNEIDER: The service passages have dry edges. Check the route before you wade.", "BIG BOSS: Do not risk your life for a detour, Snake."},
    {"water.gear", "SCHNEIDER: There are dry refuges between the crossings. Use your breathing gear if you need it.", "BIG BOSS: Keep the way back in mind."},
    {"water.exit", "SCHNEIDER: You have confirmed the far refuge. The dry return remains an option.", "BIG BOSS: Continue the investigation."},
    {"duck.observe", "SCHNEIDER: I cannot see the detention room. Check who is in your line of fire.", "BIG BOSS: Protect the contacts. A clear shot is worth waiting for."},
    {"duck.release", "SCHNEIDER: The contacts can be approached now. Check both positions.", "BIG BOSS: Confirm their safety before moving on."},
    {"duck.clear", "SCHNEIDER: Both contacts have been released. You can return the way you came.", "BIG BOSS: Continue the investigation, Snake."},
    {"tx.chart", "SCHNEIDER: I don't know those displays. Look for the instructions in the gallery.", "BIG BOSS: Observe the installation. Do not assume you know its function."},
    {"tx.record", "SCHNEIDER: Compare each display with the chart you found. You can wait for a match.", "BIG BOSS: Record what you actually see."},
    {"tx.complete", "SCHNEIDER: Your observations are recorded. That does not tell us how to disable it.", "BIG BOSS: Keep investigating. That survey alone does not establish a weakness."},
    {"escape.observe", "SCHNEIDER: The marked route has a choice of branches. Walk it first if you want.", "BIG BOSS: This is reconnaissance, not an evacuation order."},
    {"escape.complete", "SCHNEIDER: You have recorded a route. Recheck it if you need to.", "BIG BOSS: Return to the investigation. There is no evacuation order."},
    {"late.contact.meet","SCHNEIDER: Look for the scientist in the north laboratory, B2 second floor, before the thermal wing.","BIG BOSS: Find out what he knows before you investigate the machine."},
    {"tx.confirm","SCHNEIDER: All three observations are recorded. Return to the east station to confirm the objective.","BIG BOSS: Confirm the result before moving on."},
    {"tx.offline","SCHNEIDER: The machine is offline. Find the eastern approach.","BIG BOSS: Stand by for further instructions."},
    {"final.directive","SCHNEIDER: The machine is offline. The east service passage remains open.","BIG BOSS: Snake. End the operation."},
    {"final.silent","SCHNEIDER: The east service passage remains open. Check the west reserve if needed.","[No response from HQ.]"},
    {"final.escape","SCHNEIDER: Confirm either marked passage. Keep going east to extraction.","[No response from HQ.]"},
};
static_assert(sizeof(Records)/sizeof(Records[0])==static_cast<unsigned>(Context::Count));
constexpr const Record& Read(Context c){return Records[static_cast<unsigned>(c)];}
// Keep local resistance advice and the original received snapshot. Only
// replace obsolete HQ search orders after the saved first conversation.
constexpr const char* Reply(Context c,bool resistance,bool met){
    if(resistance)return Read(c).Resistance;
    if(met&&(c==Context::TankSecure||c==Context::CourtSearch||c==Context::B2Receiving||c==Context::Held||c==Context::Six))
        return Read(Context::LateRequest).Command;
    return Read(c).Command;
}
}
