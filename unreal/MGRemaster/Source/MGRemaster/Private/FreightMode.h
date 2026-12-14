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
class UPointLightComponent;
class UAudioComponent;
class ACameraActor;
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
    Freight::ReplyShot Shot;
    Freight::Sound Cue=Freight::Sound::Silent;
    double CueTime=0;
    int Lit=0;
    int32 PanelIndex=INDEX_NONE;
    Freight::Station Focus=Freight::Station::None;
private:
    void BuildLink();
    void BuildBoard();
    void BeginReply(APlayerController* PC);
    void FrameReply(APlayerController* PC,float Dt);
    UPROPERTY() TObjectPtr<ACameraActor> Insert;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Foreman;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Hammers;
    UPROPERTY() TObjectPtr<UPointLightComponent> KeyLight;
    void PlayCue(Freight::Sound NewCue);
    void UpdateBoard(float Dt);
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Tickets;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Voices;
    TArray<double> Lifetimes;
    TArray<TArray<int16>> Chimes;
    void TickWatch(float Dt,APlayerController* PC);
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Staff;
    Freight::Gait StaffGait[3];
    void TickLink(float Dt,APlayerController* PC);
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Platform;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> DockGate;
    UPROPERTY() TMap<uint32,TObjectPtr<UStaticMeshComponent>> Barriers;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cab;
    UPROPERTY() TObjectPtr<UPointLightComponent> Beacon;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Door;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Basket;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Receipt;
    UStaticMeshComponent* Box(FVector At,FVector Size,bool Solid=true);
};
