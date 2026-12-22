#include "MGFoundry.h"
#include "MGFloodedRules.h"
#include "MGTX55SurveyRules.h"
#include "BellHouseArt.h"
#include "B2DrainageArt.h"
#include "EncounterArt.h"
#include "ExteriorArt.h"
#include "CoastalLookdev.h"
#include "B1Lookdev.h"
#include "FirstActLookdev.h"
#include "SortingFloor.h"
#include "FreightGait.h"
#include "TideworksArt.h"
#include "FoundryPortrait.h"
#include "FoundryFieldPose.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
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

bool ValidHousing(UStaticMesh* Asset,FVector Extent)
{
    if(!Asset||Asset->GetStaticMaterials().Num()!=1)return false;
    const auto Bounds=Asset->GetBounds();
    return Bounds.Origin.Equals(FVector::ZeroVector,.25) && Bounds.BoxExtent.Equals(Extent,.25);
}

// Each group belongs to the gameplay actor. Destroying a panel removes its
// details too. The original mesh remains the only collision/trace target.
struct FBatch
{
    UStaticMeshComponent* Parent;
    UStaticMesh* Cube;
    TArray<FTransform> Parts[Foundry::Count];
    TArray<Industrial::Body> Bodies[Industrial::Count];
    void operator()(const Industrial::Body& Body){ Bodies[Body.Role].Add(Body); }
    bool bCoastalLookdev=false,bB1Lookdev=false;
    // World-anchored steel detail is opt-in for stationary environment batches.
    bool bStaticSteelDetail=false;
    FirstActLookdev::Sector Sector=FirstActLookdev::Sector::None;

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

