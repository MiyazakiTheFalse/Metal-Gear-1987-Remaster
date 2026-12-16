#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGSurveillanceRules.h"
#include <cassert>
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
    for(float hz:{30.f,60.f,120.f}){
        State s;float dt=1/hz,t=0,warning=-1;int alarms=0;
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
