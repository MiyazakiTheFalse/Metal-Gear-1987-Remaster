#include "MGGrayFoxMission.h"
#include "MGSpecialistRules.h"
#include "MGHindD.h"
#include "MGKeycardRules.h"
#include "MGUpperWingRules.h"
#include "MGAnnexRules.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGEquipmentPickup.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"

void AMGGrayFoxMission::CreateSpecialistStore(){
    using namespace Specialist;
    if(auto* P=GetWorld()->SpawnActor<AMGEquipmentPickup>(FVector(Cache.X,Cache.Y,-38),FRotator::ZeroRotator)){
        P->EquipmentId=TEXT("GRENADE_LAUNCHER");P->bWeapon=true;P->Quantity=Capacity(1);
        P->GetStaticMeshComponent()->SetWorldScale3D(FVector(.7,.7,1.24));
        MGFoundry::DressBlock(P->GetStaticMeshComponent(),TEXT("Station"));
        MGFoundry::DressConsole(P->GetStaticMeshComponent(),3,false);LauncherCache=P;
    }
    LauncherReserve=SpawnBlock(TEXT("Station"),FVector(Reserve.X,Reserve.Y,-38),FVector(.7,.7,1.24),true);
    if(LauncherReserve)MGFoundry::DressConsole(LauncherReserve->GetStaticMeshComponent(),2,false);
    auto Sign=[this](const FVector& At,float Yaw,const TCHAR* Label){
        auto* T=NewObject<UTextRenderComponent>(this);T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(18.f);T->SetText(FText::FromString(Label));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(T);T->RegisterComponent();
    };
    Sign(FVector(Cache.X,Cache.Y+60,120),90,TEXT("ROOF SECURITY / ARMOURY"));
    Sign(FVector(Reserve.X,Reserve.Y+60,120),90,TEXT("ROOF SECURITY / STORES"));
}
void AMGGrayFoxMission::RefreshSpecialistStore(){
    if(bLauncherOwned&&IsValid(LauncherCache)){LauncherCache->Destroy();LauncherCache=nullptr;}
}
bool AMGGrayFoxMission::InteractSpecialistStore(AMGPlayerCharacter* Player,bool Refill){
    using InventoryRules::AwardResult;
    if(!Player||Player->GetHealth()<=0||!Player->GetEquipment()||bOpeningActive||
        !Annex3::LandingOpen(AnnexProgress)||!UpperWing::Has(UpperProgress,UpperWing::KidDefeated))return false;
    const FVector At=Player->GetActorLocation();
    if(!Specialist::InStore(At.X,At.Y,At.Z))return false;
    auto* E=Player->GetEquipment();
    if(bUnderAlert){Player->NotifyFeedback(TEXT("SPECIALIST STORE / CLEAR ALERT"),TEXT("denied"));return true;}
    AwardResult Result=AwardResult::Rejected;
    if(Refill){
        if(!bLauncherOwned||!CanReach(Player,LauncherReserve,175.f))return false;
        Result=E->AwardDurably(TEXT("GRENADE_LAUNCHER"),E->GetLauncherCapacity(),true,[&]{return SaveProgress(Player);});
    }else{
        auto* P=Cast<AMGEquipmentPickup>(LauncherCache);
        if(bLauncherOwned||!P||!CanReach(Player,P,175.f))return false;
        Result=P->TryAwardDurably(E,[&]{return Keycards::Commit(bLauncherOwned,true,[&]{return SaveProgress(Player);});});
    }
    if(Result==AwardResult::Committed){
        RefreshSpecialistStore();
        if(Refill)Player->NotifyFeedback(TEXT("SPECIALIST CHARGES REFILLED"),TEXT("select"));
        else Player->NotifyAcquisition(TEXT("GRENADE LAUNCHER / ROOF SECURITY"));
    }else if(Result==AwardResult::SaveFailed)Player->NotifyFeedback(TEXT("SPECIALIST CHECKPOINT FAILED / RETRY"),TEXT("denied"));
    else Player->NotifyFeedback(TEXT("SPECIALIST CHARGES SUFFICIENT OR UNAVAILABLE"),TEXT("denied"));
    return true;
}
const AMGHindD* AMGGrayFoxMission::GetHind()const{return IsValid(Hind)?Hind:nullptr;}
bool AMGGrayFoxMission::TrySpecialistContact(AMGPlayerCharacter* Player,AActor* Contact,bool bClear){
    if(!Player||!Player->GetEquipment())return false;
    auto* E=Player->GetEquipment();
    const bool Unlocked=!bOpeningActive&&Annex3::LandingOpen(AnnexProgress)&&UpperWing::RoofReady(UpperProgress);
    const auto Here=Player->GetActorLocation();
    if(Brad::Local(Here.X,Here.Y,Here.Z))return TryBradContact(Player,Contact,bClear);
    const bool Target=IsValid(Hind)&&Contact==Hind&&Hind->CanCounter(Player);
    if(!Specialist::Eligible(Unlocked,bLauncherOwned,E->IsLauncherEquipped(),Player->GetHealth()>0,Target,bClear,E->GetLauncherRounds())){
        Player->NotifyFeedback(E->GetLauncherRounds()<=0?TEXT("NO CHARGES / RETURN TO ROOF SECURITY STORE"):
            TEXT("HIND D / CLEAR AIM DURING RECOVERY"),TEXT("denied"));return false;
    }
    return Hind->CommitCounter(Player,[&](bool Victory){
        return E->SpendLauncherDurably([&]{
            const unsigned Next=HindRules::NextCredit(HindCredits,Victory);
            return Keycards::Commit(HindCredits,Next,[&]{
                return Victory?Keycards::Commit(bHindDefeated,true,[&]{return SaveProgress(Player);}):SaveProgress(Player);
            });
        })==InventoryRules::AwardResult::Committed;
    });
}
