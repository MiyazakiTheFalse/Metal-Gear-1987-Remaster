#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MGBossRosterRules.h"
#include "MGHindRules.h"
#include "Templates/Function.h"
#include "MGHindD.generated.h"
class UBoxComponent;
class UStaticMeshComponent;
class AMGPlayerCharacter;
UCLASS(Blueprintable)
class MGREMASTER_API AMGHindD : public AActor{
    GENERATED_BODY()
public:
    AMGHindD();
    virtual void Tick(float Dt) override;
    bool IsEngaged()const{return bEngaged&&!Fight.Done();}
    bool IsWarning()const{return IsEngaged()&&Fight.Current==BossRoster::Phase::Telegraph;}
    FVector Ground()const{return LockedGround;}
    bool CanCounter(const AMGPlayerCharacter* Player)const;
    void RestoreCredits(unsigned Credits){if(Credits<HindRules::Goals&&Fight.Current==BossRoster::Phase::Observe)Fight.Progress=Credits;}
    bool CommitCounter(AMGPlayerCharacter* Player,TFunctionRef<bool(bool)> Save);
    UFUNCTION(BlueprintPure,Category="Boss") float LifeFraction()const{return 1.f-Fight.Progress/4.f;}
    UFUNCTION(BlueprintPure,Category="Boss") FString PhaseText()const;
private:
    UPROPERTY(VisibleAnywhere) UBoxComponent* TargetBody;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Rotor;
    BossRoster::State Fight{BossRoster::Id::HindD};
    FVector LockedGround=FVector::ZeroVector;
    bool bEngaged=false;
    bool Visible(const AMGPlayerCharacter* Player)const;
    void Cue(const TCHAR* Name)const;
};
