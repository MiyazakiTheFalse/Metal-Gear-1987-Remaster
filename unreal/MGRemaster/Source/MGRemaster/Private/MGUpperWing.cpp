#include "MGGrayFoxMission.h"
#include "MGUpperWingRules.h"
#include "MGSocialStealthRules.h"
#include "MGUtilityRules.h"
#include "Components/TextRenderComponent.h"
#include "MGAnnexRules.h"
#include "MGMachinegunKid.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGFoundry.h"
#include "MGEquipmentPickup.h"
#include "MGKeycardRules.h"
#include "MGSpecialistRules.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
namespace {
enum Action { BlastPickup, InfraredPickup, PowerSwitch, ReserveCheck, ChutePickup, SmgPickup, SocialCheck, SocialSupply, RoofSupply, LauncherPickup, LauncherRefill };
}
void AMGGrayFoxMission::CreateUpperWing(){
    using namespace UpperWing;
    SpawnBlock(TEXT("Annex3Floor"),FVector(14600,0,-150),FVector(64,20,1),true);
    for(const auto& B:Blocks)
        SpawnBlock(TEXT("Annex3Structure"),FVector(B.X,B.Y,B.H*.5-100),FVector(B.W,B.D,B.H)*.01,true);
    auto Gate=[this](int X,int Y){
        auto* A=SpawnBlock(TEXT("Annex3Gate"),FVector(X,Y,90),FVector(.48,4,3.8),true);
        if(A)A->Tags.Add(TEXT("MG_Breachable"));return A;
    };
    UpperEntry=Gate(11400,-500);
    CreateSocialPost();
    CreateUtilityPassage();
    UpperArenaGate=Gate(14400,0);UpperExitGate=Gate(16700,0);
    auto Cache=[this](Point P,int Marks){
        auto* A=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,-38),FVector(.7,.7,1.24),true);
        if(A){A->Tags.Add(TEXT("MG_Breachable"));MGFoundry::DressConsole(A->GetStaticMeshComponent(),Marks,false);}
        return A;
    };
    // Optional specialist reserve opposite the handgun supply, before the boss.
    if(auto* P=GetWorld()->SpawnActor<AMGEquipmentPickup>(FVector(SmgBox.X,SmgBox.Y,-38),FRotator::ZeroRotator)){
        P->EquipmentId=TEXT("SMG");P->bWeapon=true;P->Quantity=12;
        P->GetStaticMeshComponent()->SetWorldScale3D(FVector(.7,.7,1.24));
        MGFoundry::DressBlock(P->GetStaticMeshComponent(),TEXT("Station"));
        MGFoundry::DressConsole(P->GetStaticMeshComponent(),2,false);UpperSmg=P;
    }
    UpperBlast=Cache(BlastBox,1);UpperInfrared=Cache(IRBox,2);
    UpperPower=Cache(Switch,3);UpperReserve=Cache(Reserve,1);UpperChute=Cache(ChuteBox,3);
    UpperHazard=SpawnBlock(TEXT("Annex3Gate"),FVector(13400,0,-96),FVector(6,6.8,.04),false);
    UpperBeam=SpawnBlock(TEXT("Annex3Gate"),FVector(13880,0,-12),FVector(.045,6.8,.045),false);
    if(IsValid(UpperBeam))UpperBeam->SetActorHiddenInGame(true);
    CreateSpecialistStore();
    CreateRoof();
    // Utility wing: wall-mounted conduit and cabinet faces, outside the route clearance envelope.
    for(int Y:{-960,960}){
        SpawnBlock(TEXT("Annex3Structure"),FVector(13000,Y,176),FVector(26,.12,.12),false);
        for(int X:{11900,12600,13300,14000})
            SpawnBlock(TEXT("Station"),FVector(X,Y,52),FVector(.48,.16,.86),false);
    }
    // Barracks floor markings identify the cover exercise, outside collision.
    for(int Y:{-440,440})SpawnBlock(TEXT("Station"),FVector(15400,Y,-97),FVector(1.5,1.8,.04),false);
    // Physical markings at both sides remain visible without goggles.
    for(int Y:{-350,350})
        SpawnBlock(TEXT("Station"),FVector(13880,Y,-64),FVector(.18,.18,.72),true);
    for(int X=11700;X<17800;X+=700){
        auto* L=NewObject<UPointLightComponent>(this);
        L->SetWorldLocation(FVector(X,0,230));L->SetIntensityUnits(ELightUnits::Lumens);
        L->SetIntensity(6700);L->SetAttenuationRadius(1050);L->SetCastShadows(false);
        L->SetLightColor(X<14400?FLinearColor(.90f,.80f,.58f):FLinearColor(.76f,.88f,1.f));
        L->RegisterComponent();
    }
}
const AMGMachinegunKid* AMGGrayFoxMission::GetMachinegunKid() const{return IsValid(UpperBoss)?UpperBoss:nullptr;}
void AMGGrayFoxMission::RefreshUpperWing(){
    using namespace UpperWing;
    auto Remove=[](AStaticMeshActor*& A){if(IsValid(A))A->Destroy();A=nullptr;};
    if(!Annex3::LandingOpen(AnnexProgress))return;
    Remove(UpperEntry);
    RefreshSocialPost();
    RefreshUtilityPassage();
    if(Has(UpperProgress,Blast))Remove(UpperBlast);
    if(Has(UpperProgress,Infrared))Remove(UpperInfrared);
    if(Has(UpperProgress,PowerOff)){
        if(IsValid(UpperHazard))UpperHazard->SetActorHiddenInGame(true);
        if(IsValid(UpperBeam))UpperBeam->SetActorHiddenInGame(true);
    }
    if(Prepared(UpperProgress)){
        if(!Has(UpperProgress,KidDefeated)&&!IsValid(UpperBoss))
            UpperBoss=GetWorld()->SpawnActor<AMGMachinegunKid>(FVector(Kid.X,Kid.Y,-11),FRotator(0,180,0));
        if(IsValid(UpperBoss)||Has(UpperProgress,KidDefeated))Remove(UpperArenaGate);
    }
    if(Has(UpperProgress,KidDefeated))Remove(UpperExitGate);
    if(Has(UpperProgress,Parachute))Remove(UpperChute);
    if(Has(UpperProgress,Smg))Remove(UpperSmg);
    RefreshSpecialistStore();
    RefreshRoof();
}
int32 AMGGrayFoxMission::FocusedUpper(const AMGPlayerCharacter* Player) const{
    if(!Player||!Annex3::LandingOpen(AnnexProgress))return INDEX_NONE;
    const auto At=Player->GetActorLocation();
    if(UpperWing::Has(UpperProgress,UpperWing::KidDefeated)&&Specialist::InStore(At.X,At.Y,At.Z)){
        if(!bLauncherOwned&&CanReach(Player,LauncherCache,175.f))return LauncherPickup;
        if(bLauncherOwned&&CanReach(Player,LauncherReserve,175.f))return LauncherRefill;
    }
    if(SocialStealth::InPost(At.X,At.Y,At.Z)){
        if(!SocialInspection.Open&&CanReach(Player,SocialGate,185))return SocialCheck;
        if(SocialInspection.Open&&At.Y>1500&&CanReach(Player,SocialReserve,185))return SocialSupply;
    }
    if(UpperWing::RoofReady(UpperProgress)&&At.X>Roof::BridgeEnd&&CanReach(Player,RoofReserve,185))return RoofSupply;
    if(UpperWing::Prepared(UpperProgress)&&CanReach(Player,UpperSmg,185))return SmgPickup;
    if(CanReach(Player,UpperBlast,185))return BlastPickup;
    if(CanReach(Player,UpperInfrared,185))return InfraredPickup;
    if(CanReach(Player,UpperPower,185))return PowerSwitch;
    if(CanReach(Player,UpperReserve,185))return ReserveCheck;
    if(UpperWing::Has(UpperProgress,UpperWing::KidDefeated)&&CanReach(Player,UpperChute,185))return ChutePickup;
    return INDEX_NONE;
}
FString AMGGrayFoxMission::UpperPrompt(int32 A) const{
    switch(A){
    case SocialCheck:return SocialInspection.Left>0.f?TEXT("INSPECTION / STAND STILL"):TEXT("E / X   Present uniform at service post");
    case LauncherPickup:return TEXT("E / X   Take grenade launcher");
    case LauncherRefill:return TEXT("E / X   Refill specialist charges");
    case RoofSupply:return TEXT("E / X   Check roof ammunition reserve");
    case SocialSupply:return TEXT("E / X   Check service ammunition reserve");
    case SmgPickup:return TEXT("E / X   Take submachine gun (optional)");
    case BlastPickup:return TEXT("E / X   Take blast suit");
    case InfraredPickup:return TEXT("E / X   Take infrared goggles");
    case PowerSwitch:return UpperWing::Has(UpperProgress,UpperWing::PowerOff)?TEXT("Power isolated"):TEXT("E / X   Isolate electrical security");
    case ReserveCheck:return UpperBeamAlert>0.f?TEXT("LOCAL SECURITY HOLD / WAIT"):TEXT("E / X   Check ammunition reserve");
    case ChutePickup:return TEXT("E / X   Take parachute");
    default:return FString();
    }
}
bool AMGGrayFoxMission::CommitUpper(uint32 Bit,AMGPlayerCharacter* Player){
    using namespace UpperWing;
    const auto NextFlags=Next(UpperProgress,static_cast<UpperWing::Bit>(Bit));
    if(!Player||!Player->GetEquipment()||!Annex3::LandingOpen(AnnexProgress)||NextFlags==UpperProgress)return false;
    if(!Keycards::Commit(UpperProgress,NextFlags,[&]{return SaveProgress(Player);})){
        Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / PROGRESS RETAINED FOR RETRY"),TEXT("denied"));return false;
    }
    Player->GetEquipment()->SyncUpperItems(Has(UpperProgress,Blast),Has(UpperProgress,Infrared),Has(UpperProgress,Parachute));
    RefreshUpperWing();return true;
}
bool AMGGrayFoxMission::InteractUpper(AMGPlayerCharacter* Player,int32 A){
    using namespace UpperWing;
    switch(A){
    case LauncherPickup:return InteractSpecialistStore(Player,false);
    case LauncherRefill:return InteractSpecialistStore(Player,true);
    case RoofSupply:
        if(!RoofReady(UpperProgress)||Player->GetActorLocation().X<=Roof::BridgeEnd||!CanReach(Player,RoofReserve,185))return false;
        if(bUnderAlert){Player->NotifyFeedback(TEXT("ROOF RESERVE / CLEAR ALERT FIRST"),TEXT("denied"));return true;}
        if(Player->GetEquipment()&&Player->GetEquipment()->ResupplyAnnex()){SaveProgress(Player);Player->NotifyFeedback(TEXT("ROOF RESERVE / AMMUNITION REFILLED"),TEXT("select"));}
        else Player->NotifyFeedback(TEXT("AMMUNITION SUFFICIENT"),TEXT("denied"));return true;
    case SocialCheck:return InteractSocialPost(Player);
    case SocialSupply:
        if(!SocialInspection.Open||Player->GetActorLocation().Y<=1500||!CanReach(Player,SocialReserve,185))return false;
        if(bUnderAlert||!Player->IsSociallyCompliant()){Player->NotifyFeedback(TEXT("SERVICE RESERVE / CLEARANCE REQUIRED"),TEXT("denied"));return true;}
        if(Player->GetEquipment()&&Player->GetEquipment()->ResupplyAnnex()){SaveProgress(Player);Player->NotifyFeedback(TEXT("SERVICE RESERVE / AMMUNITION REFILLED"),TEXT("select"));}
        else Player->NotifyFeedback(TEXT("AMMUNITION SUFFICIENT"),TEXT("denied"));
        return true;
    case SmgPickup:
        if(auto* P=Cast<AMGEquipmentPickup>(UpperSmg)){
            const auto NextFlags=Next(UpperProgress,Smg);
            if(!Prepared(UpperProgress)||NextFlags==UpperProgress)return true;
            const auto Result=P->TryAwardDurably(Player->GetEquipment(),[&]{
                return Keycards::Commit(UpperProgress,NextFlags,[&]{return SaveProgress(Player);});
            });
            if(Result==InventoryRules::AwardResult::Committed){
                RefreshUpperWing();
                Player->NotifyFeedback(TEXT("SMG / INDEPENDENT AMMUNITION"),TEXT("select"));
            }else if(Result==InventoryRules::AwardResult::SaveFailed)
                Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / CACHE RETAINED"),TEXT("denied"));
        }
        return true;
    case BlastPickup:
        if(CommitUpper(Blast,Player))Player->NotifyFeedback(TEXT("BLAST SUIT / EQUIP AGAINST WIND AND EXHAUST"),TEXT("select"));
        return true;
    case InfraredPickup:
        if(CommitUpper(Infrared,Player))Player->NotifyFeedback(TEXT("INFRARED / EQUIP TO REVEAL SECURITY BEAM"),TEXT("select"));
        return true;
    case PowerSwitch:
        if(CommitUpper(PowerOff,Player))Player->NotifyFeedback(TEXT("POWER ISOLATED / FLOOR AND BEAM OFF"),TEXT("select"));
        return true;
    case ReserveCheck:
        if(UpperBeamAlert>0.f){Player->NotifyFeedback(TEXT("LOCAL SECURITY HOLD / WAIT FOR RESET"),TEXT("denied"));return true;}
        if(Player->GetEquipment()&&Player->GetEquipment()->ResupplyAnnex()){
            SaveProgress(Player);Player->NotifyFeedback(FString::Printf(TEXT("RESERVE / %d HANDGUN ROUNDS"),Player->GetEquipment()->GetAmmoCapacity()),TEXT("select"));
        }else Player->NotifyFeedback(TEXT("AMMUNITION SUFFICIENT"),TEXT("denied"));
        return true;
    case ChutePickup:
        if(CommitUpper(Parachute,Player))Player->NotifyFeedback(TEXT("PARACHUTE RECOVERED / ROOF SERVICE DECK AHEAD"),TEXT("rescue"));
        return true;
    default:return false;
    }
}
void AMGGrayFoxMission::TickUpperWing(float Dt,AMGPlayerCharacter* Player){
    using namespace UpperWing;
    if(!Player||Player->GetHealth()<=0||!Annex3::LandingOpen(AnnexProgress))return;
    if(IsValid(UpperBoss)&&UpperBoss->IsDefeated()&&!Has(UpperProgress,KidDefeated))
        CommitUpper(KidDefeated,Player);
    TickSocialPost(Dt,Player);
    const auto At=Player->GetActorLocation();
    const bool Powered=!Has(UpperProgress,PowerOff);
    const double PreviousClock=UtilityClock;
    UtilityClock+=FMath::Max(0.f,Dt);
    const bool BeamLive=Powered&&Utility::BeamLive(UtilityClock);
    UpperBeamAlert=Powered?FMath::Max(0.f,UpperBeamAlert-Dt):0.f;
    if(bUpperPrevious&&Utility::Trip(UpperPrevious.X,UpperPrevious.Y,UpperPrevious.Z,At.X,At.Y,At.Z,PreviousClock,UtilityClock,Powered)){
        UpperBeamAlert=4.f;
        Player->NotifyFeedback(TEXT("SECURITY BEAM / SUPPLY LOCK FOR 4 SECONDS"),TEXT("camera_warn"));
    }
    UpperPrevious=At;bUpperPrevious=true;
    if(IsValid(UpperBeam))UpperBeam->SetActorHiddenInGame(!BeamLive||!Player->GetEquipment()||!Player->GetEquipment()->IsInfraredEquipped());
    if(IsValid(UtilityStatus)){
        const FText Label=FText::FromString(!Powered?TEXT("POWER ISOLATED"):BeamLive?TEXT("BEAM LIVE / WAIT OR USE SIDE LANE"):TEXT("BEAM CLEAR / CROSS"));
        if(!UtilityStatus->Text.EqualTo(Label))UtilityStatus->SetText(Label);
    }
    UpperHazardCooldown=FMath::Max(0.f,UpperHazardCooldown-Dt);
    const bool OnLiveFloor=Powered&&Utility::Floor(At.X,At.Y,At.Z);
    if(OnLiveFloor&&!UtilityExposure.Inside)Player->NotifyFeedback(TEXT("LIVE FLOOR / STEP OFF OR ISOLATE POWER"),TEXT("utility_warning"));
    if(UtilityExposure.Step(Dt,OnLiveFloor)){
        Player->NotifyFeedback(TEXT("ELECTRICAL EXPOSURE / RETREAT"),TEXT("utility_shock"));
        UGameplayStatics::ApplyDamage(Player,8.f,nullptr,this,UDamageType::StaticClass());
    }
    TickRoof(Dt,Player);
    // The beam only delays the optional reserve; it never seals a player in the arena.
}
FString AMGGrayFoxMission::UpperObjective() const{
    using namespace UpperWing;
    if(!Has(UpperProgress,Blast))return TEXT("Explore utility wing. Locate blast suit.");
    if(!Has(UpperProgress,Infrared))return TEXT("Locate infrared goggles in the north store.");
    if(!Has(UpperProgress,KidDefeated))return TEXT("Cross the security wing. Defeat Machinegun Kid.");
    if(CurrentLocation.X>=Roof::BridgeEnd)return bHindDefeated?TEXT("Roof secure. Depart with parachute or return west."):TEXT("Hind D overhead. Counter, evade or retreat.");
    if(RoofJourney::InDetector(CurrentLocation.X,CurrentLocation.Y,CurrentLocation.Z))return RoofJourney::Has(RoofJourneyState,RoofJourney::Detector)?TEXT("Detector secured. Return to the service deck."):TEXT("Inspect the survey equipment locker.");
    if(!Has(UpperProgress,Parachute)&&CurrentLocation.X<Roof::DeckStart)return TEXT("Recover the parachute in the store for later departure.");
    return TEXT("Cross either roof bridge to the lookout.");
}
