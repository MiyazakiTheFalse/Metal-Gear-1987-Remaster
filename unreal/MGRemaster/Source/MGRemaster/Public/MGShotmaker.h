#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MGAnnexRules.h"
#include "MGCombatRules.h"
#include "MGBossTactics.h"
#include "MGShotmaker.generated.h"

class UCapsuleComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UAnimSequence;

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
    unsigned CounterCredits()const{return Fight.Hits;}
    bool ShowRecognition()const{return IsEngaged()&&Recognition.Active();}
    FString PhaseText()const;
    FVector GetAimPoint()const{return LockedPoint;}
    FVector GetAimGround()const{return LockedGround;}
    float PhaseFraction()const;
    float AttackRadius()const{return AttackPlan.Radius;}
    bool IsRecovering()const{return Fight.State==Annex3::Phase::Recovering;}
    bool IsTelegraphing()const{return Fight.State==Annex3::Phase::Telegraphing;}
private:
    UPROPERTY(VisibleAnywhere) UCapsuleComponent* Capsule;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Body;
    UPROPERTY(VisibleAnywhere) USkeletalMeshComponent* PerformanceMesh;
    UPROPERTY(Transient) TArray<TObjectPtr<UAnimSequence>> PerformanceClips;
    int32 PlayedClip=INDEX_NONE;
    bool bPerformanceReady=false;
    void LoadPerformance();
    void UpdatePerformance();
    void PlayPerformanceCue(const TCHAR* Name) const;
    Annex3::Encounter Fight;
    FVector LockedPoint=FVector::ZeroVector, LockedGround=FVector::ZeroVector;
    FVector LastObserved=FVector::ZeroVector;
    float PlannedY=0.f;
    BossTactics::Memory Evidence;
    BossTactics::Recognition Recognition;
    BossTactics::Policy AttackPolicy;
    BossTactics::Plan AttackPlan=BossTactics::Precision(Annex3::Telegraph);
    bool bSearching=false;
    bool bEngaged=false;
};
