// Write the actual dress-time sections and native gait samples, without UE.
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FoundryPortrait.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FoundryFieldPose.h"
#include <cstdio>
#include <string>

namespace {
struct Model {
    Foundry::BodyRegion Part=Foundry::BaseBody;
    Foundry::Finish Surface=Foundry::Black;
    bool Detailed=true;
    void Region(Foundry::BodyRegion P){Part=P;}
    void Start(Foundry::Finish F){
        Surface=F;
        std::printf("s %d %d %d\n",int(Part),int(F),Detailed?int(Foundry::Portrait::TextureFor(Part,F)):0);
    }
    void BeginIndexed(Foundry::Finish F){Start(F);}
    void Add(Foundry::Point P){
        const auto M=Foundry::Portrait::Surface(Part,Surface,P);
        const auto C=Detailed?M.Tint:Foundry::Paint(Surface,P);
        std::printf("v %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.7f %.7f\n",
            P.X,P.Y,P.Z,C.R,C.G,C.B,C.Roughness,M.U,M.V);
    }
    void Triangle(int A,int B,int C){std::printf("f %d %d %d\n",A,B,C);}
    void End(){}
    void EndIndexed(){}
};

void Clip(const char* Name,double Speed,bool Low){
    FieldGait::Motion Gait;
    for(int I=0;I<120;++I)Gait.Advance(1./60.,Speed,0.,true,Low,false,false,false);
    const double Duration=Speed?Gait.Distance/Speed:4.;
    constexpr int Frames=72;
    for(int I=0;I<=Frames;++I){
        const double T=double(I)/Frames;
        Gait.Cycle=T;
        const double Breathe=Speed?0.:std::sin(2.*FieldGait::Pi*T);
        FieldGait::Pose Frame(Gait,Speed>300.?12.:4.+.78*Breathe,Low?-6.:-3.-.48*Breathe,
                              5.*Breathe,0.,0.,0.,false);
        std::printf("p %s %.9f",Name,T*Duration);
        for(auto P:Frame.Parts)
            std::printf(" %.9f %.9f %.9f %.9f %.9f %.9f %.9f",P.Offset.X,P.Offset.Y,P.Offset.Z,
                P.Turn.V.X,P.Turn.V.Y,P.Turn.V.Z,P.Turn.W);
        std::printf("\n");
    }
}
}

int main(int Argc,char** Argv){
    const std::string Style=Argc>1?Argv[1]:"field";
    Model Out;
    Out.Detailed=Argc<3||std::string(Argv[2])!="fallback";
    const auto Cloth=Style=="visitor"?Foundry::Denim:Style=="uniform"?Foundry::Petrol:
                     Style=="work"?Foundry::Navy:Foundry::Moss;
    Foundry::Suit(Out,Cloth,Style=="shirt"||Style=="work",true,Foundry::Workwear::Standard,true,Out.Detailed);
    Clip("Look",0.,false);
    Clip("Walk",137.,false);
    Clip("Run",465.,false);
    Clip("Low",110.,true);
}
