#include "../unreal/MGRemaster/Source/MGRemaster/Private/FoundryFieldPose.h"
#include <cassert>
#include <vector>
#include <cstdio>
#include <limits>
#include <initializer_list>
using namespace FieldGait;

static void inspect(const Motion& gait){
    assert(gait.Cycle>=0.&&gait.Cycle<1.);
    for(int side:{-1,1}){
        const auto leg=gait.Sample(side);
        const double thigh=(leg.KneeAt-leg.HipAt).Length();
        const double calf=(leg.AnkleAt-leg.KneeAt).Length();
        assert(std::abs(thigh-(Knee(side)-Hip(side)).Length())<.001);
        assert(std::abs(calf-35.)<.001);
        assert(leg.AnkleAt.Z>=-79.&&leg.AnkleAt.Z<=-57.);
        assert(side*leg.AnkleAt.Y>=7.&&side*leg.AnkleAt.Y<=27.);
        assert(std::abs(leg.ArmSwing)<=26.001);
    }
}

static void close(Point actual,Point expected){
    assert((actual-expected).Length()<.0001);
}

static void joints(const Motion& gait){
    const Pose pose(gait,9.,-3.,17.,.2,.3,.1,false);
    for(int side:{-1,1}){
        const auto leg=gait.Sample(side);
        const auto& boot=pose.Parts[side<0?Foundry::BootL:Foundry::BootR];
        const auto& calf=pose.Parts[side<0?Foundry::CalfL:Foundry::CalfR];
        const auto& thigh=pose.Parts[side<0?Foundry::ThighL:Foundry::ThighR];
        const auto& upper=pose.Parts[side<0?Foundry::ArmL:Foundry::ArmR];
        const auto& lower=pose.Parts[side<0?Foundry::ForearmL:Foundry::ForearmR];
        close(boot.Apply(Ankle(side)),leg.AnkleAt);
        close(calf.Apply(Ankle(side)),leg.AnkleAt);
        close(calf.Apply(Knee(side)),thigh.Apply(Knee(side)));
        close(thigh.Apply(Hip(side)),leg.HipAt);
        close(upper.Apply(Shoulder(side)),pose.Parts[Foundry::Torso].Apply(Shoulder(side)));
        close(upper.Apply(Elbow(side)),lower.Apply(Elbow(side)));
    }
    close(pose.Vertex(Foundry::Head,Neck),pose.Parts[Foundry::Torso].Apply(Neck));
}

struct Geometry {
    Foundry::BodyRegion Current=Foundry::BaseBody;
    std::vector<Point> RegionPoints[Foundry::RegionCount];
    void Region(Foundry::BodyRegion region){Current=region;}
    void Start(Foundry::Finish){}
    void Add(Foundry::Point p){RegionPoints[Current].push_back({p.X,p.Y,p.Z});}
    void End(){}
    void BeginIndexed(Foundry::Finish){}
    void Triangle(int,int,int){}
    void EndIndexed(){}
};

static void outfit(Foundry::Finish fabric,bool seized,bool detailed=false){
    Geometry model;
    Foundry::Suit(model,fabric,seized,true,Foundry::Workwear::Standard,true,detailed,false);
    assert(model.RegionPoints[Foundry::BaseBody].empty());
    for(int i=Foundry::Torso;i<Foundry::RegionCount;++i)assert(model.RegionPoints[i].size()>100);
    for(auto region:{Foundry::ArmL,Foundry::ArmR,Foundry::ForearmL,Foundry::ForearmR})
        for(auto p:model.RegionPoints[region])assert(p.Z<48.);
    // Exercise the actual emitted vertices, including boots, cuffs, hands,
    // elbows, plate carriers and helmet. Flat floor is Z=-89 cm.
    double minZ=1000.,maxCrouch=-1000.,minHand=1000.;
    for(int state=0;state<5;++state){
        Motion m;
        const bool low=state==2||state==3;
        const bool aim=state==3||state==4;
        for(int i=0;i<120;++i)m.Advance(1./60.,aim?0.:low?170.:state==1?600.:0.,
                                         aim?210.:0.,true,low,aim,false,false);
        for(int f=0;f<12;++f){
            m.Cycle=f/12.;
            const Pose pose(m,low?14.:6.,low?-5.:-3.,0.,0.,0.,0.,false);
            double sole=1000.;
            for(int i=Foundry::Torso;i<Foundry::RegionCount;++i)
                for(auto point:model.RegionPoints[i]){
                    const auto q=pose.Vertex(static_cast<Foundry::BodyRegion>(i),point);
                    assert(std::isfinite(q.X+q.Y+q.Z));
                    minZ=std::min(minZ,q.Z);
                    if(low)maxCrouch=std::max(maxCrouch,q.Z);
                    if(i==Foundry::BootL||i==Foundry::BootR)sole=std::min(sole,q.Z);
                    if(i==Foundry::ForearmL||i==Foundry::ForearmR)minHand=std::min(minHand,q.Z);
                }
            if(state!=1)assert(std::abs(sole+88.95)<.01);
        }
    }
    std::printf("cloth %d seized %d: floor %.2f, crouch top %.2f, lowest hand %.2f\n",
                int(fabric),int(seized),minZ,maxCrouch,minHand);
    assert(minZ>=-89.&&maxCrouch<=21.&&minHand>=-84.);
}

