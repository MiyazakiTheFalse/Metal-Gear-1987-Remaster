#pragma once
#include "FoundrySuit.h"
#include "../Public/MGFieldGait.h"

// Rigid transforms for the existing procedural suit. The same pose is sampled
// by the game and the geometry tests. +X is forward, +Y right and +Z up.
namespace FieldGait {
struct Rotation {
    Point V{};
    double W=1.;
    Point Apply(Point p)const{
        const Point t=V.Cross(p)*2.;
        return p+t*W+V.Cross(t);
    }
    static Rotation PitchYaw(double pitch,double yaw=0.){
        const double p=pitch*Pi/360.,y=yaw*Pi/360.;
        return {{std::sin(y)*std::sin(p),-std::cos(y)*std::sin(p),std::sin(y)*std::cos(p)},
                std::cos(y)*std::cos(p)};
    }
    static Rotation Align(Point rest,Point goal){
        // Both lengths are fixed. The knee pole limits flexion to <180 degrees.
        const Point v=rest.Cross(goal);
        const double w=rest.Length()*goal.Length()+rest.Dot(goal);
        const double inv=1./std::sqrt(v.Dot(v)+w*w);
        return {v*inv,w*inv};
    }
};
struct Part {
    Rotation Turn{};
    Point Offset{};
    Point Apply(Point p)const{return Offset+Turn.Apply(p);}
    static Part Around(Point rest,Point goal,Rotation turn){
        return {turn,goal-turn.Apply(rest)};
    }
};
constexpr Point Shoulder(int side){return {3.,22.*side,42.};}
constexpr Point Elbow(int side){return {-1.5,26.*side,12.6};}
constexpr Point Neck{5.,0.,53.};
constexpr Point Belt{0.,0.,-9.};
struct Pose {
    Part Parts[Foundry::RegionCount]{};
    // Head is a child of the chest. The mesh builder has already subtracted
    // the neck pivot, so its local rotation must not include chest lean.
    Pose(const Motion& motion,double lean,double bow,double yaw,double recoil,
         double strike,double knock,bool prone){
        const double low=motion.Low;
        Part& chest=Parts[Foundry::Torso];
        // Counter-rotate the shoulder line against the advancing thigh.
        // The eyes hold a steadier heading. Suppress twist for deliberate
        // hand actions, prone bypass and shoulder aim.
        const double free=prone?0.:(1.-motion.Ready)*(1.-std::clamp(std::max(strike,knock),0.,1.));
        const double twist=-motion.Forward*free*(4.1+2.2*motion.Run-1.9*low)*
                           std::cos(2.*Pi*motion.Cycle-.23);
        chest=Part::Around(Belt,Belt+motion.Pelvis(),
                           Rotation::PitchYaw(-lean*(1.-low)-50.*low,twist));
        Parts[Foundry::Head]=Part::Around(Neck,Neck,Rotation::PitchYaw(prone?18.:28.*low-bow,yaw-.82*twist));
        for(int side:{-1,1}){
            const auto leg=motion.Sample(side);
            const bool left=side<0;
            Parts[left?Foundry::BootL:Foundry::BootR]=Part::Around(
                Ankle(side),leg.AnkleAt,Rotation::PitchYaw(leg.FootPitch));
            Parts[left?Foundry::CalfL:Foundry::CalfR]=Part::Around(Knee(side),leg.KneeAt,
                Rotation::Align(Ankle(side)-Knee(side),leg.AnkleAt-leg.KneeAt));
            Parts[left?Foundry::ThighL:Foundry::ThighR]=Part::Around(Hip(side),leg.HipAt,
                Rotation::Align(Knee(side)-Hip(side),leg.KneeAt-leg.HipAt));

            // Free arm drives opposite its leg. Bring the wrists together under
            // aim. Strike and knock move the leading arm without shifting feet.
            const double ready=motion.Ready;
            const double action=left||prone?0.:std::max(strike,.72*knock);
            const double lift=ready*std::clamp(recoil,0.,1.);
            const double travel=leg.ArmSwing*(1.-action);
            const double upper=travel+(1.-ready)*(-8.*low-7.*motion.Run)+
                               64.*ready-5.*lift+action*(88.-64.*ready);
            const double lag=free*motion.Forward*side*(3.3+1.8*motion.Run)*
                             std::sin(2.*Pi*motion.Cycle);
            const double lower=.89*travel+lag+(1.-ready)*(50.*low+29.*motion.Run*(1.-low))+
                               82.*ready+6.*lift+action*(65.-82.*ready);
            auto& shoulder=Parts[left?Foundry::ArmL:Foundry::ArmR];
            shoulder=Part::Around(Shoulder(side),chest.Apply(Shoulder(side)),
                                  Rotation::PitchYaw(upper,-side*(19.*ready+5.*action)));
            Parts[left?Foundry::ForearmL:Foundry::ForearmR]=Part::Around(Elbow(side),
                shoulder.Apply(Elbow(side)),Rotation::PitchYaw(lower,-side*(29.*ready+7.*action)));
        }
    }
    Point Vertex(Foundry::BodyRegion region,Point rest)const{
        const auto p=Parts[region].Apply(rest);
        return region==Foundry::Head?Parts[Foundry::Torso].Apply(p):p;
    }
};
}
