#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MGScenePresentation.generated.h"

class UPostProcessComponent;
class UExponentialHeightFogComponent;
class UPointLightComponent;

// One presentation-only controller per game world. Components have no shape,
// collision, replication, navigation registration, gameplay or saved state.
UCLASS()
class AMGScenePresentation : public AActor
{
    GENERATED_BODY()
public:
    AMGScenePresentation();
    static void Install(UWorld* World);
    static void RegisterPractical(UPointLightComponent* Light);
    virtual void Tick(float DeltaSeconds) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UPostProcessComponent> Grade;
    UPROPERTY(Transient)
    TObjectPtr<UExponentialHeightFogComponent> Fog;
    TArray<TWeakObjectPtr<UPointLightComponent>> Practicals;
    float CurrentDensity=0.f;
    bool bFogVisible=false;
};
