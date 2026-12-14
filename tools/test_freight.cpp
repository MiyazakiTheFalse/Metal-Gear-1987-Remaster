#include <initializer_list>
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FreightRules.h"
#include <cassert>
#include <cstdio>
using namespace Freight;
int main(){
 assert(Axis(.16)==0 && Axis(-.1)==0 && Axis(0)==0 && Axis(1)==1 && Axis(-1)==-1);
 assert(std::abs(Axis(.58)-.5)<1e-6 && Axis(-.58)==-Axis(.58));
 const unsigned Log=Tideworks::Record|Tideworks::Intake|Tideworks::Relay|Tideworks::Quay;
 assert(HasManifest(2,63,Log));
 assert(!HasManifest(1,63,Log) && !HasManifest(2,31,Log) && !HasManifest(2,63,64));
 assert(!HasManifest(2,63,Log|256) && !HasManifest(2,63,Log^64));
 Run Imported; Imported.Arrive(HasManifest(2,63,Log));
 Imported.Use(Station::Dispatch);Imported.Step(6);Imported.Use(Station::Return);
 Imported.Step(5);Imported.Use(Station::Intercom);Imported.Step(13);
 assert(Imported.Witness && !Imported.Open());
 Run Other=Imported;
 Imported.Use(Station::Return); Other.Use(Station::Dispatch);
 assert(Imported.Amnesty && Other.Open() && !Other.Amnesty);
 for(int Hz:{30,60,120}) for(bool Book:{false,true}){
    Run R;
    auto Wait=[&](int Seconds){for(int I=0;I<Hz*Seconds;++I)R.Step(1./Hz);};
    R.Use(Station::Exit);R.Use(Station::Return);assert(!R.Open());
    if(Book)R.Use(Station::Register);
    for(int I=0;I<2;++I){
        R.Use(Station::Dispatch);Wait(11);assert(R.Stage==Phase::Waiting);
        R.Use(Station::Dispatch);assert(R.Stage==Phase::Waiting);Wait(5);
    }
    R.Use(Station::Dispatch);Wait(12);assert(R.Stage==Phase::Racing);
    R.Use(Station::Return);Wait(5);R.Use(Station::Dispatch);assert(!R.Open());
    R.Use(Station::Intercom);R.Use(Station::Dispatch);assert(!R.Open());Wait(11);
    if(!Book){assert(R.Stage==Phase::Holding);Wait(5);R.Use(Station::Intercom);Wait(7);}
    R.Use(Book?Station::Return:Station::Dispatch);
    assert(R.Open() && R.Amnesty==Book);R.Use(Station::Exit);assert(R.Stage==Phase::Released);
    R.Use(Station::Receipt);assert(R.Copy && !R.Bag);
    R.Use(Station::Basket);assert(R.Bag);
    R.Use(Station::Receipt);assert(R.Copy);
    R.Use(Station::Exit);assert(R.Stage==Phase::Complete);
    Run Fresh;Fresh.Use(Station::Dispatch);
    for(int I=0;I<Hz*7;++I)Fresh.Step(1./Hz);
    Fresh.Use(Station::Return);assert(Fresh.Stage==Phase::Holding);
 }
 std::puts("Freight rules passed at 30, 60 and 120 Hz");
}
