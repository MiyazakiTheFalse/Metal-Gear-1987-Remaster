#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MGTankRules.h"
#include "MGTank.generated.h"
class UBoxComponent;
class UStaticMeshComponent;
UCLASS(Blueprintable)
class MGREMASTER_API AMGTank : public AActor{
    GENERATED_BODY()
public:
    AMGTank();
    void Present(const TankGame::Cycle& Cycle,bool Disabled);
    void Cue(const TCHAR* Name)const;
private:
    UPROPERTY(VisibleAnywhere) UBoxComponent* Hull;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* UpperHull;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* LeftTrack;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* RightTrack;
};
