#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "MGInventoryRules.h"
#include "Templates/Function.h"
#include "MGEquipmentPickup.generated.h"

class UMGEquipmentComponent;

/** Reusable authorable pickup. The caller must validate reach and persist the mission state. */
UCLASS(Blueprintable)
class MGREMASTER_API AMGEquipmentPickup : public AStaticMeshActor
{
    GENERATED_BODY()
public:
    AMGEquipmentPickup();
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Equipment")
    FName EquipmentId=NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Equipment", meta=(ClampMin="0"))
    int32 Quantity=1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Equipment")
    bool bWeapon=false;
    UFUNCTION(BlueprintPure, Category="Equipment")
    bool IsCollected() const { return bCollected; }
    // Native mission interaction only; no free Blueprint grants or overlap pickup.
    InventoryRules::AwardResult TryAwardDurably(UMGEquipmentComponent* Equipment,TFunctionRef<bool()> Save);
    void ApplyCollectedState(bool bValue);
private:
    UPROPERTY(Transient)
    bool bCollected=false;
};
