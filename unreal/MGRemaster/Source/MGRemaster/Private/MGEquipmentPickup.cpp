#include "MGEquipmentPickup.h"
#include "MGEquipmentComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AMGEquipmentPickup::AMGEquipmentPickup()
{
    PrimaryActorTick.bCanEverTick=false;
    auto* Mesh=GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Shape.Succeeded())Mesh->SetStaticMesh(Shape.Object);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    Tags.Add(TEXT("MG_Breachable"));
}

InventoryRules::AwardResult AMGEquipmentPickup::TryAwardDurably(UMGEquipmentComponent* Equipment,TFunctionRef<bool()> Save)
{
    using InventoryRules::AwardResult;
    if(bCollected||!Equipment||Equipment->IsConfiscated()||EquipmentId.IsNone())return AwardResult::Rejected;
    const auto Result=Equipment->AwardDurably(EquipmentId,Quantity,bWeapon,Save);
    if(Result==AwardResult::Committed)ApplyCollectedState(true);
    return Result;
}

void AMGEquipmentPickup::ApplyCollectedState(bool bValue)
{
    bCollected=bValue;
    auto* Mesh=GetStaticMeshComponent();
    Mesh->SetCollisionProfileName(bCollected?TEXT("NoCollision"):TEXT("BlockAll"));
    // Dressing owns per-part visibility. Never reveal a hidden collision proxy.
    Mesh->SetHiddenInGame(bCollected,true);
}
