#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MGSurveillanceRules.h"
#include "MGSecurityCamera.generated.h"
class UStaticMeshComponent;
class USceneComponent;
class UPointLightComponent;
class AMGPlayerCharacter;
UCLASS()
class MGREMASTER_API AMGSecurityCamera : public AActor {
    GENERATED_BODY()
public:
    AMGSecurityCamera();
    virtual void Tick(float Dt) override;
    virtual float TakeDamage(float Amount,const FDamageEvent& Event,AController* Instigator,AActor* Causer) override;
    void Configure(int32 Index);
    bool Jam();
    bool IsLocalTo(const AMGPlayerCharacter* Player)const;
    bool CanJamFrom(const AMGPlayerCharacter* Player)const;
    uint32 Threat()const{return State.Threat();}
    float Suspicion()const{return State.Suspicion;}
    float Recovery()const{return State.Confirmed?FMath::Max(0.f,10.f-State.Lost):0.f;}
    bool IsDisabled()const{return State.Disabled>0;}
    bool IsWatchingPlayer()const{return bWatching;}
    bool HoldsAccess()const{return State.HoldsAccess();}
    int32 Index()const{return PlacementIndex;}
    FVector Direction()const;
private:
    UPROPERTY() USceneComponent* Root;
    UPROPERTY() UStaticMeshComponent* Mount;
    UPROPERTY() UStaticMeshComponent* Head;
    UPROPERTY() UStaticMeshComponent* Lens;
    UPROPERTY() UPointLightComponent* Lamp;
    Surveillance::State State;
    int32 PlacementIndex=0;
    float Elapsed=0;
    bool bWatching=false;
};