static void contactSpeed(double dt,double x,double y){
    Motion m;
    for(int i=0;i<300;++i)m.Advance(dt,x,y,true,false,false,false,false);
    m.Cycle=0.;
    const Point before=m.Sample(-1).AnkleAt;
    m.Advance(dt,x,y,true,false,false,false,false);
    close(m.Sample(-1).AnkleAt+Point{x*dt,y*dt,0.},before);
}

int main(){
    outfit(Foundry::Moss,false);
    outfit(Foundry::Moss,true);
    outfit(Foundry::Navy,true);
    outfit(Foundry::Petrol,false);
    outfit(Foundry::Moss,false,true);
    outfit(Foundry::Moss,true,true);
    outfit(Foundry::Navy,true,true);
    outfit(Foundry::Petrol,false,true);
    Motion walk;
    for(int i=0;i<120;++i)walk.Advance(1./60.,137.,0.,true,false,false,false,false);
    walk.Cycle=.25;
    assert(walk.Pelvis().Y < -1. && walk.Sample(-1).FootPitch==0.);
    assert(walk.Sample(1).AnkleAt.Z>-79.);
    walk.Cycle=.625;
    assert(walk.Sample(-1).FootPitch < -3. && walk.Sample(1).FootPitch==0.);
    walk.Cycle=.875;
    assert(walk.Sample(-1).FootPitch > 3.);
    walk.Cycle=.75;
    assert(walk.Pelvis().Y > 1.);
    walk.Cycle=0.;
    const Pose freeArm(walk,0.,0.,0.,0.,0.,0.,false);
    const auto sight=freeArm.Parts[Foundry::Torso].Turn.Apply(
        freeArm.Parts[Foundry::Head].Turn.Apply({1.,0.,0.}));
    assert(std::abs(freeArm.Parts[Foundry::Torso].Turn.V.Z)>.03);
    assert(std::abs(sight.Y)<.02);
    walk.Ready=1.;
    const Pose aim(walk,0.,0.,0.,0.,0.,0.,false);
    assert(aim.Parts[Foundry::Torso].Turn.V.Z==0.);
    for(int hz:{30,60,120}){
        const double dt=1./hz;
        for(double speed:{-210.,40.,170.,350.,600.})contactSpeed(dt,speed,0.);
        for(double speed:{-210.,120.,210.})contactSpeed(dt,0.,speed);
        int plants=0;
        for(bool low:{false,true})for(int angle=0;angle<360;angle+=15){
            Motion m;
            const double dx=std::cos(angle*Pi/180.),dy=std::sin(angle*Pi/180.);
            int last=0;
            for(double speed:{40.,120.,170.,210.,350.,600.,700.,-210.,-100.}){
                for(int i=0;i<hz;++i){
                    const int foot=m.Advance(dt,speed*dx,speed*dy,true,low,speed==210.,speed==120.,false);
                    inspect(m);
                    joints(m);
                    if(foot){
                        assert(foot!=last&&m.Sample(foot).AnkleAt.Z==-79.);
                        last=foot;
                        ++plants;
                    }
                }
                if(speed==210.)assert(std::abs(m.Sample(1).ArmSwing)<.001);
            }
            for(int i=0;i<hz;++i){
                assert(m.Advance(dt,0.,0.,true,false,false,false,false)==0);
                inspect(m);
            }
            assert(m.Cycle==0.&&m.Blend()==0.&&m.Low<.001);
        }
        Motion m;
        for(int frame=0;frame<hz;++frame){
            assert(!m.Advance(dt,350.,0.,false,false,false,false,false));
            assert(!m.Advance(dt,350.,0.,true,false,false,false,true));
            assert(!m.Advance(0.,350.,0.,true,false,false,false,false));
        }
        assert(m.Cycle==0.);
        m.Advance(dt,-210,0,true,false,true,false,false);
        assert(m.Sample(-1).AnkleAt.X<0&&m.Sample(1).AnkleAt.X>0);
        assert(!m.Advance(.9,700.,0.,true,false,false,false,false));
        assert(!m.Advance(dt,std::numeric_limits<float>::infinity(),0.,true,false,false,false,false));
        assert(m.Blend()==0.&&m.Cycle==0.);
        std::printf("%d Hz: %d alternating plants, 24 directions and both stances\n",hz,plants);
    }
}
