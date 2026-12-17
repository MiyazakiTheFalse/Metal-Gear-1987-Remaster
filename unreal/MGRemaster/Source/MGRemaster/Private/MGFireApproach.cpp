#include "MGGrayFoxMission.h"
#include "MGFireTrooper.h"
#include "MGPlayerCharacter.h"
#include "MGFoundry.h"
#include "MGEquipmentComponent.h"
#include "MGKeycardRules.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

namespace {
const TCHAR* PhaseText(FireSector::Phase P){
    switch(P){
    case FireSector::Phase::Warning:return TEXT("WARNING");
    case FireSector::Phase::Hot:return TEXT("HOT / KEEP OUT");
    case FireSector::Phase::Cooling:return TEXT("COOLING");
    default:return TEXT("CLEAR");
    }
}
}

void AMGGrayFoxMission::CreateThermalApproach(){
    namespace F=FireSector;
    constexpr int Z=B2Drain::SecondZ;
    auto Sign=[this](int X,int Y,int Height,int Yaw,const TCHAR* Label){
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetWorldLocation(FVector(X,Y,Height));T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(22.f);T->SetText(FText::FromString(Label));
        T->SetCollisionEnabled(ECollisionEnabled::NoCollision);AddInstanceComponent(T);T->RegisterComponent();
        return T;
    };
    for(bool North:{true,false}){
        const auto R=F::Sector(North);
        // Flat, nonblocking boundary patch exactly matches the game-contact rectangle.
        auto* Pad=SpawnBlock(TEXT("ThermalSector"),FVector(R.X,R.Y,Z-97),FVector(R.W*.01,R.D*.01,.04),false);
        HeatPads.Add(Pad);
        HeatLabels.Add(Sign(R.X-R.W/2-30,R.Y,Z+75,180,North?TEXT("N / CLEAR"):TEXT("S / CLEAR")));
    }
    HeatVent=SpawnBlock(TEXT("Station"),FVector(F::Vent.X,F::Vent.Y,Z-38),FVector(.7,.7,1.24),true);
    if(HeatVent){HeatVent->Tags.Add(TEXT("MG_Breachable"));MGFoundry::DressConsole(HeatVent->GetStaticMeshComponent(),2,false);}
    auto Station=[this](B2Drain::Point P){
        auto* A=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,B2Drain::SecondZ-38),FVector(.7,.7,1.24),true);
        if(A){A->Tags.Add(TEXT("MG_Breachable"));MGFoundry::DressConsole(A->GetStaticMeshComponent(),2,false);}
        return A;
    };
    FireTrialConsole=Station(FireTrooper::Console);FireReserveConsole=Station(FireTrooper::Reserve);
    if(IsValid(FireTrialConsole)&&IsValid(FireReserveConsole))
        FireTrooperActor=GetWorld()->SpawnActor<AMGFireTrooper>(FVector(FireTrooper::Actor.X,FireTrooper::Actor.Y,Z-11),FRotator::ZeroRotator);
    if(IsValid(FireTrooperActor))FireTrooperActor->RestoreCredits(FireTrooperCredits);
    Sign(46000,930,Z+130,-90,TEXT("FIRE TROOPER / OPTIONAL SECURITY ENCOUNTER"));
    Sign(45900,500,Z+125,180,TEXT("HANDGUN RESERVE"));
    Sign(46000,-890,Z+125,90,TEXT("VENT / NEXT CYCLE ONLY"));
    Sign(46120,790,Z+110,180,TEXT("NORTH SAFE EDGE"));
    Sign(46120,-790,Z+110,180,TEXT("SOUTH SAFE EDGE"));
    Sign(47900,0,Z+180,180,TEXT("PAIRED SECURITY TEST / EAST"));
    for(int X:{46100,46800,47700}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetWorldLocation(FVector(X,0,Z+275));
        L->SetIntensity(4700.f);L->SetAttenuationRadius(1150.f);L->SetCastShadows(false);
        L->SetLightColor(FLinearColor(1.f,.83f,.64f));AddInstanceComponent(L);L->RegisterComponent();
    }
    RefreshThermalLabels();
}

