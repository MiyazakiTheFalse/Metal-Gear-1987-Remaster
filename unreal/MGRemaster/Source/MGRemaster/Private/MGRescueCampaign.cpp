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
FString AMGGrayFoxMission::GetRescueStatusText() const{
    // The opening is not revisitable after capture; rescue practice never
    // includes those three contacts. The utility wing remains a future route.
    const auto P=RescueRank::Summarize(Rescue,RescueRank::AllowedMask(bOpeningActive,true));
    FString Result=FString::Printf(TEXT("RESCUED %u / INJURED %u / CLASS %u"),P.Rescued,P.Harmed,P.Rank);
    if(P.Rank==4)Result+=TEXT(" / MAX CLASS");
    else if(P.CanPromoteInRegisteredSites)
        Result+=FString::Printf(TEXT(" / %u TO NEXT CLASS"),P.ToNext);
    else if(P.ToNext>0)Result+=TEXT(" / MORE CONTACTS NEEDED");
    else Result+=TEXT(" / PROMOTION UNAVAILABLE");
    return Result;
}
TArray<FString> AMGGrayFoxMission::GetRescueIntelLines() const{
    TArray<FString> Lines;
    for(const auto& Site:RescueRank::Sites)
        if(RescueRank::HasIntel(Rescue,Site.Id))
            Lines.Add(FString(UTF8_TO_TCHAR(Site.Intel)));
    return Lines;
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
    if(Rescue.Class()>Before){
        Player->NotifyFeedback(FString::Printf(TEXT("CLASS %u / LIFE %.0f / AMMO %d / RATIONS %d"),
            Rescue.Class(),RescueRank::LifeCap(Rescue.Class()),
            RescueRank::AmmoCap(Rescue.Class()),RescueRank::RationCap(Rescue.Class())),TEXT("rescue"));
    }else Player->NotifyFeedback(FString::Printf(TEXT("PRISONER RESCUED / CLASS %u / %u RESCUED"),
        Rescue.Class(),RescueRank::Count(Rescue.Rescued)),TEXT("rescue"));
    return true;
}
