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
    UPROPERTY(SaveGame)
    FVector CheckpointLocation = FVector(-950.f, 0.f, -11.f);
};
