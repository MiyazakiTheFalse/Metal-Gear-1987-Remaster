#include "MGGrayFoxMission.h"
#include "MGAnnexRules.h"
#include "MGBasementRules.h"
#include "MGOpeningRules.h"
#include "MGUpperWingRules.h"
#include "MGMachinegunKid.h"
#include "MGShotmaker.h"
#include "MGSecurityCamera.h"
#include "MGGuardDog.h"
#include "Components/TextRenderComponent.h"
#include "MGEquipmentComponent.h"
#include "MGSecurityDoor.h"
#include "MGKeycardRules.h"
#include "MGPlayerCharacter.h"
#include "MGFoundry.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "mg_legacy_core.h"

namespace {
enum Action { Recover=0, Resupply, TakeCard, TakeCharge, OpenPanel, TakeUniform, LandingReserveAction, LandingBriefAction, KennelLogAction, BasementLogAction, CardGateDenied };
}
void AMGGrayFoxMission::CreateAnnex(){
    // One contiguous Snake level. No level reload, actor substitution or separate demo.
    SpawnBlock(TEXT("Annex3Floor"),FVector(7800,0,-150),FVector(44,20,1),true);
    for(const auto& B:Annex3::Blocks)
        SpawnBlock(TEXT("Annex3Structure"),FVector(B.X,B.Y,B.H*.5-100),FVector(B.W,B.D,B.H)*.01,true);
    auto Gate=[this](int X,int Y,int Width){
        auto* A=SpawnBlock(TEXT("Annex3Gate"),FVector(X,Y,90),FVector(.48,Width*.01,3.8),true);
        if(A)A->Tags.Add(TEXT("MG_Breachable")); // don't attach cover to removable doors
        return A;
    };
    // Continuous, reversible staging landing; gate opens only on existing uniform milestone.
    SpawnBlock(TEXT("Annex3Floor"),FVector(10700,-500,-150),FVector(14,10,1),true);
    for(const auto& B:Annex3::LandingBlocks)
        SpawnBlock(TEXT("Annex3Structure"),FVector(B.X,B.Y,B.H*.5-100),FVector(B.W,B.D,B.H)*.01,true);
    AnnexLandingGate=Gate(Annex3::LandingGate.X,Annex3::LandingGate.Y,400);
    AnnexEntry=Gate(5600,0,400);
    AnnexArenaGate=Gate(6800,0,400);
    AnnexVictoryGate=Gate(8500,0,400);
    AnnexCardGate=CreateNumberedDoor(FVector(8950,0,90),FVector(.48,4,3.8),3);
    AnnexPanel=SpawnBlock(TEXT("WeakWall_Annex"),FVector(Annex3::WeakPanel.X,Annex3::WeakPanel.Y,90),
        FVector(.4,2,3.8),true);
    auto Cache=[this](Annex3::Point P,FName Tag,int Marks){
        auto* A=SpawnBlock(Tag,FVector(P.X,P.Y,-38),FVector(.7,.7,1.24),true);
        if(A){A->Tags.Add(TEXT("MG_Breachable"));MGFoundry::DressConsole(A->GetStaticMeshComponent(),Marks,false);}
        return A;
    };
    AnnexArmoury=Cache(Annex3::Armoury,TEXT("Annex3Armoury"),1);
    AnnexCard=Cache(Annex3::CardBox,TEXT("Annex3Card"),3);
    AnnexCharge=Cache(Annex3::ChargeBox,TEXT("Annex3Charge"),2);
    AnnexUniform=Cache(Annex3::UniformBox,TEXT("Annex3Uniform"),3);
    AnnexLandingReserve=Cache(Annex3::LandingReserve,TEXT("Annex3Reserve"),1);
    AnnexLandingBrief=Cache(Annex3::LandingBrief,TEXT("Annex3Brief"),2);
    // Storage-bay markings are non-colliding; no alternate path or new cover.
    SpawnBlock(TEXT("Station"),FVector(8735,525,-97),FVector(3.3,5.5,.04),false);
    SpawnBlock(TEXT("Station"),FVector(9185,-525,-97),FVector(3.3,5.5,.04),false);
    // Provisional scene lighting. Lamps reinforce decision points and cover.
    for(const FVector P:{FVector(5900,0,215),FVector(6300,-470,215),FVector(7100,0,215),
        FVector(7850,0,215),FVector(8300,0,215),FVector(8750,-450,215),
        FVector(9160,200,215),FVector(9750,-550,215),FVector(10300,-560,215),FVector(11000,-500,215)}){
        auto* Light=NewObject<UPointLightComponent>(this);
        Light->SetWorldLocation(P);Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetIntensity(6200);Light->SetAttenuationRadius(1000);
        Light->SetLightColor(FLinearColor(.78f,.88f,1.f));Light->SetCastShadows(false);
        Light->RegisterComponent();
    }
    CreateBasementReturn();
    CreateKennel();
    CreateUpperWing();
}
const AMGShotmaker* AMGGrayFoxMission::GetAnnexBoss() const {
    return IsValid(AnnexBoss)?AnnexBoss:nullptr;
}
bool AMGGrayFoxMission::IsAnnexBossActive() const {
    return (IsValid(AnnexBoss)&&AnnexBoss->IsEngaged())||(IsValid(UpperBoss)&&UpperBoss->IsEngaged());
}
void AMGGrayFoxMission::RefreshAnnex(){
    using namespace Annex3;
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(Surveillance::Cameras));++I){
        const auto& P=Surveillance::Cameras[I];
        if((AnnexProgress&P.Needs)!=P.Needs)continue;
        if(!AnnexCameras.IsValidIndex(I))AnnexCameras.SetNumZeroed(I+1);
        if(!IsValid(AnnexCameras[I])){
            AnnexCameras[I]=GetWorld()->SpawnActor<AMGSecurityCamera>(FVector(P.X,P.Y,P.Z),FRotator(0,P.Yaw,0));
            if(IsValid(AnnexCameras[I]))AnnexCameras[I]->Configure(I);
        }
    }
    auto Remove=[](AStaticMeshActor*& A){if(IsValid(A))A->Destroy();A=nullptr;};
    if(Flags&MG_FOX_LEFT_PRISON)Remove(AnnexEntry);
    if(Has(AnnexProgress,Gear)){
        if(!Has(AnnexProgress,Defeated)&&!IsValid(AnnexBoss)){
            AnnexBoss=GetWorld()->SpawnActor<AMGShotmaker>(FVector(Boss.X,Boss.Y,-11),FRotator(0,180,0));
        }
        if(IsValid(AnnexBoss)||Has(AnnexProgress,Defeated))Remove(AnnexArenaGate);
    }
    if(Has(AnnexProgress,Defeated))Remove(AnnexVictoryGate);
    if(Has(AnnexProgress,Card))Remove(AnnexCard);
    if(auto* Door=Cast<AMGSecurityDoor>(AnnexCardGate))Door->ApplyCardState(Keycards::Existing(false,false,Has(AnnexProgress,Card)),Valid(AnnexProgress));
    if(Has(AnnexProgress,Charge))Remove(AnnexCharge);
    if(Has(AnnexProgress,Breach))Remove(AnnexPanel);
    if(Has(AnnexProgress,Uniform))Remove(AnnexUniform);
    if(LandingOpen(AnnexProgress)){
        Remove(AnnexLandingGate);
        if(!IsValid(KennelDog))KennelDog=GetWorld()->SpawnActor<AMGGuardDog>(FVector(10450,820,-58),FRotator::ZeroRotator);
    }
    RefreshBasementReturn();
    RefreshUpperWing();
    if(LandingOpen(AnnexProgress))CreateRescuePrisoners(false);
}
bool AMGGrayFoxMission::CameraHoldsAccess(int32 I) const {
    return AnnexCameras.IsValidIndex(I)&&IsValid(AnnexCameras[I])&&AnnexCameras[I]->HoldsAccess();
}
int32 AMGGrayFoxMission::FocusedAnnex(const AMGPlayerCharacter* Player) const {
    using namespace Annex3;
    if(!Player||!bPlayerInitialised||!(Flags&MG_FOX_LEFT_PRISON))return INDEX_NONE;
    if(BasementReturn::Open(AnnexProgress)&&BasementReturn::Inside(Player->GetActorLocation().X,Player->GetActorLocation().Y,Player->GetActorLocation().Z)&&CanReach(Player,BasementDirectory,180.f))return BasementLogAction;
    if(LandingOpen(AnnexProgress)&&Player->GetActorLocation().Y>40&&CanReach(Player,KennelDirectory,180))return KennelLogAction;
    if(LandingOpen(AnnexProgress)&&CanReach(Player,AnnexLandingReserve,190))return LandingReserveAction;
    if(LandingOpen(AnnexProgress)&&CanReach(Player,AnnexLandingBrief,190))return LandingBriefAction;
    if(CanReach(Player,AnnexArmoury,190)){
        if(!Has(AnnexProgress,Gear))return Recover;
        if(!Has(AnnexProgress,Defeated))return Resupply;
    }
    if(Has(AnnexProgress,Defeated)&&!Has(AnnexProgress,Card)&&CanReach(Player,AnnexCard,185))return TakeCard;
    if(Has(AnnexProgress,Card)&&!Has(AnnexProgress,Charge)&&CanReach(Player,AnnexCharge,185))return TakeCharge;
    if(Has(AnnexProgress,Card)&&!Has(AnnexProgress,Breach)&&CanReach(Player,AnnexPanel,200))return OpenPanel;
    if(Has(AnnexProgress,Breach)&&!Has(AnnexProgress,Uniform)&&CanReach(Player,AnnexUniform,185))return TakeUniform;
    if(Has(AnnexProgress,Defeated)&&!Has(AnnexProgress,Card)&&IsValid(AnnexCardGate)&&FMath::Abs(Player->GetActorLocation().Z-AnnexCardGate->GetActorLocation().Z)<150.&&CanReach(Player,AnnexCardGate,185))return CardGateDenied;
    return INDEX_NONE;
}
FString AMGGrayFoxMission::AnnexPrompt(int32 A) const {
    switch(A){
    case BasementLogAction:return TEXT("E / X   Read service return diagram (optional)");
    case KennelLogAction:return TEXT("E / X   Read duty log");
    case LandingReserveAction:return TEXT("E / X   Check ammunition reserve");
    case LandingBriefAction:return TEXT("E / X   Read upper-floor service directory");
    case Recover:return TEXT("E / X   Recover confiscated equipment");
    case Resupply:return TEXT("E / X   Check emergency ammunition reserve");
    case CardGateDenied:return TEXT("CARD 03 REQUIRED / CHECK SECURITY STORE");
    case TakeCard:return CameraHoldsAccess(0)?TEXT("SECURITY LOCKDOWN / BREAK CONTACT"):TEXT("E / X   Recover security card 3");
    case TakeCharge:return CameraHoldsAccess(1)?TEXT("SECURITY LOCKDOWN / BREAK CONTACT"):TEXT("E / X   Take the breach charge");
    case OpenPanel:return Annex3::CarriesCharge(AnnexProgress)?
        TEXT("E / X   Use charge on the repaired panel"):TEXT("Repaired panel / breach charge required");
    case TakeUniform:return TEXT("E / X   Recover the enemy uniform");
    default:return FString();
    }
}
bool AMGGrayFoxMission::CommitAnnex(uint32 Bit,AMGPlayerCharacter* Player){
    using namespace Annex3;
    const auto NextFlags=Next(AnnexProgress,static_cast<Annex3::Bit>(Bit));
    if(!Player||!(Flags&MG_FOX_LEFT_PRISON)||NextFlags==AnnexProgress||!Player->GetEquipment())return false;
    auto* E=Player->GetEquipment();
    auto Save=[&]{return Keycards::Commit(AnnexProgress,NextFlags,[&]{return SaveProgress(Player);});};
    if(Bit==Gear){
        // The durable checkpoint must contain the restored stock and the gear bit.
        // A failed write must not unlock the arena, introduce the transmitter,
        // or leave Snake with confiscated equipment accessible.
        const bool OldTransmitter=bUnwantedTransmitter;
        const auto Result=E->MutateDurably([&]{
            E->RestoreAnnexEquipment(bOpeningCampaign?OpeningAmmo:8,bOpeningCampaign?OpeningRations:1,false,false);
            E->SetPersonalKit(bOpeningCampaign);
            if(bOpeningCampaign){
                E->SetOpeningCards(Opening::Has(OpeningProgress,Opening::Card1),Opening::Has(OpeningProgress,Opening::Card2));
                E->SetWadersOwned(bWadersOwned);
                E->SetBinocularsOwned(bBinocularsOwned);
                E->SetSilencerOwned(bSilencerOwned);
                E->SetCardboardOwned(bCardboardOwned);
                E->SetGasMaskOwned(Opening::Has(OpeningProgress,Opening::GasMask));
                bUnwantedTransmitter=true;
                E->SetTransmitterOwned(true);
            }
            return true;
        },Save);
        if(Result!=InventoryRules::AwardResult::Committed){
            bUnwantedTransmitter=OldTransmitter;
            Player->NotifyFeedback(TEXT("RECOVERY CHECKPOINT FAILED / RETRY"),TEXT("denied"));
            return false;
        }
    }else if(Bit==Defeated){
        if(!Save())return false;
    }else if(Bit==Uniform){
        if(!Player->AcquireUniformDurably(Wardrobe::Enemy,Save)){
            Player->NotifyFeedback(TEXT("UNIFORM NOT SAVED / RETRY AT CACHE"),TEXT("denied"));
            return false;
        }
    }else{
        // Stage the proposed stock before serialising the equipped ID. This
        // clears a selected, spent item and restores it on a failed write.
        const auto Result=E->MutateDurably([&]{
            E->SyncAnnexItems(Has(NextFlags,Card),CarriesCharge(NextFlags));
            return E->HasKeycard(3)&&(E->HasItem(TEXT("CHARGE"))==CarriesCharge(NextFlags));
        },Save);
        if(Result!=InventoryRules::AwardResult::Committed){
            Player->NotifyFeedback(Bit==Breach?TEXT("PANEL NOT SAVED / CHARGE KEPT / RETRY"):
                TEXT("PICKUP NOT SAVED / RETRY AT CACHE"),TEXT("denied"));
            return false;
        }
    }
    RefreshAnnex();
    return true;
}
void AMGGrayFoxMission::TickVictoryCheckpoint(float Dt,AMGPlayerCharacter* Player){
    if(!Player||Player->GetHealth()<=0.f||bCheckpointReadOnly)return;
    const bool AnnexWon=IsValid(AnnexBoss)&&AnnexBoss->IsDefeated()&&!Annex3::Has(AnnexProgress,Annex3::Defeated);
    const bool UpperWon=IsValid(UpperBoss)&&UpperBoss->IsDefeated()&&!UpperWing::Has(UpperProgress,UpperWing::KidDefeated);
    if(!AnnexWon&&!UpperWon)return;
    // The barracks cannot be reached until the annex victory is durable.
    const bool WasPending=VictorySave.Pending();
    VictorySave.Tick(Dt,[&]{
        return AnnexWon?CommitAnnex(Annex3::Defeated,Player):CommitUpper(UpperWing::KidDefeated,Player);
    });
    if(!WasPending&&VictorySave.Pending())
        Player->NotifyFeedback(TEXT("EXIT LOCKED / RETRYING CHECKPOINT"),TEXT("denied"));
    else if(AnnexWon&&Annex3::Has(AnnexProgress,Annex3::Defeated))
        Player->NotifyFeedback(TEXT("SHOOT GUNNER DEFEATED / SECURITY STORE OPEN"),NAME_None);
    else if(UpperWon&&UpperWing::Has(UpperProgress,UpperWing::KidDefeated))
        Player->NotifyFeedback(TEXT("MACHINEGUN KID DEFEATED / PARACHUTE STORE OPEN"),NAME_None);
}
bool AMGGrayFoxMission::InteractAnnex(AMGPlayerCharacter* Player,int32 A){
    using namespace Annex3;
    switch(A){
    case BasementLogAction:
        if(!BasementReturn::Open(AnnexProgress)||!BasementReturn::Inside(Player->GetActorLocation().X,Player->GetActorLocation().Y,Player->GetActorLocation().Z)||!CanReach(Player,BasementDirectory,180.f))return false;
        Dialogue=TEXT("SERVICE DIAGRAM: West hatch returns to Card 3 store; east hatch to uniform cache. Power controls and reserve are beyond the east landing.");
        DialogueTimeRemaining=8.f;return true;
    case KennelLogAction:
        if(!LandingOpen(AnnexProgress)||Player->GetActorLocation().Y<=40||!CanReach(Player,KennelDirectory,180))return false;
        Dialogue=TEXT("HANDLER LOG: Dog returns to its bed between rounds. It reacts to nearby movement and unfamiliar people; a uniform will not fool it.");
        DialogueTimeRemaining=8.f;return true;
    case LandingReserveAction:
        if(!LandingOpen(AnnexProgress))return false;
        return UseReserve(Player,TEXT("LANDING RESERVE"));
    case LandingBriefAction:
        if(!LandingOpen(AnnexProgress))return false;
        Dialogue=TEXT("Utility wing east. Recover roof equipment and inspect the power controls before the barracks.");
        DialogueTimeRemaining=6.f;
        return true;
    case Recover:
        if(CommitAnnex(Gear,Player))
            Player->NotifyFeedback(TEXT("EQUIPMENT RECOVERED / CHECK AMMO RESERVE, RB WEAPONS"),TEXT("rescue"));
        return true;
    case Resupply:
        // Retain the existing recovery path for an actor that failed to spawn.
        if(!IsValid(AnnexBoss))RefreshAnnex();
        return UseReserve(Player,TEXT("EMERGENCY RESERVE"));
    case CardGateDenied:Player->NotifyFeedback(TEXT("CARD 03 REQUIRED / CHECK SECURITY STORE"),TEXT("denied"));return true;
    case TakeCard:
        if(!CanReach(Player,AnnexCard,185))return false;
        if(CameraHoldsAccess(0)){Player->NotifyFeedback(TEXT("LOCKDOWN / EVADE AND WAIT"),TEXT("denied"));return true;}
        if(CommitAnnex(Card,Player))Player->NotifyFeedback(TEXT("CARD 3 / SECURITY STORE ACCESS"),TEXT("select"));
        return true;
    case TakeCharge:
        if(CameraHoldsAccess(1)){Player->NotifyFeedback(TEXT("LOCKDOWN / EVADE AND WAIT"),TEXT("denied"));return true;}
        if(CommitAnnex(Charge,Player))Player->NotifyFeedback(TEXT("BREACH CHARGE / LOOK FOR ALTERED CONCRETE"),TEXT("select"));
        return true;
    case OpenPanel:
        if(!CarriesCharge(AnnexProgress)||!Player->GetEquipment()||!Player->GetEquipment()->HasItem(TEXT("CHARGE")))
            Player->NotifyFeedback(TEXT("BREACH CHARGE REQUIRED"),TEXT("denied"));
        else if(CommitAnnex(Breach,Player)){
            Player->LeaveCover();
            Player->NotifyFeedback(TEXT("CONCEALED EQUIPMENT ROOM OPEN"),TEXT("breach"));
        }
        return true;
    case TakeUniform:
        if(CommitAnnex(Uniform,Player))Player->NotifyFeedback(TEXT("ENEMY UNIFORM / SERVICE RETURN HATCHES OPEN"),TEXT("rescue"));
        return true;
    default:return false;
    }
}
