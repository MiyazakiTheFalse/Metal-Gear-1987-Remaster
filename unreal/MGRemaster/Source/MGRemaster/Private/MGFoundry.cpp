#include "MGFoundry.h"
#include "FoundrySuit.h"
#include "ProceduralMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace MGFoundry
{
static FColor RGB(unsigned C)
{
    return FColor((C>>16)&255,(C>>8)&255,C&255);
}

// Each group belongs to the gameplay actor. Destroying a panel removes its
// details too. The original mesh remains the only collision/trace target.
struct FBatch
{
    UStaticMeshComponent* Parent;
    UStaticMesh* Cube;
    TArray<FTransform> Parts[Foundry::Count];

    explicit FBatch(UStaticMeshComponent* InParent)
        : Parent(InParent), Cube(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"))) {}

    void operator()(Foundry::Finish Finish,double X,double Y,double Z,
                    double W,double D,double H,double Pitch=0,double Roll=0,double Yaw=0)
    {
        Parts[Finish].Emplace(FRotator(Pitch,Yaw,Roll),FVector(X,Y,Z),FVector(W,D,H)*.01);
    }

    void Attach(USceneComponent* Component)
    {
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetupAttachment(Parent);
        Component->SetRelativeScale3D(FVector::OneVector / Parent->GetComponentScale());
        Parent->GetOwner()->AddInstanceComponent(Component);
    }

    bool Build(FVector Offset=FVector::ZeroVector)
    {
        if (!Cube || !Cube->GetMaterial(0)) return false;
        for (int32 I=0; I<Foundry::Count; ++I)
        {
            if (Parts[I].IsEmpty()) continue;
            auto* Group=NewObject<UInstancedStaticMeshComponent>(Parent->GetOwner());
            Attach(Group);
            Group->SetRelativeLocation(Offset / Parent->GetComponentScale());
            Group->SetStaticMesh(Cube);
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetCanEverAffectNavigation(false);
            Group->SetCastShadow(I!=Foundry::Lamp);
            auto* Material=UMaterialInstanceDynamic::Create(Cube->GetMaterial(0),Group);
            const FLinearColor Tint=FLinearColor::FromSRGBColor(RGB(Foundry::Palette[I]));
            Material->SetVectorParameterValue(TEXT("Color"),Tint*(I==Foundry::Lamp ? 7.f : 1.f));
            Group->SetMaterial(0,Material);
            Group->AddInstances(Parts[I],false,false,false);
            Group->RegisterComponent();
        }
        Parent->SetVisibility(false,false);
        return true;
    }
};

struct FBodyBuilder
{
    struct FSurface
    {
        TArray<FVector> Positions,Normals;
        TArray<int32> Indices;
    };
    FSurface Surfaces[Foundry::Count];
    FSurface* Surface=nullptr;
    int32 Base=0;

    void Start(Foundry::Finish F)
    {
        Surface=&Surfaces[F];
        Base=Surface->Positions.Num();
    }

    void Add(Foundry::Point P)
    {
        Surface->Positions.Emplace(P.X,P.Y,P.Z);
    }

    void End()
    {
        constexpr int32 N=Foundry::Sides;
        auto& V=Surface->Positions;
        auto& Normals=Surface->Normals;
        auto& Faces=Surface->Indices;
        const int32 Last=V.Num()-N;
        for(int32 Row=Base;Row<=Last;Row+=N)
        {
            for(int32 K=0;K<N;++K)
            {
                const int32 A=Row+K, B=Row+(K+1)%N;
                const FVector Around=V[B]-V[Row+(K+N-1)%N];
                const FVector Up=V[Row==Last ? A : A+N]-V[Row==Base ? A : A-N];
                Normals.Add(FVector::CrossProduct(Around,Up).GetSafeNormal());
                if(Row!=Last)
                    Faces.Append({A,A+N,B,B,A+N,B+N});
            }
        }
        // Split normals around the end caps for hard edges.
        for(int32 Side : {0,1})
        {
            const int32 Offset=V.Num();
            for(int32 K=0;K<N;++K)
            {
                const FVector Position=V[(Side ? Last : Base)+K];
                V.Add(Position);
                Normals.Add(Side ? FVector::UpVector : -FVector::UpVector);
            }
            for(int32 K=1;K<N-1;++K)
                Faces.Append({Offset,Offset+K+Side,Offset+K+1-Side});
        }
    }

    bool Build(FBatch& Batch,Foundry::Finish Cloth)
    {
        if (!Batch.Cube || !Batch.Cube->GetMaterial(0)) return false;
        Foundry::Suit(*this,Cloth);
        auto* Body=NewObject<UProceduralMeshComponent>(Batch.Parent->GetOwner());
        Batch.Attach(Body);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetCanEverAffectNavigation(false);
        int32 Section=0;
        for(int32 I=0;I<Foundry::Count;++I)
        {
            const auto& Part=Surfaces[I];
            if(Part.Positions.IsEmpty()) continue;
            Body->CreateMeshSection_LinearColor(Section,Part.Positions,Part.Indices,
                Part.Normals,TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false);
            auto* Material=UMaterialInstanceDynamic::Create(Batch.Cube->GetMaterial(0),Body);
            Material->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(RGB(Foundry::Palette[I])));
            Body->SetMaterial(Section++,Material);
        }
        Body->RegisterComponent();
        Batch.Parent->SetVisibility(false,false);
        return true;
    }
};

bool DressSuit(UStaticMeshComponent* Mesh,bool bPatrol)
{
    FBatch Batch(Mesh);
    return FBodyBuilder().Build(Batch,bPatrol ? Foundry::Petrol : Foundry::Moss);
}

void DressBlock(UStaticMeshComponent* Mesh,FName Tag)
{
    FBatch Batch(Mesh);
    if (!Batch.Cube || !Batch.Cube->GetMaterial(0)) return;
    if (Tag==TEXT("Floor"))
    {
        const FVector Origin=Mesh->GetComponentLocation();
        Foundry::Hall(Batch,[&](int X,int Y,int Z,unsigned Color,int Lumens,int Radius,bool bShadows)
        {
            auto* Light=NewObject<UPointLightComponent>(Mesh->GetOwner());
            Batch.Attach(Light);
            Light->SetRelativeLocation((FVector(X,Y,Z)-Origin)/Mesh->GetComponentScale());
            Light->SetIntensityUnits(ELightUnits::Lumens);
            Light->SetIntensity(Lumens);
            Light->SetLightColor(FLinearColor::FromSRGBColor(RGB(Color)));
            Light->SetAttenuationRadius(Radius);
            Light->SetSourceRadius(24.f);
            Light->SetCastShadows(bShadows);
            Light->RegisterComponent();
        });
        Batch.Build(-Origin);
    }
    else if (Tag==TEXT("Bed"))
    {
        Foundry::Bunk(Batch);
        Batch.Build();
    }
    else if (Tag==TEXT("WeakWall_A") || Tag==TEXT("WeakWall_B"))
    {
        Foundry::Panel(Batch,Tag==TEXT("WeakWall_A") ? 1 : 2);
        Batch.Build(FVector(0,0,-90));
    }
    else if (Tag==TEXT("GrayFoxProxy"))
    {
        FBodyBuilder().Build(Batch,Foundry::Rust);
    }
    else if (Tag==TEXT("EscapeMarker"))
    {
        for (int S : {-1,1})
            Batch(Foundry::Visor,0,S*16,-88,9,44,1,0,0,-S*45);
        Batch.Build();
    }
    else if (Tag==TEXT("Divider") || Tag.ToString().Contains(TEXT("Boundary")))
        Mesh->SetVisibility(false,false);
}
}
