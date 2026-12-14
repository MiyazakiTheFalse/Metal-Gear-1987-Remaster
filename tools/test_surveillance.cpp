#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGSurveillanceRules.h"
#include <cassert>
#include <initializer_list>
using namespace Surveillance;
int main(){
    assert(!InView(1,300,false)&&!InView(1,651,true)&&!InView(-1,300,true));
    assert(InView(1,300,true));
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
        State glimpse;
        for(int i=0;i<int(.2f*hz);++i)glimpse.Step(dt,true);
        for(int i=0;i<int(.5f*hz);++i)glimpse.Step(dt,false);
        assert(glimpse.Threat()==0&&!glimpse.Confirmed);
    }
}
