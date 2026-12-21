#include "MGGrayFoxMission.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGFoundry.h"
#include "MGKeycardRules.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"

void AMGGrayFoxMission::CreateEscapeRehearsal(){
    constexpr int Z=B2Drain::SecondZ;
    auto Station=[this](B2Drain::Point P){
        auto* A=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,B2Drain::SecondZ-38),FVector(.7,.7,1.24),true);
        if(A){A->Tags.Add(TEXT("MG_Breachable"));MGFoundry::DressConsole(A->GetStaticMeshComponent(),2,false);}
        return A;
    };
    auto Sign=[this](FVector P,const TCHAR* Label,float Yaw=180.f){
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetWorldLocation(P);T->SetWorldRotation(FRotator(0,Yaw,0));T->SetWorldSize(24.f);
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetText(FText::FromString(Label));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(T);T->RegisterComponent();return T;
    };
    EscapeStartStation=Station(EscapeRehearsal::StartStation);
    EscapeNorthStation=Station(EscapeRehearsal::North);
    EscapeSouthStation=Station(EscapeRehearsal::South);
    EscapeFinishStation=Station(EscapeRehearsal::Finish);
    if(UsesAuthoredLateCards()){
        FinalReserveActor=Station(EscapeRehearsal::FinalReserve);
        const auto Cover=EscapeRehearsal::FinalCover;
        SpawnBlock(TEXT("Annex3Structure"),FVector(Cover.X,Cover.Y,Z+90),FVector(Cover.W*.01,Cover.D*.01,3.8),true);
        FinalOpponentActor=SpawnBlock(TEXT("PassageOpponent"),FVector(EscapeRehearsal::FinalOpponent.X,0,Z-11),FVector(.6,.6,1.78),false);
        if(FinalOpponentActor){auto* M=FinalOpponentActor->GetStaticMeshComponent();M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            M->SetCollisionResponseToAllChannels(ECR_Ignore);M->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);}
        FinalLabel=Sign(FVector(74150,0,Z+190),TEXT("PASSAGE"));
        Sign(FVector(73400,820,Z+130),TEXT("HANDGUN RESERVE"),-90);
        RefreshFinal();
    }
    Sign(FVector(73200,0,Z+180),UsesAuthoredLateCards()?TEXT("EAST SERVICE PASSAGE"):TEXT("ESCAPE PRACTICE / NOT A LIVE ALARM"));
    Sign(FVector(73400,-830,Z+135),UsesAuthoredLateCards()?TEXT("SERVICE ACCESS / WEST RETURN"):TEXT("START / RETRY / 100 SECONDS"),90);
    Sign(FVector(74200,740,Z+135),TEXT("NORTH ROUTE / EAST"));
    Sign(FVector(74200,-740,Z+135),TEXT("SOUTH ROUTE / EAST"));
    Sign(FVector(75200,880,Z+135),UsesAuthoredLateCards()?TEXT("NORTH CHECK / EAST EXIT"):TEXT("NORTH CHECK / OPTIONAL ROUTE"),-90);
    Sign(FVector(75200,-880,Z+135),UsesAuthoredLateCards()?TEXT("SOUTH CHECK / EAST EXIT"):TEXT("SOUTH CHECK / OPTIONAL ROUTE"),90);
    Sign(FVector(78000,0,Z+180),UsesAuthoredLateCards()?TEXT("EXTRACTION / CONFIRM EITHER ROUTE FIRST"):TEXT("FINISH / CONFIRM EITHER ROUTE FIRST"));
    Sign(FVector(78400,0,Z+150),UsesAuthoredLateCards()?TEXT("EXTRACTION / EAST EXIT"):TEXT("DRILL COMPLETE? RETURN WEST TO RESET"),0);
    for(int X:{73400,74400,75400,76400,77400,78300}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetWorldLocation(FVector(X,0,Z+275));
        L->SetIntensity(5600.f);L->SetAttenuationRadius(1500.f);L->SetCastShadows(false);
        AddInstanceComponent(L);L->RegisterComponent();
    }
}
bool AMGGrayFoxMission::FinalVisible(const AMGPlayerCharacter* Player)const{
    if(!Player||!IsValid(FinalOpponentActor)||!GetWorld())return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(FinalLOS),false,FinalOpponentActor);FHitResult Hit;
    return !GetWorld()->LineTraceSingleByChannel(Hit,FinalOpponentActor->GetActorLocation()+FVector(0,0,40),
        Player->GetActorLocation()+FVector(0,0,40),ECC_Visibility,Q)||Hit.GetActor()==Player;
}
FString AMGGrayFoxMission::FinalStatus()const{
    using namespace EscapeRehearsal;
    if(!bTX55Disabled)return TEXT("DEVELOPMENT OBJECTIVE INCOMPLETE");
    if(CampaignClear)return TEXT("MISSION COMPLETE / EXTRACTION RECORDED");
    if(FinalWon(FinalProgress)){
        if(CampaignEscapeRun.At==State::Running)return FString::Printf(TEXT("%03d SEC%s / %s"),FMath::CeilToInt(CampaignEscapeRun.Left),
            CampaignEscapeRun.Paused?TEXT(" / PAUSED"):TEXT(""),CampaignEscapeRun.Routes?TEXT("EXTRACT EAST"):TEXT("CHECK EITHER ROUTE"));
        return TEXT("CONFRONTATION COMPLETE / START ESCAPE AT WEST ACCESS");
    }
    if(!FinalFight.Active)return FinalProgress?TEXT("RETURN TO WEST ACCESS / RESUME"):TEXT("PASSAGE AVAILABLE");
    const TCHAR* Phase=FinalFight.At==FinalPhase::Warning?TEXT("WARNING / BREAK SIGHT"):FinalFight.At==FinalPhase::Pressure?TEXT("PRESSURE / EVADE"):FinalFight.At==FinalPhase::Recover?TEXT("RECOVERY / CLEAR CONTACT"):TEXT("OBSERVE");
    return FString::Printf(TEXT("%u / %u   %s"),FinalProgress-FinalEntered,FinalGoals,Phase);
}
void AMGGrayFoxMission::RefreshFinal(){
    if(!IsValid(FinalOpponentActor)||!IsValid(FinalLabel))return;
    const bool Active=FinalFight.Active&&!EscapeRehearsal::FinalWon(FinalProgress);
    FinalOpponentActor->SetActorHiddenInGame(!Active);FinalOpponentActor->SetActorEnableCollision(Active);
    FinalOpponentActor->SetActorRotation(FRotator(0,180,0));
    const bool Recover=Active&&FinalFight.At==EscapeRehearsal::FinalPhase::Recover;
    MGFoundry::Pose(FinalOpponentActor->GetStaticMeshComponent(),Recover?12.f:0.f,Recover?8.f:0.f);
    FinalLabel->SetText(FText::FromString(Active?FinalStatus():EscapeRehearsal::FinalWon(FinalProgress)?TEXT("ROUTE CLEAR"):TEXT("PASSAGE")));
}
bool AMGGrayFoxMission::HandleFinalShot(AMGPlayerCharacter* Player,AActor* Contact){
    if(!Contact||Contact!=FinalOpponentActor)return false;
    if(!Player||bCheckpointReadOnly||!bTX55Disabled||!UsesAuthoredLateCards())return true;
    const auto P=Player->GetActorLocation();
    if(!FinalFight.CanCredit(FinalProgress,EscapeRehearsal::FinalLocal(P.X,P.Y,P.Z),FinalVisible(Player))){
        Player->NotifyFeedback(TEXT("WAIT FOR RECOVERY / CLEAR AIM"),TEXT("denied"));return true;
    }
    if(!Keycards::Commit(FinalProgress,FinalProgress+1u,[&]{return SaveProgress(Player);})){
        Player->NotifyFeedback(TEXT("COUNTER NOT SAVED / RETRY"),TEXT("denied"));return true;
    }
    FinalFight.CommitCredit(FinalProgress);RefreshFinal();
    if(EscapeRehearsal::FinalWon(FinalProgress)){Dialogue=TEXT("SNAKE: The way east is clear.");DialogueTimeRemaining=5.f;}
    Player->NotifyFeedback(EscapeRehearsal::FinalWon(FinalProgress)?TEXT("CONFRONTATION COMPLETE"):TEXT("COUNTER CONFIRMED"),TEXT("impact"));return true;
}
bool AMGGrayFoxMission::EscapeRehearsalReady()const{
    return IsValid(EscapeStartStation)&&IsValid(EscapeNorthStation)&&IsValid(EscapeSouthStation)&&IsValid(EscapeFinishStation);
}
void AMGGrayFoxMission::TickEscapeRehearsal(float Dt,AMGPlayerCharacter* Player){
    const auto P=Player?Player->GetActorLocation():FVector::ZeroVector;
    const bool Local=Player&&Player->GetHealth()>0.f&&bB2Admitted&&RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&
        B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&EscapeRehearsal::Local(P.X,P.Y,P.Z)&&EscapeRehearsalReady();
    const auto* E=Player?Player->GetEquipment():nullptr;
    const bool Paused=Player&&(Player->IsCodecOpen()||Player->IsMissionLogVisible()||
        (E&&(E->IsWeaponWindowOpen()||E->IsItemWindowOpen())));
    if(UsesAuthoredLateCards()){
        const bool InFight=Local&&EscapeRehearsal::FinalLocal(P.X,P.Y,P.Z)&&bTX55Disabled&&IsValid(FinalOpponentActor);
        const auto Phase=FinalFight.At;const bool Was=FinalFight.Active;
        const bool Hit=FinalFight.Step(Paused?0.f:Dt,InFight,InFight&&FinalVisible(Player));
        if(Phase!=FinalFight.At||Was!=FinalFight.Active)RefreshFinal();
        if(Hit&&Player)UGameplayStatics::ApplyDamage(Player,12.f,nullptr,this,UDamageType::StaticClass());
        const auto Prior=CampaignEscapeRun.At;
        CampaignEscapeRun.Step(Dt,Local,Paused);
        if(Player&&Prior==EscapeRehearsal::State::Running){
            if(CampaignEscapeRun.At==EscapeRehearsal::State::Expired)Player->BeginGameOver(Failure::Reason::EscapeExpired);
            else if(CampaignEscapeRun.At==EscapeRehearsal::State::Abandoned&&Player->GetHealth()>0.f)
                Player->NotifyFeedback(TEXT("ESCAPE CANCELLED / RESTART AT WEST ACCESS"),TEXT("denied"));
        }
        return;
    }
    const auto Before=EscapeRun.At;
    EscapeRun.Step(Dt,Local,Paused);
    if(Player&&Before!=EscapeRun.At&&EscapeRun.At==EscapeRehearsal::State::Expired)
        Player->NotifyFeedback(TEXT("PRACTICE TIME EXPIRED / RETURN WEST TO RETRY"),TEXT("denied"));
}
FString AMGGrayFoxMission::EscapeRehearsalStatus()const{
    using EscapeRehearsal::State;
    switch(EscapeRun.At){
    case State::Running:return FString::Printf(TEXT("%03d SEC%s / %s"),FMath::CeilToInt(EscapeRun.Left),
        EscapeRun.Paused?TEXT(" / PAUSED"):TEXT(""),EscapeRun.Routes?TEXT("FINISH EAST"):TEXT("CHECK EITHER MARKER"));
    case State::Expired:return TEXT("TIME EXPIRED / RETRY WEST");
    case State::Abandoned:return TEXT("PRACTICE CANCELLED / RETRY WEST");
    case State::Finished:return TEXT("PRACTICE COMPLETE / NO CAMPAIGN ENDING");
    default:return EscapeRehearsal::Has(EscapeRehearsalProgress,EscapeRehearsal::Completed)?TEXT("PREVIOUS COMPLETION SAVED / OPTIONAL RETRY"):TEXT("NO ACTIVE CLOCK / START WEST");
    }
}
B2Drain::Use AMGGrayFoxMission::FocusedEscapeRehearsal(const AMGPlayerCharacter* Player)const{
    using B2Drain::Use;
    if(!Player||!Player->GetEquipment()||!Player->GetEquipment()->HasKeycard(6)||!EscapeRehearsalReady())return Use::None;
    if(UsesAuthoredLateCards()&&CanReach(Player,FinalReserveActor,175.f))return Use::FinalReserve;
    if(CanReach(Player,EscapeStartStation,175.f))return Use::EscapeStart;
    if(UsesAuthoredLateCards()&&!EscapeRehearsal::FinalWon(FinalProgress))return Use::None;
    if(CanReach(Player,EscapeNorthStation,175.f))return Use::EscapeNorth;
    if(CanReach(Player,EscapeSouthStation,175.f))return Use::EscapeSouth;
    if(CanReach(Player,EscapeFinishStation,175.f))return Use::EscapeFinish;
    return Use::None;
}
bool AMGGrayFoxMission::InteractEscapeRehearsal(AMGPlayerCharacter* Player,B2Drain::Use A){
    using B2Drain::Use;
    if(!Player||Player->GetHealth()<=0.f||bCheckpointReadOnly||!EscapeRehearsalReady()||FocusedDrainage(Player)!=A)return false;
    if(bUnderAlert){Player->NotifyFeedback(TEXT("BREAK CONTACT FIRST"),TEXT("denied"));return true;}
    if(UsesAuthoredLateCards()){
        if(!bTX55Disabled){Player->NotifyFeedback(TEXT("DEVELOPMENT OBJECTIVE INCOMPLETE"),TEXT("denied"));return true;}
        if(CampaignClear){Player->BeginCampaignClear();return true;}
        if(A==Use::FinalReserve){
            if(FinalFight.Active||CampaignEscapeRun.At==EscapeRehearsal::State::Running){Player->NotifyFeedback(TEXT("BREAK CONTACT FIRST"),TEXT("denied"));return true;}
            return UseReserve(Player,TEXT("FINAL RESERVE"));
        }
        if(EscapeRehearsal::FinalWon(FinalProgress)){
            using namespace EscapeRehearsal;
            if(A==Use::EscapeStart){
                if(CampaignEscapeRun.At==State::Running){Player->NotifyFeedback(TEXT("ESCAPE ALREADY ACTIVE"),TEXT("denied"));return true;}
                if(!SaveProgress(Player)||!CampaignEscapeRun.Begin(true,true)){
                    Player->NotifyFeedback(TEXT("ESCAPE NOT STARTED / RETRY"),TEXT("denied"));return true;
                }
                Dialogue=TEXT("SNAKE: Time to get out.");DialogueTimeRemaining=3.f;
                Player->NotifyFeedback(TEXT("ESCAPE / CONFIRM EITHER ROUTE THEN EXTRACT EAST"),TEXT("select"));return true;
            }
            if(A==Use::EscapeNorth||A==Use::EscapeSouth){
                const bool Marked=CampaignEscapeRun.Mark(A==Use::EscapeNorth?0:1,true);
                Player->NotifyFeedback(Marked?TEXT("ROUTE CONFIRMED / EXTRACT EAST"):TEXT("START ESCAPE AT WEST ACCESS"),Marked?TEXT("select"):TEXT("denied"));return true;
            }
            if(A!=Use::EscapeFinish)return false;
            const unsigned Next=CampaignEscapeRun.PrepareClear(true,FinalProgress,true);
            if(!Next){Player->NotifyFeedback(TEXT("ACTIVE ESCAPE AND ROUTE CHECK REQUIRED"),TEXT("denied"));return true;}
            if(!Keycards::Commit(CampaignClear,Next,[&]{return SaveProgress(Player);})){
                Player->NotifyFeedback(TEXT("EXTRACTION NOT SAVED / RETRY"),TEXT("denied"));return true;
            }
            CampaignEscapeRun.CommitFinish();
            Player->BeginCampaignClear();return true;
        }
        if(A!=Use::EscapeStart)return false;
        if(!IsValid(FinalOpponentActor)||!IsValid(FinalLabel)||!IsValid(FinalReserveActor))return true;
        if(FinalFight.Active)return true;
        if(Player->GetEquipment()->GetHandgunRounds()<=0&&Player->GetEquipment()->GetSmgRounds()<=0){
            Player->NotifyFeedback(TEXT("CHECK WEST RESERVE FIRST"),TEXT("denied"));return true;
        }
        const bool First=FinalProgress==0;
        const bool Saved=First?Keycards::Commit(FinalProgress,EscapeRehearsal::FinalEntered,[&]{return SaveProgress(Player);}):SaveProgress(Player);
        if(!Saved||!FinalFight.Begin(FinalProgress,true)){Player->NotifyFeedback(TEXT("ACCESS NOT SAVED / RETRY"),TEXT("denied"));return true;}
        RefreshFinal();
        if(First){Dialogue=TEXT("BIG BOSS: You were supposed to end the operation.\nSNAKE: So you're the one behind Outer Heaven.");DialogueTimeRemaining=8.f;}
        Player->NotifyFeedback(TEXT("BIG BOSS / WATCH HIS MOVEMENT"),TEXT("select"));return true;
    }
    if(A==Use::EscapeStart){
        if(EscapeRun.At==EscapeRehearsal::State::Running){Player->NotifyFeedback(TEXT("PRACTICE ALREADY ACTIVE"),TEXT("denied"));return true;}
        const unsigned Next=EscapeRehearsalProgress|EscapeRehearsal::Ready;
        const bool Saved=Next==EscapeRehearsalProgress?SaveProgress(Player):Keycards::Commit(EscapeRehearsalProgress,Next,[&]{return SaveProgress(Player);});
        if(!Saved||!EscapeRun.Begin(true,true)){Player->NotifyFeedback(TEXT("PRACTICE NOT STARTED / RETRY"),TEXT("denied"));return true;}
        Player->NotifyFeedback(TEXT("PRACTICE STARTED / EITHER MARKER THEN EAST"),TEXT("select"));return true;
    }
    if(A==Use::EscapeNorth||A==Use::EscapeSouth){
        const bool Marked=EscapeRun.Mark(A==Use::EscapeNorth?0:1,true);
        Player->NotifyFeedback(Marked?TEXT("ROUTE RECORDED / FINISH EAST"):TEXT("NO ACTIVE PRACTICE"),Marked?TEXT("select"):TEXT("denied"));return true;
    }
    if(A!=Use::EscapeFinish)return false;
    if(!EscapeRun.CanFinish(true)){Player->NotifyFeedback(TEXT("ACTIVE CLOCK AND ROUTE MARKER REQUIRED"),TEXT("denied"));return true;}
    const unsigned Next=EscapeRehearsalProgress|EscapeRehearsal::Completed;
    const bool Saved=Next==EscapeRehearsalProgress?SaveProgress(Player):Keycards::Commit(EscapeRehearsalProgress,Next,[&]{return SaveProgress(Player);});
    if(!Saved){Player->NotifyFeedback(TEXT("RESULT NOT SAVED / RETRY WHILE CLOCK ACTIVE"),TEXT("denied"));return true;}
    // No campaign victory or grade. Session-only timing is exposed only
    // after the actual completion checkpoint succeeds.
    EscapeRun.CommitFinish();
    Player->NotifyFeedback(TEXT("DRILL RESULT SAVED / RETURN WEST"),TEXT("select"));return true;
}
