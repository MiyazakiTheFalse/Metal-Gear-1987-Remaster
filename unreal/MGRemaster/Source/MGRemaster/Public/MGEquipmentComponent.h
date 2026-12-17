#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MGInventoryRules.h"
#include "Templates/Function.h"
#include "MGEquipmentComponent.generated.h"

USTRUCT(BlueprintType)
struct FMGEquipmentEntry
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName Id = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FString Label;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 Quantity = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bOwned = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    bool bConsumable = false;
};

/** Invariant: capture disarms Snake, but does not erase his recoverable inventory. */
UCLASS(ClassGroup=(MetalGear), meta=(BlueprintSpawnableComponent))
class MGREMASTER_API UMGEquipmentComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UMGEquipmentComponent();
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaSeconds, ELevelTick TickType,
                               FActorComponentTickFunction* ThisTickFunction) override;

    const TArray<FMGEquipmentEntry>& GetWeapons() const { return Weapons; }
    const TArray<FMGEquipmentEntry>& GetItems() const { return Items; }
    int32 GetWeaponSelection() const { return WeaponSelection; }
    int32 GetItemSelection() const { return ItemSelection; }
    int32 GetEquippedWeaponIndex() const { return EquippedWeapon; }
    int32 GetEquippedItemIndex() const { return EquippedItem; }
    bool IsWeaponWindowOpen() const { return bWeaponWindowOpen; }
    bool IsItemWindowOpen() const { return bItemWindowOpen; }
    bool IsConfiscated() const { return bConfiscated; }
    FString GetEquipmentFeedback() const { return FeedbackSeconds > 0.f ? Feedback : FString(); }

    void SetConfiscated(bool bSeized);
    void SetRescueClass(unsigned Rank);
    void SetTransmitterOwned(bool Owned);
    bool HasTransmitter() const;
    void SetGasMaskOwned(bool Owned);
    bool IsGasMaskEquipped() const;
    void SetWadersOwned(bool Owned);
    void SetBinocularsOwned(bool Owned);
    void SetPersonalKit(bool bCampaign);
    void SetSilencerOwned(bool Owned);
    void SetCardboardOwned(bool Owned);
    bool IsWadersEquipped() const;
    int32 GetAmmoCapacity() const;
    int32 GetRationCapacity() const;
    void RestoreOpeningInventory(bool Weapon,bool Card1,bool Card2,int32 Ammo,int32 Rations);
    void SetOpeningCards(bool Card1,bool Card2);
    // Full restore only: milestone ownership is authoritative, including absent cards.
    void RestoreCardMask(uint32 Mask);
    void SyncUpperItems(bool Blast,bool Infrared,bool Parachute);
    bool IsInfraredEquipped() const;
    bool IsBlastSuitEquipped() const;
    void SetMaintenanceOwned(bool bOwned);
    void SetEnemyOwned(bool bOwned);
    void RestoreAnnexEquipment(int32 Ammo,int32 Rations,bool Card,bool Charge,int32 Chaff=2);
    void SyncAnnexItems(bool Card,bool Charge);
    InventoryRules::AwardResult ResupplyDurably(TFunctionRef<bool()> Save);
    // Snapshot all inventory and selection state for multi-entry checkpoint transactions.
    InventoryRules::AwardResult MutateDurably(TFunctionRef<bool()> Mutate,TFunctionRef<bool()> Save);
    int32 GetRationCount() const;
    int32 GetChaffCount() const;
    bool ConsumeChaff();
    bool IsAvailable(const FMGEquipmentEntry& Entry) const;
    bool HasItem(FName Id) const;
    bool HasKeycard(int32 Number) const;
    bool IsItemEquipped(FName Id) const;
    FName GetEquippedWeaponId() const;
    FName GetEquippedItemId() const;
    void RestoreEquippedIds(FName WeaponId,FName ItemId);
    void OpenWeaponWindow();
    InventoryRules::WindowResult CloseWeaponWindow();
    void OpenItemWindow();
    InventoryRules::WindowResult CloseItemWindow();
    void CancelEquipmentWindows();
    void SelectionPrevious();
    void SelectionNext();
    int32 GetSmgCapacity() const;
    int32 GetSmgRounds() const;
    void RestoreSmg(bool Owned,int32 Ammo);
    bool IsSmgEquipped() const;
    bool HasGameMines() const;
    int32 GetGameMineStock() const;
    bool IsGameMineEquipped() const;
    void RestoreGameMines(bool Owned,int32 Stock);
    bool CommitTankCredit(unsigned& Progress,TFunctionRef<bool()> Save);
    int32 GetLauncherCapacity() const;
    int32 GetLauncherRounds() const;
    bool IsLauncherEquipped() const;
    void RestoreLauncher(bool Owned,int32 Ammo);
    InventoryRules::AwardResult SpendLauncherDurably(TFunctionRef<bool()> Save);
    bool ConsumeSmgRound();
    bool IsHandgunEquipped() const;
    bool ConsumeHandgunRound();
    bool IsStunEquipped() const { return IsHandgunEquipped(); } // legacy source adapter
    bool ConsumeStunRound() { return ConsumeHandgunRound(); }
    bool ConsumeRation();
    int32 GetHandgunRounds() const;
    int32 GetStunRounds() const { return GetHandgunRounds(); } // legacy checkpoint callers

    // Designed for eventual room/item pickup and mission SaveGame integration.
    InventoryRules::AwardResult AwardDurably(FName Id,int32 Count,bool bWeapon,TFunctionRef<bool()> Save);
    bool AwardItem(FName ItemId, int32 Count);
    bool AwardWeapon(FName WeaponId, int32 Ammo);
    void SetFeedback(const FString& Message);

private:
    UPROPERTY()
    TArray<FMGEquipmentEntry> Weapons;
    UPROPERTY()
    TArray<FMGEquipmentEntry> Items;

    unsigned RescueClass=1;
    int32 WeaponSelection = 0;
    int32 ItemSelection = 0;
    int32 EquippedWeapon = 0;
    int32 EquippedItem = 0;
    bool bWeaponWindowOpen = false;
    bool bItemWindowOpen = false;
    bool bConfiscated = true;
    FString Feedback;
    float FeedbackSeconds = 0.f;

    void SanitizeSelections();
    void MoveSelection(int32 Delta);
    InventoryRules::WindowResult FinishSelection(bool bWeapon,bool bRelease);
};
