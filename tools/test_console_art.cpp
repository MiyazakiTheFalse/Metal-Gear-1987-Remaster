#include "../unreal/MGRemaster/Source/MGRemaster/Private/TideworksArt.h"
#include <array>
#include <cassert>
#include <vector>
#include <iostream>

using Part=std::array<double,10>;
struct Sink {
    std::vector<Part> Parts;
    void operator()(Foundry::Finish F,double X,double Y,double Z,double W,double D,double H,
                    double Pitch=0,double Roll=0,double Yaw=0){
        Parts.push_back({static_cast<double>(F),X,Y,Z,W,D,H,Pitch,Roll,Yaw});
    }
};
int main(){
    Sink Body;
    Foundry::ConsoleBody(Body);
    assert(Body.Parts.size()==2);
    const Part Pedestal={Foundry::Black,0,0,0,50,50,124,0,0,0};
    const Part Head={Foundry::Iron,0,0,19,53,53,65,0,0,0};
    assert(Body.Parts[0]==Pedestal&&Body.Parts[1]==Head);
    for(int Bars=1;Bars<=3;++Bars)for(bool Used : {false,true}){
        Sink All,Indicators;
        Foundry::Console(All,Bars,Used);
        Foundry::ConsoleIndicators(Indicators,Bars,Used);
        auto Combined=Body.Parts;
        Combined.insert(Combined.end(),Indicators.Parts.begin(),Indicators.Parts.end());
        assert(Combined==All.Parts);
        assert(Indicators.Parts.size()==static_cast<unsigned>(1+4*Bars+4+(Bars==2?11:0)+(Used?0:1)));
        assert(Indicators.Parts[0][0]==static_cast<double>(Used?Foundry::Petrol:Foundry::Amber));
        unsigned Glow=0,Marker=0;
        for(auto& P:Indicators.Parts){
            if(P[0]==static_cast<double>(Used?Foundry::Zinc:Foundry::Lamp)&&P[3]==26)++Glow;
            if(P[0]==static_cast<double>(Used?Foundry::Visor:Foundry::Amber)&&P[3]==-61)++Marker;
        }
        assert(Glow==static_cast<unsigned>(4*Bars)&&Marker==4);
    }
    std::cout<<"Console housing dimensions, state colours, bars, wheel and fallback composition passed\n";
}
