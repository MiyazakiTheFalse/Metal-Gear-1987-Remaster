#include "MGGrayFoxMission.h"
#include "MGRescuePrisoner.h"
#include "MGPlayerCharacter.h"
#include "MGAnnexRules.h"
#include "MGCheckpointSlots.h"
#include "MGKeycardRules.h"
#include "Engine/World.h"

void AMGGrayFoxMission::CreateRescuePrisoners(bool OpeningZone){
    if(!GetWorld()||OpeningZone!=bOpeningActive||
       (!OpeningZone&&!Annex3::LandingOpen(AnnexProgress)))return;
    for(const auto& Site:RescueRank::Sites){
        if((Site.Id<3)!=OpeningZone||!Rescue.Pending(Site.Id))continue;
        if(Site.Id>=5&&(!UsesAuthoredLateCards()||!bB2Admitted))continue;
        if(Site.Id>=10&&!Keycards::Owns(LateCardFlags,7))continue;
        if(Site.Id==14&&!Keycards::Owns(LateCardFlags,8))continue;
        if(RescuePrisoners.ContainsByPredicate([&](const AMGRescuePrisoner* P){
            return IsValid(P)&&P->GetRescueId()==Site.Id;
        }))continue;
        auto* P=GetWorld()->SpawnActor<AMGRescuePrisoner>(
            FVector(Site.X,Site.Y,Site.Z),FRotator(0,180,0));
        if(P){P->SetRescueId(Site.Id);RescuePrisoners.Add(P);}
    }
}
bool AMGGrayFoxMission::RescueSiteAvailable(unsigned Id,const AMGPlayerCharacter* Player)const{
    if(!Player||Id>=RescueRank::SiteCount)return false;
    if(Id<5)return true; // Existing actors and their floor/reach contracts unchanged.
    if(!UsesAuthoredLateCards()||!bB2Admitted||!RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt))return false;
    const auto P=Player->GetActorLocation();
    const unsigned Allowed=RescueRank::AllowedMask(true,true,true,B2Drain::Has(WorksProgress,B2Drain::Card),B2Drain::Has(WorksProgress,B2Drain::Six),
        Keycards::Owns(LateCardFlags,7),Keycards::Owns(LateCardFlags,8));
    if(!(Allowed&(1u<<Id)))return false;
    if(Id==5)return B2Drain::Ground(P.X,P.Y,P.Z)&&!B2Drain::Has(WorksProgress,B2Drain::OnRoof)&&!B2Drain::Has(WorksProgress,B2Drain::Below)&&!B2Drain::Has(WorksProgress,B2Drain::OnSecond);
    if(Id==6)return B2Drain::Has(WorksProgress,B2Drain::OnRoof)&&B2Drain::Upstairs(P.X,P.Y,P.Z);
    if(Id==7)return B2Drain::Has(WorksProgress,B2Drain::Below)&&B2Drain::Basement(P.X,P.Y,P.Z);
    if(!B2Drain::Has(WorksProgress,B2Drain::OnSecond)||!B2Drain::Second(P.X,P.Y,P.Z))return false;
    if(Id==10||Id==11)return DesertTwo::Local(P.X,P.Y,P.Z);
    if(Id==12||Id==13)return Flooded::Local(P.X,P.Y,P.Z)&&!Flooded::Wet(P.X,P.Y,P.Z);
    if(Id==14)return TX55::Local(P.X,P.Y,P.Z);
    return true;
}
AMGRescuePrisoner* AMGGrayFoxMission::FocusedRescue(const AMGPlayerCharacter* Player) const{
    if(!Player||IsOpeningIntro())return nullptr;
    AMGRescuePrisoner* Best=nullptr;
    double BestDistance=0.;
    for(auto* P:RescuePrisoners){
        if(!IsValid(P)||!Rescue.Pending(P->GetRescueId())||!RescueSiteAvailable(P->GetRescueId(),Player)||
           !RescueRank::SameFloor(P->GetActorLocation().Z-Player->GetActorLocation().Z)||!CanReach(Player,P,190.f))continue;
        const double Distance=FVector::DistSquared2D(P->GetActorLocation(),Player->GetActorLocation());
        if(!Best||Distance<BestDistance||(Distance==BestDistance&&P->GetRescueId()<Best->GetRescueId())){
            Best=P;BestDistance=Distance;
        }
    }
    return Best;
}
FString AMGGrayFoxMission::GetRescueStatusText() const{
    // The opening is not revisitable after capture; rescue practice never
    // includes those three contacts. The utility wing remains a future route.
    const auto Available=(bOpeningActive?RescueRank::OpeningMask:0u)|RescueRank::UpperMask|
        (UsesAuthoredLateCards()?RescueRank::LateMask:0u);
    const auto P=RescueRank::Summarize(Rescue,Available);
    FString Result=FString::Printf(TEXT("RESCUED %u / INJURED %u / CLASS %u"),P.Rescued,P.Harmed,P.Rank);
    if(P.Rank==4)Result+=TEXT(" / MAX CLASS");
    else if(P.CanPromoteInRegisteredSites)
        Result+=FString::Printf(TEXT(" / %u TO NEXT CLASS"),P.ToNext);
    else if(P.ToNext>0)Result+=TEXT(" / NEXT CLASS NOT REACHABLE FROM REGISTERED SITES");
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
    if(!RescueSiteAvailable(Id,Player))return false;
    if(!RescueRank::SameFloor(P->GetActorLocation().Z-Player->GetActorLocation().Z))return false;
    if(!Harm&&!CanReach(Player,P,190.f))return false;
    if(!Harm&&(bUnderAlert||Player->ReadSecurityPresentation().Threat>=3)){
        Player->NotifyFeedback(TEXT("BREAK CONTACT BEFORE RESCUING"),TEXT("denied"));
        return true;
    }
    const unsigned Before=Rescue.Class();
    if(!Rescue.Pending(Id))return false;
    const bool Saved=RescueRank::ResolveDurably(Rescue,Id,Harm,[&](){
        const auto Next=RescueRank::Project(Before,Rescue.Class(),Player->GetHealth(),Player->GetMaxHealth());
        return SaveProgress(Player,Next.Health);
    });
    if(!Saved){
        Player->NotifyFeedback(TEXT("RESCUE CHECKPOINT FAILED / PRISONER STILL PRESENT"),TEXT("denied"));
        // A manual interaction consumed the action; rejected damage did not.
        return RescueRank::Outcome(false,Harm).Handled;
    }
    const auto Change=RescueRank::Project(Before,Rescue.Class(),Player->GetHealth(),Player->GetMaxHealth());
    Player->SetRescueClass(Rescue.Class());
    RescuePrisoners.Remove(P);P->Destroy();
    if(Harm){
        const FString Consequence=Change.Type==RescueRank::Change::Demoted?
            FString::Printf(TEXT("PRISONER INJURED / CLASS %u DOWN / LIFE %.0f / AMMO %d / RATIONS %d"),
                Rescue.Class(),Change.MaxLife,Change.Ammo,Change.Rations):
            FString::Printf(TEXT("PRISONER INJURED / RESCUE LOST / CLASS %u UNCHANGED"),Rescue.Class());
        Player->NotifyFeedback(Consequence,TEXT("denied"));
        return true;
    }
    for(const auto& Site:RescueRank::Sites)if(Site.Id==Id){
        Dialogue=FString(TEXT("PRISONER: "))+UTF8_TO_TCHAR(Site.Intel);
        DialogueTimeRemaining=7.f;break;
    }
    if(Change.Type==RescueRank::Change::Promoted){
        Player->NotifyFeedback(FString::Printf(TEXT("CLASS %u UP / LIFE %.0f / AMMO CAP %d / RATION CAP %d"),
            Rescue.Class(),Change.MaxLife,Change.Ammo,Change.Rations),TEXT("rescue"));
    }else Player->NotifyFeedback(FString::Printf(TEXT("PRISONER RESCUED / CLASS %u / %u RESCUED"),
        Rescue.Class(),RescueRank::Count(Rescue.Rescued)),TEXT("rescue"));
    return true;
}
