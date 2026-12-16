#include "MGGrayFoxMission.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGFoundry.h"
#include "MGKeycardRules.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"

namespace {
void ContactSign(AActor* Owner,FVector At,const TCHAR* Text){
    auto* T=NewObject<UTextRenderComponent>(Owner);
    T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,180,0));
    T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
    T->SetWorldSize(19.f);T->SetText(FText::FromString(Text));
    T->SetCollisionEnabled(ECollisionEnabled::NoCollision);Owner->AddInstanceComponent(T);T->RegisterComponent();
}
}
void AMGGrayFoxMission::CreateLateScientist(){
    const auto P=LateContact::Scientist;
    ScientistContact=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,B2Drain::SecondZ-38),FVector(.7,.7,1.24),true);
    if(ScientistContact){
        ScientistContact->Tags.Add(TEXT("MG_Breachable"));
        MGFoundry::DressConsole(ScientistContact->GetStaticMeshComponent(),1,false);
        auto* Proxy=SpawnBlock(TEXT("Station"),FVector(P.X+85,P.Y,B2Drain::SecondZ-11),FVector(.48,.48,1.78),false);
        if(Proxy)MGFoundry::DressRunner(Proxy->GetStaticMeshComponent());
        ContactSign(this,FVector(P.X-100,P.Y,B2Drain::SecondZ+142),TEXT("SCIENTIST CONTACT / PROVISIONAL"));
    }
}
void AMGGrayFoxMission::CreateLateEllen(){
    const auto P=LateContact::Ellen;
    EllenContact=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,-38),FVector(.7,.7,1.24),true);
    if(EllenContact){
        EllenContact->Tags.Add(TEXT("MG_Breachable"));
        MGFoundry::DressConsole(EllenContact->GetStaticMeshComponent(),1,false);
        if(!LateContact::Has(LateContacts,LateContact::Released)){
            EllenProxy=SpawnBlock(TEXT("Station"),FVector(P.X+85,P.Y,-11),FVector(.43,.43,1.65),false);
            if(EllenProxy)MGFoundry::DressRunner(EllenProxy->GetStaticMeshComponent());
        }
        ContactSign(this,FVector(P.X-90,P.Y,142),TEXT("PROTECTED CONTACT / CARD 06"));
    }
}
LateContact::Action AMGGrayFoxMission::FocusedLateContact(const AMGPlayerCharacter* Player)const{
    using namespace LateContact;
    if(!Player||bOpeningActive||!bB2Admitted||!B2Drain::Has(WorksProgress,B2Drain::Card))return Action::None;
    const auto P=Player->GetActorLocation();
    const bool AtCourt=RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt);
    if(AtCourt&&B2Drain::Has(WorksProgress,B2Drain::Below)&&B2Drain::Basement(P.X,P.Y,P.Z)&&
        P.X<36500&&P.Y<-300&&CanReach(Player,InterviewNote,175.f))return Action::Inspect;
    if(!B2Drain::Has(WorksProgress,B2Drain::Six)||!Player->GetEquipment()||!Player->GetEquipment()->HasKeycard(6))return Action::None;
    if(AtCourt&&B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&LabContact(P.X,P.Y,P.Z)&&CanReach(Player,ScientistContact,175.f))
        return Action::Speak;
    if(!AtCourt&&B1Contact(P.X,P.Y,P.Z)&&CanReach(Player,EllenContact,175.f))
        return Action::Release;
    return Action::None;
}
FString AMGGrayFoxMission::LateContactPrompt(LateContact::Action A)const{
    using namespace LateContact;
    if(A==Action::Inspect)return TEXT("E / X   Inspect interview desk / optional note");
    if(A==Action::Speak)return Has(LateContacts,Released)?TEXT("E / X   Report to scientist / provisional contact"):
        TEXT("E / X   Speak to scientist / provisional contact");
    if(A==Action::Release)return Has(LateContacts,Released)?TEXT("E / X   Review release record"):
        Has(LateContacts,Request)?TEXT("E / X   Release protected contact / provisional"):TEXT("E / X   Inspect protected contact");
    return FString();
}
FString AMGGrayFoxMission::LateContactSummary()const{
    using namespace LateContact;
    if(Has(LateContacts,Reported))return TEXT("Madnar has acknowledged Ellen's release. No technical instructions recorded.");
    if(Has(LateContacts,Released))return TEXT("Ellen released. Return to the scientist on Building 2's second floor.");
    if(Has(LateContacts,Request))return TEXT("Madnar asks for Ellen.\nReturn via the courtyard maintenance stair to B1 upper service wing.");
    if(Has(LateContacts,Note))return TEXT("Interview desk: records and pump hall have separate exits. The contact's identity is unconfirmed.");
    return FString();
}
TArray<FString> AMGGrayFoxMission::GetLateContactIntelLines() const{
    using namespace LateContact;
    TArray<FString> Lines;
    if(Has(LateContacts,Note))Lines.Add(TEXT("CONTACT NOTE: Interview room connects to pumps and records; identity unconfirmed."));
    if(Has(LateContacts,Request)){
        TArray<FString> SummaryLines;LateContactSummary().ParseIntoArrayLines(SummaryLines);
        for(const auto& L:SummaryLines)Lines.Add(FString(TEXT("CONTACT: "))+L);
    }
    return Lines;
}
bool AMGGrayFoxMission::InteractLateContact(AMGPlayerCharacter* Player,LateContact::Action A){
    using namespace LateContact;
    if(!Player||Player->GetHealth()<=0.f||bCheckpointReadOnly||A==Action::None||FocusedLateContact(Player)!=A)return false;
    if(bUnderAlert){Player->NotifyFeedback(TEXT("BREAK CONTACT BEFORE TALKING"),TEXT("denied"));return true;}
    const unsigned Before=LateContacts;
    const unsigned Next=LateContact::Next(Before,A,bB2Admitted,WorksProgress,true,true);
    if(Next!=Before&&!Keycards::Commit(LateContacts,Next,[&]{return SaveProgress(Player);})){
        Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / CONTACT UNCHANGED"),TEXT("denied"));return true;
    }
    if(A==Action::Inspect)Dialogue=TEXT("NOTE: Both passages are open. The identity of this room's occupant is unconfirmed.");
    else if(A==Action::Speak){
        if(Has(LateContacts,Reported))Dialogue=TEXT("MADNAR: Thank you for getting Ellen out. We can talk again when the briefing is ready.");
        else Dialogue=TEXT("MADNAR: My daughter Ellen is being held. Please get her out. Then come back.");
    }else if(Has(LateContacts,Released)){
        if(IsValid(EllenProxy)){EllenProxy->Destroy();EllenProxy=nullptr;}
        Dialogue=TEXT("ELLEN: Thank you. Please tell my father I'm safe.");
    }else Dialogue=TEXT("The protected contact is here. Find out who is looking for her.");
    DialogueTimeRemaining=6.f;
    Player->NotifyFeedback(Next!=Before?TEXT("CONTACT NOTE SAVED"):TEXT("CONTACT / REPEATABLE NOTE"),TEXT("select"));
    return true;
}
