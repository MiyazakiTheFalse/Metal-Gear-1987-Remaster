#pragma once
#include "Foundry.h"
#include <cmath>

namespace Foundry
{
enum BodyRegion { BaseBody, Torso, Head, RegionCount };
// Shared between the runtime and the inspection renderer. Only the chest
// and head rotate. A restored rescue starts on the last pose.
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

// Loft cross-sections over anatomical landmarks. Soft goods have small
// helical wrinkles. Rigid items use a squarer superellipse and rolled edges.
template<class Sink> void Suit(Sink& Out, Finish Cloth,bool Seized=false)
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
                Out.Add(Point{R.X+(R.A+Ripple)*Curve(std::cos(U)),
                              R.Y+(R.B+Ripple)*Curve(std::sin(U)),R.Z});
            }
        }
        Out.End();
    };
    auto Pad=[&](Finish F,double X,double Y,double Z,double A,double B,double H,double Shape=.38)
    {
        Loft(F,{{Z-H,X,Y,A*.8,B*.8},{Z-H*.8,X,Y,A,B},{Z+H*.8,X,Y,A,B},
                {Z+H,X,Y,A*.8,B*.8}},Shape);
    };
    // Boots, cuffs, layered fabric, flex panels, articulated knee cups.
    for(int S : {-1,1})
    {
        const double X=S*8.,Y=S*13.;
        Pad(Black,X+3,Y,-87,14,5.7,1.85);
        for(int K=-2;K<=2;++K) Pad(Iron,X+K*5+3,Y,-88.4,1.6,5.85,.55);
        Loft(Iron,{{-86,X+3,Y,13.8,5.5},{-83,X+3,Y,13.5,5.4},{-81,X+1,Y,10,5.1},
            {-78,X-1,Y,6.1,4.8},{-74,X-2,Y,5.3,5},{-70,X-2,Y,5.8,5.3}},.65);
        for(int I=0;I<5;++I) Pad(Black,X+6-I*.65,Y,-81+I*1.65,1,3.9,.49);
        Pad(Black,X-2,Y,-71,6.2,5.6,1.8);
        Loft(Cloth,{{-71,X-2,Y,5,4.6},{-69,X-2,Y,7,6.6},{-67,X-3,Y,6.4,6.1},
            {-64,X-2,Y,7,6.2},{-59,X-2,Y,7.5,6.7},{-54,X,Y,7.2,6.5},
            {-51,X+1,Y,6.3,6},{-48,X+2,Y,7,6.8},{-45,X+2,Y,6.3,6},
            {-42,X+2,Y,7.2,6.7},{-39,X+1,Y,7.5,7.1},{-36,X,Y,7.1,7},
            {-31,X*.8,Y*.92,8.6,7.7},{-23,X*.55,Y*.85,9.5,8.8},
            {-13,X*.3,Y*.73,10,9.4},{-6,0,Y*.7,10,9}},.95,.58);
        if(Gear)
        {
            for(int Z : {-51,-40}) Pad(Black,X+1,Y,Z,7.6,7.25,1.3,.85);
            Pad(Black,X+8,Y,-45,2.6,6.6,8);
            Pad(Iron,X+10,Y,-45,2,5.6,6,.72);
            for(int I=-1;I<=1;++I) Pad(Black,X+12,Y,-45+I*2,.38,3,.38);
            Pad(Black,X*.63,Y*.9,-27,9.4,8.6,2,.9);
        }
        if(Prisoner) continue;
        Pad(Cloth,X*.6,S*20,-24,7,2.7,8);
        Pad(Iron,X*.6,S*22,-19,7.1,1.2,3);
    }
    Out.Region(Torso);
    Loft(Cloth,{{-15,0,0,9,15},{-9,-1,0,13,18},{-4,-1,0,12,17},
        {2,0,0,10,15},{7,0,0,11,16},{10,0,0,10,15},{13,0,0,11,16},
        {17,1,0,10.6,16},{24,2,0,12,18},{32,3,0,13,20},{40,3,0,12,22},
        {45,3,0,10,21},{49,4,0,8,13},{51,4,0,7,8}},.85,.46);
    if(!Prisoner) Pad(Black,0,0,1,13,17.6,3,.76);
    if(!Prisoner) Pad(Zinc,13,0,1,1.2,4,2);
    for(int S : {-1,1})
    {
        auto Sleeve=[&](double Z,double X,double Y,double A,double B){return Ring{Z,X,Y*S,A,B};};
        Loft(Cloth,{Sleeve(9,-1,26,5,5),Sleeve(13,-2,26,6,6),
            Sleeve(16,-3,26,5,5),Sleeve(19,-3,26,6,5.8),Sleeve(22,-2,26,5.7,5.4),
            Sleeve(29,0,25,7,6),Sleeve(35,1,24,8,7),Sleeve(41,2,22,8,7),
            Sleeve(45,3,21,6,6),Sleeve(47,3,19,4,4)},1,.42);
        Loft(Cloth,{Sleeve(-9,12,25,4.3,4),Sleeve(-5,10,25,5,4.5),
            Sleeve(-3,8,25,4.6,4.2),Sleeve(4,3,26,6.5,5.5),Sleeve(9,0,26,6.6,5.6),
            Sleeve(14,-2,26,5,5)},1,.35);
        if(Gear) Pad(Black,12,S*25,-8,4.8,4.6,2,.8);
        Pad(Gear ? Iron : (Prisoner ? Umber : Skin),14,S*25,-14,5,3.2,5,.8);
        for(int K=0;K<4;++K)
            Pad(Gear ? Black : (Prisoner ? Umber : Skin),10.7+K*2.25,S*24.7,-19,1.28,2.4,3.8-std::abs(K-2)*.6,.8);
        Pad(Gear ? Black : (Prisoner ? Umber : Skin),18,S*22,-15,1.8,1.9,3.6,.8);
        if(!Gear)
        {
            const Finish Edge=Prisoner ? Navy : Olive;
            Pad(Edge,11,S*25,-7,4.9,4.6,1.45,.91);
            Pad(Cloth,10,S*25,-5.2,5.5,4.85,1.2,.9);
            // Fullness of the sleeve gathers at the elbow and cuff.
            for(int I=0; I<4; ++I)
                Pad(Cloth,-1.5+.8*std::sin(2.*I),S*26,11+I*2.2,6.36,6.15,1.60,.96);
            if(!Prisoner)
            {
                Pad(Olive,0,S*30.6,32,5.2,1.75,6.6);
                Pad(Moss,0,S*31.8,36,5.45,1.1,2.2);
                Pad(Black,0,S*32.92,35,.59,.36,.59);
            }
            continue;
        }
        Pad(Trim,0,S*25,29,7.6,6.8,1.55,.93);
        Pad(Iron,0,S*30,36,6.2,2.65,6.3,.68);
        Pad(Black,0,S*32,36,4.8,1.2,4.7);
        for(int I=-1;I<2;++I) Pad(Trim,I*2,S*33,36,.54,.48,2);
        Pad(Black,-1,S*17,0,6,3.3,5);
        Pad(Cloth,-1,S*19,2,5.8,2,2);
        Pad(Black,3,S*13,43,11.7,3.6,5,.6);
        Pad(Iron,-8,S*13,39,2,3.3,6);
        Pad(Zinc,-10,S*13,42,.8,3.5,1.4);
    }
    if(Gear)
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
            Pad(Black,-1,S*26,7,6.7,6.4,1.45,.9);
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
        for(int I=0; I<3; ++I)
        {
            const double Z=6+I*3.4;
            Loft(Cloth,{{Z-2,0,0,11,15},{Z,.1,0,12.1,16.2},
                        {Z+1.9,.2,0,11,15.2}},.82,.62);
        }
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
        // Tapered jaw, cheekbones and inset eye line.
        Loft(Complexion,{{56.2,12,0,3.4,3.1},{57,10,0,6.4,4.6},{59.7,8,0,8.1,6.6},
            {62,7,0,9.5,7.1},{65.5,7,0,9.7,7.6},{68,6.5,0,9.4,7.8},
            {70,6.5,0,10.2,7.9},{74,6,0,10.1,8},{78,5.8,0,9.3,7.7},
            {81,5.5,0,7.5,6.1},{82.5,5.5,0,4,4}},.83);
        Loft(Complexion,{{62.8,16.4,0,.6,1.3},{63.6,17.3,0,1.8,1.55},
            {64.5,17.5,0,1.8,1.15},{69.6,16,0,.8,.77}});
        Pad(Hair,16.52,0,60.75,.19,2.24,.15,.92);
        for(int S : {-1,1})
        {
            Pad(Complexion,5.4,S*7.9,65.4,1.7,1.02,3.1,.93);
            Pad(Umber,5.4,S*8.8,65.6,1,.32,1.95,.91);
            Pad(Hair,15.46,S*3.3,67.7,.58,1.76,.68,.98);
            Pad(Linen,15.73,S*3.3,67.63,.42,1.38,.41,.95);
            Pad(Black,16.12,S*3.12,67.67,.22,.5,.47,.94);
            Pad(Hair,16.03,S*3.4,69.54,.59,2.36,.48,.88);
        }
        if (Prisoner)
        {
            Loft(Hair,{{70,3,0,7,8.1},{74,5,0,11.1,8.25},{78,5,0,10.8,8.1},
                       {81,5,0,8.41,6.9},{83,5,0,4.3,4.2}},.87,.14);
            return;
        }
        Loft(Hair,{{60,-1,0,2,4},{64,-.2,0,4.1,6.8},{71,1,0,5.9,8.1},
            {74,4,0,9.9,8.45},{76,6,0,10.6,8.48},{80,6,0,9.4,7.9},
            {83,5,0,7,6},{84,5,0,3,3}},.96,.26);
        // Off-centre part with overlapping tapered locks.
        for(int K=-5;K<=5;++K)
        {
            const double Y=K*1.49, Drop=K*K*.19, Shift=std::sin(3.7*K);
            Loft(Hair,{{74-Drop+Shift,14,Y,1.1,.42},{77-Drop,13,Y-.7,3.8,1.72},
                {81-Drop,10,Y+.3,5.8,2.42},{84-Drop+Shift,7,Y+1.,4,1.85},
                {85.6-Drop+Shift,5,Y+1.6,2,.6}},.91,.28);
        }
        for(int S : {-1,1})
            Loft(Hair,{{66,9,S*7.6,.7,.56},{73,7,S*7.6,4.3,1.36},
                       {77,6,S*7.,5.5,1.4},{80,5,S*6.,4.4,1.4}},.82,.21);
        return;
    }
    // Insulated cowl, ear cups and recessed wraparound visor.
    for(int I=0;I<4;++I) Pad(Iron,5,0,49+I*1.7,11-I*.5,12-I*.7,1.8,.92);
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
