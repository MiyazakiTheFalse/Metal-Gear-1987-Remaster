#include "MGProceduralInstances.h"
#include "MGInstanceBatchRules.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace MGProceduralInstances
{
bool Enabled()
{
    return !FParse::Param(FCommandLine::Get(), TEXT("MGNoFixedInstancing"));
}

UInstancedStaticMeshComponent* CreateVisualGroup(AActor* Owner, int32 Count, bool bFixed)
{
    if (!IsValid(Owner) || Count <= 0) return nullptr;
    if (MGInstanceBatchRules::Hierarchy(Count, bFixed, Enabled()))
        return NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner);
    return NewObject<UInstancedStaticMeshComponent>(Owner);
}

namespace
{
struct FRenderBatch
{
    FIntVector Cell = FIntVector(0,0,0);
    UStaticMesh* Mesh = nullptr;
    UMaterialInterface* Material = nullptr;
    bool bCastShadow = false;
    TArray<UStaticMeshComponent*> Sources;

    bool Matches(const FIntVector& Other, UStaticMesh* Shape, UMaterialInterface* Surface, bool Shadows) const
    {
        return Cell == Other && Mesh == Shape && Material == Surface && bCastShadow == Shadows;
    }
};

bool GetCell(const FVector& At, FIntVector& Cell)
{
    int X=0, Y=0, Z=0;
    if (!MGInstanceBatchRules::TryCell(At.X, X) ||
        !MGInstanceBatchRules::TryCell(At.Y, Y) ||
        !MGInstanceBatchRules::TryCell(At.Z, Z)) return false;
    Cell = FIntVector(X,Y,Z);
    return true;
}

FVector OriginOf(const FIntVector& Cell)
{
    return FVector(double(Cell.X),double(Cell.Y),double(Cell.Z))*MGInstanceBatchRules::CellSizeCm;
}
}

void BuildFixedVisuals(AActor* Owner, TArray<TWeakObjectPtr<UStaticMeshComponent>>& Pending)
{
    const int32 Candidates = Pending.Num();
    if (!Enabled() || !IsValid(Owner))
    {
        Pending.Reset();
        UE_LOG(LogTemp, Display, TEXT("MG_INSTANCING_FIXED disabled candidates=%d"), Candidates);
        return;
    }

    TArray<FRenderBatch> Batches;
    TSet<UStaticMeshComponent*> Seen;
    for (const auto& WeakSource : Pending)
    {
        UStaticMeshComponent* Source = WeakSource.Get();
        if (!IsValid(Source) || Seen.Contains(Source)) continue;
        Seen.Add(Source);
        // Only undressed, visible, one-slot pieces opted in by the procedural
        // builder. All custom material/attachment configurations stay local.
        if (!Source->IsVisible() || !Source->GetAttachChildren().IsEmpty() ||
            Source->GetNumMaterials()!=1) continue;
        UStaticMesh* Mesh = Source->GetStaticMesh();
        UMaterialInterface* Material = Source->GetMaterial(0);
        if (!Mesh || !Material || Material != Mesh->GetMaterial(0)) continue;
        const FTransform Transform = Source->GetComponentTransform();
        FIntVector Cell;
        if (Transform.ContainsNaN() || Transform.GetScale3D().GetMin()<=SMALL_NUMBER ||
            !GetCell(Transform.GetLocation(), Cell)) continue;
        const bool Shadows = Source->CastShadow;
        auto* Batch = Batches.FindByPredicate([&](const FRenderBatch& Item){
            return Item.Matches(Cell,Mesh,Material,Shadows);
        });
        if (!Batch)
        {
            FRenderBatch& New = Batches.AddDefaulted_GetRef();
            New.Cell=Cell; New.Mesh=Mesh; New.Material=Material; New.bCastShadow=Shadows;
            Batch=&New;
        }
        Batch->Sources.Add(Source);
    }

    int32 Batched=0, Groups=0, Hierarchical=0;
    int32 Singletons=0, MaterialFallback=0, RegistrationFallback=0, TransformFallback=0;
    for (auto& Batch : Batches)
    {
        const int32 Count=Batch.Sources.Num();
        if (!MGInstanceBatchRules::Share(Count))
        {
            Singletons+=Count;
            continue;
        }
        if (!Batch.Material->CheckMaterialUsage_Concurrent(MATUSAGE_InstancedStaticMeshes))
        {
            MaterialFallback+=Count;
            continue;
        }
        auto* Group = CreateVisualGroup(Owner, Count, true);
        if (!Group)
        {
            RegistrationFallback+=Count;
            continue;
        }
        // An unattached component is fixed in world coordinates; no mission
        // root transform or gameplay actor movement can shift this render pool.
        const FVector Origin=OriginOf(Batch.Cell);
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetWorldLocation(Origin);
        Group->SetStaticMesh(Batch.Mesh);
        Group->SetMaterial(0,Batch.Material);
        Group->SetCastShadow(Batch.bCastShadow);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetGenerateOverlapEvents(false);
        Group->SetCanEverAffectNavigation(false);
        Group->ComponentTags.Add(TEXT("MG_FixedRenderBatch"));
        TArray<FTransform> LocalTransforms;
        LocalTransforms.Reserve(Count);
        for (auto* Source : Batch.Sources)
        {
            FTransform Local=Source->GetComponentTransform();
            Local.AddToTranslation(-Origin);
            LocalTransforms.Add(Local);
        }
        // No per-attempt registration or navigation rebuild.
        Group->AddInstances(LocalTransforms,false,false,false);
        Owner->AddInstanceComponent(Group);
        Group->RegisterComponent();
        if (!Group->IsRegistered() || Group->GetInstanceCount()!=Count)
        {
            RegistrationFallback+=Count;
            Group->DestroyComponent();
            continue;
        }
        // Verify the actual world transforms after registration. If attachment,
        // registration or transform handling differs, keep the original renderers.
        bool bMatches=true;
        for (int32 I=0; I<Count; ++I)
        {
            FTransform Installed;
            if (!Group->GetInstanceTransform(I,Installed,true) ||
                !Installed.Equals(Batch.Sources[I]->GetComponentTransform(),0.05))
            {
                bMatches=false;
                break;
            }
        }
        if (!bMatches)
        {
            TransformFallback+=Count;
            Group->DestroyComponent();
            continue;
        }
        for (auto* Source : Batch.Sources) Source->SetVisibility(false,false);
        Batched+=Count;
        ++Groups;
        if (Group->IsA<UHierarchicalInstancedStaticMeshComponent>()) ++Hierarchical;
    }
    Pending.Reset();
    const int32 Ineligible=Candidates-Batched-Singletons-MaterialFallback-RegistrationFallback-TransformFallback;
    UE_LOG(LogTemp, Display, TEXT("MG_INSTANCING_FIXED candidates=%d batched=%d groups=%d hierarchical=%d retained=%d singleton=%d material=%d registration=%d transform=%d ineligible=%d"),
        Candidates,Batched,Groups,Hierarchical,Candidates-Batched,
        Singletons,MaterialFallback,RegistrationFallback,TransformFallback,Ineligible);
}
}
