#include "MGGrayFoxMission.h"
#include "MGScenePresentation.h"
#include "MGUpperWingRules.h"
#include "MGRoofRules.h"
#include "MGHindD.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGFoundry.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

void AMGGrayFoxMission::CreateRoof(){
    using namespace Roof;
    for(auto R:Floors)SpawnFixedBlock(TEXT("Annex3Floor"),FVector(R.X,R.Y,-150),FVector(R.W*.01,R.D*.01,1),true);
    for(auto R:Parapets)SpawnFixedBlock(TEXT("Annex3Structure"),FVector(R.X,R.Y,0),FVector(R.W*.01,R.D*.01,2),true);
    // A separate survey store opens off the north side of the deck.
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(18400,-990,0),FVector(12,.2,2),true);
    for(int X:{18000,18800})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(X,990,0),FVector(4,.2,2),true);
    for(int Y:{-990,990})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(20600,Y,0),FVector(18,.2,2),true);
    CreateRoofJourney();
    // Two continuous guarded decks. Solid temporary windbreak on the side route;
    // exposed bridge has low rails, no destructive floor or forced drift.
    for(int Y:{-190,190,460,840})
        SpawnFixedBlock(TEXT("Annex3Structure"),FVector(19350,Y,Y>=450?15:-35),FVector(7,.2,Y>=450?2.3:1.3),true);
    // Close platform west boundary except at the two bridge mouths.
    for(auto R:Parapets)if(R.X==BridgeStart)
        SpawnFixedBlock(TEXT("Annex3Structure"),FVector(BridgeEnd,R.Y,0),FVector(R.W*.01,R.D*.01,2),true);
    auto Gate=[this](int Y){
        auto* G=SpawnBlock(TEXT("Annex3Gate"),FVector(BridgeStart,Y,90),FVector(.48,4,3.8),true);
        if(G)G->Tags.Add(TEXT("MG_Breachable"));
        return G;
    };
    RoofBridgeGate=Gate(ExposedY);RoofShelterGate=Gate(ShelteredY);
    for(int Y:{-365,365})SpawnBlock(TEXT("Station"),FVector(18400,Y,-97),FVector(10,.22,.04),false);
    for(int X:{18000,18400,18800})SpawnBlock(TEXT("Annex3Gate"),FVector(X,0,-97),FVector(.16,6.8,.04),false);
    // Non-colliding bridge tread marks; no gaps in walking collision.
    for(int X=19080;X<19700;X+=120)SpawnBlock(TEXT("Station"),FVector(X,0,-97),FVector(.12,3.6,.04),false);
    // Future Hind platform: separated cover and reserve, closed far edge.
    for(int Y:{-550,550})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(20300,Y,10),FVector(2.2,2,2.2),true);
    // Sheltered arrival beside a machinery screen. Central line retains clear lookout.
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(20070,650,90),FVector(.28,3,3.8),true);
    RoofReserve=SpawnBlock(TEXT("Station"),FVector(20050,-700,-38),FVector(.7,.7,1.24),true);
    if(RoofReserve)MGFoundry::DressConsole(RoofReserve->GetStaticMeshComponent(),1,false);
    auto Sign=[this](const FVector& At,float Yaw,const TCHAR* Text){
        auto* T=NewObject<UTextRenderComponent>(this);T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);T->SetWorldSize(17.f);
        T->SetText(FText::FromString(Text));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);AddInstanceComponent(T);T->RegisterComponent();return T;
    };
    Sign(FVector(17900,0,200),180,TEXT("HOT EXHAUST / SUIT OR SIDE VERGE"));
    RoofWindSign=Sign(FVector(18960,0,220),180,TEXT("MAIN CATWALK"));
    RoofWindReturnSign=Sign(FVector(19740,0,220),0,TEXT("MAIN CATWALK"));
    Sign(FVector(18960,650,220),180,TEXT("SERVICE CATWALK / WINDBREAK"));
    Sign(FVector(19740,650,220),0,TEXT("SERVICE CATWALK / WINDBREAK"));
    Sign(FVector(21500,0,245),180,TEXT("ROOF PERIMETER"));
    Sign(FVector(20050,-700,100),180,TEXT("ROOF RESERVE"));
    for(int X:{18200,18800,20000,21200}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetWorldLocation(FVector(X,0,260));
        L->SetIntensity(3800);L->SetAttenuationRadius(1100);L->SetLightColor(FLinearColor(.72,.84,1.));
        L->SetCastShadows(false);AddInstanceComponent(L);L->RegisterComponent();
        AMGScenePresentation::RegisterPractical(L);
    }
}
void AMGGrayFoxMission::RefreshRoof(){
    if(!UpperWing::RoofReady(UpperProgress))return;
    RefreshRoofJourney();
    if(!bHindDefeated&&!IsValid(Hind))Hind=GetWorld()->SpawnActor<AMGHindD>(FVector(22000,-420,440),FRotator::ZeroRotator);
    for(auto** G:{&RoofBridgeGate,&RoofShelterGate}){if(IsValid(*G))(*G)->Destroy();*G=nullptr;}
}
void AMGGrayFoxMission::TickRoof(float Dt,AMGPlayerCharacter* Player){
    if(!Player||!GetWorld())return;
    const auto At=Player->GetActorLocation();
    const bool Live=UpperWing::Has(UpperProgress,UpperWing::KidDefeated)&&Roof::Exhaust(At.X,At.Y,At.Z);
    const bool Protected=Player->GetEquipment()&&Player->GetEquipment()->IsBlastSuitEquipped();
    if(Live&&!Protected&&!RoofExposure.Inside)
        Player->NotifyFeedback(TEXT("HOT EXHAUST / SUIT OR RETREAT TO VERGE"),TEXT("roof_exhaust"));
    if(RoofExposure.Step(Dt,Live&&!Protected))
        UGameplayStatics::ApplyDamage(Player,UpperWing::RoofExposureDamage(false),nullptr,this,UDamageType::StaticClass());
    const auto Wind=Roof::ReadWind(GetWorld()->GetTimeSeconds(),Protected);
    const bool Exposed=Roof::Exposed(At.X,At.Y,At.Z);
    const bool Open=UpperWing::RoofReady(UpperProgress);
    const bool Changed=Wind.ChangedFrom(PreviousRoofWind);
    const TCHAR* Weather=Wind.SuitEquipped
        ? (Wind.Gusting?TEXT("GUST / SUIT PROTECTED"):TEXT("CALM / SUIT PROTECTED"))
        : (Wind.Gusting?TEXT("GUST / SLOW OR EQUIP SUIT"):TEXT("CALM / LIGHT WIND"));
    if(Exposed&&(!bRoofExposed||Changed))
        Player->NotifyFeedback(Weather,Wind.Gusting?TEXT("roof_creak"):TEXT("roof_wind"));
    if(Open!=bRoofSignsOpen||(Open&&Changed)){
        const FText Label=FText::FromString(Open?Weather:TEXT("MAIN CATWALK"));
        for(auto* Sign:{RoofWindSign,RoofWindReturnSign})
            if(IsValid(Sign))Sign->SetText(Label);
    }
    bRoofSignsOpen=Open;
    bRoofExposed=Exposed;
    PreviousRoofWind=Wind;
}
