#pragma once
#include <cstddef>
namespace CodecExpansion {
enum class Context { None, TankObserve,TankSecure,DesertSurvey,CourtSearch,CourtSecure,RoofLookout,RoofSecure,RoofDetector,RoofDetectorOwned,RoofDeck,B2Approach,B2Receiving };
struct Evidence {bool opening=false,atCourt=false,tank=false,tankWon=false,desert=false,card4=false,roofReady=false,detectorRoom=false,detector=false,lookout=false,hindWon=false,deck=false,b2=false,b2Inside=false;};
constexpr Context Select(Evidence e){
    if(e.opening)return Context::None;
    if(e.atCourt){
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
};
constexpr const Record& Read(Context c){return Records[static_cast<unsigned>(c)];}
}