    void BuildBodies(const FVector& Offset)
    {
        static const TCHAR* const Paths[]={
            TEXT("/Game/Foundry/shutter_fold_v1.shutter_fold_v1"),
            TEXT("/Game/Foundry/cover_baffle_v1.cover_baffle_v1"),
            TEXT("/Game/Foundry/freight_case_v1.freight_case_v1"),
            TEXT("/Game/Foundry/lamp_tray_v1.lamp_tray_v1")
        };
        static_assert(UE_ARRAY_COUNT(Paths)==Industrial::Count);
        UMaterialInterface* Skin=nullptr;
        bool bTriedSkin=false;
        for(int32 I=0;I<Industrial::Count;++I)
        {
            if(Bodies[I].IsEmpty())continue;
            if(!bTriedSkin){
                Skin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_ConsoleHousingV1.M_ConsoleHousingV1"));
                bTriedSkin=true;
            }
            const auto& Spec=Industrial::Models[I];
            auto* Asset=Skin?LoadObject<UStaticMesh>(nullptr,Paths[I]):nullptr;
            if(!ValidHousing(Asset,FVector(Spec.W,Spec.D,Spec.H)*.5)){
                // Queue the original body in its original finish group before
                // the stationary steel / ordinary material decision below.
                for(const auto& Body:Bodies[I])Body.Fallback(*this);
                continue;
            }
            TArray<FTransform> Instances;
            Instances.Reserve(Bodies[I].Num());
            for(const auto& Body:Bodies[I]){
                const auto Fit=Body.Fit();
                Instances.Emplace(FRotator(0,Fit.Yaw,0),FVector(Body.X,Body.Y,Body.Z),
                                  FVector(Fit.XScale,Fit.YScale,Fit.ZScale));
            }
            auto* Group=NewObject<UInstancedStaticMeshComponent>(Parent->GetOwner());
            Attach(Group);
            Group->SetRelativeLocation(Offset / Parent->GetComponentScale());
            Group->SetStaticMesh(Asset);
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetCanEverAffectNavigation(false);
            auto* Material=UMaterialInstanceDynamic::Create(Skin,Group);
            const auto Profile=B1Lookdev::Material(Spec.Tint);
            Material->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(RGB(Foundry::Palette[Spec.Tint])));
            Material->SetScalarParameterValue(TEXT("Roughness"),Profile.Roughness);
            Material->SetScalarParameterValue(TEXT("Metallic"),Profile.Metallic);
            Group->SetMaterial(0,Material);
            Group->AddInstances(Instances,false,false,false);
            Group->RegisterComponent();
        }
    }

    bool Build(FVector Offset=FVector::ZeroVector)
    {
        if (!Cube || !Cube->GetMaterial(0)) return false;
        BuildBodies(Offset);
        UMaterialInterface* Coastal=nullptr;
        if(bCoastalLookdev||bB1Lookdev||Sector!=FirstActLookdev::Sector::None)
            Coastal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_CoastalSurface.M_CoastalSurface"));
        UMaterialInterface* Concrete=Parts[Foundry::Stone].IsEmpty()?nullptr:LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_ConcreteDetailV1.M_ConcreteDetailV1"));
        UMaterialInterface* Steel=bStaticSteelDetail&&Coastal&&!Parts[Foundry::Iron].IsEmpty()?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_SteelDetailV1.M_SteelDetailV1")):nullptr;
        for (int32 I=0; I<Foundry::Count; ++I)
        {
            if (Parts[I].IsEmpty()) continue;
            auto* Group=NewObject<UInstancedStaticMeshComponent>(Parent->GetOwner());
            Attach(Group);
            Group->SetRelativeLocation(Offset / Parent->GetComponentScale());
            Group->SetStaticMesh(Cube);
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetCanEverAffectNavigation(false);
            Group->SetCastShadow(I!=Foundry::Lamp&&I!=Foundry::Water);
            const bool bConcrete=I==Foundry::Stone&&Concrete;
            const bool bSteel=I==Foundry::Iron&&Steel;
            auto* Material=UMaterialInstanceDynamic::Create(bConcrete?Concrete:bSteel?Steel:Coastal?Coastal:Cube->GetMaterial(0),Group);
            const FLinearColor Tint=FLinearColor::FromSRGBColor(RGB(Foundry::Palette[I]));
            Material->SetVectorParameterValue(TEXT("Color"),Tint*((Coastal||bConcrete)?1.f:I==Foundry::Lamp?7.f:1.f));
            if(Coastal||bConcrete){
                const auto Finish=static_cast<Foundry::Finish>(I);
                const auto S=Sector!=FirstActLookdev::Sector::None?FirstActLookdev::Material(Sector,Finish):
                    (bB1Lookdev||!Coastal)?B1Lookdev::Material(Finish):CoastalLookdev::Material(Finish);
                Material->SetScalarParameterValue(TEXT("Roughness"),S.Roughness);
                Material->SetScalarParameterValue(TEXT("Metallic"),S.Metallic);
                Material->SetScalarParameterValue(TEXT("Variation"),S.Variation);
                Material->SetScalarParameterValue(TEXT("Flow"),S.Flow);
                Material->SetScalarParameterValue(TEXT("Emission"),S.Emission);
            }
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
    FSurface Surfaces[Foundry::RegionCount][Foundry::Count];
    Foundry::BodyRegion Current=Foundry::BaseBody;
    void Region(Foundry::BodyRegion Value) { Current=Value; }
    FSurface* Surface=nullptr;
    UMaterialInterface* Painted=nullptr;
    UMaterialInterface* PortraitMaterial=nullptr;
    UMaterialInterface* TextileMaterial=nullptr;
    int32 Base=0;

    void Start(Foundry::Finish F)
    {
        Surface=&Surfaces[Current][F];
        Base=Surface->Positions.Num();
    }

    void Add(Foundry::Point P)
    {
        Surface->Positions.Emplace(P.X,P.Y,P.Z);
    }

    void BeginIndexed(Foundry::Finish F) { Start(F); }

    void Triangle(int32 A,int32 B,int32 C)
    {
        Surface->Indices.Append({Base+A,Base+C,Base+B});
    }

    void EndIndexed()
    {
        const auto& V=Surface->Positions;
        auto& Normals=Surface->Normals;
        const auto& Indices=Surface->Indices;
        Normals.SetNumZeroed(V.Num());
        for(int32 I=Indices.Num()-3;I>=0 && Indices[I]>=Base;I-=3)
        {
            const int32 A=Indices[I],B=Indices[I+2],C=Indices[I+1];
            const FVector N=FVector::CrossProduct(V[B]-V[A],V[C]-V[A]);
            Normals[A]+=N;
            Normals[B]+=N;
            Normals[C]+=N;
        }
        for(int32 I=Base;I<V.Num();++I) Normals[I]=Normals[I].GetSafeNormal();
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

    // The lead and the rescue subject each have an independent optional
    // head. Never substitute a prisoner, guard or preview face by role tint.
    bool TryRoleHead(FBatch& Batch,USceneComponent* Chest,Foundry::Portrait::Role Identity)
    {
        using Foundry::Portrait::Role;
        const TCHAR* Package=Identity==Role::FieldLead?TEXT("/Game/Foundry/Heads/SM_FieldLeadV1"):
            Identity==Role::RescueLead?TEXT("/Game/Foundry/Heads/SM_RescueLeadV1"):nullptr;
        if(!Package || !FPackageName::DoesPackageExist(Package))return false;
        const FString ObjectPath=FString(Package)+TEXT(".")+FPackageName::GetShortName(FString(Package));
        auto* Asset=LoadObject<UStaticMesh>(nullptr,*ObjectPath);
        if(!Asset || Asset->GetStaticMaterials().IsEmpty())return false;
        for(const auto& Slot:Asset->GetStaticMaterials())
            if(!Slot.MaterialInterface)return false;
        const FBox Box=Asset->GetBoundingBox();
        if(!Box.IsValid || !Foundry::Portrait::Fits(
            {Box.Min.X,Box.Min.Y,Box.Min.Z},{Box.Max.X,Box.Max.Y,Box.Max.Z}))return false;
        auto* Head=NewObject<UStaticMeshComponent>(Batch.Parent->GetOwner());
        Head->SetMobility(EComponentMobility::Movable);
        Head->SetupAttachment(Chest);
        Head->SetRelativeLocation(FVector(5.,0.,53.));
        Head->SetStaticMesh(Asset);
        Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Head->SetCanEverAffectNavigation(false);
        Head->ComponentTags.Add(TEXT("FoundryBody"));
        Head->ComponentTags.Add(TEXT("FoundryHead"));
        Batch.Parent->GetOwner()->AddInstanceComponent(Head);
        Head->RegisterComponent();
        return true;
    }

    bool Build(FBatch& Batch,Foundry::Finish Cloth,bool bSeized=false,bool Moving=false,Foundry::Workwear Wear=Foundry::Workwear::Standard,bool Player=false,
               Foundry::Portrait::Role Identity=Foundry::Portrait::Role::Background)
    {
        if (!Batch.Cube || !Batch.Cube->GetMaterial(0)) return false;
        if (FPackageName::DoesPackageExist(TEXT("/Game/Foundry/M_FieldSurface")))
            Painted=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_FieldSurface.M_FieldSurface"));
        if(Painted && Foundry::Portrait::UseStudy(Identity,Cloth) && Wear!=Foundry::Workwear::Hanger &&
           FPackageName::DoesPackageExist(TEXT("/Game/Foundry/M_FieldPortraitV1")))
            PortraitMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_FieldPortraitV1.M_FieldPortraitV1"));
        if(Painted && FPackageName::DoesPackageExist(TEXT("/Game/Foundry/M_FieldTextileV1")))
            TextileMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_FieldTextileV1.M_FieldTextileV1"));
        Foundry::Suit(*this,Cloth,bSeized,Moving,Wear,Player,TextileMaterial!=nullptr||PortraitMaterial!=nullptr,PortraitMaterial!=nullptr);
        // Build the replacement only on wardrobe transitions. Keep source
        // collision and unrelated attachments intact.
        TArray<USceneComponent*> Old;
        Batch.Parent->GetChildrenComponents(true,Old);
        for (int32 I=Old.Num()-1; I>=0; --I)
            if (Old[I]->ComponentHasTag(TEXT("FoundryBody"))) Old[I]->DestroyComponent();
        if(Moving){
            const int EndRegion=Player?Foundry::RegionCount:Foundry::ForearmL;
            for(int I=Foundry::BootL;I<EndRegion;++I){
                auto* Part=CreateRegion(Batch,static_cast<Foundry::BodyRegion>(I),nullptr);
                Part->ComponentTags.Add(FName(TEXT("FreightLimb"),I));
            }
        }else if(Wear!=Foundry::Workwear::Hanger)CreateRegion(Batch,Foundry::BaseBody,nullptr);
        USceneComponent* Chest=CreateRegion(Batch,Foundry::Torso,nullptr);
        if (Player || Cloth!=Foundry::Petrol)
        {
            if(Cloth==Foundry::Petrol || !TryRoleHead(Batch,Chest,Identity))
                CreateRegion(Batch,Foundry::Head,Chest);
        }
        Batch.Parent->SetVisibility(false,false);
        return true;
    }

    USceneComponent* CreateRegion(FBatch& Batch,Foundry::BodyRegion RegionId,USceneComponent* Chest)
    {
        auto* Body=NewObject<UProceduralMeshComponent>(Batch.Parent->GetOwner());
        const FVector Pivot=Chest ? FVector(5,0,53) : FVector::ZeroVector;
        if (Chest)
        {
            Body->SetMobility(EComponentMobility::Movable);
            Body->SetupAttachment(Chest);
            Body->SetRelativeLocation(Pivot);
            Batch.Parent->GetOwner()->AddInstanceComponent(Body);
        }
        else Batch.Attach(Body);
        Body->ComponentTags.Add(TEXT("FoundryBody"));
        if (RegionId==Foundry::Torso) Body->ComponentTags.Add(TEXT("FoundryChest"));
        if (RegionId==Foundry::Head) Body->ComponentTags.Add(TEXT("FoundryHead"));
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetCanEverAffectNavigation(false);
        int32 Section=0;
        for(int32 I=0;I<Foundry::Count;++I)
        {
            auto& Part=Surfaces[RegionId][I];
            if(Part.Positions.IsEmpty()) continue;
            const auto Finish=static_cast<Foundry::Finish>(I);
            const auto Map=Foundry::Portrait::TextureFor(RegionId,Finish);
            auto* Layer=Map==Foundry::Portrait::Face?PortraitMaterial:
                        Map==Foundry::Portrait::Fabric?TextileMaterial:nullptr;
            TArray<FLinearColor> Paint;
            TArray<FVector2D> UV;
            if (Painted) Paint.Reserve(Part.Positions.Num());
            if (Layer) UV.Reserve(Part.Positions.Num());
            for (FVector& Position : Part.Positions)
            {
                if (Painted)
                {
                    const Foundry::Point P{Position.X,Position.Y,Position.Z};
                    Foundry::Swatch Swatch;
                    if(Layer)
                    {
                        const auto Value=Foundry::Portrait::Surface(RegionId,Finish,P);
                        UV.Emplace(Value.U,Value.V);
                        Swatch=Value.Tint;
                    }
                    else Swatch=Foundry::Paint(Finish,P);
                    Paint.Emplace(float(Swatch.R),float(Swatch.G),float(Swatch.B),float(Swatch.Roughness));
                }
                if (Chest) Position-=Pivot;
            }
            if(Layer && Map==Foundry::Portrait::Face)
            {
                // Split only the wrap seam, after averaging normals. A face
                // crossing the rear meridian must never sample the nose.
                TMap<int32,int32> Duplicates;
                for(int32 K=0;K<Part.Indices.Num();K+=3)
                {
                    const double A=UV[Part.Indices[K]].X;
                    const double B=UV[Part.Indices[K+1]].X;
                    const double C=UV[Part.Indices[K+2]].X;
                    if(FMath::Max3(A,B,C)-FMath::Min3(A,B,C)<=.5)continue;
                    for(int32 J=0;J<3;++J)
                    {
                        int32& Old=Part.Indices[K+J];
                        const auto Coord=UV[Old];
                        if(Coord.X<=.5)continue;
                        if(const int32* Existing=Duplicates.Find(Old)){Old=*Existing;continue;}
                        const FVector Position=Part.Positions[Old],Normal=Part.Normals[Old];
                        const FLinearColor Color=Paint[Old];
                        const int32 NewIndex=Part.Positions.Add(Position);
                        Part.Normals.Add(Normal);
                        UV.Emplace(1.-Coord.X,Coord.Y);
                        Paint.Add(Color);
                        Duplicates.Add(Old,NewIndex);
                        Old=NewIndex;
                    }
                }
            }
            Body->CreateMeshSection_LinearColor(Section,Part.Positions,Part.Indices,
                Part.Normals,UV,Paint,TArray<FProcMeshTangent>(),false,false);
            if (Painted)
            {
                Body->SetMaterial(Section++,Layer?Layer:Painted);
                continue;
            }
            auto* Material=UMaterialInstanceDynamic::Create(Batch.Cube->GetMaterial(0),Body);
            Material->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(RGB(Foundry::Palette[I])));
            Body->SetMaterial(Section++,Material);
        }
        Body->RegisterComponent();
        return Body;
    }
};

bool DressSuit(UStaticMeshComponent* Mesh,bool bPatrol,bool bSeized)
{
    FBatch Batch(Mesh);
    return FBodyBuilder().Build(Batch,bPatrol ? Foundry::Petrol : Foundry::Moss,bSeized);
}

bool DressPlayer(UStaticMeshComponent* Mesh,bool bPatrol,bool bMaintenance,bool bSeized)
{
    // FBatch cancels the attachment scale on construction. Always start in
    // centimetres, including when a checkpoint restores kit during prone.
    Mesh->SetRelativeScale3D(FVector::OneVector);
    FBatch Batch(Mesh);
    const auto Cloth=bMaintenance?Foundry::Navy:bPatrol?Foundry::Petrol:Foundry::Moss;
    return FBodyBuilder().Build(Batch,Cloth,bMaintenance||bSeized,true,Foundry::Workwear::Standard,true,
                                Foundry::Portrait::Role::FieldLead);
}
void PosePlayer(UStaticMeshComponent* Mesh,const FieldGait::Pose& Frame)
{
    auto Turn=[](const FieldGait::Rotation& Q){return FQuat(Q.V.X,Q.V.Y,Q.V.Z,Q.W);};
    for(USceneComponent* Part:Mesh->GetAttachChildren()){
        if(!Part || !Part->ComponentHasTag(TEXT("FoundryBody")))continue;
        int Region=Foundry::Torso;
        if(Part->ComponentHasTag(TEXT("FoundryChest"))){
            for(USceneComponent* Child:Part->GetAttachChildren())
                if(Child && Child->ComponentHasTag(TEXT("FoundryHead")))
                    Child->SetRelativeRotation(Turn(Frame.Parts[Foundry::Head].Turn));
        }else{
            for(Region=Foundry::BootL;Region<Foundry::RegionCount;++Region)
                if(Part->ComponentHasTag(FName(TEXT("FreightLimb"),Region)))break;
            if(Region==Foundry::RegionCount)continue;
        }
        const auto& Joint=Frame.Parts[Region];
        const auto& P=Joint.Offset;
        Part->SetRelativeLocationAndRotation(FVector(P.X,P.Y,P.Z),Turn(Joint.Turn));
    }
}
bool DressRunner(UStaticMeshComponent* Mesh,bool Relief)
{
    FBatch Batch(Mesh);
    return FBodyBuilder().Build(Batch,Foundry::Petrol,false,true,
        Relief?Foundry::Workwear::Relief:Foundry::Workwear::Standard);
}
bool DressBoss(UStaticMeshComponent* Mesh,bool Mobile)
{
    // Provisional original character distinction, not a final likeness.
    // Existing collision and performance attachments stay authoritative.
    FBatch Batch(Mesh);
    return FBodyBuilder().Build(Batch,Mobile?Foundry::Olive:Foundry::Navy,false,true,
        Mobile?Foundry::Workwear::Relief:Foundry::Workwear::Standard,false,
                                Foundry::Portrait::Role::OtherLead);
}
bool DressHanger(UStaticMeshComponent* Mesh)
{
    FBatch Batch(Mesh);
    return FBodyBuilder().Build(Batch,Foundry::Petrol,false,false,Foundry::Workwear::Hanger);
}
void Stride(UStaticMeshComponent* Mesh,const Freight::Gait& Gait)
{
    const auto Left=Gait.Sample(-1),Right=Gait.Sample(1);
    // Limb offsets are in centimetres. Patrol cylinders keep their original
    // non-uniform collision scale, while procedural limbs use world scale.
    const FVector Scale=Mesh->GetComponentScale();
    for(USceneComponent* Part:Mesh->GetAttachChildren()){
        if(Part->ComponentHasTag(TEXT("FoundryChest"))){
            Part->SetRelativeLocation(FVector(0,0,-Gait.Dip())/Scale);
            continue;
        }
        for(int I=Foundry::BootL;I<Foundry::ForearmL;++I){
            if(!Part->ComponentHasTag(FName(TEXT("FreightLimb"),I)))continue;
            const bool R=(I-Foundry::BootL)%2!=0;
            const auto& Leg=R?Right:Left;
            FVector Pivot,Goal;
            double Angle=0;
            if(I<=Foundry::BootR){
                Pivot=FVector(0,0,-79);
                Goal=FVector(Leg.Knee+35*FMath::Sin(FMath::DegreesToRadians(Leg.ShinAngle)),0,Leg.Ankle);
            }else if(I<=Foundry::CalfR){
                Pivot=FVector(0,0,-44);Goal=FVector(Leg.Knee,0,Leg.Shin);Angle=Leg.ShinAngle;
            }else if(I<=Foundry::ThighR){
                Pivot=FVector(0,0,-9);Goal=FVector(0,0,Leg.Hip);Angle=Leg.ThighAngle;
            }else{
                Pivot=FVector(3,0,42);Goal=Pivot-FVector(0,0,Gait.Dip());Angle=Leg.ArmAngle;
            }
            const FRotator Rotation(Angle,0,0);
            Part->SetRelativeLocationAndRotation((Goal-Rotation.RotateVector(Pivot))/Scale,Rotation);
            break;
        }
    }
}
void Pose(UStaticMeshComponent* Mesh,float Lean,float Bow,float HeadYaw)
{
    if (!Mesh) return;
    for (USceneComponent* Part : Mesh->GetAttachChildren())
    {
        if (!Part || !Part->ComponentHasTag(TEXT("FoundryChest"))) continue;
        Part->SetRelativeRotation(FRotator(-Lean,0,0));
        for (USceneComponent* Child : Part->GetAttachChildren())
            if (Child && Child->ComponentHasTag(TEXT("FoundryHead")))
                Child->SetRelativeRotation(FRotator(-Bow,HeadYaw,0));
    }
}

// Two source-authored, centred housings are preferred as a pair. The
// parent remains the original interaction / collision / trace authority.
static void AddConsoleHousing(FBatch& Batch,UStaticMesh* Asset,UMaterialInterface* Base,
                              Foundry::Finish Finish,double Z,float Roughness,float Metallic)
{
    auto* Part=NewObject<UStaticMeshComponent>(Batch.Parent->GetOwner());
    Batch.Attach(Part);
    Part->SetRelativeLocation(FVector(0,0,Z)/Batch.Parent->GetComponentScale());
    Part->SetStaticMesh(Asset);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCastShadow(true);
    auto* Mat=UMaterialInstanceDynamic::Create(Base,Part);
    Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(RGB(Foundry::Palette[Finish])));
    Mat->SetScalarParameterValue(TEXT("Roughness"),Roughness);
    Mat->SetScalarParameterValue(TEXT("Metallic"),Metallic);
    Part->SetMaterial(0,Mat);
    Part->RegisterComponent();
}

