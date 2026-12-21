#include "MGGrayFoxMission.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGKeycardRules.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

void AMGGrayFoxMission::CreateBradArena(){
    constexpr int Z=B2Drain::SecondZ;
    auto Sign=[this](FVector At,const TCHAR* Text){
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,180,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(22.f);T->SetText(FText::FromString(Text));
        T->SetCollisionEnabled(ECollisionEnabled::NoCollision);AddInstanceComponent(T);T->RegisterComponent();
        return T;
    };
    auto Station=[this](B2Drain::Point P){
        auto* A=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,B2Drain::SecondZ-38),FVector(.7,.7,1.24),true);
        if(A){A->Tags.Add(TEXT("MG_Breachable"));MGFoundry::DressConsole(A->GetStaticMeshComponent(),2,false);}
        return A;
    };
    BradConsole=Station(Brad::Console);BradReserve=Station(Brad::Reserve);
    Sign(FVector(48600,-820,Z+140),UsesAuthoredLateCards()?TEXT("PAIRED SECURITY / ACCESS 07"):TEXT("OPTIONAL PAIRED TRIAL"));
    Sign(FVector(48600,820,Z+140),TEXT("SPECIALIST STORE"));
    for(unsigned I=0;I<2;++I){
        const auto P=Brad::Unit[I];const auto R=Brad::Lane[I];
        auto* A=SpawnBlock(TEXT("SecurityUnit"),FVector(P.X,P.Y,Z+20),FVector(1,1,2.4),true);
        BradUnits.Add(A);
        BradPads.Add(SpawnBlock(TEXT("ThermalSector"),FVector(R.X,R.Y,Z-97),FVector(R.W*.01,R.D*.01,.04),false));
        BradLabels.Add(Sign(FVector(R.X-R.W/2-30,R.Y,Z+115),I==0?TEXT("N / STANDBY"):TEXT("S / STANDBY")));
    }
    Sign(FVector(51800,0,Z+155),TEXT("SURVEY APPROACH / EAST"));
    for(int X:{48600,49700,51000}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetWorldLocation(FVector(X,0,Z+275));
        L->SetIntensity(5200.f);L->SetAttenuationRadius(1300.f);L->SetCastShadows(false);
        L->SetLightColor(FLinearColor(.74f,.86f,1.f));AddInstanceComponent(L);L->RegisterComponent();
    }
    BradCycle.Reset(BradProgress);RefreshBrad();
}
bool AMGGrayFoxMission::BradReady()const{
    return IsValid(BradConsole)&&IsValid(BradReserve)&&BradUnits.Num()==2&&BradPads.Num()==2&&BradLabels.Num()==2&&
        IsValid(BradUnits[0])&&IsValid(BradUnits[1])&&IsValid(BradPads[0])&&IsValid(BradPads[1])&&
        IsValid(BradLabels[0])&&IsValid(BradLabels[1]);
}
bool AMGGrayFoxMission::BradVisible(const AMGPlayerCharacter* Player,unsigned Unit)const{
    if(!Player||!GetWorld()||!BradUnits.IsValidIndex(Unit)||!IsValid(BradUnits[Unit]))return false;
    const auto* Actor=BradUnits[Unit];
    FCollisionQueryParams Q(SCENE_QUERY_STAT(BradLOS),false,Actor);
    FHitResult Hit;
    return !GetWorld()->LineTraceSingleByChannel(Hit,Actor->GetActorLocation()+FVector(0,0,40),
        Player->GetActorLocation()+FVector(0,0,40),ECC_Visibility,Q)||Hit.GetActor()==Player;
}
FString AMGGrayFoxMission::BradStatus()const{
    if(Brad::Done(BradProgress))return UsesAuthoredLateCards()?LateAccessHint(7):FString(TEXT("PAIR COMPLETE / NO CAMPAIGN AWARD"));
    if(!BradCycle.Active)return TEXT("STANDBY");
    const TCHAR* Lead=BradCycle.Lead==0?TEXT("N"):TEXT("S");
    const TCHAR* Target=BradCycle.Target(BradProgress)==0?TEXT("N"):TEXT("S");
    using Brad::Phase;
    switch(BradCycle.At){
    case Phase::Signal:return FString::Printf(TEXT("%s SIGNAL / LEAVE MARKED LANE"),Lead);
    case Phase::Pressure:return FString::Printf(TEXT("%s PRESSURE / BREAK SIGHT"),Lead);
    case Phase::Exchange:return FString::Printf(TEXT("%s PANEL EXPOSED / SPECIALIST CONTACT"),Target);
    default:return TEXT("OBSERVE / TWO SAFE EDGES");
    }
}
void AMGGrayFoxMission::RefreshBrad(){
    using Brad::Phase;
    for(unsigned I=0;I<2;++I){
        const bool Alive=Brad::Alive(BradProgress,I);
        const bool Active=BradCycle.Active&&Alive;
        const bool Exposed=Active&&BradCycle.At==Phase::Exchange&&I==BradCycle.Target(BradProgress);
        if(BradUnits.IsValidIndex(I)&&IsValid(BradUnits[I])){
            auto* A=BradUnits[I];
            A->SetActorHiddenInGame(!Active);A->SetActorEnableCollision(Active);
            A->SetActorRotation(FRotator(0.f,180.f,0.f));
            MGFoundry::SetUnitPanel(A->GetStaticMeshComponent(),Exposed);
        }
        if(BradLabels.IsValidIndex(I)&&IsValid(BradLabels[I])){
            const TCHAR* Label=!Alive?TEXT("DISABLED"):!Active?TEXT("STANDBY"):Exposed?TEXT("PANEL OPEN"):
                I==BradCycle.Lead&&BradCycle.At==Phase::Signal?TEXT("WARNING"):
                I==BradCycle.Lead&&BradCycle.At==Phase::Pressure?TEXT("PRESSURE"):TEXT("COVERED");
            BradLabels[I]->SetText(FText::FromString(FString::Printf(TEXT("%s / %s"),I==0?TEXT("N"):TEXT("S"),Label)));
            BradLabels[I]->SetTextRenderColor(Exposed?FColor(120,255,150):FColor::White);
        }
    }
}
void AMGGrayFoxMission::TickBrad(float Dt,AMGPlayerCharacter* Player){
    const FVector P=Player?Player->GetActorLocation():FVector::ZeroVector;
    const bool Local=Player&&Player->GetHealth()>0.f&&bB2Admitted&&
        RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&
        Brad::Local(P.X,P.Y,P.Z)&&BradReady();
    const auto Before=BradCycle.At;const bool Active=BradCycle.Active;const auto Lead=BradCycle.Lead;
    const bool Hit=BradCycle.Step(Dt,BradProgress,Local,P.X,P.Y,Local&&BradVisible(Player,Lead));
    if(Before!=BradCycle.At||Active!=BradCycle.Active||Lead!=BradCycle.Lead)RefreshBrad();
    if(Hit&&Local&&BradCycle.Active&&BradCycle.At==Brad::Phase::Pressure&&BradVisible(Player,BradCycle.Lead))
        UGameplayStatics::ApplyDamage(Player,8.f,nullptr,this,UDamageType::StaticClass());
}
bool AMGGrayFoxMission::InteractBrad(AMGPlayerCharacter* Player,bool Reserve){
    if(!Player||!Player->GetEquipment()||bCheckpointReadOnly||Player->GetHealth()<=0.f||bUnderAlert||BradCycle.Active){
        if(Player)Player->NotifyFeedback(TEXT("BRAD / LEAVE TRIAL AND BREAK CONTACT"),TEXT("denied"));return true;
    }
    auto* E=Player->GetEquipment();
    const auto P=Player->GetActorLocation();
    if(!Brad::Local(P.X,P.Y,P.Z)||!bB2Admitted||!B2Drain::Has(WorksProgress,B2Drain::OnSecond)||!E->HasKeycard(6))return false;
    if(Reserve){
        if(!CanReach(Player,BradReserve,175.f)||!UpperWing::Has(UpperProgress,UpperWing::KidDefeated))return false;
        const auto Result=E->AwardDurably(TEXT("GRENADE_LAUNCHER"),E->GetLauncherCapacity(),true,[&]{
            return bLauncherOwned?SaveProgress(Player):Keycards::Commit(bLauncherOwned,true,[&]{return SaveProgress(Player);});
        });
        if(Result==InventoryRules::AwardResult::Committed){RefreshSpecialistStore();Player->NotifyFeedback(TEXT("SPECIALIST STORE / READY"),TEXT("select"));}
        else Player->NotifyFeedback(TEXT("SPECIALIST STORE / FULL OR SAVE FAILED / RETRY"),TEXT("denied"));
        return true;
    }
    if(Brad::Done(BradProgress)&&CanReach(Player,BradConsole,175.f)){
        Player->NotifyFeedback(BradStatus(),TEXT("select"));return true;
    }
    if(!BradReady()||!CanReach(Player,BradConsole,175.f)||!bLauncherOwned||E->GetLauncherRounds()<=0||!BradCycle.Begin(BradProgress,true)){
        Player->NotifyFeedback(TEXT("BRAD / CHECK SPECIALIST STORE OR TRIAL COMPLETE"),TEXT("denied"));return true;
    }
    RefreshBrad();Player->NotifyFeedback(TEXT("PAIR / WATCH SIGNAL THEN EXPOSED PARTNER"),TEXT("select"));return true;
}
bool AMGGrayFoxMission::TryBradContact(AMGPlayerCharacter* Player,AActor* Contact,bool Clear){
    auto* E=Player?Player->GetEquipment():nullptr;
    if(!E||!BradReady()||!bLauncherOwned||!E->IsLauncherEquipped()||E->GetLauncherRounds()<=0||Player->GetHealth()<=0.f||bCheckpointReadOnly)return false;
    const auto P=Player->GetActorLocation();
    unsigned I=2;for(unsigned J=0;J<2;++J)if(Contact==BradUnits[J])I=J;
    const bool Local=bB2Admitted&&RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&
        B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&E->HasKeycard(6)&&Brad::Local(P.X,P.Y,P.Z);
    if(I>=2||!BradCycle.Counter(BradProgress,I,Local,BradVisible(Player,I),Clear)){
        Player->NotifyFeedback(TEXT("BRAD / AIM AT EXPOSED PANEL DURING EXCHANGE"),TEXT("denied"));return false;
    }
    const auto Next=Brad::Award(BradProgress,I);
    const auto Result=E->SpendLauncherDurably([&]{
        return Keycards::Commit(BradProgress,Next,[&]{return SaveProgress(Player);});
    });
    if(Result!=InventoryRules::AwardResult::Committed){
        Player->NotifyFeedback(TEXT("BRAD / STOCK AND CREDIT UNCHANGED / RETRY"),TEXT("denied"));return false;
    }
    BradCycle.Committed(BradProgress);RefreshBrad();RefreshDrainage();
    Player->NotifyFeedback(Brad::Done(BradProgress)?(UsesAuthoredLateCards()?TEXT("PAIR CLEAR / ISSUE 07 EAST"):TEXT("PAIR COMPLETE / NO CAMPAIGN AWARD")):TEXT("PANEL CREDIT / WATCH NEXT SIGNAL"),TEXT("impact"));return true;
}
