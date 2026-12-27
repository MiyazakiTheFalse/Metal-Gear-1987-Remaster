#include "MGGrayFoxMission.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

void AMGGrayFoxMission::CreateDesert(){
    using namespace Desert;
    SpawnFixedBlock(TEXT("Annex3Floor"),FVector(Floor.X,Floor.Y,-150),FVector(Floor.W*.01,Floor.D*.01,1),true);
    for(int Y:{-990,990})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(27700,Y,-5),FVector(38,.2,1.9),true);
    for(int Y:{-600,600})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(Start,Y,0),FVector(.4,8,2),true);
    for(int Y:{-600,600})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(End,Y,90),FVector(.4,8,3.8),true);
    CreateTankArena();
    // The logistics road is legible as a continuous surface, not a painted
    // solution arrow. The broken central surface gives a separate survey choice.
    SpawnBlock(TEXT("Station"),FVector(27700,-740,-96),FVector(36,4.4,.04),false);
    // Northern verge is unpaved; the road and lorry belong to the same logistics system.
    SpawnFixedBlock(TEXT("Annex3Floor"),FVector(27700,740,-96),FVector(36,4.4,.04),false);
    // Two worn wheel tracks on the road, plus a visible survey boundary at the field entrance.
    for(int Y:{-830,-650})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(27700,Y,-93),FVector(36,.16,.025),false);
    for(int Y:{-435,435})SpawnBlock(TEXT("Station"),FVector(26450,Y,-58),FVector(.14,.14,.84),true);
    for(int X:{26350,28150,29050})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(X,420,-35),FVector(1.8,1.3,1.3),true);
    // Lorry silhouette, cargo deck and accessible supply console. Primitive
    // stand-ins only; no collision in the central lane or either return verge.
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(27200,-875,0),FVector(4.4,1.9,2),true);
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(27480,-875,30),FVector(1.2,1.9,2.6),true);
    DesertReserve=SpawnBlock(TEXT("Station"),FVector(Lorry.X,-615,-38),FVector(.65,.55,1.24),true);
    if(DesertReserve)MGFoundry::DressConsole(DesertReserve->GetStaticMeshComponent(),2,false);
    auto Sign=[this](FVector At,float Yaw,const TCHAR* Label){
        auto* T=NewObject<UTextRenderComponent>(this);T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);T->SetWorldSize(18.f);
        T->SetText(FText::FromString(Label));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);AddInstanceComponent(T);T->RegisterComponent();
    };
    Sign(FVector(26120,0,175),180,TEXT("PERIMETER / SURVEY AREA"));
    Sign(FVector(27200,-610,125),90,TEXT("SUPPLY LORRY"));
    Sign(FVector(29560,0,210),180,TEXT("EAST VEHICLE POST"));
    // Detector echoes are non-colliding visual affordances only.
    for(auto P:Tiles){
        auto* A=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,-94),FVector(1.55,1.55,.04),false);
        if(A)A->SetActorHiddenInGame(true);
        DesertMarkers.Add(A);
    }
}
bool AMGGrayFoxMission::FocusedDesert(const AMGPlayerCharacter* Player)const{
    if(!Player||bOpeningActive||!RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt))return false;
    const auto At=Player->GetActorLocation();
    return Desert::InSector(At.X,At.Y,At.Z)&&CanReach(Player,DesertReserve,175.f);
}
bool AMGGrayFoxMission::InteractDesert(AMGPlayerCharacter* Player){
    if(!FocusedDesert(Player)||!Player->GetEquipment()||Player->GetHealth()<=0.f)return false;
    if(bUnderAlert){Player->NotifyFeedback(TEXT("SUPPLY LORRY / CLEAR ALERT FIRST"),TEXT("denied"));return true;}
    auto* E=Player->GetEquipment();
    const auto Result=E->AwardDurably(TEXT("HANDGUN"),E->GetAmmoCapacity(),true,[&]{return SaveProgress(Player);});
    Player->NotifyFeedback(Result==InventoryRules::AwardResult::Committed?TEXT("LORRY / HANDGUN AMMUNITION REPLENISHED"):
        Result==InventoryRules::AwardResult::SaveFailed?TEXT("CHECKPOINT FAILED / STOCK RETAINED"):TEXT("AMMUNITION SUFFICIENT OR UNAVAILABLE"),
        Result==InventoryRules::AwardResult::Committed?TEXT("select"):TEXT("denied"));
    return true;
}
void AMGGrayFoxMission::TickDesert(AMGPlayerCharacter* Player){
    using namespace Desert;
    if(!Player||Player->GetHealth()<=0.f)return;
    const auto At=Player->GetActorLocation();
    const bool Local=RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&InSector(At.X,At.Y,At.Z);
    const bool Active=Local&&Player->GetEquipment()&&Player->GetEquipment()->IsItemEquipped(TEXT("MINE_DETECTOR"));
    unsigned Shown=0;
    if(Active)for(unsigned i=0;i<4;++i)if(Visible(i,DesertSpent,true,At.X,At.Y,At.Z))Shown|=1u<<i;
    if(Local&&bDesertPrevious){
        const unsigned Hit=ContactMask(DesertSpent,DesertPrevious.X,DesertPrevious.Y,DesertPrevious.Z,At.X,At.Y,At.Z);
        if(Hit){
            DesertSpent|=Hit;Shown&=~Hit;
            Player->NotifyFeedback(TEXT("GROUND HAZARD / RETREAT TO ROAD"),TEXT("hurt"));
            UGameplayStatics::ApplyDamage(Player,18.f,nullptr,this,UDamageType::StaticClass());
        }
    }
    if(Shown&~DesertShown)Player->NotifyFeedback(TEXT("DETECTOR / LOCAL HAZARD RETURN"),TEXT("desert_survey"));
    for(int i=0;i<DesertMarkers.Num();++i)if(IsValid(DesertMarkers[i]))DesertMarkers[i]->SetActorHiddenInGame(!(Shown&(1u<<i)));
    DesertShown=Shown;DesertPrevious=At;bDesertPrevious=Local;
}
