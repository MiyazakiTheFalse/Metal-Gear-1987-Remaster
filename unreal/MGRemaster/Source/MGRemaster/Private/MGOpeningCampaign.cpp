#include "MGGrayFoxMission.h"
#include "MGOpeningRules.h"
#include "MGExteriorRules.h"
#include "MGGrayFoxSaveGame.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGGuardActor.h"
#include "MGFoundry.h"
#include "MGSecurityDoor.h"
#include "MGKeycardRules.h"
#include "MGEquipmentPickup.h"
#include "Camera/CameraActor.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "mg_legacy_core.h"

namespace {
const FString OpeningSlot=TEXT("GrayFoxSliceV1"); // existing transfer and rescue slot
enum Target { PickupPistol, CardOne, PickupFood, CardTwo, RescuePrisoner, CapturePoint, ReservePoint, Count };
constexpr Opening::Bit Bits[]={Opening::Weapon,Opening::Card1,Opening::Ration,Opening::Card2,Opening::Intel};
}
void AMGGrayFoxMission::CreateOpening(){
    using namespace Opening;
    SpawnBlock(TEXT("OpeningFloor"),FVector(-6600,0,-150),FVector(60,20,1),true);
    for(const auto& B:Blocks)
        SpawnBlock(TEXT("OpeningStructure"),FVector(B.X,B.Y,B.H*.5-100),FVector(B.W,B.D,B.H)*.01,true);
    OpeningGate1=CreateNumberedDoor(FVector(-7200,0,90),FVector(.48,4,3.8),1);
    OpeningGate2=CreateNumberedDoor(FVector(-5200,0,90),FVector(.48,4,3.8),2);
    const Point Points[]={Opening::Pistol,FirstCard,Opening::Food,SecondCard,Opening::Prisoner,Opening::Capture,Opening::Reserve};
    OpeningTargets.SetNumZeroed(Count);
    for(int32 I=0;I<Count;++I){
        const auto& P=Points[I];
        const bool Person=I==RescuePrisoner;
        AStaticMeshActor* A=nullptr;
        if(I==PickupPistol||I==PickupFood){
            auto* Pickup=GetWorld()->SpawnActor<AMGEquipmentPickup>(FVector(P.X,P.Y,-38),FRotator::ZeroRotator);
            if(Pickup){
                Pickup->EquipmentId=I==PickupPistol?TEXT("HANDGUN"):TEXT("RATION");
                Pickup->bWeapon=I==PickupPistol;
                Pickup->Quantity=I==PickupPistol?8:1;
                Pickup->GetStaticMeshComponent()->SetWorldScale3D(FVector(.7,.7,1.24));
                Pickup->Tags.Add(TEXT("Station"));
                MGFoundry::DressBlock(Pickup->GetStaticMeshComponent(),TEXT("Station"));
            }
            A=Pickup;
        }else A=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,Person?-11:-38),
                            Person?FVector(.5,.5,1.78):FVector(.7,.7,1.24),true);
        OpeningTargets[I]=A;
        if(A){
            A->Tags.Add(TEXT("MG_Breachable"));
            if(Person)MGFoundry::DressRunner(A->GetStaticMeshComponent());
            else MGFoundry::DressConsole(A->GetStaticMeshComponent(),I==CardOne?1:I==CardTwo?2:3,false);
        }
    }
    CreateMercenaryStore();
    // Keep the first cinematic/observation refuge outside all patrol perception ranges.
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Guards));++I){
        const auto& G=Guards[I];
        if(auto* Guard=GetWorld()->SpawnActor<AMGGuardActor>(FVector(G.X,G.Y,-11),FRotator(0,0,0)))
            Guard->ConfigureOpeningSecurity(I==1);
    }
    for(int X=-9300;X<=-3900;X+=600){
        auto* L=NewObject<UPointLightComponent>(this);
        L->SetWorldLocation(FVector(X,0,230));
        L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(6800);
        L->SetAttenuationRadius(1050);L->SetCastShadows(false);
        L->SetLightColor(X<-7800?FLinearColor(.66f,.82f,1.f):FLinearColor(.92f,.88f,.74f));
        L->RegisterComponent();
    }
    CreateExterior();
    CreateOpeningVentilation();
    CreateBellHouse();
    RefreshOpening();
}
void AMGGrayFoxMission::RefreshOpening(){
    auto Remove=[](AStaticMeshActor*& A){if(IsValid(A))A->Destroy();A=nullptr;};
    if(bSilencerOwned)Remove(OpeningSilencer);
    RefreshExterior();
    RefreshOpeningVentilation();
    RefreshBellHouse();
    // Existing progression bits remain authoritative, including Gate 1's weapon prerequisite.
    const unsigned Cards=Keycards::Existing(Opening::Has(OpeningProgress,Opening::Card1),Opening::Has(OpeningProgress,Opening::Card2),false);
    if(auto* Door=Cast<AMGSecurityDoor>(OpeningGate1))Door->ApplyCardState(Cards,Opening::Gate1(OpeningProgress));
    if(auto* Door=Cast<AMGSecurityDoor>(OpeningGate2))Door->ApplyCardState(Cards,Opening::Gate2(OpeningProgress));
    for(int32 I=0;I<CapturePoint;++I)
        if(OpeningTargets.IsValidIndex(I)&&Opening::Has(OpeningProgress,Bits[I]))Remove(OpeningTargets[I]);
}
void AMGGrayFoxMission::InitializeOpening(AMGPlayerCharacter* Player){
    using namespace Opening;
    // Move the platform before movement resolves its current walkable base.
    Player->GetCharacterMovement()->AddTickPrerequisiteActor(this);
    const auto P=(OpeningProgress&~unsigned(Brief))==0?Point{Exterior::StartX,Exterior::StartY}:Anchor(OpeningProgress);
    Player->SetActorLocation(FVector(P.X,P.Y,-11),false,nullptr,ETeleportType::TeleportPhysics);
    CurrentLocation=Player->GetActorLocation();
    if(auto* E=Player->GetEquipment())
        E->RestoreOpeningInventory(Has(OpeningProgress,Weapon),Has(OpeningProgress,Card1),
            Has(OpeningProgress,Card2),OpeningAmmo,OpeningRations);
    if(Player->GetEquipment())Player->GetEquipment()->SetGasMaskOwned(Has(OpeningProgress,GasMask));
    if(Player->GetEquipment())Player->GetEquipment()->SetPersonalKit(true);
    if(Player->GetEquipment())Player->GetEquipment()->SetWadersOwned(bWadersOwned);
    if(Player->GetEquipment())Player->GetEquipment()->SetBinocularsOwned(bBinocularsOwned);
    if(Player->GetEquipment())Player->GetEquipment()->SetSilencerOwned(bSilencerOwned);
    if(Player->GetEquipment())Player->GetEquipment()->SetCardboardOwned(bCardboardOwned);
    if(bOpeningRestored&&Player->GetEquipment())Player->GetEquipment()->RestoreEquippedIds(SavedWeaponId,SavedItemId);
    bPlayerInitialised=true;
    auto* PC=Cast<APlayerController>(Player->GetController());
    if(PC)PC->SetControlRotation(FRotator(-8,0,0));
    if(!Has(OpeningProgress,Brief)){
        if(PC){
            const FVector Eye(-12000,-740,300),Focus(-10200,200,20);
            OpeningCamera=GetWorld()->SpawnActor<ACameraActor>(Eye,(Focus-Eye).Rotation());
            if(IsValid(OpeningCamera)){
                IntroRemaining=12.f;
                Player->SetOpeningCinematic(true);
                PC->SetViewTarget(OpeningCamera);
                return;
            }
        }
        FinishOpeningIntro(Player);
    }else{
        Dialogue=TEXT("Operation Intrude N313 / checkpoint restored.");
        DialogueTimeRemaining=4.f;
    }
}
FString AMGGrayFoxMission::GetOpeningIntroText() const {
    if(IntroRemaining>8.f)return TEXT("1995 / OUTER HEAVEN\nGray Fox: Command... I've found something. [Signal lost]");
    if(IntroRemaining>4.f)return TEXT("BIG BOSS: Snake, this is Operation Intrude N313. Find Gray Fox.");
    return TEXT("SNAKE: Understood. I'll find a way inside.");
}
void AMGGrayFoxMission::FinishOpeningIntro(AMGPlayerCharacter* Player){
    IntroRemaining=0;
    Player->SetOpeningCinematic(false);
    if(auto* PC=Cast<APlayerController>(Player->GetController()))PC->SetViewTarget(Player);
    if(IsValid(OpeningCamera))OpeningCamera->Destroy();
    OpeningCamera=nullptr;
    OpeningProgress=Opening::Acquire(OpeningProgress,Opening::Brief);
    if(!SaveOpening(Player))Player->NotifyFeedback(TEXT("CHECKPOINT NOT SAVED / RETRY AT NEXT PICKUP"),TEXT("denied"));
    Dialogue=TEXT("BIG BOSS: Follow the shore to Building 1. Watch the road patrol; check the supply lorries.");
    DialogueTimeRemaining=6.f;
}
void AMGGrayFoxMission::TickOpening(float Dt,AMGPlayerCharacter* Player){
    if(!Player||Player->GetHealth()<=0)return;
    CurrentLocation=Player->GetActorLocation();
    UpdateGuardAlert();
    if(!IsOpeningIntro()){
        TickServiceCar(Dt,Player);
        TickOpeningVentilation(Dt,Player);
        TickMercenaryStore(Player);
    }
    if(IntroRemaining>0.f){
        const float Before=IntroRemaining;
        IntroRemaining=FMath::Max(0.f,IntroRemaining-FMath::Max(0.f,Dt));
        if(Before>8.f&&IntroRemaining<=8.f&&IsValid(OpeningCamera)){
            const FVector Eye(-11920,-600,210),Focus(-11800,0,-10);
            OpeningCamera->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
        }
        if(IntroRemaining<=0.f)FinishOpeningIntro(Player);
    }
}
int32 AMGGrayFoxMission::FocusedOpening(const AMGPlayerCharacter* Player) const {
    for(int32 I=0;I<OpeningTargets.Num();++I)
        if(CanReach(Player,OpeningTargets[I],I==RescuePrisoner?210.f:185.f))return I;
    return INDEX_NONE;
}
FString AMGGrayFoxMission::OpeningPrompt(const AMGPlayerCharacter* Player) const {
    if(IsOpeningIntro())return TEXT("E / X   Skip briefing");
    const int32 Ext=FocusedExterior(Player);
    if(Ext!=INDEX_NONE)return ExteriorPrompt(Ext);
    const int32 Vent=FocusedVentilation(Player);
    if(Vent!=INDEX_NONE)return VentilationPrompt(Vent);
    const auto Use=FocusedBellHouse(Player);
    if(Use!=EBellUse::None)return BellPrompt(Use);
    if(!bSilencerOwned&&Opening::Gate2(OpeningProgress)&&CanReach(Player,OpeningSilencer,185.f))
        return bMercenariesDefeated?TEXT("E / X   Take silencer (optional)"):TEXT("SECURE STORE / FOUR GUARDS REMAIN");
    switch(FocusedOpening(Player)){
    case PickupPistol:return TEXT("E / X   Recover handgun");
    case CardOne:return TEXT("E / X   Take Card 1");
    case PickupFood:return TEXT("E / X   Take ration (optional)");
    case CardTwo:return TEXT("E / X   Take Card 2");
    case RescuePrisoner:return TEXT("E / X   Speak to prisoner (optional)");
    case CapturePoint:return TEXT("E / X   Inspect security transfer point");
    case ReservePoint:return Opening::Has(OpeningProgress,Opening::Weapon)?TEXT("E / X   Check ammunition reserve"):TEXT("Recover the weapon first");
    default:
        if(!Opening::Gate1(OpeningProgress)&&IsValid(OpeningGate1)&&FMath::Abs(Player->GetActorLocation().Z-OpeningGate1->GetActorLocation().Z)<150.&&CanReach(Player,OpeningGate1,185.f))
            return Opening::Has(OpeningProgress,Opening::Card1)?TEXT("CARD 01 / RECOVER HANDGUN FIRST"):TEXT("CARD 01 REQUIRED");
        if(!Opening::Gate2(OpeningProgress)&&IsValid(OpeningGate2)&&FMath::Abs(Player->GetActorLocation().Z-OpeningGate2->GetActorLocation().Z)<150.&&CanReach(Player,OpeningGate2,185.f))
            return TEXT("CARD 02 REQUIRED");
        return FString();
    }
}
FString AMGGrayFoxMission::OpeningObjective() const{
    if(IsOpeningIntro())return TEXT("Operation Intrude N313");
    if(CurrentLocation.Y>=1000 && BellHouse::Upstairs(CurrentLocation.Z)){
        if(!BellHouse::EastOpen(OpeningProgress))
            return TEXT("Find Card 2 downstairs in Security. Use the centre stairs.");
        return BellHouse::YardOpen(OpeningProgress)?
            TEXT("East stairs to Transfer. The yard return is open downstairs."):
            TEXT("East stairs to Transfer. West office opens the yard return.");
    }
    if(CurrentLocation.X<-9600)return TEXT("Reach the inner yard. Dry road or shallow-water approach; inspect lorries.");
    if(!Opening::Has(OpeningProgress,Opening::Weapon))return TEXT("Search the yard for equipment.");
    if(!Opening::Has(OpeningProgress,Opening::Card1))return TEXT("Find Card 1 and enter the security wing.");
    if(!Opening::Has(OpeningProgress,Opening::Card2))return TEXT("Explore the security wing. Find Card 2.");
    return TEXT("Investigate the transfer point beyond the east gate.");
}
bool AMGGrayFoxMission::SaveOpening(AMGPlayerCharacter* Player,bool bCapture){
    if(bCheckpointReadOnly||!Player||!Player->GetEquipment()||!Opening::Valid(OpeningProgress)||
       (bCapture&&!Opening::CanCapture(OpeningProgress)))return false;
    auto* E=Player->GetEquipment();
    auto* Save=Cast<UMGGrayFoxSaveGame>(UGameplayStatics::CreateSaveGameObject(UMGGrayFoxSaveGame::StaticClass()));
    if(!Save)return false;
    const int32 NextAmmo=FMath::Clamp(E->GetHandgunRounds(),0,RescueRank::AmmoCap(Rescue.Class()));
    const int32 NextRations=FMath::Clamp(E->GetRationCount(),0,RescueRank::RationCap(Rescue.Class()));
    Save->SchemaVersion=2;
    Save->bOpeningCampaign=true;
    Save->OpeningProgress=OpeningProgress;
    Save->bWadersOwned=bWadersOwned;
    Save->bBinocularsOwned=bBinocularsOwned;
    Save->bSilencerOwned=bSilencerOwned;
    Save->bCardboardOwned=bCardboardOwned;
    Save->bMercenariesDefeated=bMercenariesDefeated;
    Save->RescuedPrisoners=Rescue.Rescued;
    Save->HarmedPrisoners=Rescue.Harmed;
    Save->OpeningAmmo=NextAmmo;
    Save->OpeningRations=NextRations;
    if(!bCapture){Save->EquippedWeaponId=E->GetEquippedWeaponId();Save->EquippedItemId=E->GetEquippedItemId();}
    Save->MissionFlags=bCapture?uint32(MG_FOX_CAPTURED|MG_FOX_CONFISCATED):0u;
    Save->CheckpointLocation=bCapture?FVector(-950,0,-11):Player->GetActorLocation();
    if(!UGameplayStatics::SaveGameToSlot(Save,OpeningSlot,0))return false;
    OpeningAmmo=NextAmmo;OpeningRations=NextRations;return true;
}
bool AMGGrayFoxMission::InteractOpening(AMGPlayerCharacter* Player){
    if(!Player||Player->GetHealth()<=0)return false;
    if(IsOpeningIntro()){FinishOpeningIntro(Player);return true;}
    const int32 Ext=FocusedExterior(Player);
    if(Ext!=INDEX_NONE)return InteractExterior(Player,Ext);
    const int32 Vent=FocusedVentilation(Player);
    if(Vent!=INDEX_NONE)return InteractVentilation(Player,Vent);
    const auto Use=FocusedBellHouse(Player);
    if(Use!=EBellUse::None)return InteractBellHouse(Player,Use);
    if(!bSilencerOwned&&Opening::Gate2(OpeningProgress)&&CanReach(Player,OpeningSilencer,185.f)){
        if(!bMercenariesDefeated){Player->NotifyFeedback(TEXT("SECURE STORE / CLEAR FOUR GUARDS OR BYPASS"),TEXT("denied"));return true;}
        if(auto* Pickup=Cast<AMGEquipmentPickup>(OpeningSilencer)){
            const auto Result=Pickup->TryAwardDurably(Player->GetEquipment(),[&]{
                return Keycards::Commit(bSilencerOwned,true,[&]{return SaveOpening(Player);});
            });
            if(Result==InventoryRules::AwardResult::Committed){
                RefreshOpening();
                Player->NotifyFeedback(TEXT("SILENCER / EQUIP IN ITEMS FOR HANDGUN"),TEXT("select"));
            }else if(Result==InventoryRules::AwardResult::SaveFailed)
                Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / CACHE RETAINED"),TEXT("denied"));
        }
        return true;
    }
    const int32 I=FocusedOpening(Player);
    if(I==INDEX_NONE){
        const auto Prompt=OpeningPrompt(Player);
        if(Prompt.StartsWith(TEXT("CARD 0"))){Player->NotifyFeedback(Prompt,TEXT("denied"));return true;}
        return false;
    }
    if(I==CapturePoint){
        if(!Opening::CanCapture(OpeningProgress))return false;
        if(bUnderAlert){Player->NotifyFeedback(TEXT("BREAK CONTACT BEFORE INSPECTING"),TEXT("denied"));return true;}
        // Durable inventory snapshot BEFORE travel. Failed writes never strand Snake.
        if(!SaveOpening(Player,true)){
            Player->NotifyFeedback(TEXT("CAPTURE CHECKPOINT FAILED / RETRY"),TEXT("denied"));return true;
        }
        Player->NotifyFeedback(TEXT("SECURITY TRANSFER / CONTACT LOST"),TEXT("denied"));
        UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,TEXT("FromOpeningCapture"));
        return true;
    }
    if(I==ReservePoint){
        if(Opening::Has(OpeningProgress,Opening::Weapon)&&Player->GetEquipment()&&Player->GetEquipment()->ResupplyAnnex()){
            Player->NotifyFeedback(FString::Printf(TEXT("RESERVE / %d HANDGUN ROUNDS"),Player->GetEquipment()->GetAmmoCapacity()),TEXT("select"));
            if(!SaveOpening(Player))Player->NotifyFeedback(TEXT("CHECKPOINT WRITE FAILED"),TEXT("denied"));
        }else Player->NotifyFeedback(TEXT("WEAPON REQUIRED OR AMMUNITION SUFFICIENT"),TEXT("denied"));
        return true;
    }
    const auto Next=Opening::Acquire(OpeningProgress,Bits[I]);
    if(Next==OpeningProgress)return true;
    auto* E=Player->GetEquipment();
    if(!E)return false;
    if(I==CardOne||I==CardTwo){
        if(!Keycards::Commit(OpeningProgress,Next,[&]{return SaveOpening(Player);})){
            Player->NotifyFeedback(TEXT("CARD CHECKPOINT FAILED / CACHE RETAINED"),TEXT("denied"));return true;
        }
        E->SetOpeningCards(Opening::Has(Next,Opening::Card1),Opening::Has(Next,Opening::Card2));
        RefreshOpening();
        Player->NotifyFeedback(I==CardOne?(Opening::Gate1(Next)?TEXT("CARD 1 / FIRST GATE OPEN"):TEXT("CARD 1 / LOCATE WEAPON CACHE")):TEXT("CARD 2 / TRANSFER ACCESS"),TEXT("select"));
        return true;
    }
    if(I==PickupPistol||I==PickupFood){
        if(I==PickupFood&&E->GetRationCount()>=E->GetRationCapacity()){
            Player->NotifyFeedback(TEXT("RATION CAPACITY FULL / CACHE LEFT IN PLACE"),TEXT("denied"));return true;
        }
        auto* Pickup=Cast<AMGEquipmentPickup>(OpeningTargets[I]);
        if(!Pickup)return false;
        const auto Result=Pickup->TryAwardDurably(E,[&]{
            return Keycards::Commit(OpeningProgress,Next,[&]{return SaveOpening(Player);});
        });
        if(Result==InventoryRules::AwardResult::Committed){
            RefreshOpening();
            Player->NotifyFeedback(I==PickupPistol?TEXT("HANDGUN / OPEN WEAPON WINDOW TO EQUIP"):TEXT("RATION ACQUIRED"),TEXT("select"));
        }else if(Result==InventoryRules::AwardResult::SaveFailed)
            Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / CACHE RETAINED"),TEXT("denied"));
        return true;
    }
    OpeningProgress=Next;
    E->SetOpeningCards(Opening::Has(Next,Opening::Card1),Opening::Has(Next,Opening::Card2));
    if(I==RescuePrisoner){
        Dialogue=TEXT("PRISONER: They moved a FOXHOUND operative to the secret cells.");
        DialogueTimeRemaining=6.f;
    }else Player->NotifyFeedback(I==PickupPistol?TEXT("HANDGUN / OPEN WEAPON WINDOW TO EQUIP"):
        I==CardOne?(Opening::Gate1(Next)?TEXT("CARD 1 / FIRST GATE OPEN"):TEXT("CARD 1 / LOCATE WEAPON CACHE")):I==CardTwo?TEXT("CARD 2 / TRANSFER ACCESS"):TEXT("RATION ACQUIRED"),TEXT("select"));
    RefreshOpening();
    if(!SaveOpening(Player))Player->NotifyFeedback(TEXT("CHECKPOINT WRITE FAILED"),TEXT("denied"));
    return true;
}
