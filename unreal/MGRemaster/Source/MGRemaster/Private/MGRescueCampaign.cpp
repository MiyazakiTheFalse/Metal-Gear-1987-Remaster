#include "MGGrayFoxMission.h"
#include "MGRescuePrisoner.h"
#include "MGPlayerCharacter.h"
#include "MGAnnexRules.h"
#include "Engine/World.h"

void AMGGrayFoxMission::CreateRescuePrisoners(bool OpeningZone){
    if(!GetWorld()||OpeningZone!=bOpeningActive||
       (!OpeningZone&&!Annex3::LandingOpen(AnnexProgress)))return;
    for(const auto& Site:RescueRank::Sites){
        if((Site.Id<3)!=OpeningZone||!Rescue.Pending(Site.Id))continue;
        if(RescuePrisoners.ContainsByPredicate([&](const AMGRescuePrisoner* P){
            return IsValid(P)&&P->GetRescueId()==Site.Id;
        }))continue;
        auto* P=GetWorld()->SpawnActor<AMGRescuePrisoner>(
            FVector(Site.X,Site.Y,-11),FRotator(0,180,0));
        if(P){P->SetRescueId(Site.Id);RescuePrisoners.Add(P);}
    }
}
AMGRescuePrisoner* AMGGrayFoxMission::FocusedRescue(const AMGPlayerCharacter* Player) const{
    if(!Player||IsOpeningIntro())return nullptr;
    for(auto* P:RescuePrisoners)
        if(IsValid(P)&&Rescue.Pending(P->GetRescueId())&&RescueRank::SameFloor(P->GetActorLocation().Z-Player->GetActorLocation().Z)&&CanReach(Player,P,190.f))return P;
    return nullptr;
}
void AMGGrayFoxMission::RestoreRescueRank(AMGPlayerCharacter* Player) const{
    if(Player)Player->SetRescueClass(Rescue.Class(),true);
}
bool AMGGrayFoxMission::ResolvePrisoner(AMGRescuePrisoner* P,AMGPlayerCharacter* Player,bool Harm){
    if(bCheckpointReadOnly||!bPlayerInitialised||!IsValid(P)||!Player||
       Player->GetHealth()<=0||IsOpeningIntro()||!RescuePrisoners.Contains(P))return false;
    const unsigned Id=P->GetRescueId();
    if(!RescueRank::SameFloor(P->GetActorLocation().Z-Player->GetActorLocation().Z))return false;
    if(!Harm&&!CanReach(Player,P,190.f))return false;
    if(!Harm&&bUnderAlert){
        Player->NotifyFeedback(TEXT("BREAK CONTACT BEFORE RESCUING"),TEXT("denied"));
        return true;
    }
    const unsigned Before=Rescue.Class();
    if(!Rescue.Pending(Id))return false;
    if(!RescueRank::ResolveDurably(Rescue,Id,Harm,[&](){
        const float NextHealth=RescueRank::LifeAfterRank(Player->GetHealth(),Player->GetMaxHealth(),RescueRank::LifeCap(Rescue.Class()));
        return SaveProgress(Player,NextHealth);
    })){
        Player->NotifyFeedback(TEXT("RESCUE CHECKPOINT FAILED / PRISONER STILL PRESENT"),TEXT("denied"));return false;
    }
    Player->SetRescueClass(Rescue.Class());
    RescuePrisoners.Remove(P);P->Destroy();
    if(Harm){
        Player->NotifyFeedback(FString::Printf(TEXT("PRISONER INJURED / RESCUE LOST / CLASS %u"),Rescue.Class()),TEXT("denied"));
        return true;
    }
    for(const auto& Site:RescueRank::Sites)if(Site.Id==Id){
        Dialogue=FString(TEXT("PRISONER: "))+UTF8_TO_TCHAR(Site.Intel);
        DialogueTimeRemaining=7.f;break;
    }
    Player->NotifyFeedback(FString::Printf(
        Rescue.Class()>Before?TEXT("CLASS PROMOTED / %u / %u RESCUED"):TEXT("PRISONER RESCUED / CLASS %u / %u RESCUED"),
        Rescue.Class(),RescueRank::Count(Rescue.Rescued)),TEXT("rescue"));
    return true;
}
