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

bool AMGEquipmentPickup::TryAward(UMGEquipmentComponent* Equipment)
{
    if(bCollected||!Equipment||Equipment->IsConfiscated()||EquipmentId.IsNone())return false;
    if(!(bWeapon?Equipment->AwardWeapon(EquipmentId,Quantity):Equipment->AwardItem(EquipmentId,Quantity)))return false;
    ApplyCollectedState(true);
    return true;
}

void AMGEquipmentPickup::ApplyCollectedState(bool bValue)
{
    bCollected=bValue;
    auto* Mesh=GetStaticMeshComponent();
    Mesh->SetCollisionProfileName(bCollected?TEXT("NoCollision"):TEXT("BlockAll"));
    Mesh->SetVisibility(!bCollected,true);
}
