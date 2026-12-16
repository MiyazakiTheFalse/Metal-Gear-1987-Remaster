#include "MGGrayFoxMission.h"
#include "MGTank.h"
#include "MGEquipmentComponent.h"
#include "MGPlayerCharacter.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/DamageType.h"

namespace {constexpr int Supply=3;}
void AMGGrayFoxMission::CreateTankArena(){
    using namespace TankGame;
    SpawnBlock(TEXT("Annex3Floor"),FVector((Start+End)*.5,0,-150),FVector((End-Start)*.01,20,1),true);
    for(int Y:{-990,990})SpawnBlock(TEXT("Annex3Structure"),FVector((Start+End)*.5,Y,0),FVector(32,.2,2),true);
    for(int Y:{-600,600})SpawnBlock(TEXT("Annex3Structure"),FVector(End,Y,90),FVector(.4,8,3.8),true);
    CreateB2Entry();
    // Logistics yard. Wheel-worn surfaces connect the vehicle post to the supply road.
    for(unsigned I=0;I<3;++I){
        const float Y=LaneY(I);
        SpawnBlock(TEXT("Annex3Floor"),FVector(Middle,Y,-96),FVector(20,2.6,.04),false);
        auto* Mark=SpawnBlock(TEXT("Station"),FVector(Middle,Y,-94),FVector(1.25,1.25,.04),false);
        if(Mark)Mark->SetActorHiddenInGame(true);TankTiles.Add(Mark);
    }
    for(int X:{29950,32300})for(int Y:{-770,770})
        SpawnBlock(TEXT("Annex3Structure"),FVector(X,Y,-20),FVector(1.8,1.35,1.6),true);
    // Same supply lorry, second accessible side of its cargo deck.
    TankSupply=SpawnBlock(TEXT("Station"),FVector(26990,-610,-38),FVector(.65,.55,1.24),true);
    if(TankSupply)MGFoundry::DressConsole(TankSupply->GetStaticMeshComponent(),3,false);
    auto Sign=[this](FVector At,float Yaw,const TCHAR* Label){
        auto* T=NewObject<UTextRenderComponent>(this);T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);T->SetWorldSize(18.f);
        T->SetText(FText::FromString(Label));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(T);T->RegisterComponent();
    };
    Sign(FVector(26990,-610,135),90,TEXT("VEHICLE POST / SUPPLIES"));
    Sign(FVector(32765,0,220),180,TEXT("B2 / SECURITY ACCESS"));
}
const AMGTank* AMGGrayFoxMission::GetTank()const{return IsValid(Tank)?Tank:nullptr;}
bool AMGGrayFoxMission::IsTankEngaged()const{return bTankEngaged&&TankProgress<TankGame::Goals;}
int32 AMGGrayFoxMission::FocusedTank(const AMGPlayerCharacter* Player)const{
    using namespace TankGame;
    if(!Player||bOpeningActive||!RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)||!Player->GetEquipment())return INDEX_NONE;
    if(TankProgress>=Goals)return INDEX_NONE;
    const auto At=Player->GetActorLocation();
    if(Desert::InSector(At.X,At.Y,At.Z)&&CanReach(Player,TankSupply,155.f))return Supply;
    if(!Engage(At.X,At.Y,At.Z))return INDEX_NONE;
    auto* E=Player->GetEquipment();
    for(unsigned I=0;I<3;++I){
        const bool Reach=FVector::Dist2D(At,FVector(Middle,LaneY(I),At.Z))<155.;
        if(CanArm(true,E->IsGameMineEquipped(),E->GetGameMineStock(),Reach,TankCycle.At))return int32(I);
    }
    return INDEX_NONE;
}
FString AMGGrayFoxMission::TankPrompt(int32 A)const{
    if(A==Supply)return TEXT("E / X   Check vehicle-post mine supply");
    return TankToken==A?TEXT("E / X   Recover mine"):TEXT("E / X   Ready mine");
}
bool AMGGrayFoxMission::InteractTank(AMGPlayerCharacter* Player,int32 A){
    using namespace TankGame;
    if(!Player||Player->GetHealth()<=0.f||FocusedTank(Player)!=A)return false;
    auto* E=Player->GetEquipment();
    if(A==Supply){
        if(bUnderAlert){Player->NotifyFeedback(TEXT("SUPPLIES / CLEAR ALERT"),TEXT("denied"));return true;}
        bool Owned=false;for(const auto& Entry:E->GetWeapons())if(Entry.Id==FName(TEXT("MINE")))Owned=Entry.bOwned;
        const auto R=E->AwardDurably(TEXT("MINE"),int32(Capacity),true,[&]{return SaveProgress(Player);});
        if(R==InventoryRules::AwardResult::Committed&&!Owned)Player->NotifyAcquisition(TEXT("MINE / VEHICLE POST SUPPLY"));
        else Player->NotifyFeedback(R==InventoryRules::AwardResult::Committed?TEXT("MINE STOCK REFILLED"):R==InventoryRules::AwardResult::SaveFailed?TEXT("CHECKPOINT FAILED / STOCK RETAINED"):TEXT("MINE STOCK SUFFICIENT"),R==InventoryRules::AwardResult::Committed?TEXT("select"):TEXT("denied"));
        return true;
    }
    TankToken=TankToken==A?INDEX_NONE:A;
    Player->NotifyFeedback(TankToken==INDEX_NONE?TEXT("MINE CANCELLED"):TEXT("MINE READY"),TEXT("select"));return true;
}
void AMGGrayFoxMission::TickTank(float Dt,AMGPlayerCharacter* Player){
    using namespace TankGame;
    if(!Player||!GetWorld())return;
    const bool Landed=RoofJourney::Has(RoofJourneyState,RoofJourney::Landed);
    const auto At=Player->GetActorLocation();
    const bool Local=Landed&&RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&Player->GetHealth()>0.f&&InArena(At.X,At.Y,At.Z);
    if(Local&&!IsValid(Tank))Tank=GetWorld()->SpawnActor<AMGTank>(FVector(Near,LaneY(0),-30),FRotator::ZeroRotator);
    bTankEngaged=Local&&Engage(At.X,At.Y,At.Z)&&TankProgress<Goals&&IsValid(Tank);
    if(!bTankEngaged)TankToken=INDEX_NONE;
    if(IsValid(Tank)){
        const auto Before=TankCycle.At;const float OldX=TankCycle.X;
        const Event Ev=TankCycle.Step(Dt,bTankEngaged,TankProgress);
        if(Ev.warning){Tank->Cue(TEXT("tank_warning"));Player->NotifyFeedback(TEXT("TANK / MOVEMENT INCOMING"),NAME_None);}
        if(Ev.pass){Tank->Cue(TEXT("tank_motion"));bTankContactPaid=false;}
        if(Ev.recover)Tank->Cue(TEXT("tank_settle"));
        const bool Moving=Before==Phase::Pass&&bTankEngaged;
        if(!bTankContactPaid&&Contact(Moving,Local,At.X,At.Y,OldX,TankCycle.X,TankCycle.Y)){
            bTankContactPaid=true;UGameplayStatics::ApplyDamage(Player,16.f,nullptr,Tank,UDamageType::StaticClass());
            Player->NotifyFeedback(TEXT("VEHICLE CONTACT / MOVE CLEAR"),TEXT("hurt"));
        }
        // A prepared game token is credited by the authored vehicle course,
        // never by real weapon physics, arbitrary fire or a hidden timer.
        if(Ev.mid&&TankToken==int32(TankCycle.Lane)&&Player->GetHealth()>0.f&&Player->GetEquipment()){
            if(Player->GetEquipment()->CommitTankCredit(TankProgress,[&]{return SaveProgress(Player);})){
                TankToken=INDEX_NONE;
                Tank->Cue(TEXT("tank_credit"));
                Player->NotifyFeedback(TankProgress>=Goals?TEXT("TANK DISABLED / VEHICLE POST SECURE"):TEXT("TANK / CONTACT CONFIRMED"),NAME_None);
            }else Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / MINE RETAINED"),TEXT("denied"));
        }
        Tank->Present(TankCycle,TankProgress>=Goals);
        if(TankProgress>=Goals)bTankEngaged=false;
    }
    const bool Selected=Local&&Player->GetEquipment()&&Player->GetEquipment()->IsGameMineEquipped();
    for(int32 I=0;I<TankTiles.Num();++I)if(IsValid(TankTiles[I]))
        TankTiles[I]->SetActorHiddenInGame(TankProgress>=Goals||(!Selected&&TankToken!=I));
}
