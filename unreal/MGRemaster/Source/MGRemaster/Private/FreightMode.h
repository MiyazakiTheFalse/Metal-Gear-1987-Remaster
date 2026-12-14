#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "FreightRules.h"
#include "FreightLink.h"
#include "FreightGait.h"
#include "FreightWatch.h"
#include "FreightMode.generated.h"

class USpringArmComponent;
class UStaticMeshComponent;

UCLASS()
class AFreightRunner : public ACharacter
{
    GENERATED_BODY()
public:
    AFreightRunner();
    bool CrouchedForHUD() const {return bIsCrouched;}
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
private:
    UPROPERTY() TObjectPtr<USpringArmComponent> Arm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    Freight::Gait Gait;
    FVector LastPosition=FVector::ZeroVector;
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
    Freight::Link Link;
    Freight::Watch Shift;
    bool MapOpen=false;
    int32 PanelIndex=INDEX_NONE;
    Freight::Station Focus=Freight::Station::None;
private:
    void BuildLink();
    void TickWatch(float Dt,APlayerController* PC);
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Staff;
    Freight::Gait StaffGait[3];
    void TickLink(float Dt,APlayerController* PC);
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Platform;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> DockGate;
    UPROPERTY() TMap<uint32,TObjectPtr<UStaticMeshComponent>> Barriers;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cab;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Beacon;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Door;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Basket;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Receipt;
    UStaticMeshComponent* Box(FVector At,FVector Size,bool Solid=true);
};
