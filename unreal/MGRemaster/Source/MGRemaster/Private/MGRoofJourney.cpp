#include "MGGrayFoxMission.h"
#include "MGUpperWingRules.h"
#include "MGAnnexRules.h"
#include "MGKeycardRules.h"
#include "MGEquipmentComponent.h"
#include "MGEquipmentPickup.h"
#include "MGPlayerCharacter.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

namespace {enum Action {DetectorAction,DepartureAction,ReturnAction,CardAction};}
void AMGGrayFoxMission::CreateRoofJourney(){
    using namespace RoofJourney;
    auto Floor=[this](RoofJourney::Rect R){SpawnFixedBlock(TEXT("Annex3Floor"),FVector(R.X,R.Y,-150),FVector(R.W*.01,R.D*.01,1),true);};
    auto Wall=[this](int X,int Y,int W,int D){SpawnFixedBlock(TEXT("Annex3Structure"),FVector(X,Y,90),FVector(W*.01,D*.01,3.8),true);};
    auto Sign=[this](const FVector& At,float Yaw,const TCHAR* Label){
        auto* T=NewObject<UTextRenderComponent>(this);T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);T->SetWorldSize(18.f);
        T->SetText(FText::FromString(Label));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);AddInstanceComponent(T);T->RegisterComponent();
    };
    auto Cache=[this](Point P,const TCHAR* Id){
        auto* A=GetWorld()->SpawnActor<AMGEquipmentPickup>(FVector(P.X,P.Y,-38),FRotator::ZeroRotator);
        if(A){A->EquipmentId=FName(Id);A->bWeapon=false;A->Quantity=1;
            A->GetStaticMeshComponent()->SetWorldScale3D(FVector(.7,.7,1.24));
            MGFoundry::DressBlock(A->GetStaticMeshComponent(),TEXT("Station"));MGFoundry::DressConsole(A->GetStaticMeshComponent(),2,false);}
        return A;
    };
    Floor(DetectorFloor);Wall(18000,1400,40,800);Wall(18800,1400,40,800);Wall(18400,1800,800,40);
    Wall(18100,1000,200,40);Wall(18700,1000,200,40);
    DetectorCache=Cache(DetectorBox,TEXT("MINE_DETECTOR"));
    Sign(FVector(18400,1000,200),-90,TEXT("SURVEY EQUIPMENT"));
    Sign(FVector(18400,1650,115),-90,TEXT("GROUND SURVEY / DETECTOR"));
    DeparturePost=SpawnBlock(TEXT("Station"),FVector(Departure.X,Departure.Y,-38),FVector(.7,.7,1.24),true);
    Sign(FVector(Departure.X,Departure.Y,145),180,TEXT("EMERGENCY DESCENT"));
    // Separate logical ground sector: a supported courtyard, connecting
    // service corridor and separate Card 4 room. No exposed walkable seam.
    for(auto R:CourtFloors)Floor(R);
    Wall(23000,0,40,2000);Wall(23700,-1000,1400,40);Wall(23700,1000,1400,40);
    for(int Y:{-600,600})Wall(24400,Y,40,800);
    for(int Y:{-200,200})Wall(24700,Y,600,40);
    for(int Y:{-500,500})Wall(25000,Y,40,600);
    for(int Y:{-800,800})Wall(25400,Y,800,40);
    // Open the existing eastern service wall at its central mouth.
    for(int Y:{-500,500})Wall(25800,Y,40,600);
    CreateDesert();
    // Ground service dressing, outside the central arrival and onward corridor.
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(23800,-650,0),FVector(2.4,2.2,2),true);
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(23800,650,0),FVector(2.4,2.2,2),true);
    CourtyardReturn=SpawnBlock(TEXT("Station"),FVector(ReturnPost.X,ReturnPost.Y,-38),FVector(.7,.7,1.24),true);
    CourtyardCard=Cache(CardBox,TEXT("CARD4"));
    Sign(FVector(23200,-750,140),90,TEXT("MAINTENANCE STAIR / ROOF"));
    Sign(FVector(24400,0,220),180,TEXT("SERVICE ACCESS"));
    Sign(FVector(CardBox.X,CardBox.Y+40,125),-90,TEXT("SECURITY ISSUE"));
    for(const FVector At:{FVector(18400,1400,250),FVector(23700,0,300),FVector(24700,0,250),FVector(25400,0,250)}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetVolumetricScatteringIntensity(0.f);L->SetWorldLocation(At);L->SetIntensity(5100);L->SetAttenuationRadius(900);
        L->SetCastShadows(false);L->SetLightColor(FLinearColor(.82f,.88f,.76f));AddInstanceComponent(L);L->RegisterComponent();
    }
}
void AMGGrayFoxMission::RefreshRoofJourney(){
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::Detector)&&IsValid(DetectorCache)){DetectorCache->Destroy();DetectorCache=nullptr;}
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::Card4)&&IsValid(CourtyardCard)){CourtyardCard->Destroy();CourtyardCard=nullptr;}
}
int32 AMGGrayFoxMission::FocusedRoofJourney(const AMGPlayerCharacter* Player)const{
    if(!Player||bOpeningActive||!Annex3::LandingOpen(AnnexProgress)||!UpperWing::RoofReady(UpperProgress))return INDEX_NONE;
    const auto At=Player->GetActorLocation();
    if(!RoofJourney::Level(At.Z))return INDEX_NONE;
    if(RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)){
        if(!RoofJourney::InCourt(At.X,At.Y,At.Z))return INDEX_NONE;
        if(CanReach(Player,CourtyardReturn,175))return ReturnAction;
        if(!RoofJourney::Has(RoofJourneyState,RoofJourney::Card4)&&CanReach(Player,CourtyardCard,175))return CardAction;
    }else{
        if(RoofJourney::InDetector(At.X,At.Y,At.Z)&&!RoofJourney::Has(RoofJourneyState,RoofJourney::Detector)&&CanReach(Player,DetectorCache,175))return DetectorAction;
        if(At.X>Roof::BridgeEnd&&At.X<Roof::End&&CanReach(Player,DeparturePost,175))return DepartureAction;
    }
    return INDEX_NONE;
}
FString AMGGrayFoxMission::RoofJourneyPrompt(int32 A)const{
    switch(A){
    case DetectorAction:return TEXT("E / X   Take mine detector");
    case DepartureAction:return TEXT("E / X   Descend with parachute selected");
    case ReturnAction:return TEXT("E / X   Use maintenance stair");
    case CardAction:return TEXT("E / X   Take security card 4");
    default:return FString();
    }
}
bool AMGGrayFoxMission::InteractRoofJourney(AMGPlayerCharacter* Player,int32 A){
    if(!Player||!Player->GetEquipment()||Player->GetHealth()<=0.f||FocusedRoofJourney(Player)!=A)return false;
    if(A==DepartureAction||A==ReturnAction)return TransferRoofJourney(Player,A==DepartureAction);
    using namespace RoofJourney;
    auto* Pickup=Cast<AMGEquipmentPickup>(A==DetectorAction?DetectorCache:CourtyardCard);
    if(!Pickup)return false;
    const auto Next=Collect(RoofJourneyState,A==DetectorAction?Detector:Card4,UpperWing::RoofReady(UpperProgress),UpperWing::Has(UpperProgress,UpperWing::Parachute),true);
    if(Next==RoofJourneyState)return false;
    const auto Result=Pickup->TryAwardDurably(Player->GetEquipment(),[&]{return Keycards::Commit(RoofJourneyState,Next,[&]{return SaveProgress(Player);});});
    if(Result==InventoryRules::AwardResult::Committed){
        RefreshRoofJourney();
        Player->NotifyFeedback(A==DetectorAction?TEXT("MINE DETECTOR RECOVERED / EQUIP FOR GROUND SURVEY"):TEXT("SECURITY CARD 4 RECOVERED"),TEXT("select"));
    }else if(Result==InventoryRules::AwardResult::SaveFailed)Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / CACHE RETAINED"),TEXT("denied"));
    return true;
}
bool AMGGrayFoxMission::TransferRoofJourney(AMGPlayerCharacter* Player,bool ToCourt){
    if(!Player||!GetWorld()||!Player->GetEquipment())return false;
    using namespace RoofJourney;
    const bool Ready=UpperWing::RoofReady(UpperProgress),Owned=UpperWing::Has(UpperProgress,UpperWing::Parachute);
    const bool Eligible=Player->CanUseRoofTransfer();
    const auto Next=ToCourt?Depart(RoofJourneyState,Ready,Owned,Player->GetEquipment()->IsItemEquipped(TEXT("PARACHUTE")),Eligible):
        Return(RoofJourneyState,Ready,Owned,Eligible);
    if(Next==RoofJourneyState){
        Player->NotifyFeedback(!Eligible?TEXT("STAND CLEAR / CLOSE EQUIPMENT AND FACE THE ACCESS POINT"):
            TEXT("SELECT THE PARACHUTE BEFORE DEPARTURE"),TEXT("denied"));return true;
    }
    const auto P=ToCourt?CourtArrival:RoofArrival;
    const FVector Target(P.X,P.Y,-11),Old=Player->GetActorLocation();
    const FRotator OldRotation=Player->GetActorRotation();
    const auto* Cap=Player->GetCapsuleComponent();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(MGRoofTransfer),false,Player);
    // Validate landing occupancy and ground support before changing state.
    if(!Cap||GetWorld()->OverlapBlockingTestByChannel(Target,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Cap->GetScaledCapsuleHalfHeight()),Q)||
       !GetWorld()->LineTraceTestByChannel(Target,Target-FVector(0,0,150),ECC_Visibility,Q)){
        Player->NotifyFeedback(TEXT("ACCESS UNAVAILABLE / RETURN AND RETRY"),TEXT("denied"));return true;
    }
    if(!Player->TeleportTo(Target,FRotator(0,0,0),false,false)){
        Player->NotifyFeedback(TEXT("ACCESS UNAVAILABLE / RETURN AND RETRY"),TEXT("denied"));return true;
    }
    if(!Keycards::Commit(RoofJourneyState,Next,[&]{return SaveProgress(Player);})){
        Player->SetActorLocationAndRotation(Old,OldRotation,false,nullptr,ETeleportType::TeleportPhysics);
        Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / DEPARTURE CANCELLED"),TEXT("denied"));return true;
    }
    Player->FinishRoofTransfer();CurrentLocation=Player->GetActorLocation();bUpperPrevious=false;
    if(auto* PC=Cast<APlayerController>(Player->GetController())){
        PC->SetControlRotation(FRotator(-8,0,0));
        if(PC->PlayerCameraManager)PC->PlayerCameraManager->StartCameraFade(1.f,0.f,.35f,FLinearColor::Black,false,false);
    }
    Player->NotifyFeedback(ToCourt?TEXT("COURTYARD / LANDING CHECKPOINT"):TEXT("ROOF / MAINTENANCE ACCESS"),TEXT("select"));return true;
}
