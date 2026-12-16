#include "MGGrayFoxMission.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGFoundry.h"
#include "MGKeycardRules.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"

namespace {
const TCHAR* SymbolName(TX55::Symbol S){
    switch(S){case TX55::Symbol::Circle:return TEXT("CIRCLE");case TX55::Symbol::Triangle:return TEXT("TRIANGLE");default:return TEXT("SQUARE");}
}
}
void AMGGrayFoxMission::CreateTX55Survey(){
    constexpr int Z=B2Drain::SecondZ;
    auto Sign=[this](FVector P,const TCHAR* Label,float Yaw=180.f){
        auto* T=NewObject<UTextRenderComponent>(this);T->SetWorldLocation(P);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(23.f);T->SetText(FText::FromString(Label));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(T);T->RegisterComponent();return T;
    };
    auto Station=[this](B2Drain::Point P){
        auto* A=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,B2Drain::SecondZ-38),FVector(.7,.7,1.24),true);
        if(A){A->Tags.Add(TEXT("MG_Breachable"));MGFoundry::DressConsole(A->GetStaticMeshComponent(),2,false);}
        return A;
    };
    TX55Chart=Station(TX55::Chart);
    // Sculptural silhouette kept entirely within the existing solid centre island.
    // Geometry only; no functional military or engineering detail.
    auto Part=[this](double X,double Y,double H,double W,double D,double Height){
        return SpawnBlock(TEXT("TX55Prototype"),FVector(X,Y,B2Drain::SecondZ+H),FVector(W*.01,D*.01,Height*.01),false);
    };
    TX55Core=Part(71000,0,420,900,660,320);
    Part(70800,-250,175,1100,200,470);Part(70800,250,175,1100,200,470);
    Part(71150,0,650,670,520,180);Part(71300,0,770,420,350,100);
    Part(70400,-250,385,180,180,190);Part(70400,250,385,180,180,190);
    Sign(FVector(68760,0,Z+175),TEXT("TX-55 / OBSERVATION ONLY"));
    Sign(FVector(69000,-840,Z+135),TEXT("SURVEY CHART / READ FIRST"),90);
    Sign(FVector(70000,0,Z+240),TEXT("TX-55 / STATIONARY PROTOTYPE"));
    Sign(FVector(72700,0,Z+180),TEXT("OPTIONAL ESCAPE REHEARSAL / EAST"));
    for(unsigned I=0;I<3;++I){
        const auto P=TX55::Stations[I];TX55Stations.Add(Station(P));
        TX55Labels.Add(Sign(FVector(P.X,P.Y,Z+145),TEXT("DISPLAY / STANDBY"),I==0?-90.f:I==1?90.f:180.f));
    }
    for(int X:{69000,70000,71000,72000}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetWorldLocation(FVector(X,0,Z+650));L->SetIntensity(10500.f);
        L->SetAttenuationRadius(2000.f);L->SetCastShadows(false);L->SetLightColor(FLinearColor(.78f,.86f,1.f));
        AddInstanceComponent(L);L->RegisterComponent();
    }
    RefreshTX55();
}
bool AMGGrayFoxMission::TX55Ready()const{
    if(!IsValid(TX55Chart)||!IsValid(TX55Core)||TX55Stations.Num()!=3||TX55Labels.Num()!=3)return false;
    for(auto* A:TX55Stations)if(!IsValid(A))return false;
    for(auto* L:TX55Labels)if(!IsValid(L))return false;
    return true;
}
void AMGGrayFoxMission::RefreshTX55(){
    if(!TX55Ready())return;
    const TCHAR* Names[]={TEXT("NORTH"),TEXT("SOUTH"),TEXT("EAST")};
    for(unsigned I=0;I<3;++I){
        const bool Done=(TX55Progress&(2u<<I))!=0;
        TX55Labels[I]->SetText(FText::FromString(FString::Printf(TEXT("%s / %s"),Names[I],Done?TEXT("RECORDED"):SymbolName(TX55::Display(TX55Cycle.Phase,I)))));
        TX55Labels[I]->SetTextRenderColor(Done?FColor(120,255,150):FColor::White);
    }
}
void AMGGrayFoxMission::TickTX55(float Dt,AMGPlayerCharacter* Player){
    const auto P=Player?Player->GetActorLocation():FVector::ZeroVector;
    const bool Local=Player&&Player->GetHealth()>0.f&&bB2Admitted&&RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&
        B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&TX55::Local(P.X,P.Y,P.Z)&&TX55Ready();
    const auto Before=TX55Cycle.Phase;TX55Cycle.Step(Dt,Local);
    if(Before!=TX55Cycle.Phase)RefreshTX55();
}
FString AMGGrayFoxMission::TX55Status()const{
    if(!TX55::Has(TX55Progress,TX55::Brief))return TEXT("READ THE WEST SURVEY CHART");
    if(TX55::Complete(TX55Progress))return TEXT("SURVEY COMPLETE / MACHINE OPERATIONAL");
    return FString::Printf(TEXT("N TRIANGLE   S SQUARE   E CIRCLE   /   %u OF 3"),unsigned(TX55::Has(TX55Progress,TX55::North))+unsigned(TX55::Has(TX55Progress,TX55::South))+unsigned(TX55::Has(TX55Progress,TX55::East)));
}
B2Drain::Use AMGGrayFoxMission::FocusedTX55(const AMGPlayerCharacter* Player)const{
    using B2Drain::Use;
    if(!Player||!Player->GetEquipment()||!Player->GetEquipment()->HasKeycard(6)||!TX55Ready())return Use::None;
    if(CanReach(Player,TX55Chart,175.f))return Use::TxChart;
    const Use Choices[]={Use::TxNorth,Use::TxSouth,Use::TxEast};
    for(unsigned I=0;I<3;++I)if(CanReach(Player,TX55Stations[I],175.f))return Choices[I];
    return Use::None;
}
bool AMGGrayFoxMission::InteractTX55(AMGPlayerCharacter* Player,B2Drain::Use A){
    using B2Drain::Use;
    if(!Player||Player->GetHealth()<=0.f||bCheckpointReadOnly||!TX55Ready()||FocusedDrainage(Player)!=A)return false;
    if(bUnderAlert){Player->NotifyFeedback(TEXT("SURVEY / BREAK CONTACT FIRST"),TEXT("denied"));return true;}
    const unsigned Before=TX55Progress;
    unsigned Next=Before;
    if(A==Use::TxChart)Next=TX55::ReadChart(Before,true,true);
    else{
        const unsigned I=A==Use::TxNorth?0:A==Use::TxSouth?1:A==Use::TxEast?2:3;
        if(I>=3)return false;
        Next=TX55::Record(Before,I,TX55Cycle.Phase,true,true,true);
        if(Next==Before){Player->NotifyFeedback((Before&(2u<<I))?TEXT("ALREADY RECORDED"):!TX55::Has(Before,TX55::Brief)?TEXT("READ THE WEST CHART FIRST"):TEXT("DISPLAY DOES NOT MATCH / WAIT"),TEXT("denied"));return true;}
    }
    if(Next!=Before&&!Keycards::Commit(TX55Progress,Next,[&]{return SaveProgress(Player);})){
        Player->NotifyFeedback(TEXT("SURVEY / CHECKPOINT FAILED / RETRY"),TEXT("denied"));return true;
    }
    RefreshTX55();
    if(A==Use::TxChart){
        Dialogue=LateContact::Has(LateContacts,LateContact::Reported)?
            TEXT("SURVEY NOTE: Madnar acknowledged Ellen's release. Technical briefing unconfirmed. N triangle, S square, E circle."):
            TEXT("SURVEY NOTE: North triangle, south square, east circle. Record matching displays in any order.");
        DialogueTimeRemaining=7.f;
    }
    Player->NotifyFeedback(TX55::Complete(TX55Progress)?TEXT("SURVEY COMPLETE / NO SABOTAGE OR COUNTDOWN"):A==Use::TxChart?TEXT("CHART RECORDED / REPEATABLE"):TEXT("DISPLAY RECORDED"),TEXT("select"));
    return true;
}
