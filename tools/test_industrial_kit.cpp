#include "../unreal/MGRemaster/Source/MGRemaster/Private/BellHouseArt.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/SortingFloor.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/EncounterArt.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

namespace {
using Box=std::array<double,10>;
struct Preview {
    std::vector<Box> Boxes;
    void operator()(Foundry::Finish f,double x,double y,double z,double w,double d,double h,
                    double pitch=0,double roll=0,double yaw=0){
        Boxes.push_back({double(f),x,y,z,w,d,h,pitch,roll,yaw});
    }
};
struct Detailed:Preview {
    using Preview::operator();
    std::array<unsigned,Industrial::Count> Counts{};
    std::vector<Industrial::Body> Bodies;
    void operator()(const Industrial::Body& b){
        ++Counts[b.Role];
        Bodies.push_back(b);
        b.Fallback(*this);
    }
};
bool near(double a,double b){return std::abs(a-b)<1.e-6;}
void fit(const Industrial::Body& b){
    const auto& m=Industrial::Models[b.Role];
    auto t=b.Fit();
    assert(t.XScale>0&&t.YScale>0&&t.ZScale>0);
    assert(t.Yaw==((b.Role==Industrial::Fold&&b.W>b.D)?90.:0.));
    const double x=m.W*t.XScale,y=m.D*t.YScale;
    assert(near(b.W,t.Yaw?y:x)&&near(b.D,t.Yaw?x:y)&&near(b.H,m.H*t.ZScale));
}
void shutter(int w,int d,int h){
    Preview legacy;
    Detailed art;
    BellArt::Shutter(legacy,w,d,h);
    BellArt::Shutter(art,w,d,h);
    assert(legacy.Boxes==art.Boxes);
    assert(art.Counts[Industrial::Fold]>0&&art.Boxes.size()==art.Bodies.size()+5);
    const Box backing={Foundry::Black,0,0,0,double(w),double(d),double(h),0,0,0};
    assert(art.Boxes[0]==backing);
    double z=-h*.5+14;
    for(const auto& b:art.Bodies){
        fit(b);
        assert(b.Role==Industrial::Fold&&b.Z==z&&b.X==0&&b.Y==0&&b.H==24);
        assert(b.W==w+(w>d?0:5)&&b.D==d+(w>d?5:0));
        z+=28;
    }
    assert(z>=h*.5-5);
    for(unsigned i=0;i<4;++i)
        assert(art.Boxes[art.Boxes.size()-4+i][0]==double(i%2?Foundry::Zinc:Foundry::Amber));
}
void bounds(const Preview& p,double x,double y,double z){
    assert(!p.Boxes.empty());
    for(const auto& a:p.Boxes){
        assert(a[7]==0&&a[8]==0&&a[9]==0);
        assert(a[4]>0&&a[5]>0&&a[6]>0);
        assert(std::abs(a[1])+a[4]/2<=x&&std::abs(a[2])+a[5]/2<=y&&std::abs(a[3])+a[6]/2<=z);
    }
}
}
int main(){
    for(auto g:{BellHouse::YardGate,BellHouse::CardGate,BellHouse::LowerGate,BellHouse::UpperGate})
        shutter(g.W,g.D,g.H);
    shutter(800,48,380);
    Detailed kit;
    Preview preview;
    BellArt::Interior(kit);
    BellArt::Interior(preview);
    assert(kit.Boxes==preview.Boxes);
    assert(kit.Counts[Industrial::Baffle]==14&&kit.Counts[Industrial::Tray]==4);
    for(const auto& b:kit.Bodies){
        fit(b);
        if(b.Role==Industrial::Tray){
            const Box light={Foundry::Lamp,b.X,967,230,120,4,8,0,0,0};
            assert(b.Y==974&&b.Z==230&&b.W==160&&b.D==8&&b.H==28);
            assert(std::count(kit.Boxes.begin(),kit.Boxes.end(),light)==1);
        }else assert(b.Role==Industrial::Baffle&&b.H<380);
    }
    auto noLight=[](int,int,int,unsigned,int,int,bool){};
    Detailed freight;
    Preview boxes;
    Sorting::Art(freight,noLight);
    Sorting::Art(boxes,noLight);
    assert(freight.Boxes==boxes.Boxes);
    assert(freight.Bodies.size()==5&&freight.Counts[Industrial::Case]==5);
    for(const auto& b:freight.Bodies){
        fit(b);
        const Box label={Foundry::Linen,b.X-b.W*.5-2,b.Y,64,3,67,39,0,0,0};
        assert(b.Z==b.H*.5&&std::count(boxes.Boxes.begin(),boxes.Boxes.end(),label)==1);
    }
    Preview machine,frame;
    EncounterArt::Unit(machine);
    EncounterArt::SurveyFrame(frame);
    bounds(machine,50,50,120);
    bounds(frame,75,75,190);
    unsigned stripes=0;
    for(const auto& b:machine.Boxes)if(b[0]==double(Foundry::Chalk)){
        ++stripes;
        assert(b[1]+b[4]/2<=44&&std::abs(b[2])+b[5]/2<=29);
        assert(std::abs(b[3]-EncounterArt::PlateZ(false))+b[6]/2<=24);
        assert(b[3]-b[6]/2>EncounterArt::PlateZ(true)+24);
    }
    assert(stripes==3);
    std::puts("Industrial fit, complete box fallback, signal geometry and exposure checks passed");
}
