#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGRoofRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGUpperWingRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGCombatRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGUtilityRules.h"
#include <algorithm>
#include <cassert>
#include <limits>

int main() {
    using namespace Roof;
    namespace U = UpperWing;
    // Exercise the mission's real gate, including invalid saves.
    constexpr unsigned won = U::Blast | U::Infrared | U::KidDefeated;
    static_assert(U::RoofReady(won | U::Parachute));
    static_assert(U::RoofReady(won) && !U::RoofReady(U::Parachute));
    static_assert(!U::DescentPrepared(won,true)&&!U::DescentPrepared(won|U::Parachute,false)&&U::DescentPrepared(won|U::Parachute,true));
    static_assert(CentrelineLength(false)==700&&CentrelineLength(true)==2000);
    static_assert(!U::RoofReady(won | U::Parachute | 64u));
    static_assert(Exhaust(18400,0,-11) && !Exhaust(18400,400,-11) && !Exhaust(18400,0,440));
    static_assert(Exposed(19350,0,-11) && !Exposed(19350,650,-11) && !Exposed(19350,0,440));
    static_assert(Sheltered(19350,650,-11) && !Sheltered(19350,0,-11));
    static_assert(!Exposed(BridgeStart,0,-11) && !Exposed(BridgeEnd,0,-11));
    assert(!Gust(0) && !Gust(4.99) && Gust(5) && Gust(7.99) && !Gust(8) && Gust(13));
    assert(!Gust(-1) && !Gust(std::numeric_limits<double>::infinity()));

    // Barracks victory unlocks roof access. Active selection independently protects.
    const Wind calm = ReadWind(4.99,false);
    const Wind gust = ReadWind(5,false);
    const Wind equipped = ReadWind(5,true);
    assert(calm.SpeedLimit(true)==280.f && gust.SpeedLimit(true)==160.f);
    assert(gust.ChangedFrom(calm) && equipped.ChangedFrom(gust) && gust.ChangedFrom(equipped));
    assert(!equipped.ChangedFrom(ReadWind(7.99,true)));
    assert(ReadWind(8,true).ChangedFrom(equipped));
    assert(equipped.SpeedLimit(true)==NoWindLimit && ReadWind(8,true).SpeedLimit(true)==NoWindLimit);
    assert(gust.SpeedLimit(false)==NoWindLimit);
    for (float speed : {95.f,120.f,170.f,210.f,350.f,600.f,Combat::EvadeSpeed}) {
        assert(std::min(speed,equipped.SpeedLimit(true)) == speed);
        assert(std::min(speed,gust.SpeedLimit(true)) == std::min(speed,160.f));
    }

    // Simulate a switch each way while the exposed line is gusting.
    for (int hz : {30,60,120}) {
        Wind previous = ReadWind(5,false);
        int changes = 0;
        for (int frame=0; frame<3*hz; ++frame) {
            const bool wearing = frame>=hz && frame<2*hz;
            const Wind now = ReadWind(5.+double(frame)/hz,wearing);
            assert(now.SpeedLimit(true) == (wearing ? NoWindLimit : 160.f));
            changes += now.ChangedFrom(previous);
            previous = now;
        }
        assert(changes==2);
    }

    Utility::Exposure exposure;
    assert(!exposure.Step(.01,true) && !exposure.Step(.5,true));
    assert(!exposure.Step(.2,false) && !exposure.Inside);
    assert(!exposure.Step(.01,true) && !exposure.Step(.5,true) && exposure.Step(.11,true));

    for (int direction : {-1,1}) {
        for (int step=0; step<=2300; step+=5) {
            const int x=direction>0 ? 18500+step : 20800-step;
            assert(Walkable(x,ExposedY) && Walkable(x,ShelteredY));
            assert(gust.SpeedLimit(Exposed(x,ShelteredY,-11)) == NoWindLimit);
            const bool midspan=x>BridgeStart && x<BridgeEnd;
            assert(gust.SpeedLimit(Exposed(x,ExposedY,-11)) == (midspan ? 160.f : NoWindLimit));
        }
    }
    assert(!Walkable(19350,325) && !Walkable(19350,-650));
    for (auto r : Parapets) {
        assert(r.D>0);
        assert(!(r.X==BridgeStart && InFloor(r,BridgeStart,ExposedY)));
        assert(!(r.X==BridgeStart && InFloor(r,BridgeStart,ShelteredY)));
    }
}
