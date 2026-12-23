#include "../unreal/MGRemaster/Source/MGRemaster/Private/BellHouseArt.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/SortingFloor.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/EncounterArt.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/TideworksArt.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/RescueRounds.h"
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
// An accidental copy here discards every emitted fixture but leaves the
// separate light callback alive. Exercise the actual room with a unique sink.
struct Room:Detailed {
    Room()=default;
    Room(const Room&)=delete;
};
void gallery(){
    for(bool link:{false,true}){
        Room hall;
        int lamps=0;
        Foundry::Annex(hall,[&](int,int y,int,unsigned,int,int,bool){if(y< -1200)++lamps;},link);
        assert(lamps==(link?0:5));
        int tiles=0,spools=0,rack=0,posts=0;
        for(const auto& a:hall.Boxes){
            if(a[2]<-1200 && a[4]==99 && a[5]==99 && a[3]==-101)++tiles;
            if(a[2]==-1826&&a[3]==78&&a[4]==18)++spools;
            if(a[1]==Gallery::IssueCabinet.X&&a[2]==Gallery::IssueCabinet.Y)++rack;
            if(a[2]==-1200&&a[4]==10&&a[5]==56&&a[6]==380)++posts;
        }
        assert(tiles==(link?0:210)&&spools==(link?0:2)&&rack==0&&posts==(link?0:4));
        int leaves=0;
        for(auto gate:Tideworks::Blocks)if(gate.Gate){
            ++leaves;
            const int expected=gate.Gate==Tideworks::Relay?1:gate.Gate==Tideworks::Wheel?2:3;
            const auto paint=expected==1?Foundry::Amber:expected==2?Foundry::Visor:Foundry::Chalk;
            for(int side:{-1,1}){
                int bars=0;
                for(auto& a:hall.Boxes){
                    if(std::abs(a[2]-gate.Y)>gate.D*.5 || std::abs(a[1]-gate.X)>65)continue;
                    if(a[3]!=185 || a[6]!=49 || a[0]!=double(paint))continue;
                    const double offset=side*(a[1]-gate.X);
                    if(offset<0)continue;
                    // The inner face must clear the fully dressed, closed leaf.
                    assert(offset-a[4]*.5>gate.W*.5+2 && a[3]-a[6]*.5>140);
                    ++bars;
                }
                assert(bars==expected);
            }
        }
        assert(leaves==3);
        for(auto door:Gallery::Doors)for(int side:{-1,1}){
            int marks=0;
            for(auto& a:hall.Boxes){
                if(a[0]!=double(Foundry::Amber) || a[6]!=50 || std::abs(a[1]-door.X)>=door.W*.5)continue;
                const double distance=side*(a[2]-door.Y);
                if(distance<=0 || distance>60)continue;
                assert(distance-a[5]*.5>door.D*.5+2);
                ++marks;
            }
            assert(marks==(link?0:3));
        }
    }
}
void leaves(){
    for(int w:{40,48}){
        Detailed art;
        Preview fallback;
        WorksArt::Shutter(art,w,280,380);
        WorksArt::Shutter(fallback,w,280,380);
        assert(art.Boxes==fallback.Boxes && art.Bodies.size()==1);
        const auto& b=art.Bodies.front();
        fit(b);
        assert(b.Role==Industrial::WorksLeaf&&b.W==w&&b.D==280&&b.H==380);
        bounds(art,w*.5+2,140,190);
        assert(std::count_if(art.Boxes.begin(),art.Boxes.end(),[](const auto& a){
            return a[0]==double(Foundry::Zinc);
        })==15);
    }
}
void racks(){
    auto dark=[](int,int,int,unsigned,int,int,bool){};
    Detailed room,locker;
    Preview oldRoom,oldLocker,token,bundle;
    Foundry::RescueFixtures(room,dark);
    Foundry::RescueFixtures(oldRoom,dark);
    assert(room.Boxes==oldRoom.Boxes&&room.Counts[Industrial::StoresBin]==2);
    for(auto& b:room.Bodies)fit(b);
    WorksArt::Cabinet(locker);
    WorksArt::Cabinet(oldLocker);
    assert(locker.Boxes==oldLocker.Boxes&&locker.Counts[Industrial::CrewCabinet]==1);
    fit(locker.Bodies.front());
    bounds(locker,55,103,98);
    WorksArt::SpareTag(token);
    WorksArt::Bundle(bundle);
    bounds(token,61,42,16);
    bounds(bundle,38,7,12);
    for(const auto& a:token.Boxes)assert(std::abs(a[2])-a[5]*.5>35);
    unsigned state=0;
    bool crew=false;
    assert(!RescueRounds::CanTakeTag(0,state));
    assert(RescueRounds::CanTakeTag(16,state));
    assert(!Gallery::CommitProgress(state,crew,Tideworks::Tag,false,[]{return false;}));
    assert(RescueRounds::CanTakeTag(16,state));
    assert(Gallery::CommitProgress(state,crew,Tideworks::Tag,false,[]{return true;}));
    assert(!RescueRounds::CanTakeTag(16,state));
    assert(!RescueRounds::CanTakeTag(48,0));
    for(unsigned saved=0;saved<256;++saved)if(Tideworks::Valid(saved))
        assert(RescueRounds::CanTakeTag(16,saved)==!(saved&Tideworks::Tag));
}
}
int main(){
    gallery();
    racks();
    leaves();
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
    assert(freight.Bodies.size()==11&&freight.Counts[Industrial::Case]==5);
    assert(freight.Counts[Industrial::ShiftLocker]==6);
    for(const auto& b:freight.Bodies){
        fit(b);
        if(b.Role==Industrial::ShiftLocker){
            assert(b.Y==-1882&&b.Z==101&&b.W==69&&b.D==30&&b.H==196);
            assert(b.X+b.W*.5 < Sorting::Posts[Sorting::Peg].X-60);
            continue;
        }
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
