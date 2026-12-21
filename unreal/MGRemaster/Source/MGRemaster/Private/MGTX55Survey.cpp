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
    // Single art owner, fixed within the existing island; no new blockers.
    // A failed visual build leaves the survey interactions independent of art.
    TX55Core=SpawnBlock(TEXT("TX55Reveal"),FVector(TX55::Island.X,TX55::Island.Y,Z),FVector(1,1,1),false);
    Sign(FVector(68760,0,Z+175),TEXT("RESTRICTED DEVELOPMENT / OBSERVATION GALLERY"));
    Sign(FVector(69000,-840,Z+135),UsesAuthoredLateCards()?TEXT("SURVEY CHART / SCIENTIST BRIEFING"):TEXT("SURVEY CHART / READ FIRST"),90);
    Sign(FVector(70000,0,Z+240),TEXT("TX-55 / DEVELOPMENT ARTICLE"));
    Sign(FVector(72700,0,Z+180),UsesAuthoredLateCards()?TEXT("SERVICE PASSAGE / EAST"):TEXT("OPTIONAL ESCAPE REHEARSAL / EAST"));
    for(unsigned I=0;I<3;++I){
        const auto P=TX55::Stations[I];TX55Stations.Add(Station(P));
        TX55Labels.Add(Sign(FVector(P.X,P.Y,Z+145),TEXT("DISPLAY / STANDBY"),I==0?-90.f:I==1?90.f:180.f));
    }
    Sign(FVector(69600,650,Z+135),TEXT("NORTH OBSERVATION WALK"),-90);
    Sign(FVector(69600,-650,Z+135),TEXT("SOUTH OBSERVATION WALK"),90);
    Sign(FVector(72500,0,Z+155),TEXT("OBSERVATION GALLERY / WEST RETURN"),0);
    for(int X:{69000,70000,71000,72000}){
        // Retain four fixtures: warmer chart/return, cool central silhouette.
        const bool Central=X==70000||X==71000;
        auto* L=NewObject<UPointLightComponent>(this);
        L->SetWorldLocation(FVector(X,X==70000?-420:X==71000?420:0,Z+(Central?900:330)));
        L->SetIntensity(Central?12000.f:9000.f);
        L->SetAttenuationRadius(Central?2000.f:1400.f);L->SetCastShadows(false);
        L->SetLightColor(Central?FLinearColor(.72f,.84f,1.f):FLinearColor(1.f,.91f,.76f));
        AddInstanceComponent(L);L->RegisterComponent();
        if(Central)TX55CoreLights.Add(L);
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
    for(auto* L:TX55CoreLights)if(IsValid(L))L->SetIntensity(bTX55Disabled?1800.f:12000.f);
    for(unsigned I=0;I<3;++I){
        const bool Done=(TX55Progress&(2u<<I))!=0;
        TX55Labels[I]->SetText(FText::FromString(FString::Printf(TEXT("%s / %s"),Names[I],bTX55Disabled?TEXT("OFFLINE"):Done?TEXT("RECORDED"):SymbolName(TX55::Display(TX55Cycle.Phase,I)))));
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
    if(bTX55Disabled)return TEXT("TX-55 / OFFLINE / OUTCOME RECORDED");
    if(SurveyBriefingState()!=LateContact::Briefing::Ready)return SurveyBriefingHint();
    if(!TX55::Has(TX55Progress,TX55::Brief))return TEXT("READ THE WEST SURVEY CHART");
    if(TX55::Complete(TX55Progress))return UsesAuthoredLateCards()?TEXT("OBSERVATIONS COMPLETE / CONFIRM AT EAST STATION"):TEXT("SURVEY COMPLETE / MACHINE OPERATIONAL");
    return FString::Printf(TEXT("N TRIANGLE   S SQUARE   E CIRCLE   /   %u OF 3"),unsigned(TX55::Has(TX55Progress,TX55::North))+unsigned(TX55::Has(TX55Progress,TX55::South))+unsigned(TX55::Has(TX55Progress,TX55::East)));
}
B2Drain::Use AMGGrayFoxMission::FocusedTX55(const AMGPlayerCharacter* Player)const{
    using B2Drain::Use;
    if(!Player||!Player->GetEquipment()||!Player->GetEquipment()->HasKeycard(6)||!TX55Ready())return Use::None;
    if(CanReach(Player,TX55Chart,175.f))return Use::TxChart;
    const Use Choices[]={Use::TxNorth,Use::TxSouth,Use::TxEast};
    for(unsigned I=0;I<3;++I)if(CanReach(Player,TX55Stations[I],175.f)){
        if(I==2&&UsesAuthoredLateCards()&&TX55::Complete(TX55Progress))return Use::TxDisable;
        return Choices[I];
    }
    return Use::None;
}
bool AMGGrayFoxMission::InteractTX55(AMGPlayerCharacter* Player,B2Drain::Use A){
    using B2Drain::Use;
    if(!Player||Player->GetHealth()<=0.f||bCheckpointReadOnly||!TX55Ready()||FocusedDrainage(Player)!=A)return false;
    if(bUnderAlert){Player->NotifyFeedback(TEXT("SURVEY / BREAK CONTACT FIRST"),TEXT("denied"));return true;}
    if(SurveyBriefingState()!=LateContact::Briefing::Ready){Player->NotifyFeedback(SurveyBriefingHint(),TEXT("denied"));return true;}
    if(A==Use::TxDisable){
        const bool Local=TX55::Local(Player->GetActorLocation().X,Player->GetActorLocation().Y,Player->GetActorLocation().Z)&&
            RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&B2Drain::Has(WorksProgress,B2Drain::OnSecond);
        if(bTX55Disabled){Player->NotifyFeedback(TEXT("TX-55 / ALREADY OFFLINE"),TEXT("select"));return true;}
        if(!TX55::CanDisable(bTX55Disabled,UsesAuthoredLateCards(),SurveyBriefingState()==LateContact::Briefing::Ready,
            TX55Progress,Local,!bUnderAlert,CanReach(Player,TX55Stations[2],175.f))){
            Player->NotifyFeedback(TEXT("TX-55 / COMPLETE OBSERVATIONS FIRST"),TEXT("denied"));return true;
        }
        if(!Keycards::Commit(bTX55Disabled,true,[&]{return SaveProgress(Player);})){
            Player->NotifyFeedback(TEXT("OUTCOME NOT SAVED / RETRY"),TEXT("denied"));return true;
        }
        RefreshTX55();
        Dialogue=TEXT("SNAKE: The machine is offline. I need to find a way out.");
        DialogueTimeRemaining=6.f;
        Player->NotifyFeedback(TEXT("TX-55 DISABLED / OBJECTIVE RECORDED"),TEXT("select"));return true;
    }
    if(bTX55Disabled){Player->NotifyFeedback(TEXT("TX-55 / ALREADY OFFLINE"),TEXT("select"));return true;}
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
            TEXT("SURVEY NOTE: Madnar confirmed the observation chart. North triangle, south square, east circle. Record in any order."):
            TEXT("SURVEY NOTE: North triangle, south square, east circle. Record matching displays in any order.");
        DialogueTimeRemaining=7.f;
    }
    Player->NotifyFeedback(TX55::Complete(TX55Progress)?(UsesAuthoredLateCards()?TEXT("OBSERVATIONS COMPLETE / EAST STATION"):TEXT("SURVEY COMPLETE / NO SABOTAGE OR COUNTDOWN")):A==Use::TxChart?TEXT("CHART RECORDED / REPEATABLE"):TEXT("DISPLAY RECORDED"),TEXT("select"));
    return true;
}
