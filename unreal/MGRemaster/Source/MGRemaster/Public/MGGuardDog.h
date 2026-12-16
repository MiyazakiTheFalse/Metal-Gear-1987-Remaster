#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MGDogRules.h"
#include "MGGuardDog.generated.h"
class UCapsuleComponent;
class UStaticMeshComponent;
UCLASS(Blueprintable)
class MGREMASTER_API AMGGuardDog : public AActor {
    GENERATED_BODY()
public:
    AMGGuardDog();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual float TakeDamage(float Amount,const FDamageEvent& Event,AController* Instigator,AActor* Causer) override;
    UFUNCTION(BlueprintPure,Category="Dog") bool IsDown() const{return bDown;}
    UFUNCTION(BlueprintPure,Category="Dog") bool IsWarning() const{return Response.Mode==DogRules::Phase::Warn&&!bDown;}
    unsigned Threat() const{return bDown?0u:IsWarning()?3u:Response.Mode==DogRules::Phase::Search?1u:0u;}
private:
    UPROPERTY(VisibleAnywhere) UCapsuleComponent* Capsule;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Dog",meta=(AllowPrivateAccess="true")) UStaticMeshComponent* Body;
    DogRules::State Response;
    FVector EvidenceAt=FVector::ZeroVector;
    bool bDown=false;
    DogRules::Routine Routine;
    void MoveTo(const FVector& At,float Speed,float Dt);
    void Cue(const TCHAR* Name);
};
