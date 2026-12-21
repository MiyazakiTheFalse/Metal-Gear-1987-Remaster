// Conservative source rehearsal. Walk the centre aisle, turn towards each
// cache, pause at arm's reach, then back out. Assume no concealment, even
// from cover. This checks schedule and static clearance, not UE interaction.
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGCameraPresentation.h"
#include <cassert>
#include <cstdio>
#include <numbers>
#include <initializer_list>

namespace {
using namespace Surveillance;
constexpr double Deg=std::numbers::pi/180.;
constexpr double Speed=160.,Radius=35.,Stop=120.;

bool roundTrip(int index,int hz,int phase,int wait){
    const auto store=index?Annex3::ChargeBox:Annex3::CardBox;
    const double entry=index?8950.:8500.;
    const double aisle=store.X-entry,approach=std::abs(store.Y)-Stop;
    const double pause=.40*Speed;
    const double length=2*(aisle+approach)+pause;
    const int ticks=int(std::ceil(length*hz/Speed));
    const auto& camera=Cameras[index];
    PanCycle cycle{double(camera.Phase)};
    cycle.Advance(float(phase)/4.f);
    const int delay=(wait*hz+3)/4;
    const float dt=1.f/hz;
    bool reached=false;
    for(int frame=0;frame<=ticks+delay;++frame){
        if(frame>0)cycle.Advance(dt);
        const double path=std::clamp((frame-delay)*Speed/hz,0.,length);
        const double along=std::min(path,length-path);
        const double x=entry+std::min(along,aisle);
        const double y=std::copysign(std::clamp(along-aisle,0.,approach),store.Y);
        for(const auto& wall:Annex3::Blocks){
            assert(std::abs(x-wall.X)>.5*wall.W+Radius||std::abs(y-wall.Y)>.5*wall.D+Radius);
        }
        const double reach=std::hypot(x-store.X,y-store.Y);
        assert(reach>=Stop-.001);
        if(along>=aisle+approach){
            // Face the cache, within the 185 cm range and off the 70 cm body.
            assert(reach<=185.&&reach>35.+Radius&&x==store.X);
            reached=true;
        }
        const double dx=x-camera.X,dy=y-camera.Y,dist=std::hypot(dx,dy);
        const double yaw=(camera.Yaw+cycle.Yaw())*Deg;
        const double dot=(dx*std::cos(yaw)+dy*std::sin(yaw))/dist;
        if(InView(float(dot),float(dist),true))return false;
        // During the second challenge the first camera stays live, but the
        // whole approach is outside its range for any independent phase.
        if(index)assert(std::hypot(x-Cameras[0].X,y-Cameras[0].Y)>Range);
        if(frame==ticks+delay)assert(std::abs(x-entry)<.001&&std::abs(y)<.001);
    }
    return reached;
}

void checkRadar(){
    const auto& a=Cameras[0];
    const auto& b=Cameras[1];
    static_assert(Cameras[0].Needs==3&&Cameras[1].Needs==7);
    static_assert(WallYaw(Cameras[0])==-45.f&&WallYaw(Cameras[1])==45.f);
    assert(FieldReach(a,0,1,3)==Range&&FieldReach(b,0,-1,7)==Range);
    assert(FieldReach(a,0,-1,3)==22&&FieldReach(b,0,1,7)==22);
    assert(FieldReach(a,-1,0,3)==370&&FieldReach(b,-1,0,7)==350);
    assert(FieldReach(a,1,0,3)==40&&FieldReach(b,1,0,7)==60);
    assert(FieldReach(a,0,0,3)==0);
    // A ray through the west service opening stops at the closed shutter.
    const double dx=-std::cos(15*Deg),dy=-std::sin(15*Deg);
    assert(std::abs(FieldReach(a,dx,dy,31)-18./std::abs(dy))<1.e-5);
    assert(FieldReach(a,dx,dy,63)>300.);
    for(const auto& c:Cameras){
        for(int angle=-67;angle<=67;++angle){
            const double yaw=(c.Yaw+angle)*Deg;
            const double x=std::cos(yaw),y=std::sin(yaw),d=FieldReach(c,x,y,7);
            assert(d>0.&&d<=Range);
            for(double r=0.;r<d-.001;r+=2.){
                for(const auto& w:Annex3::Blocks){
                    if(w.H>=380)assert(std::abs(c.X+r*x-w.X)>=w.W*.5||std::abs(c.Y+r*y-w.Y)>=w.D*.5);
                }
            }
        }
    }
}
}
int main(){
    checkRadar();
    for(int hz:{30,60,120}){
        for(int index:{0,1}){
            int delayed=0,maxDelay=0;
            for(int phase=0;phase<32;++phase){
                int wait=0;
                while(wait<32&&!roundTrip(index,hz,phase,wait))++wait;
                assert(wait<32);
                if(wait>0)++delayed;
                maxDelay=std::max(maxDelay,wait);
            }
            assert(delayed>0&&delayed<32); // a real timing decision, not a free lane
            std::printf("%s %d Hz: 32/32 round trips, %d need timing, max model wait %.3fs\n",
                        Surveillance::Cameras[index].Id,hz,delayed,double((maxDelay*hz+3)/4)/hz);
        }
    }
}
