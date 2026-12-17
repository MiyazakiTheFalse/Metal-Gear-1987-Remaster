#include "MGEquipmentComponent.h"
#include "MGRescueRankRules.h"
#include "MGInventoryRules.h"
#include "MGKeycardRules.h"
#include "MGSpecialistRules.h"
#include "MGTankRules.h"
#include "MGPersonalKitRules.h"
#include "MGEquipmentCatalogRow.h"

UMGEquipmentComponent::UMGEquipmentComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UMGEquipmentComponent::BeginPlay()
{
    Super::BeginPlay();
    Weapons = {
        {FName(TEXT("NONE")), TEXT("NO WEAPON"), 0, true, false},
        {FName(TEXT("HANDGUN")), TEXT("HANDGUN"), 8, true, false},
        {FName(TEXT("SMG")), TEXT("SUBMACHINE GUN"), 0, false, false},
        {FName(TEXT("GRENADE_LAUNCHER")), TEXT("GRENADE LAUNCHER"), 0, false, false},
        {FName(TEXT("MINE")), TEXT("MINE"), 0, false, false}
    };
    Items = {
        {FName(TEXT("NONE")), TEXT("NO ITEM"), 0, true, false},
        {FName(TEXT("RATION")), TEXT("RATION"), 1, true, true},
        {FName(TEXT("CARD1")), TEXT("KEYCARD 1"), 0, false, false},
        {FName(TEXT("UNIFORM_FIELD")), TEXT("FIELD FATIGUES"), 0, true, false},
        {FName(TEXT("UNIFORM_MAINT")), TEXT("MAINT. COVERALLS"), 0, false, false},
        {FName(TEXT("UNIFORM_ENEMY")), TEXT("ENEMY UNIFORM"), 0, false, false},
        {FName(TEXT("CARD3")), TEXT("CARD 3"), 0, false, false},
        {FName(TEXT("CHARGE")), TEXT("BREACH CHARGE"), 0, false, true},
        {FName(TEXT("CHAFF")), TEXT("CHAFF"), 0, false, true},
        {FName(TEXT("CARD2")), TEXT("KEYCARD 2"), 0, false, false},
        {FName(TEXT("BLAST_SUIT")), TEXT("BLAST SUIT"), 0, false, false},
        {FName(TEXT("INFRARED")), TEXT("INFRARED GOGGLES"), 0, false, false},
        {FName(TEXT("PARACHUTE")), TEXT("PARACHUTE"), 0, false, false},
        {FName(TEXT("TRANSMITTER")), TEXT("UNKNOWN TRANSMITTER"), 0, false, false},
        {FName(TEXT("GAS_MASK")), TEXT("GAS MASK"), 0, false, false},
        {FName(TEXT("WADERS")), TEXT("WADERS"), 0, false, false},
        {FName(TEXT("MINE_DETECTOR")), TEXT("MINE DETECTOR"), 0, false, false},
        {FName(TEXT("CARD4")), TEXT("KEYCARD 4"), 0, false, false},
        {FName(TEXT("CARD5")), TEXT("KEYCARD 5"), 0, false, false},
        {FName(TEXT("CARD6")), TEXT("KEYCARD 6"), 0, false, false},
        {FName(TEXT("CARD7")), TEXT("KEYCARD 7"), 0, false, false},
        {FName(TEXT("CARD8")), TEXT("KEYCARD 8"), 0, false, false},
        {FName(TEXT("SILENCER")), TEXT("SILENCER"), 0, false, false},
        {FName(TEXT("CARDBOARD_BOX")), TEXT("CARDBOARD BOX"), 0, false, false},
        {FName(TEXT("BINOCULARS")), TEXT("BINOCULARS"), 0, false, false},
        {FName(TEXT("CIGARETTES")), TEXT("CIGARETTES"), 0, false, false},
        {FName(TEXT("ANTENNA")), TEXT("RADIO ANTENNA"), 0, false, false},
        {FName(TEXT("COMPASS")), TEXT("SURVEY COMPASS"), 0, false, false},
        {FName(TEXT("OXYGEN")), TEXT("DIVING AIR KIT"), 0, false, false}
    };
    // Native Content Drawer labels are presentation only: never grant ownership,
    // change slot order, or override mission-controlled quantities.
    if(const auto* Catalog=LoadObject<UDataTable>(nullptr,TEXT("/Game/Equipment/DT_EquipmentCatalog.DT_EquipmentCatalog"))){
        if(Catalog->GetRowStruct()==FMGEquipmentCatalogRow::StaticStruct()){
            auto ApplyLabels=[Catalog](TArray<FMGEquipmentEntry>& Entries){
                for(auto& Entry:Entries){
                    if(Entry.Id==FName(TEXT("NONE")))continue;
                    const auto* Row=Catalog->FindRow<FMGEquipmentCatalogRow>(Entry.Id,TEXT("Equipment labels"),false);
                    if(Row&&!Row->Label.TrimStartAndEnd().IsEmpty())
                        Entry.Label=Row->Label.TrimStartAndEnd().ToUpper().Left(28);
                }
            };
            ApplyLabels(Weapons); ApplyLabels(Items);
        }
    }
    // A captured Snake cannot use pre-capture weapons or items.
    // Catalogue labels are presentation, not proof of J2ME placement.
    SetConfiscated(true);
}

