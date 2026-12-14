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
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
namespace {
enum Action { BlastPickup, InfraredPickup, PowerSwitch, ReserveCheck, ChutePickup, SmgPickup, SocialCheck, SocialSupply };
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
    // Roof staging is deliberately a reversible preview, not the Hind or parachute descent.
    SpawnBlock(TEXT("Annex3Floor"),FVector(18400,0,-150),FVector(12,20,1),true);
    for(int Y:{-990,990})
        SpawnBlock(TEXT("Annex3Structure"),FVector(18400,Y,-48),FVector(12,.2,1.04),true);
    SpawnBlock(TEXT("Annex3Structure"),FVector(19000,0,-48),FVector(.4,20,1.04),true);
    // Flat non-colliding service strips distinguish the exposed deck and safe walkways.
    for(int Y:{-365,365})
        SpawnBlock(TEXT("Station"),FVector(18400,Y,-97),FVector(10,.22,.04),false);
    for(int X:{18000,18400,18800})
        SpawnBlock(TEXT("Annex3Gate"),FVector(X,0,-97),FVector(.16,6.8,.04),false);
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
}
int32 AMGGrayFoxMission::FocusedUpper(const AMGPlayerCharacter* Player) const{
    if(!Player||!Annex3::LandingOpen(AnnexProgress))return INDEX_NONE;
    const auto At=Player->GetActorLocation();
    if(SocialStealth::InPost(At.X,At.Y,At.Z)){
        if(!SocialInspection.Open&&CanReach(Player,SocialGate,185))return SocialCheck;
        if(SocialInspection.Open&&At.Y>1500&&CanReach(Player,SocialReserve,185))return SocialSupply;
    }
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
    UpperProgress=NextFlags;
    Player->GetEquipment()->SyncUpperItems(Has(UpperProgress,Blast),Has(UpperProgress,Infrared),Has(UpperProgress,Parachute));
    RefreshUpperWing();SaveProgress(Player);return true;
}
bool AMGGrayFoxMission::InteractUpper(AMGPlayerCharacter* Player,int32 A){
    using namespace UpperWing;
    switch(A){
    case SocialCheck:return InteractSocialPost(Player);
    case SocialSupply:
        if(!SocialInspection.Open||Player->GetActorLocation().Y<=1500||!CanReach(Player,SocialReserve,185))return false;
        if(bUnderAlert||!Player->IsSociallyCompliant()){Player->NotifyFeedback(TEXT("SERVICE RESERVE / CLEARANCE REQUIRED"),TEXT("denied"));return true;}
        if(Player->GetEquipment()&&Player->GetEquipment()->ResupplyAnnex()){SaveProgress(Player);Player->NotifyFeedback(TEXT("SERVICE RESERVE / AMMUNITION REFILLED"),TEXT("select"));}
        else Player->NotifyFeedback(TEXT("AMMUNITION SUFFICIENT"),TEXT("denied"));
        return true;
    case SmgPickup:
        if(auto* P=Cast<AMGEquipmentPickup>(UpperSmg)){
            if(Prepared(UpperProgress)&&P->TryAward(Player->GetEquipment())&&CommitUpper(Smg,Player))
                Player->NotifyFeedback(TEXT("SMG / INDEPENDENT AMMUNITION"),TEXT("select"));
        }
        return true;
    case BlastPickup:
        if(CommitUpper(Blast,Player))Player->NotifyFeedback(TEXT("BLAST SUIT / ROOF EQUIPMENT"),TEXT("select"));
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
    // A provisional rooftop exhaust hazard. Protective equipment must be equipped,
    // never merely owned. The permanent side verges allow safe retreat with any kit.
    if(Has(UpperProgress,KidDefeated)&&InRoofBlast(At.X,At.Y)&&UpperHazardCooldown<=0){
        UpperHazardCooldown=.85f;
        const bool Protected=Player->GetEquipment()&&Player->GetEquipment()->IsBlastSuitEquipped();
        const float Damage=RoofExposureDamage(Protected);
        if(Damage>0.f){
            Player->NotifyFeedback(TEXT("HOT EXHAUST / EQUIP BLAST SUIT OR USE SIDE VERGE"),TEXT("camera_warn"));
            UGameplayStatics::ApplyDamage(Player,Damage,nullptr,this,UDamageType::StaticClass());
        }
    }
    // The beam only delays the optional reserve; it never seals a player in the arena.
}
FString AMGGrayFoxMission::UpperObjective() const{
    using namespace UpperWing;
    if(!Has(UpperProgress,Blast))return TEXT("Explore utility wing. Locate blast suit.");
    if(!Has(UpperProgress,Infrared))return TEXT("Locate infrared goggles in the north store.");
    if(!Has(UpperProgress,KidDefeated))return TEXT("Cross the security wing. Defeat Machinegun Kid.");
    if(!Has(UpperProgress,Parachute))return TEXT("Recover the parachute beyond the arena.");
    return TEXT("Inspect the exposed roof service deck. Hind and descent pending; return west freely.");
}
