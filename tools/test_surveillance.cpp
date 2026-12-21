#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGCameraPresentation.h"
#include <cassert>
#include <limits>
#include <initializer_list>
using namespace Surveillance;
int main(){
    assert(!InView(1,300,false)&&!InView(1,651,true)&&!InView(-1,300,true));
    assert(InView(1,300,true));
    static_assert(Local(8890,-958,-100)&&Local(9320,958,-100));
    static_assert(Local(8500,0,-100)&&!Local(8890,-958,200)&&!Local(8890,-958,-400));
    static_assert(!Local(8100,0,-100)&&!Local(10300,0,-100)&&!Local(8900,1300,-100));
    static_assert(JamEligible(true,true,800)&&!JamEligible(false,true,100)&&
        !JamEligible(true,false,100)&&!JamEligible(true,true,801));
    assert(ScanFactor(.21f,false)==.65f&&ScanFactor(.36f,false)==.65f);
    assert(ScanFactor(.36f,true)==1.f&&ScanFactor(1.f,false)==1.f);
    assert(Sweep(0,0)==-Arc&&Sweep(4,0)==Arc&&Sweep(8,0)==-Arc);
    static_assert(Bars(ReadSignal(false,0))==1&&Bars(ReadSignal(false,1))==2);
    static_assert(Bars(ReadSignal(false,2))==3&&Bars(ReadSignal(false,3))==3);
    static_assert(Bars(ReadSignal(true,3))==0&&ReadSignal(true,0)==Signal::Disrupted);
    PanCycle paused;
    assert(!paused.Advance(std::numeric_limits<float>::quiet_NaN())&&!paused.Advance(-1.f));
    assert(!paused.Advance(0.f)&&paused.Yaw()==-Arc);
    assert(!paused.Advance(40.f)&&paused.Yaw()==-Arc);
    State hitch;
    assert(hitch.Jam(JamTime)&&!hitch.Step(.5f,true)&&hitch.Disabled==7.5);
    assert(!hitch.Step(7.5f,true)&&!hitch.Watching&&hitch.Disabled==0.);
    assert(!hitch.Step(2.f,true)&&hitch.Watching&&hitch.Suspicion<=.1f);
    for(float hz:{30.f,60.f,120.f}){
        State s;float dt=1/hz,t=0,warning=-1;int alarms=0;
        for(const auto& camera:Cameras){
            PanCycle cycle{camera.Phase};
            assert(cycle.Yaw()==Sweep(0,camera.Phase));
            int turns=0;
            for(int frame=1;frame<=int(80*hz);++frame){
                turns+=cycle.Advance(dt);
                assert(std::abs(cycle.Yaw()-Sweep(frame/hz,camera.Phase))<.001f);
                assert(cycle.Time>=0.&&cycle.Time<Period);
            }
            assert(turns==20);
        }
        State shot;
        for(int i=0;i<int(2*hz);++i)shot.Step(dt,true);
        assert(shot.Watching&&shot.HoldsAccess());
        assert(shot.Jam(PulseTime)&&!shot.Watching&&shot.HoldsAccess());
        assert(!shot.Jam(PulseTime)&&!shot.Jam(-1.f)&&!shot.Jam(std::numeric_limits<float>::infinity()));
        for(int i=0;i<int(2*hz);++i)shot.Step(dt,true);
        assert(!shot.Watching&&shot.HoldsAccess()&&shot.Threat()==2);
        assert(shot.Jam(JamTime)&&!shot.Jam(PulseTime)); // never shorten interference
        for(int i=0;i<int(8*hz);++i)assert(!shot.Step(dt,true)&&!shot.Watching);
        assert(!shot.HoldsAccess()&&shot.Disabled==0.);
        shot.Step(dt,true);
        assert(shot.Watching);
        while(t<2){
            alarms+=s.Step(dt,true);t+=dt;
            if(s.Threat()==1&&warning<0)warning=t;
            if(s.Threat()==3)break;
        }
        assert(alarms==1&&warning>0&&t-warning>.70f&&s.HoldsAccess());
        assert(s.Jam(JamTime)&&s.Confirmed&&!s.Jam(JamTime));
        for(int i=0;i<int(6*hz);++i)s.Step(dt,true);
        assert(!s.HoldsAccess()&&s.Confirmed);
        for(int i=0;i<int(5*hz);++i)s.Step(dt,false);
        assert(!s.Confirmed&&s.Threat()==0);
        // Cautious posture buys time but never defeats a sustained direct scan.
        State upright,crouched,tracked,box;
        for(int i=0;i<int(hz);++i){
            upright.Step(dt,true,false,ScanFactor(1.f,false));
            crouched.Step(dt,true,false,ScanFactor(.36f,false));
            tracked.Step(dt,true,true,ScanFactor(.36f,false));
            box.Step(dt,true,false,ScanFactor(.36f,true));
        }
        assert(crouched.Suspicion<upright.Suspicion&&tracked.Suspicion>crouched.Suspicion);
        assert(box.Suspicion==upright.Suspicion&&!crouched.Confirmed);
        for(int i=0;i<int(2*hz);++i)crouched.Step(dt,true,false,.65f);
        assert(crouched.Confirmed&&crouched.HoldsAccess());
        // Another floor supplies no new evidence, never deletes camera memory.
        assert(!crouched.Step(dt,false)&&crouched.Confirmed);
        for(int i=0;i<int(11*hz);++i)crouched.Step(dt,false);
        assert(!crouched.Confirmed&&!crouched.HoldsAccess());
        State glimpse;
        for(int i=0;i<int(.2f*hz);++i)glimpse.Step(dt,true);
        for(int i=0;i<int(.5f*hz);++i)glimpse.Step(dt,false);
        assert(glimpse.Threat()==0&&!glimpse.Confirmed);
    }
}