void UMGEquipmentComponent::TickComponent(
    float DeltaSeconds, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaSeconds, TickType, ThisTickFunction);
    FeedbackSeconds = FMath::Max(0.f, FeedbackSeconds - FMath::Max(0.f, DeltaSeconds));
}

void UMGEquipmentComponent::SetFeedback(const FString& Message)
{
    Feedback = Message;
    FeedbackSeconds = 2.6f;
}

void UMGEquipmentComponent::SetWadersOwned(bool Owned){
    for(auto& E:Items)if(E.Id==FName(TEXT("WADERS")))E.bOwned=Owned;
    SanitizeSelections();
}
bool UMGEquipmentComponent::IsWadersEquipped() const{
    return Items.IsValidIndex(EquippedItem)&&Items[EquippedItem].Id==FName(TEXT("WADERS"))&&IsAvailable(Items[EquippedItem]);
}
void UMGEquipmentComponent::SetGasMaskOwned(bool Owned){
    for(auto& E:Items)if(E.Id==FName(TEXT("GAS_MASK")))E.bOwned=Owned;
    SanitizeSelections();
}
bool UMGEquipmentComponent::IsGasMaskEquipped() const{
    return Items.IsValidIndex(EquippedItem)&&Items[EquippedItem].Id==FName(TEXT("GAS_MASK"))&&IsAvailable(Items[EquippedItem]);
}
void UMGEquipmentComponent::SetTransmitterOwned(bool Owned){
    for(auto& E:Items)if(E.Id==FName(TEXT("TRANSMITTER")))E.bOwned=Owned;
    SanitizeSelections();
}
bool UMGEquipmentComponent::HasTransmitter() const{
    for(const auto& E:Items)if(E.Id==FName(TEXT("TRANSMITTER")))return IsAvailable(E);
    return false;
}
int32 UMGEquipmentComponent::GetAmmoCapacity() const{return RescueRank::AmmoCap(RescueClass);}
int32 UMGEquipmentComponent::GetRationCapacity() const{return RescueRank::RationCap(RescueClass);}
void UMGEquipmentComponent::SetRescueClass(unsigned Rank){
    RescueClass=FMath::Clamp(Rank,1u,4u);
    for(auto& E:Weapons)if(E.Id==FName(TEXT("HANDGUN")))E.Quantity=FMath::Clamp(E.Quantity,0,GetAmmoCapacity());
    for(auto& E:Weapons)if(E.Id==FName(TEXT("SMG")))E.Quantity=FMath::Clamp(E.Quantity,0,GetSmgCapacity());
    for(auto& E:Weapons)if(E.Id==FName(TEXT("GRENADE_LAUNCHER")))E.Quantity=FMath::Clamp(E.Quantity,0,GetLauncherCapacity());
    for(auto& E:Items)if(E.Id==FName(TEXT("RATION")))E.Quantity=FMath::Clamp(E.Quantity,0,GetRationCapacity());
    SanitizeSelections();
}
void UMGEquipmentComponent::SetConfiscated(bool bSeized)
{
    bConfiscated = bSeized;
    if (bConfiscated)
    {
        EquippedWeapon = 0;
        EquippedItem = 0;
        WeaponSelection = 0;
        ItemSelection = 0;
        bWeaponWindowOpen = false;
        bItemWindowOpen = false;
    }
}
bool UMGEquipmentComponent::IsAvailable(const FMGEquipmentEntry& Entry) const
{
    const bool bClothing=Entry.Id==FName(TEXT("UNIFORM_FIELD")) || Entry.Id==FName(TEXT("UNIFORM_MAINT")) || Entry.Id==FName(TEXT("UNIFORM_ENEMY"));
    return Entry.bOwned && (Entry.Id == FName(TEXT("NONE")) || bClothing || !bConfiscated)
           && (!Entry.bConsumable || Entry.Quantity > 0);
}