const AMGFireTrooper* AMGGrayFoxMission::GetFireTrooper()const{return IsValid(FireTrooperActor)?FireTrooperActor:nullptr;}

bool AMGGrayFoxMission::CommitFireTrooperCredit(const AMGFireTrooper* Owner,AMGPlayerCharacter* Player,unsigned Next){
    if(!Player||Player->GetHealth()<=0.f||bCheckpointReadOnly||!IsValid(FireTrooperActor)||Owner!=FireTrooperActor||!bB2Admitted||
       !RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)||!B2Drain::Has(WorksProgress,B2Drain::OnSecond)||
       !B2Drain::Has(WorksProgress,B2Drain::Six))return false;
    const auto P=Player->GetActorLocation();
    if(!FireSector::InApproach(P.X,P.Y,P.Z)||!ThermalReady()||!Player->GetEquipment()||
       !Player->GetEquipment()->HasKeycard(6)||FireTrooper::Restore(Next,true)!=Next)return false;
    const unsigned Old=FireTrooperCredits;
    const bool North=Old%3u<2u&&Next==Old+1u;
    const bool South=Old/3u<2u&&Next==Old+3u;
    if(!North&&!South)return false;
    return Keycards::Commit(FireTrooperCredits,Next,[&]{return SaveProgress(Player);});
}

bool AMGGrayFoxMission::ThermalReady()const{
    return HeatPads.Num()==2&&HeatLabels.Num()==2&&IsValid(HeatPads[0])&&IsValid(HeatPads[1])&&
        IsValid(HeatLabels[0])&&IsValid(HeatLabels[1]);
}
void AMGGrayFoxMission::RefreshThermalLabels(){
    if(HeatLabels.Num()!=2)return;
    for(int I=0;I<2;++I){
        if(!IsValid(HeatLabels[I]))continue;
        const bool North=I==0;
        const auto P=ThermalCycle.Enabled&&ThermalCycle.IsNorth==North?ThermalCycle.At:FireSector::Phase::Clear;
        const FString Label=FString::Printf(TEXT("%s / %s"),North?TEXT("N"):TEXT("S"),PhaseText(P));
        HeatLabels[I]->SetText(FText::FromString(Label));
        HeatLabels[I]->SetTextRenderColor(P==FireSector::Phase::Hot?FColor(255,110,90):
            P==FireSector::Phase::Warning?FColor(255,205,90):FColor::White);
    }
}
FString AMGGrayFoxMission::ThermalStatus()const{
    if(!ThermalReady()||!ThermalCycle.Enabled)return FString();
    using FireSector::Phase;
    const auto P=ThermalCycle.At;
    if(P==Phase::Clear)return FString::Printf(TEXT("HEAT / CLEAR / NEXT %s"),ThermalCycle.NextNorth?TEXT("N"):TEXT("S"));
    return FString::Printf(TEXT("HEAT %s / %s"),ThermalCycle.IsNorth?TEXT("N"):TEXT("S"),PhaseText(P));
}
void AMGGrayFoxMission::TickThermalApproach(float Dt,AMGPlayerCharacter* Player){
    const FVector P=Player?Player->GetActorLocation():FVector::ZeroVector;
    const bool Local=Player&&Player->GetHealth()>0.f&&bB2Admitted&&
        RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&
        FireSector::InApproach(P.X,P.Y,P.Z)&&ThermalReady();
    const auto Before=ThermalCycle.At;
    const bool Enabled=ThermalCycle.Enabled, North=ThermalCycle.IsNorth;
    const bool Hit=ThermalCycle.Step(Dt,Local,P.X,P.Y,P.Z);
    if(IsValid(FireTrooperActor))FireTrooperActor->ObserveThermal(Local,ThermalCycle);
    if(Before!=ThermalCycle.At||Enabled!=ThermalCycle.Enabled||North!=ThermalCycle.IsNorth)RefreshThermalLabels();
    // Never apply damage unless the matching live phase and visible markers exist.
    if(Hit&&Local&&ThermalCycle.HotAt(P.X,P.Y,P.Z))
        UGameplayStatics::ApplyDamage(Player,FireSector::ContactDamage,nullptr,this,UDamageType::StaticClass());
}
