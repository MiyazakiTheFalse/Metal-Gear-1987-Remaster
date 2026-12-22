#pragma once
#include "FoundrySurface.h"
#include <algorithm>

namespace Foundry::Portrait
{
// Two stacked 2048 x 1024 head charts. UVs are evaluated before any
// neck pivot or gait, once at dress time. They never follow the camera.
enum Map { Plain, Face, Fabric };
enum class Role { Background, FieldLead, RescueLead, OtherLead };
constexpr bool UseStudy(Role Identity,Finish F)
{
    return Identity==Role::Background && F!=Petrol;
}
constexpr bool Fits(Point Low,Point High)
{
    // Centimetres about the neck pivot, including hair. Reject a bust,
    // unit-scale mistake, detached neck or offset import before substitution.
    return Low.Z>=-10. && Low.Z<=0. && High.Z>=22. && High.Z<=35. &&
           Low.X>=-21. && Low.X<=-4. && High.X>=8. && High.X<=20. &&
           Low.Y>=-17. && Low.Y<=-5. && High.Y>=5. && High.Y<=17.;
}
struct Sample
{
    Map Texture;
    double U,V;
    Swatch Tint;
};
inline double Ramp(double A,double B,double X)
{
    const double T=std::clamp((X-A)/(B-A),0.,1.);
    return T*T*(3.-2.*T);
}
inline double Mix(double A,double B,double T){return A+T*(B-A);}
inline bool SkinTone(Finish F){return F==Skin||F==Umber||F==Lip||F==LipDark;}
inline Map TextureFor(BodyRegion Region,Finish F)
{
    if(Region==Head && SkinTone(F))return Face;
    if(F==Olive||F==Moss||F==Navy||F==Denim||F==Petrol||
       ((F==Iron||F==Black)&&Region!=Head&&Region!=BootL&&Region!=BootR))return Fabric;
    return Plain;
}
inline Sample Surface(BodyRegion Region,Finish F,Point P)
{
    const auto M=TextureFor(Region,F);
    const double X=P.X,Y=std::abs(P.Y),Z=P.Z;
    Swatch S=Paint(F,P);
    if(M==Plain)return {Plain,0.,0.,S};
    if(M==Fabric)
    {
        // Fold a rest-space strip around the arms, ribs and leg without
        // a discontinuity across the closing vertex of the loft.
        const double A=std::abs(X-2.)*.85+.74*Y;
        const double B=Z+.22*X+.11*P.Y;
        return {Fabric,A/10.,B/10.,{S.R*1.49,S.G*1.49,S.B*1.49,S.Roughness}};
    }

    // Calibrated arc length on the head cage. Front respects the lip and
    // orbital landmarks. The side projection follows the profile past each
    // ear, transitioning to an angular chart across the occiput.
    const bool Second=F==Umber||F==LipDark;
    const double Azimuth=std::atan2(Y,6.5-X);
    const double A=Y*42.;
    const double B=332.+(13.-X)*32.;
    const double C=1008.-285.*Azimuth;
    const double Lateral=Ramp(16.3,12.9,X)*Ramp(3.,5.,Y);
    double Arc=Mix(A,B,Lateral);
    Arc=Mix(Arc,C,Ramp(5.,1.5,X));
    Arc=Mix(Arc,1008.-(1008./3.14159265359)*Azimuth,Ramp(78.,81.65,Z));
    Arc=Mix(Arc,1008.-(1008./3.14159265359)*std::atan2(Y,4.-X),Ramp(61.,56.,Z)*Ramp(14.,8.,X));
    const double Mouth=Second?62.65:62.77;
    const double Nose=Second?64.82:64.99;
    const double Base=Second?638.:651.;
    double V;
    if(Z<Mouth)V=755.+(Mouth-Z)*(Second?41.:44.);
    else if(Z<Nose)V=Mix(755.,Base,(Z-Mouth)/(Nose-Mouth));
    else if(Z<70.1)V=Mix(Base,447.,(Z-Nose)/(70.1-Nose));
    else V=447.-(Z-70.1)*(Second?38.5:38.);
    const double Orbit=Ramp(1.25,2.,Y)*Ramp(5.1,4.,Y)*Ramp(1.4,.53,std::abs(Z-70.08))*Ramp(13.,16.,X);
    if(Z>70.1)V-=Orbit*std::max(0.,V-422.);
    else V+=Orbit*std::max(0.,475.-V);
    const double Q=Mix(V,(82.5-Z)*30.,Ramp(202.,320.,Arc));
    const double T=Mix(Q,965.+(57.-Z)*4.2,Ramp(59.5,56.9,Z));
    const double Rough=Mix(.56-.14*Ramp(14.,17.,X)*Ramp(5.,.5,std::abs(Z-68.)),.79,Ramp(73.,78.,Z));
    return {Face,(1024.+std::copysign(Arc,P.Y))/2048.,
        (std::clamp(T,10.,1012.)+(Second?1024.:0.))/2048.,
        {.95,.95,.95,F==Lip||F==LipDark?.42:Rough}};
}
}