void UMGEquipmentComponent::SetOpeningCards(bool Card1,bool Card2)
{
    for(auto& E:Items){
        if(E.Id==FName(TEXT("CARD1"))){E.bOwned=Card1;E.Quantity=0;}
        if(E.Id==FName(TEXT("CARD2"))){E.bOwned=Card2;E.Quantity=0;}
    }
    SanitizeSelections();
}
void UMGEquipmentComponent::RestoreCardMask(uint32 Mask)
{
    for(int32 Number=1;Number<=8;++Number){
        const FName Id(*FString::Printf(TEXT("CARD%d"),Number));
        for(auto& E:Items)if(E.Id==Id){E.bOwned=Keycards::Owns(Mask,Number);E.Quantity=0;break;}
    }
    SanitizeSelections();
}
void UMGEquipmentComponent::RestoreOpeningInventory(bool Weapon,bool Card1,bool Card2,int32 Ammo,int32 Rations)
{
    SetConfiscated(false);
    for(auto& E:Weapons)if(E.Id==FName(TEXT("HANDGUN"))){E.bOwned=Weapon;E.Quantity=Weapon?FMath::Clamp(Ammo,0,GetAmmoCapacity()):0;}
    for(auto& E:Items){
        if(E.Id==FName(TEXT("RATION"))){E.bOwned=Rations>0;E.Quantity=FMath::Clamp(Rations,0,GetRationCapacity());}
        if(E.Id==FName(TEXT("CHAFF"))){E.bOwned=false;E.Quantity=0;}
    }
    RestoreCardMask(Keycards::Existing(Card1,Card2,false));
}
void UMGEquipmentComponent::SyncUpperItems(bool Blast,bool Infrared,bool Parachute)
{
    for(auto& E:Items){
        if(E.Id==FName(TEXT("BLAST_SUIT")))E.bOwned=Blast;
        if(E.Id==FName(TEXT("INFRARED")))E.bOwned=Infrared;
        if(E.Id==FName(TEXT("PARACHUTE")))E.bOwned=Parachute;
    }
    SanitizeSelections();
}
bool UMGEquipmentComponent::IsInfraredEquipped() const
{
    return !bConfiscated&&Items.IsValidIndex(EquippedItem)&&
        Items[EquippedItem].Id==FName(TEXT("INFRARED"))&&IsAvailable(Items[EquippedItem]);
}
void UMGEquipmentComponent::SetMaintenanceOwned(bool bOwned)
{
    for(auto& Entry:Items) if(Entry.Id==FName(TEXT("UNIFORM_MAINT"))) Entry.bOwned=bOwned;
    SanitizeSelections();
}
void UMGEquipmentComponent::SetEnemyOwned(bool bOwned)
{
    for(auto& E:Items)if(E.Id==FName(TEXT("UNIFORM_ENEMY")))E.bOwned=bOwned;
    SanitizeSelections();
}
void UMGEquipmentComponent::SyncAnnexItems(bool Card,bool Charge)
{
    for(auto& E:Items){
        if(E.Id==FName(TEXT("CARD3"))){E.bOwned=Card;E.Quantity=0;}
        if(E.Id==FName(TEXT("CHARGE"))){E.bOwned=Charge;E.Quantity=Charge?1:0;}
    }
    SanitizeSelections();
}
void UMGEquipmentComponent::RestoreAnnexEquipment(int32 Ammo,int32 Rations,bool Card,bool Charge,int32 Chaff)
{
    SetConfiscated(false);
    for(auto& E:Weapons)if(E.Id==FName(TEXT("HANDGUN"))){E.bOwned=true;E.Quantity=FMath::Clamp(Ammo,0,GetAmmoCapacity());}
    for(auto& E:Items)if(E.Id==FName(TEXT("RATION"))){E.bOwned=true;E.Quantity=FMath::Clamp(Rations,0,GetRationCapacity());}
    for(auto& E:Items)if(E.Id==FName(TEXT("CHAFF"))){E.bOwned=true;E.Quantity=FMath::Clamp(Chaff,0,2);}
    SyncAnnexItems(Card,Charge);
}
InventoryRules::AwardResult UMGEquipmentComponent::MutateDurably(TFunctionRef<bool()> Mutate,TFunctionRef<bool()> Save)
{
    const auto OldWeapons=Weapons, OldItems=Items;
    const int32 OldWeaponSelection=WeaponSelection, OldItemSelection=ItemSelection;
    const int32 OldEquippedWeapon=EquippedWeapon, OldEquippedItem=EquippedItem;
    const bool OldWeaponWindow=bWeaponWindowOpen, OldItemWindow=bItemWindowOpen, OldConfiscated=bConfiscated;
    const auto OldFeedback=Feedback;
    const float OldFeedbackSeconds=FeedbackSeconds;
    const unsigned OldClass=RescueClass;
    return InventoryRules::DurableMutation(Mutate,Save,[&]{
        Weapons=OldWeapons; Items=OldItems;
        WeaponSelection=OldWeaponSelection; ItemSelection=OldItemSelection;
        EquippedWeapon=OldEquippedWeapon; EquippedItem=OldEquippedItem;
        bWeaponWindowOpen=OldWeaponWindow; bItemWindowOpen=OldItemWindow; bConfiscated=OldConfiscated;
        Feedback=OldFeedback; FeedbackSeconds=OldFeedbackSeconds; RescueClass=OldClass;
    });
}
InventoryRules::AwardResult UMGEquipmentComponent::ResupplyDurably(TFunctionRef<bool()> Save)
{
    for(auto& E:Weapons)if(E.Id==FName(TEXT("HANDGUN")))
        return InventoryRules::RefillReserve(E.Quantity,GetAmmoCapacity(),E.bOwned,bConfiscated,Save);
    return InventoryRules::AwardResult::Rejected;
}
int32 UMGEquipmentComponent::GetRationCount() const
{
    for(const auto& E:Items)if(E.Id==FName(TEXT("RATION")))return E.Quantity;
    return 0;
}
int32 UMGEquipmentComponent::GetChaffCount() const
{
    for(const auto& E:Items)if(E.Id==FName(TEXT("CHAFF")))return E.Quantity;
    return 0;
}
bool UMGEquipmentComponent::ConsumeChaff()
{
    if(bConfiscated||!Items.IsValidIndex(EquippedItem))return false;
    auto& E=Items[EquippedItem];
    if(E.Id!=FName(TEXT("CHAFF"))||!IsAvailable(E))return false;
    --E.Quantity;
    SanitizeSelections();
    return true;
}
void UMGEquipmentComponent::OpenWeaponWindow()
{
    if(bWeaponWindowOpen)return;
    CancelEquipmentWindows();
    SanitizeSelections();
    bWeaponWindowOpen=true;
    WeaponSelection=EquippedWeapon;
}
InventoryRules::WindowResult UMGEquipmentComponent::CloseWeaponWindow()
{
    return FinishSelection(true,true);
}
void UMGEquipmentComponent::OpenItemWindow()
{
    if(bItemWindowOpen)return;
    CancelEquipmentWindows();
    SanitizeSelections();
    bItemWindowOpen=true;
    ItemSelection=EquippedItem;
}
InventoryRules::WindowResult UMGEquipmentComponent::CloseItemWindow()
{
    return FinishSelection(false,true);
}
void UMGEquipmentComponent::CancelEquipmentWindows()
{
    FinishSelection(true,false);
    FinishSelection(false,false);
}
void UMGEquipmentComponent::SelectionPrevious() { MoveSelection(-1); }
void UMGEquipmentComponent::SelectionNext() { MoveSelection(+1); }
void UMGEquipmentComponent::MoveSelection(int32 Delta)
{
    TArray<FMGEquipmentEntry>* List = nullptr;
    int32* Index = nullptr;
    if (bWeaponWindowOpen) { List=&Weapons; Index=&WeaponSelection; }
    else if (bItemWindowOpen) { List=&Items; Index=&ItemSelection; }
    if (!List || List->IsEmpty()) return;
    // Skip inaccessible entries; NONE always provides a valid exit from selection.
    *Index = InventoryRules::NextAvailable(*Index,List->Num(),Delta,
        [this,List](int I){return IsAvailable((*List)[I]);});
}
InventoryRules::WindowResult UMGEquipmentComponent::FinishSelection(bool bWeapon,bool bRelease)
{
    const auto& List=bWeapon?Weapons:Items;
    bool& Open=bWeapon?bWeaponWindowOpen:bItemWindowOpen;
    int32& Selection=bWeapon?WeaponSelection:ItemSelection;
    int32& Equipped=bWeapon?EquippedWeapon:EquippedItem;
    const auto Result=InventoryRules::CloseSelection(Open,bRelease,List.IsValidIndex(Selection)&&IsAvailable(List[Selection]));
    if(Result==InventoryRules::WindowResult::Ignored)return Result;
    Open=false;
    if(Result==InventoryRules::WindowResult::Confirmed)Equipped=Selection;
    Selection=Equipped;
    return Result;
}