void DressConsole(UStaticMeshComponent* Mesh,int Bars,bool Used)
{
    if(!Mesh)return;
    FBatch Batch(Mesh);
    auto* Pedestal=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Foundry/console_pedestal_v1.console_pedestal_v1"));
    auto* Head=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Foundry/console_head_v1.console_head_v1"));
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_ConsoleHousingV1.M_ConsoleHousingV1"));
    if(Finish&&ValidHousing(Pedestal,FVector(25,25,62))&&ValidHousing(Head,FVector(26.5,26.5,32.5)))
    {
        Foundry::ConsoleIndicators(Batch,Bars,Used);
        if(!Batch.Build())return;
        AddConsoleHousing(Batch,Pedestal,Finish,Foundry::Black,0,.66f,.24f);
        AddConsoleHousing(Batch,Head,Finish,Foundry::Iron,19,.55f,.42f);
        return;
    }
    // Missing or invalid mesh/material: reproduce the former body and cues.
    Foundry::Console<FBatch&>(Batch,Bars,Used);
    Batch.Build();
}

void SetUnitPanel(UStaticMeshComponent* Mesh,bool bOpen)
{
    if(!Mesh)return;
    for(USceneComponent* Part:Mesh->GetAttachChildren())
        if(Part&&Part->ComponentHasTag(TEXT("UnitPlate")))
            Part->SetRelativeLocation(FVector(47,0,EncounterArt::PlateZ(bOpen))/Mesh->GetComponentScale());
}

