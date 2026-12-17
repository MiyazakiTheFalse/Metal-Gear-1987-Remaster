#include "../unreal/MGRemaster/Source/MGRemaster/Private/GuardPerception.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace GuardPerception;
static MgGuardFrame Frame(float hz,float metres,float noise,bool sight){
    MgGuardFrame f{};
    f.guard_forward={1,0};f.player_pos={metres,0};
    f.vision_range_m=12;f.vision_half_angle_deg=55;f.hearing_range_m=11;
    f.visibility=1;f.noise=noise;f.line_of_sight=sight?1:0;f.delta_seconds=1/hz;
    return f;
}
int main(){
    for(float hz:{30.f,60.f,120.f}){
        auto f=Frame(hz,5,.3f,true);
        float t=0,warning=-1;
        while(t<4){
            const auto x=Step(f);f.suspicion=x.suspicion;t+=f.delta_seconds;
            if(x.state>=1&&warning<0)warning=t;
            if(x.state==3)break;
        }
        assert(warning>0 && t<2 && t-warning>=.75f);
        std::printf("%.0f Hz: warning %.3f s, alert %.3f s, response %.3f s\n",hz,warning,t,t-warning);
        auto sound=Frame(hz,1,1,false);
        for(int i=0;i<20*hz;++i){auto q=Step(sound);assert(q.state<2);assert(!q.sees_player);sound.suspicion=q.suspicion;}
        assert(std::abs(sound.suspicion-.58f)<.001f);
        auto wall=Frame(hz,3,.3f,false);
        wall.hearing_range_m=HearingRange(true,wall.noise);wall.noise=HearingNoise(true,wall.noise);
        for(int i=0;i<20*hz;++i){auto q=Step(wall);assert(q.state==0&&!q.hears_player&&!q.sees_player);wall.suspicion=q.suspicion;}
        auto silence=Frame(hz,3,0,false);silence.suspicion=1;
        for(int i=0;i<5*hz;++i)silence.suspicion=Step(silence).suspicion;
        assert(silence.suspicion==0);
        // Wrong-floor callers supply zero sight/noise to either perception implementation.
        auto otherFloor=Frame(hz,0,0,false);otherFloor.visibility=0;otherFloor.hearing_range_m=0;
        for(int i=0;i<20*hz;++i){auto q=Step(otherFloor);assert(q.state==0&&!q.sees_player&&!q.hears_player);otherFloor.suspicion=q.suspicion;}
        auto behind=Frame(hz,3,0,true);behind.player_pos.x=-3;
        assert(!Step(behind).sees_player);
        auto crouch=Frame(hz,5,.08f,true);crouch.visibility=.36f;
        assert(Step(crouch).suspicion<Step(Frame(hz,5,.3f,true)).suspicion);
    }
    for(float hz:{30.f,60.f,120.f}){
        bool memory=false; float lost=0,remaining=0,dt=1/hz;
        MgGuardResult warning{};warning.state=2;
        assert(AdvanceAlert(warning,dt,memory,lost,remaining)==1);
        MgGuardResult seen{};seen.state=3;seen.sees_player=1;seen.visual_threat=.7f;
        assert(AdvanceAlert(seen,dt,memory,lost,remaining)==3 && memory);
        MgGuardResult hidden{};hidden.hears_player=1;
        unsigned prior=3;bool evasion=false,caution=false,normal=false;
        for(int i=0;i<12*hz;++i){
            unsigned state=AdvanceAlert(hidden,dt,memory,lost,remaining);
            assert(state<=prior);prior=state;
            evasion|=state==2;caution|=state==1;normal|=state==0;
            if(i<int(.9f*hz))assert(state==3);
        }
        assert(evasion&&caution&&normal&&!memory&&remaining==0);
        assert(AdvanceAlert(seen,dt,memory,lost,remaining)==3);
        for(int i=0;i<2*hz;++i)AdvanceAlert(hidden,dt,memory,lost,remaining);
        assert(lost>1.2f);
        MgGuardResult reacquired{};reacquired.sees_player=1;reacquired.visual_threat=.2f;
        assert(AdvanceAlert(reacquired,dt,memory,lost,remaining)==3 && lost==0);
    }
    assert(!CanStrike(false,true,100)&&!CanStrike(true,false,100)&&!CanStrike(true,true,200));
    assert(CanStrike(true,true,100));
    assert(HearingRange(true,.95f)==4.f&&HearingRange(false,.3f)==11.f);
}
