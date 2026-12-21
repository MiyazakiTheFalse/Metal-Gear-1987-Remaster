#include "MGGrayFoxMission.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentComponent.h"
#include "MGKeycardRules.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"

void AMGGrayFoxMission::CreateFloodedSector(){
    constexpr int Z=B2Drain::SecondZ;
    auto Sign=[this](FVector At,const TCHAR* Text,float Yaw=180.f){
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(24.f);T->SetText(FText::FromString(Text));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(T);T->RegisterComponent();return T;
    };
    auto Station=[this](B2Drain::Point P){
        auto* A=SpawnBlock(TEXT("Station"),FVector(P.X,P.Y,B2Drain::SecondZ-38),FVector(.7,.7,1.24),true);
        if(A){A->Tags.Add(TEXT("MG_Breachable"));MGFoundry::DressConsole(A->GetStaticMeshComponent(),1,false);}
        return A;
    };
    if(!Flooded::Has(FloodedProgress,Flooded::Gear))FloodedGear=Station(Flooded::GearSite);
    FloodedRefuge=Station(Flooded::RefugeSite);FloodedExit=Station(Flooded::ExitSite);
    for(const auto R:Flooded::WetZones){
        FloodedPads.Add(SpawnBlock(TEXT("FloodedSurface"),FVector(R.X,R.Y,Z-96),FVector(R.W*.01,R.D*.01,.04),false));
        FloodedLabels.Add(Sign(FVector(R.X-R.W/2-30,0,Z+125),TEXT("WATER INLET / WHITE EDGE WALKWAYS")));
        FloodedLabels.Add(Sign(FVector(R.X+R.W/2+30,0,Z+125),TEXT("WATER INLET / WHITE EDGE WALKWAYS"),0));
    }
    Sign(FVector(59000,0,Z+185),TEXT("PUMP SERVICE / WHITE WALKWAY LINES"));
    Sign(FVector(59200,-830,Z+140),TEXT("DIVING AIR KIT"),90);
    Sign(FVector(60400,0,Z+145),TEXT("DRY AIR REFUGE / CHECKPOINT"));
    Sign(FVector(60700,0,Z+185),TEXT("INLET 02 / LONG CROSSING / DRY EDGE ROUTE"));
    Sign(FVector(63400,0,Z+155),TEXT("DRY EXIT / CHECKPOINT"));
    Sign(FVector(64600,0,Z+170),UsesAuthoredLateCards()?TEXT("DETENTION / EAST"):TEXT("OPTIONAL DETENTION TRIAL / EAST"));
    // Local signs face both directions at the two actual dry safe stations.
    Sign(FVector(60540,0,Z+145),TEXT("AIR REFUGE / INLET 01 WEST"),0);
    Sign(FVector(63540,0,Z+155),TEXT("DRY REFUGE / INLET 02 WEST"),0);
    for(int Side:{-1,1}){
        Sign(FVector(59350,Side*820,Z+110),TEXT("DRY WALKWAY"),180);
        Sign(FVector(62700,Side*820,Z+110),TEXT("DRY WALKWAY"),0);
    }
    for(int X:{59200,59800,60400,61700,63400,64300}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetWorldLocation(FVector(X,0,Z+275));
        L->SetIntensity(5300.f);L->SetAttenuationRadius(1400.f);L->SetCastShadows(false);
        L->SetLightColor((X==59800||X==61700)?FLinearColor(.62f,.86f,1.f):FLinearColor(1.f,.94f,.78f));
        AddInstanceComponent(L);L->RegisterComponent();
    }
}
bool AMGGrayFoxMission::FloodedReady()const{
    if(FloodedPads.Num()!=2||FloodedLabels.Num()!=4)return false;
    for(auto* A:FloodedPads)if(!IsValid(A))return false;
    for(auto* T:FloodedLabels)if(!IsValid(T))return false;
    return true;
}
void AMGGrayFoxMission::TickFlooded(float Dt,AMGPlayerCharacter* Player){
    const FVector P=Player?Player->GetActorLocation():FVector::ZeroVector;
    const bool Local=Player&&Player->GetHealth()>0.f&&bB2Admitted&&
        RoofJourney::Has(RoofJourneyState,RoofJourney::AtCourt)&&B2Drain::Has(WorksProgress,B2Drain::OnSecond)&&
        Flooded::Local(P.X,P.Y,P.Z)&&FloodedReady();
    const bool Wet=Local&&Flooded::Wet(P.X,P.Y,P.Z);
    const bool Gear=Local&&Flooded::Has(FloodedProgress,Flooded::Gear)&&Player->GetEquipment()&&
        Player->GetEquipment()->IsItemEquipped(TEXT("OXYGEN"));
    const bool WasWet=bFloodedWet;bFloodedWet=Wet;
    if(Wet&&!WasWet)Player->NotifyFeedback(TEXT("FLOODED CROSSING / WATCH AIR"),TEXT("select"));
    if(FloodedBreath.Step(Dt,Local,Wet,Gear)&&Wet)UGameplayStatics::ApplyDamage(Player,8.f,nullptr,this,UDamageType::StaticClass());
}
B2Drain::Use AMGGrayFoxMission::FocusedFlooded(const AMGPlayerCharacter* Player)const{
    using B2Drain::Use;
    if(!Player||!Player->GetEquipment()||!Player->GetEquipment()->HasKeycard(6))return Use::None;
    const auto P=Player->GetActorLocation();
    if(!bB2Admitted||!B2Drain::Has(WorksProgress,B2Drain::OnSecond)||!Flooded::Local(P.X,P.Y,P.Z)||Flooded::Wet(P.X,P.Y,P.Z))return Use::None;
    if(!Flooded::Has(FloodedProgress,Flooded::Gear)&&CanReach(Player,FloodedGear,175.f))return Use::WaterGear;
    if(CanReach(Player,FloodedRefuge,175.f))return Use::WaterRefuge;
    if(CanReach(Player,FloodedExit,175.f))return Use::WaterExit;
    return Use::None;
}
bool AMGGrayFoxMission::InteractFlooded(AMGPlayerCharacter* Player,B2Drain::Use Action){
    using B2Drain::Use;
    if(!Player||!Player->GetEquipment()||Player->GetHealth()<=0.f||bCheckpointReadOnly||bUnderAlert||
       Action==Use::None||FocusedFlooded(Player)!=Action)return false;
    const auto Bit=Action==Use::WaterGear?Flooded::Gear:Action==Use::WaterRefuge?Flooded::Refuge:Flooded::Exit;
    const unsigned Next=Flooded::Mark(FloodedProgress,Bit,bB2Admitted,WorksProgress,true,true);
    if(Action==Use::WaterGear){
        const auto Result=Player->GetEquipment()->AwardDurably(TEXT("OXYGEN"),1,false,[&]{
            return Keycards::Commit(FloodedProgress,Next,[&]{return SaveProgress(Player);});
        });
        if(Result!=InventoryRules::AwardResult::Committed){Player->NotifyFeedback(TEXT("AIR KIT / CHECKPOINT FAILED OR UNAVAILABLE"),TEXT("denied"));return true;}
        if(IsValid(FloodedGear)){FloodedGear->Destroy();FloodedGear=nullptr;}
        Player->NotifyAcquisition(TEXT("DIVING AIR KIT / EQUIP FOR LONG CROSSING"));return true;
    }
    const bool Saved=Next==FloodedProgress?SaveProgress(Player):Keycards::Commit(FloodedProgress,Next,[&]{return SaveProgress(Player);});
    if(!Saved){Player->NotifyFeedback(TEXT("DRY REFUGE / CHECKPOINT FAILED"),TEXT("denied"));return true;}
    FloodedBreath.Reset();Player->NotifyFeedback(TEXT("DRY REFUGE / AIR RESTORED / CHECKPOINT"),TEXT("select"));return true;
}