void DressBlock(UStaticMeshComponent* Mesh,FName Tag)
{
    FBatch Batch(Mesh);
    if (!Batch.Cube || !Batch.Cube->GetMaterial(0)) return;
    if(Tag==TEXT("FloodedSurface")){
        // Same footprint as the non-colliding wet proxy. The original deck owns
        // traversal and traces; instanced paint is visual only.
        const FVector Size=Mesh->GetComponentScale()*100.;
        const int W=FMath::RoundToInt(Size.X),D=FMath::RoundToInt(Size.Y);
        Batch(Foundry::Petrol,0,0,0,W,D,4);
        for(const auto M:Flooded::CrossingMarks(W,D))
            Batch(M.DryEdge?Foundry::Chalk:Foundry::Amber,M.X,M.Y,2.5,M.W,M.D,1);
        // Narrow seam bands suggest submerged service-deck panels, not a route.
        for(int X=-W/2+100;X<W/2;X+=200)
            Batch(Foundry::Navy,X,0,2.1,3,D-12,.2);
        Batch.Build();
    }else if(Tag==TEXT("TX55Reveal")){
        // Grouped original art, using the established Foundry palette and
        // non-colliding instances. Island and stations own all gameplay traces.
        for(const auto P:TX55::RevealParts){
            const auto F=P.Surface==TX55::Finish::Dark?Foundry::Black:
                P.Surface==TX55::Finish::Steel?Foundry::Iron:
                P.Surface==TX55::Finish::Panel?Foundry::Zinc:Foundry::Amber;
            Batch(F,P.X,P.Y,P.Z,P.W,P.D,P.H);
        }
        Batch.Build();
    }else if(Tag==TEXT("B2PumpIsland")){
        B2WorksArt::Pumps(Batch);
        Batch.Build();
    }else if(Tag==TEXT("B2BasementDeck")){
        B2WorksArt::LowerDeck(Batch);
        Batch.Build(-Mesh->GetComponentLocation());
    }else if(Tag==TEXT("B2DrainDeck")||Tag==TEXT("B2RoofDeck")){
        B2WorksArt::Deck(Batch,Tag==TEXT("B2RoofDeck"));
        Batch.Build(-Mesh->GetComponentLocation());
    }else if(Tag==TEXT("SurveyFrame")){
        EncounterArt::SurveyFrame(Batch);
        Batch.Build();
    }else if(Tag==TEXT("SecurityUnit")){
        EncounterArt::Unit(Batch);
        if(!Batch.Build())return;
        auto* Plate=NewObject<UStaticMeshComponent>(Mesh->GetOwner());
        Batch.Attach(Plate);
        Plate->SetStaticMesh(Batch.Cube);
        Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Plate->SetCanEverAffectNavigation(false);
        Plate->SetRelativeScale3D(FVector(.06,.58,.48)/Mesh->GetComponentScale());
        Plate->ComponentTags.Add(TEXT("UnitPlate"));
        auto* Material=UMaterialInstanceDynamic::Create(Batch.Cube->GetMaterial(0),Plate);
        Material->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(RGB(Foundry::Palette[Foundry::Zinc])));
        Plate->SetMaterial(0,Material);
        Plate->RegisterComponent();
        SetUnitPanel(Mesh,false);
    }else if(Tag==TEXT("ProtectedContact")){
        FBodyBuilder().Build(Batch,Foundry::Denim);
        Pose(Mesh,15.f,11.f);
    }else if(Tag==TEXT("DetentionOpponent")||Tag==TEXT("PassageOpponent")){
        DressBoss(Mesh,Tag==TEXT("DetentionOpponent"));
    }else if(Tag==TEXT("B2Machine")){
        B2WorksArt::Machine(Batch);
        Batch.Build();
    }else if(Tag==TEXT("B2Blade")){
        B2WorksArt::Blade(Batch);
        Batch.Build();
    }else if(Tag==TEXT("ExteriorFloor")){
        Batch.bCoastalLookdev=true;
        ExteriorArt::Dress(Batch);
        Batch.Build(-Mesh->GetComponentLocation());
    }else if(Tag==TEXT("ExteriorStructure")||Tag==TEXT("ExteriorWater")||Tag==TEXT("TruckRoof")||
             Tag==TEXT("TruckCab")||Tag==TEXT("TruckWheel")||Tag==TEXT("TruckTrim")){
        Mesh->SetVisibility(false,false);
    }else if(Tag==TEXT("OpeningFloor")){
        Batch.bB1Lookdev=true;
        Batch.bStaticSteelDetail=true;
        BellArt::Interior(Batch);
        Batch.Build(-Mesh->GetComponentLocation());
    }else if(Tag==TEXT("LiftPlatform")){
        Batch.bB1Lookdev=true;
        BellArt::CarDeck(Batch);
        Batch.Build();
    }else if(Tag==TEXT("ServiceShutter")){
        Batch.bB1Lookdev=true;
        const FVector Size=Mesh->GetComponentScale()*100.;
        BellArt::Shutter(Batch,Size.X,Size.Y,Size.Z);
        Batch.Build();
    }else if(Tag==TEXT("VentFloor")||Tag==TEXT("VentStructure")||Tag==TEXT("VentDuct")||Tag==TEXT("VentExtractor")||Tag==TEXT("VentThreshold")){
        // Same mesh and dimensions; only the surface changes.
        const auto Finish=Tag==TEXT("VentFloor")?Foundry::Stone:
            Tag==TEXT("VentStructure")?Foundry::Petrol:Tag==TEXT("VentThreshold")?Foundry::Amber:Foundry::Zinc;
        UMaterialInterface* Base=Finish==Foundry::Stone?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_ConcreteDetailV1.M_ConcreteDetailV1")):nullptr;
        if(!Base)Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_CoastalSurface.M_CoastalSurface"));
        if(Base){
            auto* M=UMaterialInstanceDynamic::Create(Base,Mesh);
            const auto S=B1Lookdev::Material(Finish);
            M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(RGB(Foundry::Palette[Finish])));
            M->SetScalarParameterValue(TEXT("Roughness"),S.Roughness);M->SetScalarParameterValue(TEXT("Metallic"),S.Metallic);
            M->SetScalarParameterValue(TEXT("Variation"),S.Variation);M->SetScalarParameterValue(TEXT("Flow"),0.f);
            M->SetScalarParameterValue(TEXT("Emission"),0.f);Mesh->SetMaterial(0,M);
        }
    }else if(Tag==TEXT("OpeningStructure")||Tag==TEXT("ServiceWall")||Tag==TEXT("LoftWall")||
             Tag==TEXT("ServiceTread")||Tag==TEXT("LoftFloor")||Tag==TEXT("ReturnFloor")){
        // The opening floor owns the matching instanced visuals.
        Mesh->SetVisibility(false,false);
    }
    else if (Tag==TEXT("Floor") || Tag==TEXT("AnnexFloor") || Tag==TEXT("LinkFloor") || Tag==TEXT("SortFloor"))
    {
        const FVector Origin=Mesh->GetComponentLocation();
        Batch.bStaticSteelDetail=Tag!=TEXT("SortFloor");
        Batch.Sector=Tag==TEXT("Floor")?FirstActLookdev::Sector::Prison:
            Tag==TEXT("AnnexFloor")||Tag==TEXT("LinkFloor")?FirstActLookdev::Sector::Tideworks:FirstActLookdev::Sector::None;
        auto AddLight=[&](int X,int Y,int Z,unsigned Color,int Lumens,int Radius,bool bShadows)
        {
            auto* Light=NewObject<UPointLightComponent>(Mesh->GetOwner());
            Batch.Attach(Light);
            Light->SetRelativeLocation((FVector(X,Y,Z)-Origin)/Mesh->GetComponentScale());
            Light->SetIntensityUnits(ELightUnits::Lumens);
            const auto T=FirstActLookdev::Tune(Batch.Sector,Lumens,Radius,bShadows);
            Light->SetIntensity(T.Power);
            Light->SetLightColor(FLinearColor::FromSRGBColor(RGB(Color)));
            Light->SetAttenuationRadius(T.Radius);
            Light->SetSourceRadius(T.SourceRadius);
            // Broaden the specular footprint under prison fixtures while
            // retaining the authored reach, brightness and shadow budget.
            if(Batch.Sector==FirstActLookdev::Sector::Prison)
                Light->SetSoftSourceRadius(.65f*T.SourceRadius);
            Light->SetCastShadows(T.Shadow);
            Light->RegisterComponent();
        };
        if (Tag==TEXT("Floor")){
            Foundry::Hall(Batch,AddLight);
            Foundry::RescueFixtures(Batch,AddLight);
        }
        else if(Tag==TEXT("SortFloor")) Sorting::Art(Batch,AddLight);
        else Foundry::Annex(Batch,AddLight,Tag==TEXT("LinkFloor"));
        Batch.Build(-Origin);
    }
    else if(Tag==TEXT("Annex3Floor")||Tag==TEXT("Annex3Structure")||Tag==TEXT("Annex3Gate")||Tag==TEXT("WeakWall_Annex")){
        // Preserve the actual visible collision mesh and existing door actors.
        // Surface only, never replace a cover silhouette or a gate lifetime.
        const auto Finish=Tag==TEXT("Annex3Floor")?Foundry::Stone:
            Tag==TEXT("Annex3Structure")?(Mesh->GetComponentScale().Z>=3.8?Foundry::Petrol:Foundry::Iron):
            Tag==TEXT("WeakWall_Annex")?Foundry::Zinc:Foundry::Iron;
        UMaterialInterface* Base=Finish==Foundry::Stone?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_ConcreteDetailV1.M_ConcreteDetailV1")):nullptr;
        if(!Base&&Tag==TEXT("Annex3Structure")&&Finish==Foundry::Iron)
            Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_SteelDetailV1.M_SteelDetailV1"));
        if(!Base)Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foundry/M_CoastalSurface.M_CoastalSurface"));
        if(Base){
            auto* M=UMaterialInstanceDynamic::Create(Base,Mesh);
            const auto S=FirstActLookdev::Material(FirstActLookdev::Sector::Security,Finish);
            M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(RGB(Foundry::Palette[Finish])));
            M->SetScalarParameterValue(TEXT("Roughness"),S.Roughness);M->SetScalarParameterValue(TEXT("Metallic"),S.Metallic);
            M->SetScalarParameterValue(TEXT("Variation"),S.Variation);M->SetScalarParameterValue(TEXT("Flow"),0.f);
            M->SetScalarParameterValue(TEXT("Emission"),0.f);Mesh->SetMaterial(0,M);
        }
    }
    else if (Tag==TEXT("UniformLocker"))
    {
        Batch(Foundry::Iron,0,0,0,110,180,196);
        for(int S:{-1,1}){
            Batch(Foundry::Zinc,S*28,92,4,51,5,170);
            Batch(Foundry::Black,S*14,96,10,5,4,24);
        }
        Batch(Foundry::Black,0,94,62,84,8,28);
        Batch(Foundry::Linen,0,101,82,45,2,7);
        Batch.Build();
    }
    else if (Tag==TEXT("UniformKit"))
    {
        Batch(Foundry::Navy,0,0,0,76,9,24);
        Batch(Foundry::Linen,0,6,0,30,2,8);
        Batch.Build();
    }
    else if (Tag==TEXT("AnnexBlock"))
        Mesh->SetVisibility(false,false);
    else if (Tag==TEXT("IssueGrille"))
    {
        Sorting::GrilleArt(Batch);
        Batch.Build();
    }
    else if (Tag==TEXT("Shutter"))
    {
        Batch.Sector=FirstActLookdev::Sector::Tideworks;
        Batch(Foundry::Iron,0,0,0,48,280,380);
        for(int Z=-175;Z<190;Z+=25)
            Batch(Foundry::Zinc,0,0,Z,51,278,6);
        for(int S : {-1,1})
            Batch(Foundry::Amber,0,S*130,0,52,15,380);
        Batch.Build();
    }
    else if (Tag==TEXT("Bed"))
    {
        Batch.Sector=FirstActLookdev::Sector::Prison;
        Foundry::Bunk(Batch);
        Batch.Build();
    }
    else if (Tag==TEXT("WeakWall_A") || Tag==TEXT("WeakWall_B"))
    {
        Batch.Sector=FirstActLookdev::Sector::Prison;
        Foundry::Panel(Batch,Tag==TEXT("WeakWall_A") ? 1 : 2);
        Batch.Build(FVector(0,0,-90));
    }
    else if (Tag==TEXT("GrayFoxProxy"))
    {
        FBodyBuilder().Build(Batch,Foundry::Denim,false,false,Foundry::Workwear::Standard,false,
                             Foundry::Portrait::Role::RescueLead);
        Pose(Mesh,16.f,12.f);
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
