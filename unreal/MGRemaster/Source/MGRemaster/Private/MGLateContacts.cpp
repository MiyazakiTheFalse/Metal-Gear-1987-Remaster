#include "MGGrayFoxMission.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGFoundry.h"
#include "MGKeycardRules.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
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
    CreateServiceLink(true);
    const auto P=LateContact::Scientist;
    ScientistContact=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,B2Drain::SecondZ-38),FVector(.7,.7,1.24),true);
    if(ScientistContact){
        ScientistContact->Tags.Add(TEXT("MG_Breachable"));
        MGFoundry::DressConsole(ScientistContact->GetStaticMeshComponent(),1,false);
        auto* Proxy=SpawnBlock(TEXT("Station"),FVector(P.X+85,P.Y,B2Drain::SecondZ-11),FVector(.48,.48,1.78),false);
        if(Proxy)MGFoundry::DressRunner(Proxy->GetStaticMeshComponent());
        ContactSign(this,FVector(P.X-100,P.Y,B2Drain::SecondZ+142),UsesAuthoredLateCards()?TEXT("SCIENTIST / DEVELOPMENT INTELLIGENCE"):TEXT("SCIENTIST CONTACT / PRACTICE"));
    }
}
void AMGGrayFoxMission::CreateLateEllen(){
    CreateServiceLink(false);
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
void AMGGrayFoxMission::CreateServiceLink(bool East){
    const auto P=East?LateContact::EastLink:LateContact::WestLink;
    const int Z=East?B2Drain::SecondZ:0;
    auto*& Station=East?EastServiceLink:WestServiceLink;
    Station=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,Z-38),FVector(.7,.7,1.24),true);
    if(!Station)return;
    Station->Tags.Add(TEXT("MG_Breachable"));
    MGFoundry::DressConsole(Station->GetStaticMeshComponent(),3,false);
    ContactSign(this,FVector(P.X,P.Y,Z+145),East?TEXT("SERVICE LINK / BUILDING 1"):TEXT("SERVICE LINK / BUILDING 2"));
    ContactSign(this,FVector(P.X+100,P.Y,Z+100),TEXT("LOCAL RELEASE REQUIRED"));
}
bool AMGGrayFoxMission::TravelServiceLink(AMGPlayerCharacter* Player,bool East){
    if(!Player||!Player->GetEquipment()||!GetWorld()||bCheckpointReadOnly||Player->GetHealth()<=0.f)return false;
    const auto P=Player->GetActorLocation();
    const bool Local=East?LateContact::WestLinkLocal(P.X,P.Y,P.Z):LateContact::EastLinkLocal(P.X,P.Y,P.Z);
    if(!LateContact::LinkAllowed(LateContacts,bB2Admitted,RoofJourneyState,WorksProgress,East,Local,!bUnderAlert,Player->GetEquipment()->HasKeycard(6))||
       !Player->CanUseRoofTransfer()||!IsValid(East?EastServiceLink:WestServiceLink)){
        Player->NotifyFeedback(TEXT("SERVICE LINK UNAVAILABLE / USE EXISTING ROUTE"),TEXT("denied"));return true;
    }
    const auto A=East?LateContact::EastArrival:LateContact::WestArrival;
    const FVector Target(A.X,A.Y,East?B2Drain::SecondZ-11:-11),Old=Player->GetActorLocation();
    const FRotator OldRotation=Player->GetActorRotation(),Facing(0,East?0.f:180.f,0);
    const auto* Cap=Player->GetCapsuleComponent();
    FCollisionQueryParams Q(SCENE_QUERY_STAT(ServiceLink),false,Player);
    auto Undo=[&]{Player->SetActorLocationAndRotation(Old,OldRotation,false,nullptr,ETeleportType::TeleportPhysics);};
    auto Move=[&]{
        if(!Cap||GetWorld()->OverlapBlockingTestByChannel(Target,FQuat::Identity,ECC_Pawn,
            FCollisionShape::MakeCapsule(Cap->GetScaledCapsuleRadius(),Cap->GetScaledCapsuleHalfHeight()),Q)||
            !GetWorld()->LineTraceTestByChannel(Target,Target-FVector(0,0,120),ECC_Visibility,Q))return false;
        if(!Player->TeleportTo(Target,Facing,false,false))return false;
        if(!Player->GetActorLocation().Equals(Target,2.)){Undo();return false;}
        return true;
    };
    if(!LateContact::Transfer(RoofJourneyState,WorksProgress,East,Move,[&]{return SaveProgress(Player);},Undo)){
        Player->NotifyFeedback(TEXT("SERVICE LINK / CHECKPOINT OR LANDING FAILED / RETRY"),TEXT("denied"));return true;
    }
    Player->FinishRoofTransfer();CurrentLocation=Player->GetActorLocation();bUpperPrevious=false;
    if(auto* PC=Cast<APlayerController>(Player->GetController())){
        PC->SetControlRotation(FRotator(-8.f,Facing.Yaw,0.f));
        if(PC->PlayerCameraManager)PC->PlayerCameraManager->StartCameraFade(1.f,0.f,.35f,FLinearColor::Black,false,false);
    }
    Player->NotifyFeedback(East?TEXT("SERVICE LINK / BUILDING 2"):TEXT("SERVICE LINK / BUILDING 1"),TEXT("select"));
    return true;
}
LateContact::Action AMGGrayFoxMission::FocusedLateContact(const AMGPlayerCharacter* Player)const{
    using namespace LateContact;
    if(!Player||bOpeningActive||!bB2Admitted||!B2Drain::Has(WorksProgress,B2Drain::Card))return Action::None;
    const auto P=Player->GetActorLocation();
    const bool AtCourt=RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt);
    if(AtCourt&&B2Drain::Has(WorksProgress,B2Drain::Below)&&B2Drain::Basement(P.X,P.Y,P.Z)&&
        P.X<36500&&P.Y<-300&&CanReach(Player,InterviewNote,175.f))return Action::Inspect;
    if(!B2Drain::Has(WorksProgress,B2Drain::Six)||!Player->GetEquipment()||!Player->GetEquipment()->HasKeycard(6))return Action::None;
    if(AtCourt&&B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&EastLinkLocal(P.X,P.Y,P.Z)&&CanReach(Player,EastServiceLink,175.f))
        return Action::LinkToB1;
    if(!AtCourt&&WestLinkLocal(P.X,P.Y,P.Z)&&CanReach(Player,WestServiceLink,175.f))
        return Has(LateContacts,LinkOpen)?Action::LinkToB2:Action::UnlockLink;
    if(AtCourt&&B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&LabContact(P.X,P.Y,P.Z)&&CanReach(Player,ScientistContact,175.f))
        return Action::Speak;
    if(!AtCourt&&B1Contact(P.X,P.Y,P.Z)&&CanReach(Player,EllenContact,175.f))
        return Action::Release;
    return Action::None;
}
FString AMGGrayFoxMission::LateContactPrompt(LateContact::Action A)const{
    using namespace LateContact;
    if(A==Action::UnlockLink)return Has(LateContacts,Released)?TEXT("E / X   Release service link / both directions"):TEXT("SERVICE LINK / LOCAL RELEASE AFTER CONTACT");
    if(A==Action::LinkToB1)return Has(LateContacts,LinkOpen)?TEXT("E / X   Service link to Building 1"):TEXT("SERVICE LINK / OPEN FROM BUILDING 1");
    if(A==Action::LinkToB2)return TEXT("E / X   Service link to Building 2");
    if(A==Action::Inspect)return TEXT("E / X   Inspect interview desk / optional note");
    if(A==Action::Speak)return Has(LateContacts,Released)?TEXT("E / X   Report to scientist / provisional contact"):
        TEXT("E / X   Speak to scientist / provisional contact");
    if(A==Action::Release)return Has(LateContacts,Released)?TEXT("E / X   Review release record"):
        Has(LateContacts,Request)?TEXT("E / X   Release protected contact / provisional"):TEXT("E / X   Inspect protected contact");
    return FString();
}
LateContact::Briefing AMGGrayFoxMission::SurveyBriefingState()const{
    return LateContact::SurveyBriefing(UsesAuthoredLateCards(),LateContacts,bB2Admitted,WorksProgress,Keycards::Owns(LateCardFlags,8));
}
FString AMGGrayFoxMission::SurveyBriefingHint()const{
    using LateContact::Briefing;
    switch(SurveyBriefingState()){
    case Briefing::FindScientist:return TEXT("Meet the scientist at B2 2F north laboratory, west of the thermal wing.");
    case Briefing::ReleaseEllen:return TEXT("Release Ellen in B1 upper service wing; return via the courtyard stair.");
    case Briefing::ReturnReport:return TEXT("Report Ellen's release to Madnar on B2 2F; the service link can shorten the return.");
    case Briefing::CardEight:return TEXT("Madnar's briefing recorded. Earn Card 8 to reach the development gallery.");
    default:return FString();
    }
}
FString AMGGrayFoxMission::LateContactSummary()const{
    using namespace LateContact;
    if(Has(LateContacts,Reported))return UsesAuthoredLateCards()?
        TEXT("Madnar confirmed Ellen is safe.\nDevelopment survey briefing: read the west chart.\nMatch north triangle, south square, east circle."):
        TEXT("Madnar has acknowledged Ellen's release. No technical instructions recorded.");
    if(Has(LateContacts,Released))return TEXT("Ellen released. Return to the scientist on Building 2's second floor.");
    if(Has(LateContacts,Request))return TEXT("Madnar asks for Ellen.\nReturn via the courtyard maintenance stair to B1 upper service wing.");
    if(Has(LateContacts,Note))return TEXT("Interview desk: records and pump hall have separate exits. The contact's identity is unconfirmed.");
    return FString();
}
TArray<FString> AMGGrayFoxMission::GetLateContactIntelLines() const{
    using namespace LateContact;
    TArray<FString> Lines;
    if(Has(LateContacts,Note))Lines.Add(TEXT("CONTACT NOTE: Interview room connects to pumps and records; identity unconfirmed."));
    if(UsesAuthoredLateCards()&&B2Drain::Has(WorksProgress,B2Drain::Six)&&!Has(LateContacts,Request))
        Lines.Add(TEXT("CONTACT: Scientist at B2 2F north laboratory, west of thermal wing."));
    if(Has(LateContacts,Request)){
        TArray<FString> SummaryLines;LateContactSummary().ParseIntoArrayLines(SummaryLines);
        for(const auto& L:SummaryLines)Lines.Add(FString(TEXT("CONTACT: "))+L);
    }
    if(Has(LateContacts,LinkOpen))Lines.Add(TEXT("SERVICE LINK: Both stations unlocked; use either end or the original route."));
    Lines.Append(DesertTwoNotes());
    if(CampaignClear)Lines.Add(TEXT("FINAL REPORT: TX-55 disabled; confrontation resolved; successful extraction recorded."));
    if(EscapeRehearsal::Has(EscapeRehearsalProgress,EscapeRehearsal::Completed))Lines.Add(TEXT("ESCAPE PRACTICE: Timed route completed; no campaign ending triggered."));
    if(TX55::Has(TX55Progress,TX55::Brief)){
        Lines.Add(TEXT("TX-55 SURVEY: North TRIANGLE; South SQUARE; East CIRCLE."));
        Lines.Add(bTX55Disabled?TEXT("TX-55 OBJECTIVE: Machine offline; outcome recorded."):TX55::Complete(TX55Progress)?(UsesAuthoredLateCards()?TEXT("TX-55 SURVEY: All observations recorded; confirm at east station."):TEXT("TX-55 SURVEY: All display observations recorded; machine remains operational.")):TEXT("TX-55 SURVEY: Record any matching display; no sequence required."));
    }
    return Lines;
}
bool AMGGrayFoxMission::InteractLateContact(AMGPlayerCharacter* Player,LateContact::Action A){
    using namespace LateContact;
    if(!Player||Player->GetHealth()<=0.f||bCheckpointReadOnly||A==Action::None||FocusedLateContact(Player)!=A)return false;
    if(bUnderAlert){Player->NotifyFeedback(TEXT("BREAK CONTACT BEFORE TALKING"),TEXT("denied"));return true;}
    if(A==Action::LinkToB1||A==Action::LinkToB2)return TravelServiceLink(Player,A==Action::LinkToB2);
    const unsigned Before=LateContacts;
    const unsigned Next=LateContact::Next(Before,A,bB2Admitted,WorksProgress,true,true);
    if(Next!=Before&&!Keycards::Commit(LateContacts,Next,[&]{return SaveProgress(Player);})){
        Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / CONTACT UNCHANGED"),TEXT("denied"));return true;
    }
    if(A==Action::UnlockLink){
        Player->NotifyFeedback(Next!=Before?TEXT("SERVICE LINK OPEN / BOTH STATIONS AVAILABLE"):TEXT("RELEASE PROTECTED CONTACT FIRST"),Next!=Before?TEXT("select"):TEXT("denied"));return true;
    }
    if(A==Action::Inspect)Dialogue=TEXT("NOTE: Both passages are open. The identity of this room's occupant is unconfirmed.");
    else if(A==Action::Speak){
        if(Has(LateContacts,Reported))Dialogue=UsesAuthoredLateCards()?
            TEXT("MADNAR: Ellen is safe. Thank you. In the development gallery, read the west chart. Match the north triangle, south square and east circle. Observe first; don't interfere with the machine."):
            TEXT("MADNAR: Thank you for getting Ellen out. We can talk again when the briefing is ready.");
        else Dialogue=TEXT("MADNAR: My daughter Ellen is being held. Please get her out. Then come back.");
    }else if(Has(LateContacts,Released)){
        if(IsValid(EllenProxy)){EllenProxy->Destroy();EllenProxy=nullptr;}
        Dialogue=TEXT("ELLEN: Thank you. Please tell my father I'm safe.");
    }else Dialogue=TEXT("The protected contact is here. Find out who is looking for her.");
    DialogueTimeRemaining=6.f;
    Player->NotifyFeedback(UsesAuthoredLateCards()&&A==Action::Speak&&Has(Next,Reported)?
        TEXT("DEVELOPMENT BRIEFING / JOURNAL UPDATED"):
        Next!=Before?TEXT("CONTACT NOTE SAVED"):TEXT("CONTACT / REPEATABLE NOTE"),TEXT("select"));
    return true;
}