bool UMGEquipmentComponent::IsHandgunEquipped() const
{
    return !bConfiscated && Weapons.IsValidIndex(EquippedWeapon)
        && Weapons[EquippedWeapon].Id == FName(TEXT("HANDGUN"))
        && IsAvailable(Weapons[EquippedWeapon]);
}
int32 UMGEquipmentComponent::GetHandgunRounds() const
{
    for (const auto& Entry : Weapons)
        if (Entry.Id == FName(TEXT("HANDGUN"))) return Entry.Quantity;
    return 0;
}
bool UMGEquipmentComponent::ConsumeHandgunRound()
{
    if (!IsHandgunEquipped()) return false;
    FMGEquipmentEntry& Slot = Weapons[EquippedWeapon];
    if (Slot.Quantity <= 0)
    {
        SetFeedback(TEXT("NO AMMO"));
        return false;
    }
    --Slot.Quantity;
    return true;
}
bool UMGEquipmentComponent::ConsumeRation()
{
    if (bConfiscated || !Items.IsValidIndex(EquippedItem)
        || Items[EquippedItem].Id != FName(TEXT("RATION")))
        return false;
    FMGEquipmentEntry& Ration = Items[EquippedItem];
    if (!IsAvailable(Ration)) return false;
    --Ration.Quantity;
    SanitizeSelections();
    return true;
}
InventoryRules::AwardResult UMGEquipmentComponent::AwardDurably(FName Id,int32 Count,bool bWeapon,TFunctionRef<bool()> Save)
{
    using InventoryRules::AwardResult;
    if(bConfiscated||Id.IsNone()||Id==FName(TEXT("NONE")))return AwardResult::Rejected;
    auto& Entries=bWeapon?Weapons:Items;
    for(auto& Entry:Entries)if(Entry.Id==Id){
        // AwardItem/Weapon only mutate this entry. Save must not refresh actors
        // or alter inventory; the caller performs presentation afterwards.
        return InventoryRules::DurableAward(Entry,[&]{return bWeapon?AwardWeapon(Id,Count):AwardItem(Id,Count);},Save);
    }
    return AwardResult::Rejected;
}
bool UMGEquipmentComponent::AwardItem(FName Id, int32 Count)
{
    if(bConfiscated||Id.IsNone()||Id==FName(TEXT("NONE")))return false;
    for(auto& E:Items)if(E.Id==Id){
        const int32 Cap=Id==FName(TEXT("RATION"))?GetRationCapacity():
            Id==FName(TEXT("CHAFF"))?2:Id==FName(TEXT("CHARGE"))?1:0;
        return InventoryRules::AwardStock(E.bOwned,E.Quantity,Count,Cap,
            E.bConsumable?InventoryRules::StockKind::Consumable:InventoryRules::StockKind::Ownership);
    }
    return false;
}
bool UMGEquipmentComponent::AwardWeapon(FName Id, int32 Ammo)
{
    if(bConfiscated||Id.IsNone()||Id==FName(TEXT("NONE")))return false;
    for(auto& E:Weapons)if(E.Id==Id){
        const int32 Cap=Id==FName(TEXT("HANDGUN"))?GetAmmoCapacity():
            Id==FName(TEXT("SMG"))?GetSmgCapacity():
            Id==FName(TEXT("GRENADE_LAUNCHER"))?GetLauncherCapacity():
            Id==FName(TEXT("MINE"))?int32(TankGame::Capacity):0;
        return InventoryRules::AwardStock(E.bOwned,E.Quantity,Ammo,Cap,InventoryRules::StockKind::Weapon);
    }
    return false;
}

