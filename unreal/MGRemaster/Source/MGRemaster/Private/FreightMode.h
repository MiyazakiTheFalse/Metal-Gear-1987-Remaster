#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "FreightRules.h"
#include "FreightMode.generated.h"

class USpringArmComponent;
class UStaticMeshComponent;

UCLASS()
class AFreightRunner : public ACharacter
{
    GENERATED_BODY()
public:
    AFreightRunner();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
private:
    UPROPERTY() TObjectPtr<USpringArmComponent> Arm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    float Side=1;
};

UCLASS()
class AFreightHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class AFreightMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFreightMode();
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    Freight::Run Run;
    Freight::Station Focus=Freight::Station::None;
private:
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cab;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Door;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Basket;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Receipt;
    UStaticMeshComponent* Box(FVector At,FVector Size,bool Solid=true);
};
