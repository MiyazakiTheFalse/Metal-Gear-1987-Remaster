#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MGBossRosterRules.h"
#include "MGMachinegunKid.generated.h"
class UCapsuleComponent;
class UStaticMeshComponent;
class AMGPlayerCharacter;
UCLASS()
class MGREMASTER_API AMGMachinegunKid : public AActor {
    GENERATED_BODY()
public:
    AMGMachinegunKid();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual float TakeDamage(float Amount,const FDamageEvent& Event,AController* Instigator,AActor* Causer) override;
    bool IsDefeated()const{return Fight.Done();}
    bool IsEngaged()const{return bEngaged&&!Fight.Done();}
    float LifeFraction()const{return (4.f-Fight.Progress)/4.f;}
    FString PhaseText()const;
private:
    UPROPERTY(VisibleAnywhere) UCapsuleComponent* Capsule;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Body;
    BossRoster::State Fight{BossRoster::Id::MachinegunKid};
    FVector LockedDirection=FVector::ForwardVector;
    float PulseLeft=0.f;
    unsigned Pulses=0;
    bool bEngaged=false;
    bool Visible(const AMGPlayerCharacter* Player)const;
    void Cue(const TCHAR* Name)const;
};
