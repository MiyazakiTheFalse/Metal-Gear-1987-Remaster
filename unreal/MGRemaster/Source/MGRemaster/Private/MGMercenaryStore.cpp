#include "MGGrayFoxMission.h"
#include "MGMercenaryRules.h"
#include "MGKeycardRules.h"
#include "MGOpeningRules.h"
#include "MGGuardActor.h"
#include "MGPlayerCharacter.h"
#include "MGEquipmentPickup.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"

void AMGGrayFoxMission::CreateMercenaryStore(){
    using namespace MercenaryStore;
    SpawnBlock(TEXT("OpeningFloor"),FVector(-4400,-1750,-150),FVector(14,15,1),true);
    for(int X:{MinX,MaxX})
        SpawnBlock(TEXT("OpeningStructure"),FVector(X,-1750,90),FVector(.4,15,3.8),true);
    SpawnBlock(TEXT("OpeningStructure"),FVector(-4400,South,90),FVector(14,.4,3.8),true);
    // Entry baffle keeps the optional room out of the main corridor's view.
    SpawnBlock(TEXT("OpeningStructure"),FVector(-4050,-1330,90),FVector(5,.4,3.8),true);
    // Distinct high shelving and low crate, clear aisles on both sides.
    SpawnBlock(TEXT("OpeningStructure"),FVector(-4460,-1920,0),FVector(1.6,2,2),true);
    SpawnBlock(TEXT("OpeningStructure"),FVector(-4930,-1350,-35),FVector(1.4,1.8,1.3),true);
    auto* Sign=SpawnBlock(TEXT("Station"),FVector(Entrance.X,Entrance.Y+25,220),FVector(3.5,.12,.48),false);
    if(Sign){
        auto* Text=NewObject<UTextRenderComponent>(Sign);
        Text->SetWorldLocation(FVector(Entrance.X,Entrance.Y+38,220));
        Text->SetWorldRotation(FRotator(0,90,0));
        Text->SetText(FText::FromString(TEXT("TRAINING STORE / OPTIONAL")));
        Text->SetHorizontalAlignment(EHTA_Center);Text->SetVerticalAlignment(EVRTA_TextCenter);
        Text->SetWorldSize(16.f);
        Sign->AddInstanceComponent(Text);Text->RegisterComponent();
    }
    for(int X:{-4800,-4050}){
        auto* L=NewObject<UPointLightComponent>(this);
        L->SetWorldLocation(FVector(X,-1840,245));
        L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(5100);
        L->SetAttenuationRadius(800);L->SetCastShadows(false);
        L->SetLightColor(FLinearColor(.92f,.83f,.66f));L->RegisterComponent();
    }
    // Existing owners are grandfathered; no duplicate reward.
    if(!bSilencerOwned){
        if(auto* P=GetWorld()->SpawnActor<AMGEquipmentPickup>(FVector(Reward.X,Reward.Y,-38),FRotator::ZeroRotator)){
            P->EquipmentId=TEXT("SILENCER");P->Quantity=1;
            P->GetStaticMeshComponent()->SetWorldScale3D(FVector(.7,.7,1.24));
            MGFoundry::DressBlock(P->GetStaticMeshComponent(),TEXT("Station"));
            MGFoundry::DressConsole(P->GetStaticMeshComponent(),2,false);OpeningSilencer=P;
        }
    }
    if(bMercenariesDefeated)return;
    Mercenaries.SetNumZeroed(4);
    for(int32 I=0;I<4;++I){
        const auto& P=Posts[I];
        if(auto* G=GetWorld()->SpawnActor<AMGGuardActor>(FVector(P.X,P.Y,-11),FRotator(0,I%2?180:0,0))){
            G->ConfigureMercenary(I);Mercenaries[I]=G;
        }
    }
}
void AMGGrayFoxMission::TickMercenaryStore(AMGPlayerCharacter* Player){
    if(bMercenariesDefeated||bCheckpointReadOnly||!Player||Player->IsGameOver()||Player->GetHealth()<=0||!Opening::Gate2(OpeningProgress))return;
    if(GetWorld()->GetTimeSeconds()<MercenarySaveRetryAt)return;
    unsigned Present=0,Down=0;
    for(int32 I=0;I<Mercenaries.Num()&&I<4;++I){
        if(!IsValid(Mercenaries[I]))continue;
        Present|=1u<<I;
        if(Mercenaries[I]->IsIncapacitated())Down|=1u<<I;
    }
    if(!MercenaryStore::Cleared(Present,Down))return;
    if(!Keycards::Commit(bMercenariesDefeated,true,[&]{return SaveOpening(Player);})){
        MercenarySaveRetryAt=GetWorld()->GetTimeSeconds()+3.f;
        Player->NotifyFeedback(TEXT("CHECKPOINT FAILED / STORE NOT SECURED"),TEXT("denied"));return;
    }
    // Existing optional reward condition: all four down together. Secure only
    // after successful save; a temporary defeat does not imply a kill.
    for(auto* Guard:Mercenaries)if(IsValid(Guard))Guard->SecureForEncounter();
    Player->NotifyFeedback(bSilencerOwned?TEXT("TRAINING STORE / SECURED"):TEXT("TRAINING STORE SECURED / SILENCER AVAILABLE"),TEXT("rescue"));
}
