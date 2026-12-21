#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MGCameraPresentation.h"
#include "MGSecurityCamera.generated.h"
class UStaticMeshComponent;
class USceneComponent;
class UPointLightComponent;
class AMGPlayerCharacter;
class UMaterialInstanceDynamic;
class USoundBase;
class USoundAttenuation;
UCLASS()
class MGREMASTER_API AMGSecurityCamera : public AActor {
    GENERATED_BODY()
public:
    AMGSecurityCamera();
    virtual void Tick(float Dt) override;
    virtual float TakeDamage(float Amount,const FDamageEvent& Event,AController* EventInstigator,AActor* Causer) override;
    void Configure(int32 Index);
    bool Jam();
    bool IsLocalTo(const AMGPlayerCharacter* Player)const;
    bool CanJamFrom(const AMGPlayerCharacter* Player)const;
    uint32 Threat()const{return State.Threat();}
    float Suspicion()const{return State.Suspicion;}
    float Recovery()const{return State.Confirmed?FMath::Max(0.f,10.f-State.Lost):0.f;}
    bool IsDisabled()const{return State.Disabled>0;}
    bool IsWatchingPlayer()const{return State.Watching;}
    bool HoldsAccess()const{return State.HoldsAccess();}
    int32 Index()const{return PlacementIndex;}
    FVector Direction()const;
private:
    void PrepareVisuals();
    void RefreshSignal();
    bool Disrupt(float Seconds);
    UPROPERTY() USceneComponent* Root;
    UPROPERTY() USceneComponent* Pan;
    UPROPERTY() UStaticMeshComponent* Mount;
    UPROPERTY() UStaticMeshComponent* Head;
    UPROPERTY() UStaticMeshComponent* Lens;
    UPROPERTY() UPointLightComponent* Lamp;
    Surveillance::State State;
    int32 PlacementIndex=0;
    Surveillance::PanCycle Cycle;
    UPROPERTY() TArray<UStaticMeshComponent*> Indicators;
    UPROPERTY() UMaterialInstanceDynamic* SignalMaterial;
    UPROPERTY() USoundAttenuation* CueAttenuation;
    bool bFitted=false;
    UPROPERTY() USoundBase* MotorCue;
    UPROPERTY() USoundBase* WarningCue;
    UPROPERTY() USoundBase* AlarmCue;
    Surveillance::Signal LastSignal=Surveillance::Signal::Clear;
    bool bSignalInitialised=false;
};
