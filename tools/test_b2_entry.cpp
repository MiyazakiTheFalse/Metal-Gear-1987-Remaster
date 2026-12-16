#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGB2EntryRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace B2Entry;
    static_assert(AtCheck(33260,0,-11)&&!AtCheck(33410,0,-11)&&!AtCheck(33260,0,440));
    static_assert(!CloseSafe(33400,0,-11)&&!CloseSafe(33550,0,-11)&&CloseSafe(33700,0,-11));
    static_assert(InSightZone(32920,-790,-11)&&InSightZone(33260,0,-11));
    for(unsigned i=0;i<128;++i)assert(Eligible(i&1,i&2,i&4,i&8,i&16,i&32,i&64)==(i==127));
    for(unsigned i=0;i<16;++i)assert(ValidAdmission(i&1,i&2,i&4,i&8)==(i==15));
    for(int hz:{30,60,120}){
        Check c;bool admitted=false;int writes=0;
        assert(c.Start(false)==Event::None);
        assert(!Admit(admitted,c,[&]{++writes;return true;}));assert(writes==0);
        assert(c.Start(true)==Event::Started);
        assert(c.Step(1.f/hz,false)==Event::Interrupted);
        assert(c.Start(true)==Event::None);
        for(int i=0;i<3*hz;++i)c.Step(1.f/hz,false);
        assert(c.Start(true)==Event::Started);
        Event e=Event::None;for(int i=0;i<2*hz&&e!=Event::Ready;++i)e=c.Step(1.f/hz,true);
        assert(e==Event::Ready&&!c.Open);
        assert(!Admit(admitted,c,[&]{++writes;return false;}));
        assert(!admitted&&!c.Open&&writes==1);
        for(int i=0;i<3*hz;++i)c.Step(1.f/hz,false);
        assert(c.Start(true)==Event::Started);
        e=Event::None;for(int i=0;i<2*hz&&e!=Event::Ready;++i)e=c.Step(1.f/hz,true);
        assert(e==Event::Ready&&Admit(admitted,c,[&]{++writes;return true;}));
        assert(admitted&&c.Open&&writes==2);
        c.Reset();assert(c.Start(true)==Event::Started);
        e=Event::None;for(int i=0;i<2*hz&&e!=Event::Ready;++i)e=c.Step(1.f/hz,true);
        assert(e==Event::Ready&&Admit(admitted,c,[&]{++writes;return false;}));
        assert(c.Open&&writes==2);
    }
}
