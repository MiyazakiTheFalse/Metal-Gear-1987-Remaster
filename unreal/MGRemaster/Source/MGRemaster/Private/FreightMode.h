#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "FreightRules.h"
#include "FreightLink.h"
#include "FreightGait.h"
#include "FreightWatch.h"
#include "FreightChannel.h"
#include "FreightMode.generated.h"

class AFreightMode;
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
    void PutOnVest();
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
private:
    void DrawChannel(const AFreightMode& Mode,float Scale);
    void DrawSorting(const AFreightMode& Mode,float Scale);
    void DrawAttention(const Freight::Watchman& G,FVector Position,float Scale);
};

UCLASS()
class AFreightMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFreightMode();
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    Sorting::Passage Sort;
    Freight::Channel AdviceLine;
    bool HasSorting=false,InSorting=false;
    Freight::Run Run;
    Freight::Link Link;
    Freight::Watch Shift;
    bool MapOpen=false;
    Freight::ManifestShot Shot;
    bool FromRescue=false,Filed=false,FileError=false;
    int32 PanelIndex=INDEX_NONE;
    Freight::Station Focus=Freight::Station::None;
private:
    uint32 SourceService=0;
    bool FileOutcome();
    void BuildLink();
    void BuildSorting();
    void TickSorting(float Dt,APlayerController* PC);
    UStaticMeshComponent* SpawnWatchman(const FVector& Where);
    void TickChannel(float Dt,APlayerController* PC);
    void TickInspector(float Dt,APlayerController* PC);
    Freight::Gait InspectorGait;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> InspectorBody;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Hanger;
    UPROPERTY() TObjectPtr<UPointLightComponent> BellLight;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> IssueDoors;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> SortPosts;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> SortGate;
    void BeginManifest(APlayerController* PC);
    void FrameManifest(APlayerController* PC,float Dt);
    UPROPERTY() TObjectPtr<ACameraActor> Insert;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Foreman;
    UPROPERTY() TObjectPtr<UPointLightComponent> KeyLight;
    void PlayCue(Freight::Foley Id);
    void UpdateAudio(float Dt);
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Voices;
    TArray<double> Lifetimes;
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
    // Individually unreferenced fixed architecture; gameplay objects still use Box.
    TArray<TWeakObjectPtr<UStaticMeshComponent>> PendingFixedVisuals;
    void FixedBox(FVector At,FVector Size,bool Solid=true);
};
