#include "MGGrayFoxMission.h"
#include "MGSecurityDoor.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"

AStaticMeshActor* AMGGrayFoxMission::CreateNumberedDoor(const FVector& At,const FVector& Scale,int32 Card,bool bAddSigns){
    if(!GetWorld()||Card<1||Card>8)return nullptr;
    auto* Door=GetWorld()->SpawnActor<AMGSecurityDoor>(At,FRotator::ZeroRotator);
    if(!Door)return nullptr;
    Door->RequiredCard=Card;
    Door->GetStaticMeshComponent()->SetWorldScale3D(Scale);
    Door->Tags.Add(TEXT("ServiceShutter"));
    MGFoundry::DressBlock(Door->GetStaticMeshComponent(),TEXT("ServiceShutter"));
    if(bAddSigns)for(int Side:{-1,1}){
        const float Yaw=Side<0?180.f:0.f;
        // Mission-owned labels remain visible after the door mesh disappears.
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetWorldLocation(At+FVector(Side*(Scale.X*50.+8.),0,Scale.Z*50.+30.));
        T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);
        T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(24.f);T->SetText(FText::FromString(FString::Printf(TEXT("CARD %02d"),Card)));
        T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(T);T->RegisterComponent();
    }
    return Door;
}
