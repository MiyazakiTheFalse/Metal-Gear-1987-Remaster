#pragma once
#include "Foundry.h"
#include <cmath>
#include <cstddef>

namespace Foundry
{
enum BodyRegion { BaseBody, Torso, Head, BootL, BootR, CalfL, CalfR, ThighL, ThighR, ArmL, ArmR, ForearmL, ForearmR, RegionCount };
// Only the playable outfit needs separate elbows and a moving helmet.
// Moving staff keep their original eight parts and static outfits stay batched.
struct Posture { double Lean, Bow; };
inline Posture Recovery(double Seconds)
{
    auto Ease=[](double T)
    {
        if(T<=0.) return 0.;
        if(T>=1.) return 1.;
        return T*T*(3.-2.*T);
    };
    return {16.-11.*Ease((Seconds-.2)/1.15),12.*(1.-Ease(Seconds/.74))};
}

struct Ring { double Z,X,Y,A,B; };
struct Point { double X,Y,Z; };
constexpr int Sides=24;
namespace Anatomy
{
#include "Field.inl"
#include "FieldHands.inl"
#include "Visitor.inl"

template<class Sink, std::size_t N, std::size_t M>
void Emit(Sink& Out,Finish Tone,const short (&XYZ)[N],const unsigned short (&Faces)[M],bool Mirror=false)
{
    static_assert(N%3==0 && M%3==0);
    Out.BeginIndexed(Tone);
    for(std::size_t I=0;I<N;I+=3)
        Out.Add(Point{XYZ[I]*.01,XYZ[I+1]*(Mirror ? -.01 : .01),XYZ[I+2]*.01});
    for(std::size_t I=0;I<M;I+=3)
        Out.Triangle(Faces[I],Faces[I+(Mirror?2:1)],Faces[I+(Mirror?1:2)]);
    Out.EndIndexed();
}
}

enum class Workwear { Standard, Relief, Hanger };

// Loft cross-sections over anatomical landmarks. Soft goods have small
// helical wrinkles. Rigid items use a squarer superellipse and rolled edges.
template<class Sink> void Suit(Sink& Out, Finish Cloth,bool Seized=false,bool Moving=false, Workwear Wear=Workwear::Standard, bool Player=false)
{
    const bool Prisoner=Cloth==Denim;
    const bool Patrol=Cloth==Petrol;
    const bool Gear=Patrol || (!Prisoner && !Seized);
    Out.Region(BaseBody);
    const Finish Trim=Patrol ? Rust : Amber;
    auto Loft=[&](Finish F,std::initializer_list<Ring> Profile,double Shape=1.,double Wrinkle=0.)
    {
        Out.Start(F);
        for(const Ring& R : Profile)
        {
            for(int J=0;J<Sides;++J)
            {
                const double U=6.28318530718*J/Sides;
                const auto Curve=[&](double V){return std::copysign(std::pow(std::abs(V),Shape),V);};
                const double Ripple=Wrinkle*(.62*std::sin(3*U+R.Z*.75)+.38*std::cos(5*U-R.Z*.43));
                const double Drape=Wrinkle*(std::sin(2*U+R.Y*.19+R.Z*.16)+.45*std::sin(4*U+R.Z*.52));
                Out.Add(Point{R.X+(R.A+Ripple)*Curve(std::cos(U)),
                              R.Y+(R.B+Ripple)*Curve(std::sin(U)),R.Z+Drape});
            }
        }
        Out.End();
    };
    auto Pad=[&](Finish F,double X,double Y,double Z,double A,double B,double H,double Shape=.38)
    {
        Loft(F,{{Z-H,X,Y,A*.8,B*.8},{Z-H*.8,X,Y,A,B},{Z+H*.8,X,Y,A,B},
                {Z+H,X,Y,A*.8,B*.8}},Shape);
    };
    // The same two reflective bands appear on the issued vest and on
    // the moving torso. The hanger variant flattens the fabric depth.
    auto Vest=[&](){
        Out.Region(Torso);
        const double K=Wear==Workwear::Hanger?.38:1.;
        Loft(Amber,{{5,0,0,13.5*K,18.4},{7,0,0,14*K,18.8},
            {12,0,0,13.6*K,18.1},{17,K,0,13.7*K,18.4},
            {23,2*K,0,14.5*K,19.8},{28,2*K,0,15*K,20.4},
            {34,3*K,0,15*K,21.8},{40,3*K,0,14*K,22.6},
            {45,4*K,0,12.9*K,21.7},{48,4*K,0,10*K,16.5},{50,4*K,0,8*K,9}},.74,.23);
        Pad(Black,0,0,6,14.2*K,19,1,.73);
        for(double Z:{18.,27.}){
            const double T=(Z-18)/9.;
            Pad(Iron,(1+T)*K,0,Z,(14.8+T)*K,19.8+T*1.7,2.6,.73);
            Pad(Chalk,(1+T)*K,0,Z,(15.1+T)*K,20+T*1.7,1.92,.73);
        }
        Loft(Black,{{6,14*K,0,.65,1.3},{18,16*K,0,.65,1.3},
            {31,18.1*K,0,.65,1.3},{40,17*K,0,.65,1.3},{48,14*K,0,.65,1.3}});
        Pad(Black,17.6*K,-8,36,1.3*K,5.8,3.7);
        Pad(Linen,19*K,-8,36,.3,4.9,2.4);
        for(int J=0;J<3;++J)Pad(Iron,19.35*K,-10+2*J,36,.28,.4,1.5);
        for(int Side:{-1,1}){
            Pad(Rust,14*K,Side*10,11,1.5*K,5,3,.68);
            Pad(Black,15.5*K,Side*10,13,1.2*K,5.1,1);
        }
    };
    if(Wear==Workwear::Hanger){Vest();return;}
    // Boots, cuffs, layered fabric, flex panels, articulated knee cups.
    for(int S : {-1,1})
    {
        const double X=Moving?0.:S*8.,Y=S*13.;
        if(Moving)Out.Region(S<0?BootL:BootR);
        Pad(Black,X+3,Y,-87,14,5.7,1.85);
        for(int K=-2;K<=2;++K) Pad(Iron,X+K*5+3,Y,-88.4,1.6,5.85,.55);
        if(Player){
            // Overlap at the ankle. The sole stays level and the top of the
            // boot follows the shin even in a deep crouch or fast recovery.
            Loft(Iron,{{-86,3,Y,13.8,5.5},{-83,3,Y,13.5,5.4},{-81,1,Y,10,5.1},
                       {-78,0,Y,6.1,4.8},{-76,0,Y,5.6,4.6}},.65);
            Pad(Black,6,Y,-81,1,3.9,.49);
            Out.Region(S<0?CalfL:CalfR);
            Loft(Iron,{{-82,0,Y,5.5,4.6},{-79,0,Y,6.1,4.9},{-74,-2,Y,5.3,5},
                       {-70,-2,Y,5.8,5.3}},.65);
        }else{
            Loft(Iron,{{-86,X+3,Y,13.8,5.5},{-83,X+3,Y,13.5,5.4},{-81,X+1,Y,10,5.1},
                {-78,X-1,Y,6.1,4.8},{-74,X-2,Y,5.3,5},{-70,X-2,Y,5.8,5.3}},.65);
        }
        for(int I=Player?1:0;I<5;++I) Pad(Black,X+6-I*.65,Y,-81+I*1.65,1,3.9,.49);
        Pad(Black,X-2,Y,-71,6.2,5.6,1.8);
        if(!Moving){
            Loft(Cloth,{{-71,X-2,Y,5,4.6},{-69,X-2,Y,7,6.6},{-67,X-3,Y,6.4,6.1},
            {-64,X-2,Y,7,6.2},{-59,X-2,Y,7.5,6.7},{-54,X,Y,7.2,6.5},
            {-51,X+1,Y,6.3,6},{-48,X+2,Y,7,6.8},{-45,X+2,Y,6.3,6},
            {-42,X+2,Y,7.2,6.7},{-39,X+1,Y,7.5,7.1},{-36,X,Y,7.1,7},
            {-31,X*.8,Y*.92,8.6,7.7},{-23,X*.55,Y*.85,9.5,8.8},
            {-13,X*.3,Y*.73,10,9.4},{-6,0,Y*.7,10,9}},.95,.58);
        }else{
            Out.Region(S<0?CalfL:CalfR);
            Loft(Cloth,{{-71,X-2,Y,5,4.6},{-69,X-2,Y,7,6.6},{-67,X-3,Y,6.4,6.1},
                {-64,X-2,Y,7,6.2},{-59,X-2,Y,7.5,6.7},{-54,X,Y,7.2,6.5},
                {-51,X+1,Y,6.3,6},{-48,X+2,Y,7,6.8},{-45,X+2,Y,6.3,6},
                {-42,X+2,Y,7.2,6.7},{-39,X+1,Y,Player?6.1:7.5,Player?5.9:7.1},
                {-36,X,Y,Player?2.3:7.1,Player?2.1:7.}},.95,.58);
            Out.Region(S<0?ThighL:ThighR);
            Loft(Cloth,{{-48,X+2,Y,6.8,6.6},{-41,X+1,Y,7.4,7.1},{-36,X,Y,7.1,7},
                {-31,X*.8,Y*.92,8.6,7.7},{-23,X*.55,Y*.85,9.5,8.8},
                {-13,X*.3,Y*.73,10,9.4},{-6,0,Y*.7,10,9}},.95,.58);
        }
        if(Gear)
        {
            Pad(Black,X+1,Y,-40,7.6,7.25,1.3,.85);
            if(Player)Out.Region(S<0?CalfL:CalfR);
            Pad(Black,X+1,Y,-51,7.6,7.25,1.3,.85);
            Pad(Black,X+8,Y,-45,2.6,6.6,8);
            Pad(Iron,X+10,Y,-45,2,5.6,6,.72);
            for(int I=-1;I<=1;++I) Pad(Black,X+12,Y,-45+I*2,.38,3,.38);
            if(Player)Out.Region(S<0?ThighL:ThighR);
            Pad(Black,X*.63,Y*.9,-27,9.4,8.6,2,.9);
        }
        if(Prisoner) continue;
        Pad(Cloth,X*.6,S*20,-24,7,2.7,8);
        Pad(Iron,X*.6,S*22,-19,7.1,1.2,3);
    }
    Out.Region(Torso);
    Loft(Cloth,{{-15,0,0,9,15},{-9,-1,0,13,18},{-4,-1,0,12,17},
        {2,0,0,10,15},{4,0,0,12,16.4},{5.6,0,0,12.2,16.8},{7,0,0,11.5,16},
        {8.5,0,0,11.9,16.5},{10,0,0,11.2,15.7},{12.5,.4,0,11.6,16.6},
        {14,.6,0,11.3,16.2},{17,1,0,10.6,16},{21,1,0,11.7,17},
        {24,2,0,12,18},{28,2.5,0,12.7,19},{32,3,0,13,20},{40,3,0,12,22},
        {45,3,0,10,21},{49,4,0,8,13},{51,4,0,7,8}},.85,.46);
    if(!Prisoner) Pad(Black,0,0,1,13,17.6,3,.76);
    if(!Prisoner) Pad(Zinc,13,0,1,1.2,4,2);
    for(int S : {-1,1})
    {
        if(Moving)Out.Region(S<0?ArmL:ArmR);
        auto Sleeve=[&](double Z,double X,double Y,double A,double B){return Ring{Z,X,Y*S,A,B};};
        Loft(Cloth,{Sleeve(9,-1,26,5.6,5.5),Sleeve(11,-1.4,26,6.3,6.2),
            Sleeve(12.6,-1.5,26,6,5.6),Sleeve(14.2,-2,26,6.6,6.2),
            Sleeve(16,-3,26,5,5),Sleeve(19,-3,26,6,5.8),Sleeve(22,-2,26,5.7,5.4),
            Sleeve(29,0,25,7,6),Sleeve(35,1,24,8,7),Sleeve(41,2,22,8,7),
            Sleeve(45,3,21,6,6),Sleeve(47,3,19,4,4)},1,.42);
        if(Player)Out.Region(S<0?ForearmL:ForearmR);
        Loft(Cloth,{Sleeve(-9,12,25,4.3,4),Sleeve(-5,10,25,5,4.5),
            Sleeve(-3,8,25,4.6,4.2),Sleeve(4,3,26,6.5,5.5),Sleeve(9,0,26,6.6,5.6),
            Sleeve(14,-2,26,5,5)},1,.35);
        if(Gear) Pad(Black,12,S*25,-8,4.8,4.6,2,.8);
        Anatomy::Emit(Out,Gear ? Iron : (Prisoner ? Umber : Skin),
                      Anatomy::FieldHandsXYZ,Anatomy::FieldHandsFaces,S<0);
        if(!Gear)
        {
            const Finish Edge=Prisoner ? Navy : Olive;
            Pad(Edge,11,S*25,-7,4.9,4.6,1.45,.91);
            Pad(Cloth,10,S*25,-5.2,5.5,4.85,1.2,.9);
            if(!Prisoner)
            {
                if(Player)Out.Region(S<0?ArmL:ArmR);
                Pad(Olive,0,S*30.6,32,5.2,1.75,6.6);
                Pad(Moss,0,S*31.8,36,5.45,1.1,2.2);
                Pad(Black,0,S*32.92,35,.59,.36,.59);
            }
            continue;
        }
        if(Player)Out.Region(S<0?ArmL:ArmR);
        Pad(Trim,0,S*25,29,7.6,6.8,1.55,.93);
        Pad(Iron,0,S*30,36,6.2,2.65,6.3,.68);
        Pad(Black,0,S*32,36,4.8,1.2,4.7);
        for(int I=-1;I<2;++I) Pad(Trim,I*2,S*33,36,.54,.48,2);
        if(Moving)Out.Region(Torso);
        if(Wear==Workwear::Relief)continue;
        Pad(Black,-1,S*17,0,6,3.3,5);
        Pad(Cloth,-1,S*19,2,5.8,2,2);
        Pad(Black,3,S*13,43,11.7,3.6,5,.6);
        Pad(Iron,-8,S*13,39,2,3.3,6);
        Pad(Zinc,-10,S*13,42,.8,3.5,1.4);
    }
    // A stripped sleeve exits early above. The neck and shirt stay on the chest.
    Out.Region(Torso);
    if(Wear==Workwear::Relief)Vest();
    else if(Gear)
    {
        Loft(Iron,{{9,1,0,12,16},{13,1,0,13.5,17},{32,3,0,14,20},
            {40,3,0,13,18},{44,3,0,11,13}},.58);
        // Stitched carrier webbing, chest tab and retention clips.
        Pad(Black,16,0,35,1.6,13,5.5);
        Pad(Cloth,17.7,0,35,.6,12.6,4.9);
        for(int I=-3;I<=3;++I)
            for(int J=-1;J<=1;++J)
                Pad(Iron,18.45,I*3.5,35+J*2.6,.33,1.45,.96);
        Pad(Black,19,-5,36,.45,6,2.45);
        for(int K=-2;K<=2;++K)
            Pad(K==-2 ? Trim : Linen,19.6,-5+K*1.9,36,.22,.52,1.17);
        for(int S : {-1,1})
        {
            Pad(Black,11,S*14,40,3.4,3.2,6.7);
            Pad(Zinc,14,S*14,41,1,3.5,2.3);
            Pad(Iron,15,S*14,41,.8,2.4,1.4);
            for(int I=0;I<2;++I)
            {
                const double Y=S*(4+I*7);
                Pad(Cloth,20,Y,24,1,3.1,3.9);
                Pad(Iron,21,Y,20,.55,1.25,5);
                Pad(Zinc,21.6,Y,18,.34,1.45,1.1);
                Pad(Black,22,Y,18,.2,.95,.64);
            }
            if(Player)Out.Region(S<0?ForearmL:ForearmR);
            Pad(Black,-1,S*26,7,6.7,6.4,1.45,.9);
            if(Player)Out.Region(Torso);
        }
        Pad(Black,-13,0,26,5.2,15,17);
        Pad(Cloth,-16,0,26,4,14,16);
        Pad(Iron,-19,0,25,2.8,12,13);
        for(int K=-2;K<=2;++K)
        {
            Pad(Black,-22,0,22+K*3,1,11,.98);
            for(int J=-2;J<=2;++J) Pad(Cloth,-23,J*4.5,22+K*3,.55,1.75,.91);
        }
        Pad(Black,-22,0,34,1,10,3);
        for(int K=-1;K<=1;++K) Pad(Trim,-23.2,K*3,34,.4,.85,1.7);
        for(int S : {-1,1})
        {
            Pad(Black,-19,S*13,24,2,1.2,13);
            Pad(Zinc,-21,S*13,29,.7,1.4,1.35);
            Pad(Cloth,-9,S*16,15,5,3,7);
            for(int K=0;K<2;++K) Pad(Black,16,S*(4+K*7),20,4,3.3,8);
        }
        if(!Patrol)
        {
            Pad(Iron,-14,-14,40,3,3,6);
            Pad(Black,-14,-14,53,.52,.52,10);
        }
    }
    if(!Patrol)
    {
        // Original unmasked stand-ins. No legacy face or costume data.
        const Finish Seam=Prisoner ? Navy : Olive;
        const Finish Complexion=Prisoner ? Umber : Skin;
        Loft(Complexion,{{44,4,0,7,7},{50,5,0,6.5,6.3},{57,5,0,5.3,5.6},{63,6,0,6,6}});
        Loft(Seam,{{45,4,0,9,11},{48,4,0,9.7,10},{51,4,0,8,8.6}},.9);
        if(!Prisoner)
        {
            // Centre placket and pocket flaps follow the field shirt.
            Loft(Olive,{{5,10.8,0,.6,1.2},{17,11.6,0,.6,1.2},{32,16,0,.6,1.2},
                         {40,15,0,.6,1.2},{46,12,0,.6,1.2}});
            for(int S : {-1,1})
            {
                Loft(Olive,{{26,13,S*9.,1,5.2},{32,14.7,S*9.,1.2,5.5},{38,14,S*9.,1,5.6}},.35);
                Pad(Moss,15.2,S*9,36,1.1,5.7,2.1);
                Pad(Black,16.4,S*9,35,.25,.68,.68);
                Loft(Olive,{{40,15,S*6.,.6,.5},{45,12,S*7.,1.6,4},{50,8,S*7.,2,3}},.57);
            }
        }
        else
        {
            Pad(Navy,14,-9,34,1.6,5.7,4.8);
            Pad(Linen,15.7,-9,36,.36,4.8,1.1);
        }
        Out.Region(Head);
        using namespace Anatomy;
        if (Prisoner)
        {
            Emit(Out,Complexion,VisitorFaceXYZ,VisitorFaceFaces);
            Emit(Out,LipDark,VisitorLipsXYZ,VisitorLipsFaces);
            Emit(Out,Hair,VisitorCropXYZ,VisitorCropFaces);
            Emit(Out,Hair,VisitorBrowsXYZ,VisitorBrowsFaces);
        }
        else
        {
            Emit(Out,Complexion,FieldFaceXYZ,FieldFaceFaces);
            Emit(Out,Lip,FieldLipsXYZ,FieldLipsFaces);
            Emit(Out,Hair,FieldCropXYZ,FieldCropFaces);
            Emit(Out,Hair,FieldBrowsXYZ,FieldBrowsFaces);
        }
        for(int S : {-1,1})
        {
            const double Y=S*3.1;
            Loft(Linen,{{69,14.7,Y,.38,.45},{69.4,14.7,Y,1.26,1.2},
                {70.2,14.7,Y,1.56,1.51},{71,14.7,Y,1.26,1.2},{71.5,14.7,Y,.4,.43}});
            Pad(Iris,16.18,Y,70.15,.12,.6,.58,.98);
            Pad(Black,16.31,Y,70.15,.06,.26,.31,.97);
        }
        return;
    }
    // Insulated cowl, ear cups and recessed wraparound visor.
    for(int I=0;I<4;++I) Pad(Iron,5,0,49+I*1.7,11-I*.5,12-I*.7,1.8,.92);
    if(Player)Out.Region(Head);
    Loft(Black,{{53,9,0,7,6},{56,10,0,8,7},{63,8,0,10,8.6},
        {72,7,0,10.5,9.1},{80,7,0,9.2,8.8},{85,7,0,6,6},{86,7,0,2,2}});

    Pad(Black,14,0,68,7,10,5,.76);
    Pad(Petrol,16,0,68,5.6,9.6,3.6,.65);
    Pad(Visor,21.4,0,69, .45,6,.45);
    Pad(Iron,18,0,59,4.1,6,5,.72);
    for(int I=-1;I<=1;++I) Pad(Black,22,0,59+I*2,.6,3,.52);
    Loft(Patrol ? Iron : Moss,{{69,4,0,10,10},{73,7,0,13,11},{76,7,0,13,11},
        {80,6,0,12.6,10.9},{83,6,0,11.5,10.1},{85,6,0,9.4,8.5},
        {86,6,0,7,6},{86.5,6,0,4,4}},.78);
    Pad(Iron,19,0,78,2,5,3.8);
    Pad(Black,21,0,78,.7,3.7,2.9);
    for(int I=-1;I<=1;++I) Pad(Zinc,21.8,I*2,78,.28,.42,1.7);
    Pad(Black,7,0,74,13.6,11.3,1.3,.82);
    Pad(Iron,-6,0,74,2,6,3);
    for(int S : {-1,1})
    {
        Pad(Black,6,S*10,66,5,2.6,7,.76);
        Pad(Zinc,6,S*12,66,3.6,1.4,5,.76);
        Pad(Iron,6,S*13,66,2,1,3,.75);
        Pad(Black,5,S*11,78,7,1,2.3);
        for(int I=-2;I<=2;++I) Pad(Zinc,5+I*2.4,S*12,78,.58,.35,.72);
        Pad(Iron,16,S*8,64,2,2,2.4);
        Pad(Black,16,S*9,63,1,1.6,1.3);
        Pad(Trim,-8,S*3,74,.5,1.3,.8);
    }
}
}