bool UMGEquipmentComponent::IsBlastSuitEquipped() const
{
    return !bConfiscated&&Items.IsValidIndex(EquippedItem)&&
        Items[EquippedItem].Id==FName(TEXT("BLAST_SUIT"))&&IsAvailable(Items[EquippedItem]);
}

bool UMGEquipmentComponent::HasItem(FName Id) const
{
    for(const auto& Entry:Items)if(Entry.Id==Id)return IsAvailable(Entry);
    return false;
}
bool UMGEquipmentComponent::HasKeycard(int32 Number) const
{
    return InventoryRules::ValidCard(Number)&&HasItem(FName(*FString::Printf(TEXT("CARD%d"),Number)));
}
bool UMGEquipmentComponent::IsItemEquipped(FName Id) const
{
    return Items.IsValidIndex(EquippedItem)&&Items[EquippedItem].Id==Id&&IsAvailable(Items[EquippedItem]);
}

int32 UMGEquipmentComponent::GetSmgCapacity() const { return GetAmmoCapacity()*2; }
int32 UMGEquipmentComponent::GetSmgRounds() const {
    for(const auto& E:Weapons)if(E.Id==FName(TEXT("SMG")))return E.Quantity;
    return 0;
}
void UMGEquipmentComponent::RestoreSmg(bool Owned,int32 Ammo){
    for(auto& E:Weapons)if(E.Id==FName(TEXT("SMG"))){
        E.bOwned=Owned;E.Quantity=Owned?FMath::Clamp(Ammo,0,GetSmgCapacity()):0;
    }
    SanitizeSelections();
}
bool UMGEquipmentComponent::IsSmgEquipped() const{
    return !bConfiscated&&Weapons.IsValidIndex(EquippedWeapon)&&
        Weapons[EquippedWeapon].Id==FName(TEXT("SMG"))&&IsAvailable(Weapons[EquippedWeapon]);
}
bool UMGEquipmentComponent::ConsumeSmgRound(){
    if(!IsSmgEquipped()||Weapons[EquippedWeapon].Quantity<=0)return false;
    --Weapons[EquippedWeapon].Quantity;return true;
}

