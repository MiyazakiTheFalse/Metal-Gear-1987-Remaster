#include "../unreal/MGRemaster/Source/MGRemaster/Private/BellHouseArt.h"
#include <cassert>
#include <cstdio>
#include <vector>

namespace {
struct Instance {
    double X,Y,Z,W,D,H;
};
struct Batch {
    std::vector<Instance> Parts;
    Batch()=default;
    Batch(const Batch&)=delete;
    void operator()(Foundry::Finish F,double X,double Y,double Z,double W,double D,double H,
                    double Pitch=0,double Roll=0,double Yaw=0){
        assert(F>=Foundry::Black && F<Foundry::Count);
        for(double v:{X,Y,Z,W,D,H,Pitch,Roll,Yaw})assert(std::isfinite(v));
        assert(W>0&&D>0&&H>0);
        Parts.push_back({X,Y,Z,W,D,H});
    }
    bool Contains(Instance Target) const{
        for(const auto& p:Parts)
            if(p.X==Target.X&&p.Y==Target.Y&&p.Z==Target.Z&&p.W==Target.W&&
               p.D==Target.D&&p.H==Target.H)return true;
        return false;
    }
};
}
int main(){
    using namespace BellHouse;
    Batch Environment;
    BellArt::Interior(Environment);
    for(int x:{SecurityX,TransferX})for(int i=0;i<StairCount;++i){
        const double h=double((i+1)*Riser);
        assert(Environment.Contains({double(x),double(StairStart+i*Tread+Tread/2),
            GroundZ+h*.5,StairWidth,Tread,h}));
    }
    auto Check=[&](const Block& b,int z){
        assert(Environment.Contains({double(b.X),double(b.Y),z+b.H*.5,double(b.W),double(b.D),double(b.H)}));
    };
    for(const auto& b:Opening::Blocks)Check(b,GroundZ);
    for(const auto& b:GroundWalls)Check(b,GroundZ);
    for(const auto& b:LoftWalls)Check(b,LoftZ);
    for(const auto& b:{YardGate,CardGate,LowerGate,UpperGate}){
        Batch Door;
        BellArt::Shutter(Door,b.W,b.D,b.H);
        assert(Door.Contains({0,0,0,double(b.W),double(b.D),double(b.H)}));
    }
    Batch Platform;
    BellArt::CarDeck(Platform);
    assert(Platform.Contains({0,0,0,CarSize,CarSize,40}));
    std::printf("Opening art: %zu static parts, %zu moving parts, all stair and wall solids matched\n",
                Environment.Parts.size(),Platform.Parts.size());
}
