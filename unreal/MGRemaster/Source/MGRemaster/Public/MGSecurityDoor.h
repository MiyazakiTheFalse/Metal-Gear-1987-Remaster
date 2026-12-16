#pragma once
#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "MGSecurityDoor.generated.h"

class UMGEquipmentComponent;

/** A persistent-state-driven door visual. Mission owns the saved unlock decision. */
UCLASS(Blueprintable)
class MGREMASTER_API AMGSecurityDoor : public AStaticMeshActor
{
    GENERATED_BODY()
public:
    AMGSecurityDoor();
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Access", meta=(ClampMin="1",ClampMax="8"))
    int32 RequiredCard=1;
    UFUNCTION(BlueprintPure, Category="Access")
    bool HasAccess(const UMGEquipmentComponent* Equipment) const;
    UFUNCTION(BlueprintCallable, Category="Access")
    void ApplyUnlockedState(bool bUnlocked);
    // Mission-authoritative persistent access; card numbers are exact, not ranks.
    void ApplyCardState(uint32 OwnedMask,bool bPrerequisite);
    UFUNCTION(BlueprintPure, Category="Access")
    bool IsUnlocked() const { return bOpen; }
protected:
    UFUNCTION(BlueprintImplementableEvent, Category="Access")
    void OnAccessStateChanged(bool bUnlocked);
private:
    UPROPERTY(Transient)
    bool bOpen=false;
};
