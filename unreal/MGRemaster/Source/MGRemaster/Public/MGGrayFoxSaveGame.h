#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MGGrayFoxSaveGame.generated.h"

/** Durable slice state. A production save will extend this with mission inventory. */
UCLASS()
class MGREMASTER_API UMGGrayFoxSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame)
    uint32 SchemaVersion = 1;

    UPROPERTY(SaveGame)
    uint32 ServiceFlags = 0;

    UPROPERTY(SaveGame)
    uint32 MissionFlags = 0;

    UPROPERTY(SaveGame)
    uint32 TransferOutcome = 0;

    UPROPERTY(SaveGame)
    bool bCopiedSeal = false;

    UPROPERTY(SaveGame)
    bool bHeardTape = false;

    UPROPERTY(SaveGame)
    bool bCrewLine = false;

    UPROPERTY(SaveGame)
    bool bMaintenanceUniform=false;
    UPROPERTY(SaveGame)
    uint8 WornUniform=0;
    // Optional additive fields in schema 2. Old saves default to the quay.
    UPROPERTY(SaveGame)
    uint32 AnnexProgress=0;
    UPROPERTY(SaveGame)
    int32 AnnexAmmo=8;
    UPROPERTY(SaveGame)
    int32 AnnexRations=1;
    UPROPERTY(SaveGame)
    int32 AnnexChaff=2;
    // Additive opening fields; legacy/practice saves default false.
    UPROPERTY(SaveGame)
    bool bOpeningCampaign=false;
    UPROPERTY(SaveGame)
    uint32 OpeningProgress=0;
    UPROPERTY(SaveGame)
    uint32 UpperProgress=0;
    // Additive schema-2 field; ownership is validated by UpperProgress.
    UPROPERTY(SaveGame)
    int32 SmgAmmo=0;
    // Additive schema 2: specialist stock is valid only after barracks victory.
    UPROPERTY(SaveGame)
    bool bLauncherOwned=false;
    UPROPERTY(SaveGame)
    int32 LauncherAmmo=0;
    UPROPERTY(SaveGame)
    bool bHindDefeated=false;
    UPROPERTY(SaveGame)
    uint32 RoofJourneyState=0;
    // Additive game-only Tank encounter fields; validated against landing.
    UPROPERTY(SaveGame)
    uint32 TankProgress=0;
    UPROPERTY(SaveGame)
    bool bB2Admitted=false;
    // Additive schema 2. Old low bits remain valid. Absence of a new bit
    // means no antenna, no basement trip and no Card 6. See B2Drain::Bit.
    UPROPERTY(SaveGame)
    uint32 B2Works=0;
    UPROPERTY(SaveGame)
    bool bB2LiftCheckpoint=false;
    UPROPERTY(SaveGame)
    bool bGameMinesOwned=false;
    UPROPERTY(SaveGame)
    int32 GameMineStock=0;
    // Additive schema 2: old checkpoints default to empty selections.
    UPROPERTY(SaveGame)
    FName EquippedWeaponId=NAME_None;
    UPROPERTY(SaveGame)
    FName EquippedItemId=NAME_None;
    UPROPERTY(SaveGame)
    uint32 RescuedPrisoners=0;
    UPROPERTY(SaveGame)
    uint32 HarmedPrisoners=0;
    UPROPERTY(SaveGame)
    bool bUnwantedTransmitter=false;
    UPROPERTY(SaveGame)
    bool bWadersOwned=false;
    UPROPERTY(SaveGame)
    bool bBinocularsOwned=false;
    UPROPERTY(SaveGame)
    bool bSilencerOwned=false;
    UPROPERTY(SaveGame)
    bool bCardboardOwned=false;
    UPROPERTY(SaveGame)
    bool bMercenariesDefeated=false;
    UPROPERTY(SaveGame)
    int32 OpeningAmmo=0;
    UPROPERTY(SaveGame)
    int32 OpeningRations=0;
    // Snapshot used only for an explicit return from optional Transfer 047.
    UPROPERTY(SaveGame)
    float TransferReturnHealth=100.f;
    UPROPERTY(SaveGame)
    FVector CheckpointLocation = FVector(-950.f, 0.f, -11.f);
};
