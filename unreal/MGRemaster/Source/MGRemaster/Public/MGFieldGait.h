#pragma once
#include <algorithm>
#include <cmath>

// Render-only, in centimetres relative to the 178 cm field suit's rest origin.
// CharacterMovement owns the capsule, facing and speed. World translations,
// turns in place and blocked input cannot advance a foot on their own.
namespace FieldGait {
struct Point {
    double X,Y,Z;
    Point operator+(Point b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
    Point operator-(Point b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
    Point operator*(double scale)const{return {X*scale,Y*scale,Z*scale};}
    double Dot(Point b)const{return X*b.X+Y*b.Y+Z*b.Z;}
    Point Cross(Point b)const{return {Y*b.Z-Z*b.Y,Z*b.X-X*b.Z,X*b.Y-Y*b.X};}
    double Length()const{return std::sqrt(Dot(*this));}
};
constexpr double Pi=3.141592653589793;
constexpr Point Hip(int side){return {0.,10.*side,-9.};}
constexpr Point Knee(int side){return {0.,13.*side,-44.};}
constexpr Point Ankle(int side){return {0.,13.*side,-79.};}
struct Leg {Point HipAt,KneeAt,AnkleAt;double ArmSwing,FootPitch=0.;};

inline Leg Solve(int side,Point pelvis,Point foot,double swing){
    const Point hip=Hip(side)+pelvis;
    const Point end=Ankle(side)+foot;
    const Point delta=end-hip;
    const double d=delta.Length();
    const Point axis=delta*(1./d);
    // Put the knee on the intersection of the two bone-length spheres,
    // projected towards the front even when strafing or backing away.
    const Point pole=Point{1.,0.,0.}-axis*axis.X;
    constexpr double thigh2=35.*35.+3.*3., calf2=35.*35.;
    const double along=(thigh2-calf2+d*d)/(2.*d);
    const double bend=std::sqrt(std::max(0.,thigh2-along*along));
    const Point knee=hip+axis*along+pole*(bend/pole.Length());
    return {hip,knee,end,swing};
}

struct Motion {
    double Cycle=0.,Forward=0.,Right=0.,Run=0.,Low=0.,Ready=0.;
    double Distance=56.;
    int Advance(double seconds,double forward,double right,bool grounded,bool crouched,
                bool aiming,bool cover,bool prone){
        if(!std::isfinite(seconds)||seconds<=0.)return 0;
        if(prone||!std::isfinite(forward)||!std::isfinite(right)){
            *this={};
            return 0;
        }
        const double dt=std::min(seconds,.1);
        const double rate=1.-std::exp(-18.*dt);
        const double speed=std::hypot(forward,right);
        const bool moving=grounded&&speed>=25.&&std::isfinite(speed);
        // Fit under a newly lowered capsule immediately. Rise only once
        // movement has approved standing clearance.
        Low=crouched?1.:Low*(1.-rate);
        Ready+=((aiming?1.:0.)-Ready)*(1.-std::exp(-24.*dt));
        const double scale=moving?1./speed:0.;
        const double normal=moving?std::clamp((speed-220.)/360.,0.,1.):0.;
        Forward+=(forward*scale-Forward)*rate;
        Right+=(right*scale-Right)*rate;
        Run+=(normal-Run)*rate;
        if(!moving){
            if(std::hypot(Forward,Right)<.005)Cycle=Forward=Right=Run=0.;
            return 0;
        }
        // One cycle includes two alternating plants. Shorter shuffles under
        // cover share the same phase. A stalled frame never replays old steps.
        const double cadence=std::min(speed/28.,std::min(4.65,1.95+speed/160.+((cover||crouched)?.45:0.)));
        Distance=2.*std::min(700.,speed)/cadence;
        const double next=Cycle+.5*dt*cadence;
        const int contact=next>=1.?-1:Cycle<.5&&next>=.5?1:0;
        Cycle=next>=1.?next-1.:next;
        return seconds>.1?0:contact;
    }
    double Blend()const{return std::min(1.,std::hypot(Forward,Right));}
    Point Pelvis()const{
        const double shift=Blend()*(1.-.55*Low);
        const double dip=shift*(6.2+3.3*Run+.95*std::cos(4.*Pi*Cycle));
        // Transfer weight over the supporting leg. Fade before the next
        // strike and damp the shift while sighting, running or strafing.
        const double support=-std::sin(2.*Pi*Cycle);
        const double sway=support*shift*(1.82-.86*Run)*(1.-.47*Ready)*(1.-.56*std::abs(Right));
        return {-17.*Low,sway,-42.*Low-dip};
    }
    Leg Sample(int side)const{
        const double t=std::fmod(Cycle+(side>0?.5:0.),1.);
        // During contact the foot travels backwards at the floor speed.
        // Shorten the contact window at speed, especially for side steps,
        // to avoid either leg overextending or passing through the other.
        const double reach=std::min({Distance*.52,46.+12.*Run-12.*Low,
                                     20./std::max(.01,std::abs(Right))});
        const double stance=std::max(.08,reach/Distance);
        const double u=std::max(0.,(t-stance)/(1.-stance));
        const double step=t<stance?.5-t/stance:u*u*(3.-2.*u)-.5;
        // The toe leaves last. Only running has a flight phase.
        const double toeOff=std::max(stance,.5-.26*Run);
        const double lift=std::sin(Pi*std::max(0.,t-toeOff)/(1.-toeOff));
        const Point offset={reach*step*Forward,reach*(.2*side*std::abs(Right)+step*Right),
            Blend()*(9.+12.*Run-5.*Low)*(1.-.65*std::abs(Right))*lift*lift};
        const double swing=-step*Forward*(33.+19.*Run-13.*Low)*(1.-Ready);
        auto leg=Solve(side,Pelvis(),offset,swing);
        // The toe trails on the first half of the recovery. Reverse the roll
        // on backsteps. Limit pitch by actual sole clearance (17 cm to toe).
        // Neither this rotation nor the lateral transfer moves a planted boot.
        const double recovery=std::max(0.,t-toeOff)/(1.-toeOff);
        const double roll=-std::sin(2.*Pi*recovery)*Forward;
        leg.FootPitch=roll*std::min(15.+13.*Run,offset.Z*2.6);
        return leg;
    }
};
}
