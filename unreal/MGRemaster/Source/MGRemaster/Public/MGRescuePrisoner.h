#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MGRescuePrisoner.generated.h"
class UCapsuleComponent;
class UStaticMeshComponent;
UCLASS()
class MGREMASTER_API AMGRescuePrisoner : public AActor {
    GENERATED_BODY()
public:
    AMGRescuePrisoner();
    virtual void BeginPlay() override;
    virtual float TakeDamage(float Amount,const FDamageEvent& Event,AController* Instigator,AActor* Causer) override;
    unsigned GetRescueId() const {return RescueId;}
    void SetRescueId(unsigned Id){RescueId=Id;}
private:
    unsigned RescueId=255;
    UPROPERTY(VisibleAnywhere) UCapsuleComponent* Capsule;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Body;
};
