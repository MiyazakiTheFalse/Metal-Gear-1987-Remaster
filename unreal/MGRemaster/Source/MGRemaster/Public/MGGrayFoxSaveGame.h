#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MGInventoryCheckpoint.h"
#include "MGMissionRecordRules.h"
#include "MGGrayFoxSaveGame.generated.h"

/** Durable slice state. A production save will extend this with mission inventory. */
UCLASS()
class MGREMASTER_API UMGGrayFoxSaveGame : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame)
    uint32 SchemaVersion = 1;

    // Additive: checkpoints written before this field use the original baseline.
    UPROPERTY(SaveGame)
    uint8 CampaignDifficulty=1;

    UPROPERTY(SaveGame)
    uint32 RecordVersion=0;
    UPROPERTY(SaveGame)
    TArray<uint32> RecordCounts;
    UPROPERTY(SaveGame)
    double RecordFieldSeconds=0.;
    UPROPERTY(SaveGame)
    bool bRecordFromDeployment=false;

    void WriteMissionRecord(const MissionRecord::State& State){
        RecordVersion=1;RecordCounts.Reset();
        for(auto Value:State.Counts)RecordCounts.Add(Value);
        RecordFieldSeconds=State.FieldSeconds;bRecordFromDeployment=State.FromDeployment;
    }
    MissionRecord::State ReadMissionRecord()const{
        if(RecordCounts.Num()!=int32(MissionRecord::N))return {};
        std::array<unsigned,MissionRecord::N> Values{};
        for(unsigned I=0;I<MissionRecord::N;++I)Values[I]=RecordCounts[int32(I)];
        return MissionRecord::State::Restore(RecordVersion,Values,RecordFieldSeconds,bRecordFromDeployment);
    }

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
    // Additive schema-2 progress. Legacy saves default to zero until victory.
    UPROPERTY(SaveGame)
    uint32 HindCredits=0;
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
    // Optional authored contact notes; never confer canonical rescue or intel.
    UPROPERTY(SaveGame)
    uint32 LateContacts=0;
    // Optional paired trial, no canonical victory or Card 7 entitlement.
    UPROPERTY(SaveGame)
    uint32 BradProgress=0;
    // Additive optional thermal encounter credits; no canonical story award.
    UPROPERTY(SaveGame)
    uint32 FireTrooperCredits=0;
    UPROPERTY(SaveGame)
    uint32 DesertTwoProgress=0;
    UPROPERTY(SaveGame)
    uint32 FloodedProgress=0;
    UPROPERTY(SaveGame)
    uint32 DuckProgress=0;
    // Authored permissions; legacy saves must collect them explicitly.
    UPROPERTY(SaveGame)
    uint32 LateCardFlags=0;
    // Optional display survey; never a sabotage or escape milestone.
    UPROPERTY(SaveGame)
    uint32 TX55Progress=0;
    // Authored outcome independent of observation, rehearsal and final escape.
    UPROPERTY(SaveGame)
    bool bTX55Disabled=false;
    UPROPERTY(SaveGame)
    uint32 EscapeRehearsalProgress=0;
    UPROPERTY(SaveGame)
    uint32 FinalProgress=0;
    UPROPERTY(SaveGame)
    uint32 CampaignClear=0;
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
    // Additive schema 2: stable-ID quantity snapshots. Legacy scalars remain
    // dual-written; mission flags still own access and item ownership.
    UPROPERTY(SaveGame)
    TMap<FName,int32> OpeningStockById;
    UPROPERTY(SaveGame)
    TMap<FName,int32> FieldStockById;

    InventoryCheckpoint::Opening LegacyOpeningStock() const {
        return {OpeningAmmo,OpeningRations};
    }
    InventoryCheckpoint::Field LegacyFieldStock() const {
        return {AnnexAmmo,AnnexRations,AnnexChaff,SmgAmmo,LauncherAmmo,GameMineStock};
    }
    InventoryCheckpoint::Opening ReadOpeningStock() const {
        return InventoryCheckpoint::Resolve(InventoryCheckpoint::OpeningIds,
            OpeningStockById.Num(),[this](const char* Id){
                return OpeningStockById.Find(FName(UTF8_TO_TCHAR(Id)));
            },LegacyOpeningStock());
    }
    InventoryCheckpoint::Field ReadFieldStock() const {
        return InventoryCheckpoint::Resolve(InventoryCheckpoint::FieldIds,
            FieldStockById.Num(),[this](const char* Id){
                return FieldStockById.Find(FName(UTF8_TO_TCHAR(Id)));
            },LegacyFieldStock());
    }
    void WriteStockMaps(bool bField){
        OpeningStockById.Reset();FieldStockById.Reset();
        InventoryCheckpoint::Write(InventoryCheckpoint::OpeningIds,LegacyOpeningStock(),
            [this](const char* Id,int Value){OpeningStockById.Add(FName(UTF8_TO_TCHAR(Id)),Value);});
        if(bField)InventoryCheckpoint::Write(InventoryCheckpoint::FieldIds,LegacyFieldStock(),
            [this](const char* Id,int Value){FieldStockById.Add(FName(UTF8_TO_TCHAR(Id)),Value);});
    }
    bool StockMapsMatchLegacy() const {
        return InventoryCheckpoint::Matches(InventoryCheckpoint::OpeningIds,OpeningStockById.Num(),
            [this](const char* Id){return OpeningStockById.Find(FName(UTF8_TO_TCHAR(Id)));},LegacyOpeningStock())
            &&InventoryCheckpoint::Matches(InventoryCheckpoint::FieldIds,FieldStockById.Num(),
            [this](const char* Id){return FieldStockById.Find(FName(UTF8_TO_TCHAR(Id)));},LegacyFieldStock());
    }
    // Snapshot used only for an explicit return from optional Transfer 047.
    UPROPERTY(SaveGame)
    float TransferReturnHealth=100.f;
    UPROPERTY(SaveGame)
    FVector CheckpointLocation = FVector(-950.f, 0.f, -11.f);
};
