#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGUpperWingRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGRoofRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGDogRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    namespace U=UpperWing;
    for(unsigned s=0;s<128;++s){
        assert(U::RoofReady(s)==(U::Valid(s)&&U::Has(s,U::KidDefeated)));
        for(bool worn:{false,true})assert(U::DescentPrepared(s,worn)==(U::RoofReady(s)&&U::Has(s,U::Parachute)&&worn));
    }
    static_assert(Roof::CentrelineLength(false)==700&&Roof::CentrelineLength(true)==2000);
    for(int hz:{30,60,120}){
        DogRules::Routine d;
        assert(d.Step(1.f/hz,true)&&!d.East);
        assert(d.Step(1.f/hz,false)&&d.Left>0);
        d.Interrupt();assert(!d.Step(1.f/hz,false)&&d.Left==0);
        assert(!d.Step(1.f/hz,true)&&d.East);
        assert(d.Step(1.f/hz,true)&&!d.East);
        for(int i=0;i<3*hz;++i)d.Step(1.f/hz,false);
        assert(d.Left==0);
    }
}
