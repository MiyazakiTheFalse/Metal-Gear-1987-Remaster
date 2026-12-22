#include "../unreal/MGRemaster/Source/MGRemaster/Private/FoundryPortrait.h"
#include <cassert>
#include <cstdio>

namespace {
using namespace Foundry;
using namespace Foundry::Portrait;

struct Sink
{
    BodyRegion Part=BaseBody;
    Finish Tone=Black;
    bool Second=false;
    int Vertices=0,TriCount=0,Eye=0,HairCount=0,FaceCount=0,ClothCount=0;
    void Region(BodyRegion R){Part=R;}
    void Start(Finish F){Tone=F;Vertices=0;}
    void BeginIndexed(Finish F){Start(F);}
    void Add(Point P)
    {
        ++Vertices;
        const auto A=Surface(Part,Tone,P);
        const auto B=Surface(Part,Tone,P);
        assert(A.U==B.U && A.V==B.V && A.Texture==B.Texture);
        assert(std::isfinite(A.U+A.V+A.Tint.R+A.Tint.G+A.Tint.B+A.Tint.Roughness));
        assert(A.Tint.Roughness>0. && A.Tint.Roughness<1.);
        if(A.Texture==Face)
        {
            assert(Part==Head && A.U>=0. && A.U<=1.);
            assert(Second?(A.V>.5 && A.V<1.):(A.V>0. && A.V<.5));
            ++FaceCount;
        }
        if(A.Texture==Fabric)++ClothCount;
        if(Part==Head && Tone==Hair)++HairCount;
        if(Part==Head && Tone==Iris)
        {
            assert(A.Texture==Plain && A.Tint.Roughness<.2);
            assert(P.X>16. && P.X<16.5 && std::abs(P.Z-70.055)<.61);
            ++Eye;
        }
    }
    void End(){assert(Vertices%Sides==0 && Vertices>=2*Sides);TriCount+=2*Vertices-4;}
    void Triangle(int A,int B,int C)
    {
        assert(A>=0&&B>=0&&C>=0&&A<Vertices&&B<Vertices&&C<Vertices);
        assert(A!=B&&A!=C&&B!=C);
        ++TriCount;
    }
    void EndIndexed(){assert(Vertices>2);}
};

void Check(Finish F,bool Seized,bool Player,bool Study)
{
    Sink S;
    S.Second=F==Denim;
    Suit(S,F,Seized,Player,Workwear::Standard,Player,true,Study);
    assert(S.ClothCount>0);
    if(F!=Petrol)
    {
        assert(S.Eye==320 && S.FaceCount>4000 && S.HairCount>200);
    }
    else assert(!S.Eye && !S.FaceCount && !S.HairCount);
    std::printf("cloth %d seized %d player %d study %d triangles %d\n",int(F),Seized,Player,Study,S.TriCount);
}
}

int main()
{
    using namespace Foundry;
    using namespace Foundry::Portrait;
    static_assert(!UseStudy(Role::FieldLead,Moss) && !UseStudy(Role::FieldLead,Navy));
    static_assert(!UseStudy(Role::RescueLead,Denim) && UseStudy(Role::Background,Denim));
    static_assert(!UseStudy(Role::OtherLead,Olive) && !UseStudy(Role::Background,Petrol));
    static_assert(Fits({-10.,-9.,-3.},{14.,9.,31.}));
    static_assert(!Fits({-.1,-.09,-.03},{.14,.09,.31}));
    static_assert(!Fits({-11.,-10.,5.},{14.,9.,31.}));
    static_assert(!Fits({-10.,-9.,-78.},{14.,9.,31.}));
    static_assert(!Fits({-10.,-9.,-3.},{14.,9.,48.}));
    Check(Moss,false,true,true);
    Check(Moss,false,true,false);
    Check(Moss,true,true,false);
    Check(Navy,true,true,false);
    Check(Petrol,false,true,false);
    Check(Denim,false,false,true);
    Check(Denim,false,false,false);
}