void UMGEquipmentComponent::SetSilencerOwned(bool Owned){
    for(auto& E:Items)if(E.Id==FName(TEXT("SILENCER")))E.bOwned=Owned;
    SanitizeSelections();
}

void UMGEquipmentComponent::SetCardboardOwned(bool Owned){
    for(auto& E:Items)if(E.Id==FName(TEXT("CARDBOARD_BOX")))E.bOwned=Owned;
    SanitizeSelections();
}

void UMGEquipmentComponent::SetBinocularsOwned(bool Owned){
    for(auto& E:Items)if(E.Id==FName(TEXT("BINOCULARS")))E.bOwned=Owned;
    SanitizeSelections();
}

void UMGEquipmentComponent::SetPersonalKit(bool bCampaign){
    for(auto& E:Items)if(E.Id==FName(TEXT("CIGARETTES"))){
        E.bOwned=PersonalKit::OwnsPack(bCampaign);E.Quantity=0;
    }
    SanitizeSelections();
}

void UMGEquipmentComponent::SanitizeSelections()
{
    auto Clean=[this](const TArray<FMGEquipmentEntry>& Entries,int32 Index){
        return InventoryRules::SafeSelection(Index,Entries.Num(),
            [this,&Entries](int I){return IsAvailable(Entries[I]);});
    };
    EquippedWeapon=Clean(Weapons,EquippedWeapon);
    EquippedItem=Clean(Items,EquippedItem);
    WeaponSelection=Clean(Weapons,WeaponSelection);
    ItemSelection=Clean(Items,ItemSelection);
}
FName UMGEquipmentComponent::GetEquippedWeaponId() const
{
    return Weapons.IsValidIndex(EquippedWeapon)&&IsAvailable(Weapons[EquippedWeapon])
        ?Weapons[EquippedWeapon].Id:NAME_None;
}
FName UMGEquipmentComponent::GetEquippedItemId() const
{
    return Items.IsValidIndex(EquippedItem)&&IsAvailable(Items[EquippedItem])
        ?Items[EquippedItem].Id:NAME_None;
}
void UMGEquipmentComponent::RestoreEquippedIds(FName WeaponId,FName ItemId)
{
    auto Resolve=[this](const TArray<FMGEquipmentEntry>& Entries,FName Id){
        return InventoryRules::ResolveSelection(Entries.Num(),[this,&Entries,Id](int I){
            return Entries[I].Id==Id&&IsAvailable(Entries[I]);
        });
    };
    EquippedWeapon=WeaponSelection=bConfiscated?0:Resolve(Weapons,WeaponId);
    EquippedItem=ItemSelection=bConfiscated?0:Resolve(Items,ItemId);
    bWeaponWindowOpen=bItemWindowOpen=false;
}

