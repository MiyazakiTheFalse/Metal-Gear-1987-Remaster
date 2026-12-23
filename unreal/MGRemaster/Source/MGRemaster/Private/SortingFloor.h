#pragma once
#include "Foundry.h"
#include "IndustrialKit.h"
#include "FreightRules.h"
#include "FreightWatch.h"

namespace Sorting
{
using Tideworks::Rect;
// I and II are usable without the tag. Ticket stubs open the two matching
// issue grilles independently of the three-bar rail credential.
inline constexpr Rect Walls[]={
    {-3400,0,40,2240,550},{-1700,1100,3400,40,550},
    {-2750,-1100,1300,40,550},{-1220,-1100,1200,40,550},{-170,-1100,340,40,550},
    {-1700,-365,70,450,470},{-1700,365,70,450,470},
    {-2820,-920,290,250,206},{-2450,630,380,190,155},
    {-830,-660,300,210,191},{-690,860,420,230,210},
    {-1250,426,210,260,128},
    // Night issue. A bank of lockers shields the peg from the east aisle.
    {-2460,-1510,40,860,365},{-240,-1510,40,860,365},
    {-1350,-1920,2260,40,365},{-1210,-1700,100,400,237},
    {-1630,-1390,310,82,49},{-730,-1820,360,116,116}
};
// North spans [-3400,-2100], opening, [-1820,-620], opening, [-340,0].
inline constexpr Rect Gate{-1700,0,48,280,380};
inline constexpr Rect Grilles[]={{-1960,-1100,280,40,330},{-480,-1100,280,40,330}};
enum Post { Scales, Phone, Peg, PostCount };
inline constexpr Rect Posts[]={{-2260,-995,100,80,118},{-1460,990,100,80,118},{-1900,-1830,120,78,202}};
inline constexpr Freight::Stop Rounds[]={
    {-480,-878,1.2},{-1120,-868,0},{-1130,-380,0},{-980,-110,.3},
    {-970,373,0},{-1000,694,0},{-1220,766,1.35}
};
inline constexpr Freight::Beat Inspection{Rounds,int(sizeof(Rounds)/sizeof(Rounds[0])),131.};
inline bool InIssue(double X,double Y){return Y< -1100 && X> -2460 && X< -240;}
struct Passage {
    bool Weighed=false;
    bool Answering=false;
    double BellTime=0;
    double Scrutiny=0;
    bool BadgeWarning()const{return Scrutiny>=.45 && Scrutiny<2.;}
    int Focus=-1;
    double Rise=0, IssueRise=0, Caption=5;
    const char* Line="Vale   /   Car 047. The scales keep a copy of every load.";
    Freight::Watchman Inspector;
    Passage(){
        Inspector.Start(Inspection,false,3);
    }
    bool Used(int I,const Freight::Run& R)const{return I==Scales?Weighed:I==Phone?R.HeardDispatch:R.Vest;}
    bool Available(int I,const Freight::Run& R)const{
        return I>=0 && I<PostCount && !Used(I,R) && (I!=Peg || Weighed);
    }
    void Say(const char* Text){Line=Text;Caption=5;}
    bool Use(int I,Freight::Run& R){
        if(!Available(I,R))return false;
        if(I==Scales){
            Weighed=true;
            // A wired call point at the east grille. A real sighting always
            // takes priority. This bell cannot clear pursuit or be farmed.
            BellTime=2.4;
            if(Inspector.State==Freight::Mood::Round || Inspector.State==Freight::Mood::Caution){
                Answering=true;
                Inspector.Delay=0;
                if(Inspector.From<Inspector.To){
                    const int Old=Inspector.From;
                    Inspector.From=Inspector.To;Inspector.To=Old;
                }
            }
            const bool Already=R.DeskCopy;
            R.Arrive(false,true);
            Say(Already?"Same seal. The stub opens Night Issue. Look for the stripes.":
                "047   /   Empty at 22:50. Seal copied. The stub opens Night Issue.");
        }else if(I==Phone){
            R.HeardDispatch=true;
            Say("Dispatch   /   Relief in stripes to Return. Say 'Night ferry'. Len, collect 047.");
        }else{
            R.Vest=true;
            Say("Vale   /   My name. Issued yesterday. I was still asleep when they put me on this shift.");
        }
        return true;
    }
    bool Present(const Freight::Run& R){
        if(!R.Caller || Inspector.Vouched || Inspector.State!=Freight::Mood::Challenge)return false;
        Inspector.Vouched=true;
        Inspector.Clear(14);
        Say("Watch   /   Late shift. All right, carry on.     Shift call still available.");
        return true;
    }
    bool AcceptedPace(const Freight::Run& R,double Speed) const{
        using Freight::Mood;
        return R.Vest && Speed<=350 && (Inspector.State==Mood::Round||Inspector.State==Mood::Caution);
    }
    bool Observe(Freight::Run& R,double Dt,double X,double Y,double Speed,bool Visible){
        if(!(Dt>0.)||!std::isfinite(Dt))return false;
        const bool Blending=AcceptedPace(R,Speed);
        const double DX=X-Inspector.X,DY=Y-Inspector.Y;
        const double Aim=std::atan2(DY,DX);
        // Give an innocent pass room to finish. If the wearer lingers,
        // the inspector stops to read the badge before raising suspicion.
        if(Blending && Visible && Speed<65 && std::hypot(DX,DY)<185 &&
           std::cos(Aim-Inspector.Yaw)>.7){
            Scrutiny+=Dt;
            if(BadgeWarning()){
                Inspector.Face(Aim,Dt);
                return false;
            }
        }else Scrutiny=0;
        const bool Reported=Inspector.Step(Dt,X,Y,Speed,Visible&&(!Blending||Scrutiny>=2.));
        if(Answering){
            if(Inspector.State!=Freight::Mood::Round && Inspector.State!=Freight::Mood::Caution)
                Answering=false;
            else if(Inspector.From==0){
                // Turn to the annunciator. Never infer where the player went.
                Inspector.Delay=3.0;
                Answering=false;
            }
        }
        // The east call point is a spur, outside the ordinary parcel round.
        // An actual search can still reach it.
        if(!Answering && Inspector.From==1 && Inspector.To==0 &&
            Inspector.X==Rounds[1].X && Inspector.Y==Rounds[1].Y &&
            Inspector.State!=Freight::Mood::Search){
            Inspector.To=2;
            Inspector.Delay=1.1;
        }
        if(Inspector.From==0 && Inspector.Delay>0 && Inspector.State==Freight::Mood::Round)
            Inspector.Face(-1.57079632679,Dt);
        if(!Reported)return false;
        ++R.Reports;
        Say(R.Resets||R.Open()?"Watch   /   Len, check the shift numbers.":
            "Watch   /   Check relief numbers, Len.    First crossing faster.");
        return true;
    }
    void Step(double Dt,bool Tag){
        if(!(Dt>0.)||!std::isfinite(Dt))return;
        BellTime=std::fmax(0.,BellTime-Dt);
        Caption=Caption>Dt?Caption-Dt:0;
        if(Tag||Weighed)Rise=std::fmin(360.,Rise+Dt*240);
        if(Weighed)IssueRise=std::fmin(320.,IssueRise+Dt*240);
    }
};
template<class B,class L> void Art(B& Box,L Light){
    using namespace Foundry;
    Box(Iron,-1700,0,550,3400,2200,18);
    for(auto A:Walls){
        if(A.Y< -1100 && A.H<300)continue;
        bool Cargo=A.H<300;
        if(Cargo)Industrial::Emit(Box,Industrial::Case,A.X,A.Y,A.H*.5,A.W,A.D,A.H);
        else Box(Petrol,A.X,A.Y,A.H*.5,A.W,A.D,A.H);
        if(Cargo){
            for(int S:{-1,1}){
                Box(Black,A.X+A.W*.32*S,A.Y,A.H*.5,11,A.D+4,A.H+4);
                Box(Zinc,A.X,A.Y+A.D*.34*S,A.H*.5,A.W+3,6,A.H+3);
            }
            Box(Linen,A.X-A.W*.5-2,A.Y,64,3,67,39);
            for(int J=0;J<5;++J)Box(Black,A.X-A.W*.5-4,A.Y+J*6-19,62,2,3,17);
        }
    }
    for(int I=0;I<34;++I){
        int X=-3350+100*I;
        for(int J=0;J<11;++J)Box((I+J)%3?Iron:Zinc,X,J*200-1000,.1,99,199,.2);
        for(int S:{-1,1}){
            Box(Black,X,S*108,1,100,16,2);
            Box(Zinc,X,S*108,2,100,6,2);
            Box(Amber,X,S*700,1,78,8,1);
            if(S<0 && (std::abs(X+1960)<195 || std::abs(X+480)<195))continue;
            Box(Iron,X,S*1067,95,100,22,175);
            Box(Zinc,X,S*1050,190,100,20,12);
            if(I%4==0){
                Box(Black,X,S*1050,282,27,74,530);
                Box(Amber,X,S*1010,209,18,6,65);
            }
        }
        if(I%6==2){
            Box(Black,X,0,506,36,2160,61);
            for(int S:{-1,1}){
                Box(Lamp,X,570*S,470,19,250,6);
                Light(X,570*S,396,S==1?0xffad60:0xa1e8ff,3400,830,false);
            }
        }
    }
    for(int S:{-1,1}){
        Box(Black,-1700,152*S,218,112,25,435);
        Box(Amber,-1700,170*S,199,120,15,398);
        for(int J=0;J<3;++J)Box(Lamp,-1740,363*S,230+J*21,10,130,8);
        for(int J=0;J<9;++J)Box(Iron,-1700,383*S,18+J*18,82,380,12);
    }
    // Recessed weighbridge with guide rails continuing through the shutter.
    Box(Black,-2370,0,1,820,374,1);
    for(int J=0;J<16;++J){
        int X=-2745+J*50;
        Box(Zinc,X,0,2,47,190,2);
        for(int S:{-1,1})Box(J%2?Black:Amber,X,150*S,2,50,44,2);
    }
    // Matching twin bands at issue and the scales. Pale bands can be
    // recognised from the approach without relying on the warmth of the lamps.
    for(auto D:Grilles){
        Box(Iron,D.X,D.Y,426,301,44,248);
        for(int S:{-1,1}){
            Box(Black,D.X+S*151,D.Y,156,22,55,312);
            for(int Z:{144,162})Box(Chalk,D.X+S*151,D.Y,Z,24,58,10);
            Box(Lamp,D.X,D.Y,330+S*12,150,55,8);
        }
    }
    Box(Rust,Grilles[1].X,-1055,409,105,46,102);
    Box(Black,Grilles[1].X,-1028,409,79,16,79);
    for(int J=0;J<5;++J)Box(Zinc,Grilles[1].X,-1017,383+13*J,60,7,6);
    for(int Z:{69,85})Box(Chalk,Posts[Scales].X,-953,Z,96,5,7);
    // Paper emerging from the scale printer and a suspended handset.
    Box(Linen,Posts[Scales].X,-950,106,39,6,35);
    for(int J=0;J<5;++J)Box(Black,Posts[Scales].X,-946,95+J*5,24,1,2);
    Box(Black,-1460,937,102,58,11,11);
    for(int S:{-1,1})Box(Black,-1460+S*28,942,102,14,20,22);
    Box(Iron,-1700,0,424,120,365,88);
    for(int I=0;I<2;++I){
        auto P=Posts[I];
        Box(Petrol,P.X,P.Y,59,100,80,118);
        Box(Black,P.X,P.Y,131,95,59,30);
        Box(Lamp,P.X,P.Y+(I?-31:31),131,64,4,13);
        Box(Amber,P.X,P.Y,196,12,16,100);
        for(int J=0;J<=I;++J)Box(Lamp,P.X+J*31-I*15,P.Y,250,20,20,36);
        Light(P.X,P.Y+(I?-100:100),208,0xffde91,850,335,false);
    }

    const auto H=Posts[Peg];
    // Recessed lockers flank a single open bay. Keep the corridor
    // behind the bench clear of decorative collision.
    Box(Iron,-1350,-1510,-4,2220,820,8);
    Box(Petrol,-1350,-1510,360,2240,820,18);
    for(int I=0;I<22;++I){
        int X=-2400+100*I;
        for(int J=0;J<8;++J)Box((I+J)%3?Zinc:Stone,X,-1150-J*100,.1,99,99,.2);
        Box(Iron,X,-1840,293,100,48,34);
        for(int Y:{-1190,-1210})Box(Chalk,X,Y,1,81,7,1);
        if(I%5==0){
            Box(Black,X,-1510,326,32,790,51);
            Box(Lamp,X,-1510,297,16,310,7);
        }
    }
    // Divider and numbered vents.
    Box(Iron,-1210,-1700,118,100,400,236);
    for(int I=0;I<6;++I){
        int Y=-1860+64*I;
        for(int S:{-1,1}){
            int X=-1210+50*S;
            Box(I%2?Petrol:Zinc,X,Y,124,7,61,210);
            for(int J=0;J<5;++J)Box(Black,X+S*4,Y,200-J*6,3,36,3);
            Box(Linen,X+S*4,Y,151,4,21,11);
            Box(Iron,X+S*5,Y+19,117,6,7,21);
        }
    }
    Box(Black,H.X,H.Y-32,102,120,14,204);
    for(int S:{-1,1}){
        Box(Iron,H.X+55*S,H.Y,101,10,80,202);
        Box(Linen,H.X+55*S,H.Y+41,148,11,4,9);
        Box(Linen,H.X+55*S,H.Y+41,164,11,4,9);
    }
    Box(Iron,H.X,H.Y,202,122,84,11);
    Box(Lamp,H.X,H.Y+18,194,73,13,5);
    Box(Zinc,H.X,H.Y,36,120,79,72);
    Box(Zinc,H.X,H.Y+5,177,5,5,36);
    Box(Black,H.X,H.Y+5,161,49,7,4);
    // Hand-stencilled bay number and nameplate. Read from +Y facing north.
    auto Letter=[&](int X,int Y,int Z,int Size,std::initializer_list<int> Rows,Finish Ink){
        for(int Row:Rows){
            for(int I=-1;I<=1;++I)
                if(Row&(1<<(1-I)))Box(Ink,X+I*Size,Y,Z,Size,1,Size);
            Z-=Size;
        }
    };
    Box(Black,H.X,H.Y+41,57,84,3,21);
    Letter(H.X-18,H.Y+43,63,3,{5,5,5,5,2},Linen);
    Letter(H.X-6,H.Y+43,63,3,{2,5,7,5,5},Linen);
    Letter(H.X+6,H.Y+43,63,3,{4,4,4,4,7},Linen);
    Letter(H.X+18,H.Y+43,63,3,{7,4,6,4,7},Linen);
    Box(Iron,-1580,-1884,157,246,25,132);
    for(int Z:{106,208})Box(Chalk,-1580,-1870,Z,226,4,5);
    Letter(-1636,-1869,185,14,{7,5,5,5,7},Chalk);
    Letter(-1580,-1869,185,14,{5,5,7,1,1},Chalk);
    Letter(-1524,-1869,185,14,{7,1,1,1,1},Chalk);
    for(int I=0;I<6;++I){
        int X=-2370+72*I;
        Industrial::Emit(Box,Industrial::ShiftLocker,X,-1882,101,69,30,196);
        Box(Petrol,X,-1863,101,63,10,188);
        for(int J=0;J<5;++J)Box(Black,X,-1857,146+J*7,34,5,3);
        Box(Zinc,X-17,-1856,94,7,6,20);
        Box(Linen,X,-1855,127,24,5,10);
    }
    for(int Z:{267,281}){
        Box(Black,-1860,-1874,Z,1140,15,12);
        for(int I=0;I<6;++I)Box(Zinc,-2360+I*200,-1874,Z,6,20,17);
    }
    // Fitted bench, towel and sorting counter.
    for(int S:{-1,1})Box(Iron,-1630+S*118,-1390,22,12,74,44);
    for(int I=-2;I<=2;++I)Box(Umber,-1630,-1390+16*I,45,310,14,8);
    for(int I=0;I<3;++I)Box(I==1?Linen:Navy,-1550,-1386,51+5*I,49,43,5);
    Box(Petrol,-730,-1820,56,356,112,112);
    Box(Black,-730,-1820,114,360,116,6);
    for(int I=-2;I<=2;++I){
        Box(Iron,-730+68*I,-1762,60,65,8,89);
        Box(Zinc,-730+68*I,-1756,79,23,6,5);
        Box(I%2?Umber:Linen,-800+I*2,-1810,122+2*I,44,57,2,0,0,I*6);
    }
    Light(-1910,-1730,164,0xffdda8,123,250,false);
    Light(-2150,-1470,258,0xffca98,2140,645,false);
    Light(-750,-1480,258,0x99e6ff,2320,645,false);
}
template<class B> void GrilleArt(B& Box){
    using namespace Foundry;
    for(int S:{-1,1}){
        Box(Black,126*S,0,0,23,27,330);
        Box(Iron,0,0,153*S,276,31,24);
        Box(Chalk,0,0,9*S,272,22,7);
    }
    for(int I=-5;I<=5;++I)Box(Zinc,21*I,0,0,4,9,312);
}
}
