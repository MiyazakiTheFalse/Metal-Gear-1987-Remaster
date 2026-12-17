#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBellHouseRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/B1Lookdev.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace BellHouse;

static void round_trip(int hz, bool remoteFirst) {
    Lift l;
    for(int trip=0; trip<4; ++trip) {
        const bool up=!(trip%2);
        const bool remote=(trip<2)==remoteFirst;
        assert(l.Open(!up)&&!l.Open(up));
        assert(l.Request(up,true,false)==Action::None);
        assert(l.Request(!up,false,true)==Action::None);
        assert(l.Request(!up,false,false)==Action::None);
        const auto cmd=l.Request(remote?up:!up,!remote,remote);
        assert(cmd==(remote?Action::Call:Action::Ride));
        assert(!l.Begin(cmd,false) && l.Open(!up));
        assert(l.Begin(cmd,true));
        assert(!l.Begin(cmd,true)&&!l.Open(false)&&!l.Open(true));
        assert(l.Request(up,false,true)==Action::Busy);
        assert(!l.Step(-1.)&&!l.Step(std::numeric_limits<double>::infinity()));
        assert(!l.Step(std::numeric_limits<double>::quiet_NaN())&&l.Elapsed==0.);
        double z=l.Height();
        int frames=0;
        while(l.Moving) {
            assert(!l.Open(false)&&!l.Open(true));
            const bool arrived=l.Step(1./hz);
            assert(arrived==!l.Moving);
            assert((l.Height()-z)*(up?1:-1)>0.);
            assert(std::abs(l.Height()-z)<=Rise*1.5/(Lift::Seconds*hz)+1.e-6);
            z=l.Height();
            ++frames;assert(frames<=hz*3);
        }
        assert(std::abs(frames/double(hz)-Lift::Seconds)<1.e-6);
        assert(l.Open(up)&&!l.Open(!up)&&!l.Step(10.));
        assert(z==(up?LoftZ:GroundZ));
    }
}

int main(){
    using namespace B1Lookdev;
    unsigned shadows=0;
    for(auto L:Yard){assert(L.X>=Opening::MinX&&L.X<=Opening::MaxX&&std::abs(L.Y)<=1000);shadows+=L.Shadow?1:0;}
    assert(shadows==2);
    for(int i=0;i<Foundry::Count;++i){
        const auto S=Material(static_cast<Foundry::Finish>(i));
        assert(S.Flow==0.f&&S.Roughness>=.1f&&S.Roughness<=1.f&&S.Metallic>=0.f&&S.Metallic<=1.f);
        assert((S.Emission>0.f)==(i==Foundry::Lamp));
    }
    for(bool ready:{false,true})for(bool moving:{false,true})for(bool atTop:{false,true})for(bool top:{false,true}){
        Lift L;L.AtTop=atTop;L.Moving=moving;
        assert(ReadLanding(L,top,ready)==(!ready?Landing::Away:moving?Landing::Moving:L.Open(top)?Landing::Board:Landing::Away));
    }
    static_assert(GasColour(true)!=GasColour(false)&&LandingColour(Landing::Board)!=LandingColour(Landing::Moving));
    unsigned valid=0,legacy=0,opened=0;
    for(unsigned s=0;s<2048;++s){
        if(!Opening::Valid(s))continue;
        ++valid;
        if(s<512){++legacy;assert(!YardOpen(s));}
        if(YardOpen(s))++opened;
        const auto t=Release(s);
        assert(Opening::Valid(t)&&((s&t)==s)&&Release(t)==t);
        assert(YardOpen(t)==Opening::Gate1(s));
        assert(Opening::Gate1(t)==Opening::Gate1(s));
        assert(Opening::CanCapture(t)==Opening::CanCapture(s));
        assert(EastOpen(t)==Opening::Gate2(s));
        assert(!EastOpen(s)||Opening::CanCapture(s));
        if(!Opening::Gate1(s))assert(s==t);
        for(auto b:{Opening::Card2,Opening::GasMask,Opening::GasRation,Opening::VentOff,Opening::Intel})
            assert(Release(Opening::Acquire(s,b))==Opening::Acquire(Release(s),b));
    }
    assert(valid==135&&legacy==71&&opened==64);
    assert(!Opening::Valid(Opening::YardLink|Opening::Brief));
    assert(InsideCar(Car.X,Car.Y)&&!InsideCar(Car.X,LowerLip+35));
    assert(OnLanding(Car.X,LowerLip-60,false)&&!OnLanding(Car.X,LowerLip-60,true));
    assert(OnLanding(Car.X,UpperLip+60,true)&&!OnLanding(Car.X,UpperLip+195,true));
    assert(!OnLanding(Car.X+310,UpperLip+60,true));
    assert(LevelFeet(GroundZ+2,false)&&LevelFeet(LoftZ+2,true)&&!LevelFeet(0,false));
    assert(OnStair(SecurityX,1220,SecurityX)&&!OnStair(SecurityX,1220,TransferX));
    assert(!Upstairs(GroundZ+89)&&Upstairs(LoftZ+38));
    for(int hz:{30,60,120}){
        round_trip(hz,true);round_trip(hz,false);
        std::printf("%d Hz: 8 trips, 2.4s each, interlocks and monotonic motion passed\n",hz);
    }
    Lift hitch;
    assert(hitch.Begin(Action::Ride,true)&&hitch.Step(8.)&&hitch.Open(true));
    std::printf("%u states, %u legacy, %u opened yard links. Rules only.\n",valid,legacy,opened);
}