int32 UMGEquipmentComponent::GetLauncherCapacity() const{return Specialist::Capacity(RescueClass);}
int32 UMGEquipmentComponent::GetLauncherRounds() const{
    for(const auto& E:Weapons)if(E.Id==FName(TEXT("GRENADE_LAUNCHER")))return E.Quantity;
    return 0;
}
bool UMGEquipmentComponent::IsLauncherEquipped() const{
    return Weapons.IsValidIndex(EquippedWeapon)&&Weapons[EquippedWeapon].Id==FName(TEXT("GRENADE_LAUNCHER"))&&IsAvailable(Weapons[EquippedWeapon]);
}
void UMGEquipmentComponent::RestoreLauncher(bool Owned,int32 Ammo){
    const auto Stock=Specialist::Restore(true,Owned,Ammo,RescueClass);
    for(auto& E:Weapons)if(E.Id==FName(TEXT("GRENADE_LAUNCHER"))){E.bOwned=Stock.Owned;E.Quantity=Stock.Rounds;}
    SanitizeSelections();
}
InventoryRules::AwardResult UMGEquipmentComponent::SpendLauncherDurably(TFunctionRef<bool()> Save){
    if(!IsLauncherEquipped())return InventoryRules::AwardResult::Rejected;
    return Specialist::Spend(Weapons[EquippedWeapon].Quantity,true,Save);
}

bool UMGEquipmentComponent::HasGameMines()const{
    for(const auto& E:Weapons)if(E.Id==FName(TEXT("MINE")))return E.bOwned&&!bConfiscated;
    return false;
}
int32 UMGEquipmentComponent::GetGameMineStock()const{
    for(const auto& E:Weapons)if(E.Id==FName(TEXT("MINE")))return E.Quantity;
    return 0;
}
bool UMGEquipmentComponent::IsGameMineEquipped()const{
    return Weapons.IsValidIndex(EquippedWeapon)&&Weapons[EquippedWeapon].Id==FName(TEXT("MINE"))&&IsAvailable(Weapons[EquippedWeapon]);
}
void UMGEquipmentComponent::RestoreGameMines(bool Owned,int32 Stock){
    for(auto& E:Weapons)if(E.Id==FName(TEXT("MINE"))){E.bOwned=Owned;E.Quantity=TankGame::RestoreStock(true,Owned,Stock);}
    SanitizeSelections();
}
bool UMGEquipmentComponent::CommitTankCredit(unsigned& Progress,TFunctionRef<bool()> Save){
    if(!HasGameMines())return false;
    for(auto& E:Weapons)if(E.Id==FName(TEXT("MINE")))
        return TankGame::Credit(Progress,E.Quantity,true,Save);
    return false;
}
