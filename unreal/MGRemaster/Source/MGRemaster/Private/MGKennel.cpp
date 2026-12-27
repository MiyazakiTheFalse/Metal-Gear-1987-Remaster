#include "MGGrayFoxMission.h"
#include "MGFoundry.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMeshActor.h"
void AMGGrayFoxMission::CreateKennel(){
    SpawnFixedBlock(TEXT("Annex3Floor"),FVector(10800,625,-150),FVector(12,12.5,1),true);
    for(int X:{10200,11400})SpawnFixedBlock(TEXT("Annex3Structure"),FVector(X,625,90),FVector(.4,12.5,3.8),true);
    SpawnFixedBlock(TEXT("Annex3Structure"),FVector(10800,1250,90),FVector(12,.4,3.8),true);
    // Continuous open observation strip; no new obstacle in the dog's route.
    SpawnBlock(TEXT("Station"),FVector(10550,155,-97),FVector(2.8,2,.04),false);
    // Non-colliding kennel fixtures: bed at actual patrol turn and water tray.
    SpawnBlock(TEXT("Station"),FVector(11150,820,-95),FVector(1.65,.82,.08),false);
    SpawnBlock(TEXT("Station"),FVector(11230,1140,-92),FVector(.65,.42,.14),false);
    KennelDirectory=SpawnBlock(TEXT("Station"),FVector(11050,1080,-38),FVector(.7,.7,1.24),true);
    if(KennelDirectory)MGFoundry::DressConsole(KennelDirectory->GetStaticMeshComponent(),2,false);
    auto Sign=[this](const FVector& At,float Yaw,const TCHAR* Label){
        auto* T=NewObject<UTextRenderComponent>(this);
        T->SetWorldLocation(At);T->SetWorldRotation(FRotator(0,Yaw,0));
        T->SetHorizontalAlignment(EHTA_Center);T->SetVerticalAlignment(EVRTA_TextCenter);
        T->SetWorldSize(19.f);T->SetText(FText::FromString(Label));T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AddInstanceComponent(T);T->RegisterComponent();
    };
    Sign(FVector(10550,-20,205),-90,TEXT("CANINE SECURITY / HANDLERS ONLY"));
    Sign(FVector(11050,1040,100),-90,TEXT("HANDLER LOG"));
    for(int Y:{240,980}){
        auto* L=NewObject<UPointLightComponent>(this);L->SetVolumetricScatteringIntensity(0.f);
        L->SetWorldLocation(FVector(10800,Y,240));L->SetIntensity(5200);
        L->SetAttenuationRadius(850);L->SetCastShadows(false);L->SetLightColor(FLinearColor(.85f,.78f,.63f));
        AddInstanceComponent(L);L->RegisterComponent();
    }
}
