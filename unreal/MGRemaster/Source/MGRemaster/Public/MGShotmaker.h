#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MGAnnexRules.h"
#include "MGShotmaker.generated.h"

class UCapsuleComponent;
class UStaticMeshComponent;

UCLASS()
class MGREMASTER_API AMGShotmaker : public AActor {
    GENERATED_BODY()
public:
    AMGShotmaker();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float DamageAmount,const FDamageEvent& Event,AController* Instigator,AActor* Causer) override;
    bool IsDefeated()const{return Fight.Won();}
    bool IsEngaged()const{return bEngaged&&!Fight.Won();}
    float LifeFraction()const{return (3.f-Fight.Hits)/3.f;}
    FString PhaseText()const;
    FVector GetAimPoint()const{return LockedPoint;}
    bool IsTelegraphing()const{return Fight.State==Annex3::Phase::Telegraphing;}
private:
    UPROPERTY(VisibleAnywhere) UCapsuleComponent* Capsule;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Body;
    Annex3::Encounter Fight;
    FVector LockedPoint=FVector::ZeroVector;
    bool bEngaged=false;
};
