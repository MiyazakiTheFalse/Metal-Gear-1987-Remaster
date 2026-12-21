#include "MGSecurityDoor.h"
#include "MGEquipmentComponent.h"
#include "MGKeycardRules.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AMGSecurityDoor::AMGSecurityDoor()
{
    PrimaryActorTick.bCanEverTick=false;
    auto* Mesh=GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if(Shape.Succeeded())Mesh->SetStaticMesh(Shape.Object);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    Tags.Add(TEXT("MG_Breachable"));
}

bool AMGSecurityDoor::HasAccess(const UMGEquipmentComponent* Equipment) const
{
    return Equipment&&Equipment->HasKeycard(RequiredCard);
}

void AMGSecurityDoor::ApplyUnlockedState(bool bUnlocked)
{
    const bool bChanged=bOpen!=bUnlocked;
    bOpen=bUnlocked;
    // Collision and visibility move together; no invisible barrier.
    auto* Mesh=GetStaticMeshComponent();
    Mesh->SetCollisionProfileName(bOpen?TEXT("NoCollision"):TEXT("BlockAll"));
    // Dressing owns per-part visibility. Never reveal a hidden collision proxy.
    Mesh->SetHiddenInGame(bOpen,true);
    if(bChanged)OnAccessStateChanged(bOpen);
}

void AMGSecurityDoor::ApplyCardState(uint32 OwnedMask,bool bPrerequisite){
    ApplyUnlockedState(Keycards::Opens(OwnedMask,RequiredCard,bPrerequisite));
}
