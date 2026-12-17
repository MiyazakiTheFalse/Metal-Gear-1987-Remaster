#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MGFireTrooperRules.h"
#include "MGFireTrooper.generated.h"
class UCapsuleComponent;
class UStaticMeshComponent;
class AMGPlayerCharacter;

UCLASS(Blueprintable)
class MGREMASTER_API AMGFireTrooper : public AActor {
    GENERATED_BODY()
public:
    AMGFireTrooper();
    virtual void BeginPlay() override;
    virtual float TakeDamage(float Amount,const FDamageEvent& Event,AController* Instigator,AActor* Causer) override;
    bool BeginEncounter(bool Local);
    void RestoreCredits(unsigned Credits){Fight.RestoreCredits(Credits,true);RefreshPresentation();}
    void ObserveThermal(bool Local,const FireSector::Cycle& Cycle);
    bool IsEngaged()const{return Fight.Active;}
    bool IsDefeated()const{return Fight.Done();}
    float LifeFraction()const{return 1.f-float(Fight.Progress())/FireTrooper::Goals;}
    FString PhaseText()const;
private:
    UPROPERTY(VisibleAnywhere) UCapsuleComponent* Capsule;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Body;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Helmet;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* BackPanel;
    FireTrooper::State Fight;
    FireSector::Phase HeatPhase=FireSector::Phase::Clear;
    bool bHeatNorth=true;
    bool bLocal=false;
    bool Visible(const AMGPlayerCharacter* Player)const;
    void RefreshPresentation();
};
